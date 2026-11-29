# ISSUE REVIEW LEDGER — permanent issue-intelligence record

Mission: HIGH-THROUGHPUT ISSUE INTELLIGENCE, RECONCILIATION & EXECUTION.
Method per batch: full API fetch (all pages) → condenser (every comment header + evidence lines preserved) → analyst deep-read → source reconciliation → this ledger + ISSUE_REVIEW_STATE.json checkpoint.

## Inventory snapshot (2026-11-29)

- **716 issues** (595 open / 121 closed), 2 PRs, **3,113 comments** → `ISSUE_INVENTORY.json` (paginated to exhaustion: pages 1-8, last page short-page verified).
- Selection of batch 1: unprocessed issues ranked by comment count (deep investigations) minus the 13 issues already processed by the T280–T283 sessions (#713 #714 #627 #707 #596 #612 #626 #597 #640 #592 #703 #583 #582).

## BATCH 1 — 15 issues, 921 comments (2026-11-29)

Coverage honesty: **11 issues fully deep-read (479 comments, every comment)**: #536 #620 #8 #618 #619 #354 #441 #636 #557 #492 #588. **4 mega living-log issues machine-processed (442 comments; every header + evidence-line extracted by `scripts/issue_condense.py`) with deep-read of body + head + tail (latest state)**: #364 #519 #520 #521. Condensed originals: `t282_work/issue_batch1/` (raw 11.3 MB → condensed 2.5 MB, 921/921 headers preserved).

### Per-issue records

| # | Title (state) | Comments | Subject | Status | Technical findings (verified labels) |
|---|---|---|---|---|---|
| 536 | THE SQLITE RULE (open, reference) | 38 | Standing law + central wave record | OPEN by user order | 4 clauses (VEND-DON'T-REWRITE / LOAD-FIRST / TRACER-THEN-PRUNE / NOTHING-BULKY); S200 40-task scoreboard; queue-discipline law; library registry 19 INTEGRATED/2 ABSENT [OBSERVED] |
| 620 | MAIN CODER directive #618/#619 (closed) | 34 | Easy-app pair completion | CLOSED ✓ | Both apps acceptance-proven (Counter 0→1→0→−1 real taps; TTT 8 win lines/draw/reset); process laws U143 binary-freshness / U144 thread-reading; F-NEW-672/673/674/675 registered [TESTED] |
| 8 | Campaign evidence anchor (closed) | 55 | REUSE-FIRST era archive | CLOSED ✓ | MUTF-8/SLEB/ResStringPool consolidation −294 LOC; G01–G09 gates; goldens helloworld/tictactoe; archive/origin-main-ad95d928 branch [TESTED] |
| 618 | Android Counter (closed) | 49 | App case + 6 engine laws | CLOSED ✓ | parseColor 8-hex signed-overflow law (PRESENT on main at `dalvik_bridge_domain_jdk.cpp:3225`, but `s248_color_parse_law_test` NOT in the battery — test-coverage gap); emoji ctor-gate removal; Uri.buildUpon; F-NEW-537e/f; F-NEW-672 529-row framework palette [PATCHES: integration state verified below] |
| 619 | Tic Tac Toe (closed) | 46 | App case + fragment/nav laws | CLOSED ✓ | fragment-tag ctor receiver law; SavedStateRegistry/nav-inflate 6 laws; **F-NEW-673/674/675 verified ABSENT from main** (delivered as comment patches, never applied — see reconciliation) |
| 354 | Native game family (open) | 37 | Games + family map | OPEN | 5 engine laws (stroke/fill, Affine2D CW, maxLines off-by-one, requestLayout no-op→MG-115 fixed, group alpha); S115 sweep: 77 tickets → 6 shared families, empty-view-tree ≈43 tickets = the single biggest lever [OBSERVED] |
| 441 | Mindustry case file (open) | 32 | libGDX hard-title ladder | OPEN, ACTIVE | W1–W9: GL chain live, BOOLMARSH normalized=false law, zip/InflaterInputStream family, SUBCFUT submit law; latest: queue drains to Renderer.init, AATLS atlas root #2 fix built-unverified `3b334198`; RSS watch 864 MB [PARTIAL] |
| 636 | LAYOUT-GEOMETRY-001 (open) | 33 | 10-app layout lab + systemic audit | OPEN, ACTIVE | RC-19..RC-28 (textScaleX/maxLines/singleLine/scroll-drag/RTL margin/RL programmatic rules); verifier hardening (100% pixel coverage, mutation tests); **SYSTEMIC: DEX boolean arrives as `DalvikType::BOOLEAN` but 574 `== INT32` test sites silently drop it — no `as_bool` reader on main (grep-verified)** [IMPLEMENTED on branch, NOT merged] |
| 557 | tictactoe_3 libGDX (open) | 41 | GL/font chain ladder | OPEN, ACTIVE | F-NEW-579..630; board wall fell (typed-view `limit()` getter); S207 tap law (hit geometry moves per binary — calibrate first); S28 I18NBundle Locale chain 10 GREEN/3 RED, NSEE re-arm pending [TESTED] |
| 492 | Coder-3 dashboard (open) | 45 | Living per-app % board | OPEN | 26-app ledger (bouncy 97, dooz 85…); environment-loss re-derivation discipline ×4; framework-table-state pin dependence law [OBSERVED] |
| 588 | Coder-4 achievements (open) | 69 | 20-title plan + waves | OPEN, ACTIVE | Wave 1–5 + games-g1..g5 (chess full board + 2380-row sqlite seed; sudoku depth-2 chain F-NEW-666..669); K051–T100 = 50-task registered plan; S235-1 integration mapped lane-ids→main F-NEW-639..650 [PARTIAL] |
| 364 | MASTER EXECUTION REQUEST (open) | 107 | 33-row completion ledger | OPEN (rows 11/14/15/16/20-22/25/30 keep it open) | CONT-152..159: registry 786→822; 116-app battery → 96/116 render (82%), 11/116 full SUCCESS; F-NEW-481..497 draw-entry map + WINDOW_ROOT passes [OBSERVED] |
| 519 | Coder-8 concurrency (open) | 127 | java.util.concurrent closure | OPEN, ACTIVE | Batch-2/3 LANDED-on-main path: 138/140 register rows OK, battery 68/68 (`make coder8`); remaining M-08 deep-frame wait resume, T-16 TLS queue [TESTED] |
| 520 | Coder-7 PMS-Lite (open) | 129 | ConstraintLayout/R-ladder | OPEN, ACTIVE | Session 14: 16 laws closed (R-143..R-194); **R-194 flagship: app-package class absent from APK DEX aborted the whole XML subtree (childless-leaf inflation)** — 3-state fix; receipts 1–5 roundtrip-verified [PATCHES on issue] |
| 521 | Coder-9 S206 assetfd/dpi (open) | 79 | Patch-queue discipline | OPEN, BLOCKED-ON-LANDING | part1→part2b stack receipted through 10 tip refreshes (`d8b8fbb9`), law test 24/24, battery 49/49 under stack; **`effective_density_dpi` still 0 hits on main (grep-verified today) — unlanded** |

### Reconciliation against current main (grep-verified 2026-11-29, HEAD 341630339)

| Claim (issue) | State on main | Verdict |
|---|---|---|
| parseColor 8-hex law (#618) | `dalvik_bridge_domain_jdk.cpp:3225` (moved by the W20 domain split) | PRESENT; dedicated `s248_color_parse_law_test` ABSENT from TEST_LAW → add a law test |
| F-NEW-673 RelativeLayout wrap-content centre law (#619) | `rl_wrap_w` 0 hits in `layout_inflater.cpp` | **NOT MERGED** (comment-patch delivery) |
| F-NEW-674 button inset face (#619) | `btn_inset` 0 hits in `execution_engine.cpp` | **NOT MERGED** |
| F-NEW-675 explicit-only click sweep (#619) | 0 hits | **NOT MERGED** |
| S206 assetfd/dpi stack (#521) | `effective_density_dpi` 0 hits | **NOT MERGED** (10 refresh receipts; PM landing pending) |
| layout-geometry-001-fixes branch (#636) | not on remote | **NOT MERGED** (RC-19..RC-28 + boolean fix live only as patches/artifacts) |
| BOOLEAN-arg systemic fix (#636) | `as_bool` reader 0 hits; 59 BOOLEAN mentions in domain files (partial handling) | **NOT MERGED; the 574-site exposure stands** |
| My T283 TableLayout law | `2c36ac34f` pushed, t283 battery 22/0 | PRESENT ✓ |

**Root pattern (workstream WS-INTAKE):** agent lanes with read-only PATs deliver fixes as issue comments/artifacts; integration is manual and several complete, receipted waves never landed. The queue below is ordered to drain exactly this.

### Actionable engineering queue added (feeds NEXT_ACTIONS)

1. **A-1 (P0) boolean-arg law** (#636 systemic): add `DalvikValue::as_bool` reader + sweep the 574 `args[N].type == INT32` sites in `src/dex/` (1 bridge + 5 domain files); law test `s646_boolean_arg_law_test` exists as patch text on #636 (artifacts 51–54).
2. **A-2 (P1) land #619's F-NEW-673/674/675** — patches posted on #619 c-7013135506/c-7013397338 (+675 on #612); layout/visual fixes every appcompat app benefits from.
3. **A-3 (P1) land #521 S206 assetfd/dpi stack** — receipts complete (part1 `aadd4f44…`, part2b `c7da9c58…`); landing order main → part1 → part2b.
4. **A-4 (P1) #441 Mindustry**: verify the built-unverified AATLS atlas fix `3b334198` (~1000 s run) + regression A/B + RSS watch.
5. **A-5 (P2) #557 S28**: NSEE re-arm cut → ttt rc=0; #520 R-144..R-187 continuation; #636 RC fixes via branch `layout-geometry-001-fixes`.
6. **A-6 (P2) battery gap**: register `s248_color_parse_law_test` (38 models, patch text on #618) into TEST_LAW.
7. **A-7 (P3) #354 empty-view-tree family**: the ≈43-ticket shared root remains the biggest render lever.

### Batch-1 metrics (reporting law §8)

- Fully processed (deep-read all comments): **11**; machine-processed + body/head/tail deep-read: **4** → 15 total.
- Comments actually read: 479 deep + 442 machine-condensed with all headers = **921/921**.
- Issues with incomplete comment histories: **0** (every history paginated to the short page).
- New technical findings recorded: 7 (boolean-arg systemic, R-194 childless-leaf, BOOLMARSH normalized, framework-table pin dependence, F-NEW-481 draw-entry map, tap-geometry per-binary law, S28 Locale chain).
- Duplicate/workstream groupings: 4 (WS-layout = #636+#520+#697/#696+T283; WS-concurrency = #519+#441-W28+#619-wave5; WS-GL/native = #557+#441+#354; WS-campaign = #364+#588+#8).
- Implementation claims verified against source: 8 (table above).
- Actionable tasks added: 7 (A-1..A-7); completed this session: campaign infrastructure + T283 (prior).
- Next issue range: batch 2 = #573, #574, #575, #577, #579, #581, #596, #612, #627, #566, #570, #565 (next by impact/dependency; several are #627-adjacent already partially known).

## Batch-2 plan (queued, not executed yet)

Fetch batch = [573, 574, 575, 577, 579, 581, 596, 612, 627, 566, 570, 565]; process at least 10 fully; checkpoint before/after via ISSUE_REVIEW_STATE.json.
