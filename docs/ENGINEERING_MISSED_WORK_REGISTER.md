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
