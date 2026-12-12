// s83_content_parent_child_law_test.cpp — issue #676 (S83-CONTENT-CHILD):
// the AOSP window content-parent shape law, re-derived by the Main Coder
// 2026-12-12 (the lane's local commit de67485d was never published; the
// law follows the published spec + 14-law test design in the issue).
//
// AOSP PhoneWindow.installDecor builds:
//     DecorView → android.R.id.content (FrameLayout) → inflated root
// The pre-law lazy materialization linked the content parent UNDER the
// inflated root (the inverted shape): findViewById(android.R.id.content).
// getChildAt(0) answered null and the app's child0.setBackgroundColor
// NPE killed onCreate (the simplestopwatch face).
//
// This test drives the REAL registry dispatch (ActivityShadow
// setContentView + findViewById delegation + the ViewShadow tree) and
// asserts the shape from the node graph itself.
#include "../src/framework/shadow_registry.h"
#include "../src/framework/shadow_view.h"
#include "../src/framework/shadow_activity.h"
#include <cstdio>
#include <string>

using miniandroid::framework::ShadowRegistry;
using miniandroid::framework::ViewShadow;
using miniandroid::framework::ActivityShadow;
using miniandroid::framework::CallContext;
using miniandroid::framework::CallResult;

static int g_pass = 0, g_fail = 0;
static void record(const std::string& name, bool passed,
                   const std::string& detail = "") {
    std::cout << (passed ? "  PASS  " : "  FAIL  ") << name;
    if (!detail.empty()) std::cout << " — " << detail;
    std::cout << "\n";
    if (passed) ++g_pass; else ++g_fail;
}

static CallContext mk_ctx(uint32_t recv, const std::string& cls,
                          const std::string& m) {
    CallContext c;
    c.has_receiver = true;
    c.receiver_id = recv;
    c.receiver_class = cls;
    c.class_name = cls;
    c.method = m;
    return c;
}
static void add_obj(CallContext& c, uint32_t oid) {
    CallContext::Arg a; a.kind = CallContext::Arg::Kind::OBJECT; a.object_id = oid;
    c.args.push_back(a);
}
static void add_int(CallContext& c, int32_t v) {
    CallContext::Arg a; a.kind = CallContext::Arg::Kind::INT; a.int_val = v;
    c.args.push_back(a);
}
static bool is_child_of(const ViewShadow* vs, uint32_t parent,
                        uint32_t child) {
    const auto* p = vs->find_node(parent);
    if (!p) return false;
    for (uint32_t c : p->children)
        if (c == child) return true;
    return false;
}
static uint32_t dispatch_content_lookup(ShadowRegistry& reg, uint32_t act) {
    CallContext c = mk_ctx(act, "Landroid/app/Activity;", "findViewById");
    add_int(c, 0x01020002);
    auto r = reg.dispatch(c);
    return (r.handled && r.ret_kind == CallResult::RetKind::OBJECT)
               ? r.object_id : 0;
}
static uint32_t dispatch_get_child_at(ViewShadow* vs, uint32_t recv, int i) {
    CallContext c = mk_ctx(recv, "Landroid/view/ViewGroup;", "getChildAt");
    add_int(c, i);
    auto r = vs->dispatch(c);
    return (r.handled && r.ret_kind == CallResult::RetKind::OBJECT)
               ? r.object_id : 0;
}
static uint32_t dispatch_get_child_count(ViewShadow* vs, uint32_t recv) {
    CallContext c = mk_ctx(recv, "Landroid/view/ViewGroup;", "getChildCount");
    auto r = vs->dispatch(c);
    return (r.handled && r.ret_kind == CallResult::RetKind::INT)
               ? (uint32_t)r.int_val : 0xFFFFFFFFu;
}

int main() {
    std::cout << "== s83 content-parent-child laws (issue #676) ==\n";

    // ── Scenario A: NO setContentView (the Compose guard) — own registry
    // because ActivityShadow is a per-registry singleton (one window).
    {
        ShadowRegistry regA;
        auto* vsA = regA.register_shadow<ViewShadow>();
        regA.register_shadow<ActivityShadow>();
        const uint32_t ACT2 = 8001, HOST = 8002;
        vsA->get_or_create_node(ACT2, "Landroid/view/View;");
        vsA->get_or_create_node(HOST, "Landroid/widget/FrameLayout;");
        vsA->add_child(ACT2, HOST);
        uint32_t c2 = dispatch_content_lookup(regA, ACT2);
        record("L11 no setContentView: content still materializes", c2 != 0);
        // The legacy shape: the fresh S83 materialization links the content
        // parent under the LOOKUP ROOT (the receiver subtree root — the
        // AOSP-degenerate-but-stable Compose pre-setContentView shape).
        // The law must NOT have moved anything (no content root exists).
        const auto* c2n = c2 ? vsA->find_node(c2) : nullptr;
        record("L12 no setContentView: content stays linked under the "
               "receiver (law no-op — the Compose legacy shape preserved)",
               c2n && c2n->parent_id == ACT2);
    }

    // ── Scenario B: the full AOSP shape scenario ───────────────────────
    ShadowRegistry reg;
    auto* vs = reg.register_shadow<ViewShadow>();
    auto* as = reg.register_shadow<ActivityShadow>();

    const uint32_t ACT = 7001, ROOT = 7002, BUTTON = 7003;
    vs->get_or_create_node(ACT, "Landroid/view/View;");   // activity host
    vs->get_or_create_node(ROOT, "Landroid/widget/LinearLayout;");
    vs->get_or_create_node(BUTTON, "Landroid/widget/Button;");
    vs->add_child(ACT, ROOT);       // setContentView host link (F-023)
    vs->add_child(ROOT, BUTTON);    // an app view under the root
    if (auto* b = vs->find_node(BUTTON)) b->android_view_id = 0x7f080001;

    {
        CallContext c = mk_ctx(ACT, "Landroid/app/Activity;", "setContentView");
        add_obj(c, ROOT);
        auto r = as->dispatch(c);
        record("L9a setContentView(ROOT) handled",
               r.handled && as->content_view_id() == ROOT);
    }

    // ── the FIRST findViewById(android.R.id.content) ────────────────────
    uint32_t content_id = dispatch_content_lookup(reg, ACT);
    record("L1a findViewById(content) answers an object", content_id != 0);

    // L1: getChildAt(0) IS the inflated root
    {
        uint32_t child0 = dispatch_get_child_at(vs, content_id, 0);
        record("L1 getChildAt(0) == inflated root", child0 == ROOT,
               std::string("got=") + (child0 ? std::to_string(child0)
                                             : std::string("null")));
    }
    // L2: the content parent is NOT a child of the root (inverted shape gone)
    record("L2 content parent is not the root's child",
           content_id != 0 && !is_child_of(vs, ROOT, content_id));
    // L3: the content parent inherits the root's old parent (ACT)
    {
        const auto* content = vs->find_node(content_id);
        record("L3 content parent inherits root's old parent",
               content && content->parent_id == ACT,
               std::string("parent=") +
                   (content ? std::to_string(content->parent_id)
                            : std::string("?")));
    }
    // L4: getChildCount == 1 on the content parent
    {
        uint32_t n = dispatch_get_child_count(vs, content_id);
        record("L4 getChildCount == 1", n == 1,
               std::string("got=") + std::to_string(n));
    }
    // L5: still exactly one child after a SECOND lookup (idempotence)
    {
        uint32_t again = dispatch_content_lookup(reg, ACT);
        record("L6 content identity stable across lookups",
               again == content_id);
        uint32_t n = dispatch_get_child_count(vs, content_id);
        record("L5 still exactly one child after second lookup", n == 1,
               std::string("got=") + std::to_string(n));
    }
    // L7: no fabricated child — the root's own subtree is untouched
    record("L7 root keeps its own children (BUTTON), no fabricated child",
           is_child_of(vs, ROOT, BUTTON) &&
               dispatch_get_child_count(vs, ROOT) == 1);
    // L8: the app view remains findable through the whole tree
    {
        CallContext c = mk_ctx(ACT, "Landroid/app/Activity;", "findViewById");
        add_int(c, 0x7f080001);
        auto r = reg.dispatch(c);
        record("L8 app view still findable via its android id",
               r.handled && r.ret_kind == CallResult::RetKind::OBJECT &&
                   r.object_id == BUTTON);
    }
    // L10: the AOSP chain holds end to end: ACT → content → root → button
    {
        const auto* content = vs->find_node(content_id);
        const auto* root = vs->find_node(ROOT);
        const auto* button = vs->find_node(BUTTON);
        record("L10 AOSP chain ACT → content → root → button",
               content && root && button &&
                   content->parent_id == ACT &&
                   root->parent_id == content_id &&
                   button->parent_id == ROOT);
    }

    // ── setContentView REPLACE: at most one active content root ─────────
    {
        const uint32_t ROOT2 = 9002;
        vs->get_or_create_node(ROOT2, "Landroid/widget/LinearLayout;");
        CallContext c = mk_ctx(ACT, "Landroid/app/Activity;", "setContentView");
        add_obj(c, ROOT2);
        auto r = as->dispatch(c);
        record("L13 setContentView(REPLACE) handled",
               r.handled && as->content_view_id() == ROOT2);
        // the OLD root (ROOT) is detached from the window tree
        const auto* old_root = vs->find_node(ROOT);
        record("L14 old content root detached (single-active-content law)",
               old_root && old_root->parent_id == 0);
    }

    std::cout << "== s83 content-parent-child laws: " << g_pass << " passed, "
              << g_fail << " failed ==\n";
    return g_fail == 0 ? 0 : 1;
}
