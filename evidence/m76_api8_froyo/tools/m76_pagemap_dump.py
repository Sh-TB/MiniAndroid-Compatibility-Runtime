#!/usr/bin/env python3
"""m76_pagemap_dump.py — physical extraction of a guest virtual region.
Pipeline: /proc/pid/pagemap -> PFNs -> per-page /dev/mem reads (guest-side loop)
-> single pull -> decode as 320x480 RGB565 or RGBA surface -> PNG + score.
Run DETACHED: setsid python3 m76_pagemap_dump.py <pid> <vaddr_hex> <pages> <outdir> <label> > log 2>&1 &
"""
import subprocess, os, sys, struct, zlib

ADB = "/home/z/asdk/platform-tools/adb"
SER = "emulator-5558"
W, H = 320, 480

def adb(args, timeout=240):
    return subprocess.run([ADB, "-s", SER] + args, capture_output=True, timeout=timeout)

def png_write(path, w, h, rgb_rows):
    def chunk(tag, data):
        c = tag + data
        return struct.pack(">I", len(data)) + c + struct.pack(">I", zlib.crc32(c) & 0xffffffff)
    raw = b"".join(b"\x00" + row for row in rgb_rows)
    png = (b"\x89PNG\r\n\x1a\n"
           + chunk(b"IHDR", struct.pack(">IIBBBBB", w, h, 8, 2, 0, 0, 0))
           + chunk(b"IDAT", zlib.compress(raw, 6))
           + chunk(b"IEND", b""))
    open(path, "wb").write(png)

def rgb565_rows(buf):
    rows = []
    for y in range(H):
        base = y * W * 2
        row = bytearray()
        for x in range(W):
            v = (buf[base + x*2] << 8) | buf[base + x*2 + 1]
            row += bytes((((v >> 11) & 0x1f) << 3, ((v >> 5) & 0x3f) << 2, (v & 0x1f) << 3))
        rows.append(bytes(row))
    return rows

def rgba_rows(buf):
    rows = []
    for y in range(H):
        base = y * W * 4
        row = bytearray()
        for x in range(W):
            row += bytes((buf[base + x*4], buf[base + x*4+1], buf[base + x*4+2]))
        rows.append(bytes(row))
    return rows

def rows_score(rows):
    from collections import Counter
    c = Counter(); rowvar = []
    for y in range(0, H, 6):
        row = rows[y]; pv = []
        for x in range(0, W, 4):
            px = (row[x*3], row[x*3+1], row[x*3+2])
            c[px] += 1; pv.append(sum(px)/3)
        rowvar.append(max(pv) - min(pv))
    distinct = len(c)
    flat = sum(1 for v in rowvar if v < 24) / len(rowvar)
    big = sum(1 for v in rowvar if v > 200) / len(rowvar)
    score = 0
    if 8 <= distinct <= 4000: score += 30
    if 0.05 <= flat <= 0.7: score += 25
    if big <= 0.5: score += 15
    top = rows[8]; ts = len(set((top[x*3], top[x*3+1], top[x*3+2]) for x in range(4, W, 8)))
    if ts <= 4: score += 20
    mid = rows[240]; ms = len(set((mid[x*3], mid[x*3+1], mid[x*3+2]) for x in range(4, W, 8)))
    if ms <= 40: score += 10
    return score

def main():
    pid = int(sys.argv[1]); vaddr = int(sys.argv[2], 16); pages = int(sys.argv[3])
    outdir = sys.argv[4]; label = sys.argv[5]
    os.makedirs(outdir, exist_ok=True)
    # 1. pagemap entries
    vpage = vaddr // 4096
    adb(["shell", "dd if=/proc/%d/pagemap of=/data/local/tmp/pm.bin bs=8 skip=%d count=%d" % (pid, vpage, pages)])
    adb(["pull", "/data/local/tmp/pm.bin", "/tmp/m76_pm.bin"])
    pmb = open("/tmp/m76_pm.bin", "rb").read()
    pfns = []
    for i in range(pages):
        e = pmb[i*8:(i+1)*8]
        if len(e) < 8:
            break
        v = struct.unpack("<Q", e)[0]
        if v >> 63:  # present
            pfns.append(v & 0x7FFFFFFFFF)
    print(f"pages={pages} present={len(pfns)}")
    if len(pfns) < pages * 0.9:
        print("WARN: many pages not present")
    # 2. guest-side per-page /dev/mem reads appended to one file
    adb(["shell", "rm -f /data/local/tmp/surf.bin"])
    pfn_str = " ".join(str(p) for p in pfns)
    loop = 'for p in %s; do dd if=/dev/mem of=/data/local/tmp/pg.bin bs=4096 skip=$p count=1 2>/dev/null; cat /data/local/tmp/pg.bin >> /data/local/tmp/surf.bin; done' % pfn_str
    adb(["shell", loop], timeout=600)
    local = os.path.join(outdir, f"{label}_{vaddr:x}.bin")
    adb(["pull", "/data/local/tmp/surf.bin", local])
    adb(["shell", "rm -f /data/local/tmp/surf.bin /data/local/tmp/pm.bin /data/local/tmp/pg.bin"])
    size = os.path.getsize(local) if os.path.exists(local) else 0
    print("pulled bytes:", size)
    if size < pages * 4096 * 0.9:
        print("ERROR: short dump")
        return
    data = open(local, "rb").read()[:pages * 4096]
    for fmt, mk, pngtag in (("565", rgb565_rows, "565"), ("rgba", rgba_rows, "rgba")):
        need = W * H * (2 if fmt == "565" else 4)
        if len(data) < need:
            continue
        rows = mk(data)
        s = rows_score(rows)
        out = os.path.join(outdir, f"{label}_{vaddr:x}_{pngtag}_s{s}.png")
        png_write(out, W, H, rows)
        print(f"{fmt}: score={s} -> {out}")

if __name__ == "__main__":
    main()
