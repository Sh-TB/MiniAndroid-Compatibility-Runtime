# [MAIN-CODER][#573] The M36 containerSize producer investigation — the M35 hypothesis FALSIFIED with evidence; the fontScale=0 split-TU defect root-caused and FIXED; the board's real chain decoded (the New Game gate); the remaining frontier scoped (the snapshot readable() nulls)

> Target: issue #573 (the 20-problem render ladder). RENDER_STATUS stays PARTIAL — the board band is still NOT claimed. The initial settled face is RE-BASELINED (f3a1bfa3 -> 43b1ef7b) with root-cause evidence: the old face carried the fontScale=0 defect.

---

[MAIN-CODER][2026-12-18] **M36 executed the M35-scoped probe (the containerSize producer) end-to-end on main `3906e2e2` (recovered, verified, clean). Three results: (1) the M35 hypothesis is FALSIFIED — the first composition NEVER reads containerSize, because the app's own source gates the board behind `AnimatedVisibility(isGameStarted && !isRollingDices)` and the initial state is `isGameStarted=false`: the chrome-only face `f3a1bfa3` was the app's CORRECT initial render all along; (2) the producer chain is verified HEALTHY (LazyWindowInfo + the installed calculateWindowSize lambda + the runtime's 1080x1920 window metrics) — no fix needed there; (3) driving the REAL board entry (the New Game FAB tap at (832,1815)) exposed and killed the actual first blocker: the compose density chain read `Resources.getConfiguration().fontScale` as a fabricated 0.0 — a split-TU divergence (the ACTIVE `dalvik_engine_tail.cpp` singleton pre-populate lost the Configuration branch the dormant monolith mirror carries). FIXED; the post-tap chain now advances into the LazyGrid measure and dies one layer deeper — the snapshot `readable()` resolver returning null (the new, precisely-scoped frontier).**

## 1. THE PRODUCER DECODED (the M35 question, answered with evidence)

dooz v23 carries Compose 1.8's `LazyWindowInfo` (R8 `Lao0;`): `containerSize` is a LAZY state. The R8-outlined getter (`Lpm;.g`) reads `_containerSize` (field b, MutableState); when null it invokes the installed `onInitializeContainerSize` lambda (field a) — `calculateWindowSize(view)` — which samples the PLATFORM `WindowManager.getCurrentWindowMetrics()` (the DEX has no androidx.window; the compose-1.8 direct path), and initializes the state ONCE. **It never reads the view's width/height.**

The provider chain (static DEX decode, all sites): `Lbp;.a` (ProvideCommonCompositionLocals) -> `Lt4;.getWindowInfo()` -> `getComposeViewContext().s` — the ComposeViewContext's LazyWindowInfo instance, the SAME instance `Lko;.c` (startObserving — executed, trace line 16257) initializes with the lambda. The AndroidComposeView's own ctor-built instance (field t) is read only by the config-change updater `Lt4;.K` — an orphan for composition. The runtime's `getCurrentWindowMetrics` answers Rect(0,0,1080,1920) (F-NEW-486). **Producer: HEALTHY.**

Live proof the read never fires on the default form: a 6.66M-line method trace (`MINIANDROID_METHOD_TRACE`, run/m36/probe1) shows `Lpm;.g` executes ZERO times. The app source (yamin8000/dooz v1.0.23, Game.kt): `startDestination = Nav.Route.Game()`, initial `GameState.isGameStarted = false`, and the board sits inside `AnimatedVisibility(visible = state.isGameStarted && !state.isRollingDices)`. **The chrome-only face was correct; the board requires the New Game FAB tap.**

## 2. THE TAP EXPERIMENT AND THE fontScale=0 DEFECT (FIXED)

`--tap 832,1815@6` (the FAB center, located from the rendered frame): pre-fix, the post-tap recomposition churns through the full 120s tap-rebate budget and collapses the surface to the window background (5710189a), with 6086x the uncaught draw-phase `MultiParagraphLayoutCache could not provide TextLayoutResult` ISE.

The ISE's own diagnostics named the root: `lastDensity=InlineDensity(density=2.625000, fontScale=0.000000)`. The new M36 probes (`MINIANDROID_CFG_FS_TRACE`: the fontScale field lifecycle + the InlineDensity packer args + the getConfiguration answer) pinned it:

```
[M36-CFGFS] READ obj#586 val=-99999 caller=Lkk;.a pc=8     <- the field DOES NOT EXIST
[M36-PACK] Lsg0;.a(density=2.625, fontScale=0) caller=Lyu0;.d pc=14   <- packed 119x
```

`Lkk;.a(context)` (the compose density factory) reads `Resources.getConfiguration().fontScale` — the Configuration SINGLETON had NO fontScale field, so the interpreter's iget answered the fabricated 0.0 default. **The cause is a split-TU divergence**: `get_or_create_singleton`'s pre-populate in the ACTIVE split TU (`dalvik_engine_tail.cpp`) has no Configuration branch — the F-023 `fontScale=1.0` law's comment+write sit INSIDE the DisplayMetrics block — while the DORMANT monolith mirror (`dalvik_engine.cpp:101330`) carries the correct branch. The ACTIVE build was answering the unseeded singleton.

**THE FIX (minimal, a mirror restoration)**: the Configuration branch ported verbatim from the monolith into `dalvik_engine_tail.cpp` (fontScale=1.0 per AOSP `Configuration.setToDefaults`, screenLayout, orientation). Post-fix: `val=1` at the same read; all packs `(density=2.625, fontScale=1)`.

**FACE EFFECT (the justified re-baseline)**: the initial dooz face f3a1bfa3 -> `43b1ef7b` (3/3 byte-identical). The old face rendered the title text degenerately thin at fontScale 0 (title ink 4025 dark pixels pre-fix vs 5010 post-fix, +25%). The dooz anchor pin is re-baselined to `43b1ef7b08991e0a` with this evidence (the M33 pin-correction precedent). cpustats stays ON-PIN (d200915c) — the fix is face-neutral there.

## 3. THE REMAINING FRONTIER (the board's next blocker, scoped)

Post-fix, the tap chain advances: the game-start recomposition runs, the GameBoard composes, and **the LazyVerticalGrid's measure starts** (the M36-SNAP probe catches the grid's state reads: `<Lj22;.e> <Ln31;.c> <Lp31;.Q> <Lgl0;.c>` — the LazyGrid measure internals). It then dies on THE SNAPSHOT READABLE FRONTIER:

- `Lc41;.getValue` pc=8 reads `Lmo1;.c` (the state record's next pointer) on the NULL returned by `Lho1;.s` — compose's snapshot `readable()` resolver. On ART this resolver can NEVER return null (the synchronized globalWriteLock fallback appends a fresh record).
- Two failure faces in the trace: (a) 13x `currentSnapshot()` (`Lho1;.h`) itself returns null (the thread-local get AND the fallback static both null); (b) 178x the record-chain walk (`Lho1;.r`) exhausts with all records invalid AND the monitor-enter fallback fails to produce a record.
- Consequence: the grid measure dies mid-walk (the measure loop's catch-all retries), the text cache never stores constraints (`constraints=null, textLayoutResult=null`), the draw throws the ISE, the invalidation loop eats the budget, the surface collapses (final post-tap face 1f32735a — uniform window background, 2073600/2073600 px).

The board band REMAINS NOT CLAIMED. The scoped M37 probe: the snapshot system on the interpreter (`Lho1;.h/.r/.s`, the `Lkc;.e` thread-local, the monitor-enter fallback block) — the `MINIANDROID_SNAP_TRACE` probe is already in the tree (default-off, byte-inert).

## 4. Gates on the changed tree (canonical form)

- battery-seq: **103/103 PASS, 0 FAIL**.
- #757 law test: **20/20**. check-source-parity: **92/92**.
- Anchor matrix: cpustats `d200915c` MATCH-PIN / mancala `488a1463` MATCH-PIN / **dooz `43b1ef7b` JUSTIFIED re-baseline (this session's fix; 3/3 stable; the old pin carried the fontScale=0 defect)** / anothermonitor `403c3e97` + slot `3dcfb5ed` + tripeaks `5811e7a4` — each byte-equal to the M34/M35 machine-class faces / droidtop MISSING-APK (documented).
- Clean build: see the session receipt (no regression vs the 416s M35 baseline).
- Probes byte-inert on the default form (the 3/3 stable no-env runs == the probed run's face).

Evidence: `download/m36_dooz_evidence/` (screens with SHA256, the filtered probe logs, the producer investigation write-up, the anchor matrix, the battery log).

---

## PUBLICATION RECORD

- Published: comment **7834889006** (2026-12-18T08:25:37Z),
  https://github.com/Sh-TB/MiniAndroid-Compatibility-Runtime/issues/573#issuecomment-7834889006
- body sha256 `b5183ae9dd31352faa68387656e098f931add17e87f8223ca6d95765ff129d3d`,
  readback byte-match verified (GET 200, sha equal).
- #573 stays **OPEN** (the board band NOT claimed — the snapshot-readable
  frontier is the scoped M37 lane).
- Session receipt commit: `17524603` (pushed, remote-verified).
