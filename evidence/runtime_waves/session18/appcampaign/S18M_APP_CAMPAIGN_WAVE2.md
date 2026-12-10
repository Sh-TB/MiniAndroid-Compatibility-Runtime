# S18m — Real-Application Campaign, Wave 2 (2026-10-10, same day session)

Wave 1: `S18M_APP_CAMPAIGN_WAVE1.md` (Mancala playable, CPU Stats real
data). Wave 2 targets the remaining two pinned candidates' SHARED runtime
causes — both found, fixed, and retested on the same binary lineage.

## Fixes

| Fix | File | Law |
|---|---|---|
| F-2 PopupMenu family | `src/dex/dalvik_bridge_domain_ui_graphics.cpp` | `PopupMenu` ctor / `getMenuInflater()` (mint) / `getMenu()` (a MenuShadow-backed Menu) / `setOnMenuItemClickListener` (stored on the popup object) / `show()`+`dismiss()`. Live face (DroidTop #748): the overflow-menu click handler `Lb/a0;.onClick` pc=42 called `PopupMenu.getMenuInflater()` → NULL (no arm existed — the ENG-116 inflater mint only covered Activity.getMenuInflater, and inside a try_shadow_dispatch-gated block no shadow claims PopupMenu) → `.inflate` NPE. Wave-2 note: the first placement landed INSIDE the `try_shadow_dispatch` gate (never reached — no shadow handles PopupMenu); moved to the top level of the domain, verified live. |
| F-3 Notification style family | `src/dex/dalvik_bridge_domain_jdk.cpp` | `Notification$BigTextStyle` (+ Style / BigPictureStyle / InboxStyle / MessagingStyle / DecoratedCustomViewStyle) FLUENT law — every public setter returns THIS (the CONT-41 §12 family). Live face (AnotherMonitor #758): androidx `NotificationCompat$BigTextStyle.apply` chains `new Notification$BigTextStyle(builder).setBigContentTitle(t).bigText(t)` — the stubbed setter voided → move-result-object wrote NULL → `bigText on null` (apply pc=23) → PROPAGATE `ActivityMain.onCreate` pc=14 → the whole notification path + the onCreate continuation derailed. |

## Retest (same methodology as the release matrix; evidence below)

| Candidate | before wave 2 | after wave 2 | the delta |
|---|---|---|---|
| AnotherMonitor (#758) | rc=1, **8 events** | rc=1, **6 events** | the BigTextStyle NPE pair (apply pc=23 + PROPAGATE onCreate pc=14) GONE — the first domino of the onCreate cascade falls |
| DroidTop (#748) | rc=1, **15 events** | rc=1, **13 events** | the MenuInflater NPE pair (a0.onClick pc=42 + PROPAGATE pc=196) GONE — the overflow popup menu now inflates and SHOWS (`[S18M-POPUP] show popup=o691`), the toolbar action row is live |
| CPU Stats | rc=0, 6 events | rc=0, 6 events | identical (zero drift) |
| Mancala | rc=0, 3 events | rc=0, 3 events | identical (zero drift; full-game evidence in wave 1) |

Focused tests after the moves: `s18_tracker_release2_laws_test` **18/18**,
`s16f_resource_trace_reliability_test` **15/15**.

## The remaining signatures (honest, wave-3 queue)

**AnotherMonitor (6)**: (1) `/proc/meminfo` EACCES (the documented
/proc-deny policy — the /proc model is the shared frontier, same family
as CPU Stats' /proc/stat gap); (2) `onCreate` pc=719 — a null-receiver
`View.setOnKeyListener` (a field not yet assigned when the code runs —
downstream of the notification path's earlier derailment); (3)
`setIconRecording` pc=34 SeekBar.setEnabled on null (fired from
`ActivityMain$3.onServiceConnected` — the service-callback timing);
(4) `setTextLabelCPU` pc=16 IndexOutOfBounds (Index: 0, Size: 0 — an
empty first-run list in a `ActivityMain$1.run` runnable).

**DroidTop (13)**: the `d.b` pc=11 ATHROW ×3 (an app-owned throw with
empty message, escaping to compatibility-continue at onCreate
pc=125/157/196) + the `b.a.valueOf("")` enum family (the decompiled
`b/y0.a` shows the app READS an unset first-run preference → empty enum
name → valueOf throws → **the app catches it with its own fallback** —
an app-handled path, recorded not a runtime defect) + the benign
kotlin-reflect CNFE.

Wave-3 candidates (priority): the /proc model family (unblocks
AnotherMonitor's meminfo AND CPU Stats' usage %), the service-callback
timing for setIconRecording, and the DroidTop `d.b` throw chain.

## Status

| Candidate | Launch | Functional test | Defects found | Fix commit | Retest | Status |
|---|---|---|---|---|---|---|
| Mancala #766 | rc=0 | full game (wave 1) | 3 shared | wave 1 | regression clean ×3 | **TESTED — playable** |
| CPU Stats #599 lane | rc=0 | real modeled data + options menu (wave 1) | env contract + usage% | wave 1 | zero drift | **TESTED with env — usage% PENDING** |
| AnotherMonitor #758 | rc=1 | richer tree (81 nodes); notification chain FIXED | BigTextStyle fluent (fixed) + 3 app-path gaps (queued) | this commit | 8→6 events, cleaner onCreate | **PARTIAL — improving, wave 3 queued** |
| DroidTop #748 | rc=1 | popup menu inflates + shows; toolbar live | PopupMenu family (fixed) + app-owned throws (recorded) | this commit | 15→13 events, menu path works | **PARTIAL — improving, app-owned signatures recorded** |
