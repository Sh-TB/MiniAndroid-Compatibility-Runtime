#!/usr/bin/env python3
"""Closeout regression: notepad + lrceditor byte-anchor check (2026-12-03).

Reproduces the exact cont-batch recipe (install + run --frames 6,
--dump-view-tree) for the two pinned corpus apps and compares every
rendered frame hash against the campaign pins:
  notepad   com.nononsenseapps.notepad_72700  face 894a69b0...
  lrceditor com.cg.lrceditor_57               face 09a653c6...
"""
import hashlib
import json
import subprocess
import sys
from pathlib import Path

ROOT = Path("/home/z/my-project")
ENG = ROOT / "miniandroid/build/miniandroid"

TARGETS = [
    ("notepad", ROOT / "upload/fdroid_batch/com.nononsenseapps.notepad_72700.apk",
     "com.nononsenseapps.notepad", "894a69b0"),
    ("lrceditor", ROOT / "upload/fdroid_batch/com.cg.lrceditor_57.apk",
     "com.cg.lrceditor", "09a653c6"),
]

results = {}
for tag, apk, pkg, pin in TARGETS:
    if not apk.exists():
        results[tag] = {"error": "apk missing", "path": str(apk)}
        continue
    store = Path(f"/tmp/ma_store_closeout_{tag}")
    out = Path(f"/tmp/ma_out_closeout_{tag}")
    subprocess.run(["rm", "-rf", str(store), str(out)],
                   stderr=subprocess.DEVNULL)
    subprocess.run([str(ENG), "install", str(apk), "--data-root", str(store)],
                   capture_output=True, timeout=120)
    cmd = [str(ENG), "run", "--execution-mode", "real-dalvik",
           "--package", pkg, "--data-root", str(store),
           "--dump-view-tree", "--max-seconds", "100", "--frames", "6",
           "--frame-delay", "300", "-o", str(out)]
    r = subprocess.run(cmd, capture_output=True, text=True, timeout=420,
                       cwd=str(ROOT / "miniandroid"))
    frames = sorted(out.glob("frames/frame_*.png")) if out.exists() else []
    hs = [(p.name, hashlib.sha256(p.read_bytes()).hexdigest()[:16])
          for p in frames]
    hit = sum(1 for _, h in hs if h.startswith(pin))
    results[tag] = {
        "rc": r.returncode, "frames": len(hs),
        "sha_prefixes": [h for _, h in hs],
        "pin": pin, "pin_hits": hit,
    }
    print(tag, json.dumps(results[tag]))

out_json = ROOT / "scripts/closeout_notepad_lrc_anchors.json"
out_json.write_text(json.dumps(results, indent=1))
print("saved", out_json)
