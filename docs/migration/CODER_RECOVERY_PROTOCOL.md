# CODER RECOVERY PROTOCOL — MiniAndroid-Compatibility-Runtime

**Permanent law for every coder, every session.** Repository-living document
(branched with the code it describes). Version: S16-F, 2026-12-10.

> Every failure must become reusable knowledge. Every interruption must
> preserve progress. Every successful recovery must improve the next
> coder's ability to survive the same failure. Every validated change
> must become durable, remotely accessible repository state before the
> coder considers the work safely delivered.

**A local commit, local report, prepared issue body, or passing local
test is NOT a durable handoff.** The work is safely delivered only when
its code, evidence, recovery instructions, and issue references can be
retrieved independently of the current sandbox.

## 1. Before starting ANY work (mandatory, in order)

1. **Read the repository state, not your assumptions.**
   ```bash
   cd MiniAndroid-Compatibility-Runtime/miniandroid
   git status && git log --oneline -15 && git branch -vv
   git fetch origin --prune && git log --oneline origin/main -3
   ```
   Verify the actual HEAD; never assume it is still the SHA a previous
   report cited. If the working tree is dirty or on an unexpected branch,
   STOP and reconcile before writing anything.
2. **Read the latest handoff**: `evidence/runtime_waves/session16/`
   (`SESSION16_FINALIZATION_REPORT.md`, `SESSION16_EVIDENCE_INDEX.md`) and
   the newest `*_HANDOFF`/recovery doc before it. Follow
   `SESSION_HANDOFF_TEMPLATE.md` when you finish.
3. **Identify the current branch, HEAD, and remote publication state**:
   is the branch pushed? Does `git ls-remote origin <branch>` answer? If
   NOT pushed, the recovery package
   (`evidence/runtime_waves/session16/recovery/` for S16) is the fallback
   truth — verify its bundle: `git bundle verify <bundle>`.
4. **Read the relevant GitHub Issues** (#767/#768/#769/#770 for the
   S14–S16 lineage; use `gh` or the API with a token at
   `/tmp/gh_token` if provided). Never create a duplicate issue.
5. **Check the environment**: `nproc`, RAM (`free -h`), disk (`df -h /` —
   the disk law: test exes are ~110 MB each, build batch-wise), g++
   version. The S15/S16 measurements were taken on 2 CPUs / 4.1 GiB RAM /
   no swap, g++ 14.2.0-19, `-j2`, one heavy build at a time.

## 2. While working

- **Commit coherent, tested progress** — small checkpoints beat one
  giant commit. Every commit message: what changed, why, the measured
  evidence, and the label (IMPLEMENTED / TESTED / OBSERVED / PARTIAL /
  BLOCKED / PENDING).
- **Never leave evidence only in `/tmp`, a chat response, or an untracked
  directory.** Promote it to
  `evidence/runtime_waves/<session>/<topic>/` (`git add -f` where the
  evidence tree is gitignored) with a `run_identity.txt` (APK SHA-256,
  binary SHA-256, git HEAD, exact command, toolchain, rc) beside every
  artifact family.
- **Record exact reproduction commands** for every measurement.
- **Build**: `cd miniandroid && make -j2 all` (the no-op build must
  answer in ~1–2 s; if not, the G3 fingerprint machinery is broken — see
  `BUILD_AND_RUNTIME_DIAGNOSTICS.md`).
- **Battery**: `bash scripts/s13_battery.sh`-style batch-wise runner
  (NEVER `make test-all` in one shot — the disk law). Expected baseline:
  **72/76 PASS**, the four known #769 failures:
  `r25_dispatch_matrix_test`, `s234_w26_engine_laws_test`,
  `s235_lane_laws_test`, `s236_port_laws_test` (unchanged signatures).
  Do NOT silently weaken, remove, or reclassify a failing test.

## 3. Before ANY interruption / at every checkpoint

Preserve in this order (Preserve first. Verify second. Improve third.):

1. `git add` + `git commit` the coherent progress (code + evidence).
2. Refresh the session recovery bundle if the branch is not remotely
   published:
   ```bash
   git bundle create evidence/runtime_waves/session16/recovery/s16-recovery.bundle origin/main..s16
   sha256sum <bundle>   # record in PUBLICATION_STATUS.md / COMMIT_MAP.txt
   git format-patch origin/main..s16 -o evidence/runtime_waves/session16/recovery/patches/
   ```
3. **Push to the authorized remote branch** (never force-push `main`;
   never merge to `main` without explicit authorization):
   ```bash
   git push origin s16:s16
   ```
4. **Update the tracking issue** (#770) with: status, commit hash, remote
   branch/PR, evidence path, reproduction command, test result, remaining
   work, explicit BLOCKED/PARTIAL/PENDING labels. Keep big logs in
   evidence files; link them.
5. **Read the issue back from GitHub** and record the exact URL in the
   session report. A locally prepared comment is NOT an issue update.

If push/issue access is BLOCKED (no token, network policy):
- Mark remote publication **BLOCKED** — never "completed".
- Keep the recovery package + `PUBLICATION_STATUS.md` current (the exact
  reason + the unblock actions).
- Do NOT claim the work is safely delivered. Do NOT discard local state.

## 4. The handoff (when your session ends)

Write the handoff with `docs/SESSION_HANDOFF_TEMPLATE.md` into
`evidence/runtime_waves/<session>/` and commit it. It MUST answer:
what was completed; what was actually tested; what remains unverified;
what failed; what was learned; where the evidence is; which commits are
remotely recoverable; which issues were updated (with read-back URLs);
the single safest next action.

## 5. Known recurring failures and their reusable knowledge

| Failure | Reusable knowledge |
|---|---|
| Sandbox recycled between sessions | All unpushed commits die with it. The S16 reconstruction (evidence/session16/SESSION16_RECONCILIATION.md D1) rebuilt 3 sessions from scripts + records. ALWAYS keep the bundle + patch series current; keep raw evidence git-tracked or in the outer sandbox `download/`. |
| GitHub token gone (`/tmp/gh_token` destroyed) | Push/Issue writes BLOCKED. Read access still works. Regenerate a PAT (repo + issues:write), place at `/tmp/gh_token`, then push the recovery branch + post prepared issue updates from `evidence/session16/issue_updates/`. |
| One-shot `make test-all` exhausts the disk (~test 70/76) | The disk law: build/run/delete ONE test at a time (`scripts/s13_battery.sh`). |
| `make` no-op takes minutes / rebuilds everything | A G3 fingerprint stamp or Makefile prerequisite is broken (see BUILD_AND_RUNTIME_DIAGNOSTICS.md §G3). The stamp is a NORMAL prerequisite; LIBS-only changes must relink with 0 compiles. |
| Test-TU BUILD-FAIL after header surgery | Latent include-closure debts: the TU relied on a removed carrier include. Add the direct include to the test TU (the S16-F D4 precedent: 7 test TUs, +1 line each). |
| Adaptive-icon decode fails "no resolver was provided" | The decode call site must pass the app-resource resolver (`image_ref_resolver()` / the BitmapShadow vector slot). Fixed S16-F; regression law: `tests/s16f_adaptive_icon_law_test.cpp` AI0/AI2. |
| Vector reference cycle → stack overflow | The depth must survive container transitions (S16-F: `decode_image_bytes` carries `depth`; recursion passes `depth+1`). Regression law AI4. |

## 6. The non-negotiable checklist (copy into every session report)

- [ ] Repository state verified at start (branch/HEAD/remotes/parity).
- [ ] Latest handoff + recovery checkpoint read.
- [ ] Every claim labeled: IMPLEMENTED / TESTED / OBSERVED / PARTIAL /
      BLOCKED / PENDING.
- [ ] Every number reproducible by a recorded command.
- [ ] Coherent commits pushed (or BLOCKED + recovery package refreshed).
- [ ] Issues updated and READ BACK (or BLOCKED with exact reasons).
- [ ] Evidence promoted out of /tmp into git-tracked paths.
- [ ] Handoff written with the template; single safest next action stated.
