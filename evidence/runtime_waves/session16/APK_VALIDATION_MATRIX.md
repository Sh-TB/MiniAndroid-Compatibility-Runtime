# S16-F GATE 7 — REAL-APK REGRESSION & BEHAVIORAL VALIDATION MATRIX

Date: 2026-12-10. Binary: the S16-F fix tree (see `run_identity.txt` in
each app's directory). Battery: **72/76 PASS** with EXACTLY the four
known #769 failures
(`battery_s16f_postfix_72of76.log`; the four signatures identical to the
S15/S16 baseline: r25_dispatch_matrix, s234_w26_engine_laws, s235_lane,
s236_port — zero regressions, zero reclassifications). Plus the new
S16-F fence: `s16f_adaptive_icon_law_test` 15/15 PASS.

## The matrix (all pinned APKs, identity-preserved)

| App | APK SHA-256 (prefix) | Exact command | rc | Screenshot SHA-256 (prefix) | S15 reference | Match |
|---|---|---|---|---|---|---|
| DroidTop (#748) | `b9877c08…` (`corpus/droidtop-v1.12.apk`, git-tracked) | `run --trace-live -o <out> <apk>` | 0 | `07a40d9c…` | `07a40d9c…` | **byte-identical** |
| CPU Stats (#599) | `56e91654…` (`jp.takke.cpustats_26.apk`) | `run --trace-live -o <out> <apk>` | 0 | `b75409b2…` | `b75409b2…` | **byte-identical** |
| Mancala (#766) | `827e9850…` (`com.willie.mancala_12.apk`) | `run --frames 20 --frame-delay 100 --trace-live -o <out> <apk>` | 1 | `d5d469cc…` | `d5d469cc…` | **byte-identical** |
| AnotherMonitor | `95fa902b…` (`org.anothermonitor_10.apk`) | `run --frames 6 --frame-delay 400 --trace-live -o <out> <apk>` | 1 | `990e8239…` | `990e8239…` | **byte-identical** |
| ProcessLens (#748 second app) | — (no APK obtainable) | — | — | — | — | **BLOCKED** |

Per-app evidence: `apk_validation/<app>/` (run identity, stdout/stderr
logs, resource_trace.jsonl, screenshot + SHA, fingerprints, RCA report).

## The return-code interpretation (honest, per the campaign law)

A return code alone is NEVER treated as success or failure. For each app
the five levels are stated separately:

| Level | DroidTop | CPU Stats | Mancala | AnotherMonitor |
|---|---|---|---|---|
| Process started | YES (BOOT 7/7) | YES (7/7) | YES (7/7) | YES (7/7) |
| Reached the expected screen | YES — 1,690,880/2,073,600 non-white (toolbar + panel) | YES — 2,066,633 non-white (full dashboard) | YES — full-board render (2,073,600) | YES — 2,072,628 non-white |
| Test interaction completed | N/A (no driver this run) | N/A | N/A (interactive driver dialect remains PARTIAL, #766) | N/A |
| Expected visual produced | YES — byte-identical to the S15 validated reference | YES — byte-identical | YES — byte-identical | YES — byte-identical |
| Exited normally | rc=0 this run (S15 recorded rc=1 on its host — the DroidTop async-exit path is environment-timing-sensitive; the RENDER truth is the byte-identical screenshot) | rc=0 (= the S15 installed-route rc=0 family) | rc=1 (= the S15 reference rc; the known Mancala exit path — same reference screenshot) | rc=1 (= the S15 reference rc; 7 errors/4 warnings, same reference) |

Mancala/AnotherMonitor rc=1 does NOT mean "failed": the process ran the
full frame sequence and produced the byte-identical validated render;
rc=1 is the app's own exit condition under the runtime engine, matching
the S15-recorded reference behavior exactly.

## The adaptive-icon fix on the real matrix (the Gate-2 experiment's scope)

- **DroidTop**: `[A7b] icon @0x7f060000 -> res/E4.xml … DECODED 189x189
  adaptive-icon->rgba` (was: DECODE FAILED "no resolver was provided").
  LAYER_RESOLVE events: bg `@0x7f010002` → app color; fg `@0x7f020001` →
  `res/Wm.xml`.
- **Mancala**: `[A7b] icon @0x7f0d0000 -> res/BW.xml … DECODED 216x216
  adaptive-icon->rgba` (was: DECODE FAILED). LAYER_RESOLVE: bg
  `@0x7f0d0001` → `res/7a.png`; fg `@0x7f0d0002` → `res/S2.png` —
  nested PNG layers through the same resolver law.
- **CPU Stats**: PNG icon path unchanged (`res/M2.png`, 96x96 rgba) — the
  fix touched only AXML containers; the PNG pipeline is bit-stable.
- **AnotherMonitor**: render byte-identical to the S15 reference (the
  fix does not perturb it).

## Known limitations (unchanged, honestly restated)

- ProcessLens: BLOCKED — no APK obtainable (the issue's own record
  documents the 403/404s). Not silently skipped: tracked as BLOCKED.
- Mancala interactive driver dialect: PARTIAL (absent from this lineage;
  #766 remains the runtime lane's work).
- The four #769 engine-gap battery failures remain failing with
  unchanged signatures — the runtime lane's known work, not reclassified.
