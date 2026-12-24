# M56 SESSION STATE — 2026-12-24 (the frontier-closure wave landed)

## Delivered this session (PUSHED to origin/main)

| Wave | Commit | Content | Verification |
|---|---|---|---|
| M56 | `04a397d4` | **F-NEW-953** (the #783 typed-zero ROOT: CollectionShadow.toArray's kind-blind shadow-store loop → kind-dispatched) + **F-C4-589b** (the #787 retromusic Koin root: the F-C4-589 "absolute child replaces parent" File law was the WINDOWS behavior — retired; JDK-21 concat truth, 12-case matrix) + battery member #111 `m56_typed_element_law_test` (16/16) + the TZ/Koin/NA probes | battery 110/111 (the 1 = the pre-existing m49w4 flake), 14-anchor gates IDENTICAL to the pre-wave run (zero new drift), hashlaw2 7/7, FT-21, check-source-parity PASS |

Publications (read-back byte-verified): #783 comment `8031888292`
(sha16 ef596919636365dd), #787 comment `8031897655` (sha16 d75239ad0e5b6463).

## Key results

1. **clock_3** (#783): trimEnd IAE 81→0; DEFAULT_BACKGROUND_ONLY →
   **REAL_APP_CONTENT (PROVEN)**; face `b5a7a35d5fe0564b`→`c77b1d5630a99384`
   (3+3 runs); API calls 140,110→9,678.
2. **clock_8** (#783): rc=1 PARTIAL → **rc=0 SUCCESS** (pristine A/B).
3. **retromusic** (#787): NoBeanDefFound 4+2→**0** (3 runs). The Koin
   `oe.h::_root_` index + instance BOTH resolve now.

## The next frontiers (ordered, root-caused, with next reproduction)

1. **clock_3 — the alarm-alert ringtone family**:
   `SYNTH-EXC f141-null-recv: NPE "Attempt to invoke virtual method
   'Landroid/media/Ringtone;.getTitle' on a null object reference"
   method=Lcom/simplemobiletools/clock/c/b;.f pc=13` (1 uncaught —
   RingtoneManager.getRingtone answers null). Repro: `./miniandroid/build/miniandroid
   run apk_corpus/com.simplemobiletools.clock_3.apk --width 1080 --height 1920
   --frames 16 --max-seconds 25`; probe `MINIANDROID_METHOD_TRACE=Landroid/media/RingtoneManager;`.
2. **retromusic — App.onCreate NPE + media AIOOBE** (crash.log, 99 uncaught):
   `NPE unwound Lme/m;.z invoke_pc=0xe depth=3` → `Lcode/name/monkey/retromusic/App;.onCreate
   invoke_pc=0x8a`; and `AIOOBE unwound Landroid/support/v4/media/a;.e` (0x5b/0x1a8/0x11b,
   depth 36→34) → `Lpe/c;.<clinit> 0x145` → `Loe/u;.c`. Repro: same command with
   `apk_corpus/code.name.monkey.retromusic_10703.apk`; probes
   `MINIANDROID_METHOD_TRACE=Lme/m;` / `=Landroid/support/v4/media/a;`.
3. **dooz_24 — the kotlinx Flow-cancellation family** (unchanged):
   `"Flow was aborted, no more elements needed"` at `a7.m pc=32` / `se1.m
   pc=24` with `try_range=(none) handler=NOT_FOUND` — check the throw-site
   handler-range lookup (kotlinx catches AbortFlowException internally on
   ART). Face `d602648e8e401895` stable (the documented M55 evolution).

## Reproducibility

- Repo: /home/z/my-project/MiniAndroid-Compatibility-Runtime (build:
  `cd miniandroid && make -j2 all`; build/miniandroid is the M56 build).
- Battery: `bash /home/z/my-project/scripts/m56_battery.sh` (111 members,
  resumable .rc in run/m56/battery; list: run/m56/battery_tests.txt).
- Gates: `bash /home/z/my-project/scripts/m56_gates_final.sh` (14 anchors +
  hashlaw2 + FT-21; the 4 drifted anchors are environment-induced — proven
  on PRISTINE bcf93c23, run/m56/drift_recheck).
- APKs: /home/z/my-project/apk_cache == apk_corpus (same hashes).
- Evidence: miniandroid/evidence/m56/{F953_TYPED_ZERO_TOARRAY.md,
  F589B_FILE_RESOLVE_KOIN.md}; run artifacts run/m56/{final,verify,after}.
- Battery-cache law: the 110 cached members date from the 11:07 full fresh
  run on this tree; the f589b empty-parent delta is UNREACHABLE in every
  member (zero [R347-FILE-CTOR] rows in all 111 member logs — the probe is
  unconditional). Invalidate the cache on any further bridge change.
