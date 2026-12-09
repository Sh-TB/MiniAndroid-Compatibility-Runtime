# SESSION 16 FINALIZATION REPORT — the engineering baseline handed to the next coder team

Date: 2026-12-10 · Campaign: S16 finalization (this document). Branch
`s16` @ the final commit (see below), working tree clean at publication
of this report. All claims labeled; the honest acceptance table is at
the end.

## The mission and its result

Convert Session 16 into a remotely preserved, independently verifiable
engineering baseline; prove the Build Intelligence and Runtime Resource
Trace architecture materially improve real debugging; prepare the
repository, issues, evidence, and recovery protocol for the next team.

**The central experiment succeeded**: the DroidTop/Mancala adaptive-icon
failure — previously a known boundary ("layers reference app resources
but no resolver was provided") — was traced to its exact first-failure
point, FIXED by passing the engine's app-resource resolver at the two
missing call-site families, and the SAME request recovered through
`REQUEST → RESOLVE → ENTRY → READ → DECODE_START → LAYER_RESOLVE×2 →
DECODE_OK`, with the layer references resolved against the app's own
ARSC (`@0x7f010002` → app color; `@0x7f020001` → res/Wm.xml) and
byte-identical rendering on all four validated APKs. The trace then
proved the FULL consumer chain on the same run
(`CONSUMER_ASSIGNED → DRAW_REACHED → FRAME_PRESENTED` for the app's
view drawables) — and, per the new consumer-semantics law, an
allocation is never again reported as a consumer.

A REAL pre-existing bug was found by the new regression fence and
fixed: reference cycles in nested XML containers recursed unboundedly
(the depth bound was lost across container transitions) — a stack
overflow the old tests never caught.

## The engineering baseline (what the next team inherits)

1. **The recovery protocol** (`docs/CODER_RECOVERY_PROTOCOL.md`) — the
   permanent law: read state before work; preserve before interruption;
   push + read back issues; the recurring-failure knowledge table; the
   session checklist. Plus `docs/SESSION_HANDOFF_TEMPLATE.md` and
   `docs/BUILD_AND_RUNTIME_DIAGNOSTICS.md` (the entry-point map).
2. **The resource trace** (`src/diagnostics/resource_trace.h` v2) with
   the honest stage vocabulary, the failure-evidence reserve, and the
   reliability fence (`tests/s16f_resource_trace_reliability_test.cpp`,
   15/15).
3. **The root-cause generator** (`scripts/resource_rca.py`) —
   machine-readable + readable per-failure reports; tested on the real
   failure and its recovery.
4. **The adaptive-icon law** (`tests/s16f_adaptive_icon_law_test.cpp`,
   15/15) — the fix's permanent regression fence.
5. **The Build Intelligence surface** (`scripts/build_explain.py`,
   `scripts/build_dashboard.py`, the G3 stamps) — re-verified end-to-end
   this session; the #767 numbers exact; #768's negative result
   preserved.
6. **The evidence index** (`SESSION16_EVIDENCE_INDEX.md`) — the
   Issue → Commit → Test → Evidence → Conclusion → Next-action map.

## Acceptance conditions (the campaign's own checklist — audited)

| Condition | Status | The evidence |
|---|---|---|
| S12–S16 commit history and discrepancies reconciled | **DONE** | `SESSION16_RECONCILIATION.md` (all six discrepancies, raw evidence, originals preserved) |
| Validated code published to a remote branch | **BLOCKED** | `PUBLICATION_STATUS.md` — no credential in this sandbox; the push is prepared (`git push origin s16:s16`) |
| Remote state independently fetched and verified | **BLOCKED-PATH VERIFIED** | the bundle route: a fresh anonymous clone + fetch reproduced `c875592f` byte-identical — the recovery path is proven; the push itself awaits a token |
| #767 and #768 conclusions preserved in existing Issues | **BLOCKED (posting)** | bodies prepared + verified in `issue_updates/issue{767,768}_update.md`; issues confirmed still open via the web read route |
| #769 status and all four remaining failures reconciled | **DONE** | battery 72/76 with EXACTLY the four known signatures re-confirmed; `issue_updates/issue769_update.md` |
| Build Intelligence tests reproduced | **DONE** | `BUILD_INTELLIGENCE_VERIFICATION.md` (census==probe 22==22; G3 A/B; no-op 1s; history preserved) |
| A real Resource failure traced to its first confirmed failure | **DONE** | `gate2_before/` — last success READ, first failure DECODE, exact reason + source location |
| The adaptive-icon failure fixed and the same request recovered | **DONE** | `gate2_after/` — the same request id → LAYER_RESOLVE×2 → DECODE_OK; `GATE2_EXPERIMENT_REPORT.md` |
| `CONSUMER` semantics verified and corrected | **DONE** | OBJECT_CREATED/CONSUMER_ASSIGNED/LAYOUT/DRAW/FRAME split; the over-claim removed; proven in the AFTER trace |
| Frame and font coverage either tested or explicitly documented as incomplete | **DONE** (frame tested; font matrix tested at the parse layer; engine-wiring real-APK events documented PENDING — no font-bearing APK exists in the validated corpus) | `OBSERVABILITY_AUDIT.md` §A/§B |
| Root-cause report tested on real trace data | **DONE** | `resource_rca.{json,txt}` on the real failure (CONFIRMED) + recovery + success cases |
| Real APK regression results recorded honestly | **DONE** | `APK_VALIDATION_MATRIX.md` — 4/4 byte-identical + the 5-level rc interpretation |
| Recovery protocol and handoff template committed | **DONE** | `docs/CODER_RECOVERY_PROTOCOL.md`, `docs/SESSION_HANDOFF_TEMPLATE.md` |
| Evidence index complete | **DONE** | `SESSION16_EVIDENCE_INDEX.md` |
| Existing GitHub Issues updated and read back, or explicitly marked BLOCKED | **BLOCKED (with exact reasons + prepared bodies)** | `issue_updates/` + `PUBLICATION_STATUS.md` |
| Final report identifies all remaining PARTIAL/BLOCKED/PENDING work | **DONE** | below |

## The remaining work, by label

**BLOCKED** (external dependency, exact action recorded):
- Remote publication: push `s16` + open the PR (needs a PAT with repo
  scope; the exact steps in `PUBLICATION_STATUS.md`).
- Issue updates #767/#768/#769/#770: post the four prepared bodies and
  READ THEM BACK (same token; the bodies are in `issue_updates/`).
- ProcessLens: no APK obtainable.

**PARTIAL**:
- Font engine-wiring real-APK coverage (no font-bearing APK in the
  validated corpus; the parse-layer matrix is tested 15/15).
- Frame correlation beyond 32 requests/frame (counted, not evented).
- Mancala interactive driver dialect (#766 — the runtime lane).

**PENDING** (ranked):
1. Typeface/text-draw consumer correlation (the font family's consumer
   stages).
2. Theme-attr + state-list inflation success chains into the trace.
3. The #769 engine gaps (r25/s234/s235/s236 — the runtime lane's own
   issue).
4. Perfetto/Tracy evaluation (§8 of the original brief — still NOT
   STARTED, unchanged).
5. Build-surface promotion of build_explain into dev.py help.

## The final rule, honored

Preserve first (the bundle + this git-tracked evidence tree). Verify
second (every number above carries its reproduction command). Improve
third (the fix + the instruments, all regression-fenced). Publish every
durable checkpoint — BLOCKED at the remote boundary with the exact
unblock action, never claimed as delivered. Recoverability was never
sacrificed for speed: the bundle route is independently proven.
