# S17 — RELEASE 1 MEASUREMENT RECORD
(all values OBSERVED on this host: Debian, 2 vCPU, 4.1 GiB RAM, g++ 14.2.0-19,
OpenJDK 21.0.13.1, Python 3.12; binary built from branch s17 working tree)

## 1. Reproducibility of the failure event stream — OBSERVED

Three consecutive `./build/miniandroid run --trace-live` runs of the pinned
AnotherMonitor APK (`org.anothermonitor_10.apk`, SHA-256
`95fa902b…c3bfb3`), fresh output directory per run:

| run | rc | execution_failure_trace.jsonl SHA-256 |
|---|---|---|
| am_rep1 | 1 (COMPLETED_PARTIAL, the known NPE halt) | `df2a6c9a89bc38dc1ffcc2b7ebf679d11c39c180237895bb8e6b442d028d2f32` |
| am_rep2 | 1 (same) | `df2a6c9a…` (identical) |
| am_rep3 | 1 (same) | `df2a6c9a…` (identical) |

Byte-identical 3/3 (`diff` clean both pairs; one unique SHA-256). The
failure stream (8 events: 5 SYNTH_DEFERRED + 3 PROPAGATE, 0 dropped) is
deterministic for this APK — the diagnostic report is reproducible.

## 2. NORMAL-mode overhead of the failure instrument — OBSERVED

The ExecutionFailureTrace is failure-family only: it appends on exception
events (8 in this run) and is otherwise one enabled() boolean check.
Measured, 3 runs each, wall clock of the whole `run` invocation:

| mode | runs (s) | mean |
|---|---|---|
| NORMAL (env unset) | 0.57 / 0.56 / 0.56 | 0.563 s |
| MINIANDROID_EXEC_TRACE=1 | 0.56 / 0.56 / 0.56 | 0.564 s |

Overhead: **+0.18%** — within run-to-run noise (±0.2%): no measurable
NORMAL-mode regression. (Full-instruction tracing was NOT enabled in
either mode; the expensive EXP-031.5 traces stay opt-in as before.)

## 3. External-tool invocation evidence — OBSERVED

Recorded per-invocation in every failure_context.json (`command`, `rc`,
`stdout_tail`, `stderr_tail`, `wall_s`, resolved exe + version):

| tool | command class | rc | wall_s (AnotherMonitor run) |
|---|---|---|---|
| baksmali 3.0.10 (Google Maven jars) | disassemble classes.dex --code-offsets | 0 | ~7.9 (full DEX, 37k .line) |
| jadx 1.5.6 | --add-debug-lines --no-res --single-class | 0 | 2.4 |
| androguard 4.1.4 | in-process class scan (defining DEX) | 0 | ~1.5 |

## 4. Real-failure correlation results — OBSERVED

AnotherMonitor (debug info present):
- runtime event: `SYNTH_DEFERRED Ljava/lang/NullPointerException;` in
  `Landroidx/core/app/NotificationCompat$BigTextStyle;->apply … pc=23`
- smali anchor at PC 0x17 = `invoke-virtual … Notification$BigTextStyle;->bigText` —
  EXACT instruction-boundary match; message and instruction agree
  (the NPE names exactly this method)
- source line claim: **2125 [EXACT]** (DEX debug_info .line via baksmali)
- source file claim: NotificationCompat.java [EXACT]
- decompiled (JADX, RECONSTRUCTED): the `/* 2125 */` statement contains
  the failing `.bigText(this.mBigText)` call — three-way correlation
  PC → .line → decompiled statement
- last success: `iget-object … mBigText` @0x15; first failure @0x17

DroidTop (R8-minified, debug info stripped — the honest fallback):
- runtime event: `ATHROW Ljava/lang/NullPointerException;` in
  `Lj/d;->b` at pc=11 (an obfuscated null-check helper)
- smali anchor at PC 0xb = `throw p0` — EXACT match
- source line: **UNAVAILABLE** — no `.line` directives in the method
  (correct fallback: nothing is fabricated)
- source file: **UNAVAILABLE** — the `.source` directive carries only
  R8's placeholder "SourceFile" (downgraded from the raw EXACT read to
  UNAVAILABLE by the placeholder law; recorded as raw_source_directive)
- decompiled (JADX, RECONSTRUCTED): the full `b(Object)` body showing
  `throw nullPointerException`

## 5. Loading-stage failure observation (incidental, real) — OBSERVED

A mis-pathed DroidTop invocation produced a genuine APK-OPEN loading
failure: `[TRACE] EXCEPTION … [PARSE_ERROR] File not found … cls=ApkParser
m=parse` + BOOT-ORDER stage `load_apk ok=0` — the runtime's existing
trace backbone already separates loading-stage failures from execution
failures (the Phase D stage vocabulary exists in the live system for the
APK-open stage; see EXECUTION_TRACKER_DESIGN.md for the full inventory).
