// S597 — the W39/W40 menu-subsystem law battery (#597, the M58 audit's
// delivery-gap family).
//
// Law references (AOSP MenuBuilder / Menu / MenuItem / ActionMode):
//   * W39-4: removeItem(id) drops exactly the id; removeGroup(gid) drops
//     exactly the group (add()'s groupId); clear() empties; the pack is
//     the single source of truth (size/findItem/getItem all read it).
//   * W39-6: setHeaderTitle/Icon/View store on the receiver + answer the
//     receiver FLUENT; getHeaderTitle/Icon/View round-trip or null;
//     clearHeader nulls all three.
//   * W39-7: Menu.setCallback stores the callback object (the open/close
//     fire sites live in the engine's panel machinery — fire_menu_callback).
//   * W39-8: performShortcut answers the honest miss (false) until
//     shortcut fields store.
//   * W40-1..4: startActionMode mints mode+menu, dispatches the REAL
//     onCreateActionMode; the AOSP null contract (false return → null);
//     setTitle/Subtitle/CustomView fluent + getters; finish →
//     isFinishing + onDestroyActionMode; invalidate → onPrepareActionMode.
//
// Each CHECK names the law it guards.

#include "../src/framework/android_shadows.h"
#include "../src/framework/heap_adapter.h"
#include "../src/dex/dalvik_engine_impl.h"
#include "../src/framework/shadow_registry.h"
#include "../src/framework/dialog_shadow.h"

#include <cstdio>
#include <string>
#include <vector>

using namespace miniandroid;
using dalvik::DalvikExecutionEngine;
using dalvik::DalvikType;
using dalvik::DalvikValue;
using framework::ShadowRegistry;
using framework::MenuShadow;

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
    MenuShadow* ms = nullptr;

    Rig() {
        auto& heap = eng.get_heap();
        hadap = new framework::DalvikHeapAdapter(&heap, &eng);
        reg.set_heap(hadap);
        eng.set_shadow_registry(&reg);
        ms = reg.register_shadow<MenuShadow>();
    }

    uint32_t menu_of() {
        return eng.get_heap().allocate(
            "Landroidx/appcompat/view/menu/MenuBuilder;", 0, 0);
    }

    // drive MenuShadow.add through the shadow dispatch (the app path)
    framework::CallResult add(uint32_t menu, int32_t gid, int32_t iid,
                              const std::string& title) {
        framework::CallContext ctx;
        ctx.receiver_id = menu;
        ctx.class_name = "Landroidx/appcompat/view/menu/MenuBuilder;";
        ctx.method = "add";
        framework::CallContext::Arg a;
        a.kind = framework::CallContext::Arg::Kind::INT;
        a.int_val = gid; ctx.args.push_back(a);
        a = {}; a.kind = framework::CallContext::Arg::Kind::INT;
        a.int_val = iid; ctx.args.push_back(a);
        a = {}; a.kind = framework::CallContext::Arg::Kind::INT;
        a.int_val = 0; ctx.args.push_back(a);
        a = {}; a.kind = framework::CallContext::Arg::Kind::STRING;
        a.string_val = title; ctx.args.push_back(a);
        return ms->dispatch(ctx);
    }

    framework::CallResult call(uint32_t recv, const char* m,
                               std::vector<int64_t> ints = {},
                               const std::string& str = "") {
        framework::CallContext ctx;
        ctx.receiver_id = recv;
        ctx.class_name = "Landroidx/appcompat/view/menu/MenuBuilder;";
        ctx.method = m;
        for (int64_t v : ints) {
            framework::CallContext::Arg a;
            a.kind = framework::CallContext::Arg::Kind::INT;
            a.int_val = (int32_t)v;
            ctx.args.push_back(a);
        }
        if (!str.empty()) {
            framework::CallContext::Arg a;
            a.kind = framework::CallContext::Arg::Kind::STRING;
            a.string_val = str;
            ctx.args.push_back(a);
        }
        return ms->dispatch(ctx);
    }
};

}  // namespace

int main() {
    printf("S597 W39/W40 menu-subsystem law battery\n");

    Rig rig;

    // ── W39-4: the removal family ─────────────────────────────────────
    {
        uint32_t m = rig.menu_of();
        rig.add(m, 0, 11, "one");
        rig.add(m, 7, 12, "g7-a");
        rig.add(m, 7, 13, "g7-b");
        rig.add(m, 0, 14, "two");
        check(rig.ms->items_for(m) && rig.ms->items_for(m)->size() == 4,
              "W39-4: the pack seeds 4 items (add stores group_id)");

        // removeItem drops exactly the id.
        rig.call(m, "removeItem", {11});
        check(rig.ms->items_for(m)->size() == 3,
              "W39-4: removeItem(id) drops exactly the id");
        bool has11 = false;
        for (auto& e : *rig.ms->items_for(m))
            if (e.item_id == 11) has11 = true;
        check(!has11, "W39-4: the removed id no longer answers the pack");

        // removeGroup drops exactly the group.
        rig.call(m, "removeGroup", {7});
        check(rig.ms->items_for(m)->size() == 1,
              "W39-4: removeGroup(gid) drops exactly the group");
        bool has_g7 = false;
        for (auto& e : *rig.ms->items_for(m))
            if (e.group_id == 7) has_g7 = true;
        check(!has_g7, "W39-4: no group-7 entry survives removeGroup");

        // clear empties.
        rig.call(m, "clear");
        check(rig.ms->items_for(m)->size() == 0,
              "W39-4: clear() empties the pack");

        // re-add after clear works (the pack rewrite keeps the record).
        rig.add(m, 0, 21, "after");
        check(rig.ms->items_for(m)->size() == 1,
              "W39-4: re-add after clear works");
    }

    // ── W39-6: the header family ──────────────────────────────────────
    {
        uint32_t m = rig.menu_of();
        auto r = rig.call(m, "setHeaderTitle", {}, "Pick one");
        check(r.ret_kind == framework::CallResult::RetKind::OBJECT &&
                  r.object_id == m,
              "W39-6: setHeaderTitle answers the receiver FLUENT");
        r = rig.call(m, "getHeaderTitle");
        check(r.ret_kind == framework::CallResult::RetKind::STRING &&
                  r.string_val == "Pick one",
              "W39-6: getHeaderTitle round-trips");
        r = rig.call(m, "setHeaderIcon", {0x7f020001});
        check(r.ret_kind == framework::CallResult::RetKind::OBJECT &&
                  r.object_id == m,
              "W39-6: setHeaderIcon answers the receiver FLUENT");
        r = rig.call(m, "getHeaderIcon");
        check(r.ret_kind == framework::CallResult::RetKind::INT &&
                  r.int_val == 0x7f020001,
              "W39-6: getHeaderIcon round-trips");
        r = rig.call(m, "getHeaderView");
        check(r.ret_kind == framework::CallResult::RetKind::NULL_REF,
              "W39-6: getHeaderView null before a view is set");
        rig.call(m, "clearHeader");
        std::string title = "?";
        int32_t icon = -1;
        uint32_t view = 1;
        check(rig.ms->get_header(m, &title, &icon, &view),
              "W39-6: get_header accessor serves the record");
        check(title.empty() && icon == 0 && view == 0,
              "W39-6: clearHeader nulls all three header fields");
    }

    // ── W39-7: setCallback storage ────────────────────────────────────
    {
        uint32_t m = rig.menu_of();
        uint32_t cb = rig.eng.get_heap().allocate(
            "Lcom/t/TMenuCallback;", 0, 0);
        framework::CallContext ctx;
        ctx.receiver_id = m;
        ctx.class_name = "Landroidx/appcompat/view/menu/MenuBuilder;";
        ctx.method = "setCallback";
        framework::CallContext::Arg a;
        a.kind = framework::CallContext::Arg::Kind::OBJECT;
        a.object_id = cb;
        ctx.args.push_back(a);
        rig.ms->dispatch(ctx);
        check(rig.ms->menu_callback(m) == cb,
              "W39-7: setCallback stores the callback object");
        check(rig.ms->menu_callback(rig.menu_of()) == 0,
              "W39-7: an unset menu answers no callback (0)");
    }

    // ── W39-8: performShortcut honest miss ────────────────────────────
    {
        uint32_t m = rig.menu_of();
        auto r = rig.call(m, "performShortcut", {0, 0, 0});
        check(r.ret_kind == framework::CallResult::RetKind::INT &&
                  r.int_val == 0,
              "W39-8: performShortcut answers the honest miss (false)");
    }

    // ── W40-1..4: the ActionMode family (bridge-level) ────────────────
    {
        auto& heap = rig.eng.get_heap();
        // W40 getters/setters/finish on a minted mode object.
        uint32_t mode = heap.allocate("Landroid/view/ActionMode;", 0, 0);
        DalvikValue out;
        auto bridge = [&](const char* m,
                          std::vector<DalvikValue> args) -> bool {
            dalvik::ApiCallTrace::Status st =
                dalvik::ApiCallTrace::Status::STUBBED;
            return rig.eng.bridge_to_api("Landroid/view/ActionMode;", m,
                                         args, out, st, 0);
        };
        std::vector<DalvikValue> recv{DalvikValue::make_object(
            mode, "Landroid/view/ActionMode;")};
        std::vector<DalvikValue> with_title{
            DalvikValue::make_object(mode, "Landroid/view/ActionMode;"),
            DalvikValue::make_string("Contextual", 0)};
        check(bridge("setTitle", with_title),
              "W40-3: setTitle served");
        check(out.type == DalvikType::OBJECT_REF && out.object_id == mode,
              "W40-3: setTitle answers the mode FLUENT (this)");
        check(bridge("getTitle", recv),
              "W40-3: getTitle served");
        check(out.type == DalvikType::STRING_REF &&
                  out.string_val == "Contextual",
              "W40-3: getTitle round-trips");
        check(bridge("isFinishing", recv),
              "W40-4: isFinishing served");
        bool fin = (out.type == DalvikType::BOOLEAN && out.bool_val) ||
                   (out.type == DalvikType::INT32 && out.int_val != 0);
        check(!fin, "W40-4: isFinishing false before finish()");
        check(bridge("finish", recv), "W40-4: finish served (void)");
        check(bridge("isFinishing", recv), "W40-4: isFinishing re-served");
        fin = (out.type == DalvikType::BOOLEAN && out.bool_val) ||
              (out.type == DalvikType::INT32 && out.int_val != 0);
        check(fin, "W40-4: finish() flips isFinishing true");
        check(bridge("invalidate", recv),
              "W40-4: invalidate served (onPrepareActionMode path)");
        // getMenu: null before startActionMode mints one.
        check(bridge("getMenu", recv), "W40-1: getMenu served");
        check(out.object_id == 0,
              "W40-1: getMenu null on a bare mode object (no minted menu)");
    }

    printf("S597 W39/W40 battery: %d checks, %d failures\n", g_checks,
           g_fail);
    return g_fail == 0 ? 0 : 1;
}
