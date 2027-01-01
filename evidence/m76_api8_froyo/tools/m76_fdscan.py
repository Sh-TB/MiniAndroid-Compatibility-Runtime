#!/usr/bin/env python3
"""m76_fdscan.py — read all ashmem fds of a guest process (as root, via adb),
pull them, and extract plausible 320x480 rendered surfaces.
Run DETACHED: setsid python3 m76_fdscan.py <pid> <outdir> <label> > log 2>&1 &
"""
import subprocess, os, sys, struct, zlib

ADB = "/home/z/asdk/platform-tools/adb"
SER = "emulator-5558"
W, H = 320, 480

def adb(args, timeout=90):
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

def rgb565_rows(buf, off):
    rows = []
    for y in range(H):
        base = off + y * W * 2
        row = bytearray()
        for x in range(W):
            v = (buf[base + x*2] << 8) | buf[base + x*2 + 1]
            row += bytes((((v >> 11) & 0x1f) << 3, ((v >> 5) & 0x3f) << 2, (v & 0x1f) << 3))
        rows.append(bytes(row))
    return rows

def rgba_rows(buf, off):
    rows = []
    for y in range(H):
        base = off + y * W * 4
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

def scan(data, outdir, label, tag):
    found = []
    # RGB565 candidates at 512-aligned offsets
    for off in range(0, max(0, len(data) - W*H*2), 512):
        try: rows = rgb565_rows(data, off)
        except IndexError: break
        s = rows_score(rows)
        if s >= 60:
            png_write(os.path.join(outdir, f"{label}_{tag}_565+{off:x}.png"), W, H, rows)
            found.append((s, f"565@0x{off:x}"))
            if s >= 80: break
    for off in range(0, max(0, len(data) - W*H*4), 512):
        try: rows = rgba_rows(data, off)
        except IndexError: break
        s = rows_score(rows)
        if s >= 60:
            png_write(os.path.join(outdir, f"{label}_{tag}_rgba+{off:x}.png"), W, H, rows)
            found.append((s, f"rgba@0x{off:x}"))
            if s >= 80: break
    return found

def main():
    pid = sys.argv[1]; outdir = sys.argv[2]; label = sys.argv[3]
    os.makedirs(outdir, exist_ok=True)
    fds = adb(["shell", "ls -l /proc/%s/fd/" % pid]).stdout.decode(errors="replace")
    ash = []
    for line in fds.splitlines():
        if "->" in line and "/dev/ashmem" in line.split("->", 1)[1]:
            try:
                n = int(line.split("->", 1)[0].split()[-1])
                ash.append(n)
            except (ValueError, IndexError):
                pass
    print("ashmem fds:", ash)
    for fd in ash:
        tmp = "/data/local/tmp/ashm_%d.bin" % fd
        adb(["shell", "dd if=/proc/%s/fd/%d of=%s bs=4096 count=200 2>/dev/null" % (pid, fd, tmp)])
        local = os.path.join(outdir, "ashm_%d.bin" % fd)
        adb(["pull", tmp, local])
        adb(["shell", "rm -f %s" % tmp])
        if not os.path.exists(local):
            continue
        size = os.path.getsize(local)
        if size < 200 * 1024:
            os.remove(local); continue
        data = open(local, "rb").read()
        found = scan(data, outdir, label, "fd%d" % fd)
        print(f"fd {fd}: size={size} found={found}")
        os.remove(local)
    print("DONE")

if __name__ == "__main__":
    main()
