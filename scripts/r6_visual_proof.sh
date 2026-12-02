#!/bin/bash
# r6_visual_proof.sh — fresh full-surface interactive proof for the visual check:
#   1. re-run the 7-surface wall (fresh taps/back dispatch, x2 passes)
#   2. fresh toggle journey (before/after faces, receipts)
#   3. hash-verify every fresh face against the archive/current pins
#   4. anomaly scan: uncaught exceptions, rc != 0, missing frames
set -uo pipefail
W=/home/z/my-project/render100/miniandroid
ENG=$W/build/miniandroid
STORE=/tmp/ma_store_r6
OUT=/home/z/my-project/scripts/r6_visual_proof.txt
: > "$OUT"

echo "== 1. seven-surface wall (fresh) ==" | tee -a "$OUT"
python3 /home/z/my-project/scripts/r6_surface_wall.py > /home/z/my-project/scripts/r6_wall_console.log 2>&1
WALL_RC=$?
tail -1 /home/z/my-project/scripts/r6_surface_results.txt | tee -a "$OUT"
echo "wall rc=$WALL_RC" | tee -a "$OUT"

echo "== 2. fresh toggle journey ==" | tee -a "$OUT"
T=/tmp/r6_toggle_vis; rm -rf "$T"
"$ENG" run --execution-mode real-dalvik --data-root "$STORE" -o "$T" \
  --package jp.takke.cpustats --max-seconds 150 --frames 8 --frame-delay 300 \
  --tap 940,74 --tap 940,299 > /home/z/my-project/scripts/r6_toggle_vis.log 2>&1
TRC=$?
echo "toggle rc=$TRC frames=$(ls "$T"/frames/ 2>/dev/null | wc -l)" | tee -a "$OUT"
for f in "$T"/frames/frame_*.png; do
  echo "$(basename "$f") $(sha256sum "$f" | cut -c1-16)" | tee -a "$OUT"
done
grep -E "CHECKED_CHANGED|tap-down|uncaught" /home/z/my-project/scripts/r6_toggle_vis.log | head -4 | tee -a "$OUT"

echo "== 3. pin verification ==" | tee -a "$OUT"
python3 - << 'PYEOF' | tee -a "$OUT"
import hashlib, re
from pathlib import Path
R6 = Path("/home/z/my-project/download/render100_r6_surfaces")
TOG = Path("/tmp/r6_toggle_vis/frames")
PINS = {
    "main f003 (anchor)":        ("main_frame_003.png", "59c1c1c6fcd684e0"),
    "main f000 (min face)":      ("main_frame_000.png", "65ebe061d70cb0d3"),
    "config (Settings)":         ("config_frame_002.png", "84bc01df002e6f6c"),
    "about (menu->About)":       ("about_frame_002.png", "100b1c3e506cc32a"),
    "menu (overflow open)":      ("menu_frame_002.png", "e65ccba86da79f3f"),
    "hide (post-hide)":          ("hide_frame_003.png", "62593a0c30cda2b2"),
    "exit (post-exit)":          ("exit_frame_003.png", "5212a530bb1f5808"),
    "aboutback revival":         ("aboutback_frame_008.png", "59c1c1c6fcd684e0"),
    "toggle before (from run)":  (None, "84bc01df002e6f6c"),
    "toggle after  (from run)":  (None, "7ee8a1f0c63cfbb4"),
}
def sha16(p): return hashlib.sha256(Path(p).read_bytes()).hexdigest()[:16]
ok = True
for name, (fn, want) in PINS.items():
    if fn:
        p = R6 / fn
        got = sha16(p) if p.exists() else "MISSING"
        m = got == want
        print(f"  {name:28s} {got} vs {want} [{'MATCH' if m else 'MISMATCH'}]")
        ok &= m
    else:  # toggle: find face in fresh run frames
        hs = {sha16(f): Path(f).name for f in sorted(TOG.glob("frame_*.png"))}
        hit = hs.get(want, "ABSENT")
        print(f"  {name:28s} {hit} (pin {want}) [{'MATCH' if hit != 'ABSENT' else 'MISMATCH'}]")
        ok &= hit != "ABSENT"
# toggle before face = the frame just before the switch tap (f005) must be config face
print(f"  toggle run total pins: {'ALL_MATCH' if ok else 'GAP_FOUND'}")
PYEOF

echo "== 4. anomaly scan ==" | tee -a "$OUT"
U=$(cat /home/z/my-project/download/render100_r6_surfaces/run_r6_*.console.log 2>/dev/null | grep -ciE "uncaught|FATAL|AndroidRuntime.*Exception")
echo "uncaught/fatal across r6 console logs: $U" | tee -a "$OUT"
NRC=$(grep -cE "rc=[1-9]" /home/z/my-project/scripts/r6_surface_results.txt)
echo "nonzero-rc surfaces in wall results: $NRC" | tee -a "$OUT"
echo "VISUAL_PROOF_CHAIN_DONE" | tee -a "$OUT"
