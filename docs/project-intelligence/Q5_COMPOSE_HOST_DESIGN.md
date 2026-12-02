# Q5 DESIGN — Compose host materialization (the top UI frontier)

Status: DESIGN (not implemented). Inputs: T280 CIP-1 probe evidence, #712
R-NEW-344 restricted census, T279-C2 frontier classifications.

## The gap (evidence-backed)

Compose UIs (pfdicer, pfludo partial, itsfrz, dooz) render through
AndroidComposeView (`Lt4;` on dooz). The runtime materializes the HOST view
in the ViewShadow tree, but the compose content lives in the compose slot
table — NOT in ViewShadow nodes. Measured faces:

- pfdicer: MainActivity content FrameLayout kids=0 → the 2nd tap hits
  DrawerLayout with consumed=true (T280 CIP-1).
- itsfrz: NavHostFragment attach-order NPE unwinds the fragment drain
  BEFORE onCreateView → FragmentContainerView kids=0 (T279-C2).
- #712 census: the bridged compose-adjacent methods reduce to
  `.hashCode`/`.equals` on ProvidableCompositionLocal — no node surface.

## Design: slot-table → ViewShadow surrogate bridge (option C)

Model ENOUGH of the compose runtime to materialize ViewShadow surrogates
for emitted widgets, keeping the app's own DEX code as the driver:

1. **Composition scope entry**: AndroidComposeView's measure/draw law
   invokes the app's content lambda (already DEX code) under a synthetic
   Composer context. The Composer shadow records emit calls:
   `startNode/emit(node)/setValue` per slot key.
2. **Widget surrogates**: map emitted compose widget types onto the
   existing ViewShadow classes — Text→TextView, Button→Button,
   Image→ImageView, Surface→View, Spacer→View, Column/Row→LinearLayout
   (vertical/horizontal), Box→FrameLayout. Unknown emits create a plain
   View surrogate recorded LOUDLY (the S236 honest-face law).
3. **Hit-test/tap**: surrogates join the ViewShadow tree under the host
   node — the EXISTING dispatchTouchEvent/tap pipeline works unchanged
   (this is why option C beats intercepting compose internals: zero new
   input code).
4. **Recomposition**: slot diffs (keyed setValue) patch the surrogate
   fields (text, color, enabled) — no full re-inflate.
5. **Non-goals (recorded)**: real composition eviction groups, live
   literal movement — the surrogate answers geometry/interaction, not
   pixel-fidelity compose semantics.

## Why NOT the alternatives

- Option A (intercept androidx compose internals): R8-stripped names
  (a4/o, j1/J.b) churn per app version — unmaintainable.
- Option B (window-content enumeration): compose content is NOT views —
  nothing to enumerate (T280 proved kids=0).
- Option D (per-app hardcode): violates the shared-infrastructure law.

## First concrete step (when picked up)

The `Modifier.clickable` face: pfdicer's "Play with own dice" is a
clickable Box — one surrogate + one tap proves the whole bridge end-to-end
(binary-gated A/B: before = DrawerLayout consumed=true, after = the tap
reaches the surrogate + the DEX onClick runs).
