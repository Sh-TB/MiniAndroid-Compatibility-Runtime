# FIX INTEGRATION LEDGER — P0 campaign

## F-NEW-898 — LocalView provider law — IMPLEMENTED / TESTED / OBSERVED

| field | value |
|---|---|
| Finding ID | F-NEW-898 (P0 census, white-screen family cluster COMPOSITION_LOCAL_GAPS) |
| Source file/function | `src/dex/dalvik_interpreter.cpp` — the S22/S23-W1 CompositionLocal provider family (inserted after the W23-4 HapticFeedback arm) |
| Previous behavior | `"CompositionLocal LocalView not present"` ISE ×14/run in cpustats31; composition unwinds catch-all retry loops; never completes; app_draw_ops=0; DEFAULT_BACKGROUND_ONLY |
| Expected Android behavior | `ProvideAndroidCompositionLocals`/`AbstractComposeView.setContent` installs `LocalView = the hosting view` before the app content reads it |
| Root cause | The provider family had no `View` arm — every earlier rung (Context/Configuration/LifecycleOwner/LayoutDirection/HapticFeedback) was contained but LocalView threw honestly |
| Minimal generic implementation | New arm answering the view-tree node carrying the F-108 compose-owner contract (chain overrides `dispatchDraw`), deterministic creation-order pick; DEX ground truth from the app's own androidx (androguard) |
| Exact test command | `./build/miniandroid run -o <out> cpustats_31.apk` (evidence in REGRESSION_RESULTS/) |
| Actual result | LocalView contained (log `[F-NEW-898-PROVIDE] ... returning the compose host view o1497 (Lf6;)`); composition api calls ~5k → 1,243,609 IMPLEMENTED |
| Real APK consuming the fix | jp.takke.cpustats v3.1 (`cpustats_31.apk`, sha16 in census) |
| Before screenshot | REAL_APP_VISUAL_EVIDENCE/cpustats31_before_localview_fix.png |
| After screenshot | REAL_APP_VISUAL_EVIDENCE/cpustats31_after_localview_fix.png (face unchanged — honest: next rung = null getClass NPE ×60, the F-NEW-899 frontier) |
| Regression | battery 111/111 + parity 92/92 (REGRESSION_RESULTS/battery_111_of_111_post_fix.tsv); anchors: cpustats26 byte-identical to M36 evidence, dooz pin `43b1ef7b` unchanged, mancala/a2048 unchanged |
| Commit | this commit (see git log) |
| Issue | #599 (the cpustats lane) — comment posted with this evidence |

## Parked (recovered-but-unported, from the stale `macr/` workspace — NOT superseded by remote main)

- **F-NEW-652** — ActivityTitle law (`Activity.getTitle/setTitle` serve Activity.mTitle set at attach from ActivityInfo.loadLabel) — 60+ line patch shape in `android_shadows.h/.cpp` + engine. Remote main lacks any ActivityTitle law (grep: 0 hits). PORT PENDING.
- **F-NEW-661a** — ProcessBuilder law (`ProcessBuilder("/system/bin/cat","/proc/cpuinfo").start()` stdout streams the virtual device model — the AboutActivity device-info shape). Remote has 3 bare `ProcessBuilder` mentions but no `ProcessBuilderShadow`. PORT PENDING.
- F-NEW-646/649 sysfs + yielded-wake — superseded by remote's `cpufreq_model_law.h`/`proc_model_law.h` (verified in-tree).

## Open frontiers (white-screen clusters, next sessions)

- **F-NEW-899** — cpustats31 post-LocalView rung: null `Object.getClass()` NPE ×60/run (Kotlin null-check idiom; receiver = a runtime-returned null) + `Deque is too big.` ISE + `The coroutine scope left the composition`.
- **F-NEW-899b** — notepad: Snapshot transaction law (`committing a node that was not updated in the current transaction` ×20).
- **F-NEW-899c** — tripeaks: deferred-UI queue_size=1 @ earliest_ready_at=0ms never drained (verify with `--frames` time-driven capture).
- **F-NEW-899d** — tictactoe: kotlinx flow cancellation escape.

## Verified same-session: tripeaks settled frame (no fix needed)

`--frames 350` on eu.veldsoft.tri.peaks_4: the 5s splash timer crosses, `startActivity(menu)` fires, queue drains to 0, **settled-frame upgrade (M17) restores SUCCESS with REAL_APP_CONTENT** — 2,060,682/2,073,600 non-white pixels, settled sha16 `27143fe3`. Evidence: REGRESSION_RESULTS/tripeaks_frames350_settled.log + REAL_APP_VISUAL_EVIDENCE/tripeaks_settled_frame_350.png. The F-NEW-232 provisional annotation performed exactly its design job.

## F-NEW-899 frontier — the F141-DIAG receipt

cpustats31 with `MINIANDROID_F141_DIAG=1` (REGRESSION_RESULTS/cpustats31_f141_diag.log): the null receiver of the fatal `Object.getClass()` Kotlin null-check is `p1/v0` in `Lsn;.d` (`d(Ljava/lang/Object;Ljava/lang/Object;)`) — the caller-supplied argument is null. Next: runtime-side null-origin trace (which bridge/store answer produced the null), then the law.
