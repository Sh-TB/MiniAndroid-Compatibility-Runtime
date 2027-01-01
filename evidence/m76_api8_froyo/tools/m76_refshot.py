#!/usr/bin/env python3
"""m76_refshot.py — reference 'screenshot' for the headless Froyo API8 reference.

The QEMU1 headless emulator discards goldfish-fb writes, so the composited
screen never exists host-side. Instead we extract the gralloc window surfaces
(what apps actually rendered) from SurfaceFlinger's host process (system_server)
via /proc/<pid>/pagemap -> per-page /dev/mem reads, then decode LE RGB565/RGBA.

Run DETACHED, SERIALIZED (one at a time):
  setsid python3 m76_refshot.py <outdir> <label> > log 2>&1 &
Output: <label>_NN_<addr>_<fmt>_s<score>.png + <label>_report.txt
"""
import subprocess, os, sys, re, struct, zlib

ADB = "/home/z/asdk/platform-tools/adb"
SER = "emulator-5558"
W, H = 320, 480
W2, H2 = 480, 320
GUEST_TMP = "/data/local/tmp"

def adb(args, timeout=240):
    return subprocess.run([ADB, "-s", SER] + args, capture_output=True, timeout=timeout)

def png_write(path, w, h, rows):
    def chunk(tag, data):
        c = tag + data
        return struct.pack(">I", len(data)) + c + struct.pack(">I", zlib.crc32(c) & 0xffffffff)
    raw = b"".join(b"\x00" + row for row in rows)
    open(path, "wb").write((b"\x89PNG\r\n\x1a\n"
        + chunk(b"IHDR", struct.pack(">IIBBBBB", w, h, 8, 2, 0, 0, 0))
        + chunk(b"IDAT", zlib.compress(raw, 6)) + chunk(b"IEND", b"")))

def rows_565(buf):
    rows = []
    for y in range(H):
        base = y * W * 2
        row = bytearray()
        for x in range(W):
            v = buf[base + x*2] | (buf[base + x*2 + 1] << 8)  # little-endian
            row += bytes((((v >> 11) & 0x1f) << 3, ((v >> 5) & 0x3f) << 2, (v & 0x1f) << 3))
        rows.append(bytes(row))
    return rows

def rows_rgba(buf):
    rows = []
    for y in range(H):
        base = y * W * 4
        row = bytearray()
        for x in range(W):
            row += bytes((buf[base + x*4 + 1], buf[base + x*4 + 2], buf[base + x*4 + 3]))  # B,G,R order common in ARGB mem
        rows.append(bytes(row))
    return rows

def rows_rgba2(buf):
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
    n = len(rows)
    c = Counter(); rowvar = []
    for y in range(0, n, 6):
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
    if 0.05 <= flat <= 0.9: score += 25
    if big <= 0.6: score += 15
    roww = len(rows[0]) // 3
    top = rows[max(0, n // 60)]; ts = len(set((top[x*3], top[x*3+1], top[x*3+2]) for x in range(4, roww, 8)))
    if ts <= 4: score += 20
    mid = rows[n // 2]; ms = len(set((mid[x*3], mid[x*3+1], mid[x*3+2]) for x in range(4, roww, 8)))
    if ms <= 40: score += 10
    return score

def find_sf_pid():
    ps = adb(["shell", "ps"]).stdout.decode(errors="replace")
    for line in ps.splitlines():
        if "system_server" in line:
            return int(line.split()[1])
    return None

def gralloc_regions(pid):
    maps = adb(["shell", "cat /proc/%d/maps" % pid]).stdout.decode(errors="replace")
    out = []
    for line in maps.splitlines():
        m = re.match(r"([0-9a-f]+)-([0-9a-f]+) (....) ([0-9a-f]+) \S+ \S+\s*\d*(.*)", line)
        if not m:
            continue
        start, end, perms, name = int(m.group(1), 16), int(m.group(2), 16), m.group(3), m.group(5).strip()
        size = end - start
        if "gralloc-buffer" in name and "rw" in perms and size in (W*H*2, W*H*4):
            out.append((start, size))
    return out

def dump_region(pid, start, size, tag):
    pages = size // 4096
    vpage = start // 4096
    pm_g, surf_g = f"{GUEST_TMP}/pm_{tag}.bin", f"{GUEST_TMP}/surf_{tag}.bin"
    pg_g = f"{GUEST_TMP}/pg_{tag}.bin"
    adb(["shell", "dd if=/proc/%d/pagemap of=%s bs=8 skip=%d count=%d" % (pid, pm_g, vpage, pages)])
    adb(["pull", pm_g, "/tmp/m76_pm_%s.bin" % tag])
    pmb = open("/tmp/m76_pm_%s.bin" % tag, "rb").read()
    pfns = []
    for i in range(pages):
        e = pmb[i*8:(i+1)*8]
        if len(e) < 8: break
        v = struct.unpack("<Q", e)[0]
        if v >> 63:
            pfns.append(v & 0x7FFFFFFFFF)
    if len(pfns) < pages * 0.9:
        return None
    adb(["shell", "rm -f %s" % surf_g])
    pfn_str = " ".join(str(p) for p in pfns)
    loop = ('for p in %s; do dd if=/dev/mem of=%s bs=4096 skip=$p count=1 2>/dev/null; '
            'cat %s >> %s; done' % (pfn_str, pg_g, pg_g, surf_g))
    adb(["shell", loop], timeout=600)
    local = "/tmp/m76_surf_%s.bin" % tag
    adb(["pull", surf_g, local])
    adb(["shell", "rm -f %s %s %s" % (pm_g, surf_g, pg_g)])
    if not os.path.exists(local) or os.path.getsize(local) < size * 0.9:
        return None
    return open(local, "rb").read()[:size]

def main():
    outdir, label = sys.argv[1], sys.argv[2]
    os.makedirs(outdir, exist_ok=True)
    pid = find_sf_pid()
    report = [f"refshot {label}: SF host pid={pid}"]
    if not pid:
        report.append("ERROR: system_server not found"); open(os.path.join(outdir, label + "_report.txt"), "w").write("\n".join(report)); return
    regions = gralloc_regions(pid)
    report.append("gralloc regions (320x480 x2/x4): " + ", ".join(f"0x{s:x}/{z}" for s, z in regions))
    idx = 0
    for start, size in regions[:8]:
        idx += 1
        tag = "%s_%d_%x" % (label, idx, start)
        data = dump_region(pid, start, size, tag)
        if data is None:
            report.append(f"0x{start:x}: dump failed/not present")
            continue
        cands = [("565", rows_565, 2)]
        if size >= W*H*4:
            cands += [("bgrx", rows_rgba, 4), ("rgbx", rows_rgba2, 4)]
        for fmt, mk, bpp in cands:
            try:
                rows = mk(data)
            except IndexError:
                continue
            s = rows_score(rows)
            png = os.path.join(outdir, f"{label}_{idx}_0x{start:x}_{fmt}_s{s}.png")
            png_write(png, W, H, rows)
            report.append(f"0x{start:x} {fmt}: score={s} -> {os.path.basename(png)}")
        # landscape variant (app-forced rotation): 480x320, same 307200 bytes
        if size == W*H*2:
            rows = []
            for y in range(H2):
                base = y * W2 * 2
                row = bytearray()
                for x in range(W2):
                    v = data[base + x*2] | (data[base + x*2 + 1] << 8)
                    row += bytes((((v >> 11) & 0x1f) << 3, ((v >> 5) & 0x3f) << 2, (v & 0x1f) << 3))
                rows.append(bytes(row))
            s = rows_score(rows)
            png = os.path.join(outdir, f"{label}_{idx}_0x{start:x}_565land_s{s}.png")
            png_write(png, W2, H2, rows)
            report.append(f"0x{start:x} 565land: score={s} -> {os.path.basename(png)}")
    open(os.path.join(outdir, label + "_report.txt"), "w").write("\n".join(report) + "\n")
    print("\n".join(report))

if __name__ == "__main__":
    main()
