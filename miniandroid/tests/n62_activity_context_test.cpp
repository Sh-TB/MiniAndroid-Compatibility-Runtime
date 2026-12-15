// n62_activity_context_test.cpp — the W45 Activity/Context/Intent family
// battery (M27 RE-DERIVATION, 2026-12-15).
//
// PROVENANCE (the honest record): the original n62 battery (16 rows) was
// built on the lost w28-coder4 lineage (#597 comment 7656514390), re-run
// on the REC-22 tree (comment 7705149887, 16/16), and its W45-7/8/9 laws
// re-landed through Artifact #75 (rec22-recovery-bundle.md — the diff
// sha256-verified inside). The battery FILE itself never reached public
// main, so this M27 re-derivation rebuilds every row whose machinery is
// drivable through the shadow registry on CURRENT public main:
//   W45-1/1b..1e  findViewById identity family (F-NEW-889, `78ad4d3c`)
//   W45-6         app-context identity (R-NEW-341)
//   W45-7/8/9     the REC-22 re-landed laws (register/unregister context
//                 menu, openContextMenu, isFinishing/isDestroyed BOOLEAN)
//   W45-10/11     getIntent / startActivityForResult arms
//   W45-12        runOnUiThread posted-to-main (R-NEW-359)
// The five getString-family rows (W45-2..5) of the original 16 lived at
// the ENGINE resolution level; their recorded green faces are preserved
// verbatim in Artifact #75's n62_run.log and are not re-stamped here
// without the original harness.
#include "../src/framework/shadow_registry.h"
#include "../src/framework/shadow_view.h"
#include "../src/framework/shadow_activity.h"
#include "../src/framework/shadow_threading.h"
#include "../src/framework/shadow_allocator.h"
#include <cstdio>
#include <map>
#include <string>

using miniandroid::framework::ShadowRegistry;
using miniandroid::framework::ViewShadow;
using miniandroid::framework::ActivityShadow;
using miniandroid::framework::IntentShadow;
using miniandroid::framework::HandlerShadow;
using miniandroid::framework::CallContext;
using miniandroid::framework::CallResult;
using miniandroid::framework::HeapAllocator;

// Minimal in-test heap adapter: enough for the arms that allocate or
// look up framework singletons (the Intent synthesis in getIntent).
class FakeHeap final : public HeapAllocator {
public:
    uint32_t next_id = 20000;
    std::map<std::string, uint32_t> singles_;
    uint32_t allocate(const std::string& d) override {
        return next_id++;
    }
    uint32_t get_singleton(const std::string& d) override {
        auto it = singles_.find(d);
        return it == singles_.end() ? 0 : it->second;
    }
    uint32_t get_or_create(const std::string& d) override {
        uint32_t id = get_singleton(d);
        if (id == 0) { id = next_id++; singles_[d] = id; }
        return id;
    }
    bool has_object(uint32_t) override { return true; }
};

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
static void add_int(CallContext& c, int32_t v) {
    CallContext::Arg a; a.kind = CallContext::Arg::Kind::INT; a.int_val = v;
    c.args.push_back(a);
}
static void add_obj(CallContext& c, uint32_t id) {
    CallContext::Arg a; a.kind = CallContext::Arg::Kind::OBJECT;
    a.object_id = id;
    c.args.push_back(a);
}
static uint32_t lookup_id(ShadowRegistry& reg, uint32_t recv, int32_t id) {
    CallContext c = mk_ctx(recv, "Landroid/app/Activity;", "findViewById");
    add_int(c, id);
    auto r = reg.dispatch(c);
    return (r.handled && r.ret_kind == CallResult::RetKind::OBJECT)
               ? r.object_id : 0;
}
static bool dispatch_bool(ShadowRegistry& reg, uint32_t recv,
                          const std::string& cls, const std::string& m,
                          bool& out) {
    CallContext c = mk_ctx(recv, cls, m);
    auto r = reg.dispatch(c);
    out = r.bool_val;
    return r.handled && r.ret_kind == CallResult::RetKind::BOOL;
}
static bool dispatch_handled(ShadowRegistry& reg, uint32_t recv,
                             const std::string& cls, const std::string& m,
                             uint32_t arg = 0) {
    CallContext c = mk_ctx(recv, cls, m);
    if (arg) add_obj(c, arg);
    auto r = reg.dispatch(c);
    return r.handled;
}

int main() {
    std::cout << "== n62 — the W45 Activity/Context/Intent family ==\n";

    // The window shape: ACT > CONTENT(id A) > PANEL > BUTTON_A(id B),
    // plus BUTTON_B inside PANEL2 (subtree isolation target).
    const uint32_t ACT = 9001, CONTENT = 9002, PANEL = 9003,
                    BUTTON_A = 9004, PANEL2 = 9005, BUTTON_B = 9006,
                    HOST = 9007, ORPHAN = 9008;

    ShadowRegistry reg;
    auto* vs = reg.register_shadow<ViewShadow>();
    auto* as = reg.register_shadow<ActivityShadow>();
    reg.register_shadow<IntentShadow>();
    reg.register_shadow<HandlerShadow>();
    FakeHeap heap;
    reg.set_heap(&heap);
    // The engine normally binds these at launch (R341-APP / EXP-088):
    // the unit harness binds the same state explicitly.
    as->set_current_activity(ACT, "Landroid/app/Activity;");
    as->set_application_heap_identity(16000, "Landroid/app/Application;");
    vs->get_or_create_node(ACT, "Landroid/app/Activity;");
    vs->get_or_create_node(CONTENT, "Landroid/widget/FrameLayout;");
    vs->get_or_create_node(PANEL, "Landroid/widget/LinearLayout;");
    vs->get_or_create_node(BUTTON_A, "Landroid/widget/Button;");
    vs->get_or_create_node(PANEL2, "Landroid/widget/LinearLayout;");
    vs->get_or_create_node(BUTTON_B, "Landroid/widget/Button;");
    vs->get_or_create_node(HOST, "Landroid/view/View;");
    vs->get_or_create_node(ORPHAN, "Landroid/widget/Button;");
    vs->add_child(ACT, CONTENT);
    vs->add_child(CONTENT, PANEL);
    vs->add_child(PANEL, BUTTON_A);
    vs->add_child(PANEL, PANEL2);
    vs->add_child(PANEL2, BUTTON_B);
    vs->add_child(HOST, ORPHAN);
    if (auto* n = vs->find_node(CONTENT)) n->android_view_id = 0x7f080001;
    if (auto* n = vs->find_node(BUTTON_A)) n->android_view_id = 0x7f080002;
    if (auto* n = vs->find_node(BUTTON_B)) n->android_view_id = 0x7f080003;
    if (auto* n = vs->find_node(ORPHAN)) n->android_view_id = 0x7f080004;
    // The content view binds AFTER the tree exists (the setContentView
    // law — the Activity arm searches from the content root).
    as->set_content_view(CONTENT);

    // ── W45-1: identity x3 — the same id answers the SAME object ─────
    {
        uint32_t a = lookup_id(reg, ACT, 0x7f080002);
        uint32_t b = lookup_id(reg, ACT, 0x7f080002);
        uint32_t c2 = lookup_id(reg, ACT, 0x7f080002);
        record("W45-1 identity x3 (same object per id)",
               a != 0 && a == b && a == c2 && a == BUTTON_A,
               "found=" + std::to_string(a) + " vs btn=" +
                   std::to_string(BUTTON_A));
    }
    // ── W45-1b: view-receiver subtree search (receiver isolation) ────
    {
        // PANEL2's subtree holds BUTTON_B(0x7f080003) — the own-subtree
        // hit must resolve. An id that exists ONLY outside the content
        // tree (ORPHAN under the detached HOST, 0x7f080004) must answer
        // null for a View receiver (F-NEW-889 isolation). Note: an id
        // that lives elsewhere IN the content tree still resolves via
        // the documented S99 legacy content-root compat (A2 in
        // w45_findview_law_test) — a deliberate AOSP divergence, not a
        // defect; this row avoids it by using the outside-only id.
        CallContext c = mk_ctx(PANEL2, "Landroid/view/View;", "findViewById");
        add_int(c, 0x7f080004);
        auto r = vs->dispatch(c);
        uint32_t got = (r.handled && r.ret_kind == CallResult::RetKind::OBJECT)
                           ? r.object_id : 0;
        record("W45-1b view-receiver subtree search",
               got == 0, "recv=" + std::to_string(got));
        // and the OWN subtree id resolves
        CallContext c2 = mk_ctx(PANEL2, "Landroid/view/View;", "findViewById");
        add_int(c2, 0x7f080003);
        auto r2 = vs->dispatch(c2);
        uint32_t own = (r2.handled &&
                        r2.ret_kind == CallResult::RetKind::OBJECT)
                           ? r2.object_id : 0;
        record("W45-1b2 own-subtree hit", own == BUTTON_B,
               "found=" + std::to_string(own));
    }
    // ── W45-1c: id <= 0 answers null ─────────────────────────────────
    {
        uint32_t n0 = lookup_id(reg, ACT, 0);
        CallContext c = mk_ctx(ACT, "Landroid/app/Activity;", "findViewById");
        add_int(c, 0);
        auto r = reg.dispatch(c);
        const bool null_shape =
            !r.handled || r.ret_kind == CallResult::RetKind::NULL_REF ||
            (r.ret_kind == CallResult::RetKind::OBJECT && r.object_id == 0);
        record("W45-1c id<=0 answers null", null_shape,
               "type=" + std::to_string((int)r.ret_kind));
    }
    // ── W45-1d: identity stable across a write ───────────────────────
    {
        uint32_t before = lookup_id(reg, ACT, 0x7f080002);
        if (auto* n = vs->find_node(CONTENT)) n->text = "written";
        uint32_t after = lookup_id(reg, ACT, 0x7f080002);
        record("W45-1d identity stable across a write",
               before == after && before == BUTTON_A);
    }
    // ── W45-1e: the arm is deterministic (handled, repeated) ─────────
    {
        bool ok = true;
        uint32_t last = 0;
        for (int i = 0; i < 3; ++i) {
            uint32_t v = lookup_id(reg, ACT, 0x7f080001);
            ok = ok && v == CONTENT && (last == 0 || v == last);
            last = v;
        }
        record("W45-1e arm deterministic (found-or-null)", ok,
               "handled=1");
    }
    // ── W45-6: app-context identity (same object twice) ──────────────
    {
        CallContext c1 = mk_ctx(ACT, "Landroid/app/Activity;",
                                "getApplicationContext");
        auto r1 = reg.dispatch(c1);
        auto r2 = reg.dispatch(c1);
        const uint32_t o1 = (r1.handled) ? r1.object_id : 0;
        const uint32_t o2 = (r2.handled) ? r2.object_id : 0;
        record("W45-6 app-context identity (same object twice)",
               r1.handled && r2.handled && o1 != 0 && o1 == o2,
               "id=" + std::to_string(o1));
    }
    // ── W45-7: register/unregisterForContextMenu handled + state law ──
    {
        const uint32_t VIEW = 9100;
        bool reg_ok = dispatch_handled(reg, ACT, "Landroid/app/Activity;",
                                       "registerForContextMenu", VIEW);
        bool unreg_ok = dispatch_handled(reg, ACT, "Landroid/app/Activity;",
                                         "unregisterForContextMenu", VIEW);
        record("W45-7 register/unregisterForContextMenu handled",
               reg_ok && unreg_ok,
               std::string("reg=") + (reg_ok ? "1" : "0") + " unreg=" +
                   (unreg_ok ? "1" : "0"));
    }
    // ── W45-8: openContextMenu consults the registration state ───────
    {
        const uint32_t V1 = 9101, V2 = 9102;
        dispatch_handled(reg, ACT, "Landroid/app/Activity;",
                         "registerForContextMenu", V1);
        bool shown = false;
        bool h1 = dispatch_bool(reg, ACT, "Landroid/app/Activity;",
                                "openContextMenu", shown);
        // no args → unregistered → false; with V1 → true; with V2 → false
        CallContext c1 = mk_ctx(ACT, "Landroid/app/Activity;", "openContextMenu");
        add_obj(c1, V1);
        auto r1 = reg.dispatch(c1);
        CallContext c2 = mk_ctx(ACT, "Landroid/app/Activity;", "openContextMenu");
        add_obj(c2, V2);
        auto r2 = reg.dispatch(c2);
        record("W45-8 openContextMenu(view) trigger path",
               h1 && !shown && r1.handled && r1.bool_val && r2.handled &&
                   !r2.bool_val,
               std::string("handled=") + (r1.handled ? "1" : "0"));
    }
    // ── W45-9: isFinishing/isDestroyed answer BOOLEAN false ──────────
    {
        bool f = true, d = true;
        bool hf = dispatch_bool(reg, ACT, "Landroid/app/Activity;",
                                "isFinishing", f);
        bool hd = dispatch_bool(reg, ACT, "Landroid/app/Activity;",
                                "isDestroyed", d);
        record("W45-9 isFinishing/isDestroyed default false",
               hf && hd && !f && !d,
               std::string("f=") + (f ? "1" : "0") + " d=" + (d ? "1" : "0"));
    }
    // ── W45-10: getIntent handled ────────────────────────────────────
    {
        CallContext c = mk_ctx(ACT, "Landroid/app/Activity;", "getIntent");
        auto r = reg.dispatch(c);
        record("W45-10 getIntent handled",
               r.handled && r.ret_kind == CallResult::RetKind::OBJECT,
               std::string("intent=") +
                   std::to_string(r.object_id));
    }
    // ── W45-11: startActivityForResult handled ────────────────────────
    {
        bool h = dispatch_handled(reg, ACT, "Landroid/app/Activity;",
                                  "startActivityForResult", 9200);
        record("W45-11 startActivityForResult handled", h,
               std::string("handled=") + (h ? "1" : "0"));
    }
    // ── W45-12: runOnUiThread posted-to-main ─────────────────────────
    {
        const uint32_t RUNNABLE = 9300;
        CallContext c = mk_ctx(ACT, "Landroid/app/Activity;", "runOnUiThread");
        add_obj(c, RUNNABLE);
        auto r = reg.dispatch(c);
        record("W45-12 runOnUiThread posted-to-main path", r.handled,
               std::string("handled=") + (r.handled ? "1" : "0"));
    }

    std::cout << "\n== n62 RESULT: " << g_pass << " passed, " << g_fail
              << " failed ==\n";
    return g_fail == 0 ? 0 : 1;
}
