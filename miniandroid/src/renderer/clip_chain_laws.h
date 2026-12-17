// clip_chain_laws.h — F-NEW-777 (issue #757, M32): the AOSP
// ViewGroup.clipChildren chain law the LIVE render path
// (runtime/execution_engine.cpp) must honour.
//
// Law source: the M28 #757 arm-level audit (published on the issue,
// 2026-12-12) found setClipChildren STORAGE live (s263 round-trip, AOSP
// default true) but ZERO clip_children readers in the ACTIVE draw walk —
// dead state, the same family as the F-NEW-822 finding (storing is not
// rendering). Re-derived by the Main Coder 2026-12-17 (M32) as the
// clip-chain law:
//
// AOSP ViewGroup.drawChild / FLAG_CLIP_CHILDREN law: a ViewGroup with
// clipChildren == true (the constructor default) clips every CHILD's
// drawing to the parent's own bounds; the clip ACCUMULATES down the
// subtree (the canvas clip intersects per ancestor, exactly like the
// alpha-product chain of F-NEW-776e). A clipChildren == false ancestor
// contributes NOTHING — its children may escape ITS bounds, but every
// higher ancestor with clipChildren == true still clips them (a
// clipChildren=false parent is an escape hatch one level deep, not a
// subtree-wide amnesty).
//
// THE EXPLICIT-INTENT GATE (the honest scope, M32): the chain activates
// ONLY for a parent whose app explicitly dispatched setClipChildren(true)
// (the sticky clip_children_set bit the shadow arm records). Default-on
// clipping was MEASURED to amputate real corpus content (the M32
// anchors_f777 probe, 2026-12-17: droidtop eb94a551... vs pin 51f4b2e1...
// — a 189px ListView carrying 8 materialized rows below its bounds)
// because the runtime's
// adapter-container measured heights are not yet AOSP-faithful. Apps
// that never call setClipChildren keep the pre-law face byte-identically
// (zero drift by construction); explicit false is the escape hatch.
// (The probe's dooz face d602648e... EQUALS the on-machine pristine
// binary's face — the f3a1bfa3 pin is env-stale (M30-env face), not a
// drift; verified by the M32 pristine_local A/B run.)
//
// The walk threads this as an INTERSECTED DEVICE-SPACE WINDOW on the
// RenderTask (the SEPARATE clip777_* carrier — the S130 scroll fields
// keep their pre-law culling-only role, so scroll apps are untouched by
// construction):
//   push time: explicit-true parent ⇒ intersect(window, parent_rect)
//   paint time: window active ⇒ SoftwareCanvas::set_clip(window) — every
//   canvas primitive of the node (bg colour fill, text, bitmaps, AND the
//   app's recorded ops replayed through the same canvas via the replay
//   clamp-baseline intersection) plus the f053 raw-pixel funnels
//   (shape/vector/layer fills) honour it.
//
//   clipChildren == true everywhere (the AOSP default) with children
//   inside their parents' bounds ⇒ the window CONTAINS every painted
//   pixel ⇒ the law is INERT, zero drift by construction (the F-NEW-776e
//   inertness shape).
//
// Kept header-inline so the chain math is unit-testable (m32).
#pragma once

#include <algorithm>

namespace miniandroid {
namespace renderer {

// The accumulated ancestor clip window. active == false means "no
// clipping ancestor yet" (the INT_MIN sentinel convention the RenderTask
// clip fields already use).
struct ClipWindow {
    bool active = false;
    int l = 0, t = 0, r = 0, b = 0;

    bool contains(int x, int y) const {
        return !active || (x >= l && x < r && y >= t && y < b);
    }
};

// Seed the window with the first clipping ancestor's device rect.
inline void clip_window_seed(ClipWindow& w, int l, int t, int r, int b) {
    w.active = true;
    w.l = l; w.t = t; w.r = r; w.b = b;
}

// The chain step for one ancestor with clip_children == true: intersect
// the accumulated window with the ancestor's device rect. An EMPTY
// intersection stays active with l >= r / t >= b — contains() then
// rejects every pixel (the fully-clipped subtree law: an empty window
// paints nothing, exactly like an empty AOSP canvas clip).
inline void clip_window_intersect(ClipWindow& w, int l, int t, int r, int b) {
    if (!w.active) {
        clip_window_seed(w, l, t, r, b);
        return;
    }
    w.l = std::max(w.l, l);
    w.t = std::max(w.t, t);
    w.r = std::min(w.r, r);
    w.b = std::min(w.b, b);
}

}  // namespace renderer
}  // namespace miniandroid
