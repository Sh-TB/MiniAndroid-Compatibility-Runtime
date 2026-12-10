# READY-TO-POST UPDATE — Issue #769 (the four unresolved regression failures)

**Status: BLOCKED (posting)** — no write credential; see PUBLICATION_STATUS.md.

---

**Status: UNCHANGED-CONFIRMED (S16-F re-run, 2026-12-10) — remains the
runtime lane's work**

- **Battery re-run on the S16-F tree** (the adaptive-icon fix +
  observability changes): **72/76 PASS / 4 FAIL** — the four failures
  are EXACTLY the known signatures, unchanged:
  - `r25_dispatch_matrix_test` (rc=1) — the declared-type dispatch cells
    engine gap;
  - `s234_w26_engine_laws_test` (rc=1) — framework-super dispatch arms /
    StringReader family;
  - `s235_lane_laws_test` (rc=1) — the −999 sentinels (power-service
    consts, ActionBar, res-for-app, PI application-info, intent extras);
  - `s236_port_laws_test` (rc=1) — the single F-657 declarer-cell law.
- **Zero regressions, zero reclassifications**: no test was weakened,
  removed, or re-scored. Raw log:
  `miniandroid/evidence/session16/battery_s16f_postfix_72of76.log`.
- **Real-APK validation on the same tree** (all byte-identical to the
  S15 references): DroidTop `07a40d9c…` (rc=0), CPU Stats `b75409b2…`
  (rc=0), Mancala `d5d469cc…` (rc=1, the S15 reference rc),
  AnotherMonitor `990e8239…` (rc=1, the S15 reference rc).
- **Notable for this issue's context**: the S16-F adaptive-icon fix
  (DroidTop/Mancala icon decode — a REAL compatibility gap) is now
  implemented and regression-fenced (`tests/s16f_adaptive_icon_law_test.cpp`,
  15 laws) — evidence:
  `miniandroid/evidence/session16/GATE2_EXPERIMENT_REPORT.md`. The four
  engine gaps above are UNRELATED to that fix.

**Reproduction**: `bash scripts/s13_battery.sh` (batch-wise; ~76 ×
build-run-delete). Expected: 72/76 with exactly these four.
