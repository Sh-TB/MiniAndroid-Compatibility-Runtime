# M32 Issue Backlog Audit Matrix (2026-12-17)

Census base: `download/m31_issue_census.tsv` (2026-12-15 snapshot, 633 OPEN).
Refresh: GitHub HTML fetches this session (anonymous API exhausted 0/60 on the
shared IP; tracker reads via web). Review distribution: 80% active/recent/
blocked/partial lanes, 20% older resolvable lanes. Publication status: ALL
GitHub writes BLOCKED (no token in sandbox) — payloads staged as
`docs/pending_comments/` files; publish when a token holder returns.

| # | Tracker state | Actual source state | Runtime/test evidence | Remaining acceptance | Depends on | Next action | Owner |
|---|---|---|---|---|---|---|---|
| 770 | OPEN (70c, master ledger) | Campaign tracker; M29/M30/M31 lanes landed on main | battery 102/102 (M31); anchors 7/7 | token holder publishes M31 payloads | token | campaign update post | Main Coder |
| 757 | OPEN (6c) | **F-NEW-777 LANDED (M32 commit aded3d9c)**: the clipChildren CHAIN LAW — explicit-intent gate + separate clip777 carrier; setClipChildren(true) clips the subtree (canvas set_clip + replay clamp + f053 funnels), false = one-level escape hatch, default = inert | **TESTED**: m32 law test 20/20 (A-E groups incl. the gate); battery-seq **103/103** rc=0; 7-anchor matrix 6/7 MATCH-PIN (droidtop default-on drift REPAIRED: 51f4b2e1) + patched-vs-pristine **7/7 byte-identical** (the surviving m31_bin_pristine A/B on-machine) | publish + close (payload to stage with the M31 family — same token-blocked queue); honest boundary: no corpus app dispatches setClipChildren in a pinned window (activation unit-pinned, inertness anchor-proven) | token | close payload joins the M31 queue | Main Coder |
| 573 | OPEN (45c, Dooz ladder) | 20→30-problem ladder; UI chrome renders on main (dooz anchor green in every zero-drift matrix since M29 — NOTE: the dooz face is ENV-SENSITIVE: f3a1bfa3... (M30 env) vs d602648e... (M31 env, 3× identical within-session); board region still empty (problem #2 recomposition starvation) | anchor row byte-identical across M29/M30/M31 binaries (within-env) | board materialization via real gameplay; ladder rows re-gated post-#757 | #757 clip law (M32) may affect compose clipping | re-run dooz ladder evidence after F-NEW-777 lands; target the board boundary | Main Coder (next lane) |
| 767 | OPEN (3c) | IMPLEMENTED on main (00b44c8e res_config fan-out; M31 re-census 6/7/4 TUs vs 35/34/33) | M31 TU census | publish + close (payload staged) | token | close payload | Main Coder |
| 768 | OPEN (2c) | IMPLEMENTED M31 (shadow_view_types.h split, commit 357a37b5; 29→22 TUs −24%, instruction-verified neutrality) | battery 102/102 effective; anchors 7/7 across pristine/S291/split | publish + close (payload staged) | token | close payload | Main Coder |
| 617 | OPEN (27c, Minos) | Game COMPLETE (played to WIN Dec 3+); view-size family root fixed (S20 25bcad01); M31 A/B executed (3/3 deterministic, REAL_APP_CONTENT, pin sha256-verified) | A/B 3/3 byte-identical (face 19127e69716a3b5d) | publish + close (payload staged) | token | close payload (recommend CLOSE) | Main Coder |
| 612 | OPEN (63c, build campaign) | Wave 3 in progress; #768 split landed (the campaign's first TU-split precedent); DEV=1 fast profile live | 100-cycle incremental loop 0 fail/0 drift (M31) | dalvik_engine.cpp split evaluation | #768 methodology | campaign status post (payload staged) | Main Coder |
| 722/#39 | OPEN | LANDED m30 (3f1acec8, S289 navigation + S264 hit-stacking); S291 closed the style-method boundary | complete-game evidence (M30) | publish + close (payload staged) | token | close payload | Main Coder |
| 702/#738/#721 | OPEN | LANDED m29 (alpha law / --type law / canvas-size law) | battery + anchors (M29/M30/M31) | publish + close (payload staged) | token | close payload | Main Coder |
| 759 | OPEN (13c, P0 layout-geometry charter) | LAYOUT-GEOMETRY-001 charter; sub-lanes partially absorbed by later law waves | — | charter refresh vs current renderer | #757 | re-audit after clip law | Main Coder |
| 748 | OPEN (27c, DroidTop+ProcessLens) | adapter-binding chain fixed (F-NEW-752f/g/i); droidtop anchor 51f4b2e1 green every matrix | anchor evidence | full-app acceptance rows | — | re-verify on current tree | Main Coder |
| 758 | OPEN (6c, AnotherMonitor) | anchor e66aa634 green every matrix since M29 | anchor evidence | campaign close criteria | — | status refresh post | Main Coder |
| 762 | OPEN (39c, Opera Mini) | no new lane this session; blocked on rendering subsystems beyond current scope | — | campaign re-scope | — | hold | Main Coder |
| 720 | OPEN (34c, CPU Spy transfer) | transfer lane staged (source-faithful port plan); not started | — | dedicated session | — | queue | Main Coder |
| 599 | OPEN (79c, cpustats coder) | knowledge lane; cpustats anchor d200915c green every matrix | anchor evidence | coder continuation | — | hold | CPU coder |
| 766 | CLOSED (Dec 15) | Mancala F-NEW-820 complete | — | — | — | done | — |
| 11/33/353/20 | OPEN (legacy) | previously gated on #124; no new evidence | — | fresh triage (stale lane) | — | next-session 20% lane | Main Coder |

## Disposition counts (this audit)
- LANDED on main awaiting publication: #722, #39, #702, #738, #721, #767, #768, #617 (8)
- ACTIVE development (this session): #757 (F-NEW-777), #612 (build campaign continuity), #770 (ledger)
- NEXT lane: #573 (Dooz board materialization — the P5 lane per the priority law)
- HOLD/queue: #759, #748, #758, #762, #720, #599, legacy #11/#33/#353/#20
- 80/20 split honored: 80% on the active/blocked/partial family above; 20% legacy triage rows.
