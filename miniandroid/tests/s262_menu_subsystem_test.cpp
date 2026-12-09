// S262 (ENG-116, MW-008) — the options-menu subsystem battery.
// ADAPTER-LEVEL proof of the MenuShadow store + the engine laws' contracts
// (the runtime receipts on CPU Stats 26 are the application-level evidence,
// recorded on the register). English-only per the standing instruction in
// issue #734.
//   1. MenuShadow handles_class claims the menu family only.
//   2. menu.add(...) mints a MenuItemImpl and stores the entry.
//   3. MenuItem.setTitle/getItemId round-trip through the SAME store.
//   4. add_item (the engine's inflate-law entry) registers id/title/icon.
//   5. findItem/size/getItem honor the AOSP contracts.
//   6. items_for exposes the store to the row materializer; entry_for_item
//      and menu_for_item back the tap dispatch.
#include "../src/framework/android_shadows.h"
#include "../src/framework/dialog_shadow.h"
#include "../src/framework/heap_adapter.h"

#include <cstdio>
#include <string>

#include "../src/dex/dalvik_engine_impl.h"
#include "../src/framework/shadow_registry.h"  // S16 (S13-split IWYU): instantiates ShadowRegistry

using namespace miniandroid;
using dalvik::DalvikExecutionEngine;
using framework::CallContext;
using framework::CallResult;
using framework::ShadowRegistry;

static int g_pass = 0, g_fail = 0;
static void check(bool ok, const std::string& what) {
    if (ok) { g_pass++; printf("  PASS: %s\n", what.c_str()); }
    else    { g_fail++; printf("  FAIL: %s\n", what.c_str()); }
}

static CallContext menu_ctx(const char* cls, const char* m, uint32_t recv) {
    CallContext ctx;
    ctx.class_name = cls;
    ctx.method = m;
    ctx.has_receiver = true;
    ctx.receiver_id = recv;
    ctx.receiver_class = cls;
    return ctx;
}

static void menu_store_battery() {
    printf("── S262 (ENG-116) options-menu store battery ──\n");
    DalvikExecutionEngine eng;
    auto& heap = eng.get_heap();
    framework::DalvikHeapAdapter hadap(&heap, &eng);
    ShadowRegistry reg;
    reg.set_heap(&hadap);
    framework::MenuShadow* ms = reg.register_shadow<framework::MenuShadow>();
    eng.set_shadow_registry(&reg);

    // 1) class claim
    check(ms->handles_class("Landroid/view/Menu;") &&
              ms->handles_class("Landroidx/appcompat/view/menu/MenuBuilder;") &&
              ms->handles_class("Landroidx/appcompat/view/menu/MenuItemImpl;") &&
              ms->handles_class("Landroid/view/MenuItem;"),
          "handles_class claims the menu family");
    check(!ms->handles_class("Landroid/widget/TextView;") &&
              !ms->handles_class("Landroid/view/View;"),
          "handles_class does NOT claim non-menu classes");

    const uint32_t menu_oid = heap.allocate("Landroidx/appcompat/view/menu/MenuBuilder;", 0, 0);

    // 2) menu.add(0, id, 0, title) mints a MenuItemImpl
    auto add_item_call = [&](const char* title, int id) {
        CallContext ctx = menu_ctx("Landroidx/appcompat/view/menu/MenuBuilder;",
                                   "add", menu_oid);
        CallContext::Arg a;
        a.kind = CallContext::Arg::Kind::INT; a.int_val = 0;
        ctx.args.push_back(a);
        a.kind = CallContext::Arg::Kind::INT; a.int_val = id;
        ctx.args.push_back(a);
        a.kind = CallContext::Arg::Kind::INT; a.int_val = 0;
        ctx.args.push_back(a);
        a.kind = CallContext::Arg::Kind::STRING; a.string_val = title;
        ctx.args.push_back(a);
        return ms->dispatch(ctx);
    };
    CallResult r1 = add_item_call("Settings", 0x7f0e0033);
    CallResult r2 = add_item_call("Show Notification", 0x7f0e0034);
    check(r1.handled && r1.ret_kind == CallResult::RetKind::OBJECT &&
              r1.object_id != 0,
          "menu.add mints a MenuItemImpl object (item 1)");
    check(r2.handled && r2.object_id != 0 && r2.object_id != r1.object_id,
          "menu.add mints a DISTINCT MenuItemImpl (item 2)");

    // 3) getItemId + setTitle round-trip
    CallContext gid = menu_ctx("Landroidx/appcompat/view/menu/MenuItemImpl;",
                               "getItemId", r1.object_id);
    CallResult ri = ms->dispatch(gid);
    check(ri.handled && ri.ret_kind == CallResult::RetKind::INT &&
              ri.int_val == 0x7f0e0033,
          "getItemId returns the add-time id");
    CallContext st = menu_ctx("Landroidx/appcompat/view/menu/MenuItemImpl;",
                              "setTitle", r1.object_id);
    CallContext::Arg a;
    a.kind = CallContext::Arg::Kind::STRING; a.string_val = "Configuración";
    st.args.push_back(a);
    check(ms->dispatch(st).handled, "setTitle accepted");
    const auto* items = ms->items_for(menu_oid);
    check(items && items->size() == 2 &&
              (*items)[0].title == "Configuración" &&
              (*items)[1].title == "Show Notification",
          "the store carries the mutation (same object identity)");

    // 4) the engine inflate-law entry (add_item) registers id/title/icon
    uint32_t m3 = ms->add_item(menu_oid, 0x7f0e0035, "About", 0x7f0b0042);
    check(m3 != 0, "add_item (engine entry) mints an item oid");
    const auto* e3 = ms->entry_for_item(m3);
    check(e3 && e3->item_id == 0x7f0e0035 && e3->title == "About" &&
              e3->icon_res == 0x7f0b0042,
          "entry_for_item resolves id/title/icon (tap-dispatch source)");
    check(ms->menu_for_item(m3) == menu_oid,
          "menu_for_item routes the tap dispatch to the owning menu");

    // 5) findItem / size / getItem (AOSP contracts)
    CallContext fi = menu_ctx("Landroidx/appcompat/view/menu/MenuBuilder;",
                              "findItem", menu_oid);
    a.kind = CallContext::Arg::Kind::INT; a.int_val = 0x7f0e0034;
    fi.args.push_back(a);
    CallResult rf = ms->dispatch(fi);
    check(rf.handled && rf.ret_kind == CallResult::RetKind::OBJECT &&
              rf.object_id == r2.object_id,
          "findItem(id) returns the exact item object");
    CallContext sz = menu_ctx("Landroidx/appcompat/view/menu/MenuBuilder;",
                              "size", menu_oid);
    CallResult rs = ms->dispatch(sz);
    check(rs.handled && rs.ret_kind == CallResult::RetKind::INT &&
              rs.int_val == 3,
          "size() == 3 after three adds");
    CallContext gi = menu_ctx("Landroidx/appcompat/view/menu/MenuBuilder;",
                              "getItem", menu_oid);
    a.kind = CallContext::Arg::Kind::INT; a.int_val = 2;
    gi.args.push_back(a);
    CallResult rg = ms->dispatch(gi);
    check(rg.handled && rg.ret_kind == CallResult::RetKind::OBJECT &&
              rg.object_id == m3,
          "getItem(2) returns the engine-minted item");

    // 6) clear() honors the AOSP contract
    CallContext cl = menu_ctx("Landroidx/appcompat/view/menu/MenuBuilder;",
                              "clear", menu_oid);
    check(ms->dispatch(cl).handled, "clear() accepted");
    const auto* after_clear = ms->items_for(menu_oid);
    check(after_clear == nullptr || after_clear->empty(),
          "clear() empties the store");
}

int main() {
    printf("── S262 options-menu battery (ENG-116) ──\n");
    menu_store_battery();
    printf("── RESULT: %d passed, %d failed ──\n", g_pass, g_fail);
    return g_fail == 0 ? 0 : 1;
}
