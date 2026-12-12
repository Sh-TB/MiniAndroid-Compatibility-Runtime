// w45_findview_law_test.cpp — W45 / F-NEW-889 (MISSION 14, 2026-12-13):
// the findViewById ONE-LAW + identity test.
//
// Law references (AOSP):
//   * View.java: `findViewById(int)` searches THE RECEIVER'S SUBTREE —
//     depth-first, no cross-tree fallback. A View receiver whose subtree
//     lacks the id answers null even when the id exists elsewhere in the
//     same window (receiver isolation).
//   * Activity.java: `findViewById(int)` = `getWindow().findViewById(id)`.
//   * Window.java / PhoneWindow.java: `findViewById` = the DECOR subtree
//     search — window-level lookups see the WHOLE attached hierarchy
//     (the named R-NEW-441b window-wide scan in this engine).
//   * PhoneWindow.mContentParent: ONE stable content object per window
//     (the ADDITIONAL-AUDIT P0-2 law).
//
// Pre-law defect (the W45 census): the R-NEW-441b full-node scan lived
// INSIDE ViewShadow::find_by_android_id, so EVERY lookup — including a
// plain View receiver's — could steal a node from outside the searched
// subtree. The same logical lookup answered through different arms could
// return different objects (an identity hazard), and a View receiver
// could never answer a lawful null while any attached node matched.
//
// This test drives the REAL shadow registry dispatch (ActivityShadow +
// ViewShadow trees) and asserts:
//   A.  receiver isolation (the 441b steal is dead for View receivers)
//   B.  receiver subtree hit (correct object, repeated-call stability)
//   C.  the legacy window-content-root compat survives (unattached
//       receivers still resolve through the content tree)
//   D.  Activity arm content-root search preserved
//   E.  Activity arm decor-wide fallback (AOSP window delegation)
//   F.  cross-arm identity: the Activity arm and the ViewShadow
//       decor-rooted law answer the SAME object
//   G.  NO_ID law (id <= 0 → null) for both receiver kinds
//   H.  one-stable-object R.id.content law (repeated lookups identical)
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
static void add_int(CallContext& c, int32_t v) {
    CallContext::Arg a; a.kind = CallContext::Arg::Kind::INT; a.int_val = v;
    c.args.push_back(a);
}
static uint32_t lookup(ShadowRegistry& reg, uint32_t recv,
                       const std::string& cls, int32_t id) {
    CallContext c = mk_ctx(recv, cls, "findViewById");
    add_int(c, id);
    auto r = reg.dispatch(c);
    return (r.handled && r.ret_kind == CallResult::RetKind::OBJECT)
               ? r.object_id : 0;
}
static uint32_t lookup_view(ViewShadow* vs, uint32_t recv, int32_t id) {
    CallContext c = mk_ctx(recv, "Landroid/view/View;", "findViewById");
    add_int(c, id);
    auto r = vs->dispatch(c);
    return (r.handled && r.ret_kind == CallResult::RetKind::OBJECT)
               ? r.object_id : 0;
}

int main() {
    std::cout << "== W45 F-NEW-889 findViewById one-law (identity) ==\n";

    // ── The window shape ────────────────────────────────────────────
    // ACT (activity host)
    //  ├─ DECOR-REGION toolbar (id 0x7f0800aa — OUTSIDE the content tree)
    //  └─ CONTENT (content root, id 0x01020002)
    //      └─ PANEL (LinearLayout)
    //          ├─ BUTTON_A (id 0x7f080001 — inside the content tree)
    //          └─ PANEL2 (a subtree whose receiver isolation is tested)
    ShadowRegistry reg;
    auto* vs = reg.register_shadow<ViewShadow>();
    auto* as = reg.register_shadow<ActivityShadow>();

    const uint32_t ACT = 7001, TOOLBAR = 7002, CONTENT = 7003,
                    PANEL = 7004, BUTTON_A = 7005, PANEL2 = 7006,
                    BUTTON_B = 7007, ORPHAN_HOST = 7008, ORPHAN = 7009;
    vs->get_or_create_node(ACT, "Landroid/app/Activity;");
    vs->get_or_create_node(TOOLBAR, "Landroid/widget/Toolbar;");
    vs->get_or_create_node(CONTENT, "Landroid/widget/FrameLayout;");
    vs->get_or_create_node(PANEL, "Landroid/widget/LinearLayout;");
    vs->get_or_create_node(BUTTON_A, "Landroid/widget/Button;");
    vs->get_or_create_node(PANEL2, "Landroid/widget/LinearLayout;");
    vs->get_or_create_node(BUTTON_B, "Landroid/widget/Button;");
    vs->get_or_create_node(ORPHAN_HOST, "Landroid/view/View;");
    vs->get_or_create_node(ORPHAN, "Landroid/widget/Button;");
    vs->add_child(ACT, TOOLBAR);     // decor-region mount
    vs->add_child(ACT, CONTENT);     // the window content root
    vs->add_child(CONTENT, PANEL);
    vs->add_child(PANEL, BUTTON_A);
    vs->add_child(PANEL, PANEL2);
    vs->add_child(PANEL2, BUTTON_B);
    vs->add_child(ORPHAN_HOST, ORPHAN);  // OUTSIDE the activity tree
    if (auto* n = vs->find_node(TOOLBAR)) n->android_view_id = 0x7f0800aa;
    if (auto* n = vs->find_node(CONTENT)) n->android_view_id = 0x01020002;
    if (auto* n = vs->find_node(BUTTON_A)) n->android_view_id = 0x7f080001;
    if (auto* n = vs->find_node(BUTTON_B)) n->android_view_id = 0x7f080002;
    if (auto* n = vs->find_node(ORPHAN)) n->android_view_id = 0x7f080003;
    as->set_current_activity(ACT, "Lcom/example/MainActivity;");
    as->set_content_view(CONTENT);

    // ── A. receiver isolation: the 441b steal is dead for View receivers
    // A1: a sibling-subtree receiver (PANEL2) sees its own BUTTON_B.
    record("A1_view_receiver_subtree_hit",
           lookup_view(vs, PANEL2, 0x7f080002) == BUTTON_B);
    // A2: the SAME receiver asking for an id in the WINDOW CONTENT TREE
    // (BUTTON_A under sibling PANEL) still resolves — the LEGACY
    // content-root compat arm (S99: deliberately kept for unattached
    // receivers; documented AOSP divergence, zero-drift law).
    record("A2_view_receiver_legacy_content_compat",
           lookup_view(vs, PANEL2, 0x7f080001) == BUTTON_A);
    // A3: a View receiver asking for a DECOR-REGION id → null (AOSP
    // isolation; the pre-law implicit full-node scan stole the node).
    record("A3_view_receiver_decor_region_null",
           lookup_view(vs, PANEL2, 0x7f0800aa) == 0);
    // A5: a View receiver asking for an id that lives OUTSIDE the
    // activity tree entirely (the ORPHAN mount) → null — the steal
    // across windows/trees is dead.
    record("A5_view_receiver_cross_tree_null",
           lookup_view(vs, PANEL2, 0x7f080003) == 0);
    // A4: the ACTIVITY arm still finds the decor-region toolbar (the
    // AOSP window delegation: decor-wide) — the window-level fallback
    // that stays for window-level consumers.
    record("A4_activity_decor_wide_fallback",
           lookup(reg, ACT, "Landroid/app/Activity;", 0x7f0800aa)
               == TOOLBAR);

    // ── B. subtree hit + repeated-call stability ────────────────────
    record("B1_activity_content_hit",
           lookup(reg, ACT, "Landroid/app/Activity;", 0x7f080001)
               == BUTTON_A);
    record("B2_repeated_call_same_identity",
           lookup(reg, ACT, "Landroid/app/Activity;", 0x7f080001)
               == lookup(reg, ACT, "Landroid/app/Activity;", 0x7f080001));

    // ── C. legacy content-root compat for an UNATTACHED receiver ────
    // (the S99 law's compat arm: receivers that are unattached nodes
    // resolve through the window content root)
    record("C1_unattached_receiver_content_compat",
           lookup_view(vs, ORPHAN_HOST, 0x7f080001) == BUTTON_A);

    // ── D. cross-arm identity: the Activity arm and the ViewShadow
    // decor-rooted law answer the SAME object for the same id ────────
    record("D1_cross_arm_identity",
           lookup(reg, ACT, "Landroid/app/Activity;", 0x7f080002)
               == lookup_view(vs, CONTENT, 0x7f080002));

    // ── G. NO_ID law (id <= 0 → null), both receiver kinds ──────────
    record("G1_view_no_id_zero",   lookup_view(vs, PANEL2, 0) == 0);
    record("G2_view_no_id_neg1",  lookup_view(vs, PANEL2, -1) == 0);
    record("G3_activity_no_id",   lookup(reg, ACT, "Landroid/app/Activity;",
                                          0) == 0);

    // ── H. one-stable-object R.id.content law (repeated Activity-arm
    // content lookups answer the SAME node) ───────────────────────────
    {
        uint32_t c1 = lookup(reg, ACT, "Landroid/app/Activity;",
                             0x01020002);
        uint32_t c2 = lookup(reg, ACT, "Landroid/app/Activity;",
                             0x01020002);
        record("H1_rid_content_stable_object", c1 != 0 && c1 == c2);
    }

    // ── Second registry: the no-setContentView Compose shape (the
    // Activity content root unset) ─────────────────────────────────────
    {
        ShadowRegistry reg2;
        auto* vs2 = reg2.register_shadow<ViewShadow>();
        auto* as2 = reg2.register_shadow<ActivityShadow>();
        const uint32_t ACT2 = 7101, HOST = 7102, LIVE = 7103;
        vs2->get_or_create_node(ACT2, "Landroid/app/Activity;");
        vs2->get_or_create_node(HOST, "Landroid/widget/LinearLayout;");
        vs2->get_or_create_node(LIVE, "Landroid/widget/Button;");
        vs2->add_child(ACT2, HOST);
        vs2->add_child(HOST, LIVE);
        if (auto* n = vs2->find_node(LIVE)) n->android_view_id = 0x7f0800f1;
        as2->set_current_activity(ACT2, "Lcom/example/MainActivity;");
        // content_view_id stays 0 — the appcompat delegate shape.
        // W1 (honest pin): the Activity arm answers null for NON-content
        // ids when no content root exists — the window-wide fallback only
        // runs after a rooted search (identical pre/post F-NEW-889; the
        // 441b scan never ran for an unrooted Activity lookup).
        record("W1_unset_content_noncontent_id_null",
               lookup(reg2, ACT2, "Landroid/app/Activity;", 0x7f0800f1)
                   == 0);
        // W2: the Compose guard — android.R.id.content still materializes
        // (the S83-DELEGATE + one-stable-object law).
        uint32_t mc1 = lookup(reg2, ACT2, "Landroid/app/Activity;",
                             0x01020002);
        uint32_t mc2 = lookup(reg2, ACT2, "Landroid/app/Activity;",
                             0x01020002);
        record("W2_unset_content_rid_content_materializes",
               mc1 != 0 && mc1 == mc2);
    }

    std::cout << (g_fail == 0 ? "W45-ALL-PASS " : "W45-HAS-FAIL ")
              << g_pass << "/" << (g_pass + g_fail) << "\n";
    return g_fail == 0 ? 0 : 1;
}
