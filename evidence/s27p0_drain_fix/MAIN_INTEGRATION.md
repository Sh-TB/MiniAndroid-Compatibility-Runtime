# S27-P0 drain-fix — MAIN INTEGRATION RECORD (2026-12-11)

## What this is

The TR-617-3 EventBus drain fix (originally commit `1e20fb92`, authored on
the tracker-lane base `2bdf6425`, 2026-12-10 19:52) recovered byte-exact
from the #770 base64-envelope publication chain and integrated onto
current main `782c4bc7` — EXTENDED to the queue/deque mutation arms
(the #670 Delta Chat o477 face) in the same doctrine.

## Recovery chain (mission: ISSUE ARCHAEOLOGY)

- Patch source: #770 comment `issuecomment-7614654304` (S28-7 WAVE-PATCH
  PUBLICATION 2/3 — the verbatim `s27p0_drain_fix.patch`).
- SHA-256 round-trip verified: `133b1002b1ac936fca9369845fcfddf83533483b00c0b5b4cec9762c7199b6d2`
  (47,661 bytes — EXACT match with the envelope manifest
  `issuecomment-7598513256` and the #617 record).
- The original commit was LOCAL-ONLY (lost with the 5th tracker-sandbox
  recycle); the publication chain is the only surviving source. The
  regression retest (#617 comment `issuecomment-7616851265`) had CONFIRMED
  the failure still fires on upstream HEAD `782c4bc7`.

## What was integrated

1. `miniandroid/src/dex/dalvik_bridge_domain_jdk.cpp` — the original
   121-line fix (three measured holes: remove(int)/clear/remove(Object)
   never synced the shadow store; the mirror tail survived shrinks; the
   entry probe ignored a PRESENT `__array_length__`), PLUS the queue-arm
   completion (this integration): `push/offer/addFirst/addLast` aliases,
   `pop/removeFirst/pollFirst/removeLast/pollLast`, and the queue
   `poll`/`remove` arm now ALL sync BOTH stores
   (`s24_mirror_to_array()` + `s24_sync_shadow()`) — the same dual-store
   mutation law, completing the arms the tracker's #617 directive named
   ("make every mutating S24 list arm sync the mirror").
2. `miniandroid/tests/s27p0_eventbus_drain_law_test.cpp` — the NEW law
   test (R1–R4 from the original commit) EXTENDED with R5/R5a/R5b (the
   queue arms: a shadow-backed 2-element queue MUST drain via poll() in
   exactly 2 iterations; offer() must add, not resurrect).
3. `miniandroid/Makefile` — TEST_LAW registration (one line).
4. `evidence/s27p0_drain_fix/` — the original session evidence (recovered
   with the patch; the minos_fix/ run artifacts + SESSION_REPORT.md).
5. `evidence/s27p0_drain_fix/main_integration/` — THIS integration's
   verification artifacts (pre/post Minos runs, the law test outputs, the
   4-APK matrix, the Delta Chat A/B, the battery summary).

## Verification (all on this session's fresh builds, main 782c4bc7 base)

| Check | Pre-fix (main 782c4bc7) | Post-fix (integrated) |
|---|---|---|
| s27p0 drain law test (L0) | 4/7 (R2=100 iters unbounded, R3/R4 FAIL) | **10/10** |
| Minos pinned APK (af769233…) | rc=1, F084 EventBus.post 50001 visits, **24,999 refills** | **rc=0 SUCCESS ×3 cold, 0 refills** (9.1s→sub-second wall) |
| Minos first frame | PARTIAL | REAL_APP_CONTENT, 82 draw ops, all 18 stages |
| Delta Chat #670 (6c3b69fb…) | EXECUTION_STALLED (29,524 o477 refills, timeout kill) | **0 refills; PARTIAL SUCCESS** (bounded F084 at ApplicationContext.a pc=3 — the NEXT blocker, a thread-spin family, not collections) |
| 4-APK zero-drift matrix | — | Mancala 570c9781 ==, CPU Stats dcd3aba9 ==, DroidTop 07a40d9c == (byte-exact); AnotherMonitor 99.95% identical — a 594-px action-bar icon-content delta, view tree/stages/API counts/crash chain identical (diagnosed: icon content derived from list-backed data; deterministic across runs) |
| battery-seq (L4) | — | **80/80 PASS, 0 FAIL** |

Commands:
- `make -j2` (DALVIK_SPLIT=1, foreground) rc=0
- `make battery-seq` → 80/80
- `./build/miniandroid run de.tcrass.minos_10004.apk -o … --max-seconds 90 --frames 4 --frame-delay 300`
- Delta Chat A/B: `./build/miniandroid run deltachat.apk --data-root … --max-seconds 280`

## Honest frontier

- #617: the drain storm is FIXED (rc=0, 0 refills, real frames). The
  gameplay-level acceptance (drag-to-goal, GameStateChangedEvent
  delivery) is the app-campaign's next layer — not claimed here.
- #670: the dual-store churn family is FIXED (refills 29,524→0); the app
  now halts at `ApplicationContext.a pc=0x3` (a ≤3-bytecode spin — the
  thread/scheduling family). Classified: real, measurable progress; NOT
  a full-app pass.
- AnotherMonitor: the 594-px icon-content delta is recorded as
  PARTIAL-DRIFT (3/4 matrix entries byte-exact). Its canonical blocker
  remains the ViewStub/ViewPropertyAnimator shadow claim (the S28 fix —
  a separate candidate in this mission's registry).

## Commit/patch provenance

- Original tracker-lane commit: `1e20fb92` (parent `2bdf6425`) — LOST
  locally, recovered via the #770 publication chain (sha256-verified).
- This integration commit: see the commit this file lands in (git log).
- The `canonical/tracker_records.json` TR-617-3 registry update from the
  original commit was NOT carried over (the tracker registry itself is
  tracker-lane-local and does not exist on main); the record lives here
  and in the issue updates.
