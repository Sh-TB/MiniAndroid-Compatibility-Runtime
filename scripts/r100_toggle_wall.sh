#!/bin/bash
# r100_toggle_wall.sh — RENDER-100 P5 (R100-4): toggle interaction +
# persistence wall. Full acceptance chain per iteration:
#   TARGET IDENTIFIED (DOWN target=N receipt)
#   → TAP EXECUTED (the click pipeline dispatch)
#   → CLAIM SUCCESS (the app's own onClick/Preference handles it)
#   → STATE CHANGED (the switch face flips — face-hash delta)
#   → PREFS WRITTEN (the store's preferences XML flips)
#   → RESTART → STATE RESTORED (fresh run renders the persisted face)
# ×3 iterations (true→false, false→true, true→false). Plus the prewalk
# audit: F724-PREWALK receipts + any setMeasuredDimension(1080×0) rows.
set -u
W=/home/z/my-project/render100
EV=/home/z/my-project/download/render100_wall
APK=/tmp/cpustats_26.apk
STORE=/tmp/ma_store_r100
PREFS=$STORE/data/data/jp.takke.cpustats/shared_prefs/jp.takke.cpustats_preferences.xml
mkdir -p "$EV"
export MINIANDROID_WALL_SLEEP=1
export MINIANDROID_SYSFS_MODEL=virtual8
cd "$W/miniandroid"

pref_state() { grep -oE 'name="StartOnBoot" value="[a-z]*"' "$PREFS" 2>/dev/null | grep -oE '[a-z]+$' || echo ABSENT; }
set_pref() {  # $1 = true|false
  sed -i "s|<boolean name=\"StartOnBoot\" value=\"[a-z]*\" />|<boolean name=\"start_on_boot\" value=\"$1\" />|" "$PREFS"
  [ "$(pref_state)" = "$1" ] || sed -i "0,/<boolean name=\"StartOnBoot\" value=\"[a-z]*\" \/>/s||<boolean name=\"StartOnBoot\" value=\"$1\" />|" "$PREFS" 2>/dev/null || true
}

echo "== binary: $(sha256sum build/miniandroid | cut -c1-16)"
echo "== prewalk audit (before any tap):"
rm -rf "$STORE"; ./build/miniandroid install --data-root "$STORE" "$APK" > /dev/null 2>&1
OUT=/tmp/r100_tog_prewalk; LOG=$EV/run_r100_prewalk.console.log; rm -rf "$OUT"
timeout 170 ./build/miniandroid run --execution-mode real-dalvik \
  --data-root "$STORE" -o "$OUT" --package jp.takke.cpustats \
  --max-seconds 150 --frames 4 --frame-delay 300 > "$LOG" 2>&1
echo "  rc=$? f724=$(grep -c 'F724-PREWALK' "$LOG") measured1080x0=$(grep -c 'setMeasuredDimension(1080, 0)' "$LOG")"
grep -m2 'F724-PREWALK' "$LOG" | cut -c1-110 || true
grep -m2 '1080, 0' "$LOG" | cut -c1-110 || true

for i in 1 2 3; do
  [ $((i % 2)) -eq 1 ] && want=false || want=true
  set_pref "$([ "$want" = false ] && echo true || echo false)"  # start opposite
  echo "== toggle iter $i: start=$(pref_state) want_end=$want"
  OUT=/tmp/r100_toggle_$i; LOG=$EV/run_r100_toggle_$i.console.log; rm -rf "$OUT"
  timeout 170 ./build/miniandroid run --execution-mode real-dalvik \
    --keep-app-data --data-root "$STORE" -o "$OUT" --package jp.takke.cpustats \
    --max-seconds 150 --frames 8 --frame-delay 300 \
    --tap 940,74 --tap 940,299 > "$LOG" 2>&1
  rc=$?
  tgt=$(grep -oE 'DOWN \(940,299\) target=[0-9]+' "$LOG" | head -1)
  tgt2=$(grep -oE 'DOWN \(940,74\) target=[0-9]+' "$LOG" | head -1)
  claim=$(grep -cE 'CLICK-CLAIM|onClick.*start_on_boot|CheckBox.*start_on_boot|claim' "$LOG")
  f0=$(sha256sum "$OUT/frames/frame_000.png" 2>/dev/null | cut -c1-16)
  fN=$(ls "$OUT"/frames/frame_*.png 2>/dev/null | tail -1 | xargs -r sha256sum | cut -c1-16)
  echo "  rc=$rc tgt_settings=[$tgt2] tgt_switch=[$tgt] claims=$claim"
  echo "  faces: f000=$f0 last=$fN"
  echo "  pref after tap: $(pref_state)"
  # RESTART: fresh process, same store — the persisted state must render
  OUT=/tmp/r100_togrestart_$i; LOG=$EV/run_r100_togrestart_$i.console.log; rm -rf "$OUT"
  timeout 170 ./build/miniandroid run --execution-mode real-dalvik \
    --keep-app-data --data-root "$STORE" -o "$OUT" --package jp.takke.cpustats \
    --max-seconds 150 --frames 6 --frame-delay 300 \
    --tap 940,74 > "$LOG" 2>&1
  rrc=$?
  fR=$(ls "$OUT"/frames/frame_*.png 2>/dev/null | tail -1 | xargs -r sha256sum | cut -c1-16)
  echo "  restart rc=$rrc face=$fR (persisted render)"
done
echo "== wall complete"
