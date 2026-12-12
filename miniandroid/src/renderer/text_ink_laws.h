// text_ink_laws.h — F-NEW-822 (issue #757): the AOSP TextView ink laws that
// the LIVE render path (runtime/execution_engine.cpp) must honour.
//
// Law source: issue #757 comment 7527474789 (the F-NEW-822 finding — three
// stored setter fields never reached the pixels; re-derived by the Main
// Coder 2026-12-12 because the lane's local commit 6fbcabb0 was never
// published. Attribution preserved; the law below follows the published
// spec exactly).
//
// AOSP setTextAlignment ink law (TextView.setTextAlignment ->
// mAlignmentCentered / Layout alignment resolution): text alignment
// resolves to the paragraph alignment which OVERRIDES horizontal gravity
// for the glyph run:
//   TEXT_ALIGNMENT_CENTER (4)        -> centre
//   TEXT_ALIGNMENT_TEXT_END (3)       -> right
//   TEXT_ALIGNMENT_VIEW_END (6)       -> right
//   TEXT_ALIGNMENT_TEXT_START (2)     -> left
//   TEXT_ALIGNMENT_VIEW_START (5)     -> left
//   TEXT_ALIGNMENT_INHERIT (0) / GRAVITY (1) / unset (-1) -> gravity in
//   charge (that is what "no opinion" means in AOSP).
//
// Returns the gravity-h code (0=left, 1=center, 5=right) the draw loop
// must use. Kept header-inline so the law is unit-testable (s264).
#pragma once

namespace miniandroid {
namespace renderer {

inline int resolve_paragraph_alignment(int text_alignment, int gravity_h) {
    switch (text_alignment) {
        case 4: return 1;   // CENTER -> centre
        case 3:             // TEXT_END -> right
        case 6: return 5;   // VIEW_END -> right
        case 2:             // TEXT_START -> left
        case 5: return 0;   // VIEW_START -> left
        default: return gravity_h;  // INHERIT/GRAVITY/unset: gravity decides
    }
}

}  // namespace renderer
}  // namespace miniandroid
