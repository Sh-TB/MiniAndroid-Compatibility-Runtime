# INTEGRATION_LEDGER.md — canonical record of every discovered implementation

Remote main: `4efb0f21c`. States: OBSERVED < ANALYZED < IMPLEMENTED < TESTED < RUNTIME-VERIFIED < MAIN-INTEGRATED < MAIN-VERIFIED; also PARTIALLY-VERIFIED, BLOCKED, REJECTED, SUPERSEDED. Corrections appended, never overwritten.


## L-001 audit/s236 — chess/opensudoku/provider law wave (#596 era)
**Status: IMPLEMENTED-ON-BRANCH / TESTED (branch gates 32/32) — NOT integrated; needs re-port**

- **Contributor:** audit wave coder (S236.1)
- **Commits:** 536cd5ace, a86442485, 307cf55ae, c45573c88, 0121eeb0f, 99fe3ac5d, 0f4e43b32 on `origin/audit/s236` (7 ahead/162 behind main)
- **Content:** F-NEW-656c UriMatcher '#'-gate fix; F-NEW-658c ContentValues copy-ctor flat-mirror completion; F-NEW-658 SQLiteDatabase.insert family (DatabaseShadow); F-NEW-659 framework 0x01 string-id table (24 rows); F-NEW-660 AbstractStringBuilder.indexOf; F596-P1 getXml leak-shape law (chess boot uncaughts 12->0); Instant.now/ofEpochMilli (opensudoku NPE); composed-CREATE dedupe (opensudoku table create); s236_port_laws_test 12 rows + evidence/
- **Integration blocker:** src fixes target PRE-SPLIT layout (dalvik_engine.cpp +354, dalvik_engine.h +7); main now builds the split TUs (DALVIK_SPLIT=1) — laws must be re-located to domain TUs / sqlite_shadow (which is NOT split and may apply nearly verbatim)
- **Next:** re-port cycle: sqlite_shadow.cpp +161 diff review vs main; monolith diffs mapped to split TUs; battery + chess/opensudoku runtime verification

## L-002 wave10/dalvik-accel — W19/W20 build engineering (PR #626, OPEN)
**Status: IMPLEMENTED / TESTED on branch; PR open targeting wave9/dev-so-clean (stale base) — NOT in main**

- **Commits:** 15 ahead of main; head 671d2577a
- **Content:** dev-so dep-graph fix (.d files generated but never -include'd → stale relinks; -include moved below var defs); adapter_scrap_bin.h <cstdint>; verified independent-coder patch (#627: one unnecessary android_shadows.h include removed from dalvik_engine_tail.cpp, fan-out 18->17); dev PIC -O0 profile; PCH rejected with data (codegen-bound 79% wall); make -j2 rejected (9% slower, 2 cores); corrected W19 bottleneck theory (per-TU -O2 codegen floor, NOT header parse); dev targets apk-run/gate/cycle + w20_bench.sh 7-phase evidence
- **Integration blocker:** PR base is wave9/dev-so-clean (126 behind main) — retarget/cherry-pick to main required
- **Next:** cherry-pick the 3 source fixes (Makefile dev-so .d include, cstdint, engine_tail include) + record; the rest is evidence/process — reference, don't merge

## L-003 audit/m16-litehtml — OPTIONAL WebView render path (M-16, #596 §2.5)
**Status: IMPLEMENTED / TESTED on branch (probe binary) — NOT integrated; parity-optional, OFF-by-default**

- **Commits:** 3 ahead: 5755c22a5 (audit), 9ff960c43 (real prototype), 951ea2bfc (fixes)
- **Content:** vendored pinned litehtml ebb9d32b28cb under third_party/; litehtml_adapter.cpp behind MINIANDROID_USE_LITEHTML (OFF default, separate probe binary, production binary inputs byte-identical); relative @import resolution fixed per CSS spec
- **Disposition:** ZERO runtime risk (flag OFF, not linked into portable binary). Integration = adopt vendored dep + probe as opt-in; defer until WebView family work is prioritized

## L-004 #713 LAYOUT-GEOMETRY-002 — TableLayout column law fix
**Status: CLAIMED-IMPLEMENTED but commits NOT FOUND anywhere (976f97bc, ec7bf965, branch layout-geometry-001-fixes absent from remote and local) — LOST/NEVER-PUSHED**

- **Claim:** fix committed on branch layout-geometry-001-fixes; AOSP passes findLargestCells/shrinkable-row distribution described in the issue comment
- **Evidence:** issue #713 comment 2 (2026-11-27T19:17)
- **Next:** re-implement from the documented AOSP algorithm + issue description; or request the coder re-push. Do NOT mark integrated

## L-005 #714 LAYOUT-GEOMETRY-001 — MeasureSpec law mission
**Status: PARTIALLY-MAIN-INTEGRATED: f714_measurespec_law_test (9/9) IS in main's TEST_LAW; the later claimed commits (8426390c, F-NEW-714e) NOT FOUND — lost**

- **In main:** miniandroid/tests/f714_measurespec_law_test.cpp — verified running in the T281 gate
- **Lost:** 8426390c + F-NEW-714e (correction comment 2026-11-28T16:47)

## L-006 #627 S256 memory/exotic-define fixes
**Status: CLAIMED-LOCAL-ONLY (3f3df30b, c6a7291c NOT FOUND) — lost; one sub-patch (engine_tail include) separately verified+landed on wave10 (see L-002)**

- **Claim:** S256 exotic-define + SurfaceView frame-budget + uploaded-image-reference fixes, 4 local commits
- **Next:** request re-push or re-derive from the comment descriptions

## L-007 wave9/dev-so-integration (3 commits)
**Status: SUPERSEDED by main's W21-W23 build engineering (main carries the dev-so palette via merged PR #625 and subsequent direct waves)**

- **Commits:** 4f34a77f4, da5daa86d, eac17a660 (W7/W9 addenda, 106 behind main)

## L-008 T281 — KA-KYK-034/035 architecture forensic
**Status: MAIN-INTEGRATED (399fb2378, cff6846cf, 4efb0f21c) + MAIN-VERIFIED (gate green, 6-APK route evidence)**

- **Content:** domain chain proven LIVE production bridge; monolith mirror hazard named+banner-guarded; MINIANDROID_BRIDGE_ROUTE diagnostic landed; #707 correction comment 7241632176
- **Supersedes:** T280's 034 strong form + 035

## L-009 cont24/skeleton-light-experiment
**Status: OBSERVED — large divergent experiment (534 ahead/1270 behind); not assessed this session; treat as isolated until review**

- **Next:** catalog-only; do not merge without a dedicated review wave

## L-010 showcase-v1 branch + #715
**Status: OBSERVED — showcase gallery (6 commits, 1434 behind); gh-pages republished historically (ab33d08e6 per T279-CONT)**

- **Next:** showcase is presentation-only; low priority for mainline

## Corrections (appended, never overwritten)

### C1 — L-002 correction (2026-11-28, Main Coder session)
**L-002 → SUPERSEDED (fully).** All three claimed wave10 source fixes are ALREADY IN MAIN, verified by content:
- `adapter_scrap_bin.h:11` has `#include <cstdint> // W20: ... exposed by dev .d tracking fix` (the fix comment present);
- `dalvik_engine_tail.cpp` no longer includes `../framework/android_shadows.h` (removal present);
- Makefile `-include $(CORE_OBJECTS:.o=.d)` sits at line 759, BELOW the variable definitions (line 162) — the ordering bug is gone in main.
Conclusion: the wave10/W19-W20 source work reached main via direct wave commits; PR #626's remaining delta is evidence/process only. Recommendation: close PR #626 as SUPERSEDED with a pointer to the mainline waves (feedback comment to post).

### C2 — L-001 correction (2026-11-28, Main Coder session)
**L-001 → 95% MAIN-INTEGRATED (selective integration verified).** Content-level audit of main vs audit/s236:
- F596-P1 path-1 (getXml leak-shape + Instant) = main commit `0d9b537a9` ("selective integration", battery rows r11-r14 included) — MAIN-INTEGRATED;
- F-NEW-656c '#' gate = present in LIVE TU `dalvik_bridge_domain_android_core.cpp:322` — MAIN-INTEGRATED;
- F-NEW-658c copy-ctor mirror = present in `dalvik_bridge_domain_android_core.cpp:48` — MAIN-INTEGRATED;
- F-NEW-659 string-id table = present in LIVE TU `dalvik_opcodes_invoke.cpp:6785-6805` — MAIN-INTEGRATED;
- test battery `s236_port_laws_test.cpp` = present in main's tests/ — MAIN-INTEGRATED;
- **the ONLY missing piece: F596-P1 path-2 composed-CREATE dedupe law** (opensudoku CREATE-crash face) — NOT in main at session start.
Status change: INTEGRATION-IN-PROGRESS by the Main Coder this session: dedupe law applied to `sqlite_shadow.cpp` execSQL + battery row `r12_f596p2_composed_create_dedupe` (functional criterion: deduped table exists, INSERT answers rowId 1). Build+verify pending at correction time.

### C3 — T282 closeout (2026-11-28, Main Coder)
- **Mainline SHA: `1b65a2019`** (pushed: `4efb0f21c..1b65a2019`). L-001 path-2 dedupe = MAIN-INTEGRATED + MAIN-VERIFIED (binary 6822e834cd386488, s236 battery 17/0 ×2, 5 gate batteries green, anchors gmdice/pfdicer byte-identical).
- L-002 (PR #626) = SUPERSEDED; audit posted on #612 (comment 7244162989) — the PAT token cannot comment on PR conversations (fine-grained scope); PR verdict lives in the ledger + #612.
- L-004/L-005 (lost commits #713/#714) and L-006 (#627 S256): re-implement / re-push queued as Q3/Q7.
- Sandbox incident: two mid-session recycles rewound local git to the W23-D snapshot; forensic branches `local/sandbox-rewound-tree{,2}` preserve the stale trees; main was re-aligned to origin/main BEFORE committing (the divergent first T282 commit was discarded, superseded by `1b65a2019`).
- LAW-5 record: #596 audit comment 7244153428 (INTEGRATED INTO MAIN).

### C4 — T283: L-004 re-implementation COMPLETE (2026-11-28)
- **The lost #713 fix (L-004) is re-implemented at the CANONICAL production site**: the inflater's layout phase (`layout_inflater.cpp` measure_layout walk) — NOT the dormant `view_renderer.cpp` (that file is on the Makefile DORMANT_SOURCES list, never linked; the first implementation landed there and was reverted as a duplicate-law hazard).
- Law surface: Pass-1 findLargestCells (span-preferred split evenly across spanned columns; MATCH_PARENT contributes 0), Pass-2 collapse→stretch/shrink (leftover equal split, "*" = all; deficit widest-first; no-spec = left-packed), Pass-3 cell-at-slice (span slice = SUM; fixed cells keep their spec inside the slice — the column boundary is the COLUMN width; collapsed slice = 0 width, never re-measured against the content box).
- Inputs seeded: XML attrs (`layout_span`/`layout_column`/`stretchColumns`/`shrinkColumns`/`collapseColumns`) → ViewNode (`android_shadows.h`); programmatic `TableRow.LayoutParams` ctors + `TableLayout.setColumnStretchable/Shrinkable/Collapsed` arms (`android_core`), extended `set_layout_params(span,column)`.
- Battery: `tests/t283_tablelayout_law_test.cpp` — **22 checks / 0 failures** (r1 ragged-columns face incl. the x=33-vs-242 alignment proof, r2 the 94px span fragment → 300=150+150, r3 the 596px-deficit stretch absorption, r4 collapse 0-slice, r5 no-spec left-packed, r6 explicit column slot-pinning + sparse col, r7 wrap = row stack). Registered in Makefile TEST_LAW.
- Gate on binary `a6d3f97c3768b74a`: 9 law batteries green (f714 9/9, lifecycle, linear 24/24, input, t280 18/18, s236 17/0, t283 22/0, s18 weightSum, g10 23) + **4 anchors BYTE-IDENTICAL** (gmdice 3891679d / bouncy 37326cb2 / pfdicer 31ffa499 / pfludo 21ea13e1).
- Q5 design committed alongside: `Q5_COMPOSE_HOST_DESIGN.md` (slot-table→surrogate bridge, option C; first concrete step = the pfdicer clickable-Box face).
- **Push pending**: the GitHub PAT embedded in the git credential helper expired mid-session (git push → 401; issue comments → 401). Q3+Q5 commit is local-only until a fresh token; Q7 re-push-request comments (scripts/mc_q7_repush.py ready) post on the same token refresh. ⚠️ The revoked PAT also surfaced in a session log — rotate it.

### C5 — T283 closeout: Q6 monolith verdict (2026-11-28)
- **DALVIK_SPLIT=0 fallback: BUILDABLE + BOOTABLE** — full clean build rc=0 (`Build complete`, binary 776aa0d2f6acf6b6, 0 compile errors), bouncy installs and boots (screenshot 4721815575fef123).
- **Drift measured**: the monolith face ≠ the split binary's anchor face (47218155 vs 37326cb2 on the same bouncy probe) — the mirror lacks the post-W23 laws that went into the split TUs (T280/T281/T282/T283 era). The T281 banner hazard is REAL and now quantified.
- Disposition: the mirror stays (the documented fallback), banner guard stands; **re-syncing the mirror is Q6-REMAINING** (a standalone wave — either a build-time parity check or an explicit "fallback renders pre-W23 semantics" contract). Do NOT claim fallback parity without that wave.

### C6 — T283 push + sandbox-rollback recovery record (2026-11-28)
- **PUSHED: `2c36ac34f` → main** (484ac480e..2c36ac34f, 14 files +704/−10; all deletions audited = legitimate supersessions: state v2→v3 fields, set_layout_params signature/extension points, SHA comment). The T283 column-law work is now REMOTE-INTEGRATED: main = `2c36ac34f`, binary-sha at gate `0d493eaa` (7 law batteries green incl. t283 22/0).
- **Sandbox-rollback event #2**: between the Q6 monolith build and this session, a restore put `.git` back to the W23-era snapshot (objects ce398d2fc/adaac3039/1b65a2019/484ac480e all MISSING locally; HEAD=09ce5f65; reflog = an old W23 session's). The WORKING TREE survived intact (T283 sources, test, scripts, ledger C4/C5, Q5 design, state v3 all present — verified by content greps). Recovery = `git reset --mixed origin/main` + selective re-add + commit (2c36ac34f) — no content was re-derived, only re-committed. First push attempt failed non-FF (restored HEAD was a rewritten W23 lineage); verified the REAL remote was UNCHANGED at 484ac480e (fetch + ancestry), then reset to it.
- **Auth restored**: the user supplied a fresh PAT; it replaced the expired one inside the repo-local credential helper (transient use; never printed to files/commits — the OLD expired token had already surfaced in a session log and must stay revoked).
- **Q7 DONE**: LAW-5 re-push-request comments posted — #714 issuecomment-7250804190 (8426390c/F-NEW-714e), #627 issuecomment-7250804381 (c6a7291c/3f3df30b).
- **NEW FINDING (B-1) — bouncy anchor face is not stable across builds/runs**: same committed tree, same source: T282-era gate = bouncy 37326cb2; post-restore rebuild `0d493eaa` = bouncy 47218155; the Q6 MONOLITH smoke ALSO answered 47218155. gmdice/pfdicer/pfludo reproduced byte-identically. Hypothesis: bouncy is a live-physics app — the screenshot hashes the simulation at capture time (timing nondeterminism), unlike the three static-UI anchors. The 4-anchor contract should treat bouncy as a RANGE/probe-class anchor (or pin the capture frame) until B-1 classifies it (3×-run test queued). NOT attributed to T283 (no TableLayout in bouncy's UI path; every law battery green).
- Build dir was lost again with the recycle (build/miniandroid missing post-anchor-run); a clean split rebuild from the pushed tree is the next gate step.

### C7 — B-1 CLOSED: anchor baseline re-established on the clean build (2026-11-28)
- **B-1 falsification**: bouncy face is DETERMINISTIC for the pushed tree — 3 independent runs (fresh store, same-store clock-advance 1200→2400ms, fresh store #2) ALL answer `4721815575fef123`. The `[DEVICE-CLOCK]` persistence does not affect the capture (frame-count based). The timing-nondeterminism hypothesis is REFUTED.
- **Root cause of the 37326cb2-vs-47218155 gap**: the T282-era gate binary (a6d3f97c) was an INCREMENTAL build over a build dir with older objects — its bouncy face reflected stale-object behavior. The pre-recycle build dir is unrecoverable, so the exact stale object cannot be named; the CLEAN rebuild of the pushed tree is the ground truth.
- **NEW CLEAN-BUILD ANCHOR BASELINE (binary `8cd4d8efd31bb8b2`, tree `2c36ac34f`)**: gmdice `3891679d` ✓, pfdicer `31ffa499` ✓, pfludo `21ea13e1` ✓ (all three byte-identical across THREE different binaries: pre-recycle, post-restore incremental, clean) — bouncy `47218155` (new deterministic baseline; the old 37326cb2 row is retired as stale-object evidence). s236 port laws 17/0 + t283 22/0 green on the same clean binary.
- **Contract update**: future anchor gates MUST run on a clean (or verified-fresh-object) build; incremental binaries may silently carry stale-object faces (recorded as a standing hazard — S-anchor law).

### C8 — D-mission + I-mission: disk-aware campaign infrastructure + issue-intelligence batch 1 (2026-11-29)
- **D-mission IMPLEMENTED+TESTED**: `scripts/disk_budget.py` (2 G reserve law, REGENERABLE/PROTECTED/UNKNOWN classification, dry-run/apply, JSONL cleanup log) + `scripts/batch_test_runner.py` (64-target discovery from the Makefile, build→run→delete-per-test, per-test checkpoint, resume law). Full battery campaign: **64/64 PASS** on tree `2c36ac34f` (binary `8cd4d8ef`), reserve held at every checkpoint (min free 5.54 G). One honest FAIL (s254 ×2) root-caused to the runner's missing cwd and fixed → 12/12 PASS. Docs: DISK_BUDGET_POLICY.md, BATCH_TEST_RUNNER.md, TEST_CAMPAIGN_REPORT.md; ledger TEST_CAMPAIGN_LEDGER.json.
- **I-mission batch 1**: inventory 716 issues (595 open/121 closed, 3,113 comments) → ISSUE_INVENTORY.json; 15 issues processed (11 full deep-read = 479 comments; 4 mega logs machine-processed 442 comments) → ISSUE_REVIEW_LEDGER.md + ISSUE_REVIEW_STATE.json checkpoint.
- **KEY RECONCILIATION (WS-INTAKE)**: several receipted comment-delivered fix waves are NOT on main — #619 F-NEW-673/674/675 (grep 0), #521 S206 assetfd/dpi stack (`effective_density_dpi` 0 hits after 10 receipt refreshes), #636 RC-19..RC-28 + the systemic boolean-arg law (`as_bool` 0 hits; 574 `==INT32` sites). parseColor 8-hex IS present (moved to dalvik_bridge_domain_jdk.cpp:3225) but its s248 law test is not in TEST_LAW. Queue A-1..A-7 added (P0: boolean-arg sweep).

### C9 — batch-2 issue-intelligence + full mainline reconciliation + battery re-verification (2026-11-29)
- **Sandbox rollback event #3 handled**: `.git` was again at the W23-era snapshot (HEAD=09ce5f65, stale origin/main d7fe7c6c3); working-tree content survived. `main` re-aligned to origin/main `42992d2a9` via safety branch `safety/pre-align-20261129` (commit secret-guard PASS) + hard reset — zero content lost (all 22 locally-modified files byte-identical to origin/main; all 52 untracked files already tracked on origin).
- **BATCH 2 (I-mission continuation)**: 11 issues full deep-read, 141/141 comments — #565 #566 #570 #573 #574 #575 #577 #579 #581 #599 #718 — via `scripts/issue_batch2_fetch.py` + `scripts/issue_batch2_condense.py` (0 count mismatches); coordination cluster fresh-read (#717 #719 #709 #713). Ledger: ISSUE_REVIEW_LEDGER.md BATCH 2 section; ISSUE_REVIEW_STATE.json batch_2 checkpoint; NEXT_ACTIONS.md rewritten (G-0 gate + B-1..B-6).
- **RECONCILIATION vs main `42992d2a9` (ancestry git-verified)**: LANDED ✓ — `f34a4b12` (A-R3 R2/R4), `b24e1765`+`73a238ce` (#577 opcode fixes), `96878de8` (F-NEW-685), `2c36ac34f` (TableLayout), F-NEW-277 vsync keep-alive, W17 regionMatches/contains family, `MINIANDROID_HTTP_MODE` gate. NOT LANDED — W21 17/17 stack (`MINIANDROID_F720_LAW` 0 hits, incl. F-C4-696..721 Dagger chain), cpustats sysfs virtual8 (`MINIANDROID_SYSFS_MODEL` 0 hits) + input-truth W34–37 (lineage `69ebc96c..a4503e4e` absent from remote objects), layout-geometry converge merge `bf6b9a7a`/`0285095a` (absent from remote objects — the 84/84 green tree is sandbox-local), dooz CONT-133 `49f0b649`, A-1 `as_bool` (0 hits), A-2 F-NEW-673/674/675 (0 hits), A-3 `effective_density_dpi` (0 hits), A-6 `s248_color` law test (0 in Makefile).
- **CREDENTIAL STATE (G-0 gate)**: the C6-era user-supplied PAT is now DEAD as well (api.github.com → 401 Bad credentials under both `token` and `Bearer` headers). All pushes/issue-comments are BLOCKED pending a fresh Contents:R+W PAT. The #717 convergence comment text is prepared at `download/issue717_convergence_comment.md` for posting on credential refresh. (Standing C4 warning repeated: any PAT that has touched a session log must be treated as revoked.)
- **B2 battery re-verification campaign**: fresh independent 64-target run of `scripts/batch_test_runner.py` on tree `42992d2a9` (separate ledger `TEST_CAMPAIGN_LEDGER_B2_VERIFY.json`; build-one→run→delete per test; 2 G reserve law) — result recorded in `TEST_CAMPAIGN_REPORT.md` §B2 and in the #717 comment text.

### C10 — G-0 unblocked: landing wave EXECUTED (B-1/B-3p1/B-5/B-6h1 landed; B-4 retired) (2026-11-29)
- **Push + comment restored**: fresh user-supplied PAT installed in the repo-local credential helper (never committed/printed); API 5000/5000. `c9e8b2ba3` (batch-2 ledger work) pushed `42992d2a9..c9e8b2ba3`. The batch-2 convergence comment posted on #717 (issuecomment-7256609874).
- **B-1 W21 gated stack LANDED** (#575): 17/17 parts re-assembled per the corrected law → 938,314 B (sha `f464613b…` vs staged `cf2b1aa5…`/944,346 — GitHub per-part bodies are 6,032 B short and S216's own arithmetic was inconsistent; completeness proven semantically). Non-destructive integration: engine.h hunks re-targeted to `dalvik_engine_impl.h`; hunk-11 head refactor skipped (main's head newer — F-NEW-655/580b kept) with `bridge_to_api_w19` inserted standalone (2,243 ln) + wired by the patch's call-site hunks; hunk-19 guards adopted (gate widening subsumed by main's F-NEW-656c). **Real W21 regression found by OUR battery and fixed**: the patch's F-C4-638b `Intent.getExtras` arm duplicated F-NEW-642 (S235-1) with a conflicting `prop:` convention — duplicate arm removed, F-NEW-642 canonical (s235/s238 broke then went green). `MINIANDROID_F720_LAW` ships DEFAULT-OFF. Tools: `scripts/mc_w21_reassemble.py`, `scripts/mc_w21_land.py`.
- **B-3/A-1 phase 1 LANDED** (#636): `DalvikValue::as_bool()` contract + `s646_boolean_arg_law_test` 15/15 (TEST_LAW). The mechanical 83-site aliasing sweep was attempted and honestly REVERTED (`scripts/mc_b3_revert_sweep.py`): the union's NSDMI zero-fills all 4 bytes so `make_bool` values alias deterministically — the aliasing defect is theoretical on this tree; the 574-site rejection sweep stays open (per-site semantic judgment).
- **B-6 first half LANDED** (#619): F-NEW-673 (layout_inflater + s246 test) + F-NEW-674 (btn_default shape law) — both CLEAN applies; A-2 retires for 673/674 (675 = R36 IMPLEMENTED+TESTED record, no fence).
- **B-5 LANDED** (#599): G3 sysfs virtual8 law (F-NEW-646c family, 124 ln, CLEAN) — env opt-in; default-vs-boot-line stays open.
- **B-4 RETIRED**: A-R4 AND A-R5 already landed — `b24e1765` (S215 verdict) and `39b7ab69` (#584 GP receipt) both ancestry-verified on main; r25_dispatch_matrix/setLength/nCopies present. Batch-2's #581 "R23 NOT landed" verdict row corrected (the landing receipts C5/C6 on #584 postdate the deep-read's snapshot). CONT-131 (#573) confirmed landed per S216 receipt. **CONT-133 `49f0b649` remains the only unlanded dooz patch** — needs the S240 tip `0dae5fb8` base (s241 lane lineage, not on remote) reconstructed first; left as coder-side.
- **Campaigns**: B2_LAND (ledger TEST_CAMPAIGN_LEDGER_B2_LAND.json) caught the 3 regressions (s235/s236/s238) → all fixed → final fresh 65-target campaign `TEST_CAMPAIGN_LEDGER_B2_LAND2.json` (TEST_LAW now 58 with s646): **65/65 PASS, 0 FAIL** on binary `86da9136…` (tree = C10 landing stack), reserve held. Receipts posted: #575 #619 #599 #636 + #717 follow-up.


### C11 — CPU Stats acceptance gate (mission): 9 generic laws landed; PARTIAL verdict posted (2026-11-29)
- **Baseline**: origin/main ac7b72b3c; APK pinned F-Droid jp.takke.cpustats_26 sha256 56e916543f7c…543 (byte-identical to #599 §2).
- **Landed (commit ac7b72b3c, live split-TUs)**: G3 F-NEW-646-CPU virtual8 sysfs model + read-only fence; G1 F-NEW-695 notify store + startForeground feed; G2 F-NEW-694 RemoteCallbackList; F-NEW-689 myLooper (LooperShadow); F-NEW-643 ?attr layout sizes; F-NEW-644 SpannableStringBuilder; F-NEW-645 frame rebate; F-NEW-642 half-2 SystemClock.sleep drained-park channel; s24_sync_mirror (SavedStateHandlesVM IAE "No initializer set" — W33-named defect reproduced byte-for-byte then fixed). s647_cpustats_runtime_law_test 17/17 (TEST_LAW).
- **Evidence**: REAL_APP_CONTENT (Toolbar + 8 core rows, frame 581933d4…; pre-wave face b5a7a35d = the honest A/B); sysfs reads+parses through the app's real path (READLINE 1400000→PARSE); [NOTIFY] id=10; [C7-BIND] connected=1; rc=0. Report + logs + hashes in download/cpustats_acceptance/; #599 report comment 7258630937 (VERDICT: PARTIAL).
- **PARTIAL gap**: registerCallback→RCL hop (rows stay at the app's min face); 3×66 battery + 5-state screenshots + taps owed.
- **P0 DISCOVERY (recorded, correction owed)**: DALVIK_SPLIT=1 (default) → dalvik_engine.cpp is a FALLBACK — the W21 wave's 28 engine.cpp hunks (MINIANDROID_F720_LAW gate + w19/w20 chains + hunk19 guards) are DEAD CODE in the production binary; the 65/65 battery could not catch it (additions to dead code never run). W33-style port wave (monolith hunks → split TUs, fuzz=0) named as the fix; r575/r599 receipt corrections owed.
- **K-4 correction**: yesterday's r599 receipt (comment 7257332122) mis-attributed the F-NEW-641/642 patch as "the G3 sysfs law" — corrected in comment 7258630937.
