# BATCH_TEST_RUNNER.md — permanent incremental test-campaign runner

Tool: `scripts/batch_test_runner.py` (uses `scripts/disk_budget.py`). Ledger: `docs/project-intelligence/TEST_CAMPAIGN_LEDGER.json`. Logs: `t282_work/campaign_logs/<test>.log`.

## 1. Why

The battery (`TEST_BATTERY` in `miniandroid/Makefile` = TEST_CORE + TEST_HOSTILE + TEST_LAW, **64 targets**) cannot coexist on disk: every test links the full core closure (≈115 MB each ⇒ ≈7.7 GB). `make test-all` builds all prerequisites first and dies on disk. The runner inverts the shape: **build one test → run it → delete only that test's binary → verify the deletion → checkpoint**.

## 2. Target discovery (never hard-coded)

The runner parses `TEST_CORE` / `TEST_HOSTILE` / `TEST_LAW` out of the Makefile text (continuation-aware regex), so newly registered law tests join the campaign automatically. Fixture-argument probes (`m3_arsc_style_law_test`, `s106_drawables_law_test`, `c013_arsc_probe` — they take argv fixtures and exit 2 on usage) are classified `NEEDS_FIXTURE` rather than FAIL.

## 3. Execution law

1. **Pre-check** (disk budget): need = 0.45 G per slot; below reserve ⇒ `DISK_BLOCKED` + safe stop.
2. **Build**: `make build/tests/<name>` in `miniandroid/` — incremental; shared core objects are built once and reused by every link (the reuse the mission demanded: only the final LINK is per-test).
3. **Run**: the test binary, per-test timeout (default 180 s), **cwd = `miniandroid/`** — law tests resolve repo files (`VERSION`, `CHANGELOG.md`, `build/generated/miniandroid_version.h`) relative to it. (The 2026-11-29 campaign's single FAIL was exactly a missing-cwd bug; fixed and re-verified 12/12 PASS.)
4. **Classify**: exit 0 → PASS; exit 2 on a fixture probe → NEEDS_FIXTURE; timeout → TIMEOUT; else FAIL. Independent exit status + stdout/stderr/build log per test.
5. **Cleanup**: delete only this test's binary; verify deletion; log the bytes to `t282_work/disk_budget.log`.
6. **Checkpoint** the ledger after EVERY test (recycle-safe: a sandbox reset loses at most the in-flight test).

## 4. Resume + retry law

- PASS / NEEDS_FIXTURE results are **never repeated** on resume.
- FAIL / TIMEOUT / BUILD_FAIL re-run at most once more (`--retry-failed`, attempt ≤ 2) so flakiness is distinguished from deterministic failure; the first failure's log is preserved.
- A stale lock (`t282_work/lock`) from a crashed run makes the runner refuse to start until verified-removed — no two campaigns share the build dir.

## 5. CLI

```
python3 scripts/batch_test_runner.py                # full campaign, sequential
  [--jobs N]            bounded parallelism (default 1; build is make-managed)
  [--stop-after N]      process at most N pending tests (interrupt drills)
  [--timeout S]         per-test run timeout
  [--reserve-gb G]      disk reserve (default 2)
  [--ledger PATH]       checkpoint file (default docs/project-intelligence/TEST_CAMPAIGN_LEDGER.json)
  [--only a,b,c]        restrict to named tests
  [--retry-failed]      allow one re-run of FAIL/TIMEOUT/BUILD_FAIL
```

## 6. Validation record (2026-11-29, full campaign)

- Discovered **64/64** battery targets; ran all 64 sequentially on the `2c36ac34f` tree (clean binary `8cd4d8ef…`).
- Result: **64 PASS, 0 FAIL** final state. Intermediate honest failure: `s254_version_identity_law_test` FAILED twice (exit 1) → root-caused to the runner's missing `cwd` (README from repo root passed while miniandroid/-only files failed) → fixed → 12/12 PASS re-verified. History kept in TEST_CAMPAIGN_REPORT.md.
- Resume proven: a rerun after completion processed **0 tests** (all skipped via the ledger) with identical summary counts; peak-disk tracker kept min free **5.54 G ≥ 2 G reserve** at every one of 64 checkpoints.
- Duration: full campaign ≈ 25 min sequential (build-reuse makes later links ~10–20 s each).
