// s42_default_measure_content_law_test.cpp — F-NEW-880 (S42, #599)
// focused battery: the default-measure CONTENT law at the real dispatch
// seams, with the M69 class-specific semantic validation.
//
// THE LAW (AOSP, per class family — M69 validated against the AOSP
// API-35 measurement contracts):
//   * content-measure families — text carriers (text/hint non-empty),
//     the ImageView/TextView/ProgressBar chains (incl. the appcompat
//     widget edges), and containers with non-GONE children — answer
//     AT_MOST with min(specSize, CONTENT) where content =
//     max(text extent [TextShaper at the node's own text size],
//     family-correct children term) + padding, floored at the
//     F-NEW-448 suggested minimum;
//   * the BASE View contract (View.getDefaultSize) — a bare framework
//     View, a SurfaceView, or a custom View WITHOUT an onMeasure
//     override and without content answers AT_MOST/EXACTLY with the
//     SPEC SIZE and UNSPECIFIED with the suggested minimum;
//   * EXACTLY always answers specSize; ROOT-064 Space and the
//     F-NEW-874 ImageView intrinsic keep their priority and earlier
//     laws; DEX-defined onMeasure overrides always take precedence.
//
// Rows (three live dispatch paths covered independently; the two
// monolith sync copies in dalvik_engine.cpp are not compiled into this
// test binary's DALVIK_SPLIT=1 link and are verified by source sync +
// the production anchor gates):
//   BRIDGE DIRECT SITE (R-NEW-347, dalvik_bridge_domain_ui_graphics):
//   C1/C2 text node answers its REAL shaped text extent;
//   C3 EXACTLY|500 answers 500;
//   C4 UNSPECIFIED answers the suggested minimum (0 here);
//   C5a an EMPTY LinearLayout-family container answers ~0 (content
//      family — AOSP LinearLayout measures its (empty) content, not
//      the spec size);
//   C5b a BARE framework View answers AT_MOST|1080 with 1080 — the
//      AOSP base getDefaultSize contract RESTORED (the M68 universal
//      content law wrongly answered ~0);
//   C5c a custom View without an onMeasure override (Lp/z; → View)
//      keeps the base contract on all three modes;
//   C5d the suggested minimum floor (min_width/min_height) answers
//      under UNSPECIFIED;
//   C5e an ImageView-FAMILY node with NO drawable answers ~0 at
//      AT_MOST (content family) and its min_width floor when set;
//   C6 padding adds to the content term;
//   C7 a FrameLayout-family container's content = children max +
//      padding (the AOSP FrameLayout.onMeasure model);
//   C7b a VERTICAL LinearLayout sums children along the height axis
//      (AOSP measureVertical) — NOT the FrameLayout max;
//   C7c a HORIZONTAL LinearLayout sums along the width axis
//      (AOSP measureHorizontal — the orientation unset default);
//   C7d GONE children never contribute; INVISIBLE children DO;
//   C8 a Space node answers the ROOT-064 law (priority preserved);
//   C9 the hint is the fallback text content source;
//   C10 an ImageView with a drawable keeps F-NEW-874 (intrinsic);
//   C11 a written setMeasuredDimension answer survives a later
//      measure() — the DEX/bridge write wins (override precedence);
//   C12 the suggested-minimum floor applies INSIDE the content term
//      for content-family nodes;
//   BRIDGE S109 RECURSIVE CHILD SITE:
//   C13 a measured container measures its REAL children through the
//      dispatch (no manual measured dims): the wrap_content text child
//      gets AT_MOST|parent and answers its text extent, the
//      match_parent child gets EXACTLY|parent, the fixed-lp child gets
//      EXACTLY|fixed, the GONE child is never measured — correct
//      ordering (parent first) and parent→child MeasureSpec
//      propagation;
//   SHADOW-LAYER SITE (ViewShadow "measure" arm, android_shadows.cpp):
//   S1 a bare framework View answers specSize at AT_MOST (base law);
//   S2 a text carrier answers its text extent (content law);
//   S3 an AppCompatImageView-class node (the new framework-table
//      appcompat edges) answers the content law, not specSize;
//   S4 UNSPECIFIED answers the suggested minimum.
//
// Exit 0 iff all rows PASS. Usage: s42_default_measure_content_law_test
#include "../src/dex/dalvik_engine_impl.h"
#include "../src/dex/dex_parser.h"
#include "../src/framework/shadow_registry.h"
#include "../src/framework/android_shadows.h"
#include "../src/framework/heap_adapter.h"
#include "../src/framework/bitmap_shadow.h"
#include "../src/fonts/text_shaper.h"
#include "s36_layer_decode_bytes.h"

#include <cstdio>
#include <string>
#include <vector>

using miniandroid::dalvik::DalvikExecutionEngine;
using miniandroid::dalvik::DalvikValue;
using miniandroid::dalvik::DalvikType;
namespace flw = miniandroid::framework;
namespace fonts = miniandroid::fonts;
using flw::CallContext;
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
    std::cout << "== s42_default_measure_content_law (F-NEW-880, #599; "
                 "M69 class-specific semantics) ==\n";

    DalvikExecutionEngine engine;
    engine.config_.trace_cap = 4000;
    // A synthetic DEX class chain so the engine carries a dex_report_
    // (the R-NEW-347 measure handler's documented gate) and the class
    // hierarchy index — the same fixture shape s38 uses. No class here
    // defines onMeasure except Lp/om; (the c11 precedence row — its
    // crafted onMeasure body writes setMeasuredDimension itself).
    // ALL method ids are registered BEFORE the first execute_method
    // (the LANE-B/WAVE3 fixture law: the method_resolve_cache_ lane is
    // sized to method_ids.size() at first use — the s271 pattern).
    static miniandroid::dex::DexReport rep;
    using miniandroid::dex::DexMethodId;
    std::vector<DexMethodId> fixture_method_ids;
    std::vector<std::string> fixture_types;
    std::vector<std::string> fixture_strings;
    auto add_type = [&](const std::string& t) -> uint16_t {
        for (size_t i = 0; i < fixture_types.size(); i++)
            if (fixture_types[i] == t) return (uint16_t)i;
        fixture_types.push_back(t);
        return (uint16_t)(fixture_types.size() - 1);
    };
    auto add_str = [&](const std::string& s) -> uint16_t {
        for (size_t i = 0; i < fixture_strings.size(); i++)
            if (fixture_strings[i] == s) return (uint16_t)i;
        fixture_strings.push_back(s);
        return (uint16_t)(fixture_strings.size() - 1);
    };
    const uint16_t m_smd_idx = [&]{
        const uint16_t ci = add_type("Landroid/view/View;");
        const uint16_t ni = add_str("setMeasuredDimension");
        fixture_method_ids.push_back(DexMethodId{ci, 0, ni});
        return (uint16_t)(fixture_method_ids.size() - 1);
    }();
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
        // M69 rows: the base-contract families.
        miniandroid::dex::ClassInfo c4;
        c4.name = "Lp/z;";
        c4.superclass_name = "Landroid/view/View;";
        rep.classes.push_back(c4);
        miniandroid::dex::ClassInfo c5;
        c5.name = "Lp/f;";
        c5.superclass_name = "Landroid/widget/FrameLayout;";
        rep.classes.push_back(c5);
        miniandroid::dex::ClassInfo c6;
        c6.name = "Lp/t;";
        c6.superclass_name = "Landroid/widget/TextView;";
        rep.classes.push_back(c6);
        // c11: Lp/om; — a plain custom View WITH a DEX onMeasure that
        // calls setMeasuredDimension(500, 300) (the precedence row).
        miniandroid::dex::ClassInfo c7;
        c7.name = "Lp/om;";
        c7.superclass_name = "Landroid/view/View;";
        miniandroid::dex::MethodInfo om;
        om.name = "onMeasure";
        om.descriptor = "(II)V";
        om.defining_class = "Lp/om;";
        om.registers_size = 5;
        om.ins_size = 3;
        om.outs_size = 3;
        om.bytecode.push_back((uint16_t)((0u << 8) | 0x14));  // const v0
        om.bytecode.push_back(500);
        om.bytecode.push_back(0);
        om.bytecode.push_back((uint16_t)((1u << 8) | 0x14));  // const v1
        om.bytecode.push_back(300);
        om.bytecode.push_back(0);
        {   // invoke-virtual {v2, v0, v1}, method_idx (35c)
            const uint16_t word0 =
                (uint16_t)((3u << 12) | 0x6Eu);  // argc=3 | INVOKE_VIRTUAL
            const uint16_t word2 =
                (uint16_t)((2u << 0) | (0u << 4) | (1u << 8));
            om.bytecode.push_back(word0);
            om.bytecode.push_back(m_smd_idx);
            om.bytecode.push_back(word2);
        }
        om.bytecode.push_back(0x0E);  // return-void
        om.code_offset = 1;
        c7.virtual_methods.push_back(om);
        rep.classes.push_back(c7);
    }
    rep.method_ids = fixture_method_ids;
    rep.types = fixture_types;
    rep.strings = fixture_strings;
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
    // setter dispatch (setPadding's F-NEW-402 law runs get_or_create_node).
    auto materialize = [&](uint32_t oid, const char* cls) -> bool {
        return bridge(engine, "Landroid/view/View;", "setPadding",
                      {DalvikValue::make_object(oid, cls),
                       DalvikValue::make_int(0), DalvikValue::make_int(0),
                       DalvikValue::make_int(0), DalvikValue::make_int(0)},
                      out);
    };

    // ── C1/C2: a text node answers its REAL shaped extent ──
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
                   "setText/setTextSize did not bind");
        } else {
            record("c0_fixture_text_state", true,
                   "text='" + pre->text + "' text_size_px=40");
        }
    }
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
                   " == shaped extent " + std::to_string(want_w));
        record("c2_text_height_is_block_height",
               ok && n && n->measured_height == want_h && want_h > 0 &&
                   want_h < 1920,
               "measured_h " +
                   std::to_string(n ? n->measured_height : -1) +
                   " == block height " + std::to_string(want_h));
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
                   std::to_string(n ? n->measured_height : -1));
    }
    // ── C4: UNSPECIFIED → the suggested minimum (0 for this node) ──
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
                   " (min_width/min_height both 0)");
    }
    // ── C5a: an EMPTY LinearLayout-family container answers ~0 ──
    // (content family: AOSP LinearLayout.onMeasure measures its —
    // empty — content; min(specSize, ~0) = 0 at AT_MOST. The node is
    // materialized so the ENGINE bridge site claims the measure — its
    // DEX-chain classifier resolves Ll/y; → LinearLayout → ViewGroup;
    // the shadow-layer table cannot resolve app-class chains.)
    {
        uint32_t empty_ll = heap.allocate("Ll/y;", 0, 0);
        materialize(empty_ll, "Ll/y;");
        bool ok = measure(empty_ll, "Ll/y;", kAtMost | 1080, kAtMost | 1920);
        const flw::ViewShadow::ViewNode* n =
            vs ? vs->find_node(empty_ll) : nullptr;
        record("c5a_empty_linear_layout_answers_zero",
               ok && n && n->measured_width == 0 && n->measured_height == 0,
               "measured " +
                   std::to_string(n ? n->measured_width : -1) + "x" +
                   std::to_string(n ? n->measured_height : -1) +
                   " (container family, content=0)");
    }
    // ── C5b: a BARE framework View keeps the AOSP base contract ──
    // (View.getDefaultSize: AT_MOST → specSize — the M68 universal
    // content law wrongly answered ~0; the M69 narrowing restores it.)
    {
        uint32_t bare = heap.allocate("Landroid/view/View;", 0, 0);
        materialize(bare, "Landroid/view/View;");
        bool ok = measure(bare, "Landroid/view/View;", kAtMost | 1080,
                          kAtMost | 1920);
        const flw::ViewShadow::ViewNode* n =
            vs ? vs->find_node(bare) : nullptr;
        record("c5b_bare_framework_view_base_contract",
               ok && n && n->measured_width == 1080 &&
                   n->measured_height == 1920,
               "measured " +
                   std::to_string(n ? n->measured_width : -1) + "x" +
                   std::to_string(n ? n->measured_height : -1) +
                   " (AOSP getDefaultSize: AT_MOST → specSize)");
    }
    // ── C5c: a custom View WITHOUT an onMeasure override keeps the
    // base contract on every mode (the org.billthefarmer.scope family).
    {
        uint32_t custom = heap.allocate("Lp/z;", 0, 0);
        materialize(custom, "Lp/z;");
        bool ok1 = measure(custom, "Lp/z;", kAtMost | 720, kAtMost | 480);
        const flw::ViewShadow::ViewNode* n1 =
            vs ? vs->find_node(custom) : nullptr;
        bool atmost = ok1 && n1 && n1->measured_width == 720 &&
                      n1->measured_height == 480;
        bool ok2 = measure(custom, "Lp/z;", kExactly | 300, kExactly | 200);
        const flw::ViewShadow::ViewNode* n2 =
            vs ? vs->find_node(custom) : nullptr;
        bool exactly = ok2 && n2 && n2->measured_width == 300 &&
                       n2->measured_height == 200;
        bool ok3 = measure(custom, "Lp/z;", kUnspec, kUnspec);
        const flw::ViewShadow::ViewNode* n3 =
            vs ? vs->find_node(custom) : nullptr;
        bool unspec = ok3 && n3 && n3->measured_width == 0 &&
                      n3->measured_height == 0;
        // capture at evaluation time (the node is shared across measures)
        const std::string d1 =
            std::to_string(n1 ? n1->measured_width : -1) + "x" +
            std::to_string(n1 ? n1->measured_height : -1);
        record("c5c_custom_view_keeps_base_contract",
               atmost && exactly && unspec,
               "AT_MOST(" + d1 + ")==720x480 EXACTLY==300x200 "
               "UNSPECIFIED==0x0 (values captured per-pass)");
    }
    // ── C5d: the suggested-minimum floor answers under UNSPECIFIED ──
    // (AOSP View.onMeasure: getDefaultSize(getSuggestedMinimumWidth()…)).
    {
        uint32_t floored = heap.allocate("Lp/z;", 0, 0);
        materialize(floored, "Lp/z;");
        flw::ViewShadow::ViewNode* fn =
            vs ? vs->find_node(floored) : nullptr;
        if (fn) { fn->min_width = 42; fn->min_height = 24; }
        bool ok = measure(floored, "Lp/z;", kUnspec, kUnspec);
        const flw::ViewShadow::ViewNode* n =
            vs ? vs->find_node(floored) : nullptr;
        record("c5d_unspecified_answers_suggested_minimum",
               ok && n && n->measured_width == 42 && n->measured_height == 24,
               "measured " +
                   std::to_string(n ? n->measured_width : -1) + "x" +
                   std::to_string(n ? n->measured_height : -1) +
                   " (min 42x24)");
    }
    // ── C5e: an ImageView-FAMILY node with NO drawable ──
    // (AOSP ImageView.onMeasure with mDrawable==null: desired =
    // suggested minimum ≈ 0 → AT_MOST answers ~0, NOT the spec size.)
    {
        uint32_t noimg = heap.allocate("Ll/x;", 0, 0);
        materialize(noimg, "Ll/x;");
        bool ok = measure(noimg, "Ll/x;", kAtMost | 1080, kAtMost | 1920);
        const flw::ViewShadow::ViewNode* n =
            vs ? vs->find_node(noimg) : nullptr;
        bool zero = ok && n && n->measured_width == 0 &&
                    n->measured_height == 0;
        flw::ViewShadow::ViewNode* fn2 =
            vs ? vs->find_node(noimg) : nullptr;
        if (fn2) fn2->min_width = 64;
        bool ok2 = measure(noimg, "Ll/x;", kAtMost | 1080, kAtMost | 1920);
        const flw::ViewShadow::ViewNode* n2 =
            vs ? vs->find_node(noimg) : nullptr;
        bool floored = ok2 && n2 && n2->measured_width == 64;
        record("c5e_imageview_no_drawable_content_family",
               zero && floored,
               "no-drawable AT_MOST→" +
                   std::to_string(n ? n->measured_width : -1) + "x" +
                   std::to_string(n ? n->measured_height : -1) +
                   ", min_width 64 → " +
                   std::to_string(n2 ? n2->measured_width : -1));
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
                   " == extent + padding 20x16");
    }
    // ── C7: the FrameLayout model — children max + padding ──
    {
        uint32_t box = heap.allocate("Lp/f;", 0, 0);
        uint32_t kid_a = heap.allocate("Lp/z;", 0, 0);
        uint32_t kid_b = heap.allocate("Lp/z;", 0, 0);
        materialize(box, "Lp/f;");
        materialize(kid_a, "Lp/z;");
        materialize(kid_b, "Lp/z;");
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
        bool ok = measure(box, "Lp/f;", kAtMost | 1080, kAtMost | 1920);
        const flw::ViewShadow::ViewNode* n =
            vs ? vs->find_node(box) : nullptr;
        record("c7_framelayout_children_max",
               fixture && ok && n && n->measured_width == 240 + 10 &&
                   n->measured_height == 150 + 10,
               "measured " +
                   std::to_string(n ? n->measured_width : -1) + "x" +
                   std::to_string(n ? n->measured_height : -1) +
                   " == children max 240x150 + padding 10x10");
    }
    // ── C7b: VERTICAL LinearLayout sums along the height axis ──
    // (AOSP LinearLayout.measureVertical — NOT the FrameLayout max).
    {
        uint32_t box = heap.allocate("Ll/y;", 0, 0);
        uint32_t kid_a = heap.allocate("Lp/z;", 0, 0);
        uint32_t kid_b = heap.allocate("Lp/z;", 0, 0);
        materialize(box, "Ll/y;");
        materialize(kid_a, "Lp/z;");
        materialize(kid_b, "Lp/z;");
        flw::ViewShadow::ViewNode* bn = vs ? vs->find_node(box) : nullptr;
        flw::ViewShadow::ViewNode* ka = vs ? vs->find_node(kid_a) : nullptr;
        flw::ViewShadow::ViewNode* kb = vs ? vs->find_node(kid_b) : nullptr;
        bool fixture = bn && ka && kb;
        if (fixture) {
            bn->orientation = 1;  // VERTICAL (EXP-095)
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
        record("c7b_vertical_linearlayout_sums_height",
               fixture && ok && n && n->measured_width == 240 + 10 &&
                   n->measured_height == 80 + 150 + 10,
               "measured " +
                   std::to_string(n ? n->measured_width : -1) + "x" +
                   std::to_string(n ? n->measured_height : -1) +
                   " == max 240 + padding 10 wide, SUM 80+150 + 10 high");
    }
    // ── C7c: HORIZONTAL LinearLayout sums along the width axis ──
    // (AOSP measureHorizontal; orientation unset defaults horizontal.)
    {
        uint32_t box = heap.allocate("Ll/y;", 0, 0);
        uint32_t kid_a = heap.allocate("Lp/z;", 0, 0);
        uint32_t kid_b = heap.allocate("Lp/z;", 0, 0);
        materialize(box, "Ll/y;");
        materialize(kid_a, "Lp/z;");
        materialize(kid_b, "Lp/z;");
        flw::ViewShadow::ViewNode* bn = vs ? vs->find_node(box) : nullptr;
        flw::ViewShadow::ViewNode* ka = vs ? vs->find_node(kid_a) : nullptr;
        flw::ViewShadow::ViewNode* kb = vs ? vs->find_node(kid_b) : nullptr;
        bool fixture = bn && ka && kb;
        if (fixture) {
            bn->orientation = 0;  // HORIZONTAL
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
        record("c7c_horizontal_linearlayout_sums_width",
               fixture && ok && n && n->measured_width == 240 + 180 + 10 &&
                   n->measured_height == 150 + 10,
               "measured " +
                   std::to_string(n ? n->measured_width : -1) + "x" +
                   std::to_string(n ? n->measured_height : -1) +
                   " == SUM 240+180 + 10 wide, max 150 + 10 high");
    }
    // ── C7d: GONE children never contribute; INVISIBLE children DO ──
    {
        uint32_t box = heap.allocate("Lp/f;", 0, 0);
        uint32_t vis = heap.allocate("Lp/z;", 0, 0);
        uint32_t gone = heap.allocate("Lp/z;", 0, 0);
        uint32_t invis = heap.allocate("Lp/z;", 0, 0);
        materialize(box, "Lp/f;");
        materialize(vis, "Lp/z;");
        materialize(gone, "Lp/z;");
        materialize(invis, "Lp/z;");
        flw::ViewShadow::ViewNode* bn = vs ? vs->find_node(box) : nullptr;
        flw::ViewShadow::ViewNode* vn = vs ? vs->find_node(vis) : nullptr;
        flw::ViewShadow::ViewNode* gn = vs ? vs->find_node(gone) : nullptr;
        flw::ViewShadow::ViewNode* in2 = vs ? vs->find_node(invis) : nullptr;
        bool fixture = bn && vn && gn && in2;
        if (fixture) {
            vn->measured_width = 200; vn->measured_height = 60;
            gn->measured_width = 300; gn->measured_height = 70;
            gn->visibility = 8;   // GONE
            in2->measured_width = 250; in2->measured_height = 90;
            in2->visibility = 4;  // INVISIBLE
            bn->children.push_back(vis);
            bn->children.push_back(gone);
            bn->children.push_back(invis);
        }
        bool ok = measure(box, "Lp/f;", kAtMost | 1080, kAtMost | 1920);
        const flw::ViewShadow::ViewNode* n =
            vs ? vs->find_node(box) : nullptr;
        record("c7d_gone_excluded_invisible_included",
               fixture && ok && n && n->measured_width == 250 &&
                   n->measured_height == 90,
               "measured " +
                   std::to_string(n ? n->measured_width : -1) + "x" +
                   std::to_string(n ? n->measured_height : -1) +
                   " == INVISIBLE child 250x90 (GONE 300x70 excluded)");
    }
    // ── C8: ROOT-064 Space keeps its priority over the content law ──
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
                   " (ROOT-064: AT_MOST → 0 even with text)");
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
    // ── C10: ImageView WITH a drawable keeps F-NEW-874 ──
    // (the s38 fixture bitmap is 10x10; the intrinsic arm runs BEFORE
    // the content law at the same site.)
    {
        std::vector<uint8_t> png(kS36PngRed10, kS36PngRed10 + kS36PngRed10_size);
        uint32_t bmp_oid = flw::BitmapShadow::decode_and_register(
            png, "res/B2.png", heap_adapter.get());
        uint32_t iv_oid = heap.allocate("Ll/x;", 0, 0);
        uint32_t wrap_oid =
            heap.allocate("Landroid/graphics/drawable/Drawable;", 0, 0);
        heap.set_object_field(
            wrap_oid, "bitmap",
            DalvikValue::make_object(bmp_oid, "Landroid/graphics/Bitmap;"));
        bool okd = bridge(engine, "Landroid/widget/ImageButton;",
                          "setImageDrawable",
                          {DalvikValue::make_object(iv_oid, "Ll/x;"),
                           DalvikValue::make_object(
                               wrap_oid,
                               "Landroid/graphics/drawable/Drawable;")},
                          out);
        const flw::ViewShadow::ViewNode* pre =
            vs ? vs->find_node(iv_oid) : nullptr;
        bool routed = okd && pre && pre->image_bitmap_object == bmp_oid;
        bool ok1 = measure(iv_oid, "Ll/x;", kAtMost | 1080, kAtMost | 1080);
        const flw::ViewShadow::ViewNode* n1 =
            vs ? vs->find_node(iv_oid) : nullptr;
        bool atmost = ok1 && n1 && n1->measured_width == 10 &&
                      n1->measured_height == 10;
        bool ok2 = measure(iv_oid, "Ll/x;", kExactly | 147, kExactly | 147);
        const flw::ViewShadow::ViewNode* n2 =
            vs ? vs->find_node(iv_oid) : nullptr;
        bool exactly = ok2 && n2 && n2->measured_width == 147 &&
                       n2->measured_height == 147;
        bool ok3 = measure(iv_oid, "Ll/x;", kUnspec, kUnspec);
        const flw::ViewShadow::ViewNode* n3 =
            vs ? vs->find_node(iv_oid) : nullptr;
        bool unspec = ok3 && n3 && n3->measured_width == 10 &&
                      n3->measured_height == 10;
        record("c10_imageview_with_drawable_keeps_fnew874",
               routed && atmost && exactly && unspec,
               "bitmap routed=" + std::string(routed ? "yes" : "NO") +
                   " AT_MOST→" +
                   std::to_string(n1 ? n1->measured_width : -1) + "x" +
                   std::to_string(n1 ? n1->measured_height : -1) +
                   " EXACTLY→" +
                   std::to_string(n2 ? n2->measured_width : -1) +
                   " UNSPECIFIED→" +
                   std::to_string(n3 ? n3->measured_width : -1) +
                   " (intrinsic 10x10)");
    }
    // ── C11: a DEX onMeasure override takes precedence over the
    // default law ── (the REAL AOSP precedence mechanism: the DEX body
    // runs and calls setMeasuredDimension itself; the default law must
    // then keep that answer. The class + method were registered in the
    // fixture report BEFORE engine init — see the fixture block.)
    {
        uint32_t om_oid = heap.allocate("Lp/om;", 0, 0);
        materialize(om_oid, "Lp/om;");
        bool ok = measure(om_oid, "Lp/om;", kAtMost | 1080, kAtMost | 1920);
        const flw::ViewShadow::ViewNode* n =
            vs ? vs->find_node(om_oid) : nullptr;
        record("c11_dex_onmeasure_precedence",
               ok && n && n->measured_width == 500 &&
                   n->measured_height == 300,
               "measured " +
                   std::to_string(n ? n->measured_width : -1) + "x" +
                   std::to_string(n ? n->measured_height : -1) +
                   " (the DEX onMeasure's 500x300 answer kept under "
                   "AT_MOST|1080 — the default law did not override)");
    }
    // ── C12: the suggested-minimum floor INSIDE the content term ──
    // (a content-family node whose content is 0 but min_width is set —
    // AOSP ImageView/TextView max the desired size against
    // getSuggestedMinimumWidth before resolving against the spec.)
    {
        uint32_t fl = heap.allocate("Ll/x;", 0, 0);
        materialize(fl, "Ll/x;");
        flw::ViewShadow::ViewNode* fn = vs ? vs->find_node(fl) : nullptr;
        if (fn) { fn->min_width = 96; fn->min_height = 48;
                  fn->padding_left = 10; fn->padding_right = 14; }
        bool ok = measure(fl, "Ll/x;", kAtMost | 1080, kAtMost | 1920);
        const flw::ViewShadow::ViewNode* n =
            vs ? vs->find_node(fl) : nullptr;
        record("c12_suggested_min_floor_in_content",
               ok && n && n->measured_width == 96 && n->measured_height == 48,
               "measured " +
                   std::to_string(n ? n->measured_width : -1) + "x" +
                   std::to_string(n ? n->measured_height : -1) +
                   " (content 24+padding < min 96/48 → the floor wins)");
    }
    // ── C13: REAL child measurement through the S109 recursion ──
    // (the C7 family manually pinned children's measured dims; this row
    // proves the actual dispatch: the parent's measure() walks its
    // children, derives each child spec from the PARENT's measured size
    // and the child's LayoutParams (F-NEW-328 lp-source law), and
    // measures each child through the default law — no manual dims.)
    {
        uint32_t box = heap.allocate("Lp/f;", 0, 0);
        uint32_t wrap_kid = heap.allocate("Lp/t;", 0, 0);
        uint32_t match_kid = heap.allocate("Lp/z;", 0, 0);
        uint32_t fixed_kid = heap.allocate("Lp/z;", 0, 0);
        uint32_t gone_kid = heap.allocate("Lp/t;", 0, 0);
        materialize(box, "Lp/f;");
        materialize(wrap_kid, "Lp/t;");
        materialize(match_kid, "Lp/z;");
        materialize(fixed_kid, "Lp/z;");
        materialize(gone_kid, "Lp/t;");
        flw::ViewShadow::ViewNode* bn = vs ? vs->find_node(box) : nullptr;
        flw::ViewShadow::ViewNode* wk = vs ? vs->find_node(wrap_kid) : nullptr;
        flw::ViewShadow::ViewNode* mk = vs ? vs->find_node(match_kid) : nullptr;
        flw::ViewShadow::ViewNode* fk = vs ? vs->find_node(fixed_kid) : nullptr;
        flw::ViewShadow::ViewNode* gk = vs ? vs->find_node(gone_kid) : nullptr;
        bool fixture = bn && wk && mk && fk && gk;
        if (fixture) {
            // the wrap_content TEXT child: measures to its shaped text
            // extent under AT_MOST|parent (the propagation proof — an
            // EXACTLY|parent spec would answer parent's size instead).
            wk->text = kRow; wk->text_size_px = 40.0f;
            wk->lp_width = -2; wk->lp_height = -2;   // WRAP_CONTENT
            // the match_parent child: EXACTLY|parent → parent's size.
            mk->lp_width = -1; mk->lp_height = -1;   // MATCH_PARENT
            // the fixed-lp child: EXACTLY|fixed.
            fk->lp_width = 123; fk->lp_height = 45;
            // the GONE child: never measured (stays 0x0).
            gk->text = kRow; gk->text_size_px = 40.0f;
            gk->lp_width = -2; gk->lp_height = -2;
            gk->visibility = 8;
            bn->children.push_back(wrap_kid);
            bn->children.push_back(match_kid);
            bn->children.push_back(fixed_kid);
            bn->children.push_back(gone_kid);
        }
        // EXACTLY|600x400: the parent answers its spec, THEN the S109
        // recursion measures the children (correct ordering: parent
        // first — the child specs derive from the parent's size).
        bool ok = measure(box, "Lp/f;", kExactly | 600, kExactly | 400);
        const flw::ViewShadow::ViewNode* n =
            vs ? vs->find_node(box) : nullptr;
        const flw::ViewShadow::ViewNode* wk2 =
            vs ? vs->find_node(wrap_kid) : nullptr;
        const flw::ViewShadow::ViewNode* mk2 =
            vs ? vs->find_node(match_kid) : nullptr;
        const flw::ViewShadow::ViewNode* fk2 =
            vs ? vs->find_node(fixed_kid) : nullptr;
        const flw::ViewShadow::ViewNode* gk2 =
            vs ? vs->find_node(gone_kid) : nullptr;
        const bool parent_ok = ok && n && n->measured_width == 600 &&
                               n->measured_height == 400;
        const bool wrap_ok = wk2 && wk2->measured_width == want_w &&
                             wk2->measured_height == want_h &&
                             want_w < 600;
        const bool match_ok = mk2 && mk2->measured_width == 600 &&
                              mk2->measured_height == 400;
        const bool fixed_ok = fk2 && fk2->measured_width == 123 &&
                              fk2->measured_height == 45;
        const bool gone_ok = gk2 && gk2->measured_width == 0 &&
                             gk2->measured_height == 0;
        record("c13_s109_real_child_measurement",
               fixture && parent_ok && wrap_ok && match_ok && fixed_ok &&
                   gone_ok,
               "parent " +
                   std::to_string(n ? n->measured_width : -1) + "x" +
                   std::to_string(n ? n->measured_height : -1) +
                   "; wrap(text) " +
                   std::to_string(wk2 ? wk2->measured_width : -1) + "x" +
                   std::to_string(wk2 ? wk2->measured_height : -1) +
                   "==" + std::to_string(want_w) + "x" +
                   std::to_string(want_h) +
                   "; match " +
                   std::to_string(mk2 ? mk2->measured_width : -1) + "x" +
                   std::to_string(mk2 ? mk2->measured_height : -1) +
                   "; fixed " +
                   std::to_string(fk2 ? fk2->measured_width : -1) + "x" +
                   std::to_string(fk2 ? fk2->measured_height : -1) +
                   "; gone " +
                   std::to_string(gk2 ? gk2->measured_width : -1) + "x" +
                   std::to_string(gk2 ? gk2->measured_height : -1));
    }

    // ════════ SHADOW-LAYER SITE (ViewShadow "measure" arm) ════════
    // Driven through the registry directly — the same dispatch the
    // bridge uses when the R-NEW-347 handler does not claim the call
    // (no pre-existing ViewShadow node for the receiver).
    auto shadow_measure = [&](uint32_t oid, const char* recv_cls,
                              int32_t ws, int32_t hs) -> bool {
        CallContext ctx;
        ctx.class_name = "Landroid/view/View;";
        ctx.method = "measure";
        ctx.descriptor = "(II)V";
        ctx.has_receiver = true;
        ctx.receiver_id = oid;
        ctx.receiver_class = recv_cls;
        CallContext::Arg a1;
        a1.kind = CallContext::Arg::Kind::INT;
        a1.int_val = ws;
        CallContext::Arg a2;
        a2.kind = CallContext::Arg::Kind::INT;
        a2.int_val = hs;
        ctx.args = {a1, a2};
        CallResult r = registry.dispatch(ctx);
        return r.handled;
    };
    // S1: a bare framework View answers specSize at AT_MOST (the base
    // contract restored at the SHADOW site too).
    {
        uint32_t bare = heap.allocate("Landroid/view/View;", 0, 0);
        bool ok = shadow_measure(bare, "Landroid/view/View;",
                                 kAtMost | 1080, kAtMost | 1920);
        const flw::ViewShadow::ViewNode* n =
            vs ? vs->find_node(bare) : nullptr;
        record("s1_shadow_bare_view_base_contract",
               ok && n && n->measured_width == 1080 &&
                   n->measured_height == 1920,
               "measured " +
                   std::to_string(n ? n->measured_width : -1) + "x" +
                   std::to_string(n ? n->measured_height : -1) +
                   " (shadow arm: AT_MOST → specSize)");
    }
    // S2: a text carrier answers its text extent (content law).
    {
        uint32_t tc = heap.allocate("Lp/t;", 0, 0);
        // node materialized WITHOUT a bridge setText (a direct field
        // write keeps the node out of the R-NEW-347 claim path for the
        // NEXT measure — the shadow arm measures it here).
        flw::ViewShadow::ViewNode* tn =
            vs ? vs->get_or_create_node(tc, "Lp/t;") : nullptr;
        if (tn) { tn->text = kRow; tn->text_size_px = 40.0f; }
        bool ok = shadow_measure(tc, "Lp/t;", kAtMost | 1080, kAtMost | 1920);
        const flw::ViewShadow::ViewNode* n =
            vs ? vs->find_node(tc) : nullptr;
        record("s2_shadow_text_carrier_content_law",
               ok && n && n->measured_width == want_w &&
                   n->measured_height == want_h,
               "measured " +
                   std::to_string(n ? n->measured_width : -1) + "x" +
                   std::to_string(n ? n->measured_height : -1) +
                   " == shaped extent (shadow arm)");
    }
    // S3: an AppCompatImageView-class node — the new framework-table
    // appcompat edges — answers the CONTENT law (not specSize).
    {
        uint32_t aciv = heap.allocate(
            "Landroidx/appcompat/widget/AppCompatImageView;", 0, 0);
        bool ok = shadow_measure(
            aciv, "Landroidx/appcompat/widget/AppCompatImageView;",
            kAtMost | 1080, kAtMost | 1920);
        const flw::ViewShadow::ViewNode* n =
            vs ? vs->find_node(aciv) : nullptr;
        record("s3_shadow_appcompat_image_family",
               ok && n && n->measured_width == 0 &&
                   n->measured_height == 0,
               "measured " +
                   std::to_string(n ? n->measured_width : -1) + "x" +
                   std::to_string(n ? n->measured_height : -1) +
                   " (content family via the table edge: no drawable → 0)");
    }
    // S4: UNSPECIFIED answers the suggested minimum at the shadow arm.
    {
        uint32_t sm = heap.allocate("Landroid/view/View;", 0, 0);
        flw::ViewShadow::ViewNode* sn =
            vs ? vs->get_or_create_node(sm, "Landroid/view/View;") : nullptr;
        if (sn) { sn->min_width = 77; sn->min_height = 55; }
        bool ok = shadow_measure(sm, "Landroid/view/View;", kUnspec, kUnspec);
        const flw::ViewShadow::ViewNode* n =
            vs ? vs->find_node(sm) : nullptr;
        record("s4_shadow_unspecified_suggested_minimum",
               ok && n && n->measured_width == 77 && n->measured_height == 55,
               "measured " +
                   std::to_string(n ? n->measured_width : -1) + "x" +
                   std::to_string(n ? n->measured_height : -1) +
                   " (min 77x55)");
    }

    std::cout << (g_fail == 0 ? "ALL PASS" : "FAILURES") << " (" << g_pass
              << "/" << (g_pass + g_fail) << ")\n";
    return g_fail == 0 ? 0 : 1;
}
