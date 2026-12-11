// s40_toolbar_layout_law_test.cpp — F-NEW-876 (S40, #599) focused battery:
// the DEX-onLayout authority law (a) + the ArrayList mirror-tail law (b).
//
// THE DEFECT (the S39 honest frontier, pinned on the real APK):
//   The engine's layout pass re-ran its generic vertical-stack fallback
//   over the appcompat Toolbar's REAL onLayout placement on EVERY pass.
//   The DEX onLayout wrote the title TextView at (100,10,335,137) and the
//   menu children side by side (T58-FRAME receipts, Toolbar;.p/.q callers);
//   the next measure_layout pass stacked them below the bar
//   (title (0,147,1080x147), menu y=294/441/…), and the sibling ScrollView
//   (laid out at y=147) overpainted them — the title was STORED but never
//   VISIBLE. Second face: the Toolbar's mTempViews ArrayList resurrected
//   its cleared elements through the stale F-036 mirror tail, so the
//   LEFT/RIGHT/CENTER gravity passes each re-laid the menu children with
//   an accumulating cursor (x=1080..3285, off-screen).
//
// THE LAWS:
//   F-NEW-876a (AOSP ViewRootImpl.performLayout): a container's OVERRIDDEN
//   onLayout is the placement authority for its children. The generic
//   stack is the FALLBACK: a child carrying a LIVE DEX-written frame
//   (dex_layout_frame, F-NEW-762 parent-local convention) inside a
//   container at the window origin KEEPS that frame — the pass never
//   clobbers it. Non-origin containers keep the stack (the renderer-side
//   parent-origin rebasing law is the pinned frontier; the RV corpus
//   renders through the absolute stack today).
//   F-NEW-876b (the S24 mirror-tail law): clear()/remove() null the
//   array[i] mirror tail beyond the new length; the W5 materialization
//   probe treats a null mirror slot as the end — a cleared list never
//   resurrects its elements.
//
// Rows:
//   A1  a live DEX frame in a generic container at origin survives a
//       measure_layout pass (the exact S39 frontier sequence: stack pass →
//       DEX write → second pass);
//   A2  a fallback child in the SAME container still stacks (the fallback
//       contract is unchanged);
//   A3  a non-origin container (RecyclerView mid-screen face) still
//       stacks its DEX-framed child (the render-convention guard);
//   A4  a dex_layout_frame without laid_out is ignored (half-frame gate);
//   A5  the flag survives a second pass (no silent decay — the frame is
//       still DEX-authoritative on pass N+2);
//   B1  ArrayList add ×3 → size 3 (the S24 slot store);
//   B2  clear() → size 0;
//   B3  add ×1 after clear → size 1 — NO RESURRECTION (the toolbar
//       drift regression row; pre-law: the stale mirror tail
//       re-materialized and size answered 4+);
//   B4  the mirror tail is nulled after clear+add (__array_length__ == 1,
//       array[1] null/absent);
//   B5  get(0) answers the element added AFTER the clear (identity);
//   B6  the re-clear + re-fill cycle is stable (clear → add ×2 → size 2 —
//       the onLayout LEFT/RIGHT/CENTER triple-pass face).
//
// Exit 0 iff all rows PASS. Usage: s40_toolbar_layout_law_test
#include "../src/resources/layout_inflater.h"
#include "../src/resources/arsc_parser.h"
#include "../src/apk/apk_parser.h"
#include "../src/framework/android_shadows.h"
#include "../src/framework/heap_adapter.h"
#include "../src/framework/shadow_registry.h"
#include "../src/dex/dalvik_engine_impl.h"

#include <cstdio>
#include <memory>
#include <string>

using namespace miniandroid;
namespace flw = miniandroid::framework;
namespace dvk = miniandroid::dalvik;
using dvk::DalvikValue;
using dvk::DalvikType;
using flw::ViewShadow;
using VN = ViewShadow::ViewNode;

static int g_pass = 0, g_fail = 0;
static void record(const std::string& name, bool ok,
                   const std::string& detail = "") {
    std::cout << (ok ? "  PASS  " : "  FAIL  ") << name;
    if (!detail.empty()) std::cout << " — " << detail;
    std::cout << "\n";
    if (ok) ++g_pass; else ++g_fail;
}

// The s246 Rig pattern: a standalone inflater + view tree.
struct Rig {
    dvk::DalvikHeap heap;
    flw::DalvikHeapAdapter heap_adapter{&heap};
    ViewShadow views;
    resources::ArscParser arsc;
    apk::ApkParser apk;
    resources::LayoutInflater inflater{
        arsc, apk, "", resources::DeviceMetrics{1080, 1920, 2.625f, 1.0f}};
    Rig() { views.init(&heap_adapter); }
    uint32_t node(const char* cls, uint32_t parent, int lp_w, int lp_h) {
        uint32_t id = views.create_view(cls);
        auto* n = views.find_node(id);
        n->lp_width = lp_w; n->lp_height = lp_h;
        if (parent) views.add_child(parent, id);
        return id;
    }
    void measure(uint32_t root) { inflater.measure_layout(&views, root); }
    VN* get(uint32_t id) { return views.find_node(id); }
    // Simulate the full post-DEX-dispatch state: the F-096/R445 dispatch
    // runs onMeasure (setMeasuredDimension capture — the ONE-STORE the
    // measure pass and getMeasuredWidth read) AND onLayout (View.layout
    // frame store, the F-NEW-762 parent-local convention). Without the
    // measure capture the native measure pass would re-measure the
    // match_parent title to the container size — not the DEX answer.
    void dex_frame(uint32_t id, int l, int t, int r, int b) {
        VN* n = get(id);
        n->measured_left = l; n->measured_top = t;
        n->measured_right = r; n->measured_bottom = b;
        n->measured_width = r - l; n->measured_height = b - t;
        n->x = l; n->y = t; n->width = r - l; n->height = b - t;
        n->laid_out = true;
        n->dex_layout_frame = true;
        n->dex_measure_valid = true;
        n->dex_measured_w = r - l;
        n->dex_measured_h = b - t;
    }
};

static bool frame_is(const VN* n, int l, int t, int w, int h) {
    return n->measured_left == l && n->measured_top == t &&
           n->measured_width == w && n->measured_height == h;
}

int main() {
    std::cout << "== s40_toolbar_layout_law (F-NEW-876, #599) ==\n";

    // ── A1/A2/A5: the S39 frontier sequence on the cpustats face ──────
    {
        Rig r;
        // The toolbar as the content root (task rect (0,0,1080x147)) —
        // the generic branch (no known-container ancestor match).
        uint32_t tb = r.node("Landroidx/appcompat/widget/Toolbar;", 0, -1, 147);
        uint32_t nav = r.node("Ll/x;", tb, -2, -2);   // nav button
        uint32_t title = r.node("Ll/c0;", tb, -1, -1); // title TextView
        // pass 1: everything falls to the stack (nothing DEX-framed yet)
        r.measure(tb);
        // the F-096-style DEX dispatch writes the real frames
        r.dex_frame(nav, 0, 0, 90, 147);
        r.dex_frame(title, 100, 10, 335, 137);
        // pass 2: the law must preserve both DEX placements. The rig has
        // no DEX measure hook, so the native measure pass re-measures
        // width/height (match_parent → the container size) — the LAW's
        // delta is the PLACEMENT: left/top (the stack wrote exactly
        // those: title (0,147) below the bar). The full geometry proof
        // (title 235x127 from the DEX measure capture) lives in the APK
        // validation runs (run K/L view trees + the VLM readback).
        r.measure(tb);
        record("a1_dex_placement_survives_pass",
               r.get(nav)->measured_left == 0 &&
                   r.get(nav)->measured_top == 0 &&
                   r.get(title)->measured_left == 100 &&
                   r.get(title)->measured_top == 10,
               "nav (0,0), title (100,10) — pre-law the pass stacked the "
               "title to (0,147) below the bar");
        record("a1b_flag_still_dex",
               r.get(title)->dex_layout_frame &&
                   r.get(nav)->dex_layout_frame,
               "the frames remain DEX-authored (not re-assigned)");

        // A2: a fallback child (no DEX frame) in the same container still
        // stacks — measured 200x50 lands at the stack cursor.
        uint32_t extra = r.node("Landroid/widget/ImageView;", tb, -2, -2);
        r.get(extra)->measured_width = 200;
        r.get(extra)->measured_height = 50;
        r.get(extra)->dex_measure_valid = true;
        r.get(extra)->dex_measured_w = 200;
        r.get(extra)->dex_measured_h = 50;
        r.measure(tb);
        record("a2_fallback_child_still_stacks",
               r.get(extra)->measured_top == 0 &&
                   r.get(extra)->measured_width == 200 &&
                   r.get(extra)->measured_height == 50,
               "fallback stacks at the content origin (contract "
               "unchanged)");
        // A5: pass 3 — the DEX placement STILL holds (no silent decay).
        r.measure(tb);
        record("a5_dex_placement_survives_pass_n2",
               r.get(nav)->measured_left == 0 &&
                   r.get(nav)->measured_top == 0 &&
                   r.get(title)->measured_left == 100 &&
                   r.get(title)->measured_top == 10,
               "third pass — the authority does not decay");
    }

    // ── A3: a non-origin container keeps the stack (the RV guard) ─────
    {
        Rig r;
        uint32_t root = r.node("Landroid/widget/LinearLayout;", 0, -1, -1);
        r.get(root)->orientation = 1;  // vertical
        r.node("Landroid/view/View;", root, -1, 200);   // the spacer
        uint32_t tb = r.node("Landroidx/appcompat/widget/Toolbar;", root,
                             -1, 147);
        uint32_t title = r.node("Ll/c0;", tb, -1, -1);
        r.measure(root);
        // the container lands at y=200 (not origin) — a DEX frame is
        // parent-local there and the renderer's absolute stack is the
        // correct render today: the stack must still apply.
        record("a3_preface_toolbar_at_y200",
               r.get(tb)->measured_top == 200,
               "the container task rect is (0,200) — non-origin");
        r.dex_frame(title, 100, 10, 335, 137);
        r.measure(root);
        record("a3_non_origin_container_still_stacks",
               !frame_is(r.get(title), 100, 10, 235, 127) &&
                   r.get(title)->measured_left == 0,
               "the RV-corpus guard: non-origin containers keep the "
               "absolute stack (renderer rebasing is the pinned "
               "frontier)");
    }

    // ── A4: a half frame (flag without laid_out) is ignored ───────────
    {
        Rig r;
        uint32_t tb = r.node("Landroidx/appcompat/widget/Toolbar;", 0, -1, 147);
        uint32_t v = r.node("Landroid/view/View;", tb, -2, -2);
        r.get(v)->measured_width = 90;
        r.get(v)->measured_height = 147;
        r.get(v)->dex_measure_valid = true;
        r.get(v)->dex_measured_w = 90;
        r.get(v)->dex_measured_h = 147;
        r.get(v)->dex_layout_frame = true;   // but NOT laid_out
        r.get(v)->laid_out = false;
        r.measure(tb);
        record("a4_half_frame_ignored",
               r.get(v)->measured_left == 0 && r.get(v)->measured_top == 0,
               "dex_layout_frame without laid_out stacks (never trust a "
               "half frame)");
    }

    // ── B rows: the S24 mirror-tail law through the REAL bridge ──────
    {
        dvk::DalvikExecutionEngine engine;
        engine.config_.trace_cap = 4000;
        flw::ShadowRegistry registry;
        flw::register_platform_shadows(registry);
        auto heap_adapter = std::make_unique<flw::DalvikHeapAdapter>(
            &engine.get_heap_public(), &engine);
        registry.set_heap(heap_adapter.get());
        engine.set_shadow_registry(&registry);
        auto& heap = engine.get_heap_public();

        auto bridge = [&](const std::string& m,
                          const std::vector<DalvikValue>& args,
                          DalvikValue& out) {
            dvk::ApiCallTrace::Status st =
                dvk::ApiCallTrace::Status::STUBBED;
            return engine.bridge_to_api("Ljava/util/ArrayList;", m, args,
                                        out, st, 0);
        };
        uint32_t list = heap.allocate("Ljava/util/ArrayList;", 0, 0);
        uint32_t e1 = heap.allocate("Landroid/view/View;", 0, 0);
        uint32_t e2 = heap.allocate("Landroid/view/View;", 0, 0);
        uint32_t e3 = heap.allocate("Landroid/view/View;", 0, 0);
        uint32_t e4 = heap.allocate("Landroid/view/View;", 0, 0);
        DalvikValue out;
        auto recv = DalvikValue::make_object(list, "Ljava/util/ArrayList;");
        auto size = [&]() -> int {
            DalvikValue s;
            bridge("size", {recv}, s);
            return s.type == DalvikType::INT32 ? s.int_val : -1;
        };
        auto add = [&](uint32_t oid) {
            DalvikValue a;
            bridge("add", {recv, DalvikValue::make_object(
                                      oid, "Landroid/view/View;")}, a);
        };

        add(e1); add(e2); add(e3);
        record("b1_add_builds_list", size() == 3,
               "size() == 3 after three adds");
        DalvikValue cv;
        bool cleared = bridge("clear", {recv}, cv);
        record("b2_clear_empties", cleared && size() == 0,
               "clear() → size() == 0");
        add(e4);
        record("b3_no_resurrection_after_clear", size() == 1,
               "add-after-clear → size() == 1 (pre-law: the stale F-036 "
               "mirror tail re-materialized and the list answered 4 — the "
               "Toolbar mTempViews drift)");
        {
            auto len = heap.get_object_field(list, "__array_length__");
            bool len_ok = len.has_value() &&
                          len->type == DalvikType::INT32 &&
                          len->int_val == 1;
            auto tail = heap.get_object_field(list, "array[1]");
            bool tail_nulled =
                !tail.has_value() ||
                tail->type == DalvikType::NULL_REF ||
                (tail->type == DalvikType::OBJECT_REF &&
                 tail->object_id == 0);
            record("b4_mirror_tail_nulled", len_ok && tail_nulled,
                   "__array_length__ == 1 and array[1] is the null end");
        }
        {
            DalvikValue g;
            bool ok = bridge("get", {recv, DalvikValue::make_int(0)}, g);
            record("b5_get0_is_post_clear_element",
                   ok && g.type == DalvikType::OBJECT_REF &&
                       g.object_id == e4,
                   "get(0) == the element added after the clear");
        }
        {
            DalvikValue c2;
            bridge("clear", {recv}, c2);
            add(e1); add(e2);
            record("b6_clear_refill_cycle_stable", size() == 2,
                   "clear → add ×2 → size 2 (the onLayout LEFT/RIGHT/"
                   "CENTER triple-pass face)");
        }
    }

    std::cout << "== " << g_pass << " passed, " << g_fail
              << " failed ==\n";
    return g_fail == 0 ? 0 : 1;
}
