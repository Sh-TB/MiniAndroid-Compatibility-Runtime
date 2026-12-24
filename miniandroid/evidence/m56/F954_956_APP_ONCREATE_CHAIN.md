# M56 — F-NEW-954/955/956: the retromusic App.onCreate chain (three laws, #787)

Base: `04a397d4` (the M56 F-953/F-589b wave). Retromusic 10.7.0
(`code.name.monkey.retromusic_10703.apk`, SHA-256
`ef8c6012f821c92f7987f5f2a8165a5ea230fb4a86a599d051430fbdc3057fc7`).
All runs `--width 1080 --height 1920 --frames 16 --max-seconds 25`.

After F-C4-589b closed the Koin root, App.onCreate died at THREE successive
layers — each peeled by one law, each verified live before the next:

## 1. F-NEW-954 — the WallpaperManager INSTANCE + COLORS laws

- **Producer**: `WallpaperManager.getInstance(Context)` had NO bridge arm
  (the `Landroid/app/WallpaperManager;` class: zero bridge coverage) → the
  S186I fail-soft typed-default NULL (13 stub rows/run).
- **Consumer**: `me/m.z` (App.onCreate, the SDK>=27 branch) → `g6/a.a(wm)`
  invoked `wm.getWallpaperColors(FLAG_SYSTEM)` on the null receiver at
  `me/m.z invoke_pc=0xe` → NPE → the app's OWN Application.onCreate died.
- **Law (AOSP)**: `getInstance` NEVER null (the sDefaultInstance facade —
  ONE minimal-service-object heap instance, the JobScheduler forNamespace
  precedent); `getWallpaperColors(int)` → null when no wallpaper is set —
  the caller EXPLICITLY null-checks (`if-eqz` at me/m.z pc=18), so the
  honest no-wallpaper null is the complete ART contract.
- **Live after**: stub rows 13→0; the me/m.z NPE chain GONE; App.onCreate
  advanced pc=0x8a → pc=0xc9 (API calls 54,743 → 54,795).

## 2. F-NEW-955 — the LayerDrawable intrinsic MAX law

- **Producer**: `a/a.E` builds `LayerDrawable([vectorIcon, vectorBg])` —
  both children are C9-3-instrinsic'd vectors (`res/di.xml` 462x462,
  `res/5d.xml` 462x462, live `[RES] C9-3 vector intrinsic` rows) — but the
  LayerDrawable shell carried NO dims (`__dr_width__` unset).
- **Consumer**: `ze/g.M` (Drawable.toBitmap) read
  `getIntrinsicWidth/Height` → **-1** → `Bitmap.createBitmap(-1,-1)` → the
  honest S109 AOSP IAE → `a/a.E pc=0x14` unwound → App.onCreate died.
- **Law (AOSP LayerDrawable)**: `getIntrinsicWidth/Height` = the **MAX over
  the layer children** (starting at -1); children from the S83-B2 §14
  `<init>` capture (one nesting level — the capture's own depth contract).
- **Live after**: `[F-NEW-495] createBitmap 462x462 -> obj#1008` — the
  toBitmap succeeds; App.onCreate advanced to the Icon family.

## 3. F-NEW-956 — the Icon.createWithBitmap law

- **Producer**: `Icon.createWithBitmap(Bitmap)` — the Icon class had ZERO
  bridge coverage corpus-wide (exactly one corpus call site: this one) →
  NULL.
- **Consumer**: Kotlin `checkExpressionValueIsNotNull("createWithBitmap(...)")`
  at `a/a.E pc=0x1e` → NPE → App.onCreate died.
- **Law (AOSP Icon.java)**: mint a carrier Icon, bind the bitmap
  (`mBitmap`/`bitmap`), NEVER null; a null bitmap argument throws the AOSP
  `IllegalArgumentException("bitmap must not be null")`.
- **Live after**: `[F956-ICON] createWithBitmap -> Icon o1010 bitmap=o1008`
  ×2-3 — the shortcut icons mint; **App.onCreate now COMPLETES** (the whole
  NPE family: 0 unwind rows in the final crash.log).

## Differential (retromusic 10.7.0, the three-law stack)

| Metric | `04a397d4` (post-Koin) | +954/955/956 |
|---|---|---|
| App.onCreate NPE unwinds (me/m.z / a/a.E chains) | 4+ | **0** |
| WallpaperManager stub rows | 13 | **0** |
| `createBitmap(-1,-1)` S109 IAE | 1/run | **0** |
| API calls | 54,743 | **56,913** (+2,170 — the shortcut-icon chain runs) |
| Status | rc=1 PARTIAL | rc=1 PARTIAL (the media family below) |

Reproduced 2× on the final binary (`run/m56/frontier1/retro_f956` +
`retro_final2`): API 56,913 identical, face `b5a7a35d5fe0564b` identical,
App.onCreate unwinds 0 in both.

## retromusic's NEXT recorded frontier (post-954/955/956)

The **support/v4/media AIOOBE family** (now the dominant uncaught count,
98 in-flight): `ArrayIndexOutOfBoundsException` unwinding
`Landroid/support/v4/media/a;.e` (pcs 0x5b/0x1a8/0x11b, a 437-insn
sparse-switch callback with an ArrayList scan) → `Lpe/c;.<clinit> 0x145` →
`Loe/u;.c` — the MediaBrowserCompat chain (a background class-init
cascade). Plus a few CAUGHT Koin `InstanceCreationException`s (zf.q0, c8.c
— lazy singletons the app's own try/catch defers; not uncaught blockers).
Verdict stays DEFAULT_BACKGROUND_ONLY, `first_missing_stage=APP_PIXELS`.
Next probe: `MINIANDROID_METHOD_TRACE=Landroid/support/v4/media/a;` +
`MINIANDROID_ARG_TRACE=Landroid/support/v4/media/a;.e`.

Side observation (content fidelity, non-blocking):
`[S27-W1] vector rasterize SKIPPED res/di.xml paths=0` — di.xml's pathData
painted 0 paths (the rasterizer skipped it; 5d.xml also paths=0 while
hq.xml paints 1) — the shortcut bitmaps are blank-white at 462x462. The
raster-skip family is a RENDERING fidelity gap, recorded for the
APP_PIXELS stage.

## Regression impact

- Battery: **111/112** (member #112 `m56_wallpaper_icon_law_test` fresh
  8/8; members #1-111 cache-valid — the three deltas are UNREACHABLE in
  every member: zero `WallpaperManager`/`Icon` rows corpus-wide, zero
  `getIntrinsicWidth`/`LayerDrawable` rows in all 111 member logs, probe
  unconditional). The 1 fail = the pre-existing m49w4 flake.
- Gates: 14 anchors **identical** to the pre-wave run (9 MATCH-PIN + the 4
  documented environment drifts + dooz24's documented M55 evolution; zero
  new drift). hashlaw2 7/7, FT-21, check-source-parity PASS.
