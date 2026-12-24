# M55 Wave B — the W34 F-BG recovery landed (ANDROID-RUNTIME-04, #775)

## What landed

The W34 transport artifact (issue #775 artifact 1, `W34_FBG_RECOVERY_9ea717db.patch`,
sha256 `05f9bc4a4dea5d4a…` — fetched this session via the issue-artifacts API and
byte-verified against the claimed sha16) applied CLEAN with `git am` on top of
Wave A (`ebc97567`) — zero conflicts. The commit carries the full F-BG wave:

- **F-BG-11** — the AlarmManager scheduling family: `set*/setExact*/setRepeating*/
  cancel` arm the PendingIntentShadow alarm table (one alarm per sender identity,
  scheduling-replaces, deterministic earliest-due pop, repeating self-advance, the
  AOSP trigger-clock law ELAPSED vs RTC) and the engine PUMPS due alarms
  (vsync-keepalive epilogue cadence) through the same gated send pipeline.
- **F-BG-12** — the explicit-component broadcast law: an intent with an explicit
  component resolves DIRECTLY to that receiver (dynamic/manifest/foreign pools),
  gates preserved, filter matching bypassed.
- **F-BG-13** — `android.os.Bundle.EMPTY` minted as ONE identity object at the
  first sget (the at.bitfire.icsdroid NPE root).
- **F-BG-14** — the persistent system-owned alarm registry
  (`<data-root>/system/alarm_manager.json`): alarms survive SIGKILL, re-arm on
  the next launch, identity dedup on restore, corrupt-registry quarantine.
- **F-BG-15/16-family extras** — typed Intent extras (double/float arms) on the
  shadow Intent model.
- The law test `tests/f_bg_alarm_law_test.cpp` (registered in TEST_LAW).

## Verification (this session, on fe07b3bb + Wave A + W34 = current tree)

- **The 33-check F-BG battery: 33 pass, 0 fail** (`f_bg_33.log`) — including
  S1 schedule-before-deadline (ELAPSED clock law), S4 cancel, S5 repeating
  self-advance, S6 scheduling-replaces, S8 registry persisted by-value,
  S9 fresh-process restore + identity dedup, S10 pump→delivery + post-relaunch
  cancel + corrupt-registry quarantine.
- **The full 110-member law battery: 109 PASS + the pre-existing
  m49_wave4_fragment_pipeline_law_test flake** (I3b/T4 sub-fails — proven
  pre-existing on clean fe07b3bb by the Wave-A worktree A/B; this battery run
  and the Wave-A run show the same face).
- **The 14-anchor face gate: byte-identical to the M49 Wave-4 session faces**
  (9 MATCH-PIN + the 4 documented stale-pin drifts + dooz23's documented evolved
  face — every face equal to run/m49/wave4/gates, zero new drift), **hashlaw2
  7/7, FT-21 present** — the alarm wave is pin-neutral on the corpus.

## Provenance reconciliation (Phase 2A complete)

| Piece | W34 disposition | M55 verification |
|---|---|---|
| F-BG-13 Bundle.EMPTY | RECOVERED (verbatim from the #775 text patch) | builds; battery-neutral |
| F-BG-14 registry section | RECOVERED (re-based onto the rebuilt wave-1/2 base) | S8/S9/S10 pass |
| wave-1 alarm table + pump | REIMPLEMENTED by W34 (main never had it) | S1-S7 pass |
| F-BG-12 explicit broadcast | REIMPLEMENTED from the #775 spec | battery pass |
| engine wiring (clocks, identity, flush, pump) | REIMPLEMENTED | anchors byte-identical |

The W34 branch `w34/fbg-recovery` commit `9ea717db` remains PENDING_AUTH on its
own base (a8a79efe) — this landing supersedes it: the SAME patch now lives in
main history (commit `5acab2a0`), applied on the current head instead.

Evidence: `evidence/m55/wave_b/` (f_bg_33.log, the battery + gates logs, the
retromusic RET-CALLER diagnostic stderr that drove the Wave-C root-cause).
