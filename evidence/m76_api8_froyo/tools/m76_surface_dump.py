#!/usr/bin/env python3
"""m76_surface_dump.py — extract rendered app surfaces from the Froyo reference.

Headless QEMU1 never latches the goldfish framebuffer (writes to the fb MMIO are
discarded), so the composited screen does not exist on the host. The APP's own
window surface (gralloc/ashmem buffer, rendered by Skia) DOES exist in guest RAM.
As adbd is root, we read /proc/<pid>/mem regions and decode them.

Run DETACHED:  setsid python3 m76_surface_dump.py <pid> <outdir> <label> > log 2>&1 &
"""
import subprocess, os, re, sys, struct, zlib

ADB = "/home/z/asdk/platform-tools/adb"
SER = "emulator-5558"
W, H = 320, 480

def adb(args, timeout=60):
    return subprocess.run([ADB, "-s", SER] + args, capture_output=True, timeout=timeout)

def main():
    pid = sys.argv[1]
    outdir = sys.argv[2]
    label = sys.argv[3] if len(sys.argv) > 3 else "surf"
    os.makedirs(outdir, exist_ok=True)
    maps = adb(["shell", "cat /proc/%s/maps" % pid]).stdout.decode(errors="replace")
    regions = []
    for line in maps.splitlines():
        m = re.match(r"([0-9a-f]+)-([0-9a-f]+) (....) ([0-9a-f]+) \S+ \S+\s*\d*(.*)", line)
        if not m:
            continue
        start, end, perms, off, name = int(m.group(1), 16), int(m.group(2), 16), m.group(3), int(m.group(4), 16), m.group(5)
        size = end - start
        if "r" not in perms or "w" not in perms:
            continue
        if size < 200 * 1024 or size > 4 * 1024 * 1024:
            continue
        regions.append((start, size, name.strip()))
    print("candidate regions:", len(regions))
    results = []
    for start, size, name in regions[:24]:
        blocks = size // 4096
        tmp = "/data/local/tmp/d_%x.bin" % start
        r = adb(["shell", "dd if=/proc/%s/mem of=%s bs=4096 skip=%d count=%d 2>/dev/null" % (pid, tmp, start // 4096, blocks)])
        r2 = adb(["pull", tmp, os.path.join(outdir, "d_%x.bin" % start)])
        adb(["shell", "rm -f %s" % tmp])
        local = os.path.join(outdir, "d_%x.bin" % start)
        if not os.path.exists(local) or os.path.getsize(local) < 200 * 1024:
            continue
        data = open(local, "rb").read()
        best = scan_buffer(data, outdir, label, start)
        results.append((start, size, name, best))
        os.remove(local)
    results.sort(key=lambda t: -(t[3] or -1))
    print("\n== region scan summary (top) ==")
    for start, size, name, score in results[:10]:
        print(f"  0x{start:08x} size={size} score={score} {name}")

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
        row = bytearray()
        base = off + y * W * 2
        for x in range(W):
            v = (buf[base + x*2] << 8) | buf[base + x*2 + 1]
            row += bytes((((v >> 11) & 0x1f) << 3, ((v >> 5) & 0x3f) << 2, (v & 0x1f) << 3))
        rows.append(bytes(row))
    return rows

def rows_score(rows):
    """Heuristic UI-likeness: 0-100. Real UI: smooth horizontal structure, some
    uniform bars, moderate color count; noise scores low."""
    from collections import Counter
    c = Counter()
    rowvar = []
    for y in range(0, H, 6):
        row = rows[y]
        pv = []
        for x in range(0, W, 4):
            px = (row[x*3], row[x*3+1], row[x*3+2])
            c[px] += 1
            pv.append(sum(px)/3)
        rowvar.append(max(pv) - min(pv))
    distinct = len(c)
    flat = sum(1 for v in rowvar if v < 24) / len(rowvar)
    big = sum(1 for v in rowvar if v > 200) / len(rowvar)
    score = 0
    if 8 <= distinct <= 4000:
        score += 30
    if 0.05 <= flat <= 0.7:
        score += 25
    if big <= 0.5:
        score += 15
    # vertical structure: status bar uniformity at top rows
    top = rows[8]; ts = len(set((top[x*3], top[x*3+1], top[x*3+2]) for x in range(4, W, 8)))
    if ts <= 4:
        score += 20
    mid = rows[240]; ms = len(set((mid[x*3], mid[x*3+1], mid[x*3+2]) for x in range(4, W, 8)))
    if ms <= 40:
        score += 10
    return score

def scan_buffer(data, outdir, label, start):
    best_score, best_off = -1, 0
    for off in range(0, min(len(data, ) if False else len(data), len(data)) - W*H*2, 512):
        try:
            rows = rgb565_rows(data, off)
        except IndexError:
            break
        s = rows_score(rows)
        if s > best_score:
            best_score, best_off = s, off
    if best_score >= 60:
        rows = rgb565_rows(data, best_off)
        png_write(os.path.join(outdir, f"{label}_0x{start:08x}+{best_off:x}.png"), W, H, rows)
        print(f"  region 0x{start:08x}: best off=0x{best_off:x} score={best_score} -> PNG saved")
    else:
        print(f"  region 0x{start:08x}: best score {best_score} (below threshold)")
    return best_score

if __name__ == "__main__":
    main()
