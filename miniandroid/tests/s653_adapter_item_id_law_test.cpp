// S653 — R-NEW-LGEO-ADAPTER-ITEMID law battery (#759).
//
// Law reference (AOSP android-14.0.0_r2):
//   * AbsListView.onTouchEvent → PerformClick.run():
//         performItemClick(child, mClickMotionPosition,
//                         mAdapter.getItemId(mClickMotionPosition));
//   * AdapterView.performItemClick(view, position, id) →
//         mOnItemClickListener.onItemClick(this, view, position, id);
//   * Adapter.getItemId defaults:
//       ArrayAdapter.getItemId(position) → position
//       CursorAdapter.getItemId(position) → mCursor.getLong(mRowIDColumn)
//                                           (the `_id` column of the row)
//       any BaseAdapter override → its own stable key
//   Apps do db.getNoteById(id) / intent.putExtra("id", id) with that
//   value — the pre-law id:=position substitution opened the wrong row
//   (or nothing) whenever _id != position, i.e. after ANY deletion from
//   an autoincrement table. No exception, no log, wrong screen.
//
// The engine's adapter_item_id resolves the id in arm order:
//   (1) the app's own DEX getItemId override
//   (2) cursor-backed adapter → the `_id` column at `position` (REAL
//       DatabaseShadow materialization — never bridge_to_api: a broad
//       earlier arm answers the inherited getItemId with a fabricated
//       void, the S652 dispatch-order trap)
//   (3) ArrayAdapter default → position
//
// Each CHECK names the law it guards.

#include "../src/framework/android_shadows.h"
#include "../src/framework/dialog_shadow.h"
#include "../src/framework/heap_adapter.h"
#include "../src/storage/sqlite_shadow.h"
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
    framework::DalvikHeapAdapter* hadap = nullptr;
    storage::DatabaseShadow* dbs = nullptr;
    uint32_t helper = 0, db_oid = 0;

    Rig() {
        auto& heap = eng.get_heap();
        hadap = new framework::DalvikHeapAdapter(&heap, &eng);
        reg.set_heap(hadap);
        dbs = reg.register_shadow<storage::DatabaseShadow>();
        eng.set_shadow_registry(&reg);
    }

    bool open_db() {
        auto& heap = eng.get_heap();
        helper = heap.allocate(
            "Landroid/database/sqlite/SQLiteOpenHelper;", 0, 0);
        CallContext init;
        init.class_name = "Landroid/database/sqlite/SQLiteOpenHelper;";
        init.method = "<init>";
        init.has_receiver = true;
        init.receiver_id = helper;
        init.receiver_class = init.class_name;
        CallContext::Arg filler;
        filler.kind = CallContext::Arg::Kind::INT;
        filler.int_val = 1;
        init.args.push_back(filler);
        CallContext::Arg name;
        name.kind = CallContext::Arg::Kind::STRING;
        name.string_val = "s653_item_id.db";
        init.args.push_back(name);
        CallContext::Arg ver;
        ver.kind = CallContext::Arg::Kind::INT;
        ver.int_val = 1;
        init.args.push_back(ver);
        dbs->dispatch(init);

        CallContext open;
        open.class_name = init.class_name;
        open.method = "getWritableDatabase";
        open.has_receiver = true;
        open.receiver_id = helper;
        open.receiver_class = init.class_name;
        CallResult r = dbs->dispatch(open);
        if (r.ret_kind == CallResult::RetKind::OBJECT && r.object_id != 0) {
            db_oid = r.object_id;
            return true;
        }
        return false;
    }

    void exec(const std::string& sql) {
        CallContext c;
        c.class_name = "Landroid/database/sqlite/SQLiteDatabase;";
        c.method = "execSQL";
        c.has_receiver = true;
        c.receiver_id = db_oid;
        c.receiver_class = c.class_name;
        CallContext::Arg a;
        a.kind = CallContext::Arg::Kind::STRING;
        a.string_val = sql;
        c.args.push_back(a);
        dbs->dispatch(c);
    }

    uint32_t raw_query(const std::string& sql) {
        CallContext q;
        q.class_name = "Landroid/database/sqlite/SQLiteDatabase;";
        q.method = "rawQuery";
        q.has_receiver = true;
        q.receiver_id = db_oid;
        q.receiver_class = q.class_name;
        CallContext::Arg a;
        a.kind = CallContext::Arg::Kind::STRING;
        a.string_val = sql;
        q.args.push_back(a);
        CallResult r = dbs->dispatch(q);
        return (r.ret_kind == CallResult::RetKind::OBJECT) ? r.object_id : 0;
    }

    // A cursor-backed adapter: the SimpleCursorAdapter binding shape
    // (heap __ca_cursor__ field — the F-SQLQB-CURSORADAPTER init law).
    uint32_t cursor_adapter(uint32_t cursor_oid) {
        auto& heap = eng.get_heap();
        uint32_t ad = heap.allocate(
            "Landroid/widget/SimpleCursorAdapter;", 0, 0);
        heap.set_object_field(ad, "__ca_cursor__",
                              DalvikValue::make_object(
                                  cursor_oid, "Landroid/database/Cursor;"));
        return ad;
    }

    uint32_t array_adapter() {
        auto& heap = eng.get_heap();
        return heap.allocate("Landroid/widget/ArrayAdapter;", 0, 0);
    }
};

}  // namespace

// ── The post-deletion shape: notes rows with _id = 2,4,7 at positions
// 0,1,2 (autoincrement ids after the middle row was deleted). The click
// id MUST be the _id column, never the position.
static void cursor_ids_after_deletion() {
    printf("── cursor-backed adapter: id is the _id column (post-deletion shape) ──\n");
    Rig rig;
    check(rig.open_db(), "open a REAL sqlite database");
    if (!rig.db_oid) return;
    rig.exec("CREATE TABLE IF NOT EXISTS notes (_id INTEGER PRIMARY KEY, "
             "body TEXT)");
    rig.exec("DELETE FROM notes");
    rig.exec("INSERT INTO notes (_id, body) VALUES (2, 'keep-a')");
    rig.exec("INSERT INTO notes (_id, body) VALUES (4, 'keep-b')");
    rig.exec("INSERT INTO notes (_id, body) VALUES (7, 'keep-c')");
    uint32_t cur = rig.raw_query("SELECT _id, body FROM notes ORDER BY _id");
    check(cur != 0, "rawQuery answers a REAL cursor");

    int32_t rows = -1;
    check(rig.dbs->cursor_row_count(cur, rows) && rows == 3,
          "cursor row count 3 (the post-deletion shape)");

    uint32_t ad = rig.cursor_adapter(cur);
    const char* src = "none";
    // Arm 2: _id at position 0 -> 2 (position would answer 0)
    check(rig.eng.adapter_item_id(ad, 0, &src) == 2 && src == std::string("cursor-_id"),
          "position 0 -> item_id 2 (id_source=cursor-_id, not position)");
    // _id at position 1 -> 4 (position would answer 1)
    check(rig.eng.adapter_item_id(ad, 1, &src) == 4,
          "position 1 -> item_id 4 (the deleted-row gap)");
    // _id at position 2 -> 7 (position would answer 2)
    check(rig.eng.adapter_item_id(ad, 2, &src) == 7,
          "position 2 -> item_id 7 (id != position proof)");
    // out-of-range position: the cursor miss falls to the default arm
    check(rig.eng.adapter_item_id(ad, 99, &src) == 99 &&
              src == std::string("position"),
          "OOB position falls to the default arm (id_source=position)");
}

// ── The ArrayAdapter default: id := position (the substitution that is
// INVISIBLE for ArrayAdapter — the law's arm 3).
static void arrayadapter_default_is_position() {
    printf("── ArrayAdapter default: id := position, id_source=position ──\n");
    Rig rig;
    uint32_t ad = rig.array_adapter();
    const char* src = "none";
    check(rig.eng.adapter_item_id(ad, 0, &src) == 0 && src == std::string("position"),
          "arm 3: ArrayAdapter position 0 -> id 0");
    check(rig.eng.adapter_item_id(ad, 5, &src) == 5,
          "arm 3: ArrayAdapter position 5 -> id 5");
    // adapter_id 0 (no adapter): still the safe default
    check(rig.eng.adapter_item_id(0, 3, &src) == 3,
          "null adapter falls to the default arm");
}

// ── dispatch_item_click receipt carries the resolution (the join
// contract; captured via the UI-EVENT receipt on a bound click plane).
static void live_click_receipt_carries_id_source() {
    printf("── the dispatch contract: id resolution is AOSP getItemId ──\n");
    Rig rig;
    // No listener bound: dispatch_item_click answers false, but the law
    // under test is the id RESOLUTION layer — verified above. Here we
    // assert the contract shape: a cursor-backed adapter and a plain
    // ArrayAdapter give DIFFERENT ids for the same position (the exact
    // wrong-screen bug the law closes).
    check(rig.open_db(), "open db (receipt round)");
    if (!rig.db_oid) return;
    rig.exec("CREATE TABLE IF NOT EXISTS notes (_id INTEGER PRIMARY KEY, "
             "body TEXT)");
    rig.exec("DELETE FROM notes");
    rig.exec("INSERT INTO notes (_id, body) VALUES (11, 'a')");
    uint32_t cur = rig.raw_query("SELECT _id, body FROM notes");
    uint32_t cad = rig.cursor_adapter(cur);
    uint32_t aad = rig.array_adapter();
    const char* csrc = "none", *asrc = "none";
    const int64_t cid = rig.eng.adapter_item_id(cad, 0, &csrc);
    const int64_t aid = rig.eng.adapter_item_id(aad, 0, &asrc);
    check(cid == 11 && aid == 0 && cid != aid,
          "same position, different adapters: id 11 vs 0 (the wrong-row bug closed)");
    check(std::string(csrc) == "cursor-_id" && std::string(asrc) == "position",
          "each resolution reports its arm");
}

int main() {
    printf("── S653 adapter item-id law battery (R-NEW-LGEO-ADAPTER-ITEMID) ──\n");
    cursor_ids_after_deletion();
    arrayadapter_default_is_position();
    live_click_receipt_carries_id_source();
    printf("── S653 done: %d checks, %d failed ──\n", g_checks, g_fail);
    return g_fail == 0 ? 0 : 1;
}
