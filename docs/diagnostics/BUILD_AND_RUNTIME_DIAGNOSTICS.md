# BUILD AND RUNTIME DIAGNOSTICS — the working entry points

S16-F, 2026-12-10. The one-page map of the build-intelligence and
runtime-observability instruments this repository carries, for the next
coder. Each section: what exists, where it lives, how to run it, its
honest coverage and limits.

## A. Build Intelligence (why did it rebuild / skip?)

| Tool | Path | What it answers |
|---|---|---|
| Build decision explainer | `scripts/build_explain.py` | Per-target BUILD DECISION from make's own `--debug=b` ground truth: MTIME-NEWER / MISSING / FORCE / G3-stamp + provenance; a no-op build explains its no-op. |
| Header fan-out predictor | `scripts/build_explain.py header <h>` | Census vs touch-probe prediction for a header edit (validated: res_config.h prediction = probe). |
| Config fingerprints | `scripts/build_explain.py config` | The four live G3 fingerprints + missing-rebuild semantics. |
| Workflow ledger | `scripts/build_dashboard.py` | The measured build workflows (clean/no-op/header-edit per graph) with absolute + % trends; historical rows are never overwritten. |
| G3 mechanism | `Makefile` (G3 stamps) | Compiler/config changes trigger the correct rebuilds; LIBS-only changes relink with 0 compiles + 1 link; no stale mixed-configuration objects can silently enter a binary. Verified end-to-end by the six-test G3 suite (A/B/C `-lrt` cycle). |

Honest limits: the dashboard records measured medians on 2 CPUs / 4.1 GiB;
new measurements must be added as NEW rows (never edit history).

## B. Runtime Resource Trace (request lifecycle)

**Instrument**: `src/diagnostics/resource_trace.h` (v2) — env-gated
(`MINIANDROID_RESOURCE_TRACE=<out.jsonl>`; `--trace-live` auto-enables
with the run output binding), bounded (4000 events + a 256-slot failure
reserve), zero-cost when unset, mutex-serialized, JSONL-escaped.

**Stage vocabulary** (correlated per request id):
`REQUEST → RESOLVE → LAYER_RESOLVE → ENTRY → READ → DECODE_START →
DECODE_OK/DECODE_FAIL → OBJECT_CREATED → CONSUMER_ASSIGNED →
LAYOUT_REACHED → DRAW_REACHED → FRAME_PRESENTED`; font family:
`REQUEST → ENTRY → READ → FONT_PARSE_OK/FONT_PARSE_FAIL →
OBJECT_CREATED`.

**Coverage (wired today)**:
- image family (BitmapFactory both sites + the ImageView/view-background
  render draws): the FULL chain through DRAW_REACHED + FRAME_PRESENTED.
- icon family (the A7b identity chain): REQUEST…DECODE_OK incl.
  LAYER_RESOLVE per adaptive-icon layer; consumer stages NOT_APPLICABLE
  (no launcher in this runtime — documented, not fabricated).
- font family (the engine asset/res font scan): REQUEST…OBJECT_CREATED;
  the Typeface/text-draw consumer is NOT_INSTRUMENTED yet (the
  TextShaper path carries no request ids).
- drawable/theme: the view-background + ImageView-resid success path is
  wired; state-list/nested-reference SUCCESS paths flow through the same
  decoder sites when drawn via views; the theme-attr success chain
  remains NOT_INSTRUMENTED.

**Negative-evidence law** (use it, never guess): stages not emitted are
NOT_REACHED when a later stage of the same request was observed, else
NOT_INSTRUMENTED/NOT_APPLICABLE per the family lattice in
`scripts/resource_rca.py` (FAMILY_STAGES / NA_AFTER).

**Root-cause report**: `scripts/resource_rca.py <resource_trace.jsonl>`
→ machine-readable JSON + readable summary; per failed request: last
confirmed success, first confirmed failure, exact reason, stage lattice,
instrumentation gaps, ranked candidates with supporting/contradicting
evidence, CONFIRMED root cause only when the event names the mechanism.
Tested on the real DroidTop adaptive-icon failure (CONFIRMED) and its
recovery.

## C. The other observability backbones (pre-existing)

- `--trace` → `trace.jsonl` (S135 runtime event backbone).
- `--trace-live` → boot (BOOT-ORDER/RSS) + gfx trace + GfxProvenance +
  file-I/O (`file_io_trace.h`) + the resource trace, one switch.
- `--dump-view-tree` → `view_tree.json` (view→pixel provenance).
- `--dump-api-trace` → `api_calls.json` (live dispatch surface).
- Renderer presentation evidence: `[EXP092-COPY]` pixel stats per frame
  (the resource trace's FRAME_PRESENTED correlates drawn requests to
  this boundary — first 32 requests/frame; no per-surface swap ids
  exist, the documented architectural limit).

## D. Real-APK validation (the honest rc-interpretation table)

Run: `./build/miniandroid run --trace-live -o <out> <apk>` — preserve
APK/binary SHA-256, the exact command, rc, the logs, the trace, the
screenshot + hash. NEVER treat `rc=1` or a screenshot as success alone;
state separately: process started / reached the expected screen /
interaction completed / expected visual produced / exited normally.
Known matrix: DroidTop, CPU Stats, Mancala validated (S15 + S16-F);
AnotherMonitor APK present (driver availability to re-check);
ProcessLens BLOCKED (no APK obtainable). Mancala interactive driver
dialect: PARTIAL.

## E. The battery (regression baseline)

Batch-wise runner (the disk law — NEVER one-shot `make test-all`):
`bash scripts/s13_battery.sh` (76 tests, ~110 MB per exe, one at a time).
Baseline: **72/76 PASS** with exactly the four known #769 engine-gap
failures (r25_dispatch_matrix / s234_w26 / s235 / s236 — unchanged
signatures). Plus the S16-F fences:
- `make build/tests/s16f_adaptive_icon_law_test && ./build/tests/s16f_adaptive_icon_law_test`
  (15 laws, run from `miniandroid/` — default fixture
  `../corpus/droidtop-v1.12.apk`).
- `g++ -std=c++17 -O2 -Isrc tests/s16f_resource_trace_reliability_test.cpp -o build/tests/s16f_resource_trace_reliability_test -pthread && ./build/tests/s16f_resource_trace_reliability_test`
  (15 reliability laws, header-only — no core closure needed).
