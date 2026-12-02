echo "== gates"
cd /home/z/my-project/render100/miniandroid
make build/tests/s703_compound_toggle_law_test build/tests/s647_cpustats_runtime_law_test build/tests/f714_measurespec_law_test >> /home/z/my-project/scripts/r4c_build2.log 2>&1
env MINIANDROID_SYSFS_MODEL=virtual8 timeout 90 ./build/tests/s703_compound_toggle_law_test > /home/z/my-project/scripts/r4c_s703.log 2>&1 || true
tail -1 /home/z/my-project/scripts/r4c_s703.log
env MINIANDROID_SYSFS_MODEL=virtual8 timeout 90 ./build/tests/s647_cpustats_runtime_law_test > /home/z/my-project/scripts/r4c_s647.log 2>&1 || true
tail -1 /home/z/my-project/scripts/r4c_s647.log
env timeout 60 ./build/tests/f714_measurespec_law_test > /home/z/my-project/scripts/r4c_f714.log 2>&1 || true
tail -1 /home/z/my-project/scripts/r4c_f714.log

echo "== confirmation journeys"
export MINIANDROID_WALL_SLEEP=1
export MINIANDROID_SYSFS_MODEL=virtual8
STORE=/tmp/ma_store_r4c
rm -rf "$STORE"
./build/miniandroid install --data-root "$STORE" /tmp/cpustats_26.apk > /dev/null 2>&1
echo "install rc=$?"
for i in 1 2 3; do
  rm -rf /tmp/r4c_main_$i
  timeout 170 ./build/miniandroid run --execution-mode real-dalvik \
    --data-root "$STORE" -o /tmp/r4c_main_$i --package jp.takke.cpustats \
    --max-seconds 150 --frames 4 --frame-delay 300 > /home/z/my-project/scripts/r4c_main_$i.log 2>&1
  echo "main$i rc=$? f003=$(sha256sum /tmp/r4c_main_$i/frames/frame_003.png 2>/dev/null | cut -c1-16) uncaught=$(grep -ci 'uncaught exception' /home/z/my-project/scripts/r4c_main_$i.log || true)"
done
rm -rf /tmp/r4c_config
timeout 170 ./build/miniandroid run --execution-mode real-dalvik \
  --data-root "$STORE" -o /tmp/r4c_config --package jp.takke.cpustats \
  --max-seconds 150 --frames 3 --frame-delay 300 \
  --tap 940,74 > /home/z/my-project/scripts/r4c_config.log 2>&1
echo "config rc=$? f002=$(sha256sum /tmp/r4c_config/frames/frame_002.png 2>/dev/null | cut -c1-16)"
rm -rf /tmp/r4c_toggle
timeout 170 ./build/miniandroid run --execution-mode real-dalvik \
  --data-root "$STORE" -o /tmp/r4c_toggle --package jp.takke.cpustats \
  --max-seconds 150 --frames 8 --frame-delay 300 \
  --tap 940,74 --tap 940,299 > /home/z/my-project/scripts/r4c_toggle.log 2>&1
echo "toggle rc=$? CC=$(grep -c 'event=CHECKED_CHANGED' /home/z/my-project/scripts/r4c_toggle.log || true) CT=$(grep -c 'event=COMPOUND_TOGGLE' /home/z/my-project/scripts/r4c_toggle.log || true) $(grep -oE 'DOWN \(940,299\) target=[0-9]+' /home/z/my-project/scripts/r4c_toggle.log | head -1)"
for f in /tmp/r4c_toggle/frames/frame_00*.png; do echo "  $(basename $f) $(sha256sum $f | cut -c1-16)"; done
rm -rf /tmp/r4c_restart
timeout 170 ./build/miniandroid run --execution-mode real-dalvik \
  --data-root "$STORE" -o /tmp/r4c_restart --package jp.takke.cpustats \
  --max-seconds 150 --frames 6 --frame-delay 300 \
  --tap 940,74 > /home/z/my-project/scripts/r4c_restart.log 2>&1
echo "restart rc=$? last=$(ls /tmp/r4c_restart/frames/frame_*.png 2>/dev/null | tail -1 | xargs -r sha256sum | cut -c1-16)"
PREFS=$STORE/data/data/jp.takke.cpustats/shared_prefs/jp.takke.cpustats_preferences.xml
echo "pref: $(grep -oE 'name="[Ss]tart[Oo]n[Bb]oot" value="[a-z]*"' "$PREFS" 2>/dev/null | head -1)"
echo "== APPLY+VERIFY COMPLETE"
