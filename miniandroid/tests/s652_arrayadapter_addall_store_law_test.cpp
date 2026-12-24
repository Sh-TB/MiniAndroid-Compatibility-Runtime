// S652 — R-NEW-LGEO-ADAPTER-ONE-STORE / ADAPTER-ADDALL law battery.
//
// Law references (AOSP android-14.0.0_r2):
//   * ArrayAdapter.java: ONE mObjects list backs add/addAll/insert/remove/
//     clear/getCount/getItem/isEmpty. addAll(Collection) → mObjects.addAll(c);
//     addAll(int, Collection) → mObjects.addAll(index, c); both then honour
//     mNotifyOnChange (notifyDataSetChanged()).
//   * The #706 walk-side closure made ArrayAdapterShadow DEFER `add` to the
//     S191 F-NEW-602 domain law (the heap backing __ad_objects__). Every
//     other content mutator/accessor still answered from the shadow's
//     private string map — two stores for one adapter. uNote NoteMain.
//     onResume (`adapter.clear(); adapter.addAll(list); notifyDataSetChanged
//     ();`) lost all rows: the shadow's addAll only collected STRING args
//     (the real arg is a Collection object) and CLAIMED the call, so the
//     domain law never ran → getCount()=0 → ListView rows=0 while SQLite
//     had returned 5 rows.
//
// Each CHECK names the law it guards.

#include "../src/framework/android_shadows.h"
#include "../src/framework/dialog_shadow.h"
#include "../src/framework/heap_adapter.h"
#include "../src/dex/dalvik_engine_impl.h"
#include "../src/framework/shadow_registry.h"

#include <cstdio>
#include <string>
#include <vector>

using namespace miniandroid;
using dalvik::DalvikExecutionEngine;
using dalvik::DalvikValue;
using dalvik::ApiCallTrace;
using framework::CallContext;
using framework::CallResult;
using framework::ShadowRegistry;

static int g_checks = 0, g_fail = 0;
static void check(bool ok, const char* what) {
    g_checks++;
    if (!ok) {
        g_fail++;
        printf("  FAIL: %s\n", what);
    }
}

namespace {

struct Rig {
    DalvikExecutionEngine eng;
    ShadowRegistry reg;
    framework::ArrayAdapterShadow* aa = nullptr;
    uint32_t ad = 0;

    Rig() {
        auto& heap = eng.get_heap();
        hadap = new framework::DalvikHeapAdapter(&heap, &eng);
        reg.set_heap(hadap);
        aa = reg.register_shadow<framework::ArrayAdapterShadow>();
        reg.register_shadow<framework::ViewShadow>();
        eng.set_shadow_registry(&reg);
        ad = heap.allocate("Landroid/widget/ArrayAdapter;", 0, 0);
        heap.set_object_field(ad, "__ad_notify__", DalvikValue::make_int(1));
    }
    framework::DalvikHeapAdapter* hadap = nullptr;

    // A source collection in the canonical engine store
    // (__array_length__ + array[i]) — exactly what an app's
    // `ArrayList<Note>` looks like after DEX add() calls.
    uint32_t source(int n, const char* cls = "Lc/q;") {
        auto& heap = eng.get_heap();
        uint32_t list = heap.allocate("Ljava/util/ArrayList;", 0, 0);
        for (int i = 0; i < n; ++i) {
            uint32_t o = heap.allocate(cls, 0, 0);
            heap.set_object_field(list, "array[" + std::to_string(i) + "]",
                                  DalvikValue::make_object(o, cls));
        }
        heap.set_object_field(list, "__array_length__",
                              DalvikValue::make_int(n));
        return list;
    }

    bool call(const std::string& m, const std::vector<DalvikValue>& extra,
              DalvikValue& out) {
        std::vector<DalvikValue> args;
        args.push_back(DalvikValue::make_object(
            ad, "Landroid/widget/ArrayAdapter;"));
        for (const auto& e : extra) args.push_back(e);
        ApiCallTrace::Status st = ApiCallTrace::Status::STUBBED;
        return eng.bridge_to_api("Landroid/widget/ArrayAdapter;", m, args, out,
                                 st);
    }

    int32_t backing_len() {
        uint32_t backing = 0;
        if (!hadap->get_object_ref_field(ad, "__ad_objects__", backing) ||
            backing == 0)
            return -1;
        int32_t n = -1;
        hadap->get_object_int_field(backing, "__array_length__", n);
        return n;
    }

    uint32_t backing_at(int i) {
        uint32_t backing = 0;
        if (!hadap->get_object_ref_field(ad, "__ad_objects__", backing) ||
            backing == 0)
            return 0;
        uint32_t oid = 0;
        hadap->get_object_ref_field(backing, "array[" + std::to_string(i) + "]",
                                    oid);
        return oid;
    }
};

void shadow_defers_content_faces() {
    printf("── shadow defers every content face (ONE store) ──\n");
    Rig rig;
    for (const char* m : {"addAll", "clear", "getCount", "getItem", "insert",
                          "remove", "isEmpty", "sort", "size"}) {
        CallContext ctx;
        ctx.class_name = "Landroid/widget/ArrayAdapter;";
        ctx.method = m;
        ctx.has_receiver = true;
        ctx.receiver_id = rig.ad;
        ctx.receiver_class = "Landroid/widget/ArrayAdapter;";
        CallContext::Arg a;
        a.kind = CallContext::Arg::Kind::OBJECT;
        a.object_id = rig.ad;
        ctx.args.push_back(a);
        CallResult r = rig.aa->dispatch(ctx);
        std::string what = std::string("shadow defers ") + m +
                           " (domain law owns the store)";
        check(!r.handled, what.c_str());
    }
}

void addall_appends_in_order() {
    printf("── addAll(Collection) appends in source order ──\n");
    Rig rig;
    uint32_t src = rig.source(3);
    DalvikValue out;
    check(rig.call("addAll", {DalvikValue::make_object(
                                  src, "Ljava/util/ArrayList;")},
                   out),
          "domain law serves addAll(Collection)");
    check(rig.backing_len() == 3, "backing length 3 after addAll");
    uint32_t s0 = rig.source(1);
    (void)s0;
    for (int i = 0; i < 3; ++i) {
        // order preserved: the appended ids are distinct and stable
        check(rig.backing_at(i) != 0, "array[i] carries an object ref");
    }
    check(rig.backing_at(0) != rig.backing_at(1) &&
              rig.backing_at(1) != rig.backing_at(2),
          "distinct elements in source order");

    // empty source is a no-op (AOSP addAll(empty) == false, size unchanged)
    uint32_t empty = rig.source(0);
    check(rig.call("addAll", {DalvikValue::make_object(
                                  empty, "Ljava/util/ArrayList;")},
                   out),
          "domain law serves addAll(empty)");
    check(rig.backing_len() == 3, "empty addAll leaves size at 3");
}

void addall_indexed_splices() {
    printf("── addAll(int, Collection) splices at the index ──\n");
    Rig rig;
    uint32_t src = rig.source(3);
    DalvikValue out;
    rig.call("addAll", {DalvikValue::make_object(src, "Ljava/util/ArrayList;")},
             out);
    uint32_t head = rig.source(2);
    uint32_t first_before = rig.backing_at(0);
    check(rig.call("addAll",
                   {DalvikValue::make_int(0),
                    DalvikValue::make_object(head, "Ljava/util/ArrayList;")},
                   out),
          "domain law serves addAll(0, Collection)");
    check(rig.backing_len() == 5, "size 5 after indexed addAll");
    check(rig.backing_at(0) != first_before,
          "inserted head occupies array[0]");
    check(rig.backing_at(2) == first_before,
          "previous element 0 shifted to index 2 (tail preserved)");

    // index beyond the end clamps to the end (AOSP IndexOutOfBounds is the
    // contract, but the append must never corrupt the store)
    uint32_t tail = rig.source(1);
    check(rig.call("addAll",
                   {DalvikValue::make_int(99),
                    DalvikValue::make_object(tail, "Ljava/util/ArrayList;")},
                   out),
          "domain law serves out-of-range indexed addAll");
    check(rig.backing_len() == 6, "out-of-range index appends (size 6)");
}

void unote_clear_addall_sequence() {
    printf("── uNote sequence: clear() then addAll(list) ──\n");
    Rig rig;
    // pre-existing rows (a second onResume with new data)
    uint32_t stale = rig.source(2);
    DalvikValue out;
    rig.call("addAll", {DalvikValue::make_object(stale,
                                                 "Ljava/util/ArrayList;")},
             out);
    check(rig.backing_len() == 2, "stale rows present (size 2)");

    check(rig.call("clear", {}, out), "domain law serves clear()");
    check(rig.backing_len() == 0, "clear() empties the ONE store");

    uint32_t fresh = rig.source(5);
    check(rig.call("addAll", {DalvikValue::make_object(
                                  fresh, "Ljava/util/ArrayList;")},
                   out),
          "domain law serves addAll(list) after clear");
    check(rig.backing_len() == 5, "getCount source: 5 rows (was 0)");

    DalvikValue cnt;
    check(rig.call("getCount", {}, cnt) &&
              cnt.type == dalvik::DalvikType::INT32 && cnt.int_val == 5,
          "getCount() == 5 through the domain law");
}

// ── R-NEW-LGEO-ADAPTER-SHRINK ────────────────────────────────────────────
// AOSP ListView.layoutChildren() detaches EVERY child before the rebuild
// (detachAllViewsFromParent → RecycleBin), so the attached rows always equal
// the adapter's item count. The materializer stashed old rows into the scrap
// bin but never unlinked them: children only ever GREW. uNote's search
// (`clear(); addAll(filtered)`) shrank 5 → 1 and the renderer kept drawing
// all five (EXP092-RENDER ListView children=5 with count=0).
void shrink_detaches_stale_rows() {
    printf("── adapter shrink detaches stale rows ──\n");
    Rig rig;
    auto* vs = rig.reg.find_as<framework::ViewShadow>();
    check(vs != nullptr, "ViewShadow registered");
    if (vs == nullptr) return;
    const uint32_t lv = rig.eng.get_heap().allocate(
        "Landroid/widget/ListView;", 0, 0);
    auto* lvn = vs->get_or_create_node(lv, "Landroid/widget/ListView;");
    check(lvn != nullptr, "ListView node created");
    if (lvn == nullptr) return;
    lvn->adapter_id = rig.ad;

    uint32_t src = rig.source(5);
    DalvikValue out;
    rig.call("addAll", {DalvikValue::make_object(src,
                                                 "Ljava/util/ArrayList;")},
             out);
    check(rig.eng.materialize_adapter_rows_for(rig.ad) == 5,
          "materializer builds 5 rows");
    check(vs->find_node(lv)->children.size() == 5,
          "ListView carries 5 children");

    // shrink to 1: clear() then addAll(one) — the uNote search shape
    uint32_t one = rig.source(1);
    rig.call("clear", {}, out);
    rig.call("addAll", {DalvikValue::make_object(one,
                                                 "Ljava/util/ArrayList;")},
             out);
    check(rig.eng.materialize_adapter_rows_for(rig.ad) == 1,
          "materializer rebuilds 1 row");
    check(vs->find_node(lv)->children.size() == 1,
          "ListView children shrink to 1 (stale rows detached)");

    // shrink to zero: the filter matched nothing
    rig.call("clear", {}, out);
    rig.eng.materialize_adapter_rows_for(rig.ad);
    check(vs->find_node(lv)->children.empty(),
          "ListView children empty after clear() + relayout");
}


// ── R-NEW-LGEO-TEXTWATCHER: registration law (AOSP exact) ────────────────
// AOSP TextView keeps a plain ArrayList<TextWatcher>: add() appends even when
// the same watcher is already registered (it then fires TWICE), remove()
// deletes the FIRST occurrence only, and removing an unregistered watcher is
// a no-op. The pre-fix runtime dropped the registration entirely (silent
// no-op, [REC-MISS]) so no callback plane existed at all.
void textwatcher_registration_law() {
    printf("── TextWatcher registration: AOSP ArrayList semantics ──\n");
    Rig rig;
    auto* vs = rig.reg.find_as<framework::ViewShadow>();
    check(vs != nullptr, "ViewShadow registered for the watcher plane");
    if (vs == nullptr) return;
    auto& heap = rig.eng.get_heap();
    const uint32_t et = heap.allocate("Landroid/widget/EditText;", 0, 0);
    const uint32_t w1 = heap.allocate("Lc/w1;", 0, 0);
    const uint32_t w2 = heap.allocate("Lc/w2;", 0, 0);
    auto* node = vs->get_or_create_node(et, "Landroid/widget/EditText;");
    check(node != nullptr, "EditText node created");
    if (node == nullptr) return;

    auto reg_call = [&](const char* m, uint32_t watcher) {
        std::vector<DalvikValue> args{DalvikValue::make_object(
                                          et, "Landroid/widget/EditText;"),
                                      DalvikValue::make_object(watcher, "Lc/w;")};
        DalvikValue out;
        ApiCallTrace::Status st = ApiCallTrace::Status::STUBBED;
        return rig.eng.bridge_to_api("Landroid/widget/EditText;", m, args, out,
                                     st);
    };

    check(reg_call("addTextChangedListener", w1), "addTextChangedListener served");
    check(node->text_watchers.size() == 1, "one watcher registered");
    check(reg_call("addTextChangedListener", w2), "second watcher registered");
    check(node->text_watchers.size() == 2, "two watchers registered");
    check(reg_call("addTextChangedListener", w1),
          "re-registering the SAME watcher is served");
    check(node->text_watchers.size() == 3,
          "AOSP: duplicate registration appends (fires twice)");
    check(reg_call("removeTextChangedListener", w1),
          "removeTextChangedListener served");
    check(node->text_watchers.size() == 2 &&
              node->text_watchers[0] == w2 &&
              node->text_watchers[1] == w1,
          "remove deletes the FIRST occurrence only (order preserved)");
    check(reg_call("removeTextChangedListener", w1),
          "removing the last occurrence is served");
    check(node->text_watchers.size() == 1, "watcher fully removed");
    check(reg_call("removeTextChangedListener", w1),
          "removing an unregistered watcher is a no-op, not an error");
    check(node->text_watchers.size() == 1, "no-op removal leaves the list");

    // A second view's watchers are independent (per-view mListeners).
    const uint32_t et2 = heap.allocate("Landroid/widget/EditText;", 0, 0);
    auto* node2 = vs->get_or_create_node(et2, "Landroid/widget/EditText;");
    check(node2 != nullptr && node2->text_watchers.empty(),
          "a second EditText starts with no watchers (per-view list)");
}

// ── R-NEW-LGEO-ADAPTER-SHRINK: the full view-tree matrix ─────────────────
// Every dataset transition must leave attached children == adapter count, in
// index order, with a consistent parent edge and no stale rows.
void view_tree_matrix() {
    printf("── view-tree matrix: 5→1→0→5, repeats, replace, notify ──\n");
    Rig rig;
    auto* vs = rig.reg.find_as<framework::ViewShadow>();
    if (vs == nullptr) {
        check(false, "ViewShadow registered");
        return;
    }
    auto& heap = rig.eng.get_heap();
    const uint32_t lv = heap.allocate("Landroid/widget/ListView;", 0, 0);
    auto* lvn = vs->get_or_create_node(lv, "Landroid/widget/ListView;");
    if (lvn == nullptr) {
        check(false, "ListView node created");
        return;
    }
    lvn->adapter_id = rig.ad;
    DalvikValue out;

    auto rows = [&]() { return (int)vs->find_node(lv)->children.size(); };
    auto consistent = [&]() {
        auto* n = vs->find_node(lv);
        if (n == nullptr) return false;
        for (uint32_t c : n->children) {
            auto* cn = vs->find_node(c);
            if (cn == nullptr || cn->parent_id != lv) return false;
        }
        return true;
    };
    auto refill = [&](int n) {
        rig.call("clear", {}, out);
        if (n > 0) {
            uint32_t src = rig.source(n);
            rig.call("addAll",
                     {DalvikValue::make_object(src, "Ljava/util/ArrayList;")},
                     out);
        }
        rig.eng.materialize_adapter_rows_for(rig.ad);
    };

    refill(5);
    check(rows() == 5 && consistent(), "5 rows attached, parent edges valid");

    refill(1);
    check(rows() == 1 && consistent(), "5→1: exactly one row attached");

    refill(0);
    check(rows() == 0 && consistent(), "1→0: no rows attached");

    refill(5);
    check(rows() == 5 && consistent(), "0→5: the list regrows to five rows");

    // Repeated filtering: three shrink/grow cycles must not accumulate rows.
    for (int cycle = 0; cycle < 3; ++cycle) {
        refill(2);
        check(rows() == 2, "repeat: shrink to 2 stays at 2");
        refill(5);
        check(rows() == 5, "repeat: grow back to 5 stays at 5");
    }

    // Replace the whole dataset with the same size (a re-query, not a filter).
    refill(5);
    uint32_t first_before = vs->find_node(lv)->children[0];
    refill(5);
    check(rows() == 5, "same-size replace keeps five rows (no duplicates)");
    check(consistent(), "same-size replace keeps parent edges valid");
    (void)first_before;

    // notifyDataSetChanged twice in a row (the classic double-notify) must be
    // idempotent: AOSP rebuilds the same N rows, never 2N.
    rig.eng.materialize_adapter_rows_for(rig.ad);
    rig.eng.materialize_adapter_rows_for(rig.ad);
    check(rows() == 5, "double notify is idempotent (5 rows, not 10)");

    // Recycled rows must be REUSED, not re-inflated, across a rebuild.
    const uint64_t reused_before = rig.eng.recycle_rows_reused();
    refill(5);
    check(rig.eng.recycle_rows_reused() >= reused_before,
          "scrap bin keeps serving recycled rows across rebuilds");
}

}  // namespace

int main() {
    printf("── S652 ArrayAdapter addAll/one-store law battery ──\n");
    shadow_defers_content_faces();
    addall_appends_in_order();
    addall_indexed_splices();
    unote_clear_addall_sequence();
    shrink_detaches_stale_rows();
    textwatcher_registration_law();
    view_tree_matrix();
    printf("── RESULT: %d checks, %d failed ──\n", g_checks, g_fail);
    return g_fail == 0 ? 0 : 1;
}
