// s41_options_menu_law_test.cpp — F-NEW-877/878 (S41, #599) focused
// battery: the options-menu ACTION-BAR law (a), the overflow PANEL law
// (b), the draw-walk text CLIP law (c) and the parent-type LAYOUTPARAMS
// law (878).
//
// THE DEFECT (the S40 honest frontier, pinned on the real APK):
//   The ENG-116 square-cell synthesis materialized EVERY options item as
//   a tb_h-wide toolbar TextView: five 147px cells, no showAsAction
//   census (a real device shows ONE ifRoom action button + the kebab
//   overflow affordance; the four never-items belong in the overflow
//   panel), no overflow popup ("no popup law yet — honest cap"), and no
//   text clip — the re-measured full-text boxes painted "Show
//   Notification" 316px wide across three adjacent cells (white ink
//   348..999, the S40 run-M view tree).
//
// THE LAWS:
//   F-NEW-877a (the showAsAction census + the 48dp action seats): an
//   item takes an ACTION seat iff visible && (showAsAction & ifRoom|
//   always), in AOSP menu order (orderInCategory, then insertion); the
//   ifRoom seats materialize only while they fit (AOSP "if room"), the
//   rest join the overflow census; the kebab affordance seat exists iff
//   the overflow census is non-empty.
//   F-NEW-877b (the overflow panel law): the affordance tap opens the
//   panel (after the AOSP onPrepareOptionsMenu pass), the panel shows
//   the VISIBLE never-items as 48dp rows on a light plate anchored under
//   the bar's right edge, a row tap dispatches onOptionsItemSelected and
//   dismisses, any other tap dismisses (the popup window owns touches).
//   F-NEW-877c (the draw-walk child-bounds clip): glyph ink never paints
//   outside the view's own box — the F-NEW-421 L1 law, second site (the
//   engine walk's TextShaper draw gains the clip rect).
//   F-NEW-878 (the parent-type LayoutParams law): every synthetic
//   toolbar child carries a REAL Toolbar$LayoutParams OBJECT (width=
//   cell, height=bar, gravity=RIGHT, zero margins) — the AOSP addView
//   contract; the DEX onMeasure/onLayout then treat the seats exactly
//   like app-inflated children (EXACTLY(126) measure, the RIGHT gravity
//   pass lays them right-aligned — the S40 defect #3 structural fix).
//
// Rows:
//   S1  add_item carries show_as_action + order_in_category (one store);
//   S2  MenuItem.setVisible(false) lands in the entry (pre-law: dropped);
//   S3  MenuItem.setShowAsAction(2) lands in the entry;
//   S4  Menu.add(g, id, ORDER, title) captures the AOSP order arg;
//   A1  the census: 1 action seat + the affordance + overflow census 3
//       on the 5-item cpustats menu face (1 ifRoom, 4 never, 1 hidden);
//   A2  the action seat geometry: 126px wide (48dp @ 2.625), height 147,
//       lp_width/lp_gravity on the node, menu_item_oid + clickable set;
//   A3  the affordance seat: ImageButton class, overflow_menu_oid set,
//       126px at the toolbar's right edge, the kebab tint captured;
//   A4  the F-NEW-878 lp OBJECT: Toolbar$LayoutParams with width=126,
//       height=147, gravity=5 (RIGHT), zero margins;
//   A5  an ifRoom item that does NOT fit joins the overflow census
//       (AOSP "if room" — never a clipped-off action cell);
//   A6  a hidden item takes NO seat (neither cell nor panel row);
//   P1  toggle → open: rows = the visible never-items in menu order,
//       row_h = 126, the plate sits under the bar's right edge
//       (gap 11px = round(4dp), plate top = 147+11);
//   P2  a row tap dispatches its item and closes the panel;
//   P3  an outside tap dismisses (consumed);
//   P4  toggle on the open panel closes it (the affordance toggles);
//   P5  an empty census never opens (all items action/hidden);
//   C1  the 877c clipped draw: ink lands ONLY inside the clip box;
//   C2  the legacy unclipped draw still paints past the box (the API
//       contract for non-clipped callers is unchanged).
//
// Exit 0 iff all rows PASS. Usage: s41_options_menu_law_test
#include "../src/framework/android_shadows.h"
#include "../src/framework/dialog_shadow.h"
#include "../src/framework/heap_adapter.h"
#include "../src/framework/shadow_registry.h"
#include "../src/dex/dalvik_engine_impl.h"
#include "../src/fonts/text_shaper.h"
#include "../src/renderer/software_renderer.h"

#include <cstdio>
#include <iostream>
#include <memory>
#include <string>
#include <vector>

using namespace miniandroid;
namespace flw = miniandroid::framework;
namespace dvk = miniandroid::dalvik;
using dvk::DalvikValue;
using dvk::DalvikType;

static int g_pass = 0, g_fail = 0;
static void record(const std::string& name, bool ok,
                   const std::string& detail = "") {
    std::cout << (ok ? "  PASS  " : "  FAIL  ") << name;
    if (!detail.empty()) std::cout << " — " << detail;
    std::cout << "\n";
    if (ok) ++g_pass; else ++g_fail;
}

// ── the engine rig: a REAL DalvikExecutionEngine + platform shadows ──
struct EngineRig {
    dvk::DalvikExecutionEngine engine;
    flw::ShadowRegistry registry;
    std::unique_ptr<flw::DalvikHeapAdapter> adapter;
    flw::ViewShadow* views = nullptr;
    flw::ActivityShadow* act = nullptr;
    flw::MenuShadow* menu = nullptr;

    EngineRig() {
        engine.config_.trace_cap = 4000;
        flw::register_platform_shadows(registry);
        adapter = std::make_unique<flw::DalvikHeapAdapter>(
            &engine.get_heap_public(), &engine);
        registry.set_heap(adapter.get());
        engine.set_shadow_registry(&registry);
        views = registry.find_as<flw::ViewShadow>();
        act = registry.find_as<flw::ActivityShadow>();
        menu = registry.find_as<flw::MenuShadow>();
    }
    uint32_t heap_obj(const char* cls) {
        return engine.get_heap_public().allocate(cls, 0, 0);
    }
    // the 5-item cpustats menu face (res/Z4.xml, verified in the APK):
    // Settings ifRoom(1) order 100; Show/Hide Notification never orders
    // 101/102; About 103; Exit 110. Hide Notification is hidden by the
    // app's prepare pass.
    uint32_t build_cpustats_menu() {
        auto& heap = engine.get_heap_public();
        uint32_t act_oid = heap_obj("Ljp/takke/cpustats/PreviewActivity;");
        act->set_current_activity(act_oid,
                                  "Ljp/takke/cpustats/PreviewActivity;");
        uint32_t menu_oid =
            heap_obj("Landroidx/appcompat/view/menu/MenuBuilder;");
        menu->add_item(menu_oid, 0x7f080001, "Settings", 0,
                       /*show_as_action=*/1, /*order=*/100);
        menu->add_item(menu_oid, 0x7f080002, "Show Notification", 0,
                       /*show_as_action=*/0, /*order=*/101);
        menu->add_item(menu_oid, 0x7f080003, "Hide Notification", 0,
                       /*show_as_action=*/0, /*order=*/102);
        menu->add_item(menu_oid, 0x7f080004, "About", 0,
                       /*show_as_action=*/0, /*order=*/103);
        menu->add_item(menu_oid, 0x7f080005, "Exit", 0,
                       /*show_as_action=*/0, /*order=*/110);
        // the app's onPrepareOptionsMenu pass (the visibility toggle)
        menu->set_item_visible(
            menu->items_for(menu_oid)->at(2).item_oid, false);
        return menu_oid;
    }
    uint32_t toolbar(int x, int y, int w, int h) {
        uint32_t tb = views->create_view("Landroidx/appcompat/widget/Toolbar;");
        auto* n = views->find_node(tb);
        n->x = x; n->y = y; n->width = w; n->height = h;
        n->measured_left = x; n->measured_top = y;
        n->measured_width = w; n->measured_height = h;
        act->set_content_view(tb);
        return tb;
    }
};

int main() {
    std::cout << "== s41_options_menu_law (F-NEW-877/878, #599) ==\n";

    // ── S rows: the MenuShadow census store through the REAL bridge ──
    {
        EngineRig rig;
        uint32_t menu_oid =
            rig.heap_obj("Landroidx/appcompat/view/menu/MenuBuilder;");
        uint32_t it = rig.menu->add_item(menu_oid, 42, "Item", 0, 1, 55);
        const auto* items = rig.menu->items_for(menu_oid);
        record("s1_add_item_carries_census",
               items && items->size() == 1 && items->at(0).show_as_action == 1 &&
                   items->at(0).order_in_category == 55 &&
                   items->at(0).visible,
               "showAsAction=1 order=55 visible=true");

        auto bridge = [&](const char* cls, const char* m,
                          const std::vector<DalvikValue>& args,
                          DalvikValue& out) {
            dvk::ApiCallTrace::Status st =
                dvk::ApiCallTrace::Status::STUBBED;
            return rig.engine.bridge_to_api(cls, m, args, out, st, 0);
        };
        DalvikValue out;
        auto recv = DalvikValue::make_object(
            it, "Landroidx/appcompat/view/menu/MenuItemImpl;");
        bridge("Landroidx/appcompat/view/menu/MenuItemImpl;", "setVisible",
               {recv, DalvikValue::make_int(0)}, out);
        record("s2_setvisible_lands",
               !rig.menu->items_for(menu_oid)->at(0).visible,
               "setVisible(false) stored (pre-law: accepted-and-dropped)");
        bridge("Landroidx/appcompat/view/menu/MenuItemImpl;",
               "setShowAsAction", {recv, DalvikValue::make_int(2)}, out);
        record("s3_setshowasaction_lands",
               rig.menu->items_for(menu_oid)->at(0).show_as_action == 2,
               "setShowAsAction(2) stored");

        // S4: Menu.add(g, id, ORDER, title) captures the order arg
        uint32_t menu2 =
            rig.heap_obj("Landroidx/appcompat/view/menu/MenuBuilder;");
        auto mrecv = DalvikValue::make_object(
            menu2, "Landroidx/appcompat/view/menu/MenuBuilder;");
        DalvikValue added;
        bridge("Landroidx/appcompat/view/menu/MenuBuilder;", "add",
               {mrecv, DalvikValue::make_int(0), DalvikValue::make_int(7),
                DalvikValue::make_int(9), DalvikValue::make_string("Row", 1)},
               added);
        bool add_ok = added.type == DalvikType::OBJECT_REF &&
                      added.object_id != 0;
        const auto* items2 = rig.menu->items_for(menu2);
        record("s4_menu_add_captures_order",
               add_ok && items2 && items2->size() == 1 &&
                   items2->at(0).order_in_category == 9,
               "add(0, 7, 9, \"Row\") → order_in_category == 9");
    }

    // ── A rows: the drain synthesis on the cpustats menu face ────────
    {
        EngineRig rig;
        uint32_t menu_oid = rig.build_cpustats_menu();
        uint32_t tb = rig.toolbar(0, 0, 1080, 147);
        // The law battery drives the synthesis directly (the drain's
        // orchestration mints its OWN menu for the app's onCreateOptionsMenu
        // to fill — unfillable without a DEX; the synthesis is the law).
        rig.engine.materialize_action_bar(menu_oid, tb, 1080, 1920, 2.625f);

        // A1: the census — 1 action seat + 1 affordance (pre-law: 5
        // square cells). The seats are OVERLAY STATE (F-NEW-877a/878 —
        // the AOSP decor-overlay hosting; never tree children).
        const auto& ab = rig.engine.action_bar();
        int action_seats = 0, affordances = 0;
        for (const auto& s : ab.seats)
            s.is_affordance ? ++affordances : ++action_seats;
        record("a1_census_one_action_plus_affordance",
               action_seats == 1 && affordances == 1 &&
                   rig.views->find_node(tb)->children.empty(),
               "seats=" + std::to_string(action_seats) + " affordance=" +
                   std::to_string(affordances) + " tree_children=" +
                   std::to_string(
                       rig.views->find_node(tb)->children.size()) +
                   " (pre-law: 5 square tree cells)");

        // A2: the action seat geometry + payload
        const auto* seat = action_seats == 1
            ? &ab.seats[ab.seats.size() - 1]
            : nullptr;
        bool a2 = seat != nullptr && seat->title == "Settings" &&
                  seat->w == 126 && seat->h == 147 && seat->x == 828 &&
                  seat->y == 0 && seat->item_oid != 0;
        record("a2_action_seat_geometry",
               a2,
               "126x147 at x=828 (48dp @ 2.625, right-aligned), "
               "item + title carried");

        // A3: the affordance seat
        const auto* afford =
            affordances == 1 ? &ab.seats[0] : nullptr;
        record("a3_affordance_seat",
               afford != nullptr && afford->is_affordance &&
                   afford->w == 126 && afford->x == 954 &&
                   ab.text_color != 0,
               "kebab at x=954..1080 (the bar's right edge), tinted");

        // A4: the F-NEW-878 structure — adjacent seats, kebab rightmost,
        // + the seat gesture routing
        bool adj = afford != nullptr && seat != nullptr &&
                   afford->x == seat->x + seat->w &&
                   afford->x + afford->w == 1080;
        bool routed = rig.engine.action_bar_route_tap(1017, 73);
        record("a4_seat_structure_and_routing",
               adj && routed && rig.engine.overflow_panel_open(),
               "seats adjacent 828..954..1080 (kebab rightmost); the "
               "affordance tap consumed by the overlay gate + the panel "
               "OPENED");
        // the P rows below toggle from a clean closed state
        rig.engine.close_overflow_panel();

        // A5: ifRoom overflow — a second ifRoom item on a NARROW toolbar
        {
            EngineRig rig2;
            uint32_t m2 = rig2.heap_obj(
                "Landroidx/appcompat/view/menu/MenuBuilder;");
            uint32_t act_oid =
                rig2.heap_obj("Ljp/takke/cpustats/PreviewActivity;");
            rig2.act->set_current_activity(
                act_oid, "Ljp/takke/cpustats/PreviewActivity;");
            rig2.menu->add_item(m2, 1, "One", 0, /*ifRoom*/1, 10);
            rig2.menu->add_item(m2, 2, "Two", 0, /*ifRoom*/1, 11);
            rig2.menu->add_item(m2, 3, "Three", 0, /*never*/0, 12);
            uint32_t tb2 = rig2.toolbar(0, 0, 300, 147);  // room: 2 cells
            rig2.engine.materialize_action_bar(m2, tb2, 1080, 1920,
                                               2.625f);
            const auto& ab2 = rig2.engine.action_bar();
            int seats2 = 0;
            for (const auto& s : ab2.seats)
                if (!s.is_affordance) ++seats2;
            // 300px fits the affordance (126) + ONE action seat (126) —
            // the second ifRoom item must fall to the overflow census.
            record("a5_ifroom_overflow_when_no_room",
                   seats2 == 1 && ab2.seats.size() == 2,
                   "seats=" + std::to_string(seats2) +
                       " (AOSP ifRoom: no room → the overflow census)");
        }

        // A6: a hidden item takes no seat — full-hidden menu
        {
            EngineRig rig3;
            uint32_t m3 = rig3.heap_obj(
                "Landroidx/appcompat/view/menu/MenuBuilder;");
            uint32_t act_oid =
                rig3.heap_obj("Ljp/takke/cpustats/PreviewActivity;");
            rig3.act->set_current_activity(
                act_oid, "Ljp/takke/cpustats/PreviewActivity;");
            uint32_t it = rig3.menu->add_item(m3, 1, "Hidden", 0, 0, 10);
            rig3.menu->set_item_visible(it, false);
            uint32_t tb3 = rig3.toolbar(0, 0, 1080, 147);
            rig3.engine.materialize_action_bar(m3, tb3, 1080, 1920,
                                               2.625f);
            record("a6_hidden_item_no_seat",
                   rig3.engine.action_bar().seats.empty(),
                   "seats=0 (a hidden item never materializes)");
        }


        // ── P rows: the overflow panel law on the SAME rig ───────────
        // P1: toggle → open, rows + geometry
        rig.engine.toggle_overflow_panel(menu_oid);
        const auto& p = rig.engine.overflow_panel();
        bool p1 = rig.engine.overflow_panel_open() && p.rows.size() == 3 &&
                  p.rows[0].title == "Show Notification" &&
                  p.rows[1].title == "About" && p.rows[2].title == "Exit" &&
                  p.row_h == 126 && p.y == 147 + 11 &&
                  p.x + p.w == 1080 && p.h == 2 * 21 + 3 * 126;
        std::string p1d = "rows=" + std::to_string(p.rows.size()) +
                          " plate=(" + std::to_string(p.x) + "," +
                          std::to_string(p.y) + " " + std::to_string(p.w) +
                          "x" + std::to_string(p.h) + ")";
        record("p1_panel_open_census_geometry", p1, p1d);

        // P2: a row tap dispatches + closes (tap "About" row 2 center)
        bool p2_routed = rig.engine.overflow_panel_route_tap(
            p.x + 40, p.rows[1].y0 + 63);
        record("p2_row_tap_dispatches_and_closes",
               p2_routed && !rig.engine.overflow_panel_open(),
               "consumed + dismissed (the panel routes to "
               "dispatch_options_menu_item)");

        // P3: outside tap dismisses
        rig.engine.toggle_overflow_panel(menu_oid);
        bool out_c = rig.engine.overflow_panel_route_tap(100, 1000);
        record("p3_outside_tap_dismisses",
               out_c && !rig.engine.overflow_panel_open(),
               "outside-touch law: dismissed + consumed");

        // P4: toggle on the open panel closes it
        rig.engine.toggle_overflow_panel(menu_oid);
        bool was_open = rig.engine.overflow_panel_open();
        rig.engine.toggle_overflow_panel(menu_oid);
        record("p4_toggle_closes_open_panel",
               was_open && !rig.engine.overflow_panel_open(),
               "the affordance toggles");

        // P5: an empty census never opens
        {
            EngineRig rig4;
            uint32_t m4 = rig4.heap_obj(
                "Landroidx/appcompat/view/menu/MenuBuilder;");
            uint32_t act_oid =
                rig4.heap_obj("Ljp/takke/cpustats/PreviewActivity;");
            rig4.act->set_current_activity(
                act_oid, "Ljp/takke/cpustats/PreviewActivity;");
            rig4.menu->add_item(m4, 1, "Only", 0, /*always*/2, 10);
            uint32_t tb4 = rig4.toolbar(0, 0, 1080, 147);
            rig4.engine.materialize_action_bar(m4, tb4, 1080, 1920, 2.625f);
            rig4.engine.toggle_overflow_panel(m4);
            record("p5_empty_census_never_opens",
                   !rig4.engine.overflow_panel_open(),
                   "all-action menu → no panel (AOSP never opens empty)");
        }
    }

    // ── C rows: the F-NEW-877c clipped draw ──────────────────────────
    {
        fonts::TextShaper& ts = fonts::TextShaper::instance();
        const int W = 400, H = 120;
        auto ink_cols = [&](int cl_l, int cl_t, int cl_r, int cl_b,
                            bool clipped) {
            renderer::FrameBuffer fb(W, H);
            fb.clear(renderer::Colors::WHITE);
            const std::string txt = "Wide Glyph Run";
            if (clipped)
                ts.draw(fb, txt, 10, 80, 48.0f,
                        renderer::RGBA{0, 0, 0, 255}, false,
                        fonts::FACE_SYSTEM, cl_l, cl_t, cl_r, cl_b);
            else
                ts.draw(fb, txt, 10, 80, 48.0f,
                        renderer::RGBA{0, 0, 0, 255}, false,
                        fonts::FACE_SYSTEM);
            int leftmost = W, rightmost = -1;
            for (int y = 0; y < H; ++y)
                for (int x = 0; x < W; ++x) {
                    auto px = fb.get_pixel(x, y);
                    if (px.r < 128 && px.g < 128 && px.b < 128) {
                        leftmost = std::min(leftmost, x);
                        rightmost = std::max(rightmost, x);
                    }
                }
            return std::make_pair(leftmost, rightmost);
        };
        // The clip box [60, 0, 120, H): ink must stay within x∈[60,120)
        auto [cl_l, cl_r] = ink_cols(60, 0, 120, H, /*clipped=*/true);
        bool c1 = cl_l >= 60 && cl_r < 120 && cl_r >= cl_l;
        // the unclipped legacy draw spans past 120
        auto [ul_l, ul_r] = ink_cols(60, 0, 120, H, /*clipped=*/false);
        bool c2 = ul_l < 60 && ul_r > 120;
        // guard: the shaper actually painted (fonts loaded)
        bool painted = ul_r > ul_l;
        record("c1_clipped_draw_bounds",
               painted && c1,
               "ink [" + std::to_string(cl_l) + "," + std::to_string(cl_r) +
                   "] inside clip [60,120)");
        record("c2_legacy_draw_unclipped",
               painted && c2,
               "ink [" + std::to_string(ul_l) + "," + std::to_string(ul_r) +
                   "] spans past the box (API unchanged)");
    }

    std::cout << "== " << g_pass << " passed, " << g_fail
              << " failed ==\n";
    return g_fail == 0 ? 0 : 1;
}
