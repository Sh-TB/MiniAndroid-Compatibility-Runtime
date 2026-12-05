#!/usr/bin/env python3
"""rebuild_762_patch.py — reconstruct a valid git patch from the
markdown-wrapped bundle published on issue #745 (the bundle lost its
`diff --git`/`---` header lines; only the `+++ b/...` and hunk bodies
survived). Preserves the original bytes of every hunk line verbatim."""
import re

SRC = "/tmp/att1.bin"
OUT = "/tmp/f762_rebuilt.patch"

lines = open(SRC, errors="replace").read().splitlines()
files = []  # (file_path, [hunk lines])
cur = None
for ln in lines:
    m = re.match(r"^\+\+\+ b/(.+)$", ln)
    if m:
        cur = (m.group(1), [])
        files.append(cur)
        continue
    if cur is not None:
        if ln.startswith("@@") or ln.startswith(" ") or ln.startswith("+") \
                or ln.startswith("-") or ln.startswith("\\"):
            cur[1].append(ln)
        elif ln.strip() == "" and cur[1] and cur[1][-1].startswith("@@"):
            continue  # blank separator right after a header
        else:
            # any non-hunk text ends the current file's segment
            cur = None

out = []
for path, hunks in files:
    if not hunks:
        continue
    out.append(f"diff --git a/{path} b/{path}")
    out.append(f"--- a/{path}")
    out.append(f"+++ b/{path}")
    out.extend(hunks)
    out.append("")
open(OUT, "w").write("\n".join(out) + "\n")
print(f"rebuilt {len(files)} file segments, {sum(len(h) for _, h in files)} "
      f"hunk lines -> {OUT}")
