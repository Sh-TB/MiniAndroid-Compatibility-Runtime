# M76 — Android 2.2 (API 8) Froyo Reference Environment

Status: **IMPLEMENTED / TESTED** — one reusable API8 reference, operated solely by the
Main Coder (per the #786 policy update of 2027-01-01).

## 1. Reference identity

| item | value |
|---|---|
| Android version | 2.2 (Froyo), `ro.build.version.release=2.2` |
| API level | `ro.build.version.sdk = 8` |
| Build | `sdk-eng 2.2 FRF91 43546 test-keys` |
| Fingerprint | `generic/sdk/generic/:2.2/FRF91/43546:eng/test-keys` |
| Guest ABI | `armeabi` (ARMv5TEJ, ARM926 — no x86 API8 image exists; the ARM image is the behavioral oracle for pure-DEX apps, per the M76 charter; this authorizes nothing in MiniAndroid) |
| Screen | 320x480, RGB565, density 160 (HVGA skin) |
| System image | `android-2.2_r03.zip` (74,652,366 bytes, SHA-1 `231262c63eefdff8fd0386e9ccfefeb27a8f9202`, branch froyo-release, Google SDK index `platforms;android-8` rev 3) |
| Emulator | classic QEMU1 `emulator64-arm` 25.2.5.0 (SDK Tools r25.2.5; the QEMU2 emulator 37.3.10 rejects classic ARM guests: "CPU Architecture 'arm' is not supported by the QEMU2 emulator") |
| Emulator libs | bundled Qt 5.5 at `tools/lib64/qt/lib` (`LD_LIBRARY_PATH`), headless `-no-window` |
| ADB | platform-tools 37.0.4 (adb 1.0.41), guest adbd = root (`uid=0`), no RSA auth on API8 |
| Console auth | `~/.emulator_console_auth_token` (private; never published) |
| MiniAndroid profile | `MINIANDROID_API_LEVEL=8 MINIANDROID_DENSITY=160 --width 320 --height 480` |

## 2. Boot recipe (reproducible)

```bash
# SDK layout: /home/z/asdk/{emulator(=QEMU2, unused here), platform-tools, platforms/android-8}
# Classic emulator: /home/z/oldtools/tools/emulator64-arm (+ bundled Qt libs)
# AVD: /home/z/avd8/MiniAndroid_API8_ARM (config.ini in this evidence pack)

export ANDROID_SDK_ROOT=/home/z/asdk ANDROID_AVD_HOME=/home/z/avd8 \
       LD_LIBRARY_PATH=/home/z/oldtools/tools/lib64/qt/lib:/home/z/oldtools/tools/lib64
setsid nohup /home/z/oldtools/tools/emulator64-arm @MiniAndroid_API8_ARM \
  -no-window -no-audio -no-boot-anim -no-snapshot -gpu off -port 5558 \
  -show-kernel > boot.log 2>&1 < /dev/null &
```

Boot to launcher: ~2-4 minutes under software TCG (2 host cores, no KVM).
`init.svc.bootanim=stopped` + launcher focused = practical boot-complete
(this eng build does not set `sys.boot_completed`).

## 3. Operational laws discovered (all reproduced)

1. **Sandbox ADB rule**: a foreground `adb -s emulator-5558 shell ...` launched from the
   worker shell gets the whole shell tree SIGKILLed by the sandbox supervisor (reproduced
   3x). The SAME adb client fully detached (`setsid sh -c 'adb ...'` with file
   redirection) is stable and never harms the emulator. ALL reference interaction goes
   through `tools/m76_adb.sh`, which enforces the detached pattern.
2. **Headless framebuffer**: in `-no-window` mode QEMU1 never latches the goldfish fb
   (`goldfish_fb_pan_display: timeout waiting for base update` floods; fb0 device RAM is
   never written). Windowed mode hangs pre-QEMU in this sandbox (both Xvfb and Qt
   offscreen). Therefore the composited screen does not exist host-side.
3. **Reference screenshots = gralloc surface extraction**: the app's own window buffers
   DO exist in guest RAM. As root: `/proc/<pid>/pagemap` -> PFNs -> per-page `/dev/mem`
   reads -> LE-RGB565 (or 32bpp) decode. `tools/m76_refshot.py` automates this; every
   screenshot in this evidence pack was VLM-verified for content.
4. **Headless touch device is absent**: the goldfish events device declares
   `EV=EV_SYN|EV_KEY|EV_ABS` but its ABS bitmap has NO ABS_X/ABS_Y, so
   kernel-injected touch coordinates are dropped by InputReader (sendevent taps never
   reach apps). Keys DO work (`input keyevent`).
5. **Touch injection = monkey script mode**: `monkey -f script.txt -v N` runs as the
   shell uid and injects through `IWindowManager.injectPointerEvent` (INJECT_EVENTS is
   signature-level; an instrumentation app cannot hold it — proven by the
   `tools/pointer_injector` experiment, which fails with SecurityException and is kept
   as evidence). Script format: header `type= raw events / count= / speed= / start data >>`
   then `DispatchPointer(downTime,eventTime,action,x,y,pressure,size,metaState,xPrec,yPrec,device,edgeFlags)`
   with action 0=DOWN 1=UP 2=MOVE, plus `UserWait(ms)`.
6. **Rotation**: apps that force landscape (SolitaireCG) rotate the whole display; the
   rotation persists after they close. Portrait apps launched afterwards inherit the
   stale rotation and render through compatibility mode (broken input mapping) until
   HOME restores portrait.
7. **First-run tutorial tips** on the Froyo launcher consume taps (one per tip).

## 4. Serialized reference-test controller

The Main Coder operates the only emulator session. Ordinary coders submit reference-test
requests via GitHub Issues (APK identity, SHA-256, scenario, requested evidence); the
Main Coder executes them through the tool set in `tools/` in first-come order and
publishes results to the requesting issue. No ADB credentials leave this environment
(#786 policy, 2027-01-01).

## 5. Tool set (this pack, `tools/`)

| tool | purpose |
|---|---|
| `m76_adb.sh` | sandbox-safe detached adb wrapper (the ONLY sanctioned adb path) |
| `m76_console.py` | authenticated emulator-console client |
| `m76_refshot.py` | reference "screenshot": gralloc surface extraction + decode |
| `m76_pagemap_dump.py` / `m76_dump_region.py` | pagemap -> /dev/mem region extraction |
| `m76_tap.py` / `m76_stap.sh` | console/evdev input (historical; superseded by monkey) |
| `pointer_injector/` | instrumentation-app experiment (SecurityException evidence) |
