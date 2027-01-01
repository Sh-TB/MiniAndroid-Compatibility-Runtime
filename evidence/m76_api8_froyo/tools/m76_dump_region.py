#!/usr/bin/env python3
"""m76_dump_region.py — generic gralloc region extractor (any size/width).
Run DETACHED, SERIALIZED:
  setsid python3 m76_dump_region.py <pid> <hexaddr> <bytes> <width> <outdir> <label> > log 2>&1 &
Decodes LE RGB565 (and 32bpp if bytes suffice for 4-byte px) at full width.
"""
import subprocess, os, sys, struct, zlib

ADB = "/home/z/asdk/platform-tools/adb"
SER = "emulator-5558"

def adb(args, timeout=600):
    return subprocess.run([ADB, "-s", SER] + args, capture_output=True, timeout=timeout)

def png_write(path, w, h, rows):
    def chunk(tag, data):
        c = tag + data
        return struct.pack(">I", len(data)) + c + struct.pack(">I", zlib.crc32(c) & 0xffffffff)
    raw = b"".join(b"\x00" + row for row in rows)
    open(path, "wb").write((b"\x89PNG\r\n\x1a\n"
        + chunk(b"IHDR", struct.pack(">IIBBBBB", w, h, 8, 2, 0, 0, 0))
        + chunk(b"IDAT", zlib.compress(raw, 6)) + chunk(b"IEND", b"")))

def main():
    pid = int(sys.argv[1]); addr = int(sys.argv[2], 16); size = int(sys.argv[3])
    width = int(sys.argv[4]); outdir = sys.argv[5]; label = sys.argv[6]
    os.makedirs(outdir, exist_ok=True)
    pages = size // 4096
    tag = f"{label}_{addr:x}"
    pm_g, surf_g, pg_g = f"/data/local/tmp/pm_{tag}.bin", f"/data/local/tmp/surf_{tag}.bin", f"/data/local/tmp/pg_{tag}.bin"
    adb(["shell", "dd if=/proc/%d/pagemap of=%s bs=8 skip=%d count=%d" % (pid, pm_g, addr // 4096, pages)])
    adb(["pull", pm_g, f"/tmp/{tag}_pm.bin"])
    pmb = open(f"/tmp/{tag}_pm.bin", "rb").read()
    pfns = []
    for i in range(pages):
        e = pmb[i*8:(i+1)*8]
        if len(e) < 8: break
        v = struct.unpack("<Q", e)[0]
        if v >> 63:
            pfns.append(v & 0x7FFFFFFFFF)
    print(f"pages={pages} present={len(pfns)}")
    if len(pfns) < pages:
        print("not fully present; skipping")
        return
    adb(["shell", "rm -f %s" % surf_g])
    pfn_str = " ".join(str(p) for p in pfns)
    adb(["shell", 'for p in %s; do dd if=/dev/mem of=%s bs=4096 skip=$p count=1 2>/dev/null; cat %s >> %s; done' % (pfn_str, pg_g, pg_g, surf_g)])
    local = f"/tmp/{tag}_surf.bin"
    adb(["pull", surf_g, local])
    adb(["shell", "rm -f %s %s %s" % (pm_g, surf_g, pg_g)])
    if not os.path.exists(local):
        print("pull failed"); return
    data = open(local, "rb").read()[:size]
    print("bytes:", len(data))
    # RGB565
    rowsn = len(data) // (width * 2)
    if rowsn > 0:
        rows = []
        for y in range(rowsn):
            base = y * width * 2
            row = bytearray()
            for x in range(width):
                v = data[base + x*2] | (data[base + x*2 + 1] << 8)
                row += bytes((((v >> 11) & 0x1f) << 3, ((v >> 5) & 0x3f) << 2, (v & 0x1f) << 3))
            rows.append(bytes(row))
        png_write(os.path.join(outdir, f"{tag}_565_{width}x{rowsn}.png"), width, rowsn, rows)
        print(f"wrote 565 {width}x{rowsn}")
    # 32bpp
    rowsn4 = len(data) // (width * 4)
    if rowsn4 > 0 and size >= 200 * 1024:
        rows = []
        for y in range(rowsn4):
            base = y * width * 4
            row = bytearray()
            for x in range(width):
                row += bytes((data[base + x*4 + 1], data[base + x*4 + 2], data[base + x*4 + 3]))
            rows.append(bytes(row))
        png_write(os.path.join(outdir, f"{tag}_bgrx_{width}x{rowsn4}.png"), width, rowsn4, rows)
        print(f"wrote bgrx {width}x{rowsn4}")

if __name__ == "__main__":
    main()
