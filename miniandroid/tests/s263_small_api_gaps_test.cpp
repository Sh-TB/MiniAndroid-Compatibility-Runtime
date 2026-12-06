// s263_small_api_gaps_test.cpp — Issue #757 small-API gap family contract
// (wave-2/3 nitty sweep): nine setters that previously fell through to the
// stub tail (REC-MISS silent no-op). Each case drives the REAL dispatch the
// DEX call reaches and asserts the stored state round-trips:
//   setAllCaps / setError(+null clear) / setPaintFlags / setHintTextColor /
//   setLinkTextColor / setImeOptions / setTextAlignment / setSaveEnabled /
//   setClipChildren — plus the AOSP DEFAULTS (save_enabled=clip_children=
//   true; alignment unset=-1) and the no-listener performClick=false
//   (ViewShadow layer; the listener dispatch = the engine-layer arm).
#include "../src/framework/android_shadows.h"
#include <cstdio>
#include <string>

using miniandroid::framework::CallContext;
using miniandroid::framework::CallResult;
using miniandroid::framework::ViewShadow;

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
static void add_bool(CallContext& c, bool v) {
    CallContext::Arg a; a.kind = CallContext::Arg::Kind::BOOL; a.bool_val = v;
    c.args.push_back(a);
}
static void add_int(CallContext& c, int32_t v) {
    CallContext::Arg a; a.kind = CallContext::Arg::Kind::INT; a.int_val = v;
    c.args.push_back(a);
}
static void add_string(CallContext& c, const std::string& v) {
    CallContext::Arg a; a.kind = CallContext::Arg::Kind::STRING; a.string_val = v;
    c.args.push_back(a);
}
static void add_null(CallContext& c) {
    CallContext::Arg a; a.kind = CallContext::Arg::Kind::NULL_REF;
    c.args.push_back(a);
}

int main() {
    std::cout << "== s263_small_api_gaps_contract (issue #757) ==\n";
    ViewShadow vs;

    // ── AOSP defaults BEFORE any setter call ─────────────────────────────
    {
        auto r = vs.dispatch(make_ctx(9001, "getSaveEnabled"));
        record("default getSaveEnabled=true (AOSP)", r.handled && r.bool_val);
        auto q = vs.dispatch(make_ctx(9001, "getClipChildren"));
        record("default getClipChildren=true (AOSP)", q.handled && q.bool_val);
        auto t = vs.dispatch(make_ctx(9001, "getTextAlignment"));
        record("default getTextAlignment=-1 (unset)", t.handled && t.int_val == -1);
    }

    // ── setAllCaps round-trip (no AOSP getter; verified via the node) ────
    {
        CallContext c = make_ctx(9002, "setAllCaps");
        add_bool(c, true);
        auto r = vs.dispatch(c);
        record("setAllCaps handled", r.handled);
        const auto* n = vs.find_node(9002);
        record("all_caps stored true", n && n->all_caps);
        CallContext c2 = make_ctx(9002, "setAllCaps");
        add_bool(c2, false);
        vs.dispatch(c2);
        n = vs.find_node(9002);
        record("all_caps stored false after second set", n && !n->all_caps);
    }

    // ── setError + getError + null clear ─────────────────────────────────
    {
        CallContext c = make_ctx(9003, "setError");
        add_string(c, "Invalid password");
        auto r = vs.dispatch(c);
        record("setError handled", r.handled);
        auto g = vs.dispatch(make_ctx(9003, "getError"));
        record("getError returns the text",
               g.handled && g.string_val == "Invalid password",
               g.string_val);
        CallContext cl = make_ctx(9003, "setError");
        add_null(cl);
        vs.dispatch(cl);
        auto g2 = vs.dispatch(make_ctx(9003, "getError"));
        record("setError(null) clears (AOSP)", g2.handled && g2.string_val.empty());
    }

    // ── setPaintFlags: STRIKE_THRU(0x10)|UNDERLINE(0x8) round-trip ───────
    {
        CallContext c = make_ctx(9004, "setPaintFlags");
        add_int(c, 0x18);
        auto r = vs.dispatch(c);
        auto g = vs.dispatch(make_ctx(9004, "getPaintFlags"));
        record("paint flags 0x18 round-trip",
               r.handled && g.handled && g.int_val == 0x18);
    }

    // ── hint/link colors ─────────────────────────────────────────────────
    {
        CallContext c = make_ctx(9005, "setHintTextColor");
        add_int(c, 0xFF00FF00);
        vs.dispatch(c);
        CallContext c2 = make_ctx(9005, "setLinkTextColor");
        add_int(c2, 0xFF0000FF);
        vs.dispatch(c2);
        const auto* n = vs.find_node(9005);
        record("hint=0xFF00FF00 link=0xFF0000FF stored",
               n && n->hint_text_color == 0xFF00FF00u &&
               n->link_text_color == 0xFF0000FFu);
    }

    // ── setImeOptions / setTextAlignment round-trips ─────────────────────
    {
        CallContext c = make_ctx(9006, "setImeOptions");
        add_int(c, 3);  // IME_ACTION_SEARCH
        vs.dispatch(c);
        auto g = vs.dispatch(make_ctx(9006, "getImeOptions"));
        record("ime options 3 round-trip", g.handled && g.int_val == 3);
        CallContext c2 = make_ctx(9006, "setTextAlignment");
        add_int(c2, 4);  // TEXT_ALIGNMENT_CENTER
        vs.dispatch(c2);
        auto g2 = vs.dispatch(make_ctx(9006, "getTextAlignment"));
        record("text alignment 4 round-trip", g2.handled && g2.int_val == 4);
    }

    // ── setSaveEnabled(false) / setClipChildren(false) ───────────────────
    {
        CallContext c = make_ctx(9007, "setSaveEnabled");
        add_bool(c, false);
        vs.dispatch(c);
        auto g = vs.dispatch(make_ctx(9007, "getSaveEnabled"));
        record("save enabled false round-trip", g.handled && !g.bool_val);
        CallContext c2 = make_ctx(9007, "setClipChildren");
        add_bool(c2, false);
        vs.dispatch(c2);
        auto g2 = vs.dispatch(make_ctx(9007, "getClipChildren"));
        record("clip children false round-trip", g2.handled && !g2.bool_val);
    }

    // ── performClick: the SHADOW layer answers not_handled BY DESIGN —
    // the real arm lives at the engine invoke layer (issue #757; the
    // listener invoke needs the DEX dispatch: dalvik_engine.cpp
    // dispatch_click). This asserts the layering contract; the runtime
    // battery exercises the engine arm end-to-end.
    {
        auto r = vs.dispatch(make_ctx(9008, "performClick"));
        record("performClick shadow-layer not_handled (engine arm owns it)",
               !r.handled);
    }

    // ── #705 BOOLEAN-ARG law at the arm reader: a BOOLEAN-kind arg must
    // NOT no-op an INT-style setter — arg_as_int coerces (DalvikValue's
    // payload is a union; pre-law arms read garbage or no-op'd). ─────────
    {
        CallContext c = make_ctx(9009, "setPaintFlags");
        CallContext::Arg a;
        a.kind = CallContext::Arg::Kind::BOOL;
        a.bool_val = true;
        c.args.push_back(a);
        vs.dispatch(c);
        const auto* n = vs.find_node(9009);
        record("boolean arg → paint flags 1 (no silent no-op)",
               n && n->paint_flags == 1);
    }

    std::cout << "── RESULT: " << g_pass << " passed, " << g_fail
              << " failed ──\n";
    return g_fail == 0 ? 0 : 1;
}
