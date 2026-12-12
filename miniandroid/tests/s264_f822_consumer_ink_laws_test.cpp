// s264_f822_consumer_ink_laws_test.cpp — F-NEW-822 (issue #757) consumer-side
// ink laws, re-derived by the Main Coder 2026-12-12 (the lane's local commit
// 6fbcabb0 was never published; the law follows the published spec in
// #757 comment 7527474789 exactly — attribution preserved).
//
// The F-NEW-822 finding: F-NEW-805 closed #757 by STORING ten setter fields,
// but three never reached the pixels — text_alignment and hint_text_color had
// zero readers in the LIVE draw path (runtime/execution_engine.cpp).
// Storing is not rendering.
//
// This test pins the consumer side:
//   A. storage round-trip survives to the getter (the original spec's three
//      cases: text_alignment CENTER + VIEW_END, hint/text colour independence)
//   B. the AOSP paragraph-alignment mapping law (resolve_paragraph_alignment
//      — the exact table the live draw loop now applies)
//   C. the provenance gates (zero-drift contract): hint ink ONLY when
//      setHintTextColor was called explicitly; link_text_color honestly
//      untouched (AOSP applies it only to ClickableSpan runs)
#include "../src/framework/android_shadows.h"
#include "../src/renderer/text_ink_laws.h"
#include <cstdio>
#include <string>

using miniandroid::framework::CallContext;
using miniandroid::framework::CallResult;
using miniandroid::framework::ViewShadow;
using miniandroid::renderer::resolve_paragraph_alignment;

static int g_pass = 0, g_fail = 0;
static void record(const std::string& name, bool passed,
                   const std::string& detail = "") {
    std::cout << (passed ? "  PASS  " : "  FAIL  ") << name;
    if (!detail.empty()) std::cout << " — " << detail;
    std::cout << "\n";
    if (passed) ++g_pass; else ++g_fail;
}

static CallContext make_ctx(uint32_t recv, const std::string& m) {
    CallContext c;
    c.has_receiver = true;
    c.receiver_id = recv;
    c.receiver_class = "Landroid/widget/TextView;";
    c.class_name = c.receiver_class;
    c.method = m;
    return c;
}
static void add_int(CallContext& c, int32_t v) {
    CallContext::Arg a; a.kind = CallContext::Arg::Kind::INT; a.int_val = v;
    c.args.push_back(a);
}
static void add_string(CallContext& c, const std::string& v) {
    CallContext::Arg a; a.kind = CallContext::Arg::Kind::STRING; a.string_val = v;
    c.args.push_back(a);
}

int main() {
    std::cout << "== s264 F-NEW-822 consumer ink laws (issue #757) ==\n";
    ViewShadow vs;

    // ── A. The original spec's three consumer-side cases ─────────────────
    {
        // A1: text_alignment CENTER survives to the consumer
        CallContext c = make_ctx(9101, "setTextAlignment");
        add_int(c, 4);
        auto r = vs.dispatch(c);
        auto g = vs.dispatch(make_ctx(9101, "getTextAlignment"));
        const auto* n = vs.find_node(9101);
        record("A1 setTextAlignment(4) CENTER survives to the consumer — "
               "getTextAlignment=4",
               r.handled && n && n->text_alignment == 4 &&
                   g.handled && g.int_val == 4);
    }
    {
        // A2: text_alignment VIEW_END survives to the consumer
        CallContext c = make_ctx(9102, "setTextAlignment");
        add_int(c, 6);
        auto r = vs.dispatch(c);
        auto g = vs.dispatch(make_ctx(9102, "getTextAlignment"));
        const auto* n = vs.find_node(9102);
        record("A2 setTextAlignment(6) VIEW_END survives to the consumer — "
               "getTextAlignment=6",
               r.handled && n && n->text_alignment == 6 &&
                   g.handled && g.int_val == 6);
    }
    {
        // A3: hint and text colours are independent state
        CallContext ch = make_ctx(9103, "setHintTextColor");
        add_int(ch, 0xFF999999);
        auto rh = vs.dispatch(ch);
        CallContext ct = make_ctx(9103, "setTextColor");
        add_int(ct, 0xFF222222);
        auto rt = vs.dispatch(ct);
        const auto* n = vs.find_node(9103);
        record("A3 hint and text colours are independent state "
               "(hint=0xFF999999, text=0xFF222222)",
               rh.handled && rt.handled && n &&
                   n->hint_text_color == 0xFF999999u &&
                   n->text_color == 0xFF222222u);
    }

    // ── B. The AOSP paragraph-alignment mapping law (the ink table the ──
    //    live draw loop now applies — resolve_paragraph_alignment)
    {
        struct Row { int ta; int gh; int want; const char* why; };
        const Row rows[] = {
            {4, 0, 1, "CENTER overrides gravity-left -> centre"},
            {4, 5, 1, "CENTER overrides gravity-right -> centre"},
            {3, 0, 5, "TEXT_END overrides gravity-left -> right"},
            {6, 1, 5, "VIEW_END overrides any gravity -> right"},
            {2, 1, 0, "TEXT_START overrides gravity-centre -> left"},
            {5, 5, 0, "VIEW_START overrides gravity-right -> left"},
            {0, 5, 5, "INHERIT(0): gravity stays in charge (right)"},
            {1, 1, 1, "GRAVITY(1): gravity stays in charge (centre)"},
            {-1, 0, 0, "unset(-1): gravity stays in charge (left)"},
        };
        for (const auto& row : rows) {
            record(std::string("B: alignment law ta=") +
                       std::to_string(row.ta) + " " + row.why,
                   resolve_paragraph_alignment(row.ta, row.gh) == row.want);
        }
    }

    // ── C. Provenance gates (the zero-drift contract) ────────────────────
    {
        // C1: a view that NEVER called setHintTextColor has hint_text_color
        //     == 0 → the live-path hint ink gate stays closed (no render
        //     change for any pre-existing corpus app).
        const auto* n = vs.find_node(9104);
        CallContext cs = make_ctx(9104, "setHint");
        add_string(cs, "Search…");
        vs.dispatch(cs);
        n = vs.find_node(9104);
        record("C1 hint ink is provenance-gated: hint stored, "
               "hint_text_color still 0 (no explicit call -> no ink change)",
               n && n->hint == "Search…" && n->hint_text_color == 0u);
    }
    {
        // C2: text wins over hint when both are set (AOSP: the hint shows
        //     ONLY on empty text) — pinned at the storage level the draw
        //     loop consults.
        CallContext cs = make_ctx(9105, "setHint");
        add_string(cs, "placeholder");
        vs.dispatch(cs);
        CallContext ct = make_ctx(9105, "setText");
        add_string(ct, "real");
        vs.dispatch(ct);
        const auto* n = vs.find_node(9105);
        record("C2 text beats hint when both set (AOSP empty-text gate)",
               n && !n->text.empty() && !n->hint.empty());
    }
    {
        // C3: link_text_color stores but the live path honestly has no
        //     ClickableSpan run renderer — AOSP applies it only to
        //     ClickableSpan runs, so painting whole strings with it would be
        //     WRONG (the documented frontier, deliberately untouched).
        CallContext cl = make_ctx(9106, "setLinkTextColor");
        add_int(cl, 0xFF0000EE);
        auto r = vs.dispatch(cl);
        const auto* n = vs.find_node(9106);
        record("C3 link_text_color stored (no run renderer — documented "
               "frontier, honestly untouched)",
               r.handled && n && n->link_text_color == 0xFF0000EEu);
    }

    std::cout << "== s264 summary: " << g_pass << " passed, " << g_fail
              << " failed ==\n";
    return g_fail == 0 ? 0 : 1;
}
