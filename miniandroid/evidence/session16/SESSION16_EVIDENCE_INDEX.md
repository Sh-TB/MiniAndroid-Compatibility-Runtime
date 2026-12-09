# SESSION 16 EVIDENCE INDEX — the Issue → Commit → Test → Evidence → Conclusion → Next action map

Date: 2026-12-10 (S16-F finalization). Branch `s16` (NOT pushed — BLOCKED
on credentials; the recovery bundle + 8-patch series:
`recovery/`, fetchable into any fresh clone — verified).
Canonical reports in this directory; raw artifacts in subdirectories.

## The gate map

| Gate | Commit | Test / verification | Raw evidence | Conclusion | Next action |
|---|---|---|---|---|---|
| G0 remote preservation | `87f13457` | bundle fetch into a FRESH anonymous clone reproduced `c875592f` byte-identical (diff empty) | `recovery/` (bundle SHA-256 `c0e0a7f3…`, patches, `COMMIT_MAP.txt`), `PUBLICATION_STATUS.md` | Push BLOCKED (no credential; anonymous API rate-limited; git read works). The bundle IS the durable checkpoint. | Provision PAT → `git push origin s16:s16` → open PR → refresh bundle with the final HEAD |
| G1 reconciliation | `12a78bf1` | raw logs re-read; `git rev-list` counts; report cross-refs | `SESSION16_RECONCILIATION.md`, `battery_s16_{pre767fix_65of76,post767fix_72of76}.log` | All six discrepancies resolved (6-vs-7 lost commits = S14-start vs final frame; S16 = 7+1 commits; 65/76 = 11 failures of which 7 were the test-TU closure gaps; 21639be8 predates the final `c875592f` tree) | None — the layer is complete; originals preserved unmodified |
| G2 adaptive-icon failure→recovery (THE experiment) | `d26ed433` | `tests/s16f_adaptive_icon_law_test.cpp` 15/15 PASS (AI0–AI4 + FT0–FT4) | `GATE2_EXPERIMENT_REPORT.md`, `gate2_before/` (the failure: last-success READ, first-failure DECODE, exact reason), `gate2_after/` (recovery: the SAME request → LAYER_RESOLVE ×2 → DECODE_OK 189x189) | The fix (engine resolver at the icon chain + the BitmapShadow slot at both BitmapFactory sites) recovered the exact request; a REAL cycle-recursion bug found+fixed; behavior neutral (screenshots byte-identical) | None on scope; the icon-family consumer stages stay N/A (no launcher) — documented |
| G3 CONSUMER semantics | `d26ed433` | the AFTER trace's consumer chains + the RCA lattice | `gate2_after/resource_trace.jsonl` (CONSUMER_ASSIGNED at setImageResource + the render draws; OBJECT_CREATED ≠ consumer; DRAW_REACHED after paint) | "CONSUMER" no longer over-claims: allocation ≠ assignment ≠ draw ≠ presentation | Typeface/text-draw consumer correlation (the font family) — next session |
| G4A frame correlation | `d26ed433` | real-run FRAME_PRESENTED events | `gate2_after/resource_trace.jsonl` (4 requests closed at frame#1, non_white=1690880), `OBSERVABILITY_AUDIT.md` §A | Exact per-request correlation within the first-32/frame bound; the no-swap-id renderer limit documented | The remaining uncorrelated overflow is counted (`frame_uncorrelated`) |
| G4B font lifecycle | `d26ed433` | FT0–FT4 laws (real FreeType) 15/15 | `OBSERVABILITY_AUDIT.md` §B | Parse-level matrix TESTED; engine wiring IMPLEMENTED; real-APK events PENDING (no validated APK ships fonts — verified 0 entries in all four) | A font-bearing APK entering the corpus exercises the wiring |
| G4C drawable/theme success | `d26ed433` | the AFTER trace's view chains | `OBSERVABILITY_AUDIT.md` §C | View-background + ImageView paths COMPLETE; theme/state-list inflation chains NOT_INSTRUMENTED (recorded) | Wire the inflater's apply_shape_background chain |
| G4D reliability | `d26ed433` (+ the test) | `tests/s16f_resource_trace_reliability_test.cpp` 15/15 PASS (RT1–RT8: id uniqueness under threads, ordering, the 256-slot failure reserve, true counters, JSONL validity, disabled neutrality, flush idempotence, complete lines under pressure) | the test source + its PASS output in this report | The instrument cannot turn success into failure | Keep the test in the repo (header-only compile) |
| G5 root-cause report | `d26ed433` | `scripts/resource_rca.py` run on the real BEFORE trace (CONFIRMED root cause, HIGH) + the AFTER recovery + the CPU Stats success case | `gate2_before/resource_rca.{json,txt}`, `gate2_after/resource_rca.{json,txt}`, `apk_validation/*/resource_rca.*` | Machine-readable + readable; ranked hypotheses vs CONFIRMED separated; the six-valued stage lattice enforced | Extend MECHANISMS as new failure families get traced |
| G6 Build Intelligence | `a24b3c70` (+ `2c858545`, `c875592f`) | census==probe (res_config.h 22==22); LIBS-only A/B (0 compiles + 1 relink, .text stable `03eeb9bd…`); no-op 1s/0 compiles; dashboard history preserved | `BUILD_INTELLIGENCE_VERIFICATION.md`, `evidence/s16/build_perf_ledger.jsonl` (10 S15 + 7 S16 rows untouched; 3 S16-F rows appended) | #767 numbers re-verified EXACT (35→22, 33→19, 34→23); #768 negative conclusion preserved | None required; re-baseline only if the tree reshapes |
| G7 real-APK regression | `682ce93a` | battery 72/76 (exactly the four #769 signatures, zero reclassifications) + the 4-APK matrix | `APK_VALIDATION_MATRIX.md`, `apk_validation/{droidtop,cpustats,mancala,anothermonitor}/`, `battery_s16f_postfix_72of76.log` | All four obtainable apps BYTE-IDENTICAL to their S15 references with the fix applied; ProcessLens BLOCKED; Mancala interactive PARTIAL | #769 engine gaps (runtime lane) |
| G8 issue updates | (prepared) | bodies verified against the repository evidence; issue STATE re-read via the web route | `issue_updates/issue{767,768,769,770}_update.md`, `PUBLICATION_STATUS.md` | POSTING BLOCKED (no credential). Issues #767/#768/#769/#770 confirmed still open, their content re-read this session | Provision PAT → post the four bodies → READ BACK and record the URLs |
| G9 recovery protocol | `682ce93a` | the docs cross-checked against the real recovery history | `docs/CODER_RECOVERY_PROTOCOL.md`, `docs/SESSION_HANDOFF_TEMPLATE.md`, `docs/BUILD_AND_RUNTIME_DIAGNOSTICS.md` | The permanent protocol + template + entry-point map committed | Every future session follows it (the checklist) |

## The S16-F commit chain (all on branch `s16`)

```
a24b3c70 G6  Build Intelligence verification (this session)
682ce93a G7+G9  APK matrix + recovery protocol docs
d26ed433 G2+G3+G4+G5  the adaptive-icon fix + consumer semantics + frame + font + RCA
12a78bf1 G1  evidence reconciliation
87f13457 G0  remote preservation (BLOCKED) + recovery package
─────────── (the S16 session boundary) ───────────
c875592f … 97383a2c  the prior 8 commits (reconstruction + #767 + #768 + Gates 3/4/5)
698546ee  origin/main
```

## Where the raw evidence lives (outside this index)

- `recovery/` — the bundle + patches + commit map (the BLOCKED-publication fallback).
- `gate2_before/`, `gate2_after/` — the central experiment (identity,
  traces, logs, screenshots + hashes, RCA).
- `apk_validation/<app>/` — per-APK identity, logs, traces, screenshots.
- `issue_updates/` — the four ready-to-post bodies.
- `../s16/` — the earlier Session-16 phase evidence (census, designs, the
  v1 traces, the perf ledger).
- Outer sandbox (not git): `download/` — the preserved S15 evidence family
  + the S12–S16 session reports (the BEFORE/AFTER anchors).
