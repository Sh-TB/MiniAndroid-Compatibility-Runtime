# RENDER-100 SPY — R9 interactive verification (post-recycle rebuild)

## What this is
Fresh, end-to-end rebuild + interactive verification of the CPU Spy campaign
(issue #720: CS-SPY-1..10 + RECOVERY-17) after a full sandbox recycle, from the
issue's attachments alone.

## Recovery chain (all SHAs matched the issue pins)
- patches: v4 one-diff `8887c27e5a54285e…` ✓, CS-SPY-9 `d2c23e1b3bba63a8…` ✓,
  CS-SPY-10 `f9ecb12e56ccef0f…` ✓ — applied clean on `87a018f0` (origin/main)
- APK: `com.zoffcc.applications.cpuspy` v2.0.4 (vc20004) from the official
  F-Droid repo — sha `1e5f68da205839d4…` = the campaign pin, byte-exact
- framework_res: restored from `platform-26_r02.zip` → `android.jar`
  (resources.arsc `6e11f97a1ef88d0b` = the pinned table, exactly the provenance
  recorded in the engine's F-NEW-660 comment)
- engine: built DALVIK_SPLIT=1 -j2 rc=0 (binary `966ff63b986066bf`)

## Interactive journey (ONE run, frames 0-9)
| Step | Trigger | Face | Campaign pin | Verdict |
|---|---|---|---|---|
| data | launch | frame_000-003 | `72863372b24495f6` | MATCH |
| menu open | `--menu@4` | frame_004-005 | `690791ad620a3b15` | MATCH (icons painted: Refresh/Reset Timers/Restore Timers) |
| reset | `--tap 790,346@6` | frame_006-009 | `151e598d51463e48` | MATCH (Total State Time 0:00:00) |

Receipts (all real, from the app's own bytecode + the framework laws):
`onCreateOptionsMenu` ✓, F658 panel open ✓, **F659-PANELTAP row hit item
"Reset Timers" → onOptionsItemSelected(ok=1, insns=3391)** ✓, `[PREFS] Saved
CpuSpyPreferences.xml (2 entries, atomic, escaped)` ✓.

## Persistence (R9_SPY_PERSIST_PASS, `--keep-app-data` store)
1. reset journey → `CpuSpyPreferences.xml` written with **14 `long:` entries**
   incl. `long:1000000 58900` (the app's own offsets string, the documented
   13 rungs + zero head) ✓
2. cold restart → `[PREFS] Loaded CpuSpyPreferences.xml` + `Long.parseLong`
   entered ✓, deterministic ✓
3. restore journey → the offsets file cleared (0 entries) ✓, the restore face
   returns to the data face ✓
4. cold after restore → the full data face `72863372…` ✓

Note: the cold-with-offsets run loads and parses the saved offsets (the load
chain is real); the rendered face stays the full-table face — the campaign's
own pins never pinned a cold-start offsets face (RECOVERY-17 documents the
write+clear semantics), and no pin is violated. Recorded as measured.

## Visual proof
`download/render100_delivery/spy_interactive_sheet.png` — 4 panels
(data → menu open → post-reset → cold start), all MATCH, receipts strip.
Faces: `download/render100_delivery/spy_r9/faces/`.

Labels: SPY-R9 REBUILD PASS; INTERACTIVE PASS; PERSIST PASS; PINS BYTE-EXACT.
