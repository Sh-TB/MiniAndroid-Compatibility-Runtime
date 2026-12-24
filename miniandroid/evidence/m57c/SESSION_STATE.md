# M57c SESSION STATE — 2026-12-24 (the P1 real-execution wave landed: a91a3668)

## Delivered this session (ALL PUSHED to origin/main)

| Wave | Commit | Content | Verification |
|---|---|---|---|
| M57c P1 | `a91a3668` | **F-NEW-960** (the shader/program INFO-LOG String laws — glGetShaderInfoLog/glGetProgramInfoLog NEVER null; arc's Shader.loadShader calls it unconditionally + .isEmpty()) + **F-NEW-961/961b** (the ARC_SPRITEBATCH + FLAT_TEXTURE_QUAD shader families — arc's attrib order + the u_viewportInverse vec2 + the 0-mat4 clip-space passthrough; FamilySig n_vert_vec2) + **F-NEW-960c** (the FBO family routed to PGL's real software object model + the F-NEW-506 write-back for glGenFramebuffers) + **F-NEW-962** (the CHAR[] append overload: append(char[],offset,LEN) ≠ append(CharSequence,start,end); the [C slice is the char ELEMENTS) + battery member #114 `m57c_gl_append_law_test` (15/15) + the F639C-B env-gated append probe | mindustry advanced from first-frame NPE death to PARTIAL 17 frames 0 errors; battery FULL 114-member 113/114 (the 1 = the pre-existing m49w4 flake, identical to the M57 own baseline); gates IDENTICAL to the M57 baseline (dooz24 `a0fae907` MATCH-PIN, ballbreak_tap `a18ae36c` MATCH-PIN, zero new drift); check-source-parity PASS |

Publications (read-back byte-verified): #553 comment `8039099414`,
#573 comment `8039099796`, #787 comment `8039100205`, #695 comment `8039100602`.

## Key results (the P1 matrix — all on binary `20f4f2684b6092a6`)

1. **Corpus recovered**: 28 APKs re-fetched SHA-pinned (all pins MATCHED,
   `run/m57c/pins_verified.json`); corpus 43 APKs. New pins: emmanuelmess_3
   `760fe5ac…`, ebraminio.bouncy_1 `a509db2a…`, mindustry_1116
   `fca4c9d9…`, dozingcat.bouncy_43 `ffda0d9c…` (the canonical #553 pin).
2. **#553 five-target integrated 3× each** (run/m57c/issue553/): gmdice
   base `31e7256a` ×3 + tap `7c542a0e` ×3 BYTE-IDENTICAL (dice-roll state
   change); fish.rings the S91 protocol (tap 184,184@30/40/50) final
   `3aa0cfd2` ×3 IDENTICAL (3 taps → 3 distinct stable board states,
   CLICK to the app's own GameActivity$1); bouncy_43 menu `b9574662` ×3 +
   21/21 app onClick handlers dispatched (doStartGame materializes
   ScoreView+GLFieldView); mindustry PARTIAL ×3; emmanuelmess rc=134 ×3
   (deterministic heap corruption).
3. **Also PROVEN**: ballbreak ball-launch divergence; snake steering
   divergence; the CLICKABLE probe (MINIANDROID_DUMP_CLICKABLES, the
   no---frames enumeration path).
4. **dooz24 anchor HOLDS** on the new binary (`a0fae907` MATCH-PIN at the
   200s gates budget — the 30s harness budget was a parameter artifact).

## The next frontiers (ordered, with the exact reproduction)

1. **mindustry gaussian-blur family** (#553): the post-process chain's
   `SampleOffsets[5]/SampleWeights[5]` ARRAY uniforms — honestly rejected
   by the family gate; needs a real multi-tap blur C-shader pair (the
   capability gap, not an engine bug). Repro: `./build/miniandroid run
   apk_cache/io.anuke.mindustry_1116.apk --width 1080 --height 1920
   --frames 12 --max-seconds 220 -o <dir>` → the IAE "Failed to compile
   shader: Fragment shader" at GaussianBlurFilter.
2. **emmanuelmess heap corruption** (#553/#695): deterministic
   `munmap_chunk(): invalid pointer` abort in CallStack::pop_frame()'s
   free during the libGDX FreeType glyph loop (BufferUtils/copyJni
   F-582/616/622 family the suspect; gdb bt pinned). The S83 GIF proves
   the capability existed — a regression to root-cause. Repro: run
   com.emmanuelmess.tictactoe_3.apk --frames 6 (rc=134 every time).
3. **the ActionBar-overflow measure family** (mancala_12 + diceroller_1,
   ONE law unblocks both): ActionMenuView measures 0x0 because ZERO
   ActionMenuItemView children are ever created — the break is in the
   appcompat presenter chain (ToolbarActionBar → ActionMenuPresenter →
   updateMenuView → item views), BEFORE child creation. Evidence:
   run/m57c/games/mancala12/base/run.stdout (SupportMenuInflater.readItem
   RUNS, no ActionMenuItemView rows).
4. **dooz post-tap recomposition loop** (#573, unchanged from M57): the
   tap is DISPATCHED+CONSUMED; the recomposition never quiesces within
   the F084 budget. Use the 200s gates budget for any dooz run.
5. **retromusic okio/Wire ByteString + MusicService** (#787, unchanged).
6. **a2048 fling/swipe gesture capability** (the runtime input surface
   has tap/long-press/type/ime-submit only).
7. **WebView JS touch pipeline** (tripeaks_4/slot_5 taps dispatch to the
   WebView node but the JS game does not re-render).

## Reproducibility

- Repo: /home/z/my-project/MiniAndroid-Compatibility-Runtime (build:
  `cd miniandroid && make -j2 all`; the M57c binary SHA-16
  `20f4f2684b6092a6` at commit `a91a3668` — HEAD).
- Battery: `bash /home/z/my-project/scripts/m57c_battery.sh` (114 members;
  fresh .rc in run/m57c/battery; list: run/m57c/battery_tests.txt).
- Gates: `bash /home/z/my-project/scripts/m57c_gates.sh` (expect dooz24
  `a0fae907` MATCH-PIN; the 5 stale-pin DRIFTs are the documented
  re-baseline candidates).
- The #553 integrated runs: `bash /home/z/my-project/scripts/m57c_553_integrated.sh`.
- The game harness: `python3 /home/z/my-project/scripts/m57c_game_harness.py`
  + `m57c_framediff.py` (frame-level state-change analysis) +
  `m57c_apidiff.py`. NOTE: give dooz/Compose apps ≥200s budgets.
- APKs: /home/z/my-project/apk_cache (43, all pinned).
- Evidence: miniandroid/evidence/m57c/P1_EXECUTION_WAVE.md; run
  artifacts run/m57c/{games,issue553,battery,gates_final,fetch_log.txt}.
- Env-gated probes added: MINIANDROID_APPEND_TRACE (the F639C-B char[]
  append diagnostic).
