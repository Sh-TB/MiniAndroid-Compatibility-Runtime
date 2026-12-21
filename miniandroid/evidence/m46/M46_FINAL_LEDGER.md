# M46 — FINAL EVIDENCE LEDGER

**Mission:** complete the read-but-unfinished issues (the M45 entry points:
#774 P0 divergence, #695 targets, #642 verification)
**Session:** 2026-12-21/22 (M46) · **Repo:** `Sh-TB/MiniAndroid-Compatibility-Runtime`
**Outcome:** the #774 claimed divergence FALSIFIED with the exact pinned
bytes; the service-law family battery-locked (member #105) with a REAL new
law (START-RESURRECTION); three more #695 targets executed; the #642
Tetris verification pass delivered; the wave PUBLISHED.

## The evidence ledger

| Item | Required evidence | Result | Class |
|---|---|---|---|
| M45 publication survival | origin/main + 6 comment URLs | origin/main == `49248eae` (ls-remote); all six comments HTTP 200 read-back (#387/#599/#616/#638/#754/#769) | OBSERVED |
| Environment recovery | clone + toolchain + build | depth-1 clone @ `49248eae`; S168 framework-res 16,424,688 B; fonts SHA-verified; clean build RC=0 | TESTED |
| Battery | 105/105 (grew from 104) | **105/105 PASS, 0 FAIL** (incl. the new `m46_service_lifecycle_law_test` 10/10) | TESTED |
| 13 anchors | 13/13 MATCH-PIN | **13/13 MATCH-PIN** — every face byte-identical to the M45 pins (dooz24 `a0fae907`, dooz23 `d602648e`, tictactoe5 `d55056a8`, cpustats26 `410d4bd3`, mancala12 `488a1463`, anothermon10 `403c3e97`, slot5 `3dcfb5ed`, tripeaks4 `5811e7a4`, suntimes135 `efaa3871`, ballbreak10 `5eb62d4d`, notepad122 `5bb9a8e1`, cpustats31 `99f13d8c`, ballbreak_tap `a18ae36c`) | TESTED |
| Dice Roller #616 | MATCH-PIN | **`abdac12cf298a0d8` MATCH-PIN** | TESTED |
| hashlaw2 | 7/7 | **7 PASS lines** | TESTED |
| FT-21 | ctor fields survived | **survived** | TESTED |
| vc23 (A1's exact APK) | the #774 divergence check | **FALSIFIED**: REAL_APP_CONTENT, rc=0, 0 errors, **1601 api_calls == the reference run's count**, full service graph (app log verbatim), startForegroundService + bindService in trace | TESTED |
| START-RESURRECTION law | battery row S6 | `sOnCreate == 2` after stop→start with fresh startId=1 (pre-law face: onStartCommand on the dead record) | IMPLEMENTED + TESTED |
| Notification store | battery rows S7/S8 | startForeground feeds the store; notify/cancel/cancelAll hold | TESTED |
| #640 Fossify Notes 1.2.0 | pinned run + verdict | SHA `1297ee7e…` pinned pre-run; PARTIAL SUCCESS, 0 errors, 4697 ms; frontier: no measure pass (Fossify-commons fragment family) | TESTED (PARTIAL) |
| #651 Vanilla Music 1.3.2 | pinned run + verdict | SHA `0150f083…`; REAL_APP_CONTENT, SUCCESS, 5502 ms | TESTED |
| #655 Markor 2026.10.0 | pinned run + verdict | SHA `c29412e0…`; REAL_APP_CONTENT, SUCCESS, 9118 ms | TESTED |
| #643 / #644 | APK acquisition | BLOCKED-AT-APK: no F-Droid entry, zero GitHub releases, archive host unreachable; SOURCE_BUILD is the documented fallback | BLOCKED |
| #642 Tetris | close-decision pass | 3/3 + interact: rc=0, REAL_APP_CONTENT, 0 errors, face `7124b6037a938924` ×4 byte-identical; 2 taps dispatched (T61), no onClick in this run form | TESTED |
| Remote publication | push + read-back | `49248eae..929431f4 main -> main`; origin/main == `929431f4` (ls-remote + API verified) | TESTED |

## The issue publications (this session)

| Issue | Topic | URL |
|---|---|---|
| #774 | the divergence falsification + the battery gap + the new law | https://github.com/Sh-TB/MiniAndroid-Compatibility-Runtime/issues/774#issuecomment-7927763003 |
| #599 | the service family locked in the battery + vc23 equivalence | https://github.com/Sh-TB/MiniAndroid-Compatibility-Runtime/issues/599#issuecomment-7927763549 |
| #695 | 26/50 executed (three new) + two blocked-at-APK + census | https://github.com/Sh-TB/MiniAndroid-Compatibility-Runtime/issues/695#issuecomment-7927764149 |
| #642 | the close-decision verification pass | https://github.com/Sh-TB/MiniAndroid-Compatibility-Runtime/issues/642#issuecomment-7927764705 |
| #387 | the M46 campaign master update | https://github.com/Sh-TB/MiniAndroid-Compatibility-Runtime/issues/387#issuecomment-7927765338 |

## The honest boundary

- The A1 divergence claim is corrected with evidence, not blamed: the
  reference-side work (the lab pipeline, the emulator boot, the method
  trace) is REAL and valuable; the falsification concerns only the
  MiniAndroid-side reading of the trace.
- #643/#644 are honest BLOCKED items, not failures.
- The #640 Fossify PARTIAL is a frontier record (the Fossify-commons
  fragment family), consistent with the issue's own scope notes.
- The battery Makefile registration was applied with TABs preserved (the
  session's one self-inflicted wound — a whitespace-normalizing edit
  broke the Makefile and was caught by the build, restored from git, and
  re-applied surgically).

## Recovery map for the next session

- Repo: `/home/z/m46repo` (rootfs, fast) — the durable archive is
  `/tmp/my-project` (PolarFS). After any recycle: re-clone @ the pushed
  HEAD, bootstrap the toolchain, build, run `scripts/m46_*.sh`.
- Corpus: `/tmp/my-project/apk_cache` (26 APKs + the three new #695
  targets + vc23).
- Token: `/tmp/my-project/.github_token` (never printed/committed).
- Next entry points: the #573 dooz ladder #2..20 (the Compose SlotTable
  frontier), the #695 remaining 24 targets, #758 AnotherMonitor display
  cadence, the #704/#759 LAYOUT-GEOMETRY charter.

All five comments posted 2026-12-22 and read back BYTE-VERIFIED through the API.
