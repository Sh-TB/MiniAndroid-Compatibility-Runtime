#!/bin/bash
# r100_wall.sh — RENDER-100 CPU Stats wall on the merged tree
# (origin/main 87a018f0 + W33-W39 lane). Mirrors w39_wall.sh; paths adapted.
set -u
W=/home/z/my-project/render100
EV=/home/z/my-project/download/render100_wall
APK=/tmp/cpustats_26.apk
STORE=/tmp/ma_store_r100
mkdir -p "$EV"
export MINIANDROID_WALL_SLEEP=1
export MINIANDROID_SYSFS_MODEL=virtual8
cd "$W/miniandroid"

PREFS=$STORE/data/data/jp.takke.cpustats/shared_prefs/jp.takke.cpustats_preferences.xml

echo "== binary: $(sha256sum build/miniandroid | cut -c1-16)"
echo "== fresh store install:"
rm -rf "$STORE"
./build/miniandroid install --data-root "$STORE" "$APK" 2>&1 | tail -2
echo "install rc=$?"

run_main () {
  n=$1
  OUT=/tmp/r100_main_$n
  LOG=$EV/run_r100_main_$n.console.log
  rm -rf "$OUT"
  timeout 170 ./build/miniandroid run --execution-mode real-dalvik \
    --data-root "$STORE" -o "$OUT" --package jp.takke.cpustats \
    --max-seconds 150 --frames 4 --frame-delay 300 > "$LOG" 2>&1
  rc=$?
  f0=$(sha256sum "$OUT"/frames/frame_0.png 2>/dev/null | cut -c1-16)
  f3=$(sha256sum "$OUT"/frames/frame_3.png 2>/dev/null | cut -c1-16)
  unc=$(grep -ci 'uncaught exception' "$LOG" || true)
  f689=$(grep -c 'F689-MYLOOPER' "$LOG" || true)
  wake=$(grep -c 'WAKE-FF' "$LOG" || true)
  echo "main$n rc=$rc f000=$f0 f003=$f3 uncaught=$unc f689=$f689 wake=$wake"
}

run_cfg () {
  OUT=/tmp/r100_cfg
  LOG=$EV/run_r100_back_cfg.console.log
  rm -rf "$OUT"
  timeout 170 ./build/miniandroid run --execution-mode real-dalvik \
    --data-root "$STORE" -o "$OUT" --package jp.takke.cpustats \
    --max-seconds 150 --frames 8 --frame-delay 300 \
    --tap 940,74 --back@4 > "$LOG" 2>&1
  echo "config rc=$?"
  for f in "$OUT"/frames/frame_*.png; do
    echo "  $(basename $f): $(sha256sum "$f" | cut -c1-16)"
  done
  echo "  fragISE=$(grep -c 'Fragment already added' "$LOG" || true)"
  echo "  abcvISE=$(grep -c 'ActionBarContextView can only' "$LOG" || true)"
  echo "  uncaught=$(grep -ci 'uncaught exception' "$LOG" || true)"
  echo "  f724=$(grep -c 'F724-PREWALK' "$LOG" || true)"
  echo "  f741=$(grep -c 'F741-CONTAIN' "$LOG" || true)"
}

run_toggle () {
  n=$1
  OUT=/tmp/r100_toggle_$n
  LOG=$EV/run_r100_toggle_$n.console.log
  rm -rf "$OUT"
  timeout 170 ./build/miniandroid run --execution-mode real-dalvik \
    --data-root "$STORE" -o "$OUT" --package jp.takke.cpustats \
    --max-seconds 150 --frames 8 --frame-delay 300 \
    --tap 940,74 --tap 940,299 > "$LOG" 2>&1
  echo "toggle$n rc=$?"
  for f in "$OUT"/frames/frame_*.png; do
    echo "  $(basename $f): $(sha256sum "$f" | cut -c1-16)"
  done
  echo "  pref: $(grep -o 'name="start_on_boot"[^/]*' "$PREFS" 2>/dev/null || grep -o 'start_on_boot[^/]*' "$PREFS" 2>/dev/null || echo ABSENT)"
  echo "  f724=$(grep -c 'F724-PREWALK' "$LOG" || true)"
  echo "  f741=$(grep -c 'F741-CONTAIN' "$LOG" || true)"
  echo "  target=$(grep -o 'target=[0-9]*' "$LOG" | head -2 | tr '\n' ' ')"
}

echo "== main journey x3 =="
run_main 1
run_main 2
run_main 3
echo "== config journey =="
run_cfg
echo "== toggle determinism x2 =="
run_toggle 1
run_toggle 2
echo "== WALL DONE =="
