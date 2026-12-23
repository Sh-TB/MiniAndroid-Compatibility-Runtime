// M49 GEOMETRY FAMILY LAW TEST — battery member #108.
//
// WHY THIS TEST EXISTS (F-NEW-938, the F777-3 follow-up): the m49geo
// probe (run/m49/probe_geo2, main `0b104aa8`) pinned that every
// Rect/RectF/Point/PointF mutator/accessor beyond set() (F-NEW-897),
// intersect (this TU's older law), width/height and isEmpty was a SILENT
// NO-OP or a typed default: union/offset/offsetTo/inset/sort never wrote
// fields; contains answered false; centerX/centerY answered 0; equals
// answered false on identical rects; toString printed the default object
// form and toShortString answered null; round/roundOut left the out-rect
// at (0,0,0,0); setIntersect answered false; Point(Point)/PointF(Point)
// copy ctors stored (0,0); Point.offset/PointF.offset no-ops.
//
// Rows R1..R22 drive the REAL bridge dispatch (bridge_to_api) with the
// AOSP semantics (Rect.java / RectF.java / Point.java / PointF.java).

#include "../src/dex/dalvik_engine_impl.h"
#include "../src/framework/android_shadows.h"
#include "../src/framework/heap_adapter.h"
#include "../src/framework/shadow_registry.h"

#include <cstdint>
#include <iostream>
#include <memory>
#include <string>
#include <vector>

using miniandroid::dalvik::DalvikExecutionEngine;
using miniandroid::dalvik::DalvikType;
using miniandroid::dalvik::DalvikValue;
using miniandroid::dalvik::ApiCallTrace;
namespace flw = miniandroid::framework;

static int g_pass = 0, g_fail = 0;
static void record(const std::string& name, bool passed,
                    const std::string& detail = "") {
    std::cout << (passed ? "[PASS] " : "[FAIL] ") << name;
    if (!passed && !detail.empty()) std::cout << " — " << detail;
    std::cout << "\n";
    passed ? ++g_pass : ++g_fail;
}

static bool bridge(DalvikExecutionEngine& e, const std::string& cls,
                   const std::string& m, const std::vector<DalvikValue>& args,
                   DalvikValue& out,
                   ApiCallTrace::Status& st) {
    return e.bridge_to_api(cls, m, args, out, st, 0);
}

// A Rect with int fields / a RectF with float fields (the storage the
// F-NEW-169b ctor law and F-NEW-897 set-law write).
static uint32_t make_rect(DalvikExecutionEngine& e, bool rectf,
                           int32_t l, int32_t t, int32_t r, int32_t b) {
    auto& heap = e.get_heap_public();
    const char* cls = rectf ? "Landroid/graphics/RectF;"
                             : "Landroid/graphics/Rect;";
    uint32_t id = heap.allocate(cls, 0, 0);
    if (auto* o = heap.get(id)) {
        if (rectf) {
            o->fields["left"]   = DalvikValue::make_float((float)l);
            o->fields["top"]    = DalvikValue::make_float((float)t);
            o->fields["right"]  = DalvikValue::make_float((float)r);
            o->fields["bottom"] = DalvikValue::make_float((float)b);
        } else {
            o->fields["left"]   = DalvikValue::make_int(l);
            o->fields["top"]    = DalvikValue::make_int(t);
            o->fields["right"]  = DalvikValue::make_int(r);
            o->fields["bottom"] = DalvikValue::make_int(b);
        }
    }
    return id;
}

static uint32_t make_point(DalvikExecutionEngine& e, bool ptf,
                            float x, float y) {
    auto& heap = e.get_heap_public();
    const char* cls = ptf ? "Landroid/graphics/PointF;"
                           : "Landroid/graphics/Point;";
    uint32_t id = heap.allocate(cls, 0, 0);
    if (auto* o = heap.get(id)) {
        if (ptf) {
            o->fields["x"] = DalvikValue::make_float(x);
            o->fields["y"] = DalvikValue::make_float(y);
        } else {
            o->fields["x"] = DalvikValue::make_int((int32_t)x);
            o->fields["y"] = DalvikValue::make_int((int32_t)y);
        }
    }
    return id;
}

static float fieldf(DalvikExecutionEngine& e, uint32_t id,
                    const char* f) {
    auto v = e.get_heap_public().get_object_field(id, f);
    if (!v.has_value()) return 0.f;
    if (v->type == DalvikType::FLOAT32) return v->float_val;
    if (v->type == DalvikType::INT32) return (float)v->int_val;
    return 0.f;
}

static std::string rect_str(DalvikExecutionEngine& e, uint32_t id) {
    char buf[96];
    snprintf(buf, sizeof buf, "%.0f,%.0f,%.0f,%.0f",
             fieldf(e, id, "left"), fieldf(e, id, "top"),
             fieldf(e, id, "right"), fieldf(e, id, "bottom"));
    return buf;
}

static bool call(DalvikExecutionEngine& e, uint32_t recv,
                 const char* cls, const char* m,
                 std::vector<DalvikValue> tail, DalvikValue& out,
                 ApiCallTrace::Status& st) {
    std::vector<DalvikValue> args;
    args.push_back(DalvikValue::make_object(recv, cls));
    for (auto& v : tail) args.push_back(v);
    return bridge(e, cls, m, args, out, st);
}

static std::string out_string(DalvikExecutionEngine& e, DalvikValue& out) {
    (void)e;
    if (out.type == DalvikType::STRING_REF) return (std::string)out.string_val;
    return "<NOT-STRING>";
}

static DalvikValue I(int32_t v) { return DalvikValue::make_int(v); }
static DalvikValue F(float v) { return DalvikValue::make_float(v); }
static DalvikValue O(uint32_t id, const char* cls) {
    return DalvikValue::make_object(id, cls);
}

int main() {
    std::cout << "── M49: the geometry-mutator family law (F-NEW-938)\n";
    DalvikExecutionEngine e;
    auto& heapr = e.get_heap_public();
    (void)heapr;
    flw::ShadowRegistry registry;
    flw::register_platform_shadows(registry);
    auto heap_adapter =
        std::make_unique<flw::DalvikHeapAdapter>(&heapr, &e);
    registry.set_heap(heap_adapter.get());
    e.set_shadow_registry(&registry);
    ApiCallTrace::Status st = ApiCallTrace::Status::MISSING;
    DalvikValue out;

    // R1 Rect.union(IIII): (0,0,10,10) ∪ (5,5,20,20) → (0,0,20,20)
    {
        uint32_t r = make_rect(e, false, 0, 0, 10, 10);
        call(e, r, "Landroid/graphics/Rect;", "union",
             {I(5), I(5), I(20), I(20)}, out, st);
        record("R1 rect.union4", rect_str(e, r) == "0,0,20,20", rect_str(e, r));
    }
    // R2 Rect.union(Rect)
    {
        uint32_t r = make_rect(e, false, 0, 0, 10, 10);
        uint32_t o = make_rect(e, false, 5, 5, 20, 20);
        call(e, r, "Landroid/graphics/Rect;", "union", {O(o, "Landroid/graphics/Rect;")}, out, st);
        record("R2 rect.unionR", rect_str(e, r) == "0,0,20,20", rect_str(e, r));
    }
    // R3 Rect.union(point): (0,0,10,10) ∪ (25,3) → (0,0,25,10)
    {
        uint32_t r = make_rect(e, false, 0, 0, 10, 10);
        call(e, r, "Landroid/graphics/Rect;", "union", {I(25), I(3)}, out, st);
        record("R3 rect.unionPt", rect_str(e, r) == "0,0,25,10", rect_str(e, r));
    }
    // R4 RectF.union(FFFF)
    {
        uint32_t r = make_rect(e, true, 0, 0, 10, 10);
        call(e, r, "Landroid/graphics/RectF;", "union",
             {F(5), F(5), F(20), F(20)}, out, st);
        record("R4 rectf.union4", rect_str(e, r) == "0,0,20,20", rect_str(e, r));
    }
    // R5 Rect.offset(5,7): (0,0,10,10) → (5,7,15,17)
    {
        uint32_t r = make_rect(e, false, 0, 0, 10, 10);
        call(e, r, "Landroid/graphics/Rect;", "offset", {I(5), I(7)}, out, st);
        record("R5 rect.offset", rect_str(e, r) == "5,7,15,17", rect_str(e, r));
    }
    // R6 Rect.offsetTo(1,1): (5,7,15,17) → (1,1,11,11)
    {
        uint32_t r = make_rect(e, false, 5, 7, 15, 17);
        call(e, r, "Landroid/graphics/Rect;", "offsetTo", {I(1), I(1)}, out, st);
        record("R6 rect.offsetTo", rect_str(e, r) == "1,1,11,11", rect_str(e, r));
    }
    // R7 Rect.inset(2,3): (1,1,11,11) → (3,4,9,8)
    {
        uint32_t r = make_rect(e, false, 1, 1, 11, 11);
        call(e, r, "Landroid/graphics/Rect;", "inset", {I(2), I(3)}, out, st);
        record("R7 rect.inset2", rect_str(e, r) == "3,4,9,8", rect_str(e, r));
    }
    // R8 Rect.inset(IIII): (3,4,9,8) inset(1,2,3,4) → (4,6,6,4)
    {
        uint32_t r = make_rect(e, false, 3, 4, 9, 8);
        call(e, r, "Landroid/graphics/Rect;", "inset",
             {I(1), I(2), I(3), I(4)}, out, st);
        record("R8 rect.inset4", rect_str(e, r) == "4,6,6,4", rect_str(e, r));
    }
    // R9 Rect.contains(x,y) inclusive: (3,4,9,8): (4,5)∈ true; (2,4) false;
    //    (9,8) true (right/bottom inclusive)
    {
        uint32_t r = make_rect(e, false, 3, 4, 9, 8);
        bool a = call(e, r, "Landroid/graphics/Rect;", "contains", {I(4), I(5)}, out, st)
                 && out.int_val != 0;
        bool b = call(e, r, "Landroid/graphics/Rect;", "contains", {I(2), I(4)}, out, st)
                 && out.int_val != 0;
        bool c = call(e, r, "Landroid/graphics/Rect;", "contains", {I(9), I(8)}, out, st)
                 && out.int_val != 0;
        record("R9 rect.containsXY", a && !b && c,
               "in=" + std::to_string(a) + " out=" + std::to_string(b) + " edge=" + std::to_string(c));
    }
    // R10 Rect.contains(Rect): (0,0,10,10) ⊃ (2,2,8,8) true; (2,2,12,8) false
    {
        uint32_t r = make_rect(e, false, 0, 0, 10, 10);
        uint32_t in = make_rect(e, false, 2, 2, 8, 8);
        uint32_t out2 = make_rect(e, false, 2, 2, 12, 8);
        bool a = call(e, r, "Landroid/graphics/Rect;", "contains", {O(in, "Landroid/graphics/Rect;")}, out, st) && out.int_val != 0;
        bool b = call(e, r, "Landroid/graphics/Rect;", "contains", {O(out2, "Landroid/graphics/Rect;")}, out, st) && out.int_val != 0;
        record("R10 rect.containsRect", a && !b,
               "in=" + std::to_string(a) + " out=" + std::to_string(b));
    }
    // R11 centerX/centerY on (3,4,9,8): (3+9)>>1=6, (4+8)>>1=6;
    //     exactCenterX 6.0f. Negative case: (-3,0,2,5): cx=(-3+2)>>1 = -1
    //     (arithmetic shift, NOT 0).
    {
        uint32_t r = make_rect(e, false, 3, 4, 9, 8);
        call(e, r, "Landroid/graphics/Rect;", "centerX", {}, out, st);
        int32_t cx = out.int_val;
        call(e, r, "Landroid/graphics/Rect;", "centerY", {}, out, st);
        int32_t cy = out.int_val;
        call(e, r, "Landroid/graphics/Rect;", "exactCenterX", {}, out, st);
        float ecx = out.float_val;
        uint32_t n = make_rect(e, false, -3, 0, 2, 5);
        call(e, n, "Landroid/graphics/Rect;", "centerX", {}, out, st);
        int32_t ncx = out.int_val;
        record("R11 rect.centers", cx == 6 && cy == 6 && ecx == 6.0f && ncx == -1,
               "cx=" + std::to_string(cx) + " cy=" + std::to_string(cy) +
               " ecx=" + std::to_string(ecx) + " ncx=" + std::to_string(ncx));
    }
    // R12 RectF.centerX float: (1,2,4,6) → 2.5f / 4.0f
    {
        uint32_t r = make_rect(e, true, 1, 2, 4, 6);
        call(e, r, "Landroid/graphics/RectF;", "centerX", {}, out, st);
        float cx = out.float_val;
        call(e, r, "Landroid/graphics/RectF;", "centerY", {}, out, st);
        float cy = out.float_val;
        record("R12 rectf.centers", cx == 2.5f && cy == 4.0f,
               "cx=" + std::to_string(cx) + " cy=" + std::to_string(cy));
    }
    // R13 Rect.equals: identical → true; different → false
    {
        uint32_t a = make_rect(e, false, 1, 2, 3, 4);
        uint32_t b = make_rect(e, false, 1, 2, 3, 4);
        uint32_t c = make_rect(e, false, 1, 2, 3, 5);
        bool eq = call(e, a, "Landroid/graphics/Rect;", "equals", {O(b, "Landroid/graphics/Rect;")}, out, st) && out.int_val != 0;
        bool ne = call(e, a, "Landroid/graphics/Rect;", "equals", {O(c, "Landroid/graphics/Rect;")}, out, st) && out.int_val != 0;
        record("R13 rect.equals", eq && !ne,
               "eq=" + std::to_string(eq) + " ne=" + std::to_string(ne));
    }
    // R14 Rect.hashCode: AOSP 31-chain (seed left) — computed in-test
    {
        uint32_t r = make_rect(e, false, 1, 2, 3, 4);
        call(e, r, "Landroid/graphics/Rect;", "hashCode", {}, out, st);
        int32_t got = out.int_val;
        int32_t want = 1;
        want = 31 * want + 2;
        want = 31 * want + 3;
        want = 31 * want + 4;
        record("R14 rect.hashCode", got == want,
               "got=" + std::to_string(got) + " want=" + std::to_string(want));
    }
    // R15 Rect.toString / toShortString: "Rect(1, 2, 3, 4)" / "[1,2,3,4]"
    {
        uint32_t r = make_rect(e, false, 1, 2, 3, 4);
        call(e, r, "Landroid/graphics/Rect;", "toString", {}, out, st);
        std::string s = out_string(e, out);
        call(e, r, "Landroid/graphics/Rect;", "toShortString", {}, out, st);
        std::string s2 = out_string(e, out);
        record("R15 rect.toString", s == "Rect(1, 2, 3, 4)" && s2 == "[1,2,3,4]",
               "s=[" + s + "] short=[" + s2 + "]");
    }
    // R16 RectF.toString: "RectF(1.5, 2.5, 3.5, 4.5)"
    {
        auto& heap = e.get_heap_public();
        uint32_t r = make_rect(e, true, 1, 2, 3, 4);
        if (auto* o = heap.get(r)) {
            o->fields["left"] = DalvikValue::make_float(1.5f);
            o->fields["top"] = DalvikValue::make_float(2.5f);
            o->fields["right"] = DalvikValue::make_float(3.5f);
            o->fields["bottom"] = DalvikValue::make_float(4.5f);
        }
        call(e, r, "Landroid/graphics/RectF;", "toString", {}, out, st);
        std::string s = out_string(e, out);
        record("R16 rectf.toString", s == "RectF(1.5, 2.5, 3.5, 4.5)", "s=[" + s + "]");
    }
    // R17 Rect.sort: (10,20,0,0) → (0,0,10,20)
    {
        uint32_t r = make_rect(e, false, 10, 20, 0, 0);
        call(e, r, "Landroid/graphics/Rect;", "sort", {}, out, st);
        record("R17 rect.sort", rect_str(e, r) == "0,0,10,20", rect_str(e, r));
    }
    // R18 Rect.setIntersect: (0,0,10,10)∧(5,5,20,20) → true + (5,5,10,10);
    //     disjoint → false + receiver untouched
    {
        uint32_t r = make_rect(e, false, 0, 0, 10, 10);
        uint32_t a = make_rect(e, false, 0, 0, 10, 10);
        uint32_t b = make_rect(e, false, 5, 5, 20, 20);
        bool t1 = call(e, r, "Landroid/graphics/Rect;", "setIntersect",
                       {O(a, "Landroid/graphics/Rect;"), O(b, "Landroid/graphics/Rect;")}, out, st)
                  && out.int_val != 0;
        std::string got = rect_str(e, r);
        uint32_t r2 = make_rect(e, false, 0, 0, 10, 10);
        uint32_t a2 = make_rect(e, false, 0, 0, 10, 10);
        uint32_t b2 = make_rect(e, false, 30, 30, 40, 40);
        bool t2 = call(e, r2, "Landroid/graphics/Rect;", "setIntersect",
                       {O(a2, "Landroid/graphics/Rect;"), O(b2, "Landroid/graphics/Rect;")}, out, st)
                  && out.int_val != 0;
        record("R18 rect.setIntersect",
               t1 && got == "5,5,10,10" && !t2 && rect_str(e, r2) == "0,0,10,10",
               "t1=" + std::to_string(t1) + " got=" + got +
               " t2=" + std::to_string(t2) + " kept=" + rect_str(e, r2));
    }
    // R19 RectF.round / roundOut on (0.5,1.5,10.5,20.5):
    //     round → (1,2,11,21) [floor(x+0.5)]; roundOut → (0,1,11,21)
    //     [floor(l,t), ceil(r,b)]
    {
        auto& heap = e.get_heap_public();
        uint32_t f = make_rect(e, true, 0, 1, 10, 20);
        if (auto* o = heap.get(f)) {
            o->fields["left"] = DalvikValue::make_float(0.5f);
            o->fields["top"] = DalvikValue::make_float(1.5f);
            o->fields["right"] = DalvikValue::make_float(10.5f);
            o->fields["bottom"] = DalvikValue::make_float(20.5f);
        }
        uint32_t i1 = make_rect(e, false, 0, 0, 0, 0);
        uint32_t i2 = make_rect(e, false, 0, 0, 0, 0);
        call(e, f, "Landroid/graphics/RectF;", "round", {O(i1, "Landroid/graphics/Rect;")}, out, st);
        std::string r1 = rect_str(e, i1);
        call(e, f, "Landroid/graphics/RectF;", "roundOut", {O(i2, "Landroid/graphics/Rect;")}, out, st);
        std::string r2 = rect_str(e, i2);
        record("R19 rectf.round/roundOut",
               r1 == "1,2,11,21" && r2 == "0,1,11,21",
               "round=" + r1 + " roundOut=" + r2);
    }
    // R20 RectF.inset(2,2): (0,0,10,10) → (2,2,8,8)
    {
        uint32_t r = make_rect(e, true, 0, 0, 10, 10);
        call(e, r, "Landroid/graphics/RectF;", "inset", {F(2), F(2)}, out, st);
        record("R20 rectf.inset", rect_str(e, r) == "2,2,8,8", rect_str(e, r));
    }
    // R21 RectF.contains(x,y): (5,5,10,10): (6,6) true; (4,6) false
    {
        uint32_t r = make_rect(e, true, 5, 5, 10, 10);
        bool a = call(e, r, "Landroid/graphics/RectF;", "contains", {F(6), F(6)}, out, st) && out.int_val != 0;
        bool b = call(e, r, "Landroid/graphics/RectF;", "contains", {F(4), F(6)}, out, st) && out.int_val != 0;
        record("R21 rectf.contains", a && !b,
               "in=" + std::to_string(a) + " out=" + std::to_string(b));
    }
    // R22 Point copy-ctor + offset; PointF.offset
    {
        uint32_t p = make_point(e, false, 5, 6);
        // copy ctor: <init>(Point) on a FRESH object
        auto& heap = e.get_heap_public();
        uint32_t q = heap.allocate("Landroid/graphics/Point;", 0, 0);
        call(e, q, "Landroid/graphics/Point;", "<init>",
             {O(p, "Landroid/graphics/Point;")}, out, st);
        float qx = fieldf(e, q, "x"), qy = fieldf(e, q, "y");
        call(e, p, "Landroid/graphics/Point;", "offset", {I(1), I(1)}, out, st);
        float px = fieldf(e, p, "x"), py = fieldf(e, p, "y");
        uint32_t pf = make_point(e, true, 3.5f, 4.5f);
        call(e, pf, "Landroid/graphics/PointF;", "offset", {F(0.5f), F(0.5f)}, out, st);
        float fx = fieldf(e, pf, "x"), fy = fieldf(e, pf, "y");
        record("R22 point.copy/offset",
               qx == 5 && qy == 6 && px == 6 && py == 7 && fx == 4 && fy == 5,
               "q=" + std::to_string(qx) + "," + std::to_string(qy) +
               " p=" + std::to_string(px) + "," + std::to_string(py) +
               " pf=" + std::to_string(fx) + "," + std::to_string(fy));
    }

    std::cout << "M49 GEOMETRY FAMILY LAW: " << g_pass << " pass, "
              << g_fail << " fail\n";
    return g_fail == 0 ? 0 : 1;
}
