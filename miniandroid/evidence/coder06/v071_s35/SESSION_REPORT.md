# CODER-06 — S35 Session Report (2026-12-10/11): the #599 timed CPU sampler is LIVE

Branch `coder06/v071` (worktree lane_v071) @ v0.0.7.1 + S34 (1046851a).
Binary: clean `make -j2` build of this commit's tree (build/miniandroid).
Input APK: `jp.takke.cpustats_26.apk` SHA-256 `56e916543f7cb36d0a02e942a9bebe68e22f0014f58ea622340f704463043543` (the pinned identity, unchanged).

## 1. PHASE 1 — transfer COMPLETE

- S34 comments PUBLISHED + read-back verified: #599 issuecomment-7592422634, #770 issuecomment-7592424242, #745 issuecomment-7592425353 (auth as Sh-TB; the Dec-6 PAT works for Issues:write + user-attachments).
- S34 bundle uploaded + referenced on #745 (issuecomment-7592453698); anonymous round-trip byte-identical (`79597206e341ce8d314f3f10f5d58b5ef81e57c9fd16fe48b8587776194b6e49`, 360,849 B).
- git push still 403 (Contents:write missing — the standing PAT limitation, recorded).
- S33 laws reconciled vs v0.0.7.1: F-NEW-863a REQUIRES ADAPTATION (heap_cls infra present, the ancestry-gate classification absent), F-NEW-863b SAFE TO PORT (no playSoundEffect arm anywhere), F-NEW-864 motivating XP6 rewrite ABSENT on this baseline (the poison cannot reproduce here; port only if the X-plore lane reopens).

## 2. PHASE 2/3 — the root cause (TWO stacked layers, both evidence-pinned)

**Layer 1 — no clock gate in the plain `run --max-seconds` path.**
Run B (clean-baseline reproduction of run A, byte-consistent signature: same view rows, 41 file-io ops, park receipt at the same line): the GatherThread (`Le0/q;`) parks at `SystemClock.sleep(5000)` wake=5000ms via the F-NEW-642 park law — and NOTHING ever advances the virtual clock: the post-onCreate drain is DUE-ONLY (F-NEW-197), `stage_frame_sequence` (with the F-NEW-497 drain-to-deadline) runs only under `--frames` (execution_engine.cpp:310 `config.frame_count > 0`), `drain_quiescent` lives only inside `stage_tap`. Zero `/proc/stat` reads in 45s.

**Layer 2 — restart-resume never reaches the work of a sleep-first loop.**
Run C (same run + `--frames 60 --frame-delay 300`): the F-150 boundary resumed the parked body at frames 17/34/51 — but each resume re-drains `run()` FROM pc=0, so the loop-head sleep re-parks BEFORE the gather: 3 resumes, ZERO `/proc/stat` reads. The park/resume protocol (no frame continuation) is correct for work-first loops (`while(r){tick(); sleep(T);}` — anuto GameLoop, the F-150 corpus) and structurally wrong for sleep-first loops (`while(r){ sleep(T); gather(); }` — exactly cpustats' GatherThread, disassembly-pinned).

## 3. THE FIX — three laws + the tracker contribution

- **F-NEW-866 — PLAIN-RUN DRAIN-TO-DEADLINE** (`stage_drain_to_deadline`, hooked after the interaction stages when `frame_count <= 0 && max_wall_seconds > 0`): the F-NEW-497 window promise extended to the no-frames path. Per round: consume pending intents (G07/G08) → flush deferred service connections (F-W3-SVCTIMING) → drain due runnables → resume due parked bodies (F-150, earliest wake first, bounded 8/boundary) → when nothing is due, poll-timeout advance to the next gate = min(Handler-queue head, earliest parked wake), stop at the deadline. §18 storm bounds (512 rounds / 64 no-progress). One deterministic render of the drained state + `drain_to_deadline.json` receipt.
- **F-NEW-868 — SLEEP-FIRST RESUME SKIP**: the body's loop shape is classified STICKY at its FIRST park (`[F868-SHAPE]` receipt) by a precise discriminator — "no real-DEX method invocation since body entry" (the `drain_body_app_invoke_seen_` flag set only in the invoke opcode handlers on successful `try_recursive_invoke` dispatch; bridge-only prefixes like Log.i + field gets + the sleep never set it). On every resume of a sleep-first body, `g_f868_skip_sleep_once` is armed with the body's oid; the FIRST `SystemClock.sleep`/`Thread.sleep` the resumed body executes returns immediately (the sleep ALREADY ELAPSED on the virtual clock — wake <= now; a real thread simply returns from it), so the body runs its gather and parks at the NEXT sleep. Identity law: the skip is consumed only when the active drained identity (g_f689_active_drained) equals the armed oid — a nested worker can never steal it. Work-first bodies never arm the channel — their cadence is byte-identical to before.
- **F-NEW-867 — pending-count honesty**: the post-onCreate drain printed `queue_size() - n` AFTER the drain popped the entries — SIZE_MAX whenever the queue emptied (S34 run A published "18446744073709551615 future-dated Runnables pending" over an EMPTY queue). Now `pending = queue_size()` (post-drain).
- **Tracker contribution (#770, IMPLEMENTED)**: the report generator (`trace_engine.cpp`) — (1) `log_screenshot` updates in place (F-NEW-198's double capture of the same file no longer duplicates the "Output Frame" block); (2) the status line reads "SUCCESS (process-level) — see the §D Verification Checklist"; (3) the §D checklist section states all five items with PROVEN/NOT_PROVEN verdicts derived from the engine's own records — "Expected visual produced" is never claimed from process signals alone; (4) the conflated "APIs Called | 0" row replaced by "Engine-stage trace records" + an api_calls.json pointer.

## 4. PHASE 4 — TESTED results (run D: the exact run A command on the fixed binary)

`MINIANDROID_SYSFS_MODEL=1 ./build/miniandroid run --trace-live --dump-view-tree --dump-api-trace -o <out> --max-seconds 45 <apk>` → **rc=0**.

- 9 parked-body resumes (drain receipt: `runnables_fired=2, resumed=9, virtual 0→45000ms`) — one sample every 5000ms, exactly the app's configured interval (`Le0/h;.a = 5000`, run console line 1279).
- Receipt arithmetic: 10× `GatherThread: start` (1 initial + 9 resumes), 9× `[F868-SKIP]`, 240 F104-FIS opens = 24 initial + 9×24 per-sample cpufreq reads — three independent counts agreeing on NINE complete gather cycles.
- **The bars are live**: view-tree rows `Core1: 64% @1.4GHz … Core8: 95% @1.9GHz` (vs run A/B: all `0% / 300 MHz`); the notification/preview row `1.9 GHz [Core 8: 95%]`. VLM-verified on the before/after composite (`download/cpustats_before_after_s35.png`): LEFT all-zero + "0 MHz (0-0 MHz)" header; RIGHT distinct per-core values, load-highlighted rows.
- All eight core rows correct; repeated updates TESTED (9 beats).

## 5. The honest /proc/stat position (app-side, NOT a runtime gap)

The app's `u0()` reader is **SDK-gated**: `SDK_INT < 26` → `FileInputStream("/proc/stat")`; `SDK_INT >= 26` → log `fallback[<sdk>]` and return null (bytecode-pinned; run D console shows `fallback[35]`). The runtime's canonical identity is Android 15 / SDK_INT=35 (F-NEW-473 — compose-ui 1.7 corpus law), so the app ITSELF takes its designed modern-Android path: per-core cpufreq + frequency-derived usage (`(cur-min)/(max-min)` — 64.7%…95.1% for the virtual8 freq spread 1400…1917 MHz in the 300–2000 range). On SDK<26 the same binary would read `/proc/stat` and the F-W3-PROC channel is implemented + tested (s647 g3) — but overriding SDK_INT globally would break the compose corpus law and is NOT done. The displayed usage is therefore the app's genuine Android-15 behavior on the modeled virtual8 device, updating every interval; the per-tick % is deterministic (the model's freq profile is static per run) — a device-profile property, documented.

## 6. Regression evidence (PHASE 4, all on the fixed binary)

| App | Command | rc | Events | Baseline comparison |
|---|---|---|---|---|
| jp.takke.cpustats (pinned) | run A cmd | 0 | 3 (unchanged) | INTENDED change: sampler live (was 0% static) |
| AnotherMonitor #758 | same + SYSFS_MODEL, 45s | 1 | 4 | ZERO DRIFT vs S18m wave-3 record (same 4 events, same pcs: /proc/1/stat EACCES, getLayoutParams null, List.clear null ×2) |
| cpuspy v2.04 | same, 30s | 0 | 1 | the known /proc/version DENY face (not in the modeled four files) — no new events |
| a2048 | plain run, 30s | 0 | 0 | clean; no F866/F868 activity |

Focused gates: s647 29/29 (14 new F-NEW-866/868 rows), s35 16/16 (new), test-core 4/4, s646/s240/s241/s98 all PASS.

## 7. Artifacts

- Evidence: `evidence/coder06/v071_s35/{run_b_repro,run_c_frames,run_d_fixed,regress_*}/` (PPM raw frames excluded from the commit; PNGs + JSONL traces + receipts kept).
- Before/after composite: `download/cpustats_before_after_s35.png` (VLM-verified).
- Laws: F-NEW-866, F-NEW-867, F-NEW-868, F-NEW-869 (report honesty).
