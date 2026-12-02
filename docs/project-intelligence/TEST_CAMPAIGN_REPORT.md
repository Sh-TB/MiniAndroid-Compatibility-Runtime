# TEST CAMPAIGN REPORT — first full-battery validation of the disk-aware runner

Date: 2026-11-29 · Tree: `2c36ac34f` (T283) · Clean binary `8cd4d8efd31bb8b2` · Runner: `scripts/batch_test_runner.py` + `scripts/disk_budget.py`

## Before/after disk (Phase-1 vs campaign end)

| measure | before campaign | after campaign |
|---|---|---|
| free space | 5.54 G | 5.72 G |
| `miniandroid/build` | 545,920 KB | ≈205 MB (core objects + anchors only; per-test binaries deleted after each run) |
| `t282_work` | 106,704 KB | ≈110 MB (campaign logs ≈1 MB + disk_budget.log) |
| test binaries coexisting | 4 (226 MB) | 0–1 at any instant (≈115 MB peak) |

**Reserve held: min free across all 64 checkpoints = 5.54 G ≥ 2 G reserve** (`peak.min_free_gb` in the ledger).

## Results

- **Discovered: 64/64** battery targets from the Makefile (TEST_CORE 4 + TEST_HOSTILE 3 + TEST_LAW 57) — matching the "68+ and growing" inventory within the battery definition (the remaining `tests/*.cpp` are manual-diagnostic probes excluded from the battery by the Makefile's own classification).
- **Final: 64 PASS / 0 FAIL / 0 skipped silently.** Every test has an independent exit code, log and checkpoint; nothing was marked PASS without a run.
- Law-domain spot results on the final pass: t283 TableLayout 22/0, s236 port laws 17/0, g10 23/0, linear 24/0, f714 9/0, t280 18/0, s18 weightSum 4/0, s254 identity 12/0.

## The honest failure story (kept visible)

1. Run 1: `s254_version_identity_law_test` **FAIL exit=1** (L1.0/L2.0/L4.0 file-existence) — recorded, not hidden; attempt 1.
2. Retry (`--retry-failed`): **FAIL again** — deterministic, not flaky; attempt 2.
3. Root cause (asymmetry evidence: L5.0 README PASSED while VERSION/CHANGELOG/header FAILED): the **runner executed tests with the inherited repo-root cwd** while law tests resolve files relative to `miniandroid/`. A runner bug, not a runtime defect — the test passes 12/12 when run from `miniandroid/`.
4. Fix: `run_one` now forces `cwd=MAKEDIR` (documented in BATCH_TEST_RUNNER.md §3). Re-run: **12/12 PASS, "VERSION IDENTITY DOMAIN CLOSED"**.

## Proofs required by the mission

- **No silent skips**: the ledger enumerates 64 tests × {status, exit, seconds, attempt}; the resume rerun processed 0 tests because all 64 had proven results — not because anything was skipped invisibly.
- **Failures remain visible**: the two FAIL attempts and their logs stayed in the ledger/report until root-caused.
- **Interruption/resume**: verified by design + by the stop-after smoke (2-test first batch, later resumed) and the 0-processed completion rerun; per-test checkpointing means a sandbox recycle loses at most the in-flight test.
- **Cleanup does not touch tracked source or evidence**: per-test cleanup deletes exactly `build/tests/<name>` (one binary), logged with byte size; `disk_budget.py clean` classifies tracked files PROTECTED (grep-auditable).
- **Peak disk + duration**: peak per-test ≈115 MB binary + ~200 MB objects; full campaign ≈25 min sequential.

## Known limits

- `--jobs > 1` is implemented but unvalidated beyond sequential (the mission allows strictly bounded parallelism; sequential is the default law here).
- `make test-all` remains disk-impossible by design; use the runner.
- s254's PASS depends on the build having generated `miniandroid_version.h` (produced by the full build; a standalone per-test make from a bare tree may legitimately still FAIL L1.0 — that is the test's own law, not a runner issue).

## B2 — independent re-verification campaign (2026-11-29, tree `42992d2a9`)

- **Fresh full campaign, results not inherited**: `scripts/batch_test_runner.py` with a SEPARATE ledger (`TEST_CAMPAIGN_LEDGER_B2_VERIFY.json`) so every one of the 64 targets was built, run and classified from scratch in this session (no PASS reuse from the C8-era ledger above).
- **Result: 64/64 PASS** (TEST_CORE 4 + TEST_HOSTILE 3 + TEST_LAW 57) — 0 FAIL, 0 TIMEOUT, 0 NEEDS_FIXTURE; checkpoint `updated=2026-11-29T13:09:15`.
- **Reserve law held throughout**: cold-start build of the shared core closure on a recycled sandbox (no ccache, no prior objects), sequential, ~16 min wall; disk free never entered the 2 G reserve (final free 6.2 G).
- Significance: the D-mission claim ("64/64 battery PASS") is independently reproduced on the current pushed main from a cold toolchain — the battery green baseline is real, not ledger-inherited.
