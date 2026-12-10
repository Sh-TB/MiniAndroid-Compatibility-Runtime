// s36_layer_list_decode_test.cpp — F-NEW-870 (S36) focused battery.
//
// The <layer-list> src-path compositing law (decode_image_bytes →
// decode_vector_drawable → decode_layer_list):
//   LL1 composites ALL items (intrinsic = max over layers, 10x10 here);
//   LL2 the android:drawable item fills its inset rect (bottom plate);
//   LL3 document ORDER: a later item paints OVER an earlier one at the
//      same rect (item4 yellow covers item2 blue);
//   LL4 <bitmap> gravity right|bottom + right/bottom insets anchors at
//      intrinsic size inside the inset rect;
//   LL5 gravity anchors use INTRINSIC size — never stretched to the rect;
//   LL6 item insets are honored (nothing above the top inset);
//   LL7 the composite is opaque where painted (source-over alpha);
//   SEL1 the selector/level-list first-match law is UNCHANGED by the
//      layer-list split (regression row).
//
// The @dimen references resolve through the resolver's is_dim channel
// (F-NEW-870a) — the decode-path edition of the F-NEW-360 law.
//
// Exit 0 iff all rows PASS. Usage: s36_layer_list_decode_test
#include "../src/renderer/software_renderer.h"
#include "s36_layer_decode_bytes.h"

#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

using namespace miniandroid;
using namespace miniandroid::renderer;

static int g_pass = 0, g_fail = 0;
static void check(const char* name, bool ok, const std::string& detail = "") {
    if (ok) { ++g_pass; std::printf("PASS %s %s\n", name, detail.c_str()); }
    else    { ++g_fail; std::printf("FAIL %s %s\n", name, detail.c_str()); }
}

static DecodedImage png(const unsigned char* p, size_t n) {
    DecodedImage out;
    std::vector<uint8_t> b(p, p + n);
    decode_image_bytes(b, &out, 320);
    return out;
}

int main() {
    // stub resolver: PNG refs + the @dimen is_dim channel
    VectorRefResolver resolver = [](uint32_t resid, VectorImageRef* out) -> bool {
        if (!out) return false;
        switch (resid) {
            case 0x7f010001u:  // red 10x10 plate
                out->resolved = true;
                out->bytes.assign(kS36PngRed10, kS36PngRed10 + kS36PngRed10_size);
                out->path = "fixture:red10.png";
                return true;
            case 0x7f010004u:  // blue 4x2
                out->resolved = true;
                out->bytes.assign(kS36PngBlue42, kS36PngBlue42 + kS36PngBlue42_size);
                out->path = "fixture:blue42.png";
                return true;
            case 0x7f010007u:  // green 4x2
                out->resolved = true;
                out->bytes.assign(kS36PngGreen42, kS36PngGreen42 + kS36PngGreen42_size);
                out->path = "fixture:green42.png";
                return true;
            case 0x7f01000au:  // yellow 4x2
                out->resolved = true;
                out->bytes.assign(kS36PngYellow42, kS36PngYellow42 + kS36PngYellow42_size);
                out->path = "fixture:yellow42.png";
                return true;
            case 0x7f020002u:  // left 2dp
                out->resolved = true; out->is_dim = true;
                out->dim_value = 2.0f; out->dim_unit = 1 /*DIP*/;
                return true;
            case 0x7f020003u:  // top 2dp
                out->resolved = true; out->is_dim = true;
                out->dim_value = 2.0f; out->dim_unit = 1;
                return true;
            case 0x7f020005u:  // right 1dp
                out->resolved = true; out->is_dim = true;
                out->dim_value = 1.0f; out->dim_unit = 1;
                return true;
            case 0x7f020006u:  // bottom 1dp
                out->resolved = true; out->is_dim = true;
                out->dim_value = 1.0f; out->dim_unit = 1;
                return true;
            default:
                return false;
        }
    };

    // warm the resolver's PNG paths through the real decoder once
    (void)png(kS36PngRed10, kS36PngRed10_size);

    std::vector<uint8_t> ax(kS36AxmlLayerList, kS36AxmlLayerList + kS36AxmlLayerList_size);
    DecodedImage img;
    const bool ok = decode_image_bytes(ax, &img, 320, &resolver);
    check("LL1 layer-list composites (ok/10x10/rgba)",
          ok && img.ok && img.width == 10 && img.height == 10 &&
              img.color_type_name.rfind("layer-list->", 0) == 0,
          ok ? std::to_string(img.width) + "x" + std::to_string(img.height) +
                   " " + img.color_type_name
             : ("decode failed: " + img.error));

    auto px = [&](int x, int y) -> uint32_t {
        if (img.rgba.empty()) return 0;
        const uint8_t* p = &img.rgba[((size_t)y * img.width + x) * 4];
        return ((uint32_t)p[3] << 24) | ((uint32_t)p[0] << 16) |
               ((uint32_t)p[1] << 8) | p[2];
    };
    const uint32_t RED = 0xFFE02020u, GREEN = 0xFF20C040u, YELLOW = 0xFFE0C020u;  // AARRGGBB
    if (ok) {
        check("LL2 bottom-plate item fills inset rect", px(1, 1) == RED,
              "argb=" + ([](uint32_t v) { char b[16]; std::snprintf(b, sizeof b, "%08x", v); return std::string(b); })(px(1, 1)));
        check("LL3 document order: later item paints over (yellow over blue)",
              px(6, 5) == YELLOW,
              "argb=" + ([](uint32_t v) { char b[16]; std::snprintf(b, sizeof b, "%08x", v); return std::string(b); })(px(6, 5)));
        check("LL4 gravity right|bottom + right/bottom insets",
              px(6, 7) == GREEN,
              "argb=" + ([](uint32_t v) { char b[16]; std::snprintf(b, sizeof b, "%08x", v); return std::string(b); })(px(6, 7)));
        check("LL5 gravity anchors at intrinsic size (never stretched)",
              px(9, 5) == RED && px(4, 3) == RED,
              "right-of-glyph=" + ([](uint32_t v) { char b[16]; std::snprintf(b, sizeof b, "%08x", v); return std::string(b); })(px(9, 5)));
        check("LL6 top inset honored (nothing above y=4 except the plate)",
              px(6, 3) == RED, "");
        check("LL7 composite opaque where painted",
              (px(6, 5) >> 24) == 0xFF && (px(6, 7) >> 24) == 0xFF,
              "");
    }

    // SEL1: the selector first-match law is unchanged
    std::vector<uint8_t> sx(kS36AxmlSelector, kS36AxmlSelector + kS36AxmlSelector_size);
    DecodedImage sel;
    const bool sok = decode_image_bytes(sx, &sel, 320, &resolver);
    auto spx = [&](int x, int y) -> uint32_t {
        if (sel.rgba.empty()) return 0;
        const uint8_t* p = &sel.rgba[((size_t)y * sel.width + x) * 4];
        return ((uint32_t)p[3] << 24) | ((uint32_t)p[0] << 16) |
               ((uint32_t)p[1] << 8) | p[2];
    };
    check("SEL1 selector first-match law unchanged (red, not green)",
          sok && sel.ok && sel.width == 10 && spx(5, 5) == RED,
          sok ? "10x10 first-item" : ("decode failed: " + sel.error));

    std::printf("s36 layer-list decode law: %d pass, %d fail\n", g_pass, g_fail);
    return g_fail == 0 ? 0 : 1;
}
