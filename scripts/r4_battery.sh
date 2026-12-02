#!/bin/bash
# r4_battery.sh — R4 AUDIT battery: the full 67-target set (s703 restored in
# the r4 restoration commit — F-NEW-703 rebuilt from the surviving spec; the
# surviving record r100_battery_results.txt is preserved untouched). Same
# space-safe protocol as r100_battery.sh: build each test binary, run it,
# delete it.
set -u
cd /home/z/my-project/render100/miniandroid
OUT=/home/z/my-project/scripts/r4_battery_results.txt
: > "$OUT"
tests=($(cat /home/z/my-project/scripts/r100_battery_targets.txt))
echo "battery targets: ${#tests[@]}" >> "$OUT"
echo "binary: $(sha256sum build/miniandroid | cut -c1-16)" >> "$OUT"
batch=4
i=0
for t in "${tests[@]}"; do
  tgt="build/tests/$t"
  if make "$tgt" > "/tmp/r4bat_$t.build.log" 2>&1; then
    if env MINIANDROID_SYSFS_MODEL=virtual8 timeout 120 "./$tgt" > "/tmp/r4bat_$t.run.log" 2>&1; then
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
  if [ "$j" = "0" ]; then find build -name "*.o" -newer build/miniandroid -path "*tests*" -delete 2>/dev/null || true; fi
done
echo "DONE $(date -u +%H:%M)" >> "$OUT"
sort "$OUT" | grep -cE "^PASS" || true
