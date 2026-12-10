// s39_activity_title_law_test.cpp — F-NEW-875 (S39, #599) focused battery:
// the AOSP Activity-title initialization law.
//
// The law (AOSP ActivityThread.performLaunchActivity):
//   CharSequence title = activityInfo.loadLabel(pm);   // component label,
//   activity.attach(..., title, ...);                  //   else the
//   // → Activity.mTitle = title                        application label
//
// CPU Stats #599 evidence: the R8-inlined setSupportActionBar chain inside
// PreviewActivity.onCreate reads Activity.getTitle() and passes it to the
// ToolbarWidgetWrapper ctor; the engine answered "" (the ViewShadow
// user-class catch-all claimed the obfuscated AppCompatActivity Le/i and
// its WebView getTitle branch returned web_title=""), so the Toolbar never
// received the "CPU Stats" title.
//
// Rows:
//   M1-M4  the manifest capture (the pinned cpustats AXML fixture): every
//          <activity android:label> REFERENCE lands on its ActivityInfo
//          record (label_resid = the identity) — PreviewActivity
//          @0x7f0e003e, ConfigActivity @0x7f0e003d, AboutActivity
//          @0x7f0e003c, and the <application android:label> @0x7f0e001d;
//   M5     an activity WITHOUT a label keeps label_resid == 0 (the
//          loadLabel fallback tail applies — never invented);
//   A1     ActivityShadow.getTitle on a title-less activity object answers
//          "" (the AOSP mTitle default);
//   A2     set_activity_title (the engine-side loadLabel store) serves
//          getTitle afterwards;
//   A3     setTitle(CharSequence) through the DISPATCH seam overwrites
//          (AOSP Activity.setTitle — the toolbar/actionbar update path);
//   A4     per-object keying: a second activity object's title never
//          leaks into the first (attach law keyed by heap oid);
//   V1     ViewShadow.getTitle on a NON-node receiver falls through
//          (not_handled) so the C013 hierarchy walk can continue to
//          android/app/Activity — the exact CPU Stats Le/i face;
//   V2     a REAL view node with a web_title still answers it (the
//          WebView.getTitle contract is unchanged by the narrowing).
//
// Exit 0 iff all rows PASS. Usage: s39_activity_title_law_test
#include "../src/apk/manifest_reader.h"
#include "../src/dex/dalvik_engine_impl.h"
#include "../src/dex/dex_parser.h"
#include "../src/framework/shadow_registry.h"
#include "../src/framework/android_shadows.h"
#include "../src/framework/heap_adapter.h"
#include "s39_activity_title_bytes.h"

#include <cstdio>
#include <string>
#include <vector>

using miniandroid::dalvik::DalvikExecutionEngine;
using miniandroid::dalvik::DalvikValue;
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

static std::string out_string(const DalvikValue& v) {
    using miniandroid::dalvik::DalvikType;
    if (v.type != DalvikType::OBJECT_REF && v.type != DalvikType::STRING_REF)
        return "<not-obj>";
    return v.string_val.empty() ? std::string(v.class_desc.c_str())
                                : std::string(v.string_val.c_str());
}

int main() {
    std::cout << "== s39_activity_title_law (F-NEW-875, #599) ==\n";

    // ── M rows: the manifest capture on the pinned AXML fixture ──────
    {
        miniandroid::apk::ManifestReader mr;
        std::vector<uint8_t> mf(kS39Manifest,
                                kS39Manifest + kS39Manifest_size);
        miniandroid::apk::ManifestInfo mi = mr.parse(mf);

        const miniandroid::apk::ManifestInfo::ActivityInfo* prev = nullptr;
        const miniandroid::apk::ManifestInfo::ActivityInfo* cfg = nullptr;
        const miniandroid::apk::ManifestInfo::ActivityInfo* about = nullptr;
        for (const auto& a : mi.activities) {
            if (a.name.find("PreviewActivity") != std::string::npos) prev = &a;
            else if (a.name.find("ConfigActivity") != std::string::npos) cfg = &a;
            else if (a.name.find("AboutActivity") != std::string::npos) about = &a;
        }
        record("m1_preview_activity_label_resid",
               prev && prev->label_resid == 0x7F0E003E,
               prev ? ("label_resid=0x" + [&]{ char b[16]; std::snprintf(
                   b, sizeof b, "%x", prev->label_resid); return std::string(b); }())
                    : std::string("no PreviewActivity"));
        record("m2_config_activity_label_resid",
               cfg && cfg->label_resid == 0x7F0E003D,
               cfg ? "captured" : "no ConfigActivity");
        record("m3_about_activity_label_resid",
               about && about->label_resid == 0x7F0E003C,
               about ? "captured" : "no AboutActivity");
        record("m4_application_label_resid",
               mi.application_label_resid == 0x7F0E001D,
               "application_label_resid=0x" + [&]{ char b[16];
                   std::snprintf(b, sizeof b, "%x",
                                 mi.application_label_resid);
                   return std::string(b); }());
        // M5: the loadLabel fallback tail — a label-less activity (or the
        // absence of any) keeps the field at 0; the law then falls to the
        // application label, never an invented value. The fixture manifest
        // declares three labeled activities; the honest absence face is
        // the 0 default on a synthetic record.
        miniandroid::apk::ManifestInfo::ActivityInfo unlabeled;
        record("m5_unlabeled_activity_defaults_zero",
               unlabeled.label_resid == 0 &&
                   unlabeled.non_localized_label.empty() &&
                   unlabeled.label_ref.empty(),
               "0/empty/empty — the fallback tail applies");
    }

    // ── A + V rows: the shadow seam (registry dispatch) ───────────────
    DalvikExecutionEngine engine;
    engine.config_.trace_cap = 4000;
    // the synthetic DEX class chain: the obfuscated appcompat activity
    // (the exact CPU Stats face) + the framework Activity edge.
    {
        static miniandroid::dex::DexReport rep;
        miniandroid::dex::ClassInfo c1;
        c1.name = "Ljp/takke/cpustats/PreviewActivity;";
        c1.superclass_name = "Le/i;";
        rep.classes.push_back(c1);
        miniandroid::dex::ClassInfo c2;
        c2.name = "Le/i;";
        c2.superclass_name = "Landroid/app/Activity;";
        rep.classes.push_back(c2);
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

    flw::ActivityShadow* as = registry.find_as<flw::ActivityShadow>();
    flw::ViewShadow* vs = registry.find_as<flw::ViewShadow>();
    record("setup_shadows_present", as != nullptr && vs != nullptr,
           "ActivityShadow + ViewShadow registered");

    uint32_t act_oid = heap.allocate(
        "Ljp/takke/cpustats/PreviewActivity;", 0, 0);
    DalvikValue out;

    // A1: getTitle on a title-less activity → "" (the AOSP mTitle default)
    {
        bool ok = bridge(engine, "Landroid/app/Activity;", "getTitle",
                         {DalvikValue::make_object(
                             act_oid, "Ljp/takke/cpustats/PreviewActivity;")},
                         out);
        std::string s = ok ? out_string(out) : "<not-handled>";
        record("a1_gettitle_default_empty", ok && s.empty(),
               "getTitle() -> \"" + s + "\"");
    }

    // A2: the engine-side loadLabel store serves getTitle
    {
        if (as) as->set_activity_title(act_oid, "CPU Stats");
        bool ok = bridge(engine, "Landroid/app/Activity;", "getTitle",
                         {DalvikValue::make_object(
                             act_oid, "Ljp/takke/cpustats/PreviewActivity;")},
                         out);
        std::string s = ok ? out_string(out) : "<not-handled>";
        record("a2_loadlabel_store_serves_gettitle",
               ok && s == "CPU Stats",
               "getTitle() -> \"" + s + "\"");
    }

    // A3: setTitle(CharSequence) through the dispatch seam overwrites
    {
        DalvikValue arg = DalvikValue::make_object(0, "Ljava/lang/CharSequence;");
        arg.string_val = "CPU Stats (updated)";
        bool ok = bridge(engine, "Landroid/app/Activity;", "setTitle",
                         {DalvikValue::make_object(
                              act_oid, "Ljp/takke/cpustats/PreviewActivity;"),
                          arg},
                         out);
        std::string s;
        if (as) s = as->activity_title(act_oid);
        record("a3_settitle_overwrites", ok && s == "CPU Stats (updated)",
               "stored title \"" + s + "\"");
    }

    // A4: per-object keying — a second activity's title never leaks
    {
        uint32_t act2 = heap.allocate("Ljp/takke/cpustats/AboutActivity;", 0, 0);
        if (as) as->set_activity_title(act2, "About");
        std::string t1 = as ? as->activity_title(act_oid) : "<none>";
        std::string t2 = as ? as->activity_title(act2) : "<none>";
        record("a4_per_object_keying",
               t1 == "CPU Stats (updated)" && t2 == "About",
               "act1 \"" + t1 + "\" act2 \"" + t2 + "\"");
    }

    // V1: ViewShadow.getTitle on a NON-node receiver falls through
    //     (the exact CPU Stats Le/i face: an Activity object caught by
    //     the user-class catch-all). The BEHAVIORAL proof of the
    //     narrowing: with an Activity title stored, the C013 hierarchy
    //     walk carries the call PAST ViewShadow to ActivityShadow —
    //     getTitle answers the ACTIVITY title (pre-F-NEW-875 the
    //     ViewShadow WebView branch intercepted and answered "").
    {
        uint32_t not_a_view = heap.allocate("Le/i;", 0, 0);
        if (as) as->set_activity_title(not_a_view, "Routed Title");
        bool ok = bridge(engine, "Le/i;", "getTitle",
                         {DalvikValue::make_object(not_a_view, "Le/i;")},
                         out);
        std::string s = ok ? out_string(out) : "<not-handled>";
        record("v1_nonnode_routes_to_activityshadow",
               ok && s == "Routed Title",
               "getTitle() -> \"" + s + "\" (C013: Le/i -> Activity)");
    }

    // V2: a REAL view node with a web_title still answers it (WebView
    //     getTitle unchanged). Node materialization goes through the
    //     dispatch seam (setId — the first View method on the object
    //     creates its node), then the web_title is the loadData product.
    {
        uint32_t wv_oid = heap.allocate("Landroid/webkit/WebView;", 0, 0);
        bool ok = bridge(engine, "Landroid/webkit/WebView;", "setId",
                         {DalvikValue::make_object(
                              wv_oid, "Landroid/webkit/WebView;"),
                          miniandroid::dalvik::DalvikValue::make_int(1)},
                         out);
        flw::ViewShadow::ViewNode* n = vs ? vs->find_node(wv_oid) : nullptr;
        if (n) n->web_title = "Fixture Page";
        bool ok2 = bridge(engine, "Landroid/webkit/WebView;", "getTitle",
                          {DalvikValue::make_object(
                              wv_oid, "Landroid/webkit/WebView;")},
                          out);
        std::string s = ok2 ? out_string(out) : "<not-handled>";
        record("v2_webview_node_title_unchanged",
               ok && n && ok2 && s == "Fixture Page",
               "getTitle() -> \"" + s + "\"");
    }

    std::cout << (g_fail == 0 ? "ALL PASS" : "FAILURES") << ": " << g_pass
              << " passed, " << g_fail << " failed\n";
    return g_fail == 0 ? 0 : 1;
}
