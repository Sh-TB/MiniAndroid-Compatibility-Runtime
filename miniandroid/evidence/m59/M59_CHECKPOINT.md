# M59 CHECKPOINT — 2026-12-25T16:04Z (owner-authorized priority reset, issue #790)

**Status: BATTERY PARTIAL — implementation PRESERVED on branch `m59-s637-s638`. Resume is a later task; #790 is the active front.**

This file supersedes `SESSION_STATE_INFLIGHT.md` (kept unchanged below as the
historical in-flight record). The owner's EXECUTION PRIORITY RESET (issue #790,
2026-12-25) ordered: stop the long battery wait, checkpoint everything, do NOT
revert F-NEW-765/S637/S638, mark the battery honestly PARTIAL, and move the
Main Coder to #790 immediately.

## 1. What was stopped, exactly

- Runner: `bash scripts/m59_battery.sh` — PID 13244, PGID/SID 13238, started
  2026-12-25T11:04:18Z, cwd `/home/z/my-project/repo/miniandroid`.
- Stopped 2026-12-25T16:04:05Z by `SIGINT` to the process group; runner exited
  cleanly within 5 s; zero survivors in PGID 13238. No TERM/KILL needed.
  No test binary, log, .o/.d or evidence file was deleted by the stop itself.

## 2. Battery state at checkpoint (membership = 118, `run/m59/battery_tests.txt`)

| Class | Count | Detail |
|---|---|---|
| PASS | 79 | `.rc` = 0, per-test logs preserved |
| FAIL (STALE_ARTIFACT_CANDIDATE) | 2 | `m47_decimalformat_law_test`, `m49_wave4_fragment_pipeline_law_test` — see §3 |
| INTERRUPTED | 1 | `s289_webview_back_law_test` — BUILD_INTERRUPTED at the compile+link stage (make/g++/ld killed by SIGINT before the test TU link finished; no `.rc` written, so resume rebuilds it from scratch) |
| NOT_RUN / PENDING | 36 | untouched members after s289 in the list |

Full ledger: `/home/z/my-project/run/m59/checkpoint_20261225T160213/battery_ledger.csv`
(+ `battery_summary.json`). The runner is resumable: it skips members that
already have a `.rc` file, so a later `bash scripts/m59_battery.sh` continues
from member 82 (s289) with zero lost work. **Do not claim 118/118. The battery
is PARTIAL: 81/118 completed, 79 PASS.**

## 3. The two suspected stale-artifact failures — provenance

Both logs end `timeout: failed to run command './build/tests/<t>': Permission
denied` (rc=126) and both build logs are **0 bytes** — i.e. `make` did a NO-OP
(considered the target up to date) and then the pre-existing binary was not
executable. `SESSION_STATE_INFLIGHT.md` documents the mechanism: a killed
manual build in the recovery session left partial non-executable binaries at
those two exact paths; the battery's `make` then satisfied itself against the
stale artifact and `timeout` could not exec it. The runner's post-test cleanup
deleted the stale binaries, so an isolation re-run rebuilds them cleanly.

- `m47_decimalformat_law_test` — STALE_ARTIFACT_CANDIDATE (documented killed
  manual build). Expected PASS on re-run.
- `m49_wave4_fragment_pipeline_law_test` — STALE_ARTIFACT_CANDIDATE (same
  mechanism, "the orphan make's exact target"); its TRUE signature is the
  documented pre-existing T4 flake (M58: 116/117, the m49w4 member). Re-run to
  classify.

Original logs and `.rc` files preserved unchanged in
`run/m59/battery/` and the checkpoint copy. **Neither is PASS; neither was
erased.**

## 4. Implementation preserved (branch `m59-s637-s638`, NOT main)

The full S637/S638 + F-NEW-765-class M59 source wave is committed on branch
`m59-s637-s638` (base 04bc25ea = origin/main, which is UNCHANGED — verified by
fetch before commit). Contents: the 10 modified files + the new
`tests/s637_ime_byteplane_law_test.cpp` (56/56 PASS) + this evidence
directory. The branch is pushed to origin for recycle-safety. **No
protected-main change was made.**

Verified-implementation record (see `S637_S638_IME_LANDING.md` for receipts):
- Binary sha16 `384f844ae353fde3` rebuilt + FULLY RE-VERIFIED post-recovery.
- Simple Keyboard 5.4.9: crash errors 3 → 0; face `b8970a37b04b65cb`
  3 cold relaunches byte-identical; tap face `ddf0b6508b476633` with
  `[S638-OUTSIDE-TAP]` cancel + `[G06-TOKEN]` PerformClick target=13626.
- Env-gated receipts: exactly 400 `[S638-BB]` buffer ops + 16 `[S637-SKIP]`
  ops, 0 errors, same face (`run/m59/reverify_bb/`).
- Gates 16/16 byte-identical to the M57c actuals (`run/m59/gates2.log`;
  hashlaw2 7/7, FT-21 survived, zero new drift).
- Battery member #118 `s637_ime_byteplane_law_test` 56/56 PASS.
- #597 wave 1 remains WIP-committed on branch `m59-menu-laws` @ 9ab3f440
  (worktree /tmp/my-project/wt597) with its merge plan recorded in
  `SESSION_STATE_INFLIGHT.md` Track 2.

## 5. Exact resume procedure (later session)

```
cd /home/z/my-project/repo
git fetch origin && git checkout m59-s637-s638     # M59 wave (source + tests + evidence)
cd miniandroid
# 1. isolation re-runs of the two stale-artifact members:
rm -f build/tests/m47_decimalformat_law_test build/tests/m47_decimalformat_law_test.d \
      build/tests/m49_wave4_fragment_pipeline_law_test build/tests/m49_wave4_fragment_pipeline_law_test.d
rm -f /home/z/my-project/run/m59/battery/m47_decimalformat_law_test.rc \
      /home/z/my-project/run/m59/battery/m49_wave4_fragment_pipeline_law_test.rc
# 2. resume the battery from member 82 (s289 rebuilds; completed .rc members are skipped):
bash /home/z/my-project/scripts/m59_battery.sh
# 3. when 118/118 complete: land per SESSION_STATE_INFLIGHT.md Track 1
#    (commit to main -> push -> verify remote SHA + ancestry -> post
#     run/m59/issue637_comment.md with <COMMIT_SHA> + <BATTERY_RESULT> filled),
#    then Track 2 (#597 merge via /tmp/s597.patch), then Track 3 queue.
```

## 6. Why the stop was safe

- All 81 completed results + logs + the ledger were copied to
  `run/m59/checkpoint_20261225T160213/` BEFORE the signal (plus the in-flight
  s27p0 result that completed during the copy, and s289's partial build log).
- Git state (HEAD, porcelain, full uncommitted diff, evidence hashes) recorded
  in the same checkpoint directory.
- The runner script itself, `battery_tests.txt` and `parity.log` are in the
  checkpoint copy; host facts (2 vCPU, ~4 GB RAM, 5.9 GB free disk) recorded.
- SIGINT was delivered to the exact process group only; no broad pkill/killall.

## 7. Open items inherited by the resume (unchanged from INFLIGHT)

- m47/m49 isolation re-runs (§3) and the remaining 37 battery members
  (1 INTERRUPTED + 36 NOT_RUN).
- #637 comment posting (drafted at `run/m59/issue637_comment.md`) — gated on
  the landing sequence, not posted: no commit on main exists yet, and the
  placeholders must be filled with real values.
- #597 wave-1 merge (branch `m59-menu-laws`) + Track 3 small-batch queue
  (#698 patch in hand, #639 two-store Stack fix, #59/#51/#600 families,
  #348/#643/#761, #441 C6 GL wave).
