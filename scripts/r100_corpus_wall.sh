#!/bin/bash
# r100_corpus_wall.sh — RENDER-100 CORPUS-X: pixel-determinism wall across the
# full canonical APK corpus on the RENDER-100 tree (final binary
# 44f2b2a205c87bda). Uniform protocol per APK:
#   install (fresh store) -> launch -> settle (6 frames @300ms)
#   -> x3 INDEPENDENT runs -> sha256 every frame per run
# Verdict per APK: DETERMINISTIC x3 (every frame hash equal across runs) or
# DIVERGENT (root-cause required). Receipts per run: rc, uncaught, ISE counts.
set -u
W=/home/z/my-project/render100
EV=/home/z/my-project/download/render100_corpus
APKDIR=/home/z/my-project/upload/canonical_apks
mkdir -p "$EV"
export MINIANDROID_WALL_SLEEP=1
export MINIANDROID_SYSFS_MODEL=virtual8
cd "$W/miniandroid"
OUTRES="$EV/corpus_results.txt"
: > "$OUTRES"
echo "binary: $(sha256sum build/miniandroid | cut -c1-16)" >> "$OUTRES"

run_one () { # $1 apk path, $2 run number, $3 outdir base, $4 store, $5 pkg
  local apk="$1" n="$2" base="$3" store="$4" pkg="$5"
  rm -rf "/tmp/cx_$base"
  rm -rf "$store"
  ./build/miniandroid install --data-root "$store" "$apk" > "/tmp/cx_${base}_r${n}_inst.log" 2>&1
  timeout 150 ./build/miniandroid run --execution-mode real-dalvik \
    --data-root "$store" -o "/tmp/cx_$base" \
    --package "$pkg" \
    --max-seconds 90 --frames 6 --frame-delay 300 \
    > "/tmp/cx_${base}_r$n.log" 2>&1
  echo "$?"
}

for apk in "$APKDIR"/*.apk; do
  name=$(basename "$apk" .apk)
  store="/tmp/cx_store_$name"
  echo "=== $name" >> "$OUTRES"
  rm -rf "$store"
  ./build/miniandroid install --data-root "$store" "$apk" > "/tmp/cx_${name}_inst.log" 2>&1
  irc=$?
  echo "install rc=$irc" >> "$OUTRES"
  pkg=$(grep -oE '"package": "[^"]+"' "/tmp/cx_${name}_inst.log" 2>/dev/null | head -1 | cut -d'"' -f4)
  [ -z "$pkg" ] && pkg=$(grep -oE "package name='[^']+'" "/tmp/cx_${name}_inst.log" 2>/dev/null | head -1 | cut -d"'" -f2)
  echo "pkg=$pkg" >> "$OUTRES"
  if [ -z "$pkg" ]; then echo "VERDICT $name: NO-PKG" >> "$OUTRES"; continue; fi
  # x3 independent runs
  ok=1
  for r in 1 2 3; do
    rc=$(run_one "$apk" "$r" "${name}_$r" "$store" "$pkg")
    echo "run$r rc=$rc" >> "$OUTRES"
    u=$(grep -ci "uncaught exception" "/tmp/cx_${name}_$r.log" || true)
    ise=$(grep -c "IllegalStateException" "/tmp/cx_${name}_$r.log" || true)
    echo "run$r uncaught=$u ISE=$ise" >> "$OUTRES"
    [ "$rc" != "0" ] && ok=0
    if [ -d "/tmp/cx_${name}_$r/frames" ]; then
      for f in /tmp/cx_${name}_$r/frames/frame_*.png; do
        b=$(basename "$f")
        echo "run$r $b $(sha256sum "$f" | cut -c1-16)" >> "$OUTRES"
      done
    else
      echo "run$r NO-FRAMES" >> "$OUTRES"; ok=0
    fi
  done
  # determinism verdict: compare per-frame hashes across the 3 runs
  verdict=DETERMINISTIC
  for b in frame_000 frame_001 frame_002 frame_003 frame_004 frame_005; do
    h1=$(grep "run1 $b " "$OUTRES" | tail -1 | awk '{print $3}')
    h2=$(grep "run2 $b " "$OUTRES" | tail -1 | awk '{print $3}')
    h3=$(grep "run3 $b " "$OUTRES" | tail -1 | awk '{print $3}')
    if [ -n "$h1" ] && { [ "$h1" != "$h2" ] || [ "$h1" != "$h3" ] || [ -z "$h2" ] || [ -z "$h3" ]; }; then
      verdict="DIVERGENT@$b"
    fi
  done
  [ "$ok" = "0" ] && [ "$verdict" = "DETERMINISTIC" ] && verdict="RC-FAIL"
  echo "VERDICT $name: $verdict" >> "$OUTRES"
done
echo "CORPUS-X WALL COMPLETE" >> "$OUTRES"
grep -E "^VERDICT" "$OUTRES"
