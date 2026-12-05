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

## Main Coder verification battery (52 items — ALL PASS, scripts/reconcile_battery.py)

- 52/52 PASS at main `3b1d4aaf8` (fresh runs this cycle; honest corrections applied to three earlier claims:
  direct UI-EVENT click receipts = 4 (not 101 — the broader grep counted dispatch internals);
  P1-1-VIS receipts exist at launch, post-click window = 0; the monolith is excluded under the active
  `DALVIK_SPLIT=1` build — the `DALVIK_SPLIT=0` fallback mode referencing it is stale).
- New unit evidence created this cycle: S262 options-menu battery **15/15 PASS** (tests/s262_menu_subsystem_test.cpp).
- Fresh wall reruns: notepad `894a69b0`×6 + lrceditor `09a653c6` (NPLRC=0), r6 honest state
  (1 current face vs 7 archive pins — the pre-existing scene defect, precisely measured), DroidTop pins exact.
