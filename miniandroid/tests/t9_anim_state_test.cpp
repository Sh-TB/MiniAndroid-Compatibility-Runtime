// ────────────────────────────────────────────────────────────────────────────
// t9_anim_state_test.cpp — T9-B10 (TWOAPP-9 batch 1).
// Drives the PURE Animation-state law (src/dex/anim_state_law.h) through the
// set/get matrix the bridge law uses. The heap round-trip in the bridge is a
// mechanical field copy; this test pins the DECISION logic:
//   * defaults = AOSP Animation.java field init
//   * setter round-trips (setDuration 1000 → getDuration 1000, was hardcoded
//     300 — DEF-01)
//   * start/hasStarted/hasEnded transitions (DEF-02)
//   * computeDurationHint = duration + startOffset (DEF-03)
//   * cancel()/end() semantics per AOSP
// Build/run: `make test` battery (required-law class) or
//   $(CXX) -std=c++17 -Isrc tests/t9_anim_state_test.cpp -o /tmp/t9anim && /tmp/t9anim
// ────────────────────────────────────────────────────────────────────────────
#include "dex/anim_state_law.h"

#include <cstdint>
#include <cstdio>
#include <string>

static int g_pass = 0;
static int g_fail = 0;

#define LAW(cond, num, name)                                           \
    do {                                                               \
        if (cond) { ++g_pass; }                                        \
        else { ++g_fail;                                               \
            std::printf("  LAW %02d FAIL: %s\n", (num), (name)); }     \
    } while (0)

using miniandroid::dalvik::AnimStateLaw;
using miniandroid::dalvik::anim_state_apply;
using miniandroid::dalvik::anim_state_is_query_method;
using miniandroid::dalvik::anim_state_is_store_method;
using miniandroid::dalvik::anim_state_query;

static void apply(AnimStateLaw& s, const std::string& m,
                  int64_t l = 0, bool b = false,
                  bool has_l = false, bool has_b = false) {
    anim_state_apply(s, m, has_l, l, has_b, b);
}

int main() {
    // ── F-A: defaults (AOSP Animation.java field init) ──────────────────
    {
        AnimStateLaw s;
        int64_t i = 0; bool b = false;
        LAW(anim_state_query(s, "getDuration", i, b) && i == 300, 1,
            "default duration = 300 (AOSP mDuration)");
        LAW(anim_state_query(s, "getStartOffset", i, b) && i == 0, 2,
            "default startOffset = 0");
        LAW(anim_state_query(s, "getRepeatCount", i, b) && i == 0, 3,
            "default repeatCount = 0");
        LAW(anim_state_query(s, "getFillAfter", i, b) && !b, 4,
            "default fillAfter = false");
        LAW(anim_state_query(s, "getFillBefore", i, b) && !b, 5,
            "default fillBefore = false");
        LAW(anim_state_query(s, "hasStarted", i, b) && !b, 6,
            "default hasStarted = false");
        LAW(anim_state_query(s, "hasEnded", i, b) && !b, 7,
            "default hasEnded = false");
    }

    // ── F-B: setter round-trips (DEF-01 fix) ─────────────────────────────
    {
        AnimStateLaw s;
        int64_t i = 0; bool b = false;
        apply(s, "setDuration", 1000, false, true, false);
        LAW(anim_state_query(s, "getDuration", i, b) && i == 1000, 8,
            "setDuration(1000) round-trips (was hardcoded 300)");
        apply(s, "setStartOffset", 250, false, true, false);
        LAW(anim_state_query(s, "getStartOffset", i, b) && i == 250, 9,
            "setStartOffset round-trips");
        apply(s, "setRepeatCount", -1, false, true, false);
        LAW(anim_state_query(s, "getRepeatCount", i, b) && i == -1, 10,
            "setRepeatCount(INFINITE) round-trips");
        apply(s, "setFillAfter", 0, true, false, true);
        LAW(anim_state_query(s, "getFillAfter", i, b) && b, 11,
            "setFillAfter(true) round-trips (#753 prerequisite)");
        apply(s, "setFillBefore", 0, true, false, true);
        LAW(anim_state_query(s, "getFillBefore", i, b) && b, 12,
            "setFillBefore(true) round-trips");
        // non-mutating setter must not touch state
        apply(s, "setDuration", 0, false, false, false);
        LAW(anim_state_query(s, "getDuration", i, b) && i == 1000, 13,
            "missing arg = no state change");
    }

    // ── F-C: computeDurationHint = duration + startOffset (DEF-03) ──────
    {
        AnimStateLaw s;
        int64_t i = 0; bool b = false;
        apply(s, "setDuration", 1200, false, true, false);
        apply(s, "setStartOffset", 300, false, true, false);
        LAW(anim_state_query(s, "computeDurationHint", i, b) && i == 1500,
            14, "computeDurationHint = duration + startOffset");
    }

    // ── F-D: lifecycle transitions (DEF-02 fix) ──────────────────────────
    {
        AnimStateLaw s;
        int64_t i = 0; bool b = false;
        apply(s, "start");
        LAW(anim_state_query(s, "hasStarted", i, b) && b, 15,
            "start() → hasStarted true");
        LAW(anim_state_query(s, "hasEnded", i, b) && !b, 16,
            "start() → hasEnded false");
        apply(s, "cancel");
        LAW(anim_state_query(s, "hasEnded", i, b) && b, 17,
            "cancel() → hasEnded true");
        LAW(anim_state_query(s, "hasStarted", i, b) && !b, 18,
            "cancel() → hasStarted false");
        AnimStateLaw s2;
        apply(s2, "start");
        apply(s2, "end");
        LAW(anim_state_query(s2, "hasEnded", i, b) && b, 19,
            "end() → hasEnded true");
        apply(s2, "start");
        LAW(anim_state_query(s2, "hasEnded", i, b) && !b, 20,
            "restart after end() → hasEnded false (AOSP start resets)");
    }

    // ── F-E: method classification (bridge fall-through correctness) ────
    {
        LAW(anim_state_is_store_method("setDuration"), 21,
            "setDuration classified as store method");
        LAW(anim_state_is_store_method("start"), 22,
            "start classified as store method");
        LAW(!anim_state_is_store_method("setInterpolator"), 23,
            "setInterpolator stays a no-op (not a store method)");
        LAW(anim_state_is_query_method("getDuration"), 24,
            "getDuration classified as query");
        LAW(anim_state_is_query_method("hasEnded"), 25,
            "hasEnded classified as query");
        LAW(!anim_state_is_query_method("setDuration"), 26,
            "setter not classified as query");
        LAW(!anim_state_is_query_method("getTransformation"), 27,
            "getTransformation stays outside the state law");
    }

    // ── F-F: field-name mapping stability (bridge heap contract) ────────
    {
        using miniandroid::dalvik::anim_state_field;
        LAW(std::string(anim_state_field("duration")) ==
                "__anim_duration_ms__", 28,
            "duration field name stable");
        LAW(std::string(anim_state_field("fill_after")) ==
                "__anim_fill_after__", 29,
            "fill_after field name stable");
        LAW(std::string(anim_state_field("ended")) ==
                "__anim_ended__", 30,
            "ended field name stable");
    }

    std::printf("t9_anim_state_test: %d/%d PASS\n", g_pass,
                g_pass + g_fail);
    return g_fail == 0 ? 0 : 1;
}
