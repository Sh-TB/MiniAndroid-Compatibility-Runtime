# THEORY RECONCILIATION LEDGER — Main Coder decisions (MC-2026-12-06-CPU-THEORY-RECONCILIATION)

Every proposal carries exactly one explicit decision, a published Issue response
(independently re-fetched), and a traceable verification result. No silent decisions.

| # | Proposal | Author | Original Issue | Main Coder Decision | Issue Response (comment id, re-fetched 7/7) | Evidence | Next Action |
|---|---|---|---|---|---|---|---|
| 1 | GL-COMPOSITE-1: GL+View frames alternate instead of compositing → under-lay law | OpenHands filing; CPU Coder implementation | #751 | **ACCEPTED (IMPLEMENTED+TESTED)** — F-GLZ-2b | 7444297706 | commit `8de855e02` (MW-001); register `920e82616`; walls exact | none (core); GL blit cadence watch |
| 2 | F6: host display size never reaches DeviceMetrics | owner filing; CPU Coder patch+verify | #752 | **ACCEPTED (IMPLEMENTED+TESTED)** — FIXED-ON-MAIN chain | 7444300043 | comments 7406107151 (pristine-tree verify) + 7442792611; DT pins exact this cycle | none |
| 3 | F7: Animation.setFillAfter no-op → end-transform hold law | owner filing; CPU Coder patch+verify | #753 | **ACCEPTED (IMPLEMENTED+TESTED)** — FIXED-ON-MAIN chain | 7444300350 | comment 7406107751 + 7442788974 (pixel-proven); s260 animation contract test in live set | none |
| 4 | F10: legacy android.R.color block never resolves | owner filing; CPU Coder matrix evidence | #755 | **PARTIALLY ACCEPTED** — verdict 7442479941 re-affirmed; ColorStateList chain deferred | 7444302950 | section-8 FIXED+MATRIX-PROVEN (7386546608); ARSC layer exercised live this cycle (menu titles) | reopen when a corpus face exercises framework ColorStateList ids |
| 5 | ENG-002: CPU Spy law family (F-NEW-813/816/817/818+818b) | CPU Coder | #720 | **ACCEPTED (IMPLEMENTED+TESTED)** | 7444306371 | comments 7442478585 + 7442479016; walls exact | none |
| 6 | #706 walk-side theory: dispatch ordering (defer add → S191 domain law) | CPU Coder (MW-002 continuation) | #706 | **ACCEPTED (IMPLEMENTED+TESTED, issue CLOSED completed)** | 7444306652 (post-closure audit) | commit `617c692a6`; S261 11/11; gmdice children 0→3 + rows=1 + real-DEX toString; closure 7443591295 | addAll/insert faces follow-up |
| 7 | ENG-116: options-menu subsystem + CPU Stats scene hypothesis | CPU Coder (this cycle) | #756 (tracker; no dedicated issue exists) | **PARTIALLY ACCEPTED** — menu chain in; scene defect open | 7444310486 | commit `6be9a864a`; CPU Stats: 5 real items, titles resolved, children 1→6; S262 15/15; negative findings recorded | instrument the post-click bridge-call window (CPU Coder) |
| 8 | ENG-117: absolute frame-cadence theory (GAME-002 tick drift) | CPU Coder (this cycle) | #756 (tracker) | **ACCEPTED (IMPLEMENTED+TESTED, L7 GREEN)** | 7444310486 | commit `efb8f7e3d`; autoplay rc=0, prefix 212 frames/14 locks, sim completes; walls byte-inert | tap-cadence regression watch |
| 9 | F754 artifact republication (attachments 404) | artifact owners | #754 | **DEFERRED (BLOCKED)** — no fabricated replacements | 7444310486 | ENGINEERING_PUBLICATION_STATUS.md carries the 404 evidence | reopen on author republication |
| 10 | #737 duplicate of #738 | agent filing | #737 | **DUPLICATE** — closed not_planned (decision 7442601246, published 2026-12-05) | already published | ledger + publication status | none |
| 11 | #597/#745 credentials blockade → unblocked writes | Main Coder prior cycle | #597, #745 | **ACCEPTED (RESOLVED)** — decisions already published (7442478162 / 7442483879) | already published | publication status §credential; pushes rc=0 throughout | none |

## Main Coder verification battery (52 items — ALL PASS, scripts/reconcile_battery.py) [SCENE-RECOVERY-01: re-run independently 2026-12-06b — S261 11/11, S262 15/15, walls exact]

- 52/52 PASS at main `3b1d4aaf8` (fresh runs this cycle; honest corrections applied to three earlier claims:
  direct UI-EVENT click receipts = 4 (not 101 — the broader grep counted dispatch internals);
  P1-1-VIS receipts exist at launch, post-click window = 0; the monolith is excluded under the active
  `DALVIK_SPLIT=1` build — the `DALVIK_SPLIT=0` fallback mode referencing it is stale).
- New unit evidence created this cycle: S262 options-menu battery **15/15 PASS** (tests/s262_menu_subsystem_test.cpp).
- Fresh wall reruns: notepad `894a69b0`×6 + lrceditor `09a653c6` (NPLRC=0), r6 honest state
  (1 current face vs 7 archive pins — the pre-existing scene defect, precisely measured), DroidTop pins exact.

## SCENE-RECOVERY-01 addendum (2026-12-06, second session) — rows 12-14

| # | Proposal/Finding | Author | Original Issue | Main Coder Decision | Issue Response (re-fetched) | Evidence | Next Action |
|---|---|---|---|---|---|---|---|
| 12 | ENG-115 re-pin (the 11th unclassified proposal — the accounting gap) | CPU Coder | #756 (tracker) | **DEFERRED → UNBLOCKED** (the reopening condition "scenes work" is now MET by the F-NEW-696 re-land) | #756 comment 7444792543 | the boot→live transition recovered ×3 (#599 7444775098) | re-pin ENG-115 on the F696-complete main |
| 13 | F-NEW-696 absent from linear main (the lineage-vs-linear-main gap) | Main Coder (this session) | #599 + #748 | **CONFIRMED + FIXED (re-landed, ×3 proven)** | #599 7444775098, #748 7444786787 | faces `581933d4`×4→`062f012c`×6 byte-exact vs audit 7404921965; walls zero-drift | none (core); DroidTop/ProcessLens re-run |
| 14 | r6 archive-era pin set stale for the current app era | Main Coder (this session) | #756 | **CONFIRMED (pin-generation debt, not a failure)** — the archive pins `100b1c3e`/`59c1c1c6` predate the current app era; the wall now shows the live transition | #756 7444792543 | scripts/r6_surface_results.txt (2026-12-06 run) | regenerate the pin set for the current era |
| 15 | #702 setAlpha paint-side fix (F-NEW-646) | OpenHands/audit coder | #702 | **OPEN on main** (storage ✓, paint ✗) — the branch fix must LAND | #702 7444782508 | zero `->alpha` reads in the paint walk | land F-NEW-646 + probe A/B |
| 16 | #705 BOOLEAN gate migration (621 gates) | OpenHands/audit coder | #705 | **PARTIALLY OPEN on main** (Shadow layer ✓ via arg_as_bool; 622 raw INT32 gates in src/dex) | #705 7444782891 | grep census 2026-12-06 | land the gate migration + setClickable A/B |
| 17 | #703 textStyle family | OpenHands/audit coder | #703 | **FIXED on main** (static: parse+mask+layout-read verified) | #703 7444779383 | layout_inflater.cpp:1938/2309-2310/4304-4305 | pixel A/B in the pin regeneration |
| 18 | #701 num_lines measure-const | OpenHands/audit coder | #701 | **LIKELY FIXED on main (static)** — cap-guard present, no clobber site found | #701 7444786463 | layout_inflater.cpp:4317 | pixel A/B on main |
| 19 | F754 decision on its OWN issue (was tracker-only) | Main Coder | #754 | **PARTIALLY ACCEPTED** (fixes verified landed; artifacts DEFERRED/BLOCKED author-side) | #754 7444778995 | publication status + the cross-cited verifications | reopen on artifact republication |
| 20 | #718 landing-queue rollup (the family of 4) | Main Coder | #718 | **THE PATTERN: branch-verified fixes not landed on linear main** | #718 7444792124 | the 4-row table | CPU Coder lands F-NEW-646 + gate migration |

## SECOND-WAVE AUDIT addendum (2026-12-06c) — rows 21-27

**Mode:** GitHub API/push BLOCKED (the .git/config PAT → 401 Bad credentials; the 0600 token file lost in the recycle). All verdicts tree-verified locally; the publication payloads are staged verbatim in `download/publication_queue/` (INDEX + NEW_ISSUE_nitty_api_gaps.md + 756_second_wave_audit.md) for the next credentialed window. The first-wave comments (7444775098..7444792543) remain live.

| # | Audit item | Method | Result | Disposition |
|---|---|---|---|---|
| 21 | the 38 closed-issue "verified current" law claims (CLOSED_BATCH_1 @ `9c3dc4d1`) | the 10 named laws × grep on `2c491e75e` | **ZERO drift** — F-NEW-233/165/168/169/160, F-012, F-050, F-074, R-NEW-302, R-NEW-345 all present (refs 3-48) | classifications STAND |
| 22 | 5 NEW small-API gaps: `View.performClick` (app-facing), `EditText.setError`, `TextView.setPaintFlags`, `View.setClipChildren`, `setHintTextColor`/`setLinkTextColor` | the 18-contract probe × `if (m == …)` census × generic-arm fall-through check | all five: no dedicated arm, no generic claim → silent typed-default fall-through | staged as the NEW_ISSUE draft (CPU Coder, 1-3 lines each) |
| 23 | the BASE-COMPLETION matrix (#375) | root_registry.json re-count | **STALE**: 675 roots/old vocabulary vs 797 roots/ROOT-CAUSED-FIXED-family vocabulary; + one MALFORMED compound state row | regeneration owed |
| 24 | the #349/#352 registry-gap follow-up | literal-id search in the CURRENT registry | `S102-A`/`S102-D` **STILL ABSENT** from root_registry.json (2 audit rounds later) | re-recorded; 5-minute fix owed |
| 25 | canonical-corpus artifact drift | the 7 FAIL(L0) APKs × ls | **4 absent**: raumballer, babydots, blackjack, klondike (+ ConnectFour/hotdeath/bobball per the CLAIMS doc) — canonical_apks = 18 | re-acquisition rows stand |
| 26 | the FAIL(L0) reruns at `2c491e75e` | install+run 8 frames ×3 present titles | tictactoe GL **STILL FAIL** (RTE×23/NPE×7 — consistent); tri.peaks **STILL FAIL**, NEW signature (splash-stall, 0 API calls, 9 frames); bouncy rc=1 bare (the 8a6c24ac wall pin stays authoritative) | ledger refreshed |
| 27 | rebuild-integrity + infra lessons | full -j1 rebuild + fences | -j4 OOM-killed on the F696 TU (the 112.8MB binary); **-j1 = the reproducible path**; post-rebuild: S261 11/11, S262 15/15, G06-G08 hostile 16/16, np `894a69b0`×6 + lrc `09a653c6` pins EXACT | rebuild verified faithful |

## THIRD-WAVE AUDIT addendum (2026-12-06d) — rows 28-31 (TWOAPP-6 tree)

| # | Audit item | Method | Result | Disposition |
|---|---|---|---|---|
| 28 | sandbox odb-rollback pathology REPRODUCED (3rd time) | fetch@proto-0 → stale `d7fe7c6c`; fetch-by-SHA disabled; **fresh-clone + bundle route** recovered the true tip | local main REALIGNED: `2c491e75e` (remote truth, F-NEW-696 wave) + `63a08ceec` WIP-PRESERVATION on top — push = clean fast-forward when a token returns | the bundle route = the working recovery law |
| 29 | nitty wave-3: 18-contract second batch | full-src `grep '"<name>"'` census | **4 REAL gaps**: `setAllCaps`, `setImeOptions`, `setTextAlignment`, `setSaveEnabled`; 8 PRESENT re-verified (setTextDirection/setLetterSpacing/setLineSpacing/setWillNotDraw/setBackgroundResource/setPaddingRelative/setFocusableInTouchMode/setLongClickable); setShadowLayer = canvas-level only | appended to the staged NEW_ISSUE draft |
| 30 | the r5 divergence-report claims × runtime (6 runs, fresh -j1 build 112,798,752 B) | scripts/wave3_verify_r5.py | **DroidTop ×2: 0 FATAL, receipts 752G×24 / 752H×81 / 752I×1, `[C102-ADAPTER] setAdapter count=0 materialized=0` — reproduce exactly; deterministic (sha `5a37bb07e302a09e` both runs)**. notepad: pin `894a69b0` prefix EXACT + `count=5 materialized=5` ✓. dmfs: anchor `37fd7449` EXACT + "Tasks" title + 4×752H ✓. lrceditor: last-frame sha `ea62ee67` ≠ the per-frame pin `09a653c6` (the documented loader-timing variance; needs the lost per-frame wall script to re-fence — honest). tetris fence: rc=0, 0 FATAL, 0 exceptions (fixture = upload/s80_games/build_tetris/tetris_v1.0_vc1.apk) | r5 claims STAND (5 reproduced, 1 honest variance) |
| 31 | r5 "corpus git-tracked" claim | ls-files before/after | the apk WAS untracked in the rolled-back odb → now tracked in `63a08ceec` (claim made true) | closed |

## MASTER-MISSION PASS (2026-12-06e) — row 32

| # | Work unit | Result | Label |
|---|---|---|---|
| 32 | Issue #757 (the nine small-API gaps) IMPLEMENTED: ViewNode fields + 8 shadow arms + the View.performClick engine-layer arm (752g seam) + the setAllCaps/setPaintFlags draw-time laws in ViewRenderer; s263_small_api_gaps_test 16/16 PASS in TEST_LAW; regression S261 11/11 + S262 15/15 + G06-G08 16/16 + the runtime wall byte-exact (np `894a69b0d4f16baa` + count=5; DroidTop 752G×24/H×81/I×1 + `5a37bb07e302a09e`) | commit `c1d1a20ec` pushed | IMPLEMENTED + TESTED + REGRESSION VERIFIED |

Publication ledger this pass: 20 backlog comments (9 staged payloads + 11 wave-A) + 9 wave-B evidence comments + 2 implementation comments (#757/#705) + NEW issue #757 — ALL posted with ids, samples re-fetched live. Master registry: 753 issues fetched/state-classified (GAME-COMPAT 203 / RENDERING 194 / NETWORK 119 / STORAGE 40 / GOVERNANCE 34 / CRASH-CHAIN 20 / GL 18 / LAYOUT 17 / LIFECYCLE 17 / TEXT 14 ...).

## MASTER-MISSION-2 PASS (2026-12-06f) — row 33

| # | Work unit | Result | Label |
|---|---|---|---|
| 33 | #705 BOOLEAN-ARG law (dual payload + INT-kind remap, both dalvik_value_to_arg copies + 5 arm guards dropped) | commit 3870fe36e; s263 17/17, s646 15/15, S261/S262/G06G08 green, wall byte-exact | IMPLEMENTED + TESTED + REGRESSION VERIFIED |
| 34 | #757 hint-color draw law (provenance-gated) + S102-A/D registry closure (797→799) | commit f2fcbea39 | IMPLEMENTED |
| 35 | #475 GL root-cause map + Locale identity law + THROW759 Throwable-ctor law | the i18n fallback loop WORKS at runtime (root bundle loads; the chain advanced past i18n to the font asset); the ObjectMap aput layer = the recorded next frontier | PARTIALLY_IMPLEMENTED (runtime-advanced) |

Publication this pass: #705 implementation comment + #475 root-cause comment + #757 follow-up + #349/#352 closures — all with live comment ids. Artifacts: docs/TECHNICAL_DEBT_MAP.md + docs/IMPLEMENTATION_QUEUE.md.

## MASTER-MISSION-3 PASS (2026-12-06g) — row 36

| # | Work unit | Result | Label |
|---|---|---|---|
| 36 | #475 root-cause RESOLUTION: ObjectMap exonerated (probe pass); the REAL chain = the gdx-freetype native layer. Laws: JNIBridge REAL initFreeTypeJni + the 68-native freetype shim + the BufferUtils direct-buffer arms + the EXP093/M3-AGET probes | commit 43697be3f; the natives throw GONE (SYNTH-EXC 4→3, bridge-satisfied load measured); all fences green; wall byte-exact; the remaining frontier = the AssetManager task state machine (the .ttf task's case-1 sync-load skip) | PARTIAL (natives layer FIXED + fence-verified; task-machine layer PENDING) |

## M3c verification round (2026-12-06h) — 10 laws re-verified against the live tree
| Law | Verdict | Fresh evidence |
|---|---|---|
| S188-W3 submit→future | CONFIRMED | 3 fresh [EXECUTOR]/[FUTURE] rows (ttri4) |
| GATEA bridge-satisfied | CONFIRMED | "2 REAL native implementations" row (ttri4) |
| THROW759 family | CONFIRMED | 3 fresh THROW759-CTOR rows |
| F-NEW-582 direct buffers | CONFIRMED | 8 __bb_direct__ sites; consumed by the FT shim |
| Locale fallback chain | CONFIRMED | the i18n en→en_US rows (ttri4) |
| gdx-freetype shim arms | CONFIRMED | FT_Init_FreeType/FT_New_Memory_Face live in dalvik_bridge.cpp |
| BufferUtils direct-buffer arms | CONFIRMED | newDisposableByteBuffer + copyJni |
| M3-19 stashSize JVM-default fallback | OBSERVED (prior session logs expired; documented in 7459758584) |
| M3-AGET probe | OBSERVED (prior logs expired) |
| #757 hint-color law | CONFIRMED | view_renderer.cpp:653 (mHintTextColor law) |
Verdicts: 8 CONFIRMED + 2 OBSERVED + 0 REFUTED. Comment posting deferred (auth blocker); payloads archived.

## M3c issue-review round 2 (2026-12-06i) — 5 issues read via API (rate-saturated after; 5 more deferred)
| Issue | Read | Verdict |
|---|---|---|
| #597 F-NEW-639 StringBuilder.append(char) | ✓ | CONFIRMED landed (the W27 law); the W28 lane = the other workstream, no action |
| #761 X-plore S19 campaign | ✓ | the other coder's live workstream; no action (no duplicates created) |
| #39 eu.quelltext.memory | ✓ | CONFIRMED: WS-23 verdict SUCCESS rc=0, stub-census 40/3 — the cleanest pure-DEX journey |
| #705 BOOLEAN payload union (574 INT32-only sites) | ✓ | CONFIRMED the family — DIRECTLY related to this session's wide-arg frontier (the J-pair composition); cross-linked in the queue doc |
| #757 nine small-API gaps | ✓ | CONFIRMED: the hint-color follow-up (f2fcbea39) matches this session's view_renderer.cpp:653 verification |
Verdicts: 5 read, 4 CONFIRMED, 1 no-action, 0 REFUTED. #475/#349/#352 read attempts = rate-exhausted (49→0 mid-round, the shared IP). Comment posting = still auth-blocked (the PAT expired, 401); all payloads durable in this ledger + the queue doc.
