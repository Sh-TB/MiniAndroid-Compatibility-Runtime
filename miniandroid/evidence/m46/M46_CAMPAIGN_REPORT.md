# M46 — THE SERVICE-LAW BATTERY WAVE: the #774 divergence falsified, the ActiveServices family battery-locked, the START-RESURRECTION law landed, three more #695 targets executed

## Campaign Report — Session 2026-12-21/22 (fresh clone @ `49248eae`)

**Mission (the owner's standing directive):** go back to every issue that
was read but not completed and complete its information — the M45 ledger's
next-session entry points (#774 the P0 reference-lab divergence, #695 the
remaining targets, #642 the Tetris close-decision pass).

**Phase 0 — the M45 claims independently verified first (never trust a
prior session's prose):**
- origin/main == `49248eae` (git ls-remote, verified).
- All six M45 issue publications read back through the API (HTTP 200,
  correct issue numbers, full bodies): #387/#599/#616/#638/#754/#769.
- The publication debt is REAL and CLOSED — no re-publication needed.

**The sandbox reality this session:** the M45 workspace was recycled again
(`/home/z/my-project` reset to a Dec-9 snapshot). The archived workspace
survived at `/tmp/my-project` (PolarFS) — all campaign artifacts, the APK
corpus (26 APKs), the toolchain scripts and the token. The repo was
re-cloned (depth 1 @ `49248eae`, 1.1 GB), the toolchain bootstrapped
(aapt2 2.20-14304508, ecj 3.33, r8 8.13.23, the android-34 stubs jar with
the S168 framework-res table at exactly 16,424,688 B), fonts in-repo
(DroidSansMono SHA-verified). Clean build RC=0 (2 vCPU, 4 GB).

## 1 — The #774 "first behavioral divergence" — FALSIFIED with the exact pinned bytes

The reference lab (#774, comment 7923821491) claimed: "MiniAndroid never
creates any service/notification (0 calls in trace)" for cpustats vc23
(SHA-256 `fc474b7b287ed466f9a0faca2e10c5bf1934c0fbe6ea9c5ae27971e56a6629dd`).

The APK was re-fetched from F-Droid (byte-identical to the pin) and run on
current main `49248eae` in the reference run's exact form
(`--execution-mode real-dalvik`):

- rc=0, **REAL_APP_CONTENT**, 0 errors, 1601 api_calls — **exactly the
  reference run's own api_calls count** (if the two service calls were
  missing the count would be 1599).
- The service graph is ALIVE, the app's own log lines verbatim:
  `UsageUpdateService.onCreate` → `load settings` → `GatherThread: start`
  → `startThread: thread start` → `onStartCommand[false]` → `onBind` →
  `onServiceConnected` — the complete ActiveServices + bind chain.
- The trace records BOTH service calls: `PreviewActivity.startForegroundService`
  (the SDK≥26 arm the DEX actually takes at pc=144; decoded and verified in
  the vc23 bytecode) and `PreviewActivity.bindService`.
- The notification absence is the APP's own correct behavior on BOTH
  systems: `onStartCommand[false]` (no FOREGROUND_REQUEST) → the service
  never goes foreground → no notification. On the real Android 4.4.2
  reference the DEX takes the pc=148 `startService` arm (SDK 19 < 26)
  WITHOUT the extra — the same `[false]` receipt.

**Verdict: the claimed divergence does not reproduce.** The most likely
reading: the reference-side trace parser matched its own trace format and
missed the MiniAndroid api_calls rows. The honest evidence record on #774
is corrected by this session's comment (with receipts).

## 2 — The REAL defect the episode exposed: ZERO battery coverage for the service family

Across 104 battery members, not one exercised the ActiveServices law
family (startService / startForegroundService / stopService / bindService)
or the F-NEW-695 notification store — a REAL service-law regression could
not have been caught. Writing the coverage found an actual AOSP
divergence:

**The M46 START-RESURRECTION law** (`dalvik_bridge_domain_android_core.cpp`):
AOSP `ActiveServices.bringUpServiceLocked` re-creates a STOPPED service —
a `startService`/`startForegroundService` on a destroyed record must reset
it and run `onCreate` again. The engine delivered `onStartCommand` on the
dead record without re-creating it (the CODER7 WAVE-9 resurrection had
fixed the BIND path only). The law mirrors the WAVE-9 record reset for
the start path, with its own SVC-START trace receipt.

**The battery member #105** — `tests/m46_service_lifecycle_law_test.cpp`
(a synthetic `LMySvc;` extends `Landroid/app/Service;` with real DEX
bodies for onCreate/onStartCommand/onDestroy driven through the REAL
`bridge_to_api` dispatch), ten assertions:
S1 startService → ComponentName + onCreate once + onStartCommand(flags=0,
startId=1) · S2 restart on live service → onCreate NOT re-run, startId=2 ·
S3 startForegroundService → the same bring-up law (startId=3) · S4 the
not-installed shape → honest NULL · S5 stopService → true + onDestroy ·
S6 START-RESURRECTION → onCreate AGAIN + fresh startId=1 · S7
startForeground(id, n) feeds the same notify store · S8 the store law
(post/overwrite/cancel/cancelAll). **10/10 PASS.**

## 3 — The verification (every gate on the final tree)

| Gate | M45 | M46 (this session) | Verdict |
|---|---|---|---|
| Battery | 104/104 | **105/105** (the new law test is member #105) | GREW, ALL GREEN |
| 13 anchors | 13/13 MATCH-PIN | **13/13 MATCH-PIN** (every face byte-identical; the dooz/tictactoe rc=1 budget-timeout shape unchanged from M45) | REPRODUCED |
| Dice Roller #616 | MATCH-PIN `abdac12cf298a0d8` | **MATCH-PIN** | REPRODUCED |
| hashlaw2 | 7/7 | **7 PASS** | REPRODUCED |
| FT-21 | ctor fields survived | **ctor fields survived** | REPRODUCED |
| cpustats vc23 (A1's exact bytes) | — | **REAL_APP_CONTENT, rc=0, 0 errors, 1601 api_calls, full service graph** | NEW EVIDENCE |
| Build | ~460 s RC=0 | **RC=0** (rebuild with the law: RC=0) | SAME CLASS |

## 4 — The #695 target executions (three new, two honestly blocked)

Fetched exact versioned APKs from F-Droid, SHA-pinned BEFORE any run (the
WS-43 protocol), executed on the final tree:

| # | target | pin (sha256 head) | verdict |
|---|---|---|---|
| #640 | Fossify Notes 1.2.0 (vc5) | `1297ee7e…` | **TESTED (launch, PARTIAL)** — PARTIAL SUCCESS, 0 errors, 4697 ms; the frontier: no measure pass recorded (the Fossify-commons ViewPager/fragment family) |
| #651 | Vanilla Music 1.3.2 (vc13200) | `0150f083…` | **TESTED** — REAL_APP_CONTENT, SUCCESS, 7 caught errors, 5502 ms |
| #655 | Markor 2026.10.0 (vc164) | `c29412e0…` | **TESTED** — REAL_APP_CONTENT, SUCCESS, 25 caught errors, 9118 ms |

Blocked-at-APK (honest record): #643 Flappy Cow 3.4.0 (vc31) and #644
Pixel Dungeon — no F-Droid main/archive entry (the archive host is
unreachable from this sandbox), zero GitHub releases on both upstream
repos; the SOURCE_BUILD route remains the documented fallback.

Census this session (API): the S-series #610–#674 verified — 23 targets
carried execution receipts before M46; M46 adds #640/#651/#655 → **26/50
executed** (24 remain; #643/#644 blocked-at-APK).

## 5 — The #642 Tetris close-decision verification pass

`com.example.tetris_1.apk` (SHA `b75eac0e…`): **3/3 deterministic cold
runs + 1 interaction run, all rc=0, REAL_APP_CONTENT, 0 errors, face
`7124b6037a938924` byte-identical 4/4**. Two scripted taps dispatched
(T61-REBATE receipts); no onClick delivery recorded in this run form (the
WS-43 session's state-change evidence stands as the interaction receipt).
The close-decision evidence set on the current tree is complete.

## 6 — Publication

- The wave commit (the START-RESURRECTION law + the battery test + the
  Makefile registration) + the evidence bundle, pushed to origin/main.
- Issue comments with receipts: #774 (the falsification + the battery gap
  closed + the new law), #599 (the service family locked + vc23
  equivalence), #695 (three executed, two blocked, the honest census),
  #642 (the verification pass), #387 (the campaign master update).

## 7 — Artifacts

- `miniandroid/evidence/m46/logs/battery_final.log` — **105/105**
- `miniandroid/evidence/m46/logs/gates.log` — 13/13 anchors + Dice Roller
  + hashlaw2 7/7 + FT-21
- `miniandroid/evidence/m46/logs/law_test.log` — the 10/10 law test
- `miniandroid/evidence/m46/logs/vc23/` — the A1-comparison run (report,
  api_calls.json, the app service log)
- `miniandroid/evidence/m46/logs/targets/` — the three #695 runs
- `miniandroid/evidence/m46/logs/tetris/` — the #642 verification runs
- `tests/m46_service_lifecycle_law_test.cpp` — the permanent regression
  law (battery member #105)
- Sandbox-level: `run/m46/**` (the full evidence discipline),
  `scripts/m46_*.sh` (the verification tooling)
