# S17 IMPLEMENTATION ROADMAP & RUNTIME GAPS
(Release 1 delivered — see the honest status per item; Release 2 scope
is committed, not open-ended. Labels per campaign law.)

## Release 1 — DELIVERED (this session)

| item | status | evidence |
|---|---|---|
| Diagnostic capability inventory (runtime + external) | IMPLEMENTED + TESTED | SOURCE_LEVEL_DIAGNOSTICS_RESEARCH.md §2, TOOL_INVENTORY.json |
| External tool detection + version validation (run-to-probe, never presence) | IMPLEMENTED + TESTED | `tools/extdiag/ext_tools.py` probe_all on 6 tools |
| ≥1 real APK analysis workflow end-to-end | IMPLEMENTED + TESTED | `tools/extdiag/dex_failure_context.py` — 2 real apps, 9/9 Phase F proofs |
| Missing-tool detection + actionable install instruction | IMPLEMENTED + OBSERVED | apktool + retrace MISSING reports with why/lost-capability/URL/recipe/auto-install flag |
| Real diagnostic report with evidence + limitations | IMPLEMENTED + TESTED | failure_context_{anothermonitor,droidtop}/ (JSON + text + smali + jadx artifacts) |
| Runtime failure-event capture (class/method/PC/stack/exception) | IMPLEMENTED + TESTED | execution_failure_trace.jsonl (live TUs + dormant mirror, 4 hook kinds) |
| Integrity-pinned tool installs from official sources | IMPLEMENTED + OBSERVED | INSTALL_TOOLS.md (6 SHA-256 pins, guava MD5 cross-check) |
| Reproducibility + NORMAL overhead measurement | OBSERVED | RELEASE1_MEASUREMENTS.md (3× byte-identical; +0.18%) |
| Regression: 76-test battery unchanged | OBSERVED | battery_s17.log (expected: 72/76, the four known #769 signatures) |

## Release 2 — COMMITTED SCOPE (not open-ended)

| item | why | rough size |
|---|---|---|
| R2-1 APK-open / DEX-parse failure rows in the same JSONL schema | unify loading-stage failures into the one artifact (the backbone already separates the stages; mis-pathed-run evidence documents the current face) | small |
| R2-2 Unified report generator (runtime evidence + external analysis + resource RCA in one document) | the mission's "unified report"; extends resource_rca.py's honesty laws to the execution family | medium |
| R2-3 Populate StackFrame.source_file from DexReport | kill the empty-string field honestly | small |
| R2-4 Carry per-method DEX identity for multidex apps (gap G-3) | runtime event → defining DEX without the scan | small |
| R2-5 Source-location validation across ALL four pinned APKs (4-app matrix) | generalize the 2-app proof; Mancala/CPU Stats are .line-rich (306k/239k directives) | medium |
| R2-6 apktool integration for resid → resource-name correlation | resource-failure RCA joins the unified report (install is one manual step, already instructed) | small |
| R2-7 Kotlin metadata surface (@Metadata) where DEX debug info is absent | better Kotlin provenance; never required for the line law itself | optional |

## Runtime gaps that prevent EXACT source-level tracking today

| # | gap | impact | mitigation in place | fix |
|---|---|---|---|---|
| G-1 | R8-minified APKs ship no `.line` and the placeholder `.source` | line/file claims impossible for DroidTop-class apps | honest UNAVAILABLE classification + retrace path documented (needs the app's own mapping.txt — often unavailable to a runtime-only analyst) | none possible without mapping; NEVER fabricate |
| G-2 | `StackFrame.source_file` unpopulated by the engine | runtime event lacks the file name until the workflow runs | baksmali `.source` fills it (EXACT or placeholder-downgraded) | R2-3 |
| G-3 | Multidex per-method DEX identity not carried on the event | runtime event alone can't name the defining DEX | workflow's androguard scan locates the defining DEX exactly (classes.dex in all pinned apps) | R2-4 |
| G-4 | Hard SIGSEGV before any handler can flush | in-flight failure ring lost (same envelope as Resource Trace v2) | bounded ring + destructor flush; crash.log/CrashForensics last-op ring remains | out-of-process writer (deferred; heavyweight) |
| G-5 | jadx cannot decompile 100% of methods (empty-stub bodies observed) | readable context occasionally missing for a method | smali window is the authoritative context layer | none needed (by design) |
| G-6 | androguard 4.1.4 `get_debug()` broken (DEX.buff.seek AttributeError) | its debug-info API unusable | baksmali owns the line decode; androguard used only for inventory facts | upstream issue; pinned version documented |

## Non-goals honored (per the mission's architectural correction)

- No decompiler/disassembler/analyzer engine inside the runtime.
- No parallel diagnostic subsystem: the failure instrument reuses the
  ResourceTrace singleton pattern, the run-mode plumbing, the
  trace-live preset, and the evidence laws; the workflow reuses the
  RCA honesty vocabulary (EXACT/RECONSTRUCTED/APPROXIMATE/UNAVAILABLE
  mirrors OBSERVED/NOT_REACHED/NOT_INSTRUMENTED).
- No existing test weakened, reclassified, or skipped.

## Session finding (pre-existing defect, discovered by S17 — not fixed here, out of scope)

F-1 `MINIANDROID_GFX_PROVENANCE` (and the same env-as-"1" shape wherever
`--trace-live` sets a path-valued env to "1"): a run that FAILS before
the finalize stage never rebinds the output path, so the destructor
flush writes a literal file named `1` in the CWD (reproduced by a
mis-pathed `--trace-live` run; the stray file contained the C7
chain-law provenance JSON). The same defect was hit — and fixed — in
the new ExecutionFailureTrace (early `set_output` at begin, see
EXECUTION_TRACKER_DESIGN.md §2). Fixing gfx_provenance's binding is a
one-line R2 hygiene item; recorded here rather than silently patched
(scope discipline).
