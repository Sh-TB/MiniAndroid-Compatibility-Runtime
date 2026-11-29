// T283 — LAYOUT-GEOMETRY-002 (#713): the TableLayout column law battery.
//
// The original fix (branch layout-geometry-001-fixes, commits 976f97bc /
// ec7bf965) was never pushed and is LOST (Main Coder ledger L-004). This
// battery re-proves the AOSP law from the issue's measured contract:
//   * Pass 1  findLargestCells      (TableLayout.java:497-556)
//   * Pass 2  shrink/stretch/collapse (TableLayout.java:558-632)
//   * Pass 3  cell measured EXACTLY at its column slice, span = the sum
//             of the spanned slices (TableRow.java:191-249, 95-99)
// The pre-law failure face: col 1 started at x=33 in row A and x=242 in
// row B (ragged) and a span cell rendered 94px instead of the full box.
#include "../src/resources/layout_inflater.h"
#include "../src/resources/arsc_parser.h"
#include "../src/apk/apk_parser.h"
#include "../src/framework/android_shadows.h"
#include "../src/framework/heap_adapter.h"
#include "../src/dex/dalvik_engine_impl.h"

#include <cstdio>
#include <string>

using namespace miniandroid;

static int g_checks = 0, g_fail = 0;
static void check(bool ok, const std::string& what) {
    g_checks++;
    if (!ok) { g_fail++; printf("  FAIL: %s\n", what.c_str()); }
    else      printf("  PASS: %s\n", what.c_str());
}

struct Rig {
    dalvik::DalvikHeap heap;
    framework::DalvikHeapAdapter heap_adapter{&heap};
    framework::ViewShadow views;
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
    void measure(uint32_t root) {
        // measure_layout = the canonical measure+layout law (the production
        // path; the TableLayout column law lives in its layout phase).
        inflater.measure_layout(&views, root);
    }
    framework::ViewShadow::ViewNode* get(uint32_t id) { return views.find_node(id); }
};

int main() {
    printf("== T283: TableLayout column law (#713 LAYOUT-GEOMETRY-002) ==\n");

    {
        printf("[r1] shared column width — ragged-columns face\n");
        Rig r;
        // content box 1000 wide (no padding), cells with fixed widths.
        uint32_t table = r.node("Landroid/widget/TableLayout;", 0, 1000, -2);
        uint32_t rowA = r.node("Landroid/widget/TableRow;", table, -1, -2);
        uint32_t a0 = r.node("Landroid/view/View;", rowA, 100, 40);
        uint32_t a1 = r.node("Landroid/view/View;", rowA, 200, 40);
        uint32_t rowB = r.node("Landroid/widget/TableRow;", table, -1, -2);
        uint32_t b0 = r.node("Landroid/view/View;", rowB, 150, 40);
        uint32_t b1 = r.node("Landroid/view/View;", rowB, 80, 40);
        r.measure(table);
        // findLargestCells: col0 = max(100,150) = 150, col1 = max(200,80) = 200.
        check(r.get(b0)->x == r.get(a0)->x,
              "col0 aligned: rowB cell0 x == rowA cell0 x");
        check(r.get(b1)->x == r.get(a1)->x,
              "col1 aligned: rowB cell1 x == rowA cell1 x (pre-law face was x=33 vs x=242)");
        // The column boundary = the COLUMN width (150, the max preferred),
        // NOT the fixed cell's painted width (100) — a fixed cell sits
        // inside its slice, the slice advances by the column law.
        check(r.get(a1)->x == r.get(a0)->x + 150,
              "col1 slice starts at the col0 COLUMN boundary (150 max preferred)");
        check(r.get(a0)->width == 100 && r.get(a1)->x == r.get(a0)->x + 150,
              "fixed 100 cell occupies only its spec inside the 150 slice (AOSP child-spec law)");
        check(r.get(a0)->width == 100 && r.get(b0)->width == 150,
              "fixed-width cells keep their own spec inside the column (AOSP child-spec law)");
        check(r.get(rowA)->height == 40 && r.get(rowB)->height == 40,
              "row height = max cell height");
    }
    {
        printf("[r2] layout_span — the 94px face\n");
        Rig r;
        uint32_t table = r.node("Landroid/widget/TableLayout;", 0, 1000, -2);
        uint32_t row = r.node("Landroid/widget/TableRow;", table, -1, -2);
        uint32_t c0 = r.node("Landroid/view/View;", row, 100, 40);
        uint32_t span = r.node("Landroid/view/View;", row, 300, 40);
        r.get(span)->layout_span = 2;
        r.measure(table);
        // findLargestCells splits the span cell's 300px preference evenly
        // across col1+col2 (150 each) — the Pass-3 slice = 300, the SUM law.
        // The pre-law face rendered this cell at 94px (own width only).
        check(r.get(span)->x == r.get(c0)->x + r.get(c0)->width,
              "span cell starts at the col0 boundary");
        check(r.get(span)->width == 300,
              "span cell width = the SUM of its spanned slices (300 = 150+150)");
    }
    {
        printf("[r3] stretchColumns — the 596px-deficit absorption face\n");
        Rig r;
        uint32_t table = r.node("Landroid/widget/TableLayout;", 0, 1000, -2);
        r.get(table)->tl_stretch.push_back(1);
        uint32_t row = r.node("Landroid/widget/TableRow;", table, -1, -2);
        uint32_t c0 = r.node("Landroid/view/View;", row, 400, 40);
        uint32_t c1 = r.node("Landroid/view/View;", row, -1, 40);
        r.measure(table);
        // leftover = 1000 − 400 = 600 → the stretch column absorbs it all;
        // the MATCH_PARENT cell resolves EXACTLY at the stretched slice.
        check(r.get(c1)->width == 600,
              "stretch col absorbs the whole leftover (400 + 200 = 600)");
        check(r.get(c0)->width == 400, "non-stretch col keeps its width");
        check(r.get(c1)->x == r.get(c0)->x + 400,
              "stretch col starts at the fixed col boundary");
        check(r.get(row)->width == 1000, "row fills the table content width");
    }
    {
        printf("[r4] collapseColumns — the 0-width slice law\n");
        Rig r;
        uint32_t table = r.node("Landroid/widget/TableLayout;", 0, 1000, -2);
        r.get(table)->tl_collapse.push_back(1);
        uint32_t row = r.node("Landroid/widget/TableRow;", table, -1, -2);
        uint32_t c0 = r.node("Landroid/view/View;", row, 300, 40);
        uint32_t c1 = r.node("Landroid/view/View;", row, 200, 40);
        uint32_t c2 = r.node("Landroid/view/View;", row, 100, 40);
        r.measure(table);
        check(r.get(c1)->width == 0, "collapsed col renders 0-width");
        check(r.get(c2)->x == r.get(c1)->x,
              "col2 slice begins where col1 collapsed (no gap)");
        check(r.get(c0)->width == 300 && r.get(c2)->width == 100,
              "surviving cols keep their widths");
    }
    {
        printf("[r5] no stretch spec — leftover stays on the RIGHT\n");
        Rig r;
        uint32_t table = r.node("Landroid/widget/TableLayout;", 0, 1000, -2);
        uint32_t row = r.node("Landroid/widget/TableRow;", table, -1, -2);
        uint32_t c0 = r.node("Landroid/view/View;", row, 300, 40);
        uint32_t c1 = r.node("Landroid/view/View;", row, 200, 40);
        r.measure(table);
        check(r.get(c0)->width == 300 && r.get(c1)->width == 200,
              "columns keep preferred widths (no silent stretch)");
        check(r.get(c1)->x == r.get(c0)->x + 300,
              "left-packed (AOSP default: leftover right)");
    }
    {
        printf("[r6] layout_column — explicit association\n");
        Rig r;
        uint32_t table = r.node("Landroid/widget/TableLayout;", 0, 1000, -2);
        uint32_t row = r.node("Landroid/widget/TableRow;", table, -1, -2);
        uint32_t c0 = r.node("Landroid/view/View;", row, 100, 40);
        uint32_t c1 = r.node("Landroid/view/View;", row, 100, 40);
        r.get(c1)->layout_column = 2;  // skips col1 entirely
        uint32_t row2 = r.node("Landroid/widget/TableRow;", table, -1, -2);
        uint32_t d0 = r.node("Landroid/view/View;", row2, 120, 40);
        uint32_t d1 = r.node("Landroid/view/View;", row2, 140, 40);
        r.measure(table);
        // col0 = max(100,120)=120; d1 FLOWS into col1 (=140); c1 pinned to
        // col2. c1.x = col0+col1 = 120+140 = 260 — the explicit column law
        // pins the SLOT, the x still sums the real column widths.
        check(r.get(c1)->x == r.get(c0)->x + 120 + 140,
              "explicit column=2 cell sits at col0+col1 boundary (slot pinned, x real)");
        check(r.get(d1)->x == r.get(d0)->x + 120,
              "flowing row: d1 takes col1 (120, the col0 max width)");
        {
            // dedicated sparse case: ONE row, layout_column=2 → col1 empty.
            Rig r2;
            uint32_t t2 = r2.node("Landroid/widget/TableLayout;", 0, 1000, -2);
            uint32_t row2 = r2.node("Landroid/widget/TableRow;", t2, -1, -2);
            uint32_t e0 = r2.node("Landroid/view/View;", row2, 150, 40);
            uint32_t e1 = r2.node("Landroid/view/View;", row2, 90, 40);
            r2.get(e1)->layout_column = 2;
            r2.measure(t2);
            check(r2.get(e1)->x == r2.get(e0)->x + 150,
                  "sparse col1 (no occupant) contributes a 0-width slice (150 + 0)");
        }
    }
    {
        printf("[r7] wrap measure of a TableLayout = the row stack\n");
        Rig r;
        uint32_t table = r.node("Landroid/widget/TableLayout;", 0, -2, -2);
        uint32_t rowA = r.node("Landroid/widget/TableRow;", table, -1, -2);
        r.node("Landroid/view/View;", rowA, 100, 30);
        uint32_t rowB = r.node("Landroid/widget/TableRow;", table, -1, -2);
        r.node("Landroid/view/View;", rowB, 100, 50);
        r.measure(table);
        check(r.get(table)->measured_height == 80,
              "wrap table height = sum of row heights (30 + 50)");
        check(r.get(rowB)->y == r.get(rowA)->y + r.get(rowA)->height,
              "rows stack top-down");
    }

    printf("== T283: %d checks, %d failures ==\n", g_checks, g_fail);
    return g_fail == 0 ? 0 : 1;
}
