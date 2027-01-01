# M76 — API 8 Froyo Foundation Campaign Record

**Role:** Main Coder (designated by the repository owner, #728).
**Charter:** Android 2.2/API 8 is the first compatibility target; three real applications
(Frozen Bubble, SolitaireCG 3.4.1, OpenSudoku 2.5.2) must actually run; strict Phase A-D
order; the Android 4.4 campaign is explicitly deferred until Phase D passes.

## Phase A — the API8 reference (IMPLEMENTED / TESTED)

See `REFERENCE_ENVIRONMENT.md` for the full identity, boot recipe and operational laws.
Verified live: `ro.build.version.sdk=8`, `release=2.2`, fingerprint
`generic/sdk/generic/:2.2/FRF91/43546:eng/test-keys`, guest ABI `armeabi`, 320x480@160,
boot animation stopped, launcher up, root ADB, authenticated console, reproducible
screenshot extraction (gralloc surface forensics) and reproducible touch injection
(monkey script mode). The existing API19 reference evidence (#811) is preserved
untouched; its SDK directory no longer exists in the current sandbox, so no second copy
was downloaded (per the charter's "do not download another copy unnecessarily").

## APK provenance (exact same SHA-256 on reference and MiniAndroid)

| app | package | version | SHA-256 |
|---|---|---|---|
| Frozen Bubble | `org.jfedor.frozenbubble` | versionCode 11, minSdk 2 | `fababf48eafa5e45d084c7e0ba6ec8a11ebb5617a713bc12d9a0ca95933bedef` |
| SolitaireCG | `net.sourceforge.solitaire_cg` | 3.4.1 (3041), targetSdk 4 | `d4afb74d28680712d771181a696d5fec42cc13e5c55f0da546151f6a8c4244c6` |
| OpenSudoku | `org.moire.opensudoku` | 2.5.2 (20180507), minSdk 8 | `a874f3c9abc7a91dc7d74bbd9bfe74b18a14e3e3ee997f329675e1c37db755bc` |

## Phase B — differential execution (reference vs MiniAndroid mainline @ API_LEVEL=8)

Binary: `5a480fcd6d7528ae1137801a1c9aa02d915dacda` (main), then the F-M76-901 candidate
`d83a71f0b6560b83…`. Verdict vocabulary: PARSE / INSTALL / LAUNCH / RENDER /
INTERACTION / PERSISTENCE / FULL_EXECUTION.

### APP-01 Frozen Bubble

| stage | reference (API8) | MiniAndroid main | MiniAndroid + F-M76-901 |
|---|---|---|---|
| PARSE/INSTALL/LAUNCH | OK (pid, focus, `Displayed`) | OK (stages 1-12 PASSED) | OK |
| RENDER | FULL playfield: HUD, 4-5 bubble rows, penguin launcher (VLM-verified) | `DEFAULT_BACKGROUND_ONLY`, `app_draw_ops=0` | unchanged (still blocked, see root cause) |
| INTERACTION | DPAD CENTER fired a shot; red bubble ATTACHED to the cluster; loaded bubble advanced red->green (VLM-verified pair) | tap ran, no app state change | unchanged |
| PERSISTENCE/lifecycle | process kill -> relaunch -> `Displayed 408 ms`, fresh level-1 renders (VLM-verified) | n/a (blocked at render) | unchanged |

**First divergence (MiniAndroid side):** `org.jfedor.frozenbubble.GameView extends
android.view.SurfaceView`; its `GameThread.run()` loop is gated by `surfaceOK()`.
Chain of evidence:
1. `android.view.Surface.isValid()` was unhandled -> returned false -> **F-M76-901** now
   implements the AOSP law (a Surface token minted from an attached view's holder is
   valid). Census shows the call now resolved (91306 -> 91310 IMPLEMENTED).
2. `F-NEW-164` surface lifecycle dispatch works: the engine executed
   `GameView.surfaceCreated` (7 insns) -> `setSurfaceOK(true)` (10 insns) — verified in
   the verbose engine trace.
3. **Remaining blocker:** the SLEEP-YIELD thread-drain model never re-evaluates the
   loop condition after the suspended `sleep()`: `surfaceOK()` is invoked exactly ONCE
   (before `surfaceCreated` lands); every later re-drain suspends at the same `sleep()`
   again without revisiting the `while` back-edge. `lockCanvas`/`doDraw` are therefore
   never reached. This is an engine thread-model law (R-NEW-345 family), precisely
   captured in `miniandroid/frozenbubble/mini_fb_engine_trace.log`.

### APP-02 SolitaireCG 3.4.1

| stage | reference (API8) | MiniAndroid main |
|---|---|---|
| PARSE/INSTALL/LAUNCH | OK (`Start proc`, `Displayed 598 ms`) | OK (stages PASSED) |
| RENDER (first state) | splash text screen ("TIP: Long press ^ ...") | **SAME splash state** — `REAL_APP_CONTENT` verdict, app_ops=6 (differential parity for the launch state) |
| RENDER (game board) | DPAD CENTER dismisses splash + deals: full Klondike board (stock badge 21, waste, 4 foundations, 7 columns, timer) | **divergence D2**: `--tap 160,240` does not dismiss the splash (frame identical, non_default 1568 -> 1568). The MODE_TEXT down/up dismissal law is not reached by the runner's tap pipeline (sibling pass-through / custom-View onTouchEvent path) |
| INTERACTION (card move) | monkey-script drag 2h -> 3c: **legal move executed** (VLM-verified pair) | blocked behind D2 |
| UNDO | BACK key: card returned to source column (VLM-verified) | blocked behind D2 |
| PERSISTENCE | HOME -> onStop saves; relaunch restores board + elapsed timer (34:22 read on restore, VLM-verified) | blocked behind D2 |

### APP-03 OpenSudoku 2.5.2

| stage | reference (API8) | MiniAndroid main |
|---|---|---|
| PARSE/INSTALL/LAUNCH | OK | OK |
| RENDER (folder list) | clean list: Easy/Medium/Hard, "30 puzzles (30 unsolved)", title bar | **divergence D3**: `REAL_APP_CONTENT` (list items ARE drawn) but the layout is broken — Easy/Medium/Hard text drawn on top of the title bar, overlapping, no subtitles (VLM-verified). ListView row layout/positioning law needed. |
| RENDER (puzzle) | full 9x9 grid, 36 givens, selection highlight, timer | blocked behind D3 |
| INTERACTION | folder tap -> puzzle list (grid thumbnails) -> puzzle tap -> grid; hw-key digit '1' placed (teal user color); matching-digit highlighting on selecting a '2' | blocked behind D3 |
| PENCIL MARKS | **OBSERVED reference limitation**: the app's IMPopup keypad window opens but never draws on the real Froyo reference (its surface has no content; the MENU panel also does not render). Not a MiniAndroid defect. | n/a |
| PERSISTENCE | kill -> relaunch -> same puzzle restored, timer resumed (18:41); the hw-key-entered cell value did NOT persist (observed app behavior on the reference) | blocked behind D3 |

## Phase C — generic fixes

* **F-M76-901** (implemented, this PR): `SurfaceViewShadow` claims `Landroid/view/Surface;`
  and `Surface.isValid()` answers `true` for the tokens the runtime itself mints from an
  attached view's holder. AOSP-grounded, 6 lines + registry entry.
* Documented follow-ups (exact first divergences, no package-specific shortcuts):
  - **F-M76-902 (candidate)**: SLEEP-YIELD drain must re-evaluate the suspended loop's
    condition after `sleep()` returns (game-thread while-loops currently freeze).
  - **F-M76-903 (candidate)**: runner tap pipeline must pass unconsumed touches to
    underlying siblings (SolitaireCG MODE_TEXT dismissal).
  - **F-M76-904 (candidate)**: ListView row layout/positioning (OpenSudoku folder list).

## Phase D — regression and integration

* Corpus regression on the F-M76-901 binary at the default profile:
  `com.willie.mancala_12` SUCCESS, `com.farmerbb.notepad_122` SUCCESS (known-good
  verdicts preserved).
* API8 profile regression: all three M76 apps run to the same stage ceilings documented
  above (no regressions from the fix).
* Main rebuilt and reverified after integration (see PR).

## Verdict summary

| app | PARSE | INSTALL | LAUNCH | RENDER | INTERACTION | PERSISTENCE | FULL_EXECUTION |
|---|---|---|---|---|---|---|---|
| Frozen Bubble (ref) | PASS | PASS | PASS | PASS | PASS | PASS* | PASS |
| Frozen Bubble (MiniAndroid) | PASS | PASS | PASS | **BLOCKED** (F-M76-902) | blocked | blocked | blocked |
| SolitaireCG (ref) | PASS | PASS | PASS | PASS | PASS | PASS | PASS |
| SolitaireCG (MiniAndroid) | PASS | PASS | PASS | PARTIAL (launch state parity) | **BLOCKED** (F-M76-903) | blocked | blocked |
| OpenSudoku (ref) | PASS | PASS | PASS | PASS | PASS | PARTIAL | PARTIAL (pencil-mark UI is an app-side blank window on the reference) |
| OpenSudoku (MiniAndroid) | PASS | PASS | PASS | **BLOCKED** (F-M76-904 layout) | blocked | blocked | blocked |

*process death loses in-progress state (fresh level-1 after kill+relaunch) — observed app
behavior on the reference.
