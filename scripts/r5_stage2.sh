#!/bin/bash
# r5_stage2.sh — the long audit chain on the recovered lane (Stage 1 output):
#   A. r4_wall.sh        — lanes 0..3 (prefs-init, main x3, config, toggle x3 +
#                          restarts) -> download/render100_audit_r4/wall
#   B. r4_corpus_wall.sh — pixel-determinism across the canonical corpus
#   C. r4_battery.sh     — the 67-target battery (space-safe protocol)
#   D. r4_golden_diff.py — archive goldens vs r4 wall faces (hash + pixel)
#   E. clone import from the bundle + r4_clone_gates.sh (Stage 7 repro)
set -uo pipefail
M=/home/z/my-project
S=$M/scripts

echo "===== STAGE2-A: r4 wall"
bash $S/r4_wall.sh > $S/r5_wall_console.log 2>&1
echo "wall rc=$?"
echo "===== STAGE2-B: corpus wall"
bash $S/r4_corpus_wall.sh > $S/r5_corpus_console.log 2>&1
echo "corpus rc=$?"
python3 $S/r4_corpus_summary.py > $S/r4_corpus_summary_out.txt 2>&1 || true
tail -3 $S/r4_corpus_summary_out.txt 2>/dev/null
echo "===== STAGE2-C: battery (67 targets)"
bash $S/r4_battery.sh > $S/r5_battery_console.log 2>&1
echo "battery rc=$?"
echo "===== STAGE2-D: golden diff"
python3 $S/r4_golden_diff.py > $M/download/render100_audit_r4/golden_diff_r4.txt 2>&1
echo "golden rc=$? (tail:)"; tail -4 $M/download/render100_audit_r4/golden_diff_r4.txt 2>/dev/null
echo "===== STAGE2-E: clone-from-bundle gates (Stage 7)"
rm -rf /tmp/audit_clone
git clone --quiet $S/render100_lane_r4.bundle /tmp/audit_clone
cd /tmp/audit_clone && git checkout --quiet render100-lane-r3
echo "clone HEAD: $(git rev-parse --short HEAD)"
bash $S/r4_clone_gates.sh > $S/r4_clone_console.log 2>&1
echo "clone gates rc=$?"
grep -E "BUILD_RC|s703:|s647:|RESULT|main rc|f003=" $S/r4_clone_console.log | head -8
echo "===== STAGE2 COMPLETE"
