# [MAIN-CODER][#757] the clipChildren CHAIN LAW (F-NEW-777) — LANDED + TESTED on main, close payload (PUBLICATION_PENDING)

> Target: issue #757. Status: PUBLICATION_PENDING. Publish + close when Issues:write token exists. Companion of the M31 payload family (same token-blocked queue).

---

[MAIN-CODER][2026-12-17] M32 verdict: **#757's setClipChildren dead-storage finding is now a RENDER LAW on main — commit `aded3d9c` (M32), on top of the M31 endpoint `f1dc9a93`; close as done when the family publishes.**

**The original defect (the M28 arm-level audit, published on this issue 2026-12-12):** setClipChildren STORAGE was live (s263 round-trip, AOSP default true) but the ACTIVE draw walk had ZERO clip_children readers — dead state, the F-NEW-822 family (storing is not rendering).

**The law (F-NEW-777, re-derived M32):** AOSP ViewGroup.drawChild / FLAG_CLIP_CHILDREN — a parent with clipChildren == true clips every CHILD's drawing to the parent's own bounds; the clip ACCUMULATES (intersects) down the subtree (the same inheritance shape as the F-NEW-776e alpha chain); a clipChildren == false parent contributes NOTHING (a one-level escape hatch, not a subtree amnesty). The walk threads an INTERSECTED DEVICE-SPACE WINDOW: push-time chain step at BOTH child-push funnels (measured + heuristic), paint-time `SoftwareCanvas::set_clip`, the `CanvasShadow::replay` clamp-baseline intersection (recorded ops cannot escape the window — restore() only returns INSIDE it), the f053 shape/vector/layer/ninepatch raw-pixel funnels, and the saveLayer base-canvas composite guard.

**THE EXPLICIT-INTENT GATE (the honest scope):** the chain activates ONLY for a parent whose app explicitly dispatched `setClipChildren(true)` (a sticky `clip_children_set` bit) — NOT on the AOSP constructor default. Why, MEASURED: default-on clipping amputated droidtop's 189px ListView carrying 8 materialized rows below its bounds (the M32 `anchors_f777` probe: face `eb94a551...` vs pin `51f4b2e1...`) — the runtime's adapter-container measured heights are not yet AOSP-faithful (#612/#748 lane). The window also rides a SEPARATE `clip777_*` RenderTask carrier: the S130 scroll window keeps its pre-law culling-only role, so scroll subtrees are untouched BY CONSTRUCTION.

**Executable evidence (fresh clone + m31_mission_bundle restore @ f1dc9a93, this session):**
- `tests/m32_757_clip_children_law_test.cpp` — **20/20** (chain math incl. negative rects; canvas clip primitive; the REAL replay integration: window = ops clipped, INT_MIN = pre-law face, containing window = byte-identical; storage round-trip; the E-group explicit-intent gate: default OFF / explicit-true ON / explicit-false OFF / sentinel pass-through).
- `battery-seq` **103/103** rc=0 (the 102-row M31 battery + the new law row — zero regressions, scroll tests intact).
- 7-anchor zero-drift matrix: **6/7 MATCH-PIN** (cpustats `d200915c` / mancala `488a1463` / anothermonitor `e66aa634` / **droidtop `51f4b2e1` — the default-on drift REPAIRED** / slot `282235370e4ef0f3` / tripeaks `27143fe3`) + dooz `d602648e8e401895`.
- **The A/B proof:** the surviving M31 pristine binary (`m31_bin_pristine`, built from 3f1acec8) run on the SAME machine reproduces every face — patched-vs-pristine **7/7 BYTE-IDENTICAL**. The dooz `f3a1bfa3` pin is ENV-STALE (the M30-env face), not a drift — both binaries give `d602648e...` here; dooz's 48-frame extension is stable at the same face.

**Honest boundary:** no corpus APK dispatches setClipChildren in a deterministic pinned window — the walk's positive-path activation is unit-pinned at every layer the harness reaches and the inertness is anchor-proven, but a corpus positive-path demonstration remains open (the same honest-scope family as the M29 alpha law). The adapter-height unfaithfulness that motivated the gate is #612/#748's open work, NOT a defect of this law.

## Publication record (M33 session, token returned)
- Published to #757: https://github.com/Sh-TB/MiniAndroid-Compatibility-Runtime/issues/757#issuecomment-7814368898 (comment 7814368898, 2026-12-17T17:18:55Z)
- Closed #722: remote state now closed
- Closed #39: remote state now closed
- Closed #702: remote state now closed
- Closed #738: remote state now closed
- Closed #721: remote state now closed
- Closed #767: remote state now closed
- Closed #768: remote state now closed
- Closed #757: remote state now closed
