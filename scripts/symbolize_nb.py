#!/usr/bin/env python3
"""Symbolize the [NB] new-handler backtrace against the S100 load_base."""
import re
import subprocess
import sys

log = sys.argv[1] if len(sys.argv) > 1 else "/tmp/ttm17.log"
lb = 0
with open(log, "r", errors="ignore") as f:
    for line in f:
        m = re.search(r"load_base=0x([0-9a-f]+)", line)
        if m:
            lb = int(m.group(1), 16)
            break
frames = []
with open(log, "r", errors="ignore") as f:
    for line in f:
        m = re.search(r"\[NB\] #(\d+) (0x[0-9a-f]+)", line)
        if m:
            frames.append((int(m.group(1)), int(m.group(2), 16)))
print(f"load_base={hex(lb)} frames={len(frames)}")
offs = []
for idx, addr in frames:
    if addr >= lb:
        offs.append((idx, addr - lb))
    else:
        print(f"#{idx} non-main {hex(addr)}")
with open("/tmp/nboffs.txt", "w") as f:
    for idx, off in offs:
        f.write(f"0x{off:x}\n")
out = subprocess.run(
    ["addr2line", "-e", "/home/z/my-project/miniandroid/build/miniandroid",
     "-f", "-C", "/tmp/nboffs.txt"],
    capture_output=True, text=True).stdout.splitlines()
for i, idx_off in enumerate(offs):
    fn = out[i * 2] if i * 2 < len(out) else "?"
    loc = out[i * 2 + 1] if i * 2 + 1 < len(out) else "?"
    print(f"#{idx_off[0]} {fn} @ {loc}")
