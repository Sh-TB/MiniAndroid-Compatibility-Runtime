# S17 Release 1 — Remote Publication Status & Recovery Package

Date: 2026-12-10 · Session: S17 (external-tool diagnostics, Release 1).

## Status: REMOTE PUBLICATION **BLOCKED** (credential absence — NOT a code problem)

Same blocker class as S16-F (see evidence/session16/PUBLICATION_STATUS.md),
re-verified this session:

```
$ git push origin s17:s17
fatal: could not read Username for 'https://github.com': No such device or address
```

- No GitHub token in this sandbox (`/tmp/gh_token` was destroyed with the
  recycled sandbox that also emptied the working tree at session start —
  the tree was RESTORED this session from the S16 recovery bundle + a
  fresh anonymous clone of origin/main @ `698546ee`, verified: branch s16
  @ `b8039c21`, 14 commits ahead, bundle SHA-256
  `9836334956507eea271791d953c52f92ba2ff9a3b96a7bff71f65a54f2f7c4b2`
  matched the COMMIT_MAP record byte-for-byte).
- Anonymous reads WORK (clone + ls-remote verified); anonymous writes
  and API writes are impossible; API reads rate-limited.

## Unblocking action (the next authorized operator)

1. Provision a PAT (repo + issues:write scopes) for
   `Sh-TB/MiniAndroid-Compatibility-Runtime`, then:
   `cd MiniAndroid-Compatibility-Runtime && git push origin s17:s17`.
2. Post the prepared Issue update body
   (`evidence/session17/issue_updates/issue_update_s17_diagnostics.md`)
   as a comment on the EXISTING master/diagnostics tracker (do NOT open
   a duplicate Issue — the campaign's no-duplicate law), then read it
   back from GitHub and record the comment URL here.

## The self-contained recovery package (LOCAL, verified)

- Branch `s17` @ `667df82d` (= s16 b8039c21 + this release commit; the
  battery-evidence commit may follow on top — see the bundle's
  COMMIT_MAP for the final head).
- `evidence/session17/recovery/s17-recovery.bundle` — a git bundle of
  the full s17 branch, prerequisite origin/main @ 698546ee (fetchable
  anonymously; verified reachable this session).
- Restore procedure (tested this session, same steps):
  clone the remote → `git fetch <bundle> s17:s17` → `git checkout s17`.
- Patches: `recovery/patches/s17/0001-*.patch` (git format-patch
  origin/main..s17), the same belt-and-braces as S16.

## What is honestly NOT done without the operator

- The GitHub Issue update (body prepared, see above) — BLOCKED.
- The PR (branch push) — BLOCKED.
- Live re-verification of the current GitHub issue state (anonymous API
  reads are rate-limited) — PENDING.
