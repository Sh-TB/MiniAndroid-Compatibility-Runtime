# S21 MISSION LEDGER — the continuously executed queue

Schema: `miniandroid.s20_backlog.v1` (continuation) · Created 2026-12-11 by the Main Coder (S21+ mandate: multi-batch execution, ≥50 missions, the 30/25/25/15/5 allocation). Statuses: IMPLEMENTED / TESTED / OBSERVED / PARTIAL / BLOCKED / PENDING. Update law: reassessed after every batch; nothing silently dropped.

**Batch 1 record (2026-12-11, executed, M1–M18): main `2f9f3a35→bb5aacd0` — repo recovered from a full sandbox recycle (fresh clone + token re-established); CODER-06 S34–S39 integrated (bundle SHA-verified, gates 10/10, deep run verified, VLM pixels, zero-drift A/B, published `5608caf7`); the WAVE-3 fixture-resolution fix taken over per the #769 hand-off (r25 2/12→14/14, s234 4/15→15/15, s235 5/17→17/17, s236 16/17→17/17; battery-seq **78/78**; `9a73f0c5`); — the F-NEW-762L "two writers, one counter" law (10/10 + zero-drift; published); #759 recovered (patch SHA `283f73ad…` VERIFIED, preserved in-repo; verdict recorded; F-LGEO-16 located on main); governance repair 635→0 violations (`bb5aacd0`). Opera Mini + Minos end-to-end proofs remain BLOCKED on APK re-fetch.**

---

## P0 — runtime core (the 30% lane)

1. **F-LGEO-16 — the theme-blind Button default fill** (#759 finding, ON MAIN at `src/runtime/execution_engine.cpp` ~L5083: the hardcoded `0x6F/0xA8/0xDC` face + `0x50/0x7F/0xAB` edge). A Button without `android:background` renders flat blue regardless of theme. FIX DIRECTION: resolve the default from the app theme (the ARSC theme channel — `?colorButtonNormal`/window background + the dark/light distinction) with the AOSP Holo/Accent fallback; constants; inset+stroke SHAPE law stays. Acceptance: a law test with a a light- and dark-theme fixture + the 4-APK zero-drift matrix (the pinned apps' buttons all carry their own backgrounds).
2. **#762 Opera Mini end-to-end proof** — the choke-point law is in (`s762`-aligned ` `__al_n__` law done); the registrar chain itself (16 registrars → size>0 → addAll → discovery list → Class.forName) must be re-verified on the pinned APK (`46935454…` sha-pinned). BLOCKED: external APK, github-only egress. Owner action: fetch on an unrestricted network host, run the the campaign matrix, update #762.
3. **Minos A/B** (`de.tcrass.minos_10004`, sha `af769233…`): same blocker; re-fetch + run ` expect rc=1→0 with maze geometry live (TR-617 acceptance).
4. **AnotherMonitor pc=663 ServiceReader + pc=1778 view-field family** (#758/#769 lanes): the /proc per-pid modeled channel (10) + the view-field read family.
5. **DroidTop `d.b` app-owned enum throw chain** — classify per §E + the rc=0/13ev vs rc=1/14ev S20-record discrepancy** (recorded on #599's notice): the exact S20 matrix command/timing must be re-identified or the S20 record corrected as non-reproducing. OBSERVED + AUD.
6. **The full String.split regex engine** (wave-4): `[;,]`, `\\d+` patterns.
7. **CPU Stats title VISIBILITY stage** (F-NEW-876): Toolbar DEX `onMeasure`/`onLayout` stack title/menu children below the 147px bar and the ScrollView overpaints. The STORED-not-VISIBLE frontier — the engine layout pass + the overpaint ordering are the suspected families. Evidence entry: #599 S39.
8. **The LayerDrawable composite binding** (S38's honest frontier): the one-time theme layer-list write (`res/qC.xml`) still BLOCKs on the composite getDrawable branch.
9. **CPU Spy (#720) — reuse the CPU Stats laws on the nearest monitor cousin** (source-first, pinned `cpuspy_204.apk` — also external-blocked in this environment).

## P0 — build, compilation & infrastructure (the 25% lane)

10. **The integration checklist MUST run policy_validator + tracker_validator on the merged tree BEFORE push** — the S21 first integration shipped 635 violations (fixed in `bb5aacd0`); never again. Candidate enforcement: extend `tools/path_audit.py` families or a pre-push hook.
11. **Incremental-build correctness spot battery** after every integration wave (the s20 wave pattern): make -j2 rebuild wall + the focused gates + the 4-APK matrix; record wall-time in docs/build/ (S21 baseline: full 398s + 394s + 14-31s incremental on this host).
12. **battery-seq in CI-cadence**: a `make battery-seq` run per integration wave (78 tests, ~90 min on 2 cores) — plus the core battery (3) — the wave-3 acceptance.
13. **Disk budget watch**: this host's 9.9G overlay — the miniandroid build+test tree peaks ~6.5G; prune `build/tests/*` binaries after a battery wave (the battery-seq delete law does this); monitor before every wave.
14. **F-BR-1 the -j2 OOM face on the heavy TU pair** (S20 finding): still un-mitigated; the -j2 link OOM'd once (S16 era) — keep the heavy-TU rule flagged; measure again after the next toolchain change.

## P0 — issues, contributor review & integration (the 25% lane)

15. **The tracker lane's waves 1–2 re-authoring** (#770 notice): the §2.2 focused-tracing layer + the EventBus drain fix + the followups were lost with the with the lane sandbox (never attached; commits not in remote). Re-author on the tracker specialist's lane against `bb5aacd0`; the registry records TR-770-3/4/5 re-emit from re-created when the work lands. Owner: Tracker Coder.
16. **#769 close-out**: the last checkbox is answered (this wave); re-verify the wave-3 r25/s234/s235/s236 numbers stay green on the NEXT integration (the law battery now covers them — battery-seq 78/78 includes the four).
17. **The #745/#599 coder-06 reconciliation** — CODER-06's workspace (`coder06/v071` branch) never existed on the remote; the the bundle was the only artifact. DONE (integrated `5608caf7+); the lane can rebase its workspace on `bb5aacd0`.
18. **The 9 unaddress "Return to Issue-First Workflow" issues (#739/#740/#742/#743/#744/#745/#747/#748/#749/#750)** — screen each for attached artifacts (the #745 pattern: bundle + sha + receipts). The S20 review covered the claims; next pass: fetch each one's latest comments and reconcile any newer artifacts against main `bb5aacd0`.
19. **#581 A-R4 knowledge transfer (58 open families)** + #756 master plan 12-phase: triage into the P1/P2 runtime queue (the 581 R25 dispatch matrix is now 14/14 green — the wave-3 law closed one family).

## P1 — testing, regression & correctness (the 15% lane)

20. **The 4-APK pinned matrix is THE integration gate** — re-run on every wave (zero-drift law); the S21 A/B protocol (pure-main worktree build vs integration build) is the template.
21. **Test-all reconciliation**: the S39 record said "test-all 79 pass + 4 fail"; battery-seq (78/78) covers TEST_LAW only — run `test-core`+`test-hostile` (the mandate's full-suite face) on the next integration to close the loop.
22. **The nomanifest fixture + the corrupted-arsc fixture** (CODER-05's audit faces) — spot-check in the next wave.
23. **The dormant monolith parity wave** (S18-FU1): DALVIK_SPLIT=0 full build + battery after the wave-3 mirror edits (the LANE-B fix + the viewsize fix both touched the mirror) — a periodic law.
24. **VLM pixel verification as a standard receipt** — the S21 CPU Stats face (8 rows + card + nav icon) is the template; capture the render the claim into a VLM receipt when pixels are the acceptance.

## P1 — tracker coordination (the 5% lane; implementation = Tracker Coder)

25. **§2.2 focused tracing** (S20 backlog #11, unchanged) — the tracker specialist's lane.
26. **TR-770-3/4/5 registry re-records** — re-emit from the re-authored waves 1–2 when they land (see #15).
27. **tracker records for the S21 waves** — the two-records law (10%): the S21 integrations record TR rows (CODER-06 chain + wave-3 fix + 762 law) in `canonical/tracker_records.json` — PENDING this wave (the next contributor's receipt task; do not duplicate the specialist's registry).

## P2 — runtime families (the S20 queue, unchanged unless progressed)

28. #573 render-ladder #2 (framework text-on-canvas). 29. String.split regex (see #6). 30. Per-pid /proc family (see #4). 31. UI lifecycle edge cases (#769 lanes). 32. Event dispatch. 33. Graphics. 34. Input. 35. Threading. 36. JNI. 37. File/storage. 38. Persistence.

## P3 — architecture & knowledge (the S20 audit follow-ups)

39. **The scripts/ consolidation (D1: 2,546 loose session scripts)** — the M2/M3 additive migration plan is executes on its schedule; this S21 added session scripts stay in the workspace (not the repo) per the doctrine.
40. **KNOWLEDGE_INDEX regeneration** after the wave-3 re-authoring lands (the tracker docs fold in when waves 1–2 arrive).
41. **F-LGEO-16 finding → the knowledge record + the #759 verdict page update** (this wave closed the recovery; the defect pointer stays in item #1).
42. **docs/corpus/EXTERNAL_APK_PINS.md**: add the Opera Mini + CPU Spy + Minos re-fetch instructions for the blocker table (one host, three pins).

## P3 — campaign & app queue (from the issue set)

43. X-plore 4.53.08 (#761, 10 AOSP laws). 44. VLC 3.7.2 (#765). 45. Telegram 13.4.4 (#763, SIGSEGV families). 46. Markor (#655). 47. Loop Habit (#674). 48. Shattered PD (#671). 49. Tetris #642 finish (#721). 50. Memory Game #39 provenance (#722). 51. dooz render ladder #2 close (#573). 52. Mancala #766 full-game proof. 53. DroidTop+ProcessLens #748. 54. a2048/cpuspy regression pins (external, same fetch wave). 55. AnotherMonitor #758 100% chain.

*Next checkpoint: Batch 3 — lead with the #573 compose-local provider chain (who provides LocalLayoutDirection on the W21 lineage — the Lyl;/Lfb1; provide path), then F-LGEO-16 (the theme-blind Button), item #18 (the 9 issues), item #10 (the validator-before-push law).*

---

**Batch 2 record (2026-12-11, executed, M19–M23 — the #573 P0 navigator-gate mission): main `a952cd10→e5344aea`.** The HIGH-OUTPUT mission's P0 executed per its 10-step procedure: gate REPRODUCED on main a952cd10 (dooz d602648e, 13× Navigator ISE, app-boundary); the CNFE lead REFUTED (fires in ALL runs incl. golden — R8 string-only reference, caught by <clinit>'s catch-all); the framework-table confound REFUTED (S124-FWRES loaded via env, face unchanged); the real first divergence = the androidx.startup discovery loop `Lkc;->c` minting `live_n=0` over the BaseBundle.keySet() view. TWO convention-law fixes (the S27-W5 dual-store doctrine, #762 precedent): F-NEW-878 (BaseBundle.keySet + ContentValues.keySet/valueSet at all 4 sites — live + both monolith mirrors) and F-NEW-878b (the F-064 Map view family — values()/keySet()/entrySet() views now also carry heap slots). NEW s878_keyset_dual_store_law_test 12/12 (pre-fix 6/12 reproduces the exact failure face on the preserved pre-fix binary). dooz ×3 cold: nav_ise 13→0, the 3 initializers DISCOVERED+INSTANTIATED (golden-chain parity). 4-APK pinned matrix A/B ZERO DRIFT (Mancala/CPU Stats/AnotherMonitor/DroidTop — the DroidTop pin sha-verified, manifest pkg io.github.xtratter.droidtop). Focused battery + core + hostile ALL GREEN (s25 4/4, s762 10/10, s646 15/15, s263 17/17, s64 10/10, s130 51/51, gp582 12/12, g04 24/24, g06g08 ALL, resource 18/18, m3_laneb 11/11). policy_validator 0 violations/5 pre-existing warnings. #573 updated (issuecomment-7616229494). HONEST: the gate is NOT closed — the composition now dies LATER at `IllegalStateException "CompositionLocal LocalLayoutDirection not present"` (Lwo;.j pc=97 → Lbp;.b → uncaught MainActivity.onCreate pc=317, first_missing_stage=APP_DRAW_OPS); the remaining blocker = the compose CompositionLocal provider chain (the T279-C2 "compose effect-order + nav state-machine" family) — promoted to ledger item #1 (below); the S24 dispatch-commit b2b7ef25 identified as the regression-era commit (fixed FORWARD via the dual-store, not reverted). Item #21 (test-all reconciliation) CLOSED this batch (core+hostile run on the new binary, all green).
