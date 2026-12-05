// ────────────────────────────────────────────────────────────────────────────
// t9_anim_exec_test.cpp — F7/F-NEW-757 (S12 recovery, self-implemented).
// Drives the PURE view-animation execution law (src/dex/anim_exec_law.h)
// through the #756 probe contract:
//   * fillAfter=true holds the final transform (90°)
//   * fillAfter=false returns to the original (untransformed) state
//   * intermediate interpolation is correct (the issue's receipts:
//     6.3°/33.3°/60.3°/87.3° across a 0→90 @1000ms run)
//   * startOffset delays the first frame (BEFORE_OFFSET renders untransformed)
//   * the phases and clamping follow AOSP getTransformation semantics
// ────────────────────────────────────────────────────────────────────────────
#include "dex/anim_exec_law.h"

#include <cstdint>
#include <cstdio>

static int g_pass = 0;
static int g_fail = 0;

#define LAW(cond, num, name)                                           \
    do {                                                               \
        if (cond) { ++g_pass; }                                        \
        else { ++g_fail;                                               \
            std::printf("  LAW %02d FAIL: %s\n", (num), (name)); }     \
    } while (0)

using namespace miniandroid::dalvik;

static ViewAnimState probe(bool fill_after) {
    ViewAnimState s;
    s.animation_oid = 7;
    s.start_ms = 0;
    s.duration_ms = 1000;
    s.rotate_from_deg = 0.0f;
    s.rotate_to_deg = 90.0f;
    s.fill_after = fill_after;
    return s;
}

int main() {
    // ── F-A: fillAfter=true holds the end transform ──────────────────────
    {
        ViewAnimState s = probe(true);
        float d = -1;
        LAW(anim_exec_phase(s, 500) == AnimPhase::RUNNING, 1,
            "mid-animation phase = RUNNING");
        LAW(anim_exec_rotation(s, 500, d) && d > 44.0f && d < 46.0f, 2,
            "t=0.5 interpolates to ~45°");
        LAW(anim_exec_phase(s, 1000) == AnimPhase::ENDED_FILL, 3,
            "elapsed==duration with fill → ENDED_FILL");
        LAW(anim_exec_rotation(s, 2000, d) && d == 90.0f, 4,
            "fillAfter=true HOLDS the final 90° (was the #753 defect)");
        LAW(anim_exec_phase(s, 5000) == AnimPhase::ENDED_FILL, 5,
            "hold persists at any later tick");
    }

    // ── F-B: fillAfter=false returns to the original state ───────────────
    {
        ViewAnimState s = probe(false);
        float d = -1;
        LAW(anim_exec_rotation(s, 900, d) && d > 80.0f, 6,
            "still interpolating just before the end");
        LAW(anim_exec_phase(s, 1000) == AnimPhase::ENDED_NOFILL, 7,
            "elapsed==duration without fill → ENDED_NOFILL");
        LAW(!anim_exec_rotation(s, 1000, d), 8,
            "fillAfter=false RETURNS to untransformed (renderer skips)");
    }

    // ── F-C: the #756 interpolation receipts (0→90 @1000ms) ──────────────
    {
        ViewAnimState s = probe(true);
        const uint64_t receipts[] = {70, 370, 670, 970};
        const float expect[] = {6.3f, 33.3f, 60.3f, 87.3f};
        bool all_ok = true;
        for (int i = 0; i < 4; ++i) {
            float d = -1;
            if (!anim_exec_rotation(s, receipts[i], d) ||
                d < expect[i] - 0.15f || d > expect[i] + 0.15f)
                all_ok = false;
        }
        LAW(all_ok, 9,
            "issue receipts 6.3/33.3/60.3/87.3 reproduced (±0.15°)");
    }

    // ── F-D: startOffset delays the first frame ──────────────────────────
    {
        ViewAnimState s = probe(true);
        s.start_offset_ms = 250;
        float d = -1;
        LAW(anim_exec_phase(s, 100) == AnimPhase::BEFORE_OFFSET, 10,
            "inside the offset window = BEFORE_OFFSET");
        LAW(!anim_exec_rotation(s, 100, d), 11,
            "pre-offset frame renders untransformed");
        LAW(anim_exec_rotation(s, 750, d) && d > 44.0f && d < 46.0f, 13,
            "offset shifts the interpolation window (t=500/1000 ≈ 45°)");
    }

    // ── F-E: zero duration degenerate (honest clamp) ─────────────────────
    {
        ViewAnimState s = probe(true);
        s.duration_ms = 0;
        float d = -1;
        LAW(anim_exec_rotation(s, 0, d) && d == 90.0f, 14,
            "0-duration jump = end value (no div-by-zero)");
    }

    std::printf("t9_anim_exec_test: %d/%d PASS\n", g_pass, g_pass + g_fail);
    return g_fail == 0 ? 0 : 1;
}
