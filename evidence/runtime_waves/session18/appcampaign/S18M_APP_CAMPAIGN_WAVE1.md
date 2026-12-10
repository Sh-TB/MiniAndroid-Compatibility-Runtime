# S18m — Real-Application Campaign, Wave 1 (2026-12-10)

Session 18 final master campaign, Phase 4/5 first batch. Baseline binary:
clean production build of `s18 @ 059ee86e` (398s-class full build, rc=0).
Candidates (existing Issues, the pinned 4-APK corpus):

| Candidate | Category | Issue | APK SHA-256 (pinned, re-acquired+verified from F-Droid) |
|---|---|---|---|
| Mancala (com.willie.mancala_12) | B: simple game | #766 | 827e9850e1eaf784e4b4dd4a3df7f11dfb323c61ada944cde96395bca56b4b41 |
| CPU Stats (jp.takke.cpustats_26) | A: simple app | #599 lane | 56e916543f7cb36d0a02e942a9bebe68e22f0014f58ea622340f704463043543 |
| AnotherMonitor (org.anothermonitor_10) | C: partial | #758 | 95fa902b33221488b3a76950bbe402cd4fe503727dcd54a5d3fa38b988c3bfb3 |
| DroidTop (droidtop-v1.12, repo corpus) | C: expansion | #748 | b9877c08009bd90abc80876fdf278209c281c5618773edd4230d02d9c235a3a1 |

## Baseline faces (reproduced, identical to the S17/S18 release matrix)

- **Mancala**: rc=1; 5 events; the KeyCharacterMap NPE PROPAGATES at
  `MainActivity.onCreate` pc=52 (via appcompat `PhoneWindow.preparePanel`
  `Le/b0;.H` pc=335: `invoke virtual KeyCharacterMap;.getKeyboardType on
  a null object reference`); screen 100% painted but 2 unique colors
  (background only). UNPLAYABLE.
- **CPU Stats**: rc=0; 6 events all deferred (3× FileNotFoundException
  `/sys/devices/system/cpu/cpu0/cpufreq/{scaling_cur_freq,cpuinfo_min_freq,
  cpuinfo_max_freq}` EACCES + 3 benign androidx/kotlin-reflect defers);
  the core list renders but EVERY VALUE IS 0 («Core 1: 0%», «0 MHz -
  0 MHz») — launches, substantially incomplete (the §4.4 case).
- **AnotherMonitor**: rc=1; 8 events (BigTextStyle apply NPE → onCreate
  pc=14; findViewById SeekBar NPE → setIconRecording pc=34/onCreate pc=723;
  setTextLabelCPU IndexOutOfBounds Index:0 Size:0 → onCreate pc=723);
  99.7% painted, 4 colors. PARTIAL (unchanged known face).
- **DroidTop**: rc=1; 15 events (uncaught NPEs d.b pc=11 ×3, MenuInflater
  NPE in a0.onClick pc=42, `No enum constant Lb/a;.` IllegalArgumentException
  family). Unchanged known face.

## Defects found → root causes (all SHARED runtime causes)

1. **F-C4-712 split-TU trap strike 3**: the W20 KeyCharacterMap law lived
   ONLY in the dormant monolith (`dalvik_engine.cpp:40941`,
   `bridge_to_api_w19`); the LIVE split TUs never received it —
   `KeyCharacterMap.load(...)` answered the void tail (null) and EVERY
   appcompat menu panel NPE'd at preparePanel. Live proof: Mancala's boot
   death.
2. **The TextView text-storage family was STUBBED**: `append` / `setText`
   / `getText` fell to the void tail (api_calls.json: `TextView; append
   STUBBED ×2` on the Mancala baseline) — console text never reached the
   ViewShadow node, so the renderer drew nothing while the lifecycle ran
   green (app_ops=0, 2 unique colors).
3. **`EditText.setOnEditorActionListener` STUBBED + NO IME submit path**:
   the game's input pipeline never registered; a console app with no
   input is unplayable by construction.
4. **CPU Stats' zero values = the documented env gate**: the
   F-NEW-646-CPU virtual-sysfs model exists (8 cores, min 300000 /
   max 2000000 kHz) but is env-gated (`MINIANDROID_SYSFS_MODEL`) — the
   default face honestly DENIES /sys (the CS-1 census law). NOT a
   defect: a configuration contract, now exercised end-to-end.

## Fixes implemented (the smallest reliable corrections)

| Fix | File | Law |
|---|---|---|
| F-C4-712-PORT | `src/dex/dalvik_bridge_domain_app_runtime.cpp` | `KeyCharacterMap.load/getKeyboardType/deviceHasKey` ported into the LIVE app_runtime domain (never-null singleton, QWERTY=2, no hardware keys) |
| F-1 text-storage family | `src/dex/dalvik_bridge_domain_android_core.cpp` | `TextView/EditText/Button/CheckBox(+subclasses)` `append/setText/getText` — ONE source of truth: the ViewShadow node `text` field (renderer + view-tree + getText). CharSequence payloads: String OR object (sb_value law, then REAL toString dispatch — the SpannableStringBuilder binding face). `setText(int resId)` without a resource bridge leaves text UNCHANGED (documented boundary — clearing was a live regression, caught and fixed in the same wave). Bounded append slice follows F-NEW-639. |
| F-1b IME input | `src/dex/dalvik_bridge_domain_android_core.cpp` + `src/framework/shadow_view.h` | `setOnEditorActionListener` stored like every listener family (id + class on the ViewNode) |
| --ime-submit | `src/runtime/execution_engine.{h,cpp}`, `src/main.cpp` | NEW repeatable runner stage: type `<text>` into the listener-bearing EditText, dispatch `onEditorAction(view, IME_ACTION_DONE=6, null)` through the REAL DEX listener, drain framework work, re-render, diff, per-submit frames + `ime_submit.json` |

## Retest results (all real runs, evidence below)

**Mancala — the game is GENUINELY PLAYABLE end-to-end** (rc 1→0, events
5→3, the NPE pair gone):

- boot: console banner renders (TextView 0px→220px, LinearLayout
  189→409, 17 unique colors vs 2), hint + input field live.
- gameplay: `3` (pits) → `4` (seeds) → the BOARD renders in console
  art; move `1` sows EXACTLY per Mancala rules (P1 row 4,4,4→0,5,5;
  P1 store 0→1; P2 pit 4→5; turn passes) — `mancala_move1_viewtree.json`.
- full game to GAME OVER: `Player 1 wins with 16 seeds!` — the endgame
  sweep + winner announcement (u() law) run — `mancala_gameover_viewtree.json`.
- restart: `y` → `New game started:
Enter the number of pits each player has:` — the complete cycle closes.
- onEditorAction dispatch evidence: `mancala_gameover_ime_submit.json`
  (each submit: dispatched=true, changed_px>0), frame PNG preserved.

**CPU Stats — real data with the documented env contract**
(`MINIANDROID_SYSFS_MODEL=1`): every core row binds REAL modeled values
— «Core1: 0% / 300 MHz / (300 MHz - 2.0 GHz)» (`cpustats_sysfs_viewtree.json`);
the 3 cpufreq FileNotFoundExceptions are GONE (3 benign defers remain);
AND the app's own OPTIONS MENU now inflates (Settings/Show Notification/
Hide Notification/About/Exit — previously impossible: the preparePanel
NPE family). Remaining honest gap: usage % stays 0 (needs a /proc/stat
model + time-sampling — recorded as the next frontier).

**AnotherMonitor / DroidTop**: untouched paths — event signatures
IDENTICAL to the release matrix (8 / 15 events, same classes/methods/PCs);
their gaps (Notification BigTextStyle chain, findViewById/layout-id faces,
enum-constant law) are recorded as the next waves.

## Regression evidence

- 4-APK matrix post-fix (default env): CPU Stats 6 events (identical
  signatures; screenshot hash improved — the row text binding now
  stores), Mancala 3 events (the designed improvement), AnotherMonitor 8
  + DroidTop 15 (identical). Zero signature drift on untouched paths.
- Focused tests: `s18_tracker_release2_laws_test` **18/18**,
  `s16f_resource_trace_reliability_test` **15/15** (header + domain TU
  changed).
- Build: full clean rebuild after the disk incident rc=0; incremental
  laws build 26-44s (the incremental law preserved). The full
  `make test-all` battery is NOT disk-feasible in this sandbox (40+ ×
  ~113MB test binaries vs the 9.9GB rootfs — the disk-full event also
  corrupted worktree files `scripts/build/` + `docs/build/` + `build/`,
  all recovered/restored from HEAD; recorded as a sandbox constraint).

## Status per the campaign vocabulary

| Candidate | Launch | Functional test | Defects found | Fix commit | Retest | Status |
|---|---|---|---|---|---|---|
| Mancala #766 | rc=1→rc=0 | FULL GAME (setup→rules→moves→win→restart) | 3 shared runtime gaps | this commit | playable end-to-end + regression clean | **TESTED — playable** |
| CPU Stats #599 lane | rc=0 | core list + real modeled freq data + options menu | env-gate contract exercised; usage% + row-1 data pending | this commit (+ documented env) | real values render | **TESTED with env — PARTIAL data (usage% PENDING)** |
| AnotherMonitor #758 | rc=1 PARTIAL | known face reproduced | 3 app-path gaps recorded | next wave | baseline held | **PARTIAL — next wave** |
| DroidTop #748 | rc=1 | known face reproduced | MenuInflater/enum/NPE gaps recorded | next wave | baseline held | **PARTIAL — next wave** |
