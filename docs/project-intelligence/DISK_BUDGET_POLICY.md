# DISK_BUDGET_POLICY.md — permanent disk-aware build/test law

Applies to every build, test and cleanup action on the MiniAndroid project. Tooling: `scripts/disk_budget.py` (library + CLI). Companion runner: `scripts/batch_test_runner.py` (see BATCH_TEST_RUNNER.md).

## 1. Why this exists

The environment provides ~9.8 GB total, ~5.5 GB free. One production link is ~115 MB and the battery carries 64+ test targets — `make test-all` builds ALL of them simultaneously (≈7.7 GB) and is physically impossible here. The law below makes large campaigns executable on 3–8 GB-class environments without manual cleanup after failures.

## 2. Budget law

- **Default reserve: 2 GB free space** (`--reserve-gb` / `DISK_RESERVE_GB` override per environment).
- Every build or test step runs `disk_budget.py check --needed-gb N` first. Build estimate: core objects ≈0.2 G + one binary ≈0.12 G + margin ⇒ the runner uses **need = 0.45 G per test slot**.
- If `free − reserve < needed`: the step **stops safely before starting**, records `DISK_BLOCKED` in its checkpoint, and reports the exact blocker. Never allocate into the reserve.
- `status` reports fs totals + the top consumers (`top` lists per-directory MB) so the biggest consumers are always visible.

## 3. Classification law (the only deletion contract)

| Class | Definition | Examples | Deletable? |
|---|---|---|---|
| REGENERABLE | Reproducible from tracked sources by a documented command | `miniandroid/build/**`, `t282_work/`, `showcase_build/`, `run_t282/`, `run_t282_os/`, `.t282_save/`, `t283_work/`, `*.o`, `*.d`, `*.so`, `*.a` | YES (clean/apply only) |
| PROTECTED | Anything git tracks (`git ls-files`), plus `.git/`, `upload/` (APK corpus), `docs/` (evidence + intelligence), `scripts/`, `miniandroid/src`, `miniandroid/tests`, `miniandroid/Makefile` | source, evidence, APKs, ledgers | NEVER |
| UNKNOWN | Everything else | — | NEVER auto-deleted; reported in every clean run |

Hard rules:
- No `git clean -fdx`. No `rm -rf` on broad unclassified directories. No deletion of untracked files without a classification entry. No deletion of source modifications or recovery branches.
- `clean --dry-run` prints candidates + the UNKNOWN sample without touching anything; `--apply` deletes only REGENERABLE files, refuses to run while a campaign lock exists (`t282_work/lock`), and prunes only now-empty classified dirs.
- **Every deletion is logged** (JSON lines: ts, action, relpath, bytes, note) to `t282_work/disk_budget.log`.

## 4. Original artifacts law

Release APKs (`upload/**`), published evidence (`docs/evidence/**`, `docs/project-intelligence/**`), and frozen goldens are never cleanup targets even when they look bulky. Bulk stays out of git per the SQLITE RULE clause 4; it lives in classified regenerable dirs or outside the repo.

## 5. Below-reserve behavior

When free space falls below the reserve mid-campaign:
1. No new build starts (pre-check fails).
2. The active test finishes or is terminated by its own timeout; its result is checkpointed.
3. Logs + the campaign ledger are written (they are small).
4. The exact blocker is reported (`DISK_BLOCKED` + free/reserve/needed numbers). Recovery = `disk_budget.py clean --dry-run` → review → `--apply` → rerun the runner (it resumes from the ledger).

## 6. Validation record (2026-11-29)

- Phase-1 measurement: fs 9.81 G total / 5.54 G free; consumers: `.git` 1.22 G, `miniandroid` 775 M (build 421 M, 4 test binaries ≈115 MB each), `upload` 542 M, `evidence` 159 M, `t282_work` 103 M.
- `clean --dry-run --scope build`: 194 candidate files, 0.63 GB reclaimable, UNKNOWN sample listed, nothing touched.
- Full campaign (64 tests, build+run+delete per test) kept **min free 5.54 G ≥ reserve at every checkpoint** (tracked per test in the ledger's `peak.min_free_gb`).
- `clean --apply` is exercised by the batch runner's per-test binary deletions (each logged with bytes + note).
