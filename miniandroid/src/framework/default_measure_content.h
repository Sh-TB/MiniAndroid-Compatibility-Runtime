// SPDX-License-Identifier: MIT
// MiniAndroid Compatibility Runtime
//
// F-NEW-880 (S42, #599) — the default-measure CONTENT law.
// M69 semantic validation: the law is CLASS-SPECIFIC (the AOSP contract),
// not universal. A node without a DEX onMeasure override answers AT_MOST
// with min(specSize, CONTENT) ONLY when it belongs to a content-measure
// family (text carrier / image family / progress family / container) —
// a bare framework View or a custom View WITHOUT an onMeasure override
// keeps the AOSP base View.onMeasure contract (View.getDefaultSize:
// AT_MOST/EXACTLY -> specSize, UNSPECIFIED -> suggested minimum).
//
// ROOT (the #599 last-good-measure family, CPU Stats): the default-measure
// BOUND-TAKING arm — the appcompat nav button (Ll/x; -> AppCompatImageButton
// -> ImageView, wrap_content; the S38 F-NEW-874 intrinsic inert until its
// bitmap exists) answered 1080x147 under AT_MOST|1080, and the appcompat
// Toolbar's DEX onMeasure derived the title spec EXACTLY(<=0) from the
// inflated nav width — the title never rendered in the settled 16-frame
// face. The ImageView family is content-based in AOSP
// (ImageView.onMeasure -> resolveAdjustedSize), so the content law is the
// CORRECT contract for that family; the M68 first cut applied it to every
// node at the default arm and over-generalized (a plain View with
// wrap_content answers the SPEC SIZE on real Android, not ~0).
//
// THE LAW (AOSP, per family) at the default-measure arm:
//   content families (text carriers, ImageView/TextView/ProgressBar
//   chains, containers with children):
//     AT_MOST  -> min(specSize, CONTENT)
//     EXACTLY  -> specSize; UNSPECIFIED -> suggested minimum
//   base View families (bare View, SurfaceView, a custom View without
//   an onMeasure override, no text/hint/children):
//     AT_MOST/EXACTLY -> specSize (View.getDefaultSize)
//     UNSPECIFIED     -> suggested minimum
//   CONTENT on one axis =
//     max(text extent [TextShaper at the node's own text size],
//         children term, ) + padding, then max against the suggested
//     minimum (F-NEW-448 min_width/min_height — the AOSP
//     getSuggestedMinimum* floor; the drawable-background minimum is a
//     documented unmodeled residual — shape/selector backgrounds carry
//     intrinsic 0).
//   Children term:
//     LinearLayout family -> orientation-aware (vertical: width=max,
//       height=sum; horizontal: width=sum, height=max — AOSP
//       LinearLayout measureVertical/measureHorizontal);
//     every other container family -> the FrameLayout model (max on
//       both axes — AOSP FrameLayout.onMeasure).
//   GONE children (visibility 8) never contribute (AOSP measure skips
//   them); INVISIBLE children DO (they occupy layout space on AOSP).
//   ROOT-064 Space and the F-NEW-874 intrinsic keep their earlier,
//   more-specific laws and their priority BEFORE this law.
//
// Five dispatch sites consume this (every default-measure dispatch):
//   1. dalvik_engine.cpp                              monolith source mirror
//   2. dalvik_engine.cpp  (S109 recursive child)      monolith source mirror
//   3. dalvik_bridge_domain_ui_graphics.cpp  direct default law    LIVE
//   4. dalvik_bridge_domain_ui_graphics.cpp  S109 recursive child  LIVE
//   5. android_shadows.cpp  the ViewShadow "measure" shadow arm    LIVE
// Sites 3-5 are the live dispatch under the default DALVIK_SPLIT=1
// build. Sites 1-2 are the DORMANT monolith mirror (dalvik_engine.cpp
// — DALVIK_SPLIT=0 is known-broken since S22; per the #770 governance
// decision of 2026-12-12 it is a SOURCE MIRROR ONLY: laws are mirrored
// into it at source level, but no gate, CI or release path may cite
// the monolith build). The layout_inflater F8 arm is NOT a consumer of
// this law: it serves the window's XML measure pass for contentless
// custom views where AOSP View.getDefaultSize answers the spec size
// (the org.billthefarmer.scope evidence) and keeps its own
// getDefaultSize contract.
//
// The text-size fallback (28f) is the RENDERER's own default
// (view_renderer.cpp text arm) so the measured extent matches the
// painted ink when the app never called setTextSize — the
// measured-geometry == painted-pixels single-source-of-truth law.

#ifndef MINIANDROID_FRAMEWORK_DEFAULT_MEASURE_CONTENT_H
#define MINIANDROID_FRAMEWORK_DEFAULT_MEASURE_CONTENT_H

#include "shadow_view_types.h"      // ViewNode (the narrow types header)
#include "../fonts/text_shaper.h"   // TextShaper / layout_text (the SAME
                                    // shaper the draw path uses)

#include <algorithm>
#include <cmath>
#include <string>

namespace miniandroid {
namespace framework {

// The node's TEXT extent on one axis (the desired, unwrapped extent —
// max_width_px = 0 keeps layout_text from wrapping). 0 when the node
// carries no text/hint. Text and hint follow the measure_node leaf law
// (text wins; hint is the fallback content source).
inline int default_measure_text_extent(const ViewNode* n, bool width_axis) {
    if (!n) return 0;
    const std::string& t = !n->text.empty() ? n->text : n->hint;
    if (t.empty()) return 0;
    const float ts = n->text_size_px > 0.f ? n->text_size_px : 28.f;
    int face_idx = fonts::FACE_SYSTEM;
    if (!n->font_family.empty())
        face_idx = fonts::TextShaper::instance().resolve_family(
            n->font_family, n->text_bold);
    const fonts::TextLayout lay =
        fonts::layout_text(t, ts, n->text_bold, 0.f, 0, face_idx);
    const float ext = width_axis ? lay.max_line_width : lay.block_height();
    return ext > 0.f ? (int)std::ceil(ext) : 0;
}

// Does the F-NEW-880 content law apply to this node at all? The two
// family flags are computed by the CALLER because the class-chain
// source differs per site: the engine bridge sites walk the DEX
// superclass chain (is_image_view_class / is_text_view_class /
// is_view_group_class — authoritative for app classes); the shadow
// layer consults the factual AOSP framework table
// (framework_is_subclass — view_ancestry.h). The state gates (text /
// hint / non-GONE children) are chain-free and identical everywhere:
// a node whose paint path draws text or children must measure to
// cover that ink (measured-geometry == painted-ink).
template <typename NodeFinder>
inline bool default_measure_content_applies(
    const ViewNode* n, NodeFinder&& child_node, bool content_leaf_family,
    bool container_family) {
    if (!n) return false;
    if (!n->text.empty() || !n->hint.empty()) return true;
    for (uint32_t cid : n->children) {
        const ViewNode* c = child_node(cid);
        if (!c) continue;
        if (c->visibility != 8) return true;  // non-GONE child present
    }
    // AOSP content families measure CONTENT even pre-content: an
    // ImageView without a drawable answers max(suggestedMin, ~0)
    // (resolveAdjustedSize), a TextView with empty text answers ~0 —
    // never the base getDefaultSize spec size.
    if (content_leaf_family || container_family) return true;
    return false;
}

// The full S42 content term on one axis:
//   max(text extent, children term) + padding, then max against the
//   suggested minimum. `linear_layout_family` drives the
//   orientation-aware children aggregation (AOSP LinearLayout
//   measureVertical/measureHorizontal); every other container uses the
//   FrameLayout max model. `child_node` resolves a child id to its
//   ViewNode (the caller owns the ViewShadow lookup — keeps this
// header free of the dispatch surface). GONE children (visibility 8)
// never contribute (AOSP measure skips them); INVISIBLE children DO
// (they occupy layout space on AOSP).
template <typename NodeFinder>
inline int default_measure_content(const ViewNode* n, bool width_axis,
                                   NodeFinder&& child_node,
                                   bool linear_layout_family) {
    if (!n) return 0;
    int content = default_measure_text_extent(n, width_axis);
    // EXP-095 orientation: 0=HORIZONTAL, 1=VERTICAL; -1 unset -> the
    // AOSP LinearLayout default is HORIZONTAL.
    const bool vertical =
        linear_layout_family && (n->orientation == 1);
    const bool along_axis =
        (width_axis && !vertical) || (!width_axis && vertical);
    int agg = 0;
    for (uint32_t cid : n->children) {
        const ViewNode* c = child_node(cid);
        if (!c || c->visibility == 8) continue;
        const int m = width_axis ? c->measured_width : c->measured_height;
        if (linear_layout_family) {
            agg = along_axis ? (agg + m) : std::max(agg, m);
        } else {
            agg = std::max(agg, m);
        }
    }
    if (agg > content) content = agg;
    content += width_axis ? (n->padding_left + n->padding_right)
                          : (n->padding_top + n->padding_bottom);
    // F-NEW-448: the AOSP getSuggestedMinimum* floor (max against
    // mMinWidth/mMinHeight; the drawable-background minimum is the
    // documented unmodeled residual).
    const int minf = width_axis ? n->min_width : n->min_height;
    if (minf > content) content = minf;
    return content;
}

}  // namespace framework
}  // namespace miniandroid

#endif  // MINIANDROID_FRAMEWORK_DEFAULT_MEASURE_CONTENT_H
