# EXECUTION_TRACKER_DESIGN — S17 (Release 1 shipped; Release 2 marked)

## 1. The three diagnostic levels (mission §E)

| level | what runs | measured cost |
|---|---|---|
| **NORMAL** (default) | lifecycle/boot backbone (existing), Resource Trace (existing, env-gated), **ExecutionFailureTrace (NEW: exception events only)** | +0.18% (noise; 8-event AnotherMonitor run) |
| **DIAGNOSTIC** (`--trace-live`) | NORMAL + boot/gfx/provenance/file-io/resource JSONL + exec-failure JSONL | the existing trace-live preset + the failure JSONL |
| **DEEP TRACE** (per-class/method) | EXP-031.5 opcode/method/register traces (pre-existing, opt-in) | unchanged — NOT enabled globally by default (the mission's law) |

IMPLEMENTED + TESTED: the NORMAL row (failure-only instrument);
everything else was already in place and is reused, not duplicated.

## 2. The event model (IMPLEMENTED + TESTED)

One JSONL line per event in `execution_failure_trace.jsonl`:

```json
{"seq":2,"kind":"SYNTH_DEFERRED",
 "exception_class":"Ljava/lang/NullPointerException;",
 "message":"Attempt to invoke virtual method '…bigText' on a null object reference",
 "origin_tag":"f141-null-recv",
 "class":"Landroidx/core/app/NotificationCompat$BigTextStyle;",
 "method":"apply",
 "method_descriptor":"(Landroidx/core/app/NotificationBuilderWithBuilderAccessor;)V",
 "pc":23,"handler_found":false,
 "handler_desc":"uncaught (deferred frame unwind + propagate)",
 "dex_path":"classes.dex",
 "call_stack":[{"class":"…","method":"apply","descriptor":"…","source_file":"","caller_pc":6}, …]}
```

Kinds: `SYNTH_DEFERRED`, `SYNTH_DIRECT` (runtime-synthesized), `ATHROW`
(app-thrown), `PROPAGATE` (disposition: caught-at-caller /
uncaught-at-caller / app-boundary-uncaught). The FIRST CONFIRMED
FAILURE for an escaping exception = its `SYNTH_*`/`ATHROW` event; the
last successful operation = the preceding instruction in the correlated
smali window (see REAL_APK_FAILURE_EXPERIMENT.md, proven @0x15 → @0x17).

Reliability laws (mirror of resource_trace.h v2): env-gated
`MINIANDROID_EXEC_TRACE`, bounded ring (kMaxEvents=2000) with true-total
counters, one mutex, escaped JSONL, idempotent truncating flush at
finalize AND at process exit, early output binding (the
loading-failure flush bug — env value "1" leaking as a literal path —
was caught by a real mis-pathed run and fixed).

## 3. Hook topology (IMPLEMENTED)

| hook | TU(s) | records |
|---|---|---|
| `throw_deferred` | dalvik_interpreter.cpp (live) + dalvik_engine.cpp (dormant mirror) | SYNTH_DEFERRED |
| `raise_synthetic_exception` | same pair | SYNTH_DIRECT |
| athrow handler (after handler resolution) | same pair | ATHROW |
| EXC-PROPAGATE caught | dalvik_engine_invoke.cpp (live) + monolith mirror | PROPAGATE |
| EXC-PROPAGATE uncaught / APP BOUNDARY | same pair | PROPAGATE |

The repo's split-TU law applies: the dormant monolith carries identical
edits (sync law), the live TUs are the ones that link. First attempt
instrumented only the monolith — 0 events, caught by measurement, not by
review (lesson recorded).

## 4. Failure-stage vocabulary (mission §D)

The loading-vs-execution separation the mission asks for:

| stage | existing signal (OBSERVED) | S17 status |
|---|---|---|
| APK opening | `[PARSE_ERROR] File not found … cls=ApkParser` + BOOT-ORDER `load_apk ok=0` | exists (trace.jsonl backbone); **runtime event row for it: PENDING R2** |
| DEX discovery/parsing | boot-order stages + DexReport path; hostile-DEX battery (m3_laneb) | exists |
| Class resolution / init | `[CLASS_INIT]` faces + F-NEW-215 erroneous-class state | exists |
| Method resolution | HALTED_MISSING_METHOD final status | exists |
| Resource resolution | Resource Trace v2 stages + resource_rca.py | exists (S16-F) |
| Native library loading | #371 dlopen/dlerror boundary + sha16 identity | exists |
| Application entry | BOOT-ORDER law (7 stages) | exists |
| Method execution | **ExecutionFailureTrace (NEW)** + EXP-031.5 | IMPLEMENTED |

What is NOT yet unified: the loading stages live in trace.jsonl /
crash.log / stderr faces with heterogeneous formats. Release 2 folds them
into one stage-classified report (the generator reads them all; no
runtime change needed for the APK-open row — it is already in the
backbone, as the mis-pathed-run evidence shows).

## 5. Release 2 backlog (PENDING, explicitly scoped)

- R2-1: APK-open / DEX-parse failure rows emitted by the runtime in the
  same JSONL schema (small, at the existing stage markers).
- R2-2: the unified report generator (runtime evidence + external
  analysis + resource RCA in ONE document, machine + readable).
- R2-3: `StackFrame.source_file` population from the DexReport (kills
  the empty-string field honestly).
- R2-4: multidex identity carried on the runtime event (see gaps).
- R2-5: source-location accuracy validation across all four pinned APKs
  (the 2-app proof becomes a 4-app matrix).
