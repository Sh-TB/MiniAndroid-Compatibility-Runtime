# ENGINEERING MISSED-WORK REGISTER — 2026-12-05 audit cycle

Consolidated register of every finding recovered by the 2026-12-05 full audit
(4th sandbox recovery + first verified GitHub write session). Each item has a
tracking reference (MW-nnn), source, classification, and disposition. Living
document — update after every fix.

## The audit's structural finding (MW-000) — the split/monolith law

**Classification:** P0 knowledge (root cause of the recurring dead-copy disease)

**Finding:** the default build (`DALVIK_SPLIT=1`, Makefile:135) compiles ONLY
the split TUs (`dalvik_engine_core/invoke/_tail`, `dalvik_interpreter`,
`dalvik_opcodes*`, `dalvik_bridge`, `dalvik_bridge_domain_*`) and NOT
`dalvik_engine.cpp` — the 94K-line monolith kept only as the
`DALVIK_SPLIT=0` fallback reference. Every arm "in dalvik_engine.cpp" that is
not mirrored in the split TUs is **dead in the default build**. This explains,
systematically, the dead-copy incidents previously classified per-case as ODR
(silent law misses: F-NEW-808 dormant copy, the SharedPreferences intercept
split, the 752d triple copy, and this cycle's F1b family absence).

**Law adopted:** a fix must land in the LIVE split TU; the monolith mirror is
updated in the same commit for `DALVIK_SPLIT=0` parity. Verification of any
"law exists" claim must grep the SPLIT TU, not `src/` as a whole. Tests must
drive `eng.bridge_to_api` (single live definition in split mode).

**Evidence:** F1b (#734): `bridge_to_api_w19` + the whole postInvalidate/
postOnAnimation arm set existed ONLY in the monolith; the S260 test failed
through the monolith route and passed 5/5 through the live
`dalvik_bridge.cpp` route (commit 87c6c1238).

## Open findings register

| Ref | Source | Finding | Class | Disposition |
|---|---|---|---|---|
| MW-001 | #751 comment [VERIFY-754→#751] session 4 | **F-GLZ-2b GL-composite fix is NOT in main** — root-caused (under-lay witness = change-detection vs prev-frame END state → period-2 oscillation) and pixel-proven (8/8 one-face GREEN `b5dfa306`) in a coder tree, but the tree check finds no `F-GLZ-2b` marker in src/. The fix spec is fully described in the issue comment (witness := last PRESENTED walk face vs `frame_window_bg_`) | P1 | IMPLEMENT NEXT: port the witness law from the comment spec into the renderer walk (execution_engine/renderer), A/B vs the bouncy pin, publish to #751 |
| MW-002 | #706 | ArrayAdapter mutation+notify P0: the law IS in main (`dialog_shadow.cpp` ctor-seeded + add receipts). 2026-12-05 runtime attempt (gmdice_8, taps ×3): rc=0, 0 FATAL, 4 distinct faces — app functional, but the issue's exact `[ARRAY-ADAPTER] add` receipt chain did NOT reproduce (v8 route differs; probe_adapter_add not in tree). Honest PARTIAL comment published (7442829979); issue stays OPEN | P2 | NEXT: restore probe_adapter_add and run the receipt-level A/B; then close |
| MW-003 | #745 | ENG-104: F-NEW-762 bundle `git am -3` + wall re-verify — artifact attachments are issue-attachment URLs, not API artifacts; direct fetch unexercised | P3 | BLOCKED-ish: try direct URL fetch with the token; else request re-attachment |
| MW-004 | #754 | F754-P1/P3 patches #22/#26 diff-reconcile (G5) — same attachment-fetch situation | P3 | with MW-003 |
| MW-005 | #755 | F10 half-b (13bc45036 lineage color block) — the coder-local half; main carries half-a | P2 | G4 stays open; reconcile when the coder bundle is reachable |
| MW-006 | ENG-010 | CHM.keySet dispatch hunt (G1) | P2 | backlog |
| MW-007 | G9 | CPU Stats first-row 0 MHz — cpufreq arms | P2 | backlog |
| MW-008 | ENG-116/115 | toolbar icon rendering → scene faces → r6 re-pin (P0 wall) | P1 | backlog order preserved |
| MW-009 | ENG-117 | Tetris tap/tick interleave: postDelayed(420ms) re-arm vs frame pacing; locks consistent, shape diverges at cycle 4 | P2 | backlog (analysis updated 2026-12-05) |
| MW-010 | #735 | F1b addendum — commit a1900b23 verification matrix: never cross-referenced by any comment (c=0) | P4 | reference added by the #734 closure; no further action |
| MW-011 | audit | #751's GLCompositeFace claims + #706's artifacts (7–11) are user-attachment URLs — downloadable write-access now exists but not yet exercised for evidence recovery | P4 | attempt fetch next cycle |
| MW-012 | audit | 8 coder-audit claims-without-evidence recorded (gold pins of a lost binary, "convergent not diff-verified" F754 halves, W21 "17/17" with 0 tree hits, #713/#714 "never pushed") | P4 | live in the coder-audit report; do NOT treat as fixed |

## Closed today (evidence-published)

- #734 F1b — FIXED+TESTED, closed completed (comment 7442781959; commit 87c6c1238; S260 5/5)
- #752 F6 DeviceMetrics — FIXED-ON-MAIN, closed completed (comment 7442792611)
- #753 F7 fillAfter — FIXED-ON-MAIN, closed completed (comment 7442788974)
- #737 — closed as superseded by #738 (not_planned, comment 7442601246)

## Publication state

12 comments published + re-fetch verified 2026-12-05 (ledger:
ENGINEERING_PUBLICATION_STATUS.md). CORRECTED 2026-12-05b by API evidence
(12/12 comment IDs re-fetched OK): 7442478162→#597, 7442478585→#720a,
7442479016→#720b, 7442479530→#754, 7442479941→#755, 7442480346→#756,
7442483879→#745, 7442601246→#737, 7442781959→#734, 7442788974→#753,
7442792611→#752, 7442829979→#706. Earlier figures (10, then 11)
undercounted — #720 carries TWO publications. Write access verified
end-to-end (metadata, issues-write, contents-write via FOUR real pushes:
`ac5beb2cf..844a4795d`, `844a4795d..87c6c1238`, `87c6c1238..4ede14d11`,
`4ede14d11..77c63b80f`; the earlier "two/three pushes" wording undercounted).


## 2026-12-05b continuation-cycle outcomes (this section supersedes the Disposition column above where noted)

- **MW-001 DONE** — F-GLZ-2b ported to main (commit 74fce07d3); GREEN 8/8 one-face b5dfa30625d1c60e byte-identical to the coder's pin; walls clean; #751 closed completed (comment 7443221658).
- **MW-002 store-side DONE** — the post-ctor add → heap-sync fix (74fce07d3): defect-A closed at the store level; S261 battery 10/10; runtime receipts obj=84 match the issue's own log; walk-side row materialization still open; #706 stays OPEN (comments 7443226471 + 7442829979).
- **MW-003 DONE-PARTIAL** — the #745 F-NEW-762 bundle RECOVERED (plain curl -L works on user-attachments; the Authorization header was the hidden 400) + header-rebuilt (scripts/rebuild_762_patch.py) + 3-of-4 files ported (commit 740e2148a); engine half's anchors superseded in current main (follow-up: anchor hunt); #745 comments 7443381777 + corrections 7443383791/7443385438 (a wrong SHA prefix was corrected).
- **MW-004 STAYS BLOCKED** — the #754 issue-artifact URLs (14/15/16 + the 22-artifact set) return 404: GitHub issue-artifact storage is gone/unreachable; the F754 patches must be re-published by their author.
- **MW-006 CLOSED** — ENG-010 (CHM.keySet) was ALREADY IMPLEMENTED on main (F-NEW-806/808/809 in dalvik_bridge_domain_jdk.cpp; [F-NEW-809] runtime receipt in the DT run). Register entry was stale. Gap noted: no dedicated law test (P4).
- **MW-007 CLOSED** — G9 cpufreq first-row 0 MHz root cause = the unserved read path; the fix = the materialized virtual-sysfs model (data_root.cpp ensure_virtual_sysfs_model + F-NEW-809b arms), values are DETERMINISTIC and documented in-code as "CLEARLY VIRTUALIZED DATA — never labeled as host telemetry" (the honesty rule already enforced). Runtime receipt with jp.takke.cpustats PENDING the APK (not in canonical_apks).
- **SEC-12** — post-split monolith-only commits: exactly TWO (a68370202 TWOAPP-5 F-NEW-752f; 0d6734f2b W21-P2 whose live half landed in app_runtime). F-NEW-752f (generic BaseAdapter-family notify → re-bind) was DEAD in split mode — ported to dalvik_bridge_domain_app_runtime.cpp today + the ArrayAdapterShadow notify faces now defer (the handled_void short-circuit pre-empted every re-bind). MW-012 verdicts: 752f claim CONFIRMED and FIXED; 762 "never pushed" CONFIRMED and RECOVERED; W21-P2 CONFIRMED live-half; F754 "convergent not diff-verified" UNRESOLVED (artifacts 404); gold-pin claims RE-VERIFIED against the current binary (np/lrc/r6/DT pins hold).
- **MW-008 / MW-009 NOT EXECUTED this cycle** — ENG-116 (toolbar icons) and ENG-117 (Tetris frame scheduling) each need their own deep investigation + wall cycle; carrying them forward as the next batch unchanged (no false progress claimed).
- **Issue population fact** — the per-issue audit (docs/ISSUE_AUDIT_LEDGER.json + ISSUE_AUDIT_SUMMARY.md) recorded **755 issues individually** (the repository grew from 422 during the cycle: 633 open / 122 closed at fetch time), not 422.
- **Pushes this cycle**: f4c3c2ede (ledger), 74fce07d3 (F-GLZ-2b + MW-002), 740e2148a (762 port) — plus the session-closing register push.


## 2026-12-06 cycle (MC-2026-12-06-RECOVERY-01)

- **#706 CLOSED completed** — the walk-side defect fixed (commit 617c692a6): the ArrayAdapterShadow add face short-circuited the S191 domain add law since before the F-NEW-605 defer comment; the face now defers, the domain law appends to the heap store, honors mNotifyOnChange and re-materializes rows. Runtime (gmdice): add ad=o84 notify=1 rows=1; getView row text = the real DEX toString; ListView children 0->3. S261 rewritten to the new contract: 11/11 PASS. Walls exact. Comment 7443591295.
- **MW-008 PARTIAL (menu subsystem IMPLEMENTED+TESTED, commit 6be9a864a)** — the engine had ZERO menu laws; now: MenuShadow store, onCreateOptionsMenu drain (real DEX dispatch), MenuInflater.inflate (ARSC->AXML->items), toolbar action rows (measured rects per the R-NEW-436 queue law), onOptionsItemSelected tap dispatch. Runtime on CPU Stats 26: 5 real menu items from the app's XML, rows materialized (children 1->6), receipts [ENG-116]. Walls exact (zero regression).
- **ENG-116 scene defect: precise negative findings** — the wall's constant face 581933d4 predates this cycle (byte-identical to the ac5beb2cf-era results: no regression from any of this cycle's changes). The app's own toolbar buttons receive taps and dispatch (101 UI-EVENT receipts); the handler's effect is NOT setContentView (P1-9-REPLACE=0), NOT setVisibility (P1-1-VIS=0), NOT a dialog (0 receipts), NOT startActivity (0). Next: instrument the post-click bridge-call window (the effect vanishes inside the app DEX).
- **ENG-115 (r6 re-pin) stays BLOCKED** per the catalog rule — the scene faces are not restored yet.
- **Pushes this cycle**: 617c692a6 (#706 walk-side), 6be9a864a (ENG-116 menu subsystem).

- **MW-009 / ENG-117 CLOSED (commit efb8f7e3d)** — the ABSOLUTE frame-cadence law: the frame advance was relative (+250/iteration) while each scripted tap adds +120ms of AOSP touch-timing windows into the clock; the 29-tap cycle-3 burst grew the effective period to ~285ms/frame, shifting the postDelayed(420) ticker across frame indices versus the sim's 250k model — exactly the recorded cycle-4/frame-203 column shift with a consistent lock count. The law now advances to the next ABSOLUTE boundary (frame k = 250k virtual ms, the harness contract every sim models). s80_tet_autoplay: rc=0 (was 3), prefix verified 212 frames / 14 locks — far past the old divergence — and the sim plays the game to completion. Zero regression (np 894a69b0 x6 + lrceditor 09a653c6 + DT pins exact). The backlog's "NEXT: frame-level tap-schedule vs postDelayed-due-time audit" = executed and closed.
- **Pushes this cycle (final)**: 617c692a6 (#706 walk-side), 6be9a864a (ENG-116 menu subsystem), 533a8837b (register), efb8f7e3d (ENG-117 cadence law).
