# ISSUE_READ_LEDGER — MASTER MISSION 5 (GATE 0A)
Session 2026-12-06 (late). Token: new PAT installed (.secrets/gh_token, gitignored). Auth verified: login Sh-TB, repo push+admin TRUE. Remote main after push: `3613f053dd418d3ec56f89631a679265a53aba18`.

## Coverage
- Open issues at fetch: **631** (7 API pages, per_page=100). EVERY open issue body + full comment history archived to `docs/issue_forensics/issues/<n>_body.md` + `<n>_comments.md` (1,150+ files). Machine inventory: `docs/issue_forensics/open_inventory.json`.
- Deep-read (body head/tail + status-scan + latest comments): the 19 mandatory trackers (below) + strategic tails of #599/#755/#757/#597/#760/#761/#475.
- Uninspected remainder: the ~612 non-tracker issues were archived but only title/count analyzed; per-issue verdicts pending batch rounds. Continuation cursor: next batch = GAME-0xx compatibility reports #25–#100, then [EXEC] #11–#24.

## Mandatory tracker ledger

| # | Title (short) | State | Body+comments read | Verified status / corrections | Next action |
|---|---|---|---|---|---|
| 756 | MASTER-PLAN 12-phase ~170-task campaign | open | YES (17 comments) | Phases 0–3 closed with pixel proof via artifacts; DroidTop ENG-001/002 landed (commits de09dc0be/bf679be64/f99b15c78 — now on remote main); G-0 push gate was BLOCKED, now OPEN (new PAT pushed main) | LAW-1 progress comment posted this session; continue phase order |
| 705 | DEX BOOLEAN dropped by 574 INT32 tests | open | YES (7 comments) | `3870fe36e` CONFIRMED on remote main; remap verified at BOTH converter sites (invoke.cpp:5541 live, engine.cpp:37267 mirror); 15/15 law pass recorded. Reader-layer law = sufficient; 574-site migration NOT needed | No new work; only re-verify on next battery run |
| 707 | Knowledge/source reconciliation | open | YES (24 comments) | T281 supersedes T280: bridge chain = live dispatch; new laws go into split TUs/domain files, NEVER dalvik_engine.cpp; MINIANDROID_BRIDGE_ROUTE=1 = first diagnostic; monolith fate = standalone decision. NEW discrepancy found this session: F-NEW-8xx ID collisions (see below) | Collision disclosure posted on #707 |
| 627 | Research hub (18 findings E-01..E-05, RC-1..3) | open | YES (42 comments) | RC-1 (#607 `19ee074a`), RC-2 (#606 K-3), RC-3 (PR #626) still NOT merged; 15-patch #754 artifact stack delivered via `git am` onto ac5beb2cf; mainline integration of that stack UNVERIFIED on current main | Integration audit = queued PHASE 10 |
| 582 | Living Dalvik/runtime correctness program | open | YES (53 comments) | dex-parser hardening + six-pin wall byte-exact; F754-L1 gravity START/END fixed on artifact stack; verify-branches were sandbox-lost, reconstructed as #754 artifacts | OOM root-cause + F-818-nio wave comment posted this session |
| 583 | Cross-lane integration failures | open | YES (31 comments) | GLES NEW-1 fixed; dialog-dim patch 16 on artifact stack; SR (blank-screen) = `miniandroid run` never reaches software_renderer RenderPipeline in either mode | Keep as reference; SR frontier still open |
| 719 | LAYOUT-GEOMETRY-001 tracker (84/84 battery) | open | YES (9 comments) | 84/84 green; converge-main (bf6b9a7a+30d3ea16) NOT on GitHub (403 PAT); **#759 published as the mission charter = definition of done** | Pixel-acceptance work proceeds under #759, not a new issue |
| 718 | Layout mission consolidated brief | open | YES (7 comments) | Overlap: same mission as #719; tracking role superseded by #759 | Duplicate-scope identified; no independent work |
| 729 | Layout governance record | open | YES (2 comments) | Wrong closure drafts withdrawn (lesson: ID uniqueness AND narrative uniqueness tests); #759 authoritative | None (governance only) |
| 728 | KT-001 canonical handoff policy | open | YES (20 comments) | HANDOFF.md §R generic rules absorbed (raster assertion, pixel-census law, attachment-order check, TESTED/BLOCKED separation, probe battery reuse) | Follow in every wave |
| 717 | YAR-E-KOMAKI permanent queue | open | YES (16 comments) | G-0 (Contents:write 403) now RESOLVED by new PAT (push succeeded) — queue's "authorized pusher" action now executable by main coder | Pusher action for artifact bundles = candidate wave |
| 695 | 50-target runtime pass | open | YES (7 comments) | 13/50 executed with receipts; 37 remaining; push was blocked (commits 24b47ec2+fa434463 local-only) | Batch execution program continues |
| 599 | CPU Stats campaign | open | YES (54 comments) | F-NEW-696 re-landed on linear main (boot→live faces byte-exact ×3); remaining: G9 cpufreq | Cross-link only |
| 755 | F10 legacy android.R.color | open | YES (13 comments) | Verdict 12-04: PARTIAL-APPROVE, NOT landed on main; the YK F-NEW-759 law exists as artifact 15 | Mainline-land verification queued |
| 757 | Nine small-API silent no-ops | open | YES (2 comments) | `c1d1a20ec` + follow-up `f2fcbea39` CONFIRMED on remote main (merge-base verified) | Closed-state work; no repeat |
| 597 | OpenCalc/X-plore options epic | open | YES (body + 6 comments) | W37-r4 recovery @ 6d082c4f; 3 commits await push; batteries 52/52, wall 46/46 (another lane's active workstream) | Do not duplicate; monitor |
| 760 | CODER-06 achievements index | open | YES | Session ledger S1–S19 preserved | None |
| 761 | X-plore campaign | open | YES (6 comments) | F-NEW-831 proc/mounts + F-NEW-832 value-key stamping landed on worker branch dd2ef097 (artifact bundles) | Integration audit candidate |
| 475 | TicTacToe master tracker | open | YES (many comments) | 43697be3f: ObjectMap exonerated; gdx-freetype shim (68 natives) + JNIBridge initFreeTypeJni real + BufferUtils arms landed on main. THIS SESSION extended the chain: LANE-B OOM root fix + F-818-nio + F-816 shape fallback (2f83a71a2, pushed) | FT dispatch-order frontier = next (see #756 comment) |

## F-NEW-8xx ID collision (registry discrepancy, disclosed on #707)
- #756 DroidTop line used F-NEW-816/817/818 = Os-synthesis/mem/cpu% (commit f99b15c78).
- Session 2026-12-06j used F-NEW-814/815/816/817 = host-interface dispatch/Stack LIFO/FT overloads/newFace direct-serve, and F-818 = the stateful java.nio.Buffer law (commit 2f83a71a2).
- Same IDs, different fixes. Future registry must disambiguate (e.g., suffix -nio / -droidtop) and the next achievement index must list both with their commits.

## Commit-identity matrix (local vs remote main)
| Commit | Content | Remote main |
|---|---|---|
| 86c34fd06 | M3c session ledger | ON main (pushed) |
| 2f83a71a2 | LANE-B bound law + F-818-nio + F-816 shape fallback + probes | ON main (pushed) |
| 3613f053dd | docs commit (session continuity) | ON main = current remote HEAD |
| 3870fe36e | #705 BOOLEAN reader-layer law | ON main (pre-existing) |
| c1d1a20ec / f2fcbea39 | #757 nine small-API arms | ON main (pre-existing) |
| 43697be3f | #475 FT shim + BufferUtils arms | ON main (pre-existing) |
| bf6b9a7a + 30d3ea16 | layout converge-main | NOT on GitHub (lane-local; #719) |
| dd2ef097 | X-plore worker branch | NOT on main (artifact bundle; #761) |
| 19ee074a / d72c87e4 / 5e4dc881 / 63e84e58 | #627 RC-1..3 + verify branches | NOT merged; artifacts on issues |
