# [MAIN-CODER][#573] The M34 recomposition-lane findings — the ISE storm root-caused & repaired; the board's zero-cell chain decoded (PUBLICATION_PENDING)

> Target: issue #573 (the 20-problem render ladder). Status: PUBLICATION_PENDING (no token this session). RENDER_STATUS stays PARTIAL — the board band is still NOT claimed.

---

[MAIN-CODER][2026-12-18] **M34 executed the post-tap recomposition lane on main `3f295bbf`. Two results: (1) the 40x/run LookaheadScope ISE storm is ROOT-CAUSED as the runtime's own stale boolean order — FIXED, ISE 40→0, face-neutral; (2) the board's zero-cell chain is now decoded end-to-end with the app's own source: the board sizes itself from `LocalWindowInfo.containerSize.width`, which collapses with the view's 1×1 size — the precise 1×1 writer is the remaining scoped probe.**

## 1. THE ISE STORM — THE ENGINE'S OWN STALE v18 BOOLEAN ORDER (FIXED THIS SESSION)

The M33 record named "the LookaheadScope attach chain — requestLookaheadRemeasure cannot be called on a node outside LookaheadScope ISE, contained 40x/run" as a named frontier. M34 evidence (the new `MINIANDROID_EXC_CALLERS` caller-chain diag + THROW759-CTOR object-count parity + the mark/ISE interleave in the stderr timeline) proves the thrower was **the runtime's own S221 measure-bridge**: its `Lt4;.z(node, TRUE, TRUE, FALSE)` forced-mark call — where the v23 DEX-TRUTH is:

```
Lt4;->z(Lel0;,Z,Z,Z)V
  0x0000: v0 = this.c0                      // the MeasureAndLayoutDelegate
  0x0002: if-eqz v7 -> 0x94                 // v7 = the FIRST boolean
  0x0004: v7 = delegate.b                   // the lookahead manager
  0x0006: v1 = node.l                       // the node's lookahead scope
  0x000a: if-eqz v1 -> 0x0d                 // scope null → throw
  0x000d: const-string "Error: requestLookaheadRemeasure ..."
  0x000f: invoke-static Log0;.b             // composeRuntimeError → athrow
  ...
  0x0094: invoke-virtual Lzs0;->r           // THE REQUEST MARK (v7=FALSE lands here)
```

The LOOKAHEAD gate is the FIRST boolean on the v23 R8 map; the S221 law was written against the v18 map (lookahead on the THIRD boolean, A/B-proven "(T,T,T) throws / (T,T,F) clean"). When the anchor pin moved to the v23 APK, **every forced mark silently died in the ISE while "dispatched=YES" masked it — NO forced mark reached `delegate.r()` on the v23 line.** The 40x/run ISE count was exactly the census-node count (40 nodes, THROW759-CTOR parity across E1/E2 arms).

**The fix (minimal, evidence-supported)**: the boolean order corrected to `(F, T, T)` at all four injection sites (the S221 bridge + the env-gated T70-VREFIRE-Z ladder, in both dalvik_engine.cpp and dalvik_engine_invoke.cpp). The third boolean gates the `owner.F()` traversal schedule.

**Post-fix (E5)**: ISE 40→**0**; THROW759-CTOR 44→4 (only the four pre-existing contained CompositionLocal fallbacks remain); the 24 marks now land; +329 canvas ops of real measure/draw churn; the 51x kotlinx AbortFlowException storm UNCHANGED (see §3 — it is not a defect); **the settled dooz face `f3a1bfa3ab9181ce` is byte-identical (FACE-NEUTRAL — the corrected pin still holds)**.

## 2. THE BOARD'S ZERO-CELL CHAIN — DECODED WITH THE APP'S OWN SOURCE

The dooz source (GitHub yamin8000/dooz, `feature_game/.../GameBoard.kt`) sizes the board from the WINDOW, not from its constraints:

```kotlin
val screenWidth = with(LocalDensity.current) {
    LocalWindowInfo.current.containerSize.width.toDp()
}
val boxSize = remember(screenWidth) { screenWidth - (2 * boxPadding.value).dp }
val boxItemSize = remember(boxSize) {
    ((boxSize.value - itemMargin.value * (gameSize - 1)) / gameSize).dp
}
LazyVerticalGrid(modifier = Modifier.size(boxSize), ...)
```

M34 runtime evidence:
- The ComposeView (`Lt4;` node 1547) measures EXACTLY 1080×1920 on every R347-MEASURE event (7/run, wspec=0x40000438 EXACTLY) — the runtime's measure answers are healthy.
- But the render-walk census reports the view at **1×1 from frame 3 on** — the size-collapse — while the app's own `addView` had installed a plain `View` child (2857) with LayoutParams (1,1) and the androidx `setContent` law installs the ComposeView itself with `DefaultActivityContentLayoutParams = WRAP_CONTENT×WRAP_CONTENT` (verified against the androidx source — the runtime's w=-2 h=-2 record is AOSP-faithful).
- The runtime has NO LocalWindowInfo concept (source grep: zero hits) — the value is app-DEX fed from the view's live size.

**The chain**: view 1×1 → `WindowInfo.containerSize = (1,1)` → `screenWidth ≈ 0` → `boxSize NEGATIVE` → `LazyVerticalGrid(Modifier.size(<0))` → **ZERO cells materialize** (the census proves no cell geometry ever exists: no 3×3 pattern, no cell-sized ROUNDRECTs; the insertAt census stays constant at 40 nodes — the grid's subcompose never runs) → the Game screen renders chrome-only. This is why the settled face shows complete chrome over an empty board zone, and why no tap can ever hit a cell.

**The remaining scoped probe** (next session, M35 candidate): the precise writer of the 1×1 — all runtime measure events return 1080×1920, so the 1×1 is written by the layout/size path (the [WALL-REGS] dumps show the Compose measure internals churning `[Lel0;` arrays at the budget-halt frontier). A per-layout trace on node 1547 catches it; the fix candidate is in the runtime's wrap_content size resolution, NOT in the renderer.

## 3. THE ABORT STORM IS NOT A DEFECT (M33's second frontier, dispositioned)

The 51x/run `AbortFlowException` (`La;` extends CancellationException, no-op fillInStackTrace — decoded from the DEX) fires at `La7;.m`/`Lse1;.m`/`Leo;.P`/`Let;.a` (animation-flow collector steps), resumes through `Lne;.g` on `Ltx;.run` Runnables, and each one is **caught by the app's own typed handler at `Llo;.B` (type=La;)** — the engine's unwind resolves the typed catch correctly (EXC-PROPAGATE evidence). This is the normal kotlinx flow-abort protocol executing. No runtime action warranted.

## 4. The new diagnostic law (default-off)

`MINIANDROID_EXC_CALLERS=1` prints up to 12 innermost call-stack frames at every [EXCEPTION] athrow event (bounded 400/process) at both logger sites. Default runs are byte-inert (the E1 face pin matches with and without).

## 5. Environment records (this session)

- Sandbox recycle recovery: fresh clone from GitHub (remote main `3f295bbf` verified); framework table restored by the bootstrap law (16,424,688 B == S168 pin).
- APK re-acquisition from F-Droid: dooz byte-exact to pin `299eab21...`; slot + tripeaks recovered (face pins verified at runtime in the M34 anchor matrix); **droidtop MISSING** (removed from F-Droid — the anchor matrix runs 6/7 with the droidtop slot honestly absent).
- Gates on the changed tree: see the M34 session ledger (`download/m34_session_ledger.md`) for the battery/law/parity/anchor results.

## 6. Next engineering priority (M35 candidate)

The 1×1 writer: a per-layout trace on ComposeView node 1547 → the wrap_content size-resolution law → `LocalWindowInfo.containerSize` healthy → `boxSize` positive → the LazyVerticalGrid's first subcompose. The board band remains NOT claimed until cells materialize with visual evidence.

## Publication record (M35 session, token verified as Sh-TB)
- Published to #573: https://github.com/Sh-TB/MiniAndroid-Compatibility-Runtime/issues/573#issuecomment-7825283293 (comment 7825283293, 2026-12-18T00:05:13Z)
- Readback verified: body sha256 byte-match; issue state open (by design — the board band is NOT claimed).
