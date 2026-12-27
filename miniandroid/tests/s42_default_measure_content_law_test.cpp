// s42_default_measure_content_law_test.cpp — F-NEW-880 (S42, #599)
// focused battery: the default-measure CONTENT law at the real dispatch
// seam (bridge_to_api "measure" — the R-NEW-347 default-measure site).
//
// THE LAW (AOSP View.onMeasure -> resolveSize): a node without a DEX
// onMeasure override answers AT_MOST with min(specSize, CONTENT) where
// content = max(text extent [TextShaper at the node's own text size],
// direct children's measured max) + padding. EXACTLY / UNSPECIFIED /
// ROOT-064 Space / F-NEW-874 intrinsic keep their earlier laws.
//
// Rows:
//   C1 text node under AT_MOST|1080 answers its REAL shaped text
//      extent (== fonts::layout_text width — the single source of
//      truth with the draw path), never the 1080 bound;
//   C2 the same node's height answers the shaped block height, never
//      the AT_MOST|1920 bound;
//   C3 EXACTLY|500 still answers 500 (the parent's command wins);
//   C4 UNSPECIFIED answers the suggested minimum (0) — unchanged arm;
//   C5 a contentless plain view (no text/children/padding) under
//      AT_MOST|1080 answers 0 — the superseded bound-taking arm
//      answered 1080 (the #599 CPU Stats pre-gather root);
//   C6 padding adds to the content term (AOSP getSuggestedMinimum);
//   C7 a container-ish node's content = direct children's measured
//      max + padding (FrameLayout-family content model);
//   C8 a Space node still answers the ROOT-064 law (AT_MOST → 0),
//      NOT the content law — the priority order is preserved;
//   C9 the hint is the fallback text content source (measure_node
//      leaf law) — a hint-only node answers its hint extent.
//
// Exit 0 iff all rows PASS. Usage: s42_default_measure_content_law_test
#include "../src/dex/dalvik_engine_impl.h"
#include "../src/dex/dex_parser.h"
#include "../src/framework/shadow_registry.h"
#include "../src/framework/android_shadows.h"
#include "../src/framework/heap_adapter.h"
#include "../src/fonts/text_shaper.h"

#include <cstdio>
#include <string>
#include <vector>

using miniandroid::dalvik::DalvikExecutionEngine;
using miniandroid::dalvik::DalvikValue;
using miniandroid::dalvik::DalvikType;
namespace flw = miniandroid::framework;
namespace fonts = miniandroid::fonts;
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
    std::cout << "== s42_default_measure_content_law (F-NEW-880, #599) ==\n";

    DalvikExecutionEngine engine;
    engine.config_.trace_cap = 4000;
    // A synthetic DEX class chain so the engine carries a dex_report_
    // (the R-NEW-347 measure handler's documented gate) and the class
    // hierarchy index — the same fixture shape s38 uses. No class here
    // defines onMeasure: every measure() call exercises the DEFAULT law.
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
    flw::ViewShadow* vs = registry.find_as<flw::ViewShadow>();
    DalvikValue out;

    auto measure = [&](uint32_t oid, const char* cls, int32_t ws,
                       int32_t hs) -> bool {
        return bridge(engine, "Landroid/view/View;", "measure",
                      {DalvikValue::make_object(oid, cls),
                       DalvikValue::make_int(ws),
                       DalvikValue::make_int(hs)},
                      out);
    };
    const int32_t kAtMost = (int32_t)0x80000000u;
    const int32_t kExactly = (int32_t)0x40000000u;
    const int32_t kUnspec = (int32_t)0x00000000u;

    // Node materializer: ViewShadow nodes are created lazily by the
    // setter dispatch (setPadding's F-NEW-402 law runs get_or_create_node)
    // — a fresh heap object has NO node until a setter or the shadow
    // measure arm makes one. Fixture nodes are materialized explicitly so
    // each row exercises the intended dispatch site.
    auto materialize = [&](uint32_t oid, const char* cls) -> bool {
        return bridge(engine, "Landroid/view/View;", "setPadding",
                      {DalvikValue::make_object(oid, cls),
                       DalvikValue::make_int(0), DalvikValue::make_int(0),
                       DalvikValue::make_int(0), DalvikValue::make_int(0)},
                      out);
    };

    // ── C1/C2: a text node answers its REAL shaped extent ──
    // setTextSize(COMPLEX_UNIT_PX=0, 40) → text_size_px = 40 exactly
    // (the SP form would apply the 2.625 density scale).
    const std::string kRow = "CPU 0: 12%";
    uint32_t text_oid = heap.allocate("Ll/x;", 0, 0);
    {
        bool ok2 = bridge(engine, "Landroid/widget/TextView;", "setTextSize",
                          {DalvikValue::make_object(text_oid, "Ll/x;"),
                           DalvikValue::make_int(0),
                           DalvikValue::make_float(40.0f)}, out);
        bool ok = bridge(engine, "Landroid/widget/TextView;", "setText",
                         {DalvikValue::make_object(text_oid, "Ll/x;"),
                          DalvikValue::make_string(kRow, 1)}, out);
        const flw::ViewShadow::ViewNode* pre =
            vs ? vs->find_node(text_oid) : nullptr;
        if (!ok || !ok2 || !pre || pre->text != kRow ||
            pre->text_size_px != 40.0f) {
            record("c0_fixture_text_state", false,
                   "setText/setTextSize did not bind (text='" +
                       (pre ? pre->text : std::string("<none>")) +
                       "' ts=" +
                       std::to_string(pre ? pre->text_size_px : -1.f) + ")");
        } else {
            record("c0_fixture_text_state", true,
                   "text='" + pre->text + "' text_size_px=40");
        }
    }
    // the expected extent: the SAME shaper call the law uses
    const fonts::TextLayout lay =
        fonts::layout_text(kRow, 40.0f, false, 0.f, 0, fonts::FACE_SYSTEM);
    const int want_w = (int)std::ceil(lay.max_line_width);
    const int want_h = (int)std::ceil(lay.block_height());
    {
        bool ok = measure(text_oid, "Ll/x;", kAtMost | 1080, kAtMost | 1920);
        const flw::ViewShadow::ViewNode* n =
            vs ? vs->find_node(text_oid) : nullptr;
        record("c1_text_content_caps_atmost",
               ok && n && n->measured_width == want_w && want_w > 0 &&
                   want_w < 1080,
               "measured_w " +
                   std::to_string(n ? n->measured_width : -1) +
                   " == shaped extent " + std::to_string(want_w) +
                   " (was the 1080 bound pre-law)");
        record("c2_text_height_is_block_height",
               ok && n && n->measured_height == want_h && want_h > 0 &&
                   want_h < 1920,
               "measured_h " +
                   std::to_string(n ? n->measured_height : -1) +
                   " == block height " + std::to_string(want_h) +
                   " (was the 1920 bound pre-law)");
    }
    // ── C3: EXACTLY still wins ──
    {
        bool ok = measure(text_oid, "Ll/x;", kExactly | 500, kExactly | 300);
        const flw::ViewShadow::ViewNode* n =
            vs ? vs->find_node(text_oid) : nullptr;
        record("c3_exactly_takes_spec_size",
               ok && n && n->measured_width == 500 &&
                   n->measured_height == 300,
               "measured " +
                   std::to_string(n ? n->measured_width : -1) + "x" +
                   std::to_string(n ? n->measured_height : -1) +
                   " (EXACTLY unchanged)");
    }
    // ── C4: UNSPECIFIED → suggested minimum (0) — unchanged arm ──
    {
        bool ok = measure(text_oid, "Ll/x;", kUnspec, kUnspec);
        const flw::ViewShadow::ViewNode* n =
            vs ? vs->find_node(text_oid) : nullptr;
        record("c4_unspecified_suggested_minimum",
               ok && n && n->measured_width == 0 &&
                   n->measured_height == 0,
               "measured " +
                   std::to_string(n ? n->measured_width : -1) + "x" +
                   std::to_string(n ? n->measured_height : -1) +
                   " (UNSPECIFIED unchanged)");
    }
    // ── C5: the contentless plain view — the superseded bound-taking ──
    {
        uint32_t plain = heap.allocate("Ll/y;", 0, 0);
        bool ok = measure(plain, "Ll/y;", kAtMost | 1080, kAtMost | 1920);
        const flw::ViewShadow::ViewNode* n =
            vs ? vs->find_node(plain) : nullptr;
        record("c5_contentless_view_answers_zero",
               ok && n && n->measured_width == 0 && n->measured_height == 0,
               "measured " +
                   std::to_string(n ? n->measured_width : -1) + "x" +
                   std::to_string(n ? n->measured_height : -1) +
                   " (the superseded bound-taking answered 1080x1920 — "
                   "the #599 CPU Stats pre-gather root)");
    }
    // ── C6: padding adds to the content term ──
    {
        uint32_t padded = heap.allocate("Ll/x;", 0, 0);
        bridge(engine, "Landroid/widget/TextView;", "setTextSize",
               {DalvikValue::make_object(padded, "Ll/x;"),
                DalvikValue::make_int(0),
                DalvikValue::make_float(40.0f)}, out);
        bridge(engine, "Landroid/widget/TextView;", "setText",
               {DalvikValue::make_object(padded, "Ll/x;"),
                DalvikValue::make_string(kRow, 2)}, out);
        flw::ViewShadow::ViewNode* pn =
            vs ? vs->find_node(padded) : nullptr;
        if (pn) { pn->padding_left = 12; pn->padding_right = 8;
                  pn->padding_top = 6; pn->padding_bottom = 10; }
        bool ok = measure(padded, "Ll/x;", kAtMost | 1080, kAtMost | 1920);
        const flw::ViewShadow::ViewNode* n =
            vs ? vs->find_node(padded) : nullptr;
        record("c6_padding_adds_to_content",
               ok && n && n->measured_width == want_w + 20 &&
                   n->measured_height == want_h + 16,
               "measured " +
                   std::to_string(n ? n->measured_width : -1) + "x" +
                   std::to_string(n ? n->measured_height : -1) +
                   " == extent " + std::to_string(want_w) + "x" +
                   std::to_string(want_h) + " + padding 20x16");
    }
    // ── C7: children's measured max is the content term ──
    {
        uint32_t box = heap.allocate("Ll/y;", 0, 0);
        uint32_t kid_a = heap.allocate("Ll/x;", 0, 0);
        uint32_t kid_b = heap.allocate("Ll/x;", 0, 0);
        materialize(box, "Ll/y;");
        materialize(kid_a, "Ll/x;");
        materialize(kid_b, "Ll/x;");
        flw::ViewShadow::ViewNode* bn = vs ? vs->find_node(box) : nullptr;
        flw::ViewShadow::ViewNode* ka = vs ? vs->find_node(kid_a) : nullptr;
        flw::ViewShadow::ViewNode* kb = vs ? vs->find_node(kid_b) : nullptr;
        bool fixture = bn && ka && kb;
        if (fixture) {
            ka->measured_width = 240; ka->measured_height = 80;
            kb->measured_width = 180; kb->measured_height = 150;
            bn->children.push_back(kid_a);
            bn->children.push_back(kid_b);
            bn->padding_left = 4; bn->padding_right = 6;
            bn->padding_top = 2; bn->padding_bottom = 8;
        }
        bool ok = measure(box, "Ll/y;", kAtMost | 1080, kAtMost | 1920);
        const flw::ViewShadow::ViewNode* n =
            vs ? vs->find_node(box) : nullptr;
        record("c7_children_measured_max",
               fixture && ok && n && n->measured_width == 240 + 10 &&
                   n->measured_height == 150 + 10,
               "measured " +
                   std::to_string(n ? n->measured_width : -1) + "x" +
                   std::to_string(n ? n->measured_height : -1) +
                   " == children max 240x150 + padding 10x10");
    }
    // ── C8: ROOT-064 Space keeps its priority over the content law ──
    // (the law matches the node's own class_desc — a REAL Space node)
    {
        uint32_t sp = heap.allocate("Landroid/widget/Space;", 0, 0);
        materialize(sp, "Landroid/widget/Space;");
        flw::ViewShadow::ViewNode* sn = vs ? vs->find_node(sp) : nullptr;
        if (sn) { sn->text = "spaced"; sn->text_size_px = 40.0f; }
        bool ok = measure(sp, "Landroid/widget/Space;", kAtMost | 1080,
                          kAtMost | 1920);
        const flw::ViewShadow::ViewNode* n =
            vs ? vs->find_node(sp) : nullptr;
        record("c8_space_law_priority_kept",
               ok && n && n->measured_width == 0 && n->measured_height == 0,
               "measured " +
                   std::to_string(n ? n->measured_width : -1) + "x" +
                   std::to_string(n ? n->measured_height : -1) +
                   " (ROOT-064: AT_MOST → 0 even with text — the Space "
                   "law runs BEFORE the content law)");
    }
    // ── C9: the hint is the fallback content source ──
    {
        uint32_t hint_oid = heap.allocate("Ll/x;", 0, 0);
        materialize(hint_oid, "Ll/x;");
        flw::ViewShadow::ViewNode* hn =
            vs ? vs->find_node(hint_oid) : nullptr;
        const std::string kHint = "no states recorded";
        if (hn) { hn->hint = kHint; hn->text_size_px = 32.0f; }
        const fonts::TextLayout hlay =
            fonts::layout_text(kHint, 32.0f, false, 0.f, 0,
                               fonts::FACE_SYSTEM);
        const int hw = (int)std::ceil(hlay.max_line_width);
        bool ok = measure(hint_oid, "Ll/x;", kAtMost | 1080, kAtMost | 1920);
        const flw::ViewShadow::ViewNode* n =
            vs ? vs->find_node(hint_oid) : nullptr;
        record("c9_hint_fallback_content",
               ok && n && hw > 0 && n->measured_width == hw,
               "measured_w " +
                   std::to_string(n ? n->measured_width : -1) +
                   " == hint extent " + std::to_string(hw));
    }

    std::cout << (g_fail == 0 ? "ALL PASS" : "FAILURES") << " (" << g_pass
              << "/" << (g_pass + g_fail) << ")\n";
    return g_fail == 0 ? 0 : 1;
}
