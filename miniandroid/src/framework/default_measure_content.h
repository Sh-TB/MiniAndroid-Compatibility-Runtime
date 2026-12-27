// SPDX-License-Identifier: MIT
// MiniAndroid Compatibility Runtime
//
// F-NEW-880 (S42, #599) — the default-measure CONTENT law.
//
// ROOT (the #599 last-good-measure family, CPU Stats): the default-measure
// BOUND-TAKING arm — a node without a DEX onMeasure override answered
// AT_MOST with the SPEC SIZE. The CPU Stats nav button (Ll/x;
// wrap_content; the S38 F-NEW-874 intrinsic law inert until its bitmap
// exists) answered 1080x147 under AT_MOST|1080, and the appcompat
// Toolbar's DEX onMeasure derived the title spec EXACTLY(<=0) from the
// inflated nav width — the title measured 0x127 and stayed invisible
// until the icon gather (the pre-gather window defect).
//
// THE LAW (AOSP View.onMeasure -> resolveSize): AT_MOST answers
//     min(specSize, CONTENT)
// where content = max(text extent [TextShaper at the node's own text
// size], direct children's measured max) + padding. EXACTLY /
// UNSPECIFIED / ROOT-064 Space / F-NEW-874 intrinsic are UNCHANGED
// (each keeps its earlier, more-specific law).
//
// Five dispatch sites consume this (every default-measure dispatch):
//   1. dalvik_engine.cpp            bridge_to_api direct default law
//   2. dalvik_engine.cpp            the S109 recursive child default
//   3. dalvik_bridge_domain_ui_graphics.cpp  direct default law
//   4. dalvik_bridge_domain_ui_graphics.cpp  the S109 recursive child
//   5. layout_inflater.cpp          the shadow-layer default (F8 block)
// Sites 1-4 call the helpers below; site 5 supersedes its own
// bound-taking arm (its leaf branch already computes the text content
// through the same fonts::layout_text call).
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

// The full S42 content term on one axis:
//   max(text extent, direct children's measured max) + padding.
// `child_node` resolves a child id to its ViewNode (the caller owns the
// ViewShadow lookup — keeps this header free of the dispatch surface).
// GONE children (visibility 8) never contribute (AOSP measure skips
// them); INVISIBLE children DO (they occupy layout space on AOSP).
template <typename NodeFinder>
inline int default_measure_content(const ViewNode* n, bool width_axis,
                                   NodeFinder&& child_node) {
    if (!n) return 0;
    int content = default_measure_text_extent(n, width_axis);
    for (uint32_t cid : n->children) {
        const ViewNode* c = child_node(cid);
        if (!c || c->visibility == 8) continue;
        const int m = width_axis ? c->measured_width : c->measured_height;
        if (m > content) content = m;
    }
    content += width_axis ? (n->padding_left + n->padding_right)
                          : (n->padding_top + n->padding_bottom);
    return content;
}

}  // namespace framework
}  // namespace miniandroid

#endif  // MINIANDROID_FRAMEWORK_DEFAULT_MEASURE_CONTENT_H
