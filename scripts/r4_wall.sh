#!/bin/bash
# r4_wall.sh — R4 AUDIT CPU Stats acceptance wall on the recovered RENDER-100
# lane (rebuilt tree). Lanes: 0 prefs-init, 1 main x3 (THE golden anchor),
# 2 config journey, 3 toggle x3 with persistence + restart render.
# All outputs under download/render100_audit_r4/ (nothing pre-existing is
# touched). The surviving r100_* records are NOT overwritten.
set -u
W=/home/z/my-project/render100
EV=/home/z/my-project/download/render100_audit_r4/wall
APK=/home/z/my-project/download/render100_assets/cpustats_26.apk
STORE=/tmp/ma_store_r4
mkdir -p "$EV/frames"
export MINIANDROID_WALL_SLEEP=1
export MINIANDROID_SYSFS_MODEL=virtual8
cd "$W/miniandroid"

PREFS=$STORE/data/data/jp.takke.cpustats/shared_prefs/jp.takke.cpustats_preferences.xml

pref_raw() { grep -o '<boolean[^>]*>' "$PREFS" 2>/dev/null || echo NO-PREFS-FILE; }

save_frames() {  # $1 outdir, $2 tag
  for f in "$1"/frames/frame_*.png; do
    [ -f "$f" ] && cp "$f" "$EV/frames/${2}_$(basename "$f")"
  done
}

hash_all() {  # $1 outdir
  for f in "$1"/frames/frame_*.png; do
    [ -f "$f" ] && echo "  $(basename "$f"): $(sha256sum "$f" | cut -c1-16)"
  done
}

echo "== binary: $(sha256sum build/miniandroid | cut -c1-16)"
echo "== apk sha256: $(sha256sum "$APK" | cut -c1-16)"
echo "== fresh store install:"
rm -rf "$STORE"
./build/miniandroid install --data-root "$STORE" "$APK" 2>&1 | tail -2
echo "install rc=$?"

run_main () {
  n=$1
  OUT=/tmp/r4_main_$n
  LOG=$EV/run_r4_main_$n.console.log
  rm -rf "$OUT"
  timeout 170 ./build/miniandroid run --execution-mode real-dalvik \
    --data-root "$STORE" -o "$OUT" --package jp.takke.cpustats \
    --max-seconds 150 --frames 4 --frame-delay 300 > "$LOG" 2>&1
  rc=$?
  f0=$(sha256sum "$OUT"/frames/frame_000.png 2>/dev/null | cut -c1-16)
  f3=$(sha256sum "$OUT"/frames/frame_003.png 2>/dev/null | cut -c1-16)
  unc=$(grep -ci 'uncaught exception' "$LOG" || true)
  echo "main$n rc=$rc f000=$f0 f003=$f3 uncaught=$unc"
  echo "  model: $(grep -oE '1425000|scaling_cur_freq[^ ]*|45%' "$LOG" | sort | uniq -c | tr '\n' ' ' | head -c 200)"
  echo "  binder: IUsageUpdateService=$(grep -c 'IUsageUpdateService' "$LOG") IUsageUpdateCallback=$(grep -c 'IUsageUpdateCallback' "$LOG") attachInterface=$(grep -c 'attachInterface' "$LOG") COMPOUND_TOGGLE=$(grep -c 'COMPOUND_TOGGLE' "$LOG") CHECKED_CHANGED=$(grep -c 'CHECKED_CHANGED' "$LOG")"
  save_frames "$OUT" "main$n"
}

run_cfg () {
  OUT=/tmp/r4_cfg
  LOG=$EV/run_r4_back_cfg.console.log
  rm -rf "$OUT"
  timeout 170 ./build/miniandroid run --execution-mode real-dalvik \
    --data-root "$STORE" -o "$OUT" --package jp.takke.cpustats \
    --max-seconds 150 --frames 8 --frame-delay 300 \
    --tap 940,74 --back@4 > "$LOG" 2>&1
  echo "config rc=$?"
  hash_all "$OUT"
  echo "  fragISE=$(grep -c 'Fragment already added' "$LOG" || true)"
  echo "  abcvISE=$(grep -c 'ActionBarContextView can only' "$LOG" || true)"
  echo "  uncaught=$(grep -ci 'uncaught exception' "$LOG" || true)"
  echo "  f724=$(grep -c 'F724-PREWALK' "$LOG" || true)"
  echo "  f741=$(grep -c 'F741-CONTAIN' "$LOG" || true)"
  save_frames "$OUT" "cfg"
}

run_cfg_prefinit () {
  OUT=/tmp/r4_prefs_init
  rm -rf "$OUT"
  timeout 170 ./build/miniandroid run --execution-mode real-dalvik \
    --data-root "$STORE" -o "$OUT" --package jp.takke.cpustats \
    --max-seconds 150 --frames 5 --frame-delay 300 \
    --tap 940,74 > "$EV/run_r4_prefs_init.console.log" 2>&1
  echo "prefs-init rc=$?"
  echo "  prefs after init: $(pref_raw)"
  save_frames "$OUT" "prefsinit"
}

run_toggle () {
  n=$1
  OUT=/tmp/r4_toggle_$n
  LOG=$EV/run_r4_toggle_$n.console.log
  rm -rf "$OUT"
  timeout 170 ./build/miniandroid run --execution-mode real-dalvik \
    --keep-app-data --data-root "$STORE" -o "$OUT" --package jp.takke.cpustats \
    --max-seconds 150 --frames 8 --frame-delay 300 \
    --tap 940,74 --tap 940,299 > "$LOG" 2>&1
  rc=$?
  echo "toggle$n rc=$?"
  hash_all "$OUT"
  echo "  prefs after tap: $(pref_raw)"
  echo "  COMPOUND_TOGGLE=$(grep -c 'COMPOUND_TOGGLE' "$LOG" || true) CHECKED_CHANGED=$(grep -c 'CHECKED_CHANGED' "$LOG" || true)"
  echo "  target=$(grep -o 'DOWN (940,299) target=[0-9]*' "$LOG" | head -1)"
  echo "  uncaught=$(grep -ci 'uncaught exception' "$LOG" || true) f724=$(grep -c 'F724-PREWALK' "$LOG" || true) f741=$(grep -c 'F741-CONTAIN' "$LOG" || true)"
  save_frames "$OUT" "tog$n"
  # RESTART: fresh process, same store — persisted state must render
  OUT=/tmp/r4_togrestart_$n; LOG=$EV/run_r4_togrestart_$n.console.log; rm -rf "$OUT"
  timeout 170 ./build/miniandroid run --execution-mode real-dalvik \
    --keep-app-data --data-root "$STORE" -o "$OUT" --package jp.takke.cpustats \
    --max-seconds 150 --frames 6 --frame-delay 300 \
    --tap 940,74 > "$LOG" 2>&1
  rrc=$?
  fR=$(ls "$OUT"/frames/frame_*.png 2>/dev/null | tail -1 | xargs -r sha256sum | cut -c1-16)
  echo "  restart rc=$rrc last_face=$fR (persisted render)"
  echo "  prefs after restart: $(pref_raw)"
  save_frames "$OUT" "togrestart$n"
}

echo "== lane 0: config-open first to materialize prefs (fresh store)"
run_cfg_prefinit
echo "== lane 1: main journey x3 (THE anchor 59c1c1c6fcd684e0)"
run_main 1
run_main 2
run_main 3
echo "== lane 2: config journey (one-copy face 84bc01df002e6f6c)"
run_cfg
echo "== lane 3: toggle x3 with persistence + restart"
run_toggle 1
run_toggle 2
run_toggle 3
echo "== final prefs: $(pref_raw)"
echo "== R4 WALL DONE =="
