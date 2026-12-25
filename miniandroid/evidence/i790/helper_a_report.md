# Helper A report — batch test runner + disk budget manager repair (issue #790, Task 790-A retry)

- **Branch**: `i790/helper-a` (worktree `/home/z/my-project/wt790a`), base `04bc25ea` = `origin/main`
- **Commits** (oldest → newest):
  - `efb34d3c` — full rebuild of `scripts/batch_test_runner.py` + `scripts/disk_budget.py` (findings #31–#47)
  - `f462d705` — self-test suite `scripts/tests/test_runner.py` (mock harness, stdlib only)
  - `6aa458f1` — **retry fix**: fingerprint dep-closure made PER-TEST (resume-stability regression found by this retry's edge-case sweep) + 2 new regression tests
- **Scope**: ONLY `scripts/batch_test_runner.py`, `scripts/disk_budget.py`, new `scripts/tests/`. No C++ runtime code, no Makefile, no `miniandroid/` sources, no push, no issues/comments.
- **Verification**: self-tests **35/35 pass, 0 fail** (~8 s); `python3 -m py_compile` clean on both scripts; `grep /home/z` → **0 hits** in both files; real `miniandroid/Makefile` discovery verified read-only (122 targets: TEST_CORE 4 / TEST_HOSTILE 4 / TEST_LAW 114). No real Makefile build was run.

---

## 1. Findings fixed — before/after line references

"before" = file at base `04bc25ea` (runner 183 lines, disk_budget 198 lines). "after" = current branch (runner 1138 lines, disk_budget 336 lines).

| ID | Defect (before) | Fix (after) |
|----|-----------------|-------------|
| #31 | `--jobs` parsed, never used by any scheduler — runner L81 | Arg `batch_test_runner.py:744-746`; **enforced** at `:784-790`: any value ≠ 1 is an `ap.error` (exit 2) with the explicit "parallel scheduling is NOT implemented and NOT safe on these constrained hosts (2 vCPU / 4 GB RAM / ~10 GB disk …)" message. Never pretends to run parallel. |
| #32 | Hard-coded `REPO = "/home/z/my-project"` (+MAKEDIR/LEDGER/LOGDIR/sys.path) — runner L17-23 | `find_repo_root()` `:122-144`: walks up from the script's own location until `miniandroid/Makefile` is found; `--root` accepted and validated identically (clear error naming the missing marker). All paths derived at `:795-806`. disk_budget: `find_repo_root()` `disk_budget.py:65-80` + `set_root()` `:88-93`. **Zero `/home/z` strings remain (grep-verified).** |
| #34 | Build output captured, truncated to 4000-char tails; `BUILD_FAIL` stored only 1500 chars — runner L60, L135 | `stream_command()` `:557-681` streams stdout+stderr live to console WHILE writing the complete raw interleaved bytes to `<name>.build.raw.log`; the canonical `<name>.log` (`:906-921`, written at `:1048`/`:1094` via fsync+verify `write_durable` `:541-552`) embeds build AND run output **complete**. Ledger keeps only a 600-char summary `tail` (const `TAIL_LEN` `:118`) — the canonical log is never truncated. |
| #35 | `build_one` timeout=900 with **no** `TimeoutExpired` handler (an exception would kill the campaign) — runner L58-59 | Per-stage hard deadline inside the streaming pump `:583-634`: on expiry the whole process group is SIGKILLed (`os.killpg`, `:644-650`), pipes drained, partial output kept; durable `BUILD_TIMEOUT` row `:1042-1054` with partial output in raw+canonical logs. Defensive `except subprocess.TimeoutExpired` at `:656-661` guarantees no hang. Retryable/resumable. |
| #36 | Run output truncated to 8000 stdout / 4000 stderr — runner L74 | Same `stream_command` path; complete `<name>.run.raw.log` + complete run sections in the canonical log. |
| #37 | Run timeout recorded as generic `TIMEOUT`/`-9` — runner L75-76, L145-146 | Explicit `RUN_TIMEOUT` status `:1067` (rc recorded as `None`, `timed_out: true`); never conflated with a real exit code. |
| #38 | Result reuse skipped prior PASS/NEEDS_FIXTURE rows **by test name only** — runner L113-114 | PASS rows reused **only if the recorded fingerprint matches** (`:945-961`) — fingerprint from `compute_fingerprint()` `:426-476` (schema below). Mismatch or undeterminable → row is durably marked `INVALIDATED` (`invalidate()` `:923-934`, also appended to `led["invalidations"]`) and the test is re-run. |
| #39 | NEEDS_FIXTURE treated as resumable success — runner L113 | NEEDS_FIXTURE is **never** a success: without a fixture file the test is not even built (`:1000-1016`, row records `NEEDS_FIXTURE` + note); on later invocations it is re-evaluated and retried the moment a fixture file appears (`:964-967`; registry + generic candidates + `--fixture NAME=PATH` override, `resolve_fixture()` `:686-700`). A fixture-arg test exiting 2 even WITH a fixture is also `NEEDS_FIXTURE` (`:1071`). |
| #40 | Successful rows lose build duration — runner L149 (only run seconds) | `build_seconds` persisted at `:1039`, `run_seconds` at `:1081-1083`, both echoed in the console line `:1104-1107` and the canonical log header `:906-921`. |
| #41 | No lifecycle heartbeats (nothing at all) | Versioned JSONL lifecycle (`"v":1`) `Lifecycle` `:276-304`, every line fsynced. Events `DISCOVERED, BUILD_START, BUILD_HEARTBEAT, BUILD_DONE, RUN_START, RUN_HEARTBEAT, RUN_DONE, CLEANUP_DONE`. Heartbeats at least every `--heartbeat-interval` s (default 10; `maybe_heartbeat()` `:587-596`, driven by a ≤0.25 s select loop so heartbeats flow even with zero output) carrying active test, stage, elapsed, completed/remaining, pid. |
| #42 | Lock acquisition not atomic — runner L102 (`open(lock,"w")`) | `RunLock.acquire()` `:226-239`: `os.open(O_CREAT\|O_EXCL\|O_WRONLY)` + JSON payload + fsync. Loser of the race gets `FileExistsError` → verification path. |
| #43 | Stale locks not PID-verified — runner L97-101 (any existing lock → permanent refusal; no identity check) | Lock payload stores pid + pgid + `/proc/<pid>/stat` field-22 starttime + run_id + ts + root + builddir (`:215-224`, `proc_starttime()` `:171-181`). `classify_existing()` `:248-263` → `stale-dead` / `stale-recycled` (recoverable **only** with `--recover-lock`, `:833-859`) vs `live-runner` / `live-foreign` / `unknown` (always refused with instructions, `:860-873`; a live runner is never bypassed, `--recover-lock` included). Foreign = PID alive but `/proc/<pid>/cmdline` lacks `batch_test_runner` (`proc_cmdline()` `:183-187`). |
| #44 | Cleanup deletes `build/tests/<name>` whenever it EXISTS — runner L156-162 (could delete a pre-existing binary not owned by this run) | `safe_cleanup()` `:712-739`: deletes ONLY if the path did **not** exist before this run's build (pre-stat `:1025`), the current inode/mtime_ns/size still match what THIS build produced (post-stat `:1037`), and mtime ≥ build start; runs ONLY after the canonical log/receipt is fsynced+verified (`:1050`, `:1097`). Outcomes recorded as `deleted / kept-preexisting / kept-changed / none / delete-failed` + `CLEANUP_DONE` event. Logs/ledgers/evidence never touched. |
| #45 | Paths hard-code `build/tests` — runner L58, L65, L156 (ignores BUILDDIR/DEV/UBSAN profile trees) | `resolve_builddir()` `:147-166` (`--builddir` > `UBSAN=1`→`build_ubsan` > `DEV=1`→`build_dev` > `build`; warns when overriding an env profile). exe path `:1020`, build command `:1023`, fingerprints, logs, cleanup all use the active tree. |
| #46 | disk_budget checked `os.path.isdir(.../lock)` but the runner creates a regular FILE lock — disk_budget L162 | `lock_is_present()` `disk_budget.py:226-234` returns `"dir"` (legacy) or `"file"` (current runner); `cmd_clean` refuses with a message naming the kind (`:270-274`, exit 3). Both shapes honored. |
| #47 | `t282_work` wholesale regenerable/disposable — disk_budget L28-33 (campaign logs/ledgers unprotected) | Build trees stay regenerable (`REGENERABLE_DIRS` `:43-49` = build, build_dev, build_ubsan, build_dev_so, showcase_build ONLY); work/scratch dirs are a separate list whose **non-evidence** contents are regenerable (`WORK_SCRATCH_DIRS` `:52-56`). `is_evidence()` `:123-141` protects `miniandroid/evidence/**`, `docs/project-intelligence/**`, any `campaign_logs` component, `battery_ledger*`, `*.ledger.json`, and t282_work top-level `*.log`/`*.jsonl` (disk_budget.log, campaign_lifecycle.jsonl). `classify()` `:144-164` checks tracked-then-evidence before anything regenerable; empty-dir pruning skips PROTECTED dirs (`:283-302`). Every action logged via `log_action()` `:190-196`. |

### Retry-only fix (not an audit ID — regression found during this retry)

The first pass hashed a **builddir-wide** `*.d` closure into every fingerprint. Any later test's build drops its own new `.d` into the tree → on resume every prior PASS row's recomputed fingerprint mismatched → the whole 122-test battery would re-run on every invocation (defeating the #38/#39 resume law). Fixed in `6aa458f1`:

- `parse_make_deps()` `:380-388` — gcc `-MMD -MP` .d parsing (continuations joined, phony header rules contribute nothing).
- `deps_digest()` `:395-423` — closure = content hashes of exactly the dependency paths the **test's own** `.d` lists (missing deps hash as `MISSING`, so a dep appearing/disappearing also invalidates). Catches even **untracked** dependency files the git dirty-hash cannot see; cross-test inputs stay covered by git HEAD + dirty-diff + `make -n -B` plan.
- `RUNNER_VERSION` `i790-2.0` → `i790-2.1` (it is a fingerprint component, so old-algorithm rows invalidate cleanly).

---

## 2. New CLI surface

### batch_test_runner.py
```
--root DIR             explicit repo root (default: discovered from the script's
                       location; validated: must contain miniandroid/Makefile)
--builddir NAME        build tree (default: build_ubsan if UBSAN=1, build_dev if
                       DEV=1, else build)
--jobs N               MUST be 1 (default 1); anything else is a hard error
--stop-after N         process at most N pending tests this invocation
--timeout S            per-test RUN timeout (default 180)
--build-timeout S      per-test BUILD timeout (default 900)
--heartbeat-interval S lifecycle heartbeat cadence (default 10, must be > 0)
--reserve-gb G         disk reserve (default 2)
--ledger PATH          default docs/project-intelligence/TEST_CAMPAIGN_LEDGER.json
--logdir PATH          default t282_work/campaign_logs
--lifecycle PATH       default t282_work/campaign_lifecycle.jsonl
--only a,b,c           restrict to named tests
--skip a,b,c           mark named tests SKIPPED this invocation
--retry-failed         re-run FAIL/BUILD_FAIL/BUILD_TIMEOUT/RUN_TIMEOUT (attempt-capped)
--recover-lock         remove a VERIFIED-stale lock (dead or recycled PID) and continue
--fixture NAME=PATH    explicit fixture path (repeatable)
--no-console-stream    do not echo build/run output live
```
Statuses: `PASS, FAIL, BUILD_FAIL, BUILD_TIMEOUT, RUN_TIMEOUT, NEEDS_FIXTURE, SKIPPED, NOT_RUN, INVALIDATED` (+ pre-existing `DISK_BLOCKED` disk gate). Exit codes: 0 ok, 2 argparse (incl. `--jobs`≠1), 3 lock refused/lost race, 4 stale lock awaiting `--recover-lock`, 130 interrupted.

### disk_budget.py
```
[--root DIR] [--reserve-gb G] status [--count N]
[--root DIR] check --needed-gb G
[--root DIR] top [--count N]
[--root DIR] clean --dry-run|--apply [--scope build|runs|all]
```
Exit codes: 0 ok, 2 insufficient, 3 lock present/refused. (Also fixes the pre-#790 `check` crash: `a.needed` → `a.needed_gb`, `disk_budget.py:247-252`.)

---

## 3. Fingerprint schema (#38)

`fingerprint = sha256(canonical_json(components))`, `components =` (recorded verbatim in each ledger row as `fp_components`):

```json
{
  "schema": 1,
  "runner_version": "i790-2.1",
  "head": "<git rev-parse HEAD>",
  "dirty": "<sha256 of `git diff HEAD -- miniandroid`>",
  "test_src": ["tests/<name>.cpp", "<sha256 of the test source>"],
  "deps": {"test_d": "<sha256 of <builddir>/tests/<name>.d content or null>",
           "closure": "<sha256 over sorted 'abspath:contentsha|MISSING' of every dep the test's own .d lists>"},
  "compiler": "<g++ -dumpfullversion (fallback -dumpversion)>",
  "build_cmd": "<sha256 of `make -n -B BUILDDIR=<t> <t>/tests/<name>` stdout+stderr = effective flags + link libs>",
  "env": {"DEV": "", "UBSAN": "", "BUILDDIR": "<active tree>"},
  "run": {"argv": ["<builddir>/tests/<name>", "<fixture relpath?>"],
          "cwd": "miniandroid", "timeout": <run timeout>},
  "fixtures": [["<fixture relpath>", "<sha256>"]]   // [] when none
}
```
Any undeterminable component (`git-head`, `git-dirty-diff`, `test-source`, `compiler-version`, `make-plan`, `fixture-hash`) ⇒ `fingerprint: null` + `fingerprint_missing` on the row ⇒ prior PASS **INVALIDATED (re-run), never reused**. Reuse rule: `status==PASS && recorded fingerprint == recomputed fingerprint` (name alone is never sufficient).

---

## 4. JSONL lifecycle event schema (#41)

File `t282_work/campaign_lifecycle.jsonl` (default), append-only, one JSON object per line, every line fsynced:

```json
{"v": 1, "run_id": "<12-hex>", "ts": "YYYY-MM-DDTHH:MM:SS", "event": "<EVENT>", ...}
```

| event | extra fields |
|-------|--------------|
| `DISCOVERED` | global: `total`, `groups{CORE,HOSTILE,LAW}`, `root`, `builddir`, `runner_version`, `jobs`; per test: `test`, `group` |
| `BUILD_START` | `test`, `stage:"build"`, `cmd:[make …]`, `timeout` |
| `BUILD_HEARTBEAT` | `test`, `stage:"build"`, `elapsed`, `pid`, `completed`, `remaining` |
| `BUILD_DONE` | `test`, `stage:"build"`, `ok`, `timed_out`, `exit`, `seconds` |
| `RUN_START` | `test`, `stage:"run"`, `argv:[relpath…]`, `timeout` |
| `RUN_HEARTBEAT` | `test`, `stage:"run"`, `elapsed`, `pid`, `completed`, `remaining` |
| `RUN_DONE` | `test`, `stage:"run"`, `exit`, `timed_out`, `seconds`, `status` |
| `CLEANUP_DONE` | `test`, `action` (`deleted/kept-preexisting/kept-changed/none/delete-failed`), `path` |

Heartbeat cadence ≥ 1 per `--heartbeat-interval` s (default 10, within the mandated 10–15 s), emitted from a ≤0.25 s select loop so they flow even when a stage produces no output.

---

## 5. Self-tests (mandatory list — all covered)

`scripts/tests/test_runner.py` — stdlib only, no C++ builds, no network. Mock harness: temp repo root (`miniandroid/Makefile` with TEST_CORE/TEST_HOSTILE/TEST_LAW), fake `make` on PATH (success/fail/sleep-past-timeout, writes binary + `.d` files), fake test executables (exit 0/1/2, 2000-line output, sleep). Every runner invocation happens from an **arbitrary cwd outside the repo**.

| mandated check | test |
|---|---|
| root discovery from arbitrary cwd | `test_discovers_root_from_script_location_arbitrary_cwd`, `test_explicit_root_option_works_and_is_validated`, `test_root_option` (disk) |
| `--jobs 2` rejected | `test_jobs_2_rejected_with_explicit_message`, `test_jobs_1_accepted` |
| BUILD_TIMEOUT durable + partial output | `test_build_timeout_durable_with_partial_output` |
| RUN_TIMEOUT durable + partial output | `test_run_timeout_recorded_as_run_timeout_with_partial_output` |
| heartbeats in the JSONL | both timeout tests + `test_event_schema_and_ordering_and_cleanup` |
| PASS reuse needs matching fingerprint; tamper → INVALIDATED/re-run | `test_pass_reused_when_fingerprint_matches`, `test_tampered_fingerprint_invalidates_and_reruns`, `test_source_change_invalidates_and_reruns`, `test_undeterminable_fingerprint_never_reuses` |
| NEEDS_FIXTURE ≠ PASS | `test_needs_fixture_never_pass_and_retried_when_fixture_appears`, `test_fixture_cli_override` |
| pre-existing binary not deleted | `test_preexisting_binary_never_deleted` |
| created binary deleted after log durable | `test_created_binary_deleted_only_after_durable_log`, `test_event_schema_and_ordering_and_cleanup` |
| stale lock dead PID recovered / live PID refused | `test_stale_lock_dead_pid_offered_then_recovered`, `test_recycled_pid_treated_as_stale`, `test_live_runner_lock_refused`, `test_live_foreign_pid_refused_with_instructions` |
| BUILDDIR override honored | `test_builddir_override_honored`, `test_dev_env_profile_maps_to_build_dev`, `test_default_profile_is_build` |
| full log not truncated | `test_full_log_written_console_streams_live` |
| disk_budget: evidence protected / lock shapes / logging | `test_evidence_never_regenerable`, `test_clean_refuses_on_runner_file_lock_and_legacy_dir_lock`, `test_clean_applies_only_to_regenerable_and_logs_actions`, `test_dry_run_deletes_nothing`, `test_check_subcommand_works` |
| extra: statuses/policies, py_compile | `test_skip_and_not_run`, `test_retry_failed_policy`, `test_build_fail_keeps_full_log…`, `test_both_scripts_compile` |
| extra (retry): closure stability | `test_prior_pass_not_invalidated_by_later_test_builds`, `test_dependency_content_change_invalidates` |

**Counts: 35 tests — 35 passed, 0 failed, 0 errors, 0 skipped (~8 s).** Run: `python3 scripts/tests/test_runner.py` or `python3 -m unittest discover -s scripts/tests -p "test_runner.py"` (both verified). `python3 -m py_compile scripts/batch_test_runner.py scripts/disk_budget.py` → clean.

---

## 6. NOT fixed / deliberate design choices (with reasons)

1. **`subprocess.TimeoutExpired` is not the primary timeout mechanism for build/run.** The per-stage deadline is enforced inside the streaming pump (`stream_command`), which is strictly stronger than `subprocess.run(timeout=…)`: it preserves the complete partial output, kills the whole process group (children of a timed-out make/test die too), and cannot lose the pipes. `subprocess.TimeoutExpired` IS caught defensively at the post-kill `p.wait(timeout=15)` (`:656-661`). Behavior required by the mandate (separate durable `BUILD_TIMEOUT`/`RUN_TIMEOUT` with partial output, safe resume) is fully implemented and tested.
2. **`DISK_BLOCKED` remains an extra status** beyond the nine mandated ones — it pre-dates this repair (pre-build disk gate) and is load-bearing for the 10 GB-disk law; removing it would regress the disk-safety mission.
3. **`NEEDS_FIXTURE` rows record no fingerprint** (nothing was built/run); they are retried on fixture availability, not fingerprint-gated — fingerprinting starts once a fixture exists (the fixture hash is then part of the fingerprint, so a changed fixture invalidates).
4. **`make_plan_hash` runs `make -n -B` (180 s cap)**; if make cannot produce a dry-run plan (broken Makefile), `make-plan` is undeterminable → INVALIDATED (re-run) rather than reuse — the conservative direction the mandate requires. On the real repo a dry run of a single target completes in well under a second (no commands execute).
5. **Reuse intentionally re-hashes the fixture and `.d` closure on every check** (cheap: one small file + a handful of deps) instead of trusting recorded values — tamper detection is the point of #38.
6. **No parallel scheduler was added** (mandate: refuse `--jobs>1`). A future memory/disk-aware scheduler would bump `RUNNER_VERSION` (a fingerprint component) so old rows invalidate.

## 7. Constraint compliance

- Only `scripts/batch_test_runner.py`, `scripts/disk_budget.py`, `scripts/tests/test_runner.py` differ from base (`git diff --name-only 04bc25ea..HEAD` verified).
- `main` untouched; nothing pushed; no GitHub issues/comments created; no file outside the worktree modified except this report (`run/i790/helper_a_report.md`, the mandated deliverable).
- No real Makefile/C++ builds executed (Main Coder owns the CPUs); everything exercised through mocks.
