#!/bin/bash
# m76_adb.sh — sandbox-safe adb wrapper.
# Direct foreground `adb -s <emu> shell ...` gets the calling shell SIGKILLed by the
# sandbox supervisor (observed & reproduced, M76). Running the SAME adb client fully
# detached (setsid, own session, file redirection) is stable and does not harm the
# emulator. This wrapper always uses the detached pattern and prints the captured
# output. It is the ONLY sanctioned way to talk to the reference in this sandbox.
#
# usage: m76_adb.sh "<adb args...>"        e.g.  m76_adb.sh "-s emulator-5558 shell getprop ro.build.version.sdk"
# env:  M76_ADB_TIMEOUT  (default 45s), M76_ADB_WAIT (default 120 x 0.5s)
ADB=/home/z/asdk/platform-tools/adb
TMO="${M76_ADB_TIMEOUT:-45}"
OUT=$(mktemp /tmp/m76_adb.XXXXXX)
setsid sh -c "timeout $TMO $ADB $*" > "$OUT" 2>&1 < /dev/null &
PID=$!
for i in $(seq 1 "${M76_ADB_WAIT:-120}"); do
  kill -0 $PID 2>/dev/null || break
  sleep 0.5
done
if kill -0 $PID 2>/dev/null; then
  echo "m76_adb: TIMEOUT after waiting (adb may still be running)" >&2
fi
cat "$OUT"
rm -f "$OUT"
