# MIGRATION REGISTRY — the live coder/workstream migration ledger

Governing protocol: `docs/CODER_MIGRATION_PROTOCOL.md` (§4 defines what
"migrated" means). This table is the single source of truth for migration
state. Update it at every handoff. A coder row is only marked MIGRATED
when all §4 checklist boxes hold.

Canonical baseline: `origin/main` @ the `v0.0.7.1` tag (BANTAM release,
2026-12-10; supersedes the 2026-12-10 adoption of `s18 @ 059ee86e` —
that lineage is the direct ancestor of the tag, campaign tip `a38cc40e`).

## 0. Shared-tracker contribution ledger (the 10% law)

Per the v0.0.7.1 migration rule §3b, every active coder records their
shared-tracker/diagnostics contributions. The machine-readable record layer is
`canonical/tracker_records.json` (validate: `python3 tools/tracker_validator.py`).

| Coder / workstream | 10% contribution | Evidence | Status |
|---|---|---|---|
| main coder (S19 governance repair, 2026-12-10) | the tracker record schema + validator + 12-case law test + the 8 seeded records (4 pinned apps + 4 stress-5 apps) + the duplicate-linking + identity-field enforcement | `canonical/tracker_records.json`, `tools/tracker_validator.py`, `tests/tracker_validator_law_test.py` (12/12), `docs/diagnostics/EXECUTION_TRACKER_DESIGN.md` §8 | TESTED |
| main coder (S19 governance repair, 2026-12-10) | the repository path-audit + relocation-ledger system + the hardened policy gates (zero-APK absolute, unapproved-ELF rejection) | `tools/path_audit.py`, `docs/audit/PATH_AUDIT_20261210.md`, `tools/policy_validator.py` (587→0 FAIL), `tests/policy_validator_law_test.py` (11/11) | TESTED |
| main coder (S20, 2026-12-11) | the 18-stage execution lifecycle + failure frontier instrument (stage_lifecycle.json per run; NOT_REACHED names its blocker; the next-diagnostic-action rule map) + the report honesty laws (3-state status, Reproducibility table, §D checklist, metric split, dedupe, real duration/RSS, F-NEW-867) — the CODER-05 T1/T2 + CODER-06 S35 acceptance criteria implemented in main (their branches never pushed) | `miniandroid/src/diagnostics/execution_lifecycle.h`, `s20_stage_lifecycle_law_test` 25/25, `s20_report_honesty_law_test` 23/23, commit `de66721e`, TR-770-3 | TESTED |
| main coder (S20, 2026-12-11) | the VIEW-SIZE family laws (Display.getWidth/getHeight + Resources.getDimension from the ONE device_config authority; getSize un-hardcoded) + the S20 backlog (55 items) + the architecture audit (the real duplication report + canonical proposal) + the build report (the -j2 OOM finding) | `s20_viewsize_family_law_test` 10/10, commit `25bcad01`, `docs/diagnostics/S20_BACKLOG.md`, `docs/audit/ARCHITECTURE_AUDIT_S20.md`, `docs/build/S20_BUILD_REPORT.md`, TR-617-2 updated | TESTED |

## 1. Technical workstreams (remote branches)

| Coder / workstream | Old baseline | New baseline | Preserved work | Port status | Validation | Evidence |
|---|---|---|---|---|---|---|
| wave9/dev-so-clean @ `1e5c8fb9` | `main` ancestry (merged) | s18 lineage (ancestor) | remote branch kept | **MIGRATED** (content is an ancestor of the canonical baseline) | historical (battery 3/3 recorded on the branch) | branch itself; `git merge-base` proof |
| exec-achievements-2026-12-03 @ `87a018f0` | `main` ancestry (merged) | s18 lineage (ancestor) | remote branch kept | **MIGRATED** (ancestor) | historical | branch itself |
| spy-reverify-2026-12-02 @ `f0993a62` | `main` ancestry (merged) | s18 lineage (ancestor) | remote branch kept | **MIGRATED** (ancestor) | historical | branch itself |
| wave10/dalvik-accel @ `671d2577` (W10–W20) | `1e5c8fb9` + 15 commits | s18 (content re-landed on main) | remote branch kept; evidence dirs on the branch | **MIGRATED (content-level)** — file-level residual vs main = 0/153; the P0 domain split, dev-so profiles, W11–W18 laws live on main/s18 | code-level presence checks 2026-12-10; per-file content diff pending only if touched again | protocol Appendix A; `git cat-file` checks |
| wave9/dev-so-integration @ `4f34a77f` | `b567ca9a` + 3 commits | superseded by dev-so-clean + wave10 re-landing | remote branch kept | **CLOSED — SUPERSEDED** | n/a (content superseded with evidence in the branch messages) | branch messages; dev-so-clean |
| audit/s236 @ `0f4e43b3` (#595/#596) | `74eb5efc` + 7 commits | s18 (laws + tests absorbed) | remote branch kept | **MIGRATED (content-level) + RESIDUAL QUEUED** — `evidence/s236/deep_v2/` raw evidence (JSONs, screenshots) + 3 scripts (`s236_sudoku_596.py`, `s236_path1_rerun.py`, `s236_deep_verify.py` at repo-root `scripts/`) are SAFE TO PORT when next needed | s236_port_laws_test present on main; 12/12 historical | protocol Appendix A |
| audit/m16-litehtml @ `951ea2bf` (#596 M-16) | `ba184db9` + 3 commits | none (intentionally not in baseline) | remote branch kept; the vendored litehtml + adapter + probe live only there | **OPEN — OPTIONAL LANE** (PARITY-OPTIONAL, OFF by default; requires explicit release-owner approval to port, per protocol §0) | probe evidence on the branch (real runs recorded) | protocol Appendix A |
| cont24/skeleton-light-experiment @ `d723a93e` | `f172e64e` + 534 commits | none (superseded) | remote branch kept; `evidence/cont24/` inventory | **CLOSED — SUPERSEDED (historical)** | measurement experiment, "branch only, not merged" by design | branch messages; `evidence/cont24/` |
| gh-pages @ `ab33d08e` | orphan site lane | n/a | remote branch kept | **EXEMPT — not a development baseline** | n/a | protocol §0 |
| showcase-v1 @ `0fc5aa9d` | orphan gallery lane | n/a | remote branch kept | **EXEMPT — not a development baseline** | n/a | protocol §0 |

## 2. GitHub coder records (Return-to-Issue-First-Workflow Issues)

These Issues are the primary work records for the named coders. Each must
acknowledge the canonical baseline and complete protocol §3 before their
row can leave PENDING.

| Coder | Issue | Old baseline declared | New baseline acknowledged | Outstanding work to reconcile | Status |
|---|---|---|---|---|---|
| CODER-001 | #750 | see issue body | PENDING | see issue body | **PENDING** |
| CODER-KT001 | #749 | see issue body | PENDING | see issue body | **PENDING** |
| CODER-02 | #747 | see issue body | PENDING | see issue body | **PENDING** |
| CODER-03 | #740 | see issue body | PENDING | see issue body | **PENDING** |
| CODER-04 | #739 | see issue body | PENDING | see issue body | **PENDING** |
| CODER-05 | #742 | see issue body | PENDING | see issue body | **PENDING** |
| CODER-06 | #745 / #744 / #760 | see issue bodies | PENDING | see issue bodies | **PENDING** |
| coder-20261202-160224 | #743 | see issue body | PENDING | see issue body | **PENDING** |

## 3. Change log

- 2026-12-10 (Session 18): registry created; adoption audit recorded
  (protocol Appendix A); branch workstreams classified; coder rows opened
  as PENDING.

## 4. Change log (continued)

- 2026-12-10 (S18m campaign, later): the baseline NOTICES were posted on
  all 9 coder-record Issues (#750/#749/#747/#745/#744/#743/#742/#740/#739)
  — the rows above are now NOTICED; they stay PENDING until each coder
  posts their acknowledgement + reconciliation result per protocol §3.
  The final acceptance report: #770 issuecomment-7581181684.

## 5. Change log (M58, 2026-12-25)

- **M58 repository-wide issue audit** (784 issues; every claimed law
  cross-checked against `main` @ `e1805a23` by ID + content signature):
  the S652/S653/S654 deliveries from #759 (the LAYOUT-GEOMETRY
  campaign's adapter data-plane, click-id, and file-URI laws —
  delivered as an applyable patch + specs, publication-blocked) were
  verified missing, applied per the no-expansion delivery gate, and
  LANDED as `e1805a23` (batteries 65/65 + 13/13 + 23/23; live proofs
  on uNote/memory/gmdice; gates 16/16 byte-identical; battery 116/117
  with only the pre-existing m49w4 flake).
- The audit's unmerged ledger (per-issue disposition comments posted):
  58 true delivery gaps recorded (largest: #597 W38–W45, #441 C6-*
  Mindustry, #637 S637/S638), 99 superseded/content-present, 12
  partial, 58 declaration-only. #637 is the clearest spec-complete
  next candidate.
- Coder rows: #743 (coder-20261202-160224) verified RECONCILED-IN-MAIN
  at content level (TableLayout laws present via F-NEW-228/t283); the
  other coder-record rows keep their PENDING status with the audit
  comments as the current state record.

## 6. Change log (M59–M62, 2026-12-25/26 — the i790 integration line + M62)

This entry closes the KT gap the M62 owner directive recorded (the registry's
last entry was M58). Everything in this section lives on `i790/main` (M59–M61)
and `m62/build-optimization` (M62) — NONE of it is on protected `main` yet.

- **M59** (branch `m59-s637-s638` @ `393403d4`, preserved): the S637/S638
  IME/byte-plane implementation wave + the PARTIAL 118-member battery
  checkpoint (79 PASS / 2 STALE_ARTIFACT_CANDIDATE / 1 BUILD_INTERRUPTED /
  36 PENDING — a preserved historical record; NEVER merge or re-count it as
  the current battery). Resume procedure:
  `miniandroid/evidence/m59/M59_CHECKPOINT.md` on that branch.
- **M60** (on `i790/main`, commits `d2483446..97264509`): the opt-in
  support-so shared-Runtime lane (test exes link ONLY their own TU;
  5.9x pure-link win, 0.17–7 MB binaries), the real focused selector
  (`dev.py test affected`: full changed set, .d reverse closure, semantic
  families, conservative fallback), the safe sequential runner (one test at
  a time; fingerprints; resume; durable ledger/logs), PATCH-20/BP-05
  recovery. Static stays the DEFAULT (measured: 3-test warm edit 11.1 s
  Static vs 51.8 s support-so).
- **M61** (on `i790/main`, commits `5f25ff48..4641ebef`): anchor
  output-tracking (11 GCC links per no-op `make all` → 0; no-op 1.081 s →
  0.103 s), Static test depfile inclusion (the stale-test-binary defect),
  C depfiles for QuickJS + shims, Make parse-shell consolidation (10→3),
  source-parity single-pass (215→3 processes), CMake duplicate-object
  elimination, the 4-TU -g0 contract (exe 112.2→77.9 MB), runner phase
  instrumentation, and the canonical `dev.py test regression` → sequential
  runner route. Battery: 121/122 (the known m49_wave4 failure preserved).
- **M62** (branch `m62/build-optimization`, base `4641ebef`): persistent
  per-test objects (Runtime edit → 0 unchanged-test-TU recompiles; 3-test
  cycle 16.3→2.6 s), the full 9-scenario dependency-graph proof matrix +
  the DalvikExecutionEngine ABI probe, the 14-TU -g0 extension (exe
  81.7→48.2 MB; battery binaries ~78→~48 MB; 14/14 .text byte-equality),
  the SPLITDWARF=1 opt-in lane (exe 40.2 MB + 53.2 MB .dwo), four more
  defect fixes (stamp write race, CMake hard-fails + auto-reconfigure +
  stale-HEAD, run-apk profile pinning, stale route hints), and the measured
  toolchain verdicts (linker/ccache/clang/-j3 — see
  `miniandroid/evidence/i790/m62/`). Battery result and the final clean
  build are recorded in the same evidence bundle.
- **Coders resuming work**: `main` @ `04bc25ea` is protected and UNCHANGED
  by M59–M62. The integration line is `i790/main` @ `4641ebef` (M61).
  M62 targets it via PR from `m62/build-optimization`. The Main Coder owns
  integration.
