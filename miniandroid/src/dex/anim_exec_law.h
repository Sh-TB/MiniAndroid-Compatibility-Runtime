// ────────────────────────────────────────────────────────────────────────────
// anim_exec_law.h — F7/F-NEW-757 (S12 recovery, self-implemented): the VIEW
// tween-animation EXECUTION state law, pure and testable.
//
// Reconciles the TWOAPP-9 finding (no view-animation layer existed on the
// local base) with the published #756 design: Animation subclass ctor
// params (RotateAnimation 0→90 etc.) + ViewNode attach state +
// startAnimation/clearAnimation + frame-by-frame linear interpolation +
// fillAfter final-transform hold. The BRIDGE stores/reads these fields on
// the ViewNode (android_shadows) and the Animation object (anim_state_law.h
// owns the Animation-object side); THIS header owns the pure math:
//
//   * attach: view node gets __anim__ = animation object id at
//     View.startAnimation; clearAnimation detaches (AOSP
//     View.setAnimation/startAnimation/clearAnimation).
//   * tick(elapsed): progress = clamp(elapsed / duration, 0, 1) where
//     duration = the Animation-object duration (anim_state_law.h stored
//     value, AOSP default 300). No startOffset phase modeling beyond the
//     delay (AOSP applies offset before the first frame — folded here).
//   * interpolation: linear between the ctor endpoints (AOSP
//     LinearInterpolator default for RotateAnimation when none set).
//   * fillAfter: when elapsed >= duration AND fill_after → the transform
//     HOLDS the end value; when elapsed >= duration AND !fill_after → the
//     view returns to the untransformed state (AOSP getTransformation +
//     fill convention). fillBefore=false always for started animations.
// ────────────────────────────────────────────────────────────────────────────
#pragma once
#include <cstdint>

namespace miniandroid {
namespace dalvik {

// One attached view-animation instance (stored on the ViewNode).
struct ViewAnimState {
    uint32_t animation_oid = 0;  // the Animation object on the heap
    uint64_t start_ms = 0;       // the deterministic tick when start() ran
    int64_t duration_ms = 300;   // mirrored from the Animation object
    int64_t start_offset_ms = 0;
    bool fill_after = false;
    // RotateAnimation ctor params (the probe's law; other transform types
    // land with their own params next — the state machine is shared).
    float rotate_from_deg = 0.0f;
    float rotate_to_deg = 0.0f;
    float pivot_x_rel = 0.5f;  // RELATIVE_TO_SELF fractions
    float pivot_y_rel = 0.5f;
};

enum class AnimPhase { BEFORE_OFFSET, RUNNING, ENDED_FILL, ENDED_NOFILL };

inline AnimPhase anim_exec_phase(const ViewAnimState& s, uint64_t now_ms) {
    if (now_ms < s.start_ms + static_cast<uint64_t>(s.start_offset_ms))
        return AnimPhase::BEFORE_OFFSET;
    const uint64_t local = now_ms - s.start_ms -
                           static_cast<uint64_t>(s.start_offset_ms);
    if (local < static_cast<uint64_t>(s.duration_ms))
        return AnimPhase::RUNNING;
    return s.fill_after ? AnimPhase::ENDED_FILL : AnimPhase::ENDED_NOFILL;
}

// The rotation the renderer must apply at tick `now_ms` (linear).
// Returns false when the view must render UNTRANSFORMED (before offset
// start, or ENDED_NOFILL) — the caller then skips the transform.
inline bool anim_exec_rotation(const ViewAnimState& s, uint64_t now_ms,
                               float& out_deg) {
    const AnimPhase ph = anim_exec_phase(s, now_ms);
    if (ph == AnimPhase::BEFORE_OFFSET) return false;
    if (ph == AnimPhase::ENDED_NOFILL) return false;
    if (ph == AnimPhase::ENDED_FILL) { out_deg = s.rotate_to_deg; return true; }
    const uint64_t local = now_ms - s.start_ms -
                           static_cast<uint64_t>(s.start_offset_ms);
    const double t = s.duration_ms > 0
                         ? static_cast<double>(local) /
                               static_cast<double>(s.duration_ms)
                         : 1.0;
    out_deg = static_cast<float>(static_cast<double>(s.rotate_from_deg) +
                                 t * (static_cast<double>(s.rotate_to_deg) -
                                      static_cast<double>(s.rotate_from_deg)));
    return true;
}

}  // namespace dalvik
}  // namespace miniandroid
