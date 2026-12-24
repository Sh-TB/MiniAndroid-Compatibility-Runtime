// m56_wallpaper_icon_law_test.cpp — battery member #112: the three M56
// frontier laws (the retromusic App.onCreate chain, issue #787).
//
// F-NEW-954 — the WallpaperManager INSTANCE + COLORS laws.
//   ROOT (live, retromusic App.onCreate → me/m.z pc=0xe): getInstance had
//   NO bridge arm → the S186I typed-default NULL → g6/a.a invoked
//   getWallpaperColors on the null receiver → NPE killed the app's OWN
//   Application.onCreate (the #787 census tracker's WallpaperManager row).
//   AOSP: getInstance NEVER returns null (sDefaultInstance facade);
//   getWallpaperColors(int) returns null when no wallpaper is set — the
//   caller me/m.z EXPLICITLY null-checks (if-eqz pc=18).
//
// F-NEW-955 — the LayerDrawable intrinsic MAX law.
//   ROOT (live, a/a.E pc=0x14): LayerDrawable([vectorIcon, vectorBg]) —
//   both children carry real C9-3 intrinsic dims (462x462) — but the
//   LayerDrawable shell answered -1 → Drawable.toBitmap called
//   createBitmap(-1,-1) → the honest S109 IAE → App.onCreate died.
//   AOSP LayerDrawable.getIntrinsicWidth/Height: the MAX over the layer
//   children (starting at -1).
//
// F-NEW-956 — the Icon.createWithBitmap law.
//   ROOT (live, a/a.E pc=0x1e): Icon.createWithBitmap had ZERO bridge
//   coverage → NULL → Kotlin checkExpressionValueIsNotNull NPE.
//   AOSP: never null; binds the bitmap (TYPE_BITMAP carrier).
//
// Build: the standard tests/ pattern rule (full core closure).
#include "../src/dex/dalvik_engine_impl.h"
#include "../src/framework/android_shadows.h"
#include "../src/framework/shadow_registry.h"
#include "../src/framework/heap_adapter.h"

#include <iostream>
#include <string>
#include <vector>

using miniandroid::dalvik::ApiCallTrace;
using miniandroid::dalvik::DalvikExecutionEngine;
using miniandroid::dalvik::DalvikType;
using miniandroid::dalvik::DalvikValue;

static int g_pass = 0, g_fail = 0;
static void record(const std::string& name, bool passed,
                   const std::string& detail = "") {
    std::cout << (passed ? "  PASS  " : "  FAIL  ") << name;
    if (!detail.empty()) std::cout << " — " << detail;
    std::cout << "\n";
    if (passed) ++g_pass; else ++g_fail;
}

static bool bridge(DalvikExecutionEngine& e, const std::string& cls,
                   const std::string& m, const std::vector<DalvikValue>& args,
                   DalvikValue& out) {
    ApiCallTrace::Status st = ApiCallTrace::Status::STUBBED;
    return e.bridge_to_api(cls, m, args, out, st, 0);
}

static miniandroid::framework::ShadowRegistry g_registry;
static miniandroid::framework::DalvikHeapAdapter* g_adapter = nullptr;

static DalvikExecutionEngine& armed_engine(DalvikExecutionEngine& e) {
    static bool init = false;
    if (!init) {
        g_adapter = new miniandroid::framework::DalvikHeapAdapter(
            &e.get_heap_public(), &e);
        g_registry.set_heap(g_adapter);
        g_registry.register_shadow<
            miniandroid::framework::CollectionShadow>();
        g_registry.register_shadow<
            miniandroid::framework::ViewShadow>();
        init = true;
    }
    e.set_shadow_registry(&g_registry);
    return e;
}

static DalvikValue obj(uint32_t id, const std::string& cls) {
    return DalvikValue::make_object(id, cls);
}

int main() {
    std::cout << "== m56_wallpaper_icon_law_test — F-NEW-954/955/956 "
                 "(#787 the retromusic App.onCreate chain) ==\n";
    DalvikExecutionEngine engine;
    armed_engine(engine);
    auto& heap = engine.get_heap_public();

    // ── F-NEW-954: WallpaperManager ─────────────────────────────────────
    {
        const std::string wm_cls = "Landroid/app/WallpaperManager;";
        uint32_t ctx = heap.allocate("Landroid/app/Application;", 0, 0);
        DalvikValue out1, out2;
        const bool b1 = bridge(engine, wm_cls, "getInstance",
                               {obj(ctx, "Landroid/content/Context;")}, out1);
        const bool b2 = bridge(engine, wm_cls, "getInstance",
                               {obj(ctx, "Landroid/content/Context;")}, out2);
        record("954a getInstance answers a NON-NULL WallpaperManager",
               b1 && out1.type == DalvikType::OBJECT_REF &&
                   out1.object_id != 0,
               b1 ? std::string("oid=") + std::to_string(out1.object_id)
                  : "bridge failed");
        record("954b singleton identity (two calls, ONE instance)",
               b1 && b2 && out1.object_id == out2.object_id);
        DalvikValue colors;
        const bool bc = bridge(
            engine, wm_cls, "getWallpaperColors",
            {obj(out1.object_id, wm_cls), DalvikValue::make_int(0)},
            colors);
        record("954c getWallpaperColors answers a TYPED null (the "
               "no-wallpaper state; caller null-checks)",
               bc && colors.type == DalvikType::NULL_REF);
    }

    // ── F-NEW-955: LayerDrawable intrinsic MAX ──────────────────────────
    {
        // Two drawable shells with real C9-3-style intrinsic dims.
        uint32_t d1 = heap.allocate("Landroid/graphics/drawable/Drawable;", 0, 0);
        uint32_t d2 = heap.allocate("Landroid/graphics/drawable/Drawable;", 0, 0);
        heap.set_object_field(d1, "__dr_width__", DalvikValue::make_int(462));
        heap.set_object_field(d1, "__dr_height__", DalvikValue::make_int(462));
        heap.set_object_field(d2, "__dr_width__", DalvikValue::make_int(300));
        heap.set_object_field(d2, "__dr_height__", DalvikValue::make_int(500));
        // The LayerDrawable receiver + the Drawable[] arg (filled-new-array
        // convention: __array_length__ + array[i] ref fields).
        uint32_t ld = heap.allocate("Landroid/graphics/drawable/LayerDrawable;",
                                    0, 0);
        uint32_t arr = heap.allocate("Larray;", 0, 0);
        heap.set_object_field(arr, "__array_length__",
                              DalvikValue::make_int(2));
        heap.set_object_field(arr, "array[0]",
                              DalvikValue::make_object(
                                  d1, "Landroid/graphics/drawable/Drawable;"));
        heap.set_object_field(arr, "array[1]",
                              DalvikValue::make_object(
                                  d2, "Landroid/graphics/drawable/Drawable;"));
        DalvikValue ctor_out;
        // The S83-B2 §14 capture runs inside the ui_graphics domain — the
        // ctor call is capture-only (falls through), so the bridge result
        // is irrelevant; what matters is the capture + the intrinsic law.
        (void)bridge(engine, "Landroid/graphics/drawable/LayerDrawable;",
                     "<init>", {obj(ld, "Landroid/graphics/drawable/LayerDrawable;"),
                                obj(arr, "Larray;")},
                     ctor_out);
        DalvikValue w, h;
        const bool bw = bridge(
            engine, "Landroid/graphics/drawable/LayerDrawable;",
            "getIntrinsicWidth", {obj(ld, "Landroid/graphics/drawable/LayerDrawable;")}, w);
        const bool bh = bridge(
            engine, "Landroid/graphics/drawable/LayerDrawable;",
            "getIntrinsicHeight", {obj(ld, "Landroid/graphics/drawable/LayerDrawable;")}, h);
        record("955a LayerDrawable intrinsic WIDTH = max(children) "
               "(462 vs 300 → 462; pre-fix: -1)",
               bw && w.type == DalvikType::INT32 && w.int_val == 462,
               bw ? "w=" + std::to_string(w.int_val) : "bridge failed");
        record("955b LayerDrawable intrinsic HEIGHT = max(children) "
               "(462 vs 500 → 500)",
               bh && h.type == DalvikType::INT32 && h.int_val == 500,
               bh ? "h=" + std::to_string(h.int_val) : "bridge failed");
        // A bare drawable (no capture, no dims) still answers the AOSP -1.
        uint32_t bare = heap.allocate(
            "Landroid/graphics/drawable/Drawable;", 0, 0);
        DalvikValue bw2;
        const bool bb = bridge(
            engine, "Landroid/graphics/drawable/Drawable;",
            "getIntrinsicWidth", {obj(bare, "Landroid/graphics/drawable/Drawable;")}, bw2);
        record("955c a bare drawable stays at the AOSP -1 (no fabrication)",
               bb && bw2.type == DalvikType::INT32 && bw2.int_val == -1);
    }

    // ── F-NEW-956: Icon.createWithBitmap ────────────────────────────────
    {
        uint32_t bmp = heap.allocate("Landroid/graphics/Bitmap;", 0, 0);
        heap.set_object_field(bmp, "__bmp_width__", DalvikValue::make_int(462));
        heap.set_object_field(bmp, "__bmp_height__", DalvikValue::make_int(462));
        DalvikValue out;
        const bool b = bridge(
            engine, "Landroid/graphics/drawable/Icon;", "createWithBitmap",
            {DalvikValue::make_object(bmp, "Landroid/graphics/Bitmap;")}, out);
        bool bound = false;
        if (b && out.type == DalvikType::OBJECT_REF && out.object_id != 0) {
            auto f = heap.get_object_field(out.object_id, "mBitmap");
            bound = f.has_value() && f->type == DalvikType::OBJECT_REF &&
                    f->object_id == bmp;
        }
        record("956a createWithBitmap answers a NON-NULL Icon (pre-fix: the "
               "S186I NULL → Kotlin null-check NPE)",
               b && out.type == DalvikType::OBJECT_REF &&
                   out.object_id != 0,
               b ? "icon o" + std::to_string(out.object_id)
                 : "bridge failed");
        record("956b the Icon carries the bitmap (mBitmap bound)", bound);
    }

    std::cout << "== m56_wallpaper_icon result: pass=" << g_pass
              << " fail=" << g_fail << " ==\n";
    return g_fail == 0 ? 0 : 1;
}
