# M56 SESSION STATE — 2026-12-24 (the frontier-closure waves landed)

## Delivered this session (ALL PUSHED to origin/main)

| Wave | Commit | Content | Verification |
|---|---|---|---|
| M56 | `04a397d4` | **F-NEW-953** (the #783 typed-zero ROOT: CollectionShadow.toArray's kind-blind shadow-store loop → kind-dispatched) + **F-C4-589b** (the #787 retromusic Koin root: the F-C4-589 "absolute child replaces parent" File law was the WINDOWS behavior — retired; JDK-21 concat truth, 12-case matrix) + battery member #111 `m56_typed_element_law_test` (16/16) + the TZ/Koin/NA probes | battery 110/111 (the 1 = the pre-existing m49w4 flake), 14-anchor gates IDENTICAL to the pre-wave run (zero new drift), hashlaw2 7/7, FT-21, check-source-parity PASS |
| M56 frontier-2 | `f7985b9e` | **F-NEW-954** (the #787 census WallpaperManager row: getInstance singleton NEVER null + getWallpaperColors honest no-wallpaper null) + **F-NEW-955** (LayerDrawable intrinsic = MAX over the captured layer children) + **F-NEW-956** (Icon.createWithBitmap never null, binds the bitmap) + battery member #112 `m56_wallpaper_icon_law_test` (8/8) | retromusic App.onCreate COMPLETES (three successive NPE layers peeled; API calls 54,743→56,913; reproduced 2× identical), battery 111/112, gates IDENTICAL again (zero new drift) |

Publications (read-back byte-verified): #783 comment `8031888292`
(sha16 ef596919636365dd), #787 comments `8031897655` (sha16
d75239ad0e5b6463) and `8032299103` (sha16 50fe0366de58403d).

## Key results

1. **clock_3** (#783): trimEnd IAE 81→0; DEFAULT_BACKGROUND_ONLY →
   **REAL_APP_CONTENT (PROVEN)**; face `b5a7a35d5fe0564b`→`c77b1d5630a99384`
   (3+3 runs); API calls 140,110→9,678.
2. **clock_8** (#783): rc=1 PARTIAL → **rc=0 SUCCESS** (pristine A/B).
3. **retromusic** (#787): NoBeanDefFound 4+2→**0**; then the App.onCreate
   chain peeled through three more layers (WallpaperManager null →
   LayerDrawable -1 intrinsic → Icon null) — **App.onCreate now completes**,
   API 54,743→56,913.

## The next frontiers (ordered, root-caused, with next reproduction)

1. **retromusic — the support/v4/media AIOOBE family** (the dominant
   remaining count, 98 uncaught in-flight): `ArrayIndexOutOfBounds` unwinding
   `Landroid/support/v4/media/a;.e` (pcs 0x5b/0x1a8/0x11b — a 437-insn
   sparse-switch callback with an ArrayList scan) → `Lpe/c;.<clinit>` →
   `Loe/u;.c` (MediaBrowserCompat chain, background class-init cascade).
   Repro: `./miniandroid/build/miniandroid run apk_corpus/code.name.monkey.retromusic_10703.apk
   --width 1080 --height 1920 --frames 16 --max-seconds 25`; probes
   `MINIANDROID_METHOD_TRACE=Landroid/support/v4/media/a;` +
   `MINIANDROID_ARG_TRACE=Landroid/support/v4/media/a;.e`. Plus CAUGHT Koin
   lazy-singleton failures (zf.q0, c8.c — deferred by the app's own catch,
   not blockers). Side fidelity gap: `[S27-W1] vector rasterize SKIPPED
   res/di.xml paths=0` (blank-white shortcut bitmaps — the APP_PIXELS stage).
2. **clock_3 — the alarm-alert ringtone family**:
   `SYNTH-EXC f141-null-recv: NPE "Attempt to invoke virtual method
   'Landroid/media/Ringtone;.getTitle' on a null object reference"
   method=Lcom/simplemobiletools/clock/c/b;.f pc=13` (1 uncaught —
   RingtoneManager.getRingtone answers null). Repro: same command with
   `apk_corpus/com.simplemobiletools.clock_3.apk`; probe
   `MINIANDROID_METHOD_TRACE=Landroid/media/RingtoneManager;`.
3. **dooz_24 — the kotlinx Flow-cancellation family** (unchanged):
   `"Flow was aborted, no more elements needed"` at `a7.m pc=32` / `se1.m
   pc=24` with `try_range=(none) handler=NOT_FOUND` — check the throw-site
   handler-range lookup (kotlinx catches AbortFlowException internally on
   ART). Face `d602648e8e401895` stable (the documented M55 evolution).

## Reproducibility

- Repo: /home/z/my-project/MiniAndroid-Compatibility-Runtime (build:
  `cd miniandroid && make -j2 all`; build/miniandroid is the frontier-2
  build, commit `f7985b9e`).
- Battery: `bash /home/z/my-project/scripts/m56_battery.sh` (112 members,
  resumable .rc in run/m56/battery; list: run/m56/battery_tests.txt).
- Gates: `bash /home/z/my-project/scripts/m56_gates_final.sh` (14 anchors +
  hashlaw2 + FT-21; the 4 drifted anchors are environment-induced — proven
  on PRISTINE bcf93c23, run/m56/drift_recheck).
- APKs: /home/z/my-project/apk_cache == apk_corpus (same hashes).
- Evidence: miniandroid/evidence/m56/{F953_TYPED_ZERO_TOARRAY.md,
  F589B_FILE_RESOLVE_KOIN.md, F954_956_APP_ONCREATE_CHAIN.md}; run
  artifacts run/m56/{final,verify,after,frontier1}.
- Battery-cache law: the cached members pre-date a bridge change ONLY when
  the changed call-path is unreachable in them (proven by the unconditional
  probes: R347-FILE-CTOR for the File law, S186I-STUB for the manager/Icon
  laws, the getIntrinsicWidth/LayerDrawable grep). Invalidate the cache on
  any change to a path the members DO exercise.

