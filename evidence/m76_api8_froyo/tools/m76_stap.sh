#!/bin/bash
# m76_stap.sh — guest-side touch injection via sendevent on /dev/input/event0.
# The console 'event send' path is dead in headless mode (UI loop never relays),
# so we inject at the kernel evdev level from inside the guest, as root.
# usage: m76_stap.sh tap <x> <y> [hold_ms]
#        m76_stap.sh swipe <x1> <y1> <x2> <y2> [steps] [step_ms]
#        m76_stap.sh key <linux_keycode>   (e.g. 102=MENU, 158=BACK, 232=DPAD_CENTER... use /system/usr/keylayout names)
set -u
MODE="${1:-}"
EV=/dev/input/event0
cmds() { echo "$*"; }

build_tap() {
  local x=$1 y=$2 hold=${3:-120}
  # down, then a couple of 1px moves (Froyo InputReader proved unreliable with
  # down+up only; swipes always worked, so taps now include small moves), then up
  local x2=$((x+1)) y2=$((y+1))
  local c=""
  c="$c sendevent $EV 1 272 1; sendevent $EV 3 0 $x; sendevent $EV 3 1 $y; sendevent $EV 3 24 1; sendevent $EV 0 0 0;"
  c="$c sendevent $EV 3 0 $x2; sendevent $EV 3 1 $y; sendevent $EV 0 0 0;"
  c="$c sendevent $EV 3 0 $x2; sendevent $EV 3 1 $y2; sendevent $EV 0 0 0;"
  c="$c sendevent $EV 3 0 $x; sendevent $EV 3 1 $y; sendevent $EV 0 0 0;"
  c="$c sendevent $EV 1 272 0; sendevent $EV 3 24 0; sendevent $EV 0 0 0"
  echo "$c"
}

build_swipe() {
  local x1=$1 y1=$2 x2=$3 y2=$4 steps=${5:-10} ms=${6:-60}
  local c="sendevent $EV 1 272 1; sendevent $EV 3 0 $x1; sendevent $EV 3 1 $y1; sendevent $EV 3 24 1; sendevent $EV 0 0 0"
  local i x y
  for ((i=1; i<=steps; i++)); do
    x=$(( x1 + (x2 - x1) * i / steps ))
    y=$(( y1 + (y2 - y1) * i / steps ))
    c="$c; sendevent $EV 3 0 $x; sendevent $EV 3 1 $y; sendevent $EV 0 0 0"
  done
  c="$c; sendevent $EV 1 272 0; sendevent $EV 3 24 0; sendevent $EV 0 0 0"
  echo "$c"
}

case "$MODE" in
  tap)   SCRIPT=$(build_tap "$2" "$3" "${4:-120}") ;;
  swipe) SCRIPT=$(build_swipe "$2" "$3" "$4" "$5" "${6:-10}" "${7:-60}") ;;
  key)   SCRIPT="sendevent $EV 1 $2 1; sendevent $EV 0 0 0; sendevent $EV 1 $2 0; sendevent $EV 0 0 0" ;;
  raw)   SCRIPT="$2" ;;
  *) echo "usage: m76_stap.sh tap|swipe|key|raw ..."; exit 1 ;;
esac

/home/z/my-project/scripts/m76_adb.sh "-s emulator-5558 shell \"$SCRIPT\""
