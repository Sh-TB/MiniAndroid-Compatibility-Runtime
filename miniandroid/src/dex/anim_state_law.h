// ────────────────────────────────────────────────────────────────────────────
// anim_state_law.h — T9-M01 (TWOAPP-9): android.view.animation.Animation
// per-object state law as a PURE function set (testable without a heap).
//
// AOSP Animation.java contract (API 25 field defaults):
//   mDuration=300, mStartOffset=0, mRepeatCount=0, mFillAfter=false,
//   mFillBefore=false, mStarted=false, mEnded=false, mCanceled=false.
//   start(): mStarted=true, mEnded=false, mCanceled=false.
//   cancel()/end(): mEnded=true, mStarted=false (cancel also mCanceled=true).
//   computeDurationHint(): mDuration + mStartOffset.
// The bridge law persists these onto the animation object's heap fields
// (__anim_*__ names) and reads them back through the same struct, so the
// pure logic here is the single source of truth for both directions.
// ────────────────────────────────────────────────────────────────────────────
#pragma once
#include <cstdint>
#include <string>

namespace miniandroid {
namespace dalvik {

struct AnimStateLaw {
    int64_t duration = 300;        // __anim_duration_ms__
    int64_t start_offset = 0;      // __anim_start_offset_ms__
    int64_t repeat_count = 0;      // __anim_repeat_count__
    bool fill_after = false;       // __anim_fill_after__
    bool fill_before = false;      // __anim_fill_before__
    bool started = false;          // __anim_started__
    bool ended = false;            // __anim_ended__
    bool canceled = false;         // __anim_canceled__
};

// Heap field name for each state slot (single mapping used by bridge + tests).
inline const char* anim_state_field(const char* slot) {
    if (std::string(slot) == "duration") return "__anim_duration_ms__";
    if (std::string(slot) == "start_offset") return "__anim_start_offset_ms__";
    if (std::string(slot) == "repeat_count") return "__anim_repeat_count__";
    if (std::string(slot) == "fill_after") return "__anim_fill_after__";
    if (std::string(slot) == "fill_before") return "__anim_fill_before__";
    if (std::string(slot) == "started") return "__anim_started__";
    if (std::string(slot) == "ended") return "__anim_ended__";
    return "__anim_canceled__";
}

// Returns true if `method` is a state-mutating setter that this law owns
// (the caller must NOT fall through to the generic no-op arm for these).
// has_lval/has_bval describe which argument was present.
inline bool anim_state_is_store_method(const std::string& method) {
    return method == "setDuration" || method == "setStartOffset" ||
           method == "setRepeatCount" || method == "setFillAfter" ||
           method == "setFillBefore" || method == "start" ||
           method == "cancel" || method == "end";
}

inline bool anim_state_uses_long_arg(const std::string& method) {
    return method == "setDuration" || method == "setStartOffset" ||
           method == "setRepeatCount";
}

inline bool anim_state_uses_bool_arg(const std::string& method) {
    return method == "setFillAfter" || method == "setFillBefore";
}

// Apply a setter. lval/bval are the (already type-normalized) arguments.
inline void anim_state_apply(AnimStateLaw& s, const std::string& method,
                             bool has_lval, int64_t lval,
                             bool has_bval, bool bval) {
    if (method == "setDuration" && has_lval) s.duration = lval;
    else if (method == "setStartOffset" && has_lval) s.start_offset = lval;
    else if (method == "setRepeatCount" && has_lval) s.repeat_count = lval;
    else if (method == "setFillAfter" && has_bval) s.fill_after = bval;
    else if (method == "setFillBefore" && has_bval) s.fill_before = bval;
    else if (method == "start") { s.started = true; s.ended = false;
                                  s.canceled = false; }
    else if (method == "cancel") { s.canceled = true; s.ended = true;
                                   s.started = false; }
    else if (method == "end") { s.ended = true; s.started = false; }
}

// Returns true if `method` is a getter this law owns; fills `out_*`.
inline bool anim_state_is_query_method(const std::string& method) {
    return method == "getDuration" || method == "getStartOffset" ||
           method == "getRepeatCount" || method == "getFillAfter" ||
           method == "getFillBefore" || method == "hasStarted" ||
           method == "hasEnded" || method == "computeDurationHint";
}

inline bool anim_state_query(const AnimStateLaw& s,
                             const std::string& method,
                             int64_t& out_i64, bool& out_b) {
    if (method == "getDuration") { out_i64 = s.duration; return true; }
    if (method == "getStartOffset") { out_i64 = s.start_offset; return true; }
    if (method == "getRepeatCount") { out_i64 = s.repeat_count; return true; }
    if (method == "computeDurationHint") {
        out_i64 = s.duration + s.start_offset; return true;
    }
    if (method == "getFillAfter") { out_b = s.fill_after; return true; }
    if (method == "getFillBefore") { out_b = s.fill_before; return true; }
    if (method == "hasStarted") { out_b = s.started; return true; }
    if (method == "hasEnded") { out_b = s.ended; return true; }
    return false;
}

}  // namespace dalvik
}  // namespace miniandroid
