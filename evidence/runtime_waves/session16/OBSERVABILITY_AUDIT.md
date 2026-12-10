# S16-F GATE 4 — OBSERVABILITY COVERAGE + INSTRUMENTATION RELIABILITY AUDIT

Date: 2026-12-10.

## A. Frame correlation (Gate 4A) — IMPLEMENTED + TESTED (bounded)

- **Wiring**: requests that reach `DRAW_REACHED` register with the trace
  (`note_drawn(id)`); at the renderer's presentation boundary (the
  `[EXP092-COPY]` frame copy-back in `execution_engine.cpp`, where the
  walk face becomes the framebuffer) `frame_presented(non_white, total)`
  closes each drawn request with a `FRAME_PRESENTED` event carrying the
  frame number and the presented pixel counts.
- **Proof on the real DroidTop run** (`gate2_after/resource_trace.jsonl`):
  requests 2–5 (the toolbar ImageButtons' vector drawables) each show
  `… DRAW_REACHED → FRAME_PRESENTED("frame#1 walk non_white=1690880/2073600")`.
- **The architectural limitation (documented, not papered over)**: this
  renderer has NO per-surface swap ids and no frame pacing surface —
  "presentation" is the single walk-face copy-back. Correlation is exact
  for the first **32** drawn requests per frame (`kFrameCorrelateMax`);
  overflow is counted in the summary (`frame_uncorrelated`). No resource→frame
  link is ever fabricated: a request without a FRAME_PRESENTED event is
  reported at its last observed stage.

## B. Font lifecycle (Gate 4B) — IMPLEMENTED + TESTED (matrix at the
   TextShaper level; real-APK coverage PENDING a font-bearing APK)

- **Wiring**: the engine's app-font scan (assets/ + res/, `.ttf/.otf`) emits
  per-face: `REQUEST(family=font, asset-based|resource-based) → ENTRY →
  READ → FONT_PARSE_OK/FONT_PARSE_FAIL → OBJECT_CREATED(face idx)`.
  Missing fonts (extract EMPTY) and malformed fonts (FT_New_Memory_Face
  rejection) are NAMED failures; a failed optional font never breaks
  unrelated UI (the system font chain stays the fallback — the AOSP
  createFromAsset law, and the fallback is the system chain by
  construction).
- **Tested** (`tests/s16f_adaptive_icon_law_test.cpp` FT0–FT4, real
  FreeType calls): valid font registers a face; missing (empty bytes) →
  named −1; malformed (garbage bytes) → named −1, no crash; a second
  face under an asset-form path registers. 15/15 PASS.
- **Honest gap**: none of the four pinned/validated APKs ships a single
  `.ttf/.otf` (verified by direct entry enumeration: DroidTop 0, CPU
  Stats 0, Mancala 0, AnotherMonitor 0) — the ENGINE wiring's
  real-APK events are therefore PENDING a font-bearing APK entering the
  corpus. The `FONT_SOURCE … font_files=0` lines in the validated runs
  are the correct negative-space evidence (NO_FONT_DIRECTORY is a valid
  outcome).
- **NOT_INSTRUMENTED**: the Typeface→TextView/text-draw consumer + text
  measurement/glyph rendering stages (the TextShaper draw path carries
  no request ids yet) — recorded in the RCA stage lattice.

## C. Drawable/theme success coverage (Gate 4C) — PARTIAL, honestly stated

- **Wired now** (the success path): the view-background bitmap draw and
  both ImageView content paths (direct-path + resid-resolution) emit the
  full `REQUEST → DECODE_OK → CONSUMER_ASSIGNED → DRAW_REACHED →
  FRAME_PRESENTED` chain (proven on the real DroidTop run).
- **Still NOT_INSTRUMENTED**: the theme-attr success chain
  (resolve_theme_attr_typed through bag walks), state-list/nested
  reference INFLATION (the inflater's apply_shape_background records
  InflateStats but no correlated request ids), and the layer-list paint
  law's inner decodes. The adaptive-icon FAILURE boundary (the campaign's
  known case) is now fully traced INCLUDING the layer walk
  (`LAYER_RESOLVE` events with resolved paths).

## D. Instrumentation reliability (Gate 4D) — IMPLEMENTED + TESTED
   (`tests/s16f_resource_trace_reliability_test.cpp`, 15/15 PASS)

| Law | Result |
|---|---|
| RT1 request-id uniqueness + monotonicity under 4 concurrent producer threads (8,000 allocations) | PASS (0 duplicates, max == 8000) |
| RT2 cross-thread event ordering (mutex-serialized appends; seq monotonic) | PASS (by construction + the RT3b line-shape parse) |
| RT3 bounded-buffer overflow: 30,000 dropped events; the 256-slot failure-evidence reserve preserved exactly 256 failure events; success fillers dropped first | PASS |
| RT4 counters keep TRUE totals under drops (`DECODE_FAIL:9000` in the summary despite the 4000-event ring) + dropped>0 reported | PASS |
| RT5 JSONL validity incl. quote/backslash/control escaping, every line brace-complete | PASS |
| RT6 trace-disabled neutrality: no env var → `enabled()==false`, all calls no-ops (zero-cost single-bool gate) | PASS |
| RT7 flush idempotence (double flush, byte-identical output) | PASS |
| RT8 abnormal-termination shape: complete lines under pressure (single-pass truncating writer) | PASS |
| Behavior neutrality on real APKs | PROVEN separately: all four validated screenshots byte-identical to the S15 references with tracing on |

## Verdict

- Frame correlation: tested on the real run; the architectural limit
  documented. COMPLETE within the stated bound.
- Font lifecycle: matrix TESTED at the exact parse layer; engine wiring
  IMPLEMENTED, real-APK events PENDING (no font-bearing APK exists in
  the validated corpus — recorded, not silently dropped).
- Drawable/theme: the image/view success path COMPLETE; theme/state-list
  inflation chains NOT_INSTRUMENTED (recorded).
- Reliability: all laws PASS; the instrument cannot turn a successful
  application path into a failure (env-gated, zero-cost when unset,
  bounded, exception-free by construction).
