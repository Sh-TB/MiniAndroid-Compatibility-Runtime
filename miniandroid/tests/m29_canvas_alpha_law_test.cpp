// M29 F-NEW-776e LAW TEST (#702) — the view-alpha PAINT law (the canvas
// multiply primitive).
//
// The #702 defect (re-verified on public main 6da022e1 this session):
// View.setAlpha STORAGE was live (S130 setAlpha/getAlpha round-trip) but
// the ACTIVE draw walk had ZERO n->alpha readers — a setAlpha(0.5f) view
// painted at 100%. The fix threads the ancestor-chain alpha product into
// SoftwareCanvas::set_global_alpha; every primitive routed through the
// canvas (bg fills, shapes, bitmaps, text, AND the app's own recorded
// draw ops replayed through the same canvas) scales its source alpha.
// This test pins the MULTIPLY PRIMITIVE at the canvas level (the walk
// side is pinned by the zero-drift gates + the chain-product code, the
// same layering as the S68 clip-law tests).
//
// Rows:
//   R1  control: opaque red rect over white at global 1.0 → (255,0,0).
//   R2  THE LAW: global 0.5 → source alpha 128 → SRC-OVER blend over
//       white → (255,127,127) ± 2.
//   R3  draw_image: an opaque red 4x4 image at global 0.5 → the same
//       half-blend at its center.
//   R4  restore: set_global_alpha(1.0) → inert (255,0,0) again.
//   R5  the command record: the scaled color is what the trace records
//       (params.color.a == 128 under global 0.5) — the census law.

#include "../src/renderer/software_renderer.h"

#include <cstdint>
#include <iostream>
#include <string>
#include <vector>

using miniandroid::renderer::FrameBuffer;
using miniandroid::renderer::SoftwareCanvas;
using miniandroid::renderer::RGBA;

static int g_pass = 0, g_fail = 0;
static void record(const std::string& name, bool passed,
                   const std::string& detail = "") {
    std::cout << (passed ? "  PASS  " : "  FAIL  ") << name;
    if (!detail.empty()) std::cout << " — " << detail;
    std::cout << "\n";
    if (passed) ++g_pass; else ++g_fail;
}

static bool px(const FrameBuffer& fb, int x, int y, int* rgb) {
    if (x < 0 || y < 0 || x >= fb.get_width() || y >= fb.get_height())
        return false;
    RGBA c = fb.get_pixel(x, y);
    rgb[0] = c.r; rgb[1] = c.g; rgb[2] = c.b;
    return true;
}

static bool near_val(int got, int want, int tol) {
    return got >= want - tol && got <= want + tol;
}

int main() {
    std::cout << "── M29 F-NEW-776e: the view-alpha paint law (#702, canvas primitive)\n";

    // R1 — control
    {
        FrameBuffer fb(32, 32);
        fb.clear(RGBA{255, 255, 255, 255});
        SoftwareCanvas canvas(&fb);
        canvas.set_global_alpha(1.0f);
        canvas.draw_rect(4, 4, 28, 28, RGBA{255, 0, 0, 255});
        int c[3];
        px(fb, 16, 16, c);
        record("R1 global 1.0 opaque red → (255,0,0)",
               c[0] == 255 && c[1] == 0 && c[2] == 0,
               "got (" + std::to_string(c[0]) + "," + std::to_string(c[1]) +
                   "," + std::to_string(c[2]) + ")");
    }

    // R2 — THE LAW: 50% blend
    {
        FrameBuffer fb(32, 32);
        fb.clear(RGBA{255, 255, 255, 255});
        SoftwareCanvas canvas(&fb);
        canvas.set_global_alpha(0.5f);
        canvas.draw_rect(4, 4, 28, 28, RGBA{255, 0, 0, 255});
        int c[3];
        px(fb, 16, 16, c);
        const bool ok = near_val(c[0], 255, 2) && near_val(c[1], 127, 2) &&
                        near_val(c[2], 127, 2);
        record("R2 global 0.5 → (255,127,127) ± 2 — the multiply law", ok,
               "got (" + std::to_string(c[0]) + "," + std::to_string(c[1]) +
                   "," + std::to_string(c[2]) +
                   ") — PRE-FIX face: (255,0,0) at 100%");
    }

    // R3 — draw_image scales the source alpha
    {
        FrameBuffer fb(32, 32);
        fb.clear(RGBA{255, 255, 255, 255});
        SoftwareCanvas canvas(&fb);
        std::vector<uint8_t> red16(4 * 4 * 4, 255);
        for (size_t i = 0; i < red16.size(); i += 4) {
            red16[i] = 255; red16[i + 1] = 0; red16[i + 2] = 0;
            red16[i + 3] = 255;
        }
        canvas.set_global_alpha(0.5f);
        canvas.draw_image(red16.data(), 4, 4, 8, 8, 16, 16);
        int c[3];
        px(fb, 12, 12, c);
        const bool ok = near_val(c[0], 255, 2) && near_val(c[1], 127, 2) &&
                        near_val(c[2], 127, 2);
        record("R3 draw_image at global 0.5 → half-blend", ok,
               "got (" + std::to_string(c[0]) + "," + std::to_string(c[1]) +
                   "," + std::to_string(c[2]) + ")");
    }

    // R4 — restore to 1.0 → inert
    {
        FrameBuffer fb(32, 32);
        fb.clear(RGBA{255, 255, 255, 255});
        SoftwareCanvas canvas(&fb);
        canvas.set_global_alpha(0.5f);
        canvas.set_global_alpha(1.0f);
        canvas.draw_rect(4, 4, 28, 28, RGBA{255, 0, 0, 255});
        int c[3];
        px(fb, 16, 16, c);
        record("R4 restore to 1.0 → inert (255,0,0)",
               c[0] == 255 && c[1] == 0 && c[2] == 0,
               "got (" + std::to_string(c[0]) + "," + std::to_string(c[1]) +
                   "," + std::to_string(c[2]) + ")");
    }

    // R5 — the command record carries the scaled color (census law)
    {
        FrameBuffer fb(32, 32);
        fb.clear(RGBA{255, 255, 255, 255});
        SoftwareCanvas canvas(&fb);
        canvas.set_global_alpha(0.5f);
        canvas.draw_rect(4, 4, 28, 28, RGBA{255, 0, 0, 255});
        const auto& cmds = canvas.get_commands();
        bool found = false;
        int a_rec = -1;
        for (const auto& cmd : cmds) {
            if (cmd.type == "drawRect" && cmd.params.contains("color")) {
                found = true;
                a_rec = cmd.params["color"]["a"].get<int>();
            }
        }
        record("R5 the trace records the scaled alpha (a==128)", found && a_rec == 128,
               found ? "recorded a=" + std::to_string(a_rec) : "no drawRect command");
    }

    std::cout << "\n" << g_pass << " passed, " << g_fail << " failed\n";
    return g_fail == 0 ? 0 : 1;
}
