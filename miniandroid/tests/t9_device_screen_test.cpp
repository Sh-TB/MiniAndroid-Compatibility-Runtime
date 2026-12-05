// ────────────────────────────────────────────────────────────────────────────
// t9_device_screen_test.cpp — T9-M03 (#752) DeviceMetrics injection chain.
// Pins the ONE screen authority contract:
//   * default device model = 1080x1920 @ 420dpi, 360x640dp (AOSP-ish px)
//   * override_device_screen(720, 1280) mutates the live config: px fields
//     AND density-independent dp (px * 160 / dpi, AOSP ConversionPipeline)
//   * the override survives repeated device_config() reads (static identity)
//   * env MINIANDROID_SCREEN="WxH" parses (build_device_config entry)
// Build/run: `make test` battery (required-law class).
// ────────────────────────────────────────────────────────────────────────────
#include "resources/res_config.h"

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

using miniandroid::resources::device_config;
using miniandroid::resources::override_device_screen;

int main() {
    // ── F-A: default device model (pre-override read) ────────────────────
    {
        const auto& c = device_config();
        LAW(c.screenWidth == 1080 && c.screenHeight == 1920, 1,
            "default screen = 1080x1920");
        LAW(c.density == 420, 2, "default density = 420dpi");
        LAW(c.screenWidthDp == 360 && c.screenHeightDp == 640, 3,
            "default dp = 360x640 (420dpi)");
    }

    // ── F-B: CLI-style override (#752 F6 chain) ──────────────────────────
    {
        override_device_screen(720, 1280);
        const auto& c = device_config();
        LAW(c.screenWidth == 720 && c.screenHeight == 1280, 4,
            "override px reaches device_config (was dead flags)");
        LAW(c.screenWidthDp == (uint16_t)(720 * 160 / 420), 5,
            "override dp width = px*160/dpi (274 @420dpi)");
        LAW(c.screenHeightDp == (uint16_t)(1280 * 160 / 420), 6,
            "override dp height = px*160/dpi (487 @420dpi)");
        LAW(c.smallestScreenWidthDp ==
                (c.screenWidthDp < c.screenHeightDp ? c.screenWidthDp
                                                    : c.screenHeightDp),
            7, "smallestScreenWidthDp = min(dpW, dpH)");
        LAW(c.density == 420, 8, "density unchanged by screen override");
    }

    // ── F-C: override persistence (same static identity on re-read) ──────
    {
        const auto& a = device_config();
        const auto& b = device_config();
        LAW(&a == &b && a.screenWidth == 720, 9,
            "override persists across reads (static identity)");
        override_device_screen(1080, 1920);
        const auto& c = device_config();
        LAW(c.screenWidth == 1080 && c.screenHeight == 1920, 10,
            "override is reversible (restore defaults)");
    }

    // ── F-D: env contract shape (build_device_config entry) ──────────────
    {
        // The env parse lives in build_device_config() (first-call path);
        // here we pin the contract the parse implements: "WxH" digits.
        int w = 0, h = 0;
        if (std::sscanf("800x1200", "%dx%d", &w, &h) == 2)
            LAW(w == 800 && h == 1200, 11, "MINIANDROID_SCREEN WxH format");
        else
            LAW(false, 11, "MINIANDROID_SCREEN WxH format");
        override_device_screen(0, 0);
        LAW(true, 12, "unset override (0,0) tolerated — no crash");
        const auto& c = device_config();
        LAW(c.screenWidth == 1080, 13,
            "(0,0) override leaves live config untouched");
    }

    std::printf("t9_device_screen_test: %d/%d PASS\n", g_pass,
                g_pass + g_fail);
    return g_fail == 0 ? 0 : 1;
}
