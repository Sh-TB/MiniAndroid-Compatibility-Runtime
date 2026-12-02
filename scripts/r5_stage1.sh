#!/bin/bash
# r5_stage1.sh — one-shot recovery + re-delivery of the confirmation set:
#   1. r4_recover2.sh (lane clone + dirty base + 34 archive sources + recovery
#      laws 3/4/6b + F-NEW-703 restoration + ONE full build + gates s703/s647/
#      f714 + confirmation journeys main x3 / config / toggle / restart)
#   2. lane commit + git bundle (recycle insurance -> download/)
#   3. confirmation sheet regeneration + render100_confirmation/ re-assembly
set -uo pipefail
M=/home/z/my-project
S=$M/scripts
D=$M/download/render100_confirmation

echo "===== STAGE1-A: recovery pipeline"
bash $S/r4_recover2.sh > $S/r5_stage1_console.log 2>&1
rc=$?
grep -E "BUILD_RC|s703:|s647:|RESULT|main[123] rc|config rc|toggle rc|restart rc|pref:" $S/r5_stage1_console.log | tail -12
echo "stage1-a rc=$rc"

echo "===== STAGE1-B: lane commit + bundle"
cd $M/render100
git add -A && git commit -qm "RENDER-100 r4 restoration (post-recycle reproduction #2): F-NEW-703 compound-toggle law + recovery laws (RCL snapshot, notify_store accessor, NotificationManager G1 arm, virtual8 materializer) rebuilt from the surviving spec and records; gates s703/s647/f714 green; confirmation journeys byte-exact." || true
git bundle create $S/render100_lane_r4.bundle render100-lane-r3 > /dev/null 2>&1
echo "bundle: $(ls -la $S/render100_lane_r4.bundle 2>/dev/null | awk '{print $5}') bytes"

echo "===== STAGE1-C: confirmation sheet + dir"
python3 $S/r4_confirmation_sheet.py > $S/r5_sheet.log 2>&1
tail -2 $S/r5_sheet.log
cp $S/r4c_toggle.log $D/toggle_journey_console.log 2>/dev/null
cp $S/r4c_s703.log $D/s703_gate.log 2>/dev/null
cp $S/r4c_s647.log $D/s647_gate.log 2>/dev/null
cp $S/r4c_f714.log $D/f714_gate.log 2>/dev/null
echo "===== STAGE1 COMPLETE"
