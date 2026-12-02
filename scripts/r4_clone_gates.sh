#!/bin/bash
# r4_clone_gates.sh — Stage 7: build the imported clone (no lane dir) and
# re-run the decisive gates there: build, s647, f714, main-journey faces.
set -u
cd /tmp/audit_clone/miniandroid
M=/home/z/my-project/scripts
make -j2 all > "$M/r4_clone_build.log" 2>&1
rc=$?
BIN=$(sha256sum build/miniandroid 2>/dev/null | cut -c1-16)
echo "BUILD_RC=$rc binary=$BIN"
make build/tests/s703_compound_toggle_law_test build/tests/s647_cpustats_runtime_law_test build/tests/f714_measurespec_law_test >> "$M/r4_clone_build.log" 2>&1
echo "TESTS_RC=$?"
env MINIANDROID_SYSFS_MODEL=virtual8 timeout 90 ./build/tests/s703_compound_toggle_law_test > "$M/r4_clone_s703.log" 2>&1
tail -1 "$M/r4_clone_s703.log"
env MINIANDROID_SYSFS_MODEL=virtual8 timeout 90 ./build/tests/s647_cpustats_runtime_law_test > "$M/r4_clone_s647.log" 2>&1
tail -1 "$M/r4_clone_s647.log"
env timeout 60 ./build/tests/f714_measurespec_law_test > "$M/r4_clone_f714.log" 2>&1
tail -1 "$M/r4_clone_f714.log"
export MINIANDROID_WALL_SLEEP=1
export MINIANDROID_SYSFS_MODEL=virtual8
STORE=/tmp/ma_store_r4clone
rm -rf "$STORE"
./build/miniandroid install --data-root "$STORE" /home/z/my-project/download/render100_assets/cpustats_26.apk > /dev/null 2>&1
echo "install rc=$?"
rm -rf /tmp/r4clone_main
timeout 170 ./build/miniandroid run --execution-mode real-dalvik \
  --data-root "$STORE" -o /tmp/r4clone_main --package jp.takke.cpustats \
  --max-seconds 150 --frames 4 --frame-delay 300 > "$M/r4_clone_main.log" 2>&1
echo "main rc=$?"
echo "f000=$(sha256sum /tmp/r4clone_main/frames/frame_000.png 2>/dev/null | cut -c1-16)"
echo "f003=$(sha256sum /tmp/r4clone_main/frames/frame_003.png 2>/dev/null | cut -c1-16)"
echo "uncaught=$(grep -ci 'uncaught exception' "$M/r4_clone_main.log" || true)"
echo "== CLONE GATES DONE"
