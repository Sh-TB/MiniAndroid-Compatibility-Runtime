# SOURCE_LEVEL_DIAGNOSTICS_RESEARCH — S17 (Release 1)

Labels: IMPLEMENTED / TESTED / OBSERVED / PARTIAL / BLOCKED / PENDING.
Every claim below was verified on the live repository (branch s16 @
b8039c21 + the S17 working-tree changes) or by running the named tool.

## 1. Objective

Give MiniAndroid a Windows/Linux-style diagnostic experience for real-APK
failures: WHICH file, WHICH class/method, WHICH instruction (DEX PC),
WHICH source line, what the LAST success was, what the FIRST failure
was, with the full call chain and the failure stage (load vs execute) —
WITHOUT reimplementing decompilers, disassemblers, or analyzers inside
the runtime (the architectural-correction law: DISCOVER, VALIDATE,
ORCHESTRATE, CONSUME external tools).

## 2. What the runtime already knew (Phase A findings — OBSERVED)

| capability | where it lives | state at S17 start |
|---|---|---|
| Per-instruction DEX PC | `InstructionTrace.pc_before/after` (EXP-031.5 opcode trace) | IMPLEMENTED, opt-in |
| Method entry/exit + call stack | `method_trace.json`, `CallStack::FramePc` (cls, method, caller_pc) | IMPLEMENTED, opt-in |
| Exception events (class, method, pc, message, handler outcome) | stderr faces `[SYNTH-EXC]`, `[EXCEPTION]`, `[EXC-PROPAGATE]`, `[EXC-UNWIND]`, `[EXC-UNCAUGHT-TOP]` | OBSERVED in every run log — but UNSTRUCTURED (evidence-greppable only) |
| Call-stack snapshot with descriptors | `CallStack::peek_frames_top_first(n)` (S72, deep-copy, bounded) | IMPLEMENTED |
| APK identity | `DalvikExecutionResult.apk_sha256` | IMPLEMENTED |
| DEX identity | `DexReport.dex_path` / `dex_version` | IMPLEMENTED (parsed) |
| `code_item.debug_info_off` | `dex_parser.cpp:1480` | PARSED but NOT decoded (the PC→line program was the gap) |
| Source file names per class | `StackFrame.source_file` | field exists; NOT populated by the engine (empty in live traces) |
| Exception semantics (typed catch, ART null-receiver law, unwind honesty, app-boundary process death) | `find_catch_handler_for_pc`, F-141, F-NEW-395, UNIFIED_011.3 | IMPLEMENTED (the failure MODEL was already correct) |
| Resource-pipeline failures | Resource Trace v2 + `resource_rca.py` | IMPLEMENTED (S16-F) |
| Monolith/split TU duality | `dalvik_engine.cpp` (dormant) vs `dalvik_interpreter.cpp` + `dalvik_engine_invoke.cpp` (live) | OBSERVED — instrumentation must hit the LIVE TUs (first S17 attempt hit only the dormant monolith: 0 events; fixed) |

Key conclusion: the runtime already had every INGREDIENT of the failure
identity except (a) a structured machine-readable artifact for
exception events and (b) the correlation to smali/source-line context —
which is exactly what external tools provide.

## 3. What the external tools provide (Phase B findings — TESTED)

- **baksmali 3.0.10** (Google's `com.android.tools.smali` fork, Google
  Maven jars): `disassemble <dex> --code-offsets` emits per-instruction
  `#@<hex pc>` markers AND `.line NNN` directives (the DEX debug_info
  program, decoded by the tool that owns the format) AND `.source
  "File.java"` — the complete PC→line→file mapping with zero native
  implementation on our side.
- **JADX 1.5.6**: `--single-class <dotted> --add-debug-lines -d <out>`
  emits readable Java where each statement carries `/* NNN */` original
  debug line comments — a RECONSTRUCTED but line-anchored view. NOTE
  (OBSERVED): inner classes are saved inside the parent class file, and
  jadx cannot decompile 100% of methods (a `Style.apply` base body can
  decompile to an empty stub) — the smali window stays the authority.
- **Androguard 4.1.4**: class/method inventory + descriptors without a
  JVM (TESTED: defining-DEX location works). KNOWN DEFECT (OBSERVED):
  `code.get_debug()` raises `AttributeError: 'DEX' object has no
  attribute 'seek'` — its debug-info API is broken in 4.1.4; we do not
  depend on it (baksmali is the line decoder).
- **R8 Retrace**: only meaningful with the build's `mapping.txt` (none
  of the pinned APKs ship one) — deobfuscation is UNAVAILABLE by
  evidence, never guessed.
- **addr2line** (binutils, present): native ELF frames — host-side
  symbolization for .so/CRASH forensics; APK-missing-.so vs
  host-missing-DLL is already distinguished by the runtime's native-dep
  diagnostics (#371 family).

## 4. What S17 added (Release 1 — IMPLEMENTED + TESTED)

1. `src/diagnostics/execution_failure_trace.h` — header-only
   env-gated JSONL singleton (mirrors resource_trace.h reliability laws:
   bounded ring 2000, mutex-serialized, escaped JSONL, idempotent
   crash-tolerant flush, failure-family only).
2. Four engine hook sites (live TUs + dormant monolith, repo sync law):
   `throw_deferred`, `raise_synthetic_exception`, the athrow handler,
   both EXC-PROPAGATE dispositions — each records kind, exception class
   + message, failing frame (class/method/descriptor), DEX PC, handler
   outcome, `dex_path`, and a 12-frame call-stack snapshot.
3. Run-mode binding: `--trace-live` now sets `MINIANDROID_EXEC_TRACE=1`;
   output `execution_failure_trace.jsonl` in the run directory (bound at
   begin, flushed at finalize + destructor — the early-loading-failure
   flush bug was found and fixed during the work).
4. `tools/extdiag/ext_tools.py` — the tool registry / probe / missing
   report / orchestration wrapper (§2 of the mission, complete).
5. `tools/extdiag/dex_failure_context.py` — the end-to-end workflow:
   runtime event → defining DEX (androguard) → PC-anchored smali window +
   .line claim (baksmali) → line-anchored decompiled method (jadx) →
   unified report with EXACT / RECONSTRUCTED / APPROXIMATE / UNAVAILABLE
   claims + per-tool invocation evidence + missing-tool report.

## 5. Honest limits (what Release 1 does NOT claim)

- No per-instruction tracing by default (unchanged EXP-031.5 opt-in);
  the failure instrument records exception events ONLY (measured
  NORMAL-mode overhead +0.18%, within noise).
- `StackFrame.source_file` is still unpopulated by the engine — the
  source file comes from baksmali's `.source` directive instead (with
  the R8-placeholder downgrading law).
- Multidex: the defining-DEX location is exact (androguard scan), but
  the runtime event's `dex_path` is the DexReport path (single-DEX in
  all pinned apps); a multidex app's event → DEX mapping relies on the
  workflow's scan, not on the runtime (documented gap G-3).
- Kotlin metadata (`.kotlin_builtins`, @Metadata): not decoded (Release 2
  backlog; jadx already renders Kotlin-ish source from DEX shape).
- A crashing run that dies BEFORE the render stage flushes via the
  destructor path (TESTED: works), but a hard SIGSEGV before any
  handler still loses the in-flight buffer — same reliability envelope
  as Resource Trace v2 (bounded ring, not a persistent stream).
