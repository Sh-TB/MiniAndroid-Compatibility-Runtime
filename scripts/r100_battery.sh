#!/bin/bash
# r100_battery.sh — space-safe full test battery: builds each test binary,
# runs it, deletes it (batches of 4 -j2 links; the 9.9G disk cannot hold
# ~80 -g test binaries at once). Honest recording: PASS/FAIL/BUILD-FAIL.
set -u
cd /home/z/my-project/render100/miniandroid
OUT=/home/z/my-project/scripts/r100_battery_results.txt
: > "$OUT"
tests=($(cat /home/z/my-project/scripts/r100_battery_targets.txt))
echo "battery targets: ${#tests[@]}" >> "$OUT"
batch=4
i=0
for t in "${tests[@]}"; do
  tgt="build/tests/$t"
  if make "$tgt" > "/tmp/bat_$t.build.log" 2>&1; then
    if env MINIANDROID_SYSFS_MODEL=virtual8 timeout 120 "./$tgt" > "/tmp/bat_$t.run.log" 2>&1; then
      echo "PASS  $t" >> "$OUT"
    else
      echo "FAIL  $t  (rc=$?)" >> "$OUT"
    fi
    rm -f "$tgt"
  else
    echo "BUILD-FAIL  $t" >> "$OUT"
    rm -f "$tgt"
  fi
  i=$((i+1)); j=$((i % batch))
  # free transient .o spill between batches
  if [ "$j" = "0" ]; then find build -name "*.o" -newer build/miniandroid -path "*tests*" -delete 2>/dev/null || true; fi
done
echo "DONE $(date -u +%H:%M)" >> "$OUT"
sort "$OUT" | grep -cE "^PASS" || true
