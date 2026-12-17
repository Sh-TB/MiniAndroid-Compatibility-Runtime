# M33 ISSUE AUDIT MATRIX (Phase 4 — the 80/20 review)

> Session: M33, 2026-12-17/18. HEAD b7dbb17a (pushed to remote main this session,
> API-verified). Classifications use the standing enum: IMPLEMENTED / TESTED /
> OBSERVED / PARTIAL / BLOCKED / PENDING / REJECTED.

## 80% — active, recent, directly related

| issue | GitHub state (verified via API) | M33 finding | classification | next action |
|---|---|---|---|---|
| #573 Dooz | open; 48 comments; last M30 re-gate | M33 EXECUTED the full board+interaction battery (3× cold baselines, single+chained taps, 48-frame run, with/without-framework-table arms, pristine A/B pending). Failure boundary pinned: input dispatch WORKS (tap consumed by the ComposeView Lt4; target 1547), the game state mutates and a recomposition fires, but the post-tap recomposition dies in the LookaheadScope/Flow-abort frontier and the surface collapses to the window background. The board (a LazyVerticalGrid of DoozItem cells) never materializes a single primitive in y∈[320,1500]; the board Canvas lambda never dispatches. ALSO: the dooz anchor pin f3a1bfa3ab9181ce re-firmed — completed runs settle there; the M32 pin d602648e is the pre-settle frame_000 face, a timeout artifact of the M32 anchor form (timeout 90 on a run needing ~156s). | PARTIAL (interaction pipeline mapped end-to-end with executed evidence; no fix claim) | Post the M33 evidence comment; next engineering lane = the post-tap recomposition (the LookaheadScope attach chain + the kotlinx Flow-abort storm) |
| #757 clipChildren | CLOSED this session (comment + close, comment 7814368898, readback verified) | The M32 law stands on main (commit aded3d9c). M33 re-verification of the battery/law/anchors happens in Phase 6 of this session. | IMPLEMENTED + TESTED (M32) — published this session | Phase 6 re-run; nothing else pending |
| #612 build perf | open; 64 comments; M31/M32 status posted this session | Build timing re-measured in Phase 6 (M31 baseline 436s). The framework-res table restore (this session) removes the S124 degradation that M31-M33 environments carried — any app whose theme needs framework colors is affected beyond dooz. | PARTIAL (campaign) | Phase 6 build timing; consider folding the S168 restore law into bootstrap_toolchain.sh |
| #770 session-15 master | open; 71 comments; M32 matrix posted this session | Updated by this matrix (same convention as M32). | PARTIAL (living ledger) | none beyond the standing campaign |
| #748 DroidTop+ProcessLens | closed (Dec 15, M29 closure); 28 comments | No change this session. DroidTop half verified (anchor 51f4b2e1); ProcessLens BLOCKED-ARTIFACT stands. The adapter-binding chain remains the reference lane for the #757 explicit-intent gate rationale. | IMPLEMENTED+TESTED (DroidTop) / BLOCKED-ARTIFACT (ProcessLens) | none |
| #582 GP master audit | open; 61 comments; last M27 (Dec 15) | Not touched by M33 (outside this mission's scope); standing living queue. | PARTIAL (living) | GP owner |
| #617 Minos | CLOSED this session payload posted (7814367343) | No new work. | TESTED (A/B executed M31) | none |

## 20% — older issues with possible unresolved dependencies

| issue | state | M33 note | classification | next action |
|---|---|---|---|---|
| #557 tictactoe_3 + dooz Segment forensics | open; 41 comments; last Nov 10 (S211) | The dooz Segment-corruption forensics thread (Lbw0; kotlinx Segment family, "scan-claim state interleaving") predates the M28 array-covariance fix and the M28+ drain fixes; the current frontier (LookaheadScope/Flow) is a different family. The tictactoe_3 achievement record stands. | OBSERVED (historical record) | Recommend closing as a completed record (the engineering lineage lives on #573); owner decision |
| #759 layout-geometry charter | open; p0 labels | Not touched; the 10-app charter stands as filed. | PENDING | standing |
| #758 AnotherMonitor | open | Anchor e66aa634 verified in the M33 anchor matrix (Phase 6). | OBSERVED | standing |
| #762 Opera Mini campaign | open | No M33 work (outside scope). | PENDING | standing |
| #720 spy verification | open | No M33 work. | PENDING | standing |
| #725/#713/#712/#704/#703/#701/#700/#698/#697/#696 (LAYOUT-GEOMETRY family) | open | Not touched this session; the family remains the layout-law backlog. | PENDING | standing |
| #717 Yar-e-Komaki queue | open | No M33 work. | PENDING | standing |
| #707 knowledge audit | open (updated Dec 16) | The M33 session recovered the framework-res restore law (bootstrap_toolchain.sh → android-34.jar → resources.arsc, size-pinned 16,424,688) — a knowledge-fragility item this session closed in practice. | PARTIAL | standing |

## New evidence produced this session (folded into existing issues, no duplicates)

1. **The dooz anchor pin correction** (→ #573 + #612/#770 records): completed 16-frame runs settle at f3a1bfa3ab9181ce (3/3 byte-identical, REAL_APP_CONTENT, rc=1 end-of-run wall-budget artifact). The M32-recorded d602648e8e401895 is the pre-settle launch frame (frame_000) captured by the M32 anchor form's timeout-90 kill — NOT an environment drift. The anchor form must give dooz ≥400s wall.
2. **The framework-res table recovery** (→ #573 problem #1 durability): tools/android-34.jar restored via the repo's own scripts/build/bootstrap_toolchain.sh (Maven Central, robolectric android-all-14), resources.arsc 16,424,688 bytes == the S168 pin, extracted to miniandroid/framework_res/ per the S168 law. The with-table A/B runs in this session's battery 2.
3. **The board + interaction pipeline map** (→ #573): full evidence battery (above).
