# [MAIN-CODER][#573] The M35 1×1 writer probe — ROOT-CAUSED AND FIXED (the degenerate-collapse rejection law); the board band still NOT claimed (the next link scoped)

> Target: issue #573 (the 20-problem render ladder). RENDER_STATUS stays PARTIAL — the board band is NOT claimed. The settled face is byte-identical (`f3a1bfa3ab9181ce`); the fix repairs the CENSUS collapse, and the remaining blocker sits EARLIER in the chain (scoped below).

---

[MAIN-CODER][2026-12-18] **M35 executed the M34-scoped probe (the 1×1 writer) and landed the fix. The writer was `measure_node_raw`'s native final resolve, reached through the F-NEW-496 NATIVE (T7) takeover after a wall-budget halt froze the parent's DEX onMeasure — the native wrap_content resolve collapsed the ComposeView to 1×1 over its own healthy DEX contract. Fixed with a minimal degenerate-collapse rejection law; verified face-neutral; all gates green.**

## 1. THE PROBE — a new env-gated geometry-write watcher (default-off)

`MINIANDROID_GEO_TRACE=<view_id>` (=0 traces all views) instruments every `measured_*` writer site — 22 sites across the framework shadows, the active split bridge domains (ui_graphics ×9, app_runtime_p4 ×1, engine_invoke ×2), the layout inflater (×5) — plus three render-walk observers (`visit`, `push-measured`, `funnel-box`). Bounded 400 lines/thread. Default runs are byte-inert (verified: zero trace lines and a byte-identical face on the default form). Same diagnostic-law shape as M34's `MINIANDROID_EXC_CALLERS`.

## 2. THE WRITER — direct trace evidence (run/m35/probe_1547)

The healthy frame cycle (16-frame completed-run form, APK pin `299eab21`, 1080×1920):

```
setMeasuredDimension pre=(0,0 1080x1920) dexv=0→1   ← DEX onMeasure (the R347 dispatch)
layout-setFrame rect=(0,0 1080x1920)                ← DEX onLayout → child.layout
push-measured pre=(0,0 1080x1920)                   ← the walk's measured push
visit pre=(0,0 1080x1920)                           ← the census: 1080×1920
```

The collapse frame (the wall-budget halt chain): the budget froze `Lr;.onMeasure` (the parent content FrameLayout's DEX onMeasure) AT ENTRY (WALL-STOP pc=0x3, regs `v0=o1201<Lho;> v1=spec1080 v2=spec1920`), the VirtualMachineError unwound to APP BOUNDARY, and the runtime's F-NEW-496 fallback took over NATIVELY:

```
[EXC-PROPAGATE] VirtualMachineError uncaught at MainActivity.onCreate → APP BOUNDARY
[GEO-WRITE] site=inf-final pre=(0,0 1x1) dexv=1 dex=(1080x1920) lp=(-2,-2) laid=1
[F-NEW-496] onMeasure no-write-back fallback: spec 1080x1920 -> measured 1080x1920 (NATIVE class-law takeover (T7))
```

`inf-final` = `measure_node_raw`'s final resolve (layout_inflater.cpp). The T7 takeover called `measure_view_spec` on the parent, which recursed into the ComposeView child: the wrap_content resolve computed `total_content = the only Android child = the 1×1 placeholder View` → `final = 1×1` — **clobbering the same node's healthy DEX store (`dex=(1080x1920)`, `dexv=1` — visible in the same trace line)**. From that write on, every drain census reported 1547 at 1×1 (12 collapses in the pre-fix run; 17/17 healthy in the post-fix run — the repair is census-proven).

## 3. THE FIX — the degenerate-collapse rejection law (minimal, evidence-scoped)

In `measure_node_raw`'s final resolve: a native fallback must never COLLAPSE a view to a degenerate size when a valid non-degenerate DEX-measured contract exists:

```cpp
if (n->dex_measure_valid && n->dex_measured_w > 2 && n->dex_measured_h > 2
    && final_w <= 2 && final_h <= 2) {
    final_w = n->dex_measured_w;
    final_h = n->dex_measured_h;
}
```

The same poison-signature family as S27-W4 (degenerate DEX onLayout writes rejected over a canonical frame) and the R-NEW-438 degenerate guards. **SCOPE WAS SHAPED BY A REGRESSION A/B**: the first, broad form of the guard (any valid DEX answer overrides the native resolve) regressed cpustats — its nav button (`Ll/x;`, node 695) carries an early 90×147 DEX answer that the native image-intrinsic re-measure legitimately refines to 236×147 (pin `d200915c`, matched on the M33 and M34 machines; the pristine e0f77c7d binary re-run this session: MATCH, the fixed binary: `94479665` DRIFT, the narrowed fix: MATCH again). Only the degenerate side is rejected; healthy native refinements pass. The A/B runs: run/m35/pristine_ab + run/m35/narrowcheck_cpu.

## 4. Verification (this tree, canonical clean build)

- **dooz face**: `f3a1bfa3ab9181ce` BYTE-IDENTICAL pre/post fix (the default form AND the canonical clean binary) — FACE-NEUTRAL.
- **The census repair**: 17/17 censuses at 1080×1920, ZERO 1×1 (pre-fix: 5 healthy + 12 collapsed).
- **ISE 0** (the M34 (F,T,T) fix holds), **aborts 51** (the normal flow-abort protocol, unchanged).
- **Gates**: battery-seq **103/103 PASS 0 FAIL**; the #757 law test **20/20**; check-source-parity **92/92**; full clean build rc=0 **416s** (M31 baseline 436s, M33 427s, M34 422s — no regression); anchors **3/7 MATCH-PIN** (cpustats `d200915c` / mancala `488a1463` / **dooz `f3a1bfa3`**) + 3/7 machine-class (anothermonitor `403c3e97` / slot `3dcfb5ed` / tripeaks `5811e7a4` — each byte-equal to the M34-machine faces) + 1/7 MISSING-APK (droidtop) — **identical verdict to M34**.

## 5. THE HONEST BOUNDARY — the board band is still NOT claimed (the next link, scoped)

The settled face is UNCHANGED — the zero-cell board is NOT fixed by this repair. The evidence now bounds the remaining chain precisely: the settled face is the last COMPLETE frame (F298-KEEP), which was rendered pre-halt with the view ALREADY healthy (1080×1920) — so the app's first degenerate containerSize read happens EARLIER than the post-halt collapse: the composition reads the view's live size at a moment when it is still 0×0 (the node's initial state — the first GEO trace line shows `setMeasuredDimension pre=(0,0 0x0)`), and the `remember(screenWidth)` boxSize from that read never re-evaluates (the insertAt census stays constant at 40 — the grid's subcompose never runs). **The scoped M36 probe: trace the containerSize producer** — the app-DEX path that feeds `LocalWindowInfo.containerSize` (the androidx WindowInfoTracker chain reading the view's live width/height) — determine exactly when it samples the size vs when the first healthy measure lands, and whether any composition-local update (the AndroidComposeView size-change observation, e.g. onSizeChanged / ViewTreeObserver) is missing from the runtime. The board band remains NOT claimed until cells materialize with visual evidence.

## 6. The new diagnostic law (durable, default-off)

`MINIANDROID_GEO_TRACE` ships in the tree (the 22-site instrumentation + the walker). Byte-inert by default (the default-form verification: zero lines, face-identical). The anchor matrix, battery and law tests all ran on the instrumented tree — zero drift.

## Publication record (M35 session, token verified as Sh-TB)
- Published to #573: https://github.com/Sh-TB/MiniAndroid-Compatibility-Runtime/issues/573#issuecomment-7827198069 (comment 7827198069, 2026-12-18T01:41:14Z)
- Readback verified: body sha256 byte-match; issue state open (by design — the board band is NOT claimed).
