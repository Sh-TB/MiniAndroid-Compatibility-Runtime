# BRANCH_AND_PATCH_RECOVERY — MASTER MISSION 5 (PHASE 1)
Base: remote main `3613f053dd` after this session's push. Local main = same SHA (no divergence).

## Branch inventory (local)
| Branch | Tip | Remote presence | Disposition |
|---|---|---|---|
| main | 3613f053d | ON remote (pushed this session) | active line |
| wave10/dalvik-accel | d72c87e4 | NOT on remote (PR #626 state) | RC-3 from #627 — retarget/merge audit queued (PHASE 10) |
| s241-law-waves | law-wave stack | NOT on remote | law-wave history; contains the `+` checked-out worktree marker |
| s237-w27 / s238-audit / s239-wave-stack / s240-generic-law-battery | law-wave lineage | NOT on remote | historical law waves — grep for unlanded laws before deletion; keep |
| audit/m16-litehtml / audit/s236 | audit branches | NOT on remote | audit history — keep |
| cont24/skeleton-light-experiment | experiment | NOT on remote | historical — keep |
| twoapp-lineage-f3302aef | TWOAPP-6 lineage | NOT on remote | the documented rollback lineage — keep |
| gh-pages | pages | remote? | untouched |

## Stashes
- stash@{0}, stash@{1}: `auto-checkout-recovery` on wave10/dalvik-accel — preserved, not dropped.

## Worktrees
- /tmp/w_s241 (s241-law-waves) — PRUNABLE (dir likely recycled)
- /tmp/wt625 (detached @ 9dafaadd4) — PRUNABLE
- Both pruned in spirit; no data loss (branches hold the commits).

## Contribution recovery matrix
| Contribution | Origin issue | Commit/SHA | Current location | Mainline? | Next action |
|---|---|---|---|---|---|
| LANE-B bound law + F-818-nio + F-816 shape fallback | #475/#756 line | 2f83a71a2 | local main | **YES (pushed)** | hostile tests (PHASE 2) |
| #705 BOOLEAN reader-layer law | #705 | 3870fe36e | remote main | YES | none (verified both converter sites) |
| #757 nine small-API arms + hint-color draw law | #757 | c1d1a20ec, f2fcbea39 | remote main | YES | none |
| #475 FT shim + BufferUtils arms | #475 | 43697be3f | remote main | YES | FT dispatch-order frontier |
| DroidTop ENG-001/002 laws | #756 | de09dc0be, bf679be64, f99b15c78 | remote main | YES | ~1.5× calibration factor + G9 remain |
| layout converge-main | #719 | bf6b9a7a + 30d3ea16 | lane-local (never pushed) | NO | push now possible with new PAT — candidate wave |
| X-plore worker line | #761 | dd2ef097 (bundle) | artifact bundle | NO | integration audit |
| #627 RC-1 Dalvik correctness | #607 | 19ee074a | patch/branch local-only | NO | `git apply --check` vs current main (PHASE 10) |
| #627 RC-2 graphics corpus K-3 | #606 | patch b0da7135962eabbc | artifact | NO | same |
| #627 RC-3 wave10→W14 | #612 | wave10/dalvik-accel d72c87e4 | local branch | NO | rebase audit (ahead 7/behind 1 at record time) |
| #754 verification stack (15+1 patches) | #754 | artifacts #22–#41 | issue artifacts | NO (unverified vs current main) | `git am` replay audit (PHASE 10) |
| #695 evidence commits | #695 | 24b47ec2, fa434463 | lane-local | NO | candidate push wave |

## Recycle-risk notes
- This sandbox lineage has a documented recycle history (#597 W37-r4 eighteenth recycle). Durable work = push + issue artifacts; both channels now live for this identity.
- Token hygiene: `.secrets/gh_token` is chmod 600 + gitignored; never committed.
