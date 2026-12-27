# M59 — S637/S638 LANDED: the IME picker plane + the flatbuffer byte plane (issue #637)

## What was delivered (all on main, this wave)

Simple Keyboard 5.4.9 (`com.simplemobiletools.keyboard`, release asset
`keyboard-fdroid-release.apk`, sha256
`206c9143baec6502591f077f52353a3f8a6ceb572f794233f305a3bfa646d1bb`,
vc 24, pure DEX — the exact issue pin, verified before any runtime claim).

### The live roots (measured on pristine M58 main, run m59/s637_pristine)

1. `[EXP093-SVC] getSystemService("user") → null (unknown service)` → the
   commons `Ll3/g;.p` Kotlin cast threw
   `null cannot be cast to non-null type android.os.UserManager` → the
   NPE unwound `Laa/v;.A0` ← `App.onCreate` to the APP-BOUNDARY
   (crash.log errors 3/3 = this one family).
2. `InputMethodManager.getEnabledInputMethodList()` answered null (no law
   anywhere in the runtime) → Kotlin
   `getEnabledInputMethodList(...) must not be null` NPE at
   `Lp6/m;.x` from `SplashActivity.onCreate`.
3. Past those: `InputStream.skip` absent → the emoji2 sfnt walk
   (`Ly3/z;.f` skip-exactly loop) threw
   `IOException: Skip didn't move at least 1 byte forward`.
4. Past that: the flatbuffer metadata reads were all served by the
   RELATIVE ByteBuffer reader (the indexed `getInt(int)`/`getShort(int)`
   forms had no law) + the ByteOrder ordinals were INVERTED in the
   materialization → garbage sequence lengths → the emoji prefix-trie
   recursion `Ly3/c0;.a` ran to the 2048 frame-depth guard (32 crash
   errors) — **the exact "depth 2047" frontier the S637 receipt
   recorded as S638**.

### The laws (7 families, all in the ACTIVE split TUs)

| Law | Site | Content |
|---|---|---|
| F-SVC-USER | dalvik_bridge_domain_app_runtime_p3.cpp (EXP093 maps, both views) + dalvik_opcodes_invoke.cpp (R339 maps, both views) | AOSP `Context.USER_SERVICE = "user"` → `Landroid/os/UserManager;` (the F-C4-542 never-null row family) |
| F-USERMGR | dalvik_bridge_domain_ui_graphics.cpp (next to PowerManager) | `isUserUnlocked` → true (the running user of a booted device); `isSystemUser/isDemoUser/isUserAdmin` → false; `getSerialNumber` → 0 |
| F-IME-LIST | dalvik_bridge_domain_ui_graphics.cpp | the picker plane: `getEnabledInputMethodList`/`getInputMethodList` → a NON-NULL empty ArrayList (the honest no-IME virtual device; the app then redirects — the issue's expected no-IME behavior); `showSoftInput`/`hideSoftInputFromWindow` → false; `isActive` → false; `showInputMethodPicker`/`restartInput`/`updateSelection`/`updateExtractedText`/`updateCursorAnchorInfo` → void. The IME service itself (InputMethodService binding) stays the issue's SEPARATE milestone — not modeled |
| F-SKIP-STREAM | dalvik_engine_invoke.cpp (the K-34 invoke-layer law, the app's real path) + dalvik_bridge_domain_io_lang.cpp (the bridge-path arm) | `InputStream.skip(J)J`: skip `min(n, remaining)` on the resolved asset stream, answer a **WIDE long** (the measured root: an INT32 return is zeroed by `MOVE_RESULT_WIDE` — that truncation WAS the "Skip didn't move" IOException); negative n → IllegalArgumentException; unregistered stream → honest 0 |
| F-BB-SHORT | dalvik_bridge_domain_ui_graphics.cpp | `getShort()` — the 2-byte get (was absent; only putShort existed), sign-extended, relative AND indexed |
| F-BB-ARRAY | dalvik_bridge_domain_ui_graphics.cpp | `array()`/`hasArray()` (the OpenJDK heap-buffer contract: wrap/allocate array-backed, allocateDirect array-less with the honest UnsupportedOperationException); `allocate(n)` mints the real backing byte[] |
| F-BB-ARRAY-READ | dalvik_bridge_domain_ui_graphics.cpp (buf_byte_read/write + get_wide/put_wide) | the backing-array hop: wrap'd/allocated buffers read AND write through the array (zero-fill for absent slots); assembly per `__bb_order__` |
| F-BB-INDEXED-GET (S638) | dalvik_bridge_domain_ui_graphics.cpp | `getInt(int)`/`getShort(int)`/`getLong(int)` read AT the index WITHOUT advancing position — the flatbuffer generated-code idiom (every emoji2 metadata read is indexed) |
| ByteOrder ordinal fix (S638) | dalvik_opcodes.cpp | the materialization stored LITTLE_ENDIAN→0/BIG_ENDIAN→1 (inverted) while the buffer convention is 0=BIG_ENDIAN; nothing read the field before the S638 order-aware get family, so the inversion was invisible — now the OpenJDK ordinals (BIG 0 / LITTLE 1, matching the S108 ROOT-022 int table) |
| Buffer-declared algebra (S638) | dalvik_bridge_domain_ui_graphics.cpp gate | `Ljava/nio/Buffer;->position` (both overloads) on a ByteBuffer receiver reaches the SAME law (the emoji2 reader invokes the algebra through the declared superclass) |
| F-DIALOG-OUTSIDE-TAP (S638) | dialog_shadow.{h,cpp} + execution_engine.cpp (the F117 tap gate) | `setCancelable`/`setCanceledOnTouchOutside` STORE the flag (was identity-dropped); the outside-touch cancel law: a tap outside every showing dialog frame cancels the topmost cancelable dialog (cancel() semantics + the W20-K exactly-once callbacks) and CONSUMES the gesture (AOSP FLAG_WATCH_OUTSIDE_TOUCH) |

## Verification (all on the rebuilt binary)

### The target protocol (the issue's §4)

1. **Main screen renders via ViewBinding** — REAL_APP_CONTENT, face
   `b8970a37b04b65cb`, **3 cold relaunches byte-identical** (r1=r2=r3,
   runs m59/s637_r1..r3).
2. **Crash errors 3 → 0** (pristine m59/s637_pristine = 3, all the
   UserManager family; patched m59/s638_p2 = **Total Errors: 0**).
3. **The emoji metadata walk performs REAL reads**: 16 `[S637-SKIP]`
   ops over the real 10,530,840-byte NotoColorEmojiCompat.ttf (the sfnt
   table-directory walk), 400+ `[S638-BB]` buffer ops (allocate →
   array() → order(LITTLE_ENDIAN) → indexed getInt/getShort ×395+), the
   flatbuffer root/table/vtable chain, and the trie construction runs
   real `SparseArray` get/put cycles from `Ly3/c0;.a` with REAL
   insertion patterns — **0 errors, no depth-guard unwind**.
4. **The IME picker plane**: `getEnabledInputMethodList()` from
   `MainActivity.onResume` → empty non-null List (the app's own no-IME
   redirect path runs: the commons enable-keyboard dialog).
5. **Tap change-keyboard row**: the app's no-IME dialog covers the row
   (correct app behavior); with the new outside-tap law,
   `--tap 540,1500` dismisses it
   (`[S638-OUTSIDE-TAP] → cancel() + dismiss`), then
   `--tap 200,224` → `target=13626`,
   `"click_dispatched":true` (PerformClick), the handler runs, 0 errors
   (run m59/s637_tap9).
6. **IME panel** — separate milestone per the issue's acceptance;
   honestly NOT attempted.

### Gates (16 anchors + hashlaw2 + FT-21) — ZERO new drift

**14/14 faces byte-identical to the M57c actuals**
(m59/gates.log vs run/m58/m57c_gates_faces.txt — including the 6
documented script-pin DRIFT candidates which all match the M57c ACTUAL
faces: anothermon10, slot5, tripeaks4, dooz23, diceroller1), hashlaw2
**7/7 PASS**, FT-21 ctor-fields **survived**. The 5 script pins remain
the documented re-baseline candidates.

### Battery

Member #118 `s637_ime_byteplane_law_test` — **56/56 checks PASS**
(registered in TEST_LAW). Full battery result: the M59 session run
(118 members; resumable runner `scripts/m59_battery.sh`, artifacts
`run/m59/battery/`) — result recorded in the session commit message
and the SESSION_STATE handoff.

### The post-rebuild re-verification (the session-interruption recovery)

The session that produced the laws died before landing; the recovery
session found the source tree 1 edit ahead of the built binary
(`dalvik_bridge_domain_io_lang.cpp` 08:37 vs binary 08:24). Per the
no-unverified-claim rule the whole chain was REDONE on the fully
rebuilt binary (sha16 `384f844ae353fde3`):

- r1=r2=r3 face `b8970a37b04b65cb`, `Total Errors: 0` each
  (`run/m59/reverify/`), the tap run face `ddf0b6508b476633`
  byte-identical to the pre-rebuild evidence, with
  `[S638-OUTSIDE-TAP] tap (540,1500) outside dialog frame (80,936
  920x48) → cancel() + dismiss` + `[G06-TOKEN]
  {"callback":"PerformClick","click_dispatched":true,"target_view_id":13626}`
  both reproduced.
- The env-gated BB receipt run (`MINIANDROID_S638_BB=1`,
  `run/m59/reverify_bb/`): **exactly 400 [S638-BB]** buffer ops +
  **16 [S637-SKIP]** ops, `Total Errors: 0`, same face.
- Gates re-run on the rebuilt binary (`run/m59/gates2.log`): the
  16-line block **byte-identical** to the pre-rebuild gates.log
  (14/14 anchors vs the M57c actuals — the 5 script-pin DRIFTs all
  match the M57c ACTUAL faces — hashlaw2 7/7, FT-21 survived).

## Honest remaining frontier (recorded)

- The commons enable-keyword dialog renders with an EMPTY decor
  (rows=0 — the app-constructed Dialog subclass's custom-view content
  never materialized in the DialogShadow decor tree). The dialog shows,
  is dismissible (the new outside-tap law), and its dismissal unblocks
  the row — but its title/message/buttons are the next layer (the
  DEX-subclass Dialog custom-view plane).
- The IME service milestone (InputMethodService binding /
  onStartInput / InputConnection) — per the issue: separate, not
  blocking.

## Reproducibility

- Build: `cd miniandroid && make -j2 all` (clean, 0 errors).
- Target runs: `bash` the commands recorded above (apk in the cache at
  `com.simplemobiletools.keyboard_24.apk`).
- Gates: `bash /home/z/my-project/scripts/m59_gates.sh`.
- Battery member: `make build/tests/s637_ime_byteplane_law_test && ./build/tests/s637_ime_byteplane_law_test`.
