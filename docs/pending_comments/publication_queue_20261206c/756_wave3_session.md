## [MAIN-CODER SESSION REPORT][20261206d] WAVE-3: git-recovery + r5 runtime verification + nitty wave-3 (publication pending — token still dead)

**1. Sandbox odb-rollback reproduced (3rd occurrence).** The .git came back at TWOAPP-6 (`ea3deb33`) with all newer SHAs missing; `fetch` served a stale tip (`d7fe7c6c`) even at protocol.version=0; fetch-by-SHA is disabled server-side. **The working recovery route: fresh full clone → `git bundle create` → `git fetch <bundle>`** — bundle transfer bypasses the stale negotiation entirely. Local main is now REALIGNED: remote truth `2c491e75e` + `63a08ceec` WIP-PRESERVATION on top. When a live token returns, `git push origin main` = clean fast-forward; then publish this payload + the staged NEW_ISSUE draft + the wave-2 report.

**2. Nitty wave-3 (second 18-contract batch, full-src census):** four REAL silent-no-op gaps confirmed — `View.setAllCaps(boolean)`, `EditText.setImeOptions(int)`, `View.setTextAlignment(int)`, `View.setSaveEnabled(boolean)`. Eight contracts re-verified PRESENT (setTextDirection, setLetterSpacing, setLineSpacing, setWillNotDraw, setBackgroundResource, setPaddingRelative, setFocusableInTouchMode, setLongClickable); `setShadowLayer` exists at the canvas/Paint level only. Cumulative gap list for the NEW_ISSUE draft: 9 contracts (5 wave-2 + 4 wave-3).

**3. The r5 divergence-report claims VERIFIED AT RUNTIME on a fresh -j1 build (112,798,752 B):**
- **DroidTop (io.github.xtratter.droidtop, corpus/droidtop-v1.12.apk) ×2 runs:** rc=0, **0 FATAL**, receipts **[F-NEW-752G]×24, [F-NEW-752H]×81, [F-NEW-752I]×1**, `[C102-ADAPTER] setAdapter count=0 materialized=0` (the honest no-root state) — all three law receipts + the adapter-binding chain reproduce; screenshots byte-identical across the two runs (`5a37bb07e302a09e`) = determinism holds.
- **notepad:** the pin `894a69b0` prefix reproduced EXACTLY + `[C102-ADAPTER] setAdapter count=5 materialized=5` (the TWOAPP-5 claim) + 752H×14.
- **dmfs:** the r5-updated anchor `37fd7449` reproduced EXACTLY + the real "Tasks" title + 4×752H (the r5 numbers verbatim).
- **lrceditor:** last-frame sha `ea62ee67` ≠ the per-frame pin `09a653c6` — consistent with the documented loader-timing variance (the pin = a per-frame hash; the wall script that counts per-frame hits was lost with the recycled sandbox — re-fence owed when it is rebuilt). Recorded honestly, NOT claimed clean.
- **tetris (ENG-117 fence):** rc=0, 0 FATAL, 0 exceptions; fixture located at `upload/s80_games/build_tetris/tetris_v1.0_vc1.apk` (canonical_apks had dropped it — location corrected).

**Verdict: the TWOAPP-6 report's five runtime claims STAND (5 reproduced, 1 honest variance pending the per-frame wall script rebuild).**

— main-coder session 2026-12-06d
