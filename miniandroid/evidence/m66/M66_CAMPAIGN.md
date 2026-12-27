# M66 — PROTECTED MAIN RECOVERY & INTEGRATION: the campaign record

**Campaign**: M66 (protected-main recovery, historical achievement integration, issue-comment backfill, GUI assessment), assigned 2026-12-27.
**Role**: Main Coder (integration decisions; authorized PR path to protected `main`).
**Host (re-verified)**: 2 vCPU, 4041 MiB RAM, no swap, Debian 13 trixie, GCC 14.2.0, GNU Make 4.4.1, ~6.0 GB free disk.

## 0. The repository state, established first (fetch-verified, not assumed)

- Protected `main` at start: `04bc25ea` (M58 session state, 2026-12-24) — verified by fresh fetch. GitHub-side branch protection is ABSENT (a direct push would be accepted); the protection is POLICY, honored: every `main` change went through a PR + review comment + merge.
- `i790/main`: `652b58e2` — 29 commits ahead, 0 behind, 243 files (the M66 directive's reference was correct; an initial stale fetch showed `df033603` and was corrected by re-fetch).
- Only 4 PRs exist in the repository's history: #625 (merged, OLD lineage), #626 (open, old lineage), #791, #792 (merged into `i790/main`).
- **The re-root fact (the key to the whole campaign)**: protected `main`'s history STARTS at `21c63732` ("M42 evidence bundle", 2026-12-20). The original 2026-09-03 lineage (`4151e231`.., 1308 commits, incl. wave8/9/10, the #625 merge `9dafaadd`, s18, s20) is a DIFFERENT lineage — NOT reachable from current `main`. Verified by merge-base on both `wave9/dev-so-clean` and the #625 merge commit.
- Local recovery surfaces: the main clone at `/tmp/my-project/MiniAndroid-Compatibility-Runtime` (all lineages fetched), the `/home/z/my-project/run/` artifact store (m43–m65 campaign evidence), the `wt597` worktree (m59-menu-laws). The `macr/`, `xrun/`, GUI-branch, F778 and m60–m65 workspaces were destroyed by sandbox recycles — their surviving evidence is the GitHub issue chain, which held.

## A. Protected-main integration ledger (every accepted contribution)

| # | Contribution | Source | Integration | Resulting main commit | Tests & evidence | Final status |
|---|---|---|---|---|---|---|
| A1 | The M60–M65 build/test infrastructure stack (23 functional commits: P0-C lane, PATCH-20, BP-05, config-stamp, Helper A/B, M60 loop, nine M61 commits, three M62 commits, M65 F-65-1+OPTSIZE) | `i790/main` `652b58e2` (cherry-picked verbatim) | PR #793 (review comment `8116855789`) | merge `98fa73c0` | production build rc=0 exe **48,206,512 B** (the documented 48.2 MB profile reproduces); `s130_laws_test` 55/55 on the exact tree; zero production C++ sources touched (verified) | **INTEGRATED** |
| A2 | The M59–M65 campaign evidence records (6 commits: shared-link A/B, M61, M62, M63, M64, M65-PHASE0) | `i790/main` | PR #794 | merge `830bf61a` | tree-identity: after A1+A2, `main`'s tree is **byte-identical to `i790/main`** (verified `git diff` empty pre-push and post-merge) | **INTEGRATED** |
| A3 | M59 S637/S638 (IME picker plane + flatbuffer byte plane, 7 law families, #637) + #597 menu-subsystem wave 1 (6 law families, W38-B/W39-*/W40-1..4) | `m59-s637-s638` `393403d4` + `m59-menu-laws` `9ab3f440` (both preserved branches, base `04bc25ea`) | PR #795 (review comment `8117695221`); the documented conflict resolution (Makefile TEST_LAW: both lines) | merge `bfc74188` | **13/13 gates PASS** on the integrated tree: CORE 4/4 (simple, s130 55/55, gp582, w15), LAW spots 4/4 (lifecycle, input_pipeline, linear_layout, t280), `s637` **56/56**, `s597` **29/29**, affected `s262`/`s41`/`s250` rc=0 | **INTEGRATED** |
| A4 | The 371/372/373 campaign lineage (the `d0eec40e`-associated contribution: Suntimes/Time4j rules, TouchDispatcher claim law, Process Death 3→0, 124/124, binary `267bf47d`) | old lineage, 2026-10-03 | none required | already in `main` via the M42 re-root content | source-verified on `main` `bfc74188`: the 371-CLOSEOUT TouchDispatcher claim-law block, EnumSet/TimeUnit/loadXmlMetaData/MatrixCursor/AtomicFile/ContentResolver families all present | **DUPLICATE (already integrated)** — comment on #371 |

**Final protected `main`**: `bfc741887990baec992267d161ee0bc7cccc13b3` (ancestry `04bc25ea` → `98fa73c0` → `830bf61a` → `bfc74188`, fetch-verified post-merge).

## B. Historical Issue-comment ledger (backfill posted this campaign, all URLs read back)

| Issue | Comment URL | What it documents |
|---|---|---|
| #790 | `issues/790#issuecomment-8117707707` | the M66 readback: the three integration groups with SHAs, the branch/PR state reconciliation (incl. the re-root finding), the honest backlog |
| #612 | `issues/612#issuecomment-8117707988` | the build-perf ledger now on `main`; the 48.2 MB reproduction; what remains open |
| #637 | `issues/637#issuecomment-8117708224` | the S637/S638 LANDING comment (the M59 draft with placeholders filled with real values: commit, gates, honest battery scope) |
| #597 | `issues/597#issuecomment-8117708472` | the wave-1 LANDING comment (laws table, merged-tree 29/29, the NOT_RUN uNote witness honestly recorded, the remaining 12-law ledger) |
| #626 | `pulls/626#issuecomment-8117708754` | the wave-9/wave-10 ancestry reconciliation: old lineage, NOT mergeable, the port path |
| #776 | `issues/776#issuecomment-8117709012` | the three-item authorized GUI scope assessed against current main, with the fresh solitaire reproduction; the reference branch = LOST-LOCAL-ONLY; the next wave |
| #123 | `issues/123#issuecomment-8117719138` | the first SHA-pinned sourcing of solitaire_cg + the D1/D2-class defect REPRODUCED (evolved form) |
| #606 | `issues/606#issuecomment-8117719391` | F-D/F-E remain the two source-confirmed open items; item-3 stands withdrawn; the M66 gates re-ran the layout family |
| #599 | `issues/599#issuecomment-8117719631` | the parked-work classification: F-649 IN MAIN, F-652 IN MAIN (as F-NEW-875), F-661a equivalent (F-NEW-809), S42/S43 the recorded frontier; CPU Stats stays PARTIAL |
| #371 | `issues/371#issuecomment-8117731598` | the d0eec40e-lineage re-verification: already in main via the re-root; DUPLICATE; no action |
| #770 | `issues/770#issuecomment-8117731992` | the build-architecture record now on main; rejected experiments preserved |
| #582 | `issues/582#issuecomment-8117732269` | the master-audit M66 delta summary |
| #573 | `issues/573#issuecomment-8117739680` | the anchor record: the m59 branch's 16/16 gates stand; the integrated-tree rerun is the standing resume item |

## C. GUI completion ledger (the authorized #776 scope)

| Item | Reproduced? | Root cause | Implementation | Evidence | Status |
|---|---|---|---|---|---|
| D1/D2 solitaire board rendering | **YES (evolved form)** — 1080×1920 pin `39411dd8…`, 99.2 % background, content only at y=1136–1229 + y=1878–1890 | not yet root-caused (the card-grid draw family — next wave's first-divergence trace) | none this session (honest: the session budget did not cover a law implementation + gate cycle after the integration campaign) | screenshot SHA-256 `c28aa8a7211b1a7b…`, report + api_calls in `gui/` | **PARTIAL — reproduced, root cause queued** |
| Item 2 (Back/Home) | no target-app evidence in hand | — | none (per the owner's own "only where needed" rule) | — | NOT_STARTED (honest) |
| Item 3 (notifications) | OBSERVED gap (`notify` leaves no api_calls row — #599, 2026-12-25) | the F-NEW-695 headless-store contract | none this session | — | QUEUED |
| F-D `drawRoundRect` RectF overload | source-confirmed (#606, 2026-12-24) | the active handler reads float slots only | none this session | — | QUEUED (top item-1 candidate) |
| Reference branch `agent/system-ui-independent` | — | never pushed; workspace recycled | none possible | the 14 KT artifacts survive on #776 (SHA-verified at publication) | **BLOCKED / LOST-LOCAL-ONLY** |

## D. Remaining backlog (exact blockers, locations, next actions)

1. **#599 S42 F-NEW-880 + S43 F-NEW-883** — spec complete in the #599 comments; implementing workspace destroyed; next action: reimplementation from spec + real APK run (CPU Stats stays PARTIAL until then).
2. **#597 remainder** (W38-D, W39-1/3/9/10, W40-5..8, W41-*, W45-2, W46-6) — recorded on #597; needs the wave-2 migration.
3. **PR #626 wave-10 dev-so profiles** — old lineage; next action: port onto current main's dev-so lane, compare against OPTSIZE/FASTPROFILE.
4. **The 118-member battery resume + 16-anchor rerun on the integrated tree** — M59_CHECKPOINT.md §5's exact resumable procedure; the standing regression-completeness item.
5. **GUI item-1** — the solitaire first-divergence trace (pinned target), F-D, F-E.
6. **s18/s20 lanes** — old-lineage content; the M58 audit's gap map (`04bc25ea`) remains the authority for what they uniquely contain; no current-lineage loss is claimed.
7. **xrun/ external-tool experiments** — workspace destroyed; nothing recoverable beyond what the issue chain records; the M65 auxiliary-tools report (on `main` via A2) is the standing distillation.
8. **F778-11** (`f778-11-preferenceactivity-listview`, commit `1a296069`, patch artifact 37) — not on GitHub (verified by API), no local artifact found; BLOCKED on any surviving copy; the #778 law itself (F-NEW-946) is closed and its family landed in M55 Wave A.

## E. Final protected-main verification (executed, results)

1. Fresh fetch post-merge: `origin/main` = `bfc741887990baec992267d161ee0bc7cccc13b3`.
2. Reachability: `98fa73c0` (PR #793 merge), `830bf61a` (PR #794 merge), `bfc74188` (PR #795 merge) all on `origin/main`'s first-parent chain; the 29 i790 commits' CONTENT all reachable (cherry-picked + merged; tree-identity proven).
3. PR states: #793 MERGED, #794 MERGED (closed), #795 MERGED; #626 OPEN (reconciliation comment posted); #791/#792 unchanged (merged into i790/main, their content now also on main via A1/A2).
4. Issue comments: 13 posted, every URL read back from the API response (the ledger above).
5. No accepted work remains stranded only on `i790/main` (tree-identical to main) or on an isolated contributor branch (both m59 branches' content merged via PR #795; the branches remain on origin as the provenance record).
6. Everything still blocked is itemized in D with the exact reason.

## Verification raw logs (this directory)

- `build_int1.log` / `build_int1_g0fix.log` — the two production builds (the first reproducing the documented 81.7 MB stale-object failure mode, the second the clean 48,206,512 B).
- `gates_final_summary.log` + `gates_m59_summary.log` + `gate_run_*.log` — the 13/13 integration gates on the integrated tree.
- `gui/` — the solitaire pin: screenshot (SHA-256 `c28aa8a7211b1a7b…`), report, api_calls.
- `comment_*.md`, `pr*_body.md`, `pr793_review.md`, `pr795_review.md` — the exact texts posted (URLs in ledger B).
- `merge*.log/msg` — the two m59 merge resolutions.

## Honest non-claims

- The 118-member battery was NOT rerun in full on the integrated tree (the branch-of-record battery was honestly PARTIAL 81/118 at the owner-ordered stop; the M66 gates are the M65-adopted CORE+LAW set + both new members + the three affected members).
- The 16-anchor gates were NOT rerun on the integrated tree (the branch-of-record 16/16 record stands; the rerun is backlog item D4).
- No GUI law was implemented this campaign; D1/D2 were reproduced and specified, not fixed.
- GCC 16, clang, mold/lld, wave-10 profiles: not attempted (unchanged standing queue).
