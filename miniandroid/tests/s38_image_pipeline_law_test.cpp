// s38_image_pipeline_law_test.cpp — F-NEW-872 + F-NEW-873 (S38, #599)
// focused battery: the toolbar navigation-icon pipeline laws.
//
// F-NEW-872 — RASTER-DRAWABLE BITMAP-BINDING LAW (the producer/consumer
// contract at the unit seam). AOSP: Resources.getDrawable on a raster
// materializes a BitmapDrawable that OWNS its decoded bitmap; the
// setImageDrawable probe (R-NEW-360) finds it by the mBitmap-family
// field names. Rows:
//   R1 the "bitmap" producer name routes a wrapper through
//      setImageDrawable into REAL image state (image_bitmap_object set,
//      src_drawable_path = the bitmap's APK-path provenance) — the exact
//      chain CPU Stats #599 PreviewActivity.B performs per tick
//      (res/B2.png → wrapper → setImageDrawable on the nav button);
//   R2 the "mBitmap" producer name routes identically;
//   R3 a wrapper with NO probeable field stays an honest BLOCKED event
//      (image_blocked_events counter, image state untouched) — never a
//      fake pass;
//   R4 the AOSP REPLACE law: every setImageDrawable assignment clears
//      the previous image state first (last writer wins — the app's
//      per-tick write overrides the one-time theme layer-list write).
//
// F-NEW-873 — IMAGE-VIEW ANCESTRY LAW (the DEX superclass walk). AOSP
// draws an image for EVERY view IS-A ImageView; a fully R8-obfuscated
// subclass carries none of the ancestor names. Rows:
//   A1 the synthetic cpustats chain Ll/x; → AppCompatImageButton →
//      ImageButton (framework edge) → ImageView resolves TRUE through
//      is_image_view_class after build_class_dex_index;
//   A2 the framework edge alone (ImageButton) resolves TRUE;
//   A3 negative control: a non-image obfuscated class resolves FALSE;
//   A4 self-identity (ImageView itself) resolves TRUE.
//
// Exit 0 iff all rows PASS. Usage: s38_image_pipeline_law_test
#include "../src/dex/dalvik_engine_impl.h"
#include "../src/dex/dex_parser.h"
#include "../src/framework/shadow_registry.h"
#include "../src/framework/android_shadows.h"
#include "../src/framework/bitmap_shadow.h"
#include "../src/framework/heap_adapter.h"
#include "s36_layer_decode_bytes.h"

#include <cstdio>
#include <string>
#include <vector>

using miniandroid::dalvik::DalvikExecutionEngine;
using miniandroid::dalvik::DalvikValue;
using miniandroid::dalvik::DalvikType;
namespace flw = miniandroid::framework;
using flw::CallResult;
using flw::ShadowRegistry;

static int g_pass = 0, g_fail = 0;
static void record(const std::string& name, bool passed,
                   const std::string& detail) {
    std::cout << (passed ? "  PASS  " : "  FAIL  ") << name;
    if (!detail.empty()) std::cout << " — " << detail;
    std::cout << "\n";
    if (passed) ++g_pass; else ++g_fail;
}

static bool bridge(DalvikExecutionEngine& e, const std::string& cls,
                   const std::string& m, const std::vector<DalvikValue>& args,
                   DalvikValue& out) {
    miniandroid::dalvik::ApiCallTrace::Status st =
        miniandroid::dalvik::ApiCallTrace::Status::STUBBED;
    return e.bridge_to_api(cls, m, args, out, st, 0);
}

int main() {
    std::cout << "== s38_image_pipeline_law (F-NEW-872 + F-NEW-873, #599) ==\n";

    // ── F-NEW-873 rows first: the ancestry walk on a synthetic DEX
    //    report mirroring the cpustats DEX class chain. ──
    {
        DalvikExecutionEngine engine;
        miniandroid::dex::DexReport rep;
        // the exact chain the cpustats DEX declares for the nav button:
        // Ll/x; (AppCompatImageButton, R8-renamed) → the androidx class
        // (defined in the APK's own DEX) → the framework edge.
        {
            miniandroid::dex::ClassInfo c1;
            c1.name = "Ll/x;";
            c1.superclass_name = "Landroidx/appcompat/widget/AppCompatImageButton;";
            rep.classes.push_back(c1);
            miniandroid::dex::ClassInfo c2;
            c2.name = "Landroidx/appcompat/widget/AppCompatImageButton;";
            c2.superclass_name = "Landroid/widget/ImageButton;";
            rep.classes.push_back(c2);
            // negative control: an obfuscated plain layout
            miniandroid::dex::ClassInfo c3;
            c3.name = "Ll/y;";
            c3.superclass_name = "Landroid/widget/LinearLayout;";
            rep.classes.push_back(c3);
        }
        engine.build_class_dex_index(rep);

        bool a1 = engine.is_image_view_class("Ll/x;");
        record("a1_obfuscated_chain_is_image_view", a1,
               "Ll/x; → AppCompatImageButton → ImageButton → ImageView");
        bool a2 = engine.is_image_view_class("Landroid/widget/ImageButton;");
        record("a2_framework_edge_image_button", a2,
               "framework table edge ImageButton → ImageView");
        bool a3 = engine.is_image_view_class("Ll/y;");
        record("a3_negative_control_layout", !a3,
               "Ll/y; → LinearLayout is NOT an image view");
        bool a4 = engine.is_image_view_class("Landroid/widget/ImageView;");
        record("a4_self_identity", a4, "ImageView IS-A ImageView");
    }

    // ── F-NEW-872 rows: the probe-contract at the real dispatch seam. ──
    DalvikExecutionEngine engine;
    engine.config_.trace_cap = 4000;
    // the synthetic DEX class chain (same as the A-rows) — the
    // F-NEW-873/874 laws consult the engine's class hierarchy, so the
    // test engine must carry it just like a DEX-loaded runtime would.
    // execute_method(dummy) installs dex_report_ (the R-NEW-347 measure
    // handler's documented gate) without running any bytecode — the
    // dummy method carries empty bytecode by construction.
    static miniandroid::dex::DexReport rep;
    {
        miniandroid::dex::ClassInfo c1;
        c1.name = "Ll/x;";
        c1.superclass_name = "Landroidx/appcompat/widget/AppCompatImageButton;";
        rep.classes.push_back(c1);
        miniandroid::dex::ClassInfo c2;
        c2.name = "Landroidx/appcompat/widget/AppCompatImageButton;";
        c2.superclass_name = "Landroid/widget/ImageButton;";
        rep.classes.push_back(c2);
        miniandroid::dex::ClassInfo c3;
        c3.name = "Ll/y;";
        c3.superclass_name = "Landroid/widget/LinearLayout;";
        rep.classes.push_back(c3);
    }
    {
        miniandroid::dex::MethodInfo dummy;
        dummy.defining_class = "Lnone/None;";
        dummy.name = "none";
        engine.execute_method(dummy, rep, {}, false);
    }
    ShadowRegistry registry;
    flw::register_platform_shadows(registry);
    auto heap_adapter = std::make_unique<flw::DalvikHeapAdapter>(
        &engine.get_heap_public(), &engine);
    registry.set_heap(heap_adapter.get());
    engine.set_shadow_registry(&registry);
    auto& heap = engine.get_heap_public();

    // a REAL stored bitmap with APK-path provenance (the s36 fixture PNG —
    // decode through the same BitmapShadow machinery getDrawable uses)
    std::vector<uint8_t> png(kS36PngRed10, kS36PngRed10 + kS36PngRed10_size);
    uint32_t bmp_oid = flw::BitmapShadow::decode_and_register(
        png, "res/B2.png", heap_adapter.get());
    const flw::StoredBitmap* sb =
        bmp_oid ? flw::BitmapStore::instance().get(bmp_oid) : nullptr;
    record("r0_fixture_bitmap_stored",
           bmp_oid != 0 && sb && sb->has_pixels && sb->source_desc == "res/B2.png",
           "bmp obj#" + std::to_string(bmp_oid) + " src=" +
               (sb ? sb->source_desc : "<none>"));

    // the nav-button view (the obfuscated class name from the run)
    uint32_t view_oid = heap.allocate("Ll/x;", 0, 0);
    // the drawable wrapper — the object getDrawable returns
    uint32_t wrap_oid = heap.allocate("Landroid/graphics/drawable/Drawable;", 0, 0);

    DalvikValue out;
    flw::ViewShadow* vs = registry.find_as<flw::ViewShadow>();

    // R1: producer name "bitmap" (F-NEW-872) → real pipeline state
    heap.set_object_field(
        wrap_oid, "bitmap",
        DalvikValue::make_object(bmp_oid, "Landroid/graphics/Bitmap;"));
    {
        bool ok = bridge(engine, "Landroid/widget/ImageButton;",
                         "setImageDrawable",
                         {DalvikValue::make_object(view_oid, "Ll/x;"),
                          DalvikValue::make_object(
                              wrap_oid,
                              "Landroid/graphics/drawable/Drawable;")},
                         out);
        const flw::ViewShadow::ViewNode* n = vs ? vs->find_node(view_oid) : nullptr;
        bool routed = ok && n && n->image_bitmap_object == bmp_oid &&
                      n->src_drawable_path == "res/B2.png";
        record("r1_bitmap_field_routes_real_pipeline", routed,
               "node image_bitmap_object=" +
                   std::to_string(n ? n->image_bitmap_object : 0) +
                   " src_drawable_path=" + (n ? n->src_drawable_path : "<none>"));
    }

    // R2: producer name "mBitmap" (the AOSP mBitmapState.mBitmap spelling)
    {
        heap.set_object_field(view_oid, "__unused_marker__",
                              DalvikValue::make_int(1));  // node exists already
        uint32_t wrap2 = heap.allocate("Landroid/graphics/drawable/Drawable;", 0, 0);
        heap.set_object_field(
            wrap2, "mBitmap",
            DalvikValue::make_object(bmp_oid, "Landroid/graphics/Bitmap;"));
        bool ok = bridge(engine, "Landroid/widget/ImageButton;",
                         "setImageDrawable",
                         {DalvikValue::make_object(view_oid, "Ll/x;"),
                          DalvikValue::make_object(
                              wrap2, "Landroid/graphics/drawable/Drawable;")},
                         out);
        const flw::ViewShadow::ViewNode* n = vs ? vs->find_node(view_oid) : nullptr;
        bool routed = ok && n && n->image_bitmap_object == bmp_oid;
        record("r2_mbitmap_field_routes_real_pipeline", routed,
               "node image_bitmap_object=" +
                   std::to_string(n ? n->image_bitmap_object : 0));
    }

    // R3: no probeable field → honest BLOCKED (never a fake pass)
    {
        uint32_t wrap3 = heap.allocate("Landroid/graphics/drawable/Drawable;", 0, 0);
        // (no bitmap field at all — the pre-F-NEW-872 raster wrapper state)
        const flw::ViewShadow::ViewNode* before =
            vs ? vs->find_node(view_oid) : nullptr;
        uint32_t blocked_before = before ? before->image_blocked_events : 0;
        bridge(engine, "Landroid/widget/ImageButton;", "setImageDrawable",
               {DalvikValue::make_object(view_oid, "Ll/x;"),
                DalvikValue::make_object(
                    wrap3, "Landroid/graphics/drawable/Drawable;")},
               out);
        const flw::ViewShadow::ViewNode* n = vs ? vs->find_node(view_oid) : nullptr;
        bool blocked = n && n->image_blocked_events == blocked_before + 1 &&
                       n->image_bitmap_object == 0 &&
                       n->src_drawable_path.empty();
        record("r3_no_probeable_field_stays_blocked", blocked,
               "blocked_events " + std::to_string(blocked_before) + " → " +
                   std::to_string(n ? n->image_blocked_events : 0) +
                   " (honest frontier, no fake pass)");
    }

    // R4: the AOSP replace law — the NEXT assignment replaces the state
    //     (the per-tick writer wins over the one-time theme write)
    {
        uint32_t bmp2 = flw::BitmapShadow::decode_and_register(
            png, "res/B3.png", heap_adapter.get());
        uint32_t wrap4 = heap.allocate("Landroid/graphics/drawable/Drawable;", 0, 0);
        heap.set_object_field(
            wrap4, "bitmap",
            DalvikValue::make_object(bmp2, "Landroid/graphics/Bitmap;"));
        bridge(engine, "Landroid/widget/ImageButton;", "setImageDrawable",
               {DalvikValue::make_object(view_oid, "Ll/x;"),
                DalvikValue::make_object(
                    wrap4, "Landroid/graphics/drawable/Drawable;")},
               out);
        const flw::ViewShadow::ViewNode* n = vs ? vs->find_node(view_oid) : nullptr;
        bool replaced = n && n->image_bitmap_object == bmp2 &&
                        n->src_drawable_path == "res/B3.png";
        record("r4_replace_law_last_writer_wins", replaced,
               "src_drawable_path=" + (n ? n->src_drawable_path : "<none>"));
    }

    // ── F-NEW-874 rows: the ImageView AT_MOST intrinsic-content measure
    //    law (R-NEW-347 default-measure site). The fixture bitmap is
    //    10x10, so the intrinsic content size is 10x10. ──
    //    M1 AT_MOST|1080 → min(intrinsic 10, 1080) = 10 (was: 1080);
    //    M2 EXACTLY|147  → 147 (the spec wins);
    //    M3 height AT_MOST|200 with EXACTLY|147 width → (147, 10);
    //    M4 a NON-image view under AT_MOST|1080 answers the F-NEW-880 (S42)
//      content law — min(specSize, content=0) = 0 (the superseded
//      bound-taking answered 1080).
    {
        // ensure the node carries image state (R4 left res/B3.png bound)
        const flw::ViewShadow::ViewNode* pre =
            vs ? vs->find_node(view_oid) : nullptr;
        record("m0_image_state_present_for_measure",
               pre && pre->image_bitmap_object != 0,
               "image_bitmap_object=" +
                   std::to_string(pre ? pre->image_bitmap_object : 0));
        auto measure = [&](int32_t ws, int32_t hs) -> bool {
            return bridge(engine, "Landroid/view/View;", "measure",
                          {DalvikValue::make_object(view_oid, "Ll/x;"),
                           DalvikValue::make_int(ws),
                           DalvikValue::make_int(hs)},
                          out);
        };
        const int32_t kAtMost = (int32_t)0x80000000u;
        const int32_t kExactly = (int32_t)0x40000000u;
        const flw::ViewShadow::ViewNode* n1 =
            vs ? vs->find_node(view_oid) : nullptr;
        bool okm1 = measure(kAtMost | 1080, kAtMost | 1080);
        const flw::ViewShadow::ViewNode* n =
            vs ? vs->find_node(view_oid) : nullptr;
        record("m1_atmost_caps_at_intrinsic",
               okm1 && n && n->measured_width == 10 && n->measured_height == 10,
               "measured " + std::to_string(n ? n->measured_width : -1) + "x" +
                   std::to_string(n ? n->measured_height : -1) +
                   " (intrinsic 10x10, was 1080x1080 pre-law)");
        bool okm2 = measure(kExactly | 147, kExactly | 147);
        n = vs ? vs->find_node(view_oid) : nullptr;
        record("m2_exactly_takes_spec_size",
               okm2 && n && n->measured_width == 147 && n->measured_height == 147,
               "measured " + std::to_string(n ? n->measured_width : -1) + "x" +
                   std::to_string(n ? n->measured_height : -1));
        bool okm3 = measure(kExactly | 147, kAtMost | 200);
        n = vs ? vs->find_node(view_oid) : nullptr;
        record("m3_mixed_specs_per_axis",
               okm3 && n && n->measured_width == 147 && n->measured_height == 10,
               "measured " + std::to_string(n ? n->measured_width : -1) + "x" +
                   std::to_string(n ? n->measured_height : -1) +
                   " (EXACTLY|147, min(10, AT_MOST|200))");
        // M4 (F-NEW-880/S42 row, M69 semantic note): a NON-image view
        // of a CONTENT family (Ll/y; → LinearLayout — a container
        // family) with no children/text answers min(specSize, ~0) = 0
        // under AT_MOST. The row previously codified the superseded
        // bound-taking (AT_MOST → specSize 1080) as the "unchanged
        // law"; F-NEW-880 supersedes it for CONTENT families (the #599
        // CPU Stats pre-gather root). A bare/custom PLAIN View (base
        // View.getDefaultSize contract) answers specSize — pinned by
        // the M69 s42 c5b/c5c rows.
        uint32_t plain = heap.allocate("Ll/y;", 0, 0);
        // materialize the node BEFORE measure so the ENGINE bridge site
        // (R-NEW-347) claims the dispatch — its DEX-chain classifier
        // resolves Ll/y; → LinearLayout → ViewGroup. An unmaterialized
        // node falls to the SHADOW-layer measure arm, whose framework
        // table cannot resolve app-class chains (documented M69 residual).
        {
            bool okp = bridge(engine, "Landroid/view/View;", "setPadding",
                              {DalvikValue::make_object(plain, "Ll/y;"),
                               DalvikValue::make_int(0),
                               DalvikValue::make_int(0),
                               DalvikValue::make_int(0),
                               DalvikValue::make_int(0)}, out);
            (void)okp;
        }
        bool okm4 = bridge(engine, "Landroid/view/View;", "measure",
                           {DalvikValue::make_object(plain, "Ll/y;"),
                            DalvikValue::make_int(kAtMost | 1080),
                            DalvikValue::make_int(kAtMost | 1080)},
                           out);
        const flw::ViewShadow::ViewNode* np = vs ? vs->find_node(plain) : nullptr;
        record("m4_non_image_view_content_law",
               okm4 && np && np->measured_width == 0 &&
                   np->measured_height == 0,
               "plain Ll/y; measured " +
                   std::to_string(np ? np->measured_width : -1) + "x" +
                   std::to_string(np ? np->measured_height : -1) +
                   " (F-NEW-880 content law: AT_MOST → min(specSize, "
                   "content=0); the superseded bound-taking answered "
                   "1080x1080)");
    }

    std::cout << (g_fail == 0 ? "ALL PASS" : "FAILURES") << " (" << g_pass
              << "/" << (g_pass + g_fail) << ")\n";
    return g_fail == 0 ? 0 : 1;
}
