// s20_viewsize_family_law_test.cpp — S20 VIEW-SIZE family laws (the S19-G
// refined Minos root, mandate §6): Display.getWidth/getHeight,
// Display.getSize, and Resources.getDimension must answer from the ONE
// device authority (resources::device_config) — never the REC-MISS 0 stub.
//
// Links the REAL engine (make test-law rule pulls CORE_OBJECTS):
//   make build/tests/s20_viewsize_family_law_test && run it.
//
// Groups:
//   V1  Display.getWidth/getHeight answer device_config() (1080x1920
//       default) with status IMPLEMENTED — the old path answered the
//       catch-all 0/STUBBED (the zero-sized-world root).
//   V2  The ONE-device-law propagation: override_device_screen(720,1280)
//       changes the answers (getSize Point fields included).
//   V3  Display.getSize fills the Point out-param from device_config.
//   V4  Resources.getDimension answers a FLOAT (applyDimension law) with
//       IMPLEMENTED status — the discriminating face vs the old VOID/STUBBED
//       catch-all; an unresolved resid honestly answers 0.0 (never a
//       fabricated value).
//   V5  Display.getMetrics still fills the metrics object (the pre-existing
//       C9 law, regression-pinned in the same family).
//
// Exit 0 iff all laws hold.
#include "dex/dalvik_engine_impl.h"
#include "resources/res_config.h"

#include <cstdint>
#include <cstdio>

using miniandroid::dalvik::DalvikExecutionEngine;
using miniandroid::dalvik::DalvikValue;
using miniandroid::dalvik::DalvikType;
using miniandroid::dalvik::ApiCallTrace;
using miniandroid::resources::override_device_screen;

static int g_pass = 0, g_fail = 0;
static void check(const char* name, bool ok, const std::string& d = "") {
    if (ok) { ++g_pass; std::printf("PASS %s %s\n", name, d.c_str()); }
    else { ++g_fail; std::printf("FAIL %s %s\n", name, d.c_str()); }
    std::fflush(stdout);
}

int main() {
    DalvikExecutionEngine engine;
    DalvikValue result;
    ApiCallTrace::Status status = ApiCallTrace::Status::MISSING;
    const DalvikValue recv = DalvikValue::make_object(0, "Landroid/view/Display;");

    // ── V1: getWidth/getHeight answer the device profile ────────────────
    check("V1a getWidth = 1080 (default device law)",
          engine.bridge_to_api("Landroid/view/Display;", "getWidth",
                               {recv}, result, status) &&
              status == ApiCallTrace::Status::IMPLEMENTED &&
              result.type == DalvikType::INT32 && result.int_val == 1080);
    check("V1b getHeight = 1920",
          engine.bridge_to_api("Landroid/view/Display;", "getHeight",
                               {recv}, result, status) &&
              status == ApiCallTrace::Status::IMPLEMENTED &&
              result.type == DalvikType::INT32 && result.int_val == 1920);

    // ── V3: getSize fills the Point out-param ───────────────────────────
    {
        uint32_t pt = 0;
        // allocate a Point through the engine heap via a known API? Use the
        // bridge's own allocation path: getSize with a real heap object.
        // The engine exposes allocate via heap() (public member per impl.h).
        pt = engine.get_heap().allocate("Landroid/graphics/Point;", 0, 0);
        DalvikValue pt_val = DalvikValue::make_object(pt, "Landroid/graphics/Point;");
        check("V3a getSize fills Point from device_config",
              engine.bridge_to_api("Landroid/view/Display;", "getSize",
                                   {recv, pt_val}, result, status) &&
                  status == ApiCallTrace::Status::IMPLEMENTED);
        auto x = engine.get_heap().get_object_field(pt, "x");
        auto y = engine.get_heap().get_object_field(pt, "y");
        check("V3b Point.x == 1080, Point.y == 1920",
              x.has_value() && x->type == DalvikType::INT32 &&
                  x->int_val == 1080 &&
                  y.has_value() && y->type == DalvikType::INT32 &&
                  y->int_val == 1920);
    }

    // ── V2: the ONE device law propagates through an override ───────────
    {
        override_device_screen(720, 1280);
        check("V2a getWidth follows override → 720",
              engine.bridge_to_api("Landroid/view/Display;", "getWidth",
                                   {recv}, result, status) &&
                  status == ApiCallTrace::Status::IMPLEMENTED &&
                  result.type == DalvikType::INT32 && result.int_val == 720);
        check("V2b getHeight follows override → 1280",
              engine.bridge_to_api("Landroid/view/Display;", "getHeight",
                                   {recv}, result, status) &&
                  status == ApiCallTrace::Status::IMPLEMENTED &&
                  result.type == DalvikType::INT32 && result.int_val == 1280);
        // restore the default profile for V4/V5
        override_device_screen(1080, 1920);
    }

    // ── V4: Resources.getDimension answers FLOAT + IMPLEMENTED ─────────
    {
        const DalvikValue res =
            DalvikValue::make_object(0, "Landroid/content/res/Resources;");
        DalvikValue resid = DalvikValue::make_int(0x7f060001);
        check("V4a getDimension fires (IMPLEMENTED, FLOAT return)",
              engine.bridge_to_api("Landroid/content/res/Resources;",
                                   "getDimension", {res, resid},
                                   result, status) &&
                  status == ApiCallTrace::Status::IMPLEMENTED &&
                  result.type == DalvikType::FLOAT32);
        // unresolved resid → the honest 0.0 (never a fabricated value);
        // the discriminator vs the old catch-all is the FLOAT+IMPLEMENTED
        // contract (the legacy no-hint path answered VOID/STUBBED).
        check("V4b unresolved resid → honest 0.0f",
              result.type == DalvikType::FLOAT32 && result.float_val == 0.0f);
    }

    // ── V5: getMetrics still fills the metrics object (C9 regression) ──
    {
        uint32_t dm = engine.get_heap().allocate("Landroid/util/DisplayMetrics;", 0, 0);
        DalvikValue dm_val =
            DalvikValue::make_object(dm, "Landroid/util/DisplayMetrics;");
        check("V5a getMetrics fills DisplayMetrics",
              engine.bridge_to_api("Landroid/view/Display;", "getMetrics",
                                   {recv, dm_val}, result, status) &&
                  status == ApiCallTrace::Status::IMPLEMENTED);
        auto w = engine.get_heap().get_object_field(dm, "widthPixels");
        auto h = engine.get_heap().get_object_field(dm, "heightPixels");
        auto dens = engine.get_heap().get_object_field(dm, "density");
        check("V5b widthPixels=1080 heightPixels=1920 density=2.625",
              w.has_value() && w->type == DalvikType::INT32 && w->int_val == 1080 &&
                  h.has_value() && h->type == DalvikType::INT32 && h->int_val == 1920 &&
                  dens.has_value() && dens->type == DalvikType::FLOAT32 &&
                  dens->float_val > 2.6f && dens->float_val < 2.65f);
    }

    std::printf("\n%d passed, %d failed\n", g_pass, g_fail);
    return g_fail == 0 ? 0 : 1;
}
