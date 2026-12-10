# READY-TO-POST ADDENDUM — Issue #769 (the four unresolved regression failures)

**Status: BLOCKED (posting)** — no GitHub write credential; see the S18
release report §9. Post as a comment on the EXISTING Issue #769 — no
duplicate Issue.

---

**Status: UNCHANGED-CONFIRMED (S18, 2026-12-10) — no new failures, no
regression from the tracker Release 2 work**

The S18 session did NOT re-run the full 76-test battery (unchanged
components keep their validated evidence, per the campaign's test
policy). The direct evidence for the #769 lane this session:

- The 4-APK live matrix (the exact pinned subjects, fresh S18 production
  binary) reproduced the known per-app failure signatures: AnotherMonitor
  8 exec-trace events, Mancala 5, CPU Stats 6, DroidTop 15 — same failing
  classes/methods/PCs as the S17 Release 1 evidence (the
  `NotificationCompat$BigTextStyle.apply` pc=23 NPE chain and the
  app-boundary PROPAGATE rows byte-comparable in structure).
- The representative smoke run (AnotherMonitor): PARTIAL SUCCESS rc=1,
  the known in-flight-exception face, 2 frames rendered, 99.8% painted
  screenshot — the historical behavior unchanged.
- The full clean production build (rc=0, 398 s) compiled all sources
  with zero new warnings introduced by the S18 changes.

**No reclassification, no weakened test, no new signature observed.**
The four known failures remain the runtime lane's work, unchanged from
the S16-F re-run record.
