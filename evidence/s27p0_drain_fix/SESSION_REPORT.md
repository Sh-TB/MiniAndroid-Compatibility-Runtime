# S27-P0 DRAIN-FIX SESSION REPORT — 2026-12-11 (TR-617-3 resolution)

**Mission phase:** the follow-up Phase 3 — EventBus.post investigation →
root cause → targeted fix → permanent regression → real-APK re-run.
**Base:** the S20-P0 session state (`2bdf6425` on `main`, itself on
`7125f83d`). **Binary:** rebuilt from this session's tree.

## A. Investigation → root cause (all OBSERVED/CONFIRMED)

1. **Re-ran the pinned Minos APK** with `MINIANDROID_TRACE_FOCUS` on the
   EventBus classes: 252,105 focused calls; `EventBus.post` loop at
   `:goto_1e` iterated 50,001× (F084 halt). The event being re-posted:
   `NoSubscriberEvent` (obj#666 → eventBus obj#637), a SINGLE object
   re-posted 402×.
2. **The SPIN-REGS dump** (the F084 guard's own forensic): the
   eventQueue (o655, an ArrayList) showed `__al_n__=0` — EMPTY — while
   the loop kept seeing `isEmpty()==false`.
3. **The resurrection receipts**: `[S27-W5-DUAL-SYNC] recv=o655
   materialized 2 elements` fired **24,999 times** — every `remove(0)`
   shrank the S24 slot store, but the next call's entry dual-sync
   re-materialized the elements from a STALE store. Three measured holes:
   - **H1**: `remove(int)`/`clear` updated the slot store but never the
     **CollectionShadow** store — the entry sync resurrects from it.
   - **H2**: `s24_mirror_to_array` wrote `__array_length__=n` but only
     rewrote `array[0..n)` — after a shrink the **stale mirror tail**
     (`array[i≥n)`) survived, and the entry array-probe (which scanned
     `array[i]` while ignoring the present `__array_length__`) resurrected it.
   - **H3**: `remove(Object)` synced **no** store at all.

**Classification**: the #762 fifth-path family — a `List` mutation path
whose success answer diverges from the other stores' view. NOT an
EventBus (app) defect: on ART the drain terminates; here the runtime
resurrected removed elements.

## B. The fix (IMPLEMENTED, `dalvik_bridge_domain_jdk.cpp`)

The "ONE element, BOTH conventions" doctrine (S27-W5) made **bidirectional**:
1. `s24_sync_shadow()` — after every slot-store mutation (addIfAbsent,
   indexed add, plain add, clear, set, remove(int), remove(Object)),
   rebuild the CollectionShadow store from the live slots (conservative:
   only when the shadow previously held elements for the object).
2. Mirror tail-erase — `s24_mirror_to_array` nulls the stale tail
   (`array[i≥n)`, bounded `kS24TailErase=32`, stops at the first absent
   slot).
3. The entry array-probe honors a **PRESENT** `__array_length__` (even 0 —
   it is the authoritative mirror length) and breaks at null mirror slots.

## C. Proof chain (all TESTED this session)

| Step | Result |
|---|---|
| Minimal repro `s27p0_eventbus_drain_law_test` (NEW, registered in TEST_LAW) | pre-fix: **R2 unbounded (100 iters on a 3-element list)**, R3/R4 FAIL → post-fix: **7/7 PASS** (R2 exactly 3) |
| Rebuild | rc=0 |
| **Real pinned Minos APK** | **rc=1→0, PARTIAL→SUCCESS, 0 exception events, 0 F084 halts, wall 9.1s→487ms, REAL_APP_CONTENT, 82 draw ops** |
| 3-APK zero-drift matrix (cpustats/mancala/anothermonitor, event signatures pre- vs post-fix) | **identical — ZERO DRIFT** |
| Law battery: s25 4/4, s27_audit 7/7, s241 3/3, s255 28 checks, s20_stage 25/25, s20_report 23/23, s20_viewsize 10/10, s20_trace_focus 22/22 | **ALL PASS** |

## D. Knowledge transfers

- **#762 (Opera Mini fifth path)**: the resurrection family is now
  proven with a reproducible mechanism — the Opera investigation should
  check the same three holes in its `ArrayList.add` dispatch chain.
- **The F084 infinite-loop guard is a valid runtime-defect signal**,
  not an app defect: 50,001 visits at a `:goto` loop + a
  SPIN-REGS dump = the right place to look for a divergent store.
- **The focused-trace instrument (S20-P0 #11) proved itself**: the
  storm's call-graph (252,105 events, ring-bounded, honestly dropped)
  + the register dump identified the loop in ONE run.

## E. Follow-ups opened (backlog)

- #59 report-token-order law test, #60 plugin drop-victim discriminator,
  #62 extdiag↔plugin merge decision, #63 monolith decision (unchanged
  from the S20-P0 queue, executed next).
