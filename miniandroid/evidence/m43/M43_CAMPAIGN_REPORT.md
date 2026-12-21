# M43 — REAL APP LOADING & EXECUTION BREAKTHROUGH

## Campaign Report — Session 2026-12-20 (continuation at `21c63732`)

**Primary objective:** materially increase the number of real Android
applications that successfully load, initialize, render meaningful content,
and remain operational.

**Answer at close:** the #638 Snake game — open since the S268 era for its
game-state behavior — advances from a **static every-tick-reset screen** to
a **live, progressing game** (the snake moves one cell per tick, first time
ever on this runtime) through the complete repair of the F-NEW-921
single-loop prefix-once law (THREE stacked defects decoded); the F-NEW-868
loop-shape discriminator's input set is completed for all four invoke kinds;
the F-NEW-752c direct-open virtual procfs law unblocks the /proc data
pipeline for system-info apps (AnotherMonitor's `/proc/meminfo` read now
serves deterministic data through the same snapshot law DroidTop's su
channel uses); Dice Roller #616's verified state is preserved byte-identical;
the golden battery grows to **104/104** with a new permanent regression test;
13/13 anchors MATCH-PIN, hashlaw2 7/7, FT-21 PASS on the final clean tree.

---

## 1 — Phase 0: complete recovery (ALL GREEN, from a recycled sandbox)

The sandbox had recycled: the repository working tree, the toolchain, the
APK cache (19 of 20 corpus APKs) and the GitHub token were all lost. The
surviving assets were the M42 run trees (`run/m42/**` with every APK's
SHA-256 in its `report.md`), the sandbox-level scripts, and the two user
conversation exports.

Recovery executed:
- Fresh clone of `Sh-TB/MiniAndroid-Compatibility-Runtime` (public);
  `main` @ `21c63732` == origin/main, clean tree — the M42 exit state.
- `scripts/build/bootstrap_toolchain.sh` restored aapt2/ecj/r8/android-34
  stubs + the framework-res table (16,424,688 B, the S168 pin) + fonts.
- Corpus re-fetch with SHA-256 verification against the surviving M42
  records: **13 of 22 APKs** recovered byte-exact from F-Droid (all 13
  anchor apps present); 9 timing-corpus APKs purged from F-Droid's rolling
  archive (gmdice8, chessclock29, unote30, tetris1, puzzle2, a2048_18,
  ugaday15, simplestopwatch26 + notes139/headingcalc1 identities lost).
- **Snake rebuilt from upstream source**
  (`codepath/android_snake_game` + `codepath/android_simple_game_engine`,
  aapt2 compile/link + ecj + d8 `--min-api 21`): `resources.arsc`
  3,392 bytes and the run face **byte-identical to the M42 pin
  `e176d50daae56826`** — the M42 binary provenance reproduced exactly.
- Clean rebuild (417 s) and the baseline gates: **battery 103/103,
  13/13 anchors MATCH-PIN, hashlaw2 7/7, FT-21 PASS, parity 92/92** —
  the M42 milestone fully reproduced before any change.

## 2 — Phase 3 (the M42 follow-up): F-NEW-921 decoded — THREE stacked defects, all fixed, live-verified

The M42 campaign implemented the AOSP Thread law (a WORK-first single-loop
body runs its pre-loop prefix ONCE; every resume after a Thread.sleep park
re-enters AT the loop head) but the law fired **zero receipts on any app,
ever** — the honest M42 finding. The M42 hypothesis ("snake's loop is
probably SLEEP-first") is **DISPROVEN by source**: the app's engine
(`TimerGameThread.run()`) is WORK-first with the `onStart()` prefix and
exactly ONE distinct backward-branch target.

The three defects (each independently sufficient to kill the law):

1. **The method-list scan never reached `virtual_methods`**
   (`dalvik_opcodes_invoke.cpp`): the M42 loop broke out of the
   direct/virtual list iteration unconditionally after the FIRST list
   (`direct_methods`) — but every Thread-subclass `run()` override is a
   VIRTUAL method. Ground truth receipt:
   `[F921-DIAG] ... run_found=1 list=1` after the repair (the method is
   found in list 1 = virtual), `list=-1` before.
2. **The opcode-size table was wrong across whole families**: invoke-kind
   (0x6e-0x78) sized 2 (spec: 3), goto/16 1 (2), goto/32 2 (3), the const
   block, binop 23x 3 (2) — the linear scan desynchronized after the first
   mis-sized opcode and read garbage. Replaced with the dex_format.html
   table **verified against the engine's own `Opcode` namespace** (which
   runs the real-APK corpus — e.g. the const family begins at 0x12 because
   0x10/0x11 are return-wide/return-object, a numbering this session's own
   author initially misremembered; the engine's `dalvik_engine_types.h` is
   the in-repo authority). Ground truth: snake's 61-unit `run()` scans to
   `scan_loop_head=0` pre-repair, `pc=5` post-repair.
3. **The target set counted FORWARD branches**: if-else splits, the
   loop-ENTRY jump, and catch-range edges all landed in the same
   `std::set` as loop back-edges, so any body containing an `if` inside
   the loop counted 2+ targets and bailed. Ground truth (a spec-faithful
   Python re-scan of the real bytecode): 4 total targets
   {u5, u10, u38, u60}, but ALL THREE backward edges (if-lez@u40,
   goto@u46, goto@u48) point at ONE head u5 (the `while(running)`
   condition iget). The repair counts **backward edges only**.
   Also hardened: `fill-array-data` (0x26) now bails like the switch
   opcodes (its inline payload defeats linear scanning).

**Live verification (the first ever, on a clean tree):**

```
[F868-SHAPE] thread o23 ... TimerGameThread; classified WORK-first
             at first park (app_invoke_seen=1)
[F-NEW-921]  thread o23 ... TimerGameThread; single-loop head pc=5
             recorded (prefix-once resume armed)
```

**The behavioral proof (pixel-level, 8-px grid over every frame):**

| Tree | Snake head x-origin across 16 frames | Moved transitions |
|------|--------------------------------------|-------------------|
| M42 (before) | 80, 80, 80, 80, 80, ... (STATIC) | **0/15** |
| M43 (after)  | 80, 104, 128, 152, 176, 200, 232, ... | **15/15** |

The M42 defect name — "the every-tick-reset symptom" — is gone: the
pre-loop prefix (`onStart()`) runs once, and every resume advances the
game one tick (24 px/frame, one cell per tick, exactly the AOSP Thread
semantics). New face `400b30b41fd5de58`, `REAL_APP_CONTENT`, rc=0,
0 errors. **This is the #638 headline: the game now actually runs.**

**Regression lock:** `tests/m43_f921_prefix_once_law_test.cpp` — a
synthetic Thread subclass with the exact law shape (WORK-first prefix +
single backward target + `Thread.sleep(J)` at the tail), drained twice
through the REAL `run_thread_start_body` path. Eight assertions: the
loop head records at the back-edge target, the prefix counter stays 1
across the resume (restart-resume would read 2), the tick counter
advances. **8/8 PASS; part of the golden battery (104/104).**

## 3 — The F-NEW-868 completeness repair (a fourth defect found by the test)

Writing the regression test exposed a latent gap in the M35-era
loop-shape discriminator: `drain_body_app_invoke_seen_` was set ONLY by
the invoke-virtual and invoke-super arms — a WORK-first body whose work
calls **static** methods (the common Java game-loop shape:
`Game.tick()`), private helpers (invoke-direct), or interface callbacks
was misclassified SLEEP-first and condemned to the restart-resume
every-tick-reset through the other channel. The input set is now complete
for all four invoke kinds (2 arms + 6 interface dispatch sites), each
guarded by `if (recursively_invoked)`. The cpustats GatherThread
(bridge-only prefix) correctly remains SLEEP-first — verified by the
13/13 anchor gate (cpustats26/31 faces byte-identical).

## 4 — Phase 4 (CPU Stats #599): the full data-pipeline decode — honest PARTIAL, plus a shared unblock

**The app's own gate (source-verified at `v2.2.2` = versionCode 26):**
`CpuInfoCollector.takeCpuUsageSnapshot()` **refuses to read `/proc/stat`
on API >= 26** (`if (Build.VERSION.SDK_INT >= O) return null`) and falls
back to frequency-based estimation — on this runtime (API 34) the zero
`/proc/stat` reads are the app's OWN correct behavior, not a defect.

- Frequency path: `/sys/devices/system/cpu/...` opens are honestly
  DENIED (EACCES FileNotFoundException — matches a locked-down real
  device; never fabricated).
- The gather thread (`Le0/q;` = `GatherThread`) runs its loop with the
  F-NEW-868 skip law: **one full work cycle verified inside the run**
  (the second frequency sampling burst, PATH-LAW receipts after the
  `[F868-SKIP]`), gates `mThreadActive`/`mStopResident` field-traced
  TRUE/FALSE as expected. Display is static within the 25 s window
  (one cycle; the 5 s interval vs the frame-capture pacing).
- cpustats31 (Compose): unchanged, on-pin `99f13d8c`.

**The shared unblock (F-NEW-752c):** the F-NEW-752b law already serves
deterministic synthetic snapshots of the world-readable procfs files
through the ProcessBuilder/su channel (DroidTop ground truth: 611
readlines) — but the DIRECT `FileInputStream("/proc/...")` open of the
same files was path-law DENIED: same file, two APIs, different
availability. **F-NEW-752c routes the direct opens of
{/proc/stat, /proc/meminfo, /proc/loadavg, /proc/uptime, /proc/cpuinfo}
through the SAME `"__proc__:<path>#<tick>"` snapshot contract** (per-open
sample sealing, deterministic, monotonic; per-process `/proc/<pid>/*`
stays denied — genuinely restricted on modern Android). Live
verification — AnotherMonitor's `ServiceReader.read("/proc/meminfo")`:

```
[EXP071-WRAP] BufferedReader propagated asset=__proc__:/proc/meminfo#0
[F-NEW-752D] readLine serves "/proc/meminfo" (196 bytes)
[EXP071-READLINE] line="MemTotal:        3987120 kB"
```

The monitor's data pipeline is unblocked; the face stays byte-identical
(`403c3e97` — the display needs more gather cycles than the 25 s window
shows; no unintended drift).

**Verdicts (the honest taxonomy):** cpustats26 **PARTIAL** — launches,
renders its real layout, gathers one verified cycle, no fabricated data;
the visible repeated-refresh frontier is the scheduler's wake cadence vs
the frame-capture window (scoped follow-up). AnotherMonitor **PARTIAL
advanced** — /proc data now flows; display refresh is the same cadence
lane. No fabricated host data anywhere: the procfs law serves clearly
synthetic deterministic snapshots (the 752b contract), and /sys denials
stay honest.

## 5 — Phase 5 (measurement): before/after on identical conditions

| Application | M42 baseline face | M43 final face | Verdict |
|---|---|---|---|
| snake (codepath) | `e176d50daae56826` static | `400b30b41fd5de58` **progressing** | **ADVANCED** (the #638 target) |
| diceroller #616 | `abdac12cf298a0d8` | `abdac12cf298a0d8` | **PRESERVED** (the M42 headline) |
| cpustats26 | `410d4bd375a001d4` | same | MATCH-PIN |
| mancala12 / slot5 / tripeaks4 / ballbreak10 / ballbreak_tap / notepad122 / suntimes135 / anothermon10 / cpustats31 / dooz23 / tictactoe5 / dooz24 | (pins) | all identical | 12/12 MATCH-PIN |

dooz24 produced one `d8752ec3` reading during the 13-app back-to-back
sweep (host-load class, the documented M14-era settled-frame variance);
**3/3 immediate re-runs = `a0fae9072313e2d1` MATCH-PIN**, and the final
gate run reads MATCH-PIN. Zero unexplained regressions.

## 6 — Phase 6 (build performance)

- Clean build: **417 s** (2 vCPU / 3.9 GB; the historical M35-M42 range
  on comparable machines: 416-436 s — no regression).
- Single-TU incremental (`dalvik_opcodes_invoke.cpp` + link):
  **17 s** (the M35-documented 19.4 s class).
- The M43 delta: two `.cpp` files touched, **zero headers, zero new TUs,
  zero build-graph changes** — the M42 §6 ABI hazard cannot arise. The
  golden battery (which sequentially rebuilds every test) ran clean on
  the final tree.

## 7 — Gates on the final clean tree — ALL GREEN

- **battery-seq 104/104, rc=0** (`logs/battery_final.log`; the 104th is
  the new F-NEW-921 law test)
- **13/13 anchors MATCH-PIN** + hashlaw2 **7/7** + FT-21 PASS
  (`logs/gates_final.log`)
- source parity 92/92 core (unchanged)

## 8 — Phase 8/10 (issues & publication)

Issue states verified through the GitHub API: #387/#599/#616/#638 all
open; the M42 receipt comments read back (e.g. #616 comment
`7893511160`, #387 comment `7893512114`, #599 comment `7893512393`).

**The sandbox has no GitHub token this session** (the M42-era
`/home/z/my-project/.github_token` was lost with the recycle): commits
and issue comments are prepared and staged (below), publication is
**PENDING** for the token holder — the same honest posture as the M34
`PUBLICATION_PENDING` precedent.

## 9 — Success-criteria ledger

| # | Criterion | State |
|---|-----------|-------|
| 1 | ≥1 meaningful shared compatibility improvement | **THREE**: F-NEW-921 complete repair; F-NEW-868 discriminator completeness; F-NEW-752c direct-open procfs |
| 2 | Reproducible improvements in previously failing real apps | **snake #638: 0/15 → 15/15 frame progression** (pixel-proven, appendix `snake_progression_evidence.txt`) |
| 3 | No unexplained 103-battery regression | **104/104** (superset, includes the new test) |
| 4 | Dice Roller #616 preserved | face `abdac12cf298a0d8` byte-identical |
| 5 | Independent Snake investigation | **COMPLETE** — 3 root causes + source-level disproof of the M42 SLEEP-first hypothesis |
| 6 | Concrete CPU Stats result with honest data-availability | **COMPLETE** — the app's own API-26 gate decoded; one verified gather cycle; /sys honestly denied; no fabricated data |
| 7 | Before/after app evidence | §5 table + frame-progression evidence + staged receipts |
| 8 | Build-performance measurements | §6 |
| 9 | Updated GitHub issue histories | payloads staged; **PUBLICATION_PENDING (no token)** |
| 10 | Published commits + verified comment URLs | commit staged locally; push **PENDING (no token)** |

## 10 — Artifacts

- `logs/battery_final.log` — the final clean-tree battery: **104/104**
- `logs/gates_final.log` — **13/13 MATCH-PIN** + hashlaw2 7/7 + FT-21
- `logs/build_clean.log` + `logs/build_perf.txt` — 417 s clean / 17 s
  incremental (2 vCPU)
- `logs/snake_final_err.log` — the F-NEW-921 receipt + WORK-first
  classification on the final tree
- `logs/cpustats_ft2_err.log` — the Phase-4 field trace (gates pass,
  one verified gather cycle)
- `logs/anothermon_752c_err.log` — the F-NEW-752c live receipts
- `snake_progression_evidence.txt` — the before/after pixel proof
- `tests/m43_f921_prefix_once_law_test.cpp` — the permanent regression
  law (in the golden battery)
- Sandbox-level run trees: `run/m43/**` (screenshots, frames, api_calls,
  reports — the full evidence discipline)
- Tooling: `scripts/m43_fetch_corpus.sh`, `m43_gates.sh`,
  `m43_build_snake.sh`, `m43_scan_run.py`, `m43_dump_run3.py`,
  `m43_dump_cpustats.py`, `m43_fetch_issues2.py` (sandbox-level)
