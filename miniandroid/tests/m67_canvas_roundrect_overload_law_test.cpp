// M67 F-D LAW TEST (#606) — Canvas.drawRoundRect overload discrimination.
//
// Source-confirmed defect (#606, comment 8029277500 + correction 8029452681,
// 2026-12-24): the active drawRoundRect handler read l/t/r/b from float
// slots 0–3, rx from slot 4 and Paint from slot 6 — the FLOAT overload only.
// The AOSP RectF overload drawRoundRect(RectF, rx, ry, Paint) puts a RectF
// OBJECT at slot 0 (rx/ry at 1/2, Paint at 3), so that form degenerated to
// (0,0,0,0) rx=0 paint=0 — NOTHING drawn for every rounded-card UI using
// the RectF form (K-3 a12_canvas_roundrect family).
//
// The fix: the same overload-dispatch law as Path.addRoundRect — >=7
// leading non-object args = float form; else read the RectF heap fields
// through read_rectf_fields (left/top/right/bottom), rx/ry from slots
// 1/2, Paint from slot 3.
//
// Rows:
//   R1  float form regression pin: op geometry + paint from slots 0–6.
//   R2  THE LAW: RectF form reads l/t/r/b from the heap fields
//       (pre-fix face: x=y=w=h=r=0 — the nothing-drawn degenerate op).
//   R3  RectF form PAINT slot: op.color is the slot-3 Paint's setColor
//       value (pre-fix face: 0xFF000000 default black).
//   R4  unresolved RectF (an object with no RectF fields) → warn-noop,
//       handled, NO op recorded.
//   R5  framebuffer equivalence: the two overloads with equivalent
//       arguments replay to byte-identical pixels (the real-render proof).
//
// Pre-fix expectation: R2, R3, R4, R5 FAIL (R1 PASS — the
// float-form pin). R4 fails pre-fix because the misread pushes a
// degenerate op instead of the law's warn-noop.
// Post-fix expectation: ALL PASS.

#include "../src/dex/dalvik_engine_impl.h"
#include "../src/framework/canvas_shadow.h"
#include "../src/framework/heap_adapter.h"
#include "../src/renderer/software_renderer.h"

#include <climits>
#include <cstdint>
#include <iostream>
#include <sstream>
#include <string>

using miniandroid::dalvik::DalvikExecutionEngine;
using miniandroid::dalvik::DalvikType;
using miniandroid::dalvik::DalvikValue;
using miniandroid::framework::CallContext;
using miniandroid::framework::CallResult;
using miniandroid::framework::CanvasShadow;
using miniandroid::framework::DalvikHeapAdapter;
using miniandroid::renderer::BitmapFont;
using miniandroid::renderer::FrameBuffer;
using miniandroid::renderer::RGBA;
using miniandroid::renderer::SoftwareCanvas;

static int g_pass = 0, g_fail = 0;
static void record(const std::string& name, bool passed,
                   const std::string& detail = "") {
    std::cout << (passed ? "  PASS  " : "  FAIL  ") << name;
    if (!detail.empty()) std::cout << " — " << detail;
    std::cout << "\n";
    if (passed) ++g_pass; else ++g_fail;
}

static void add_float(CallContext& c, float v) {
    CallContext::Arg a;
    a.kind = CallContext::Arg::Kind::FLOAT;
    a.float_val = v;
    c.args.push_back(a);
}
static void add_int(CallContext& c, int32_t v) {
    CallContext::Arg a;
    a.kind = CallContext::Arg::Kind::INT;
    a.int_val = v;
    c.args.push_back(a);
}
static void add_object(CallContext& c, uint32_t id) {
    CallContext::Arg a;
    a.kind = CallContext::Arg::Kind::OBJECT;
    a.object_id = id;
    c.args.push_back(a);
}

static CallContext mk_ctx(const std::string& cls, const std::string& m,
                          uint32_t recv) {
    CallContext c;
    c.has_receiver = true;
    c.receiver_id = recv;
    c.receiver_class = cls;
    c.class_name = cls;
    c.method = m;
    return c;
}

int main() {
    std::cout << "── M67 F-D: the drawRoundRect overload law (#606)\n";

    DalvikExecutionEngine engine;
    DalvikHeapAdapter adapter(&engine.get_heap_public(), &engine);

    // A heap RectF (10, 20, 110, 220) — the object the RectF overload
    // passes at slot 0; fields land through the same iput path a real
    // app's RectF ctor uses.
    auto& heap = engine.get_heap_public();
    const uint32_t rect_id =
        heap.allocate("Landroid/graphics/RectF;", 0, 0);
    {
        const float fields[4] = {10.f, 20.f, 110.f, 220.f};
        const char* names[4] = {"left", "top", "right", "bottom"};
        for (int i = 0; i < 4; ++i) {
            DalvikValue v;
            v.type = DalvikType::FLOAT32;
            v.float_val = fields[i];
            heap.set_object_field(rect_id, names[i], v);
        }
    }
    // An object WITHOUT RectF fields — the unresolved-arg arm.
    const uint32_t bare_id = heap.allocate("Landroid/graphics/RectF;", 0, 0);

    CanvasShadow cs;
    cs.init(&adapter);
    cs.set_canvas_size(64, 40);

    // Two paints, distinct colours.
    const uint32_t P_BLUE = 9001, P_GREEN = 9002;
    const uint32_t C_BLUE = 0xFF0000FFu, C_GREEN = 0xFF00FF00u;
    for (const auto& pp : {std::pair<uint32_t, uint32_t>{P_BLUE, C_BLUE},
                           {P_GREEN, C_GREEN}}) {
        CallContext pc = mk_ctx("Landroid/graphics/Paint;", "setColor",
                                pp.first);
        add_int(pc, (int32_t)pp.second);
        cs.dispatch(pc);
    }

    // R1 — float form regression pin (S67 foundation stays intact).
    {
        cs.begin_frame();
        CallContext c = mk_ctx("Landroid/graphics/Canvas;", "drawRoundRect",
                               7001);
        add_float(c, 10.f); add_float(c, 20.f);
        add_float(c, 110.f); add_float(c, 220.f);
        add_float(c, 8.f); add_float(c, 8.f);
        add_object(c, P_BLUE);
        const CallResult r = cs.dispatch(c);
        const auto& ops = cs.ops();
        const bool ok = r.handled && ops.size() == 1 &&
                        ops[0].x == 10.f && ops[0].y == 20.f &&
                        ops[0].w == 100.f && ops[0].h == 200.f &&
                        ops[0].r == 8.f && ops[0].color == C_BLUE;
        record("R1 float form: slots 0–6 (x10 y20 w100 h200 r8 blue)",
               ok,
               r.handled && ops.size() == 1
                   ? "op x=" + std::to_string(ops[0].x) + " y=" +
                         std::to_string(ops[0].y) + " w=" +
                         std::to_string(ops[0].w) + " h=" +
                         std::to_string(ops[0].h) + " r=" +
                         std::to_string(ops[0].r)
                   : "not handled / no op");
    }

    // R2 — THE LAW: the RectF form reads the heap fields.
    {
        cs.begin_frame();
        CallContext c = mk_ctx("Landroid/graphics/Canvas;", "drawRoundRect",
                               7001);
        add_object(c, rect_id);            // RectF (10,20,110,220)
        add_float(c, 8.f); add_float(c, 8.f);   // rx, ry
        add_object(c, P_BLUE);             // Paint at slot 3
        const CallResult r = cs.dispatch(c);
        const auto& ops = cs.ops();
        const bool ok = r.handled && ops.size() == 1 &&
                        ops[0].x == 10.f && ops[0].y == 20.f &&
                        ops[0].w == 100.f && ops[0].h == 200.f &&
                        ops[0].r == 8.f;
        record("R2 RectF form: heap fields (x10 y20 w100 h200 r8)",
               ok,
               r.handled && ops.size() == 1
                   ? "op x=" + std::to_string(ops[0].x) + " y=" +
                         std::to_string(ops[0].y) + " w=" +
                         std::to_string(ops[0].w) + " h=" +
                         std::to_string(ops[0].h) + " r=" +
                         std::to_string(ops[0].r) +
                         " — PRE-FIX face: 0,0,0,0 (nothing drawn)"
                   : "not handled / no op");
    }

    // R3 — the RectF form PAINT slot (3): the green paint rides there.
    {
        cs.begin_frame();
        CallContext c = mk_ctx("Landroid/graphics/Canvas;", "drawRoundRect",
                               7001);
        add_object(c, rect_id);
        add_float(c, 8.f); add_float(c, 8.f);
        add_object(c, P_GREEN);
        const CallResult r = cs.dispatch(c);
        const auto& ops = cs.ops();
        const bool ok = r.handled && ops.size() == 1 &&
                        ops[0].color == C_GREEN;
        std::ostringstream d;
        d << std::hex << (r.handled && ops.size() == 1 ? ops[0].color : 0);
        record("R3 RectF form: Paint slot 3 (green)",
               ok, "op.color=0x" + d.str() +
                       " — PRE-FIX face: 0xff000000 default black");
    }

    // R4 — an object WITHOUT RectF fields: warn-noop, no op.
    {
        cs.begin_frame();
        CallContext c = mk_ctx("Landroid/graphics/Canvas;", "drawRoundRect",
                               7001);
        add_object(c, bare_id);
        add_float(c, 8.f); add_float(c, 8.f);
        add_object(c, P_BLUE);
        const CallResult r = cs.dispatch(c);
        record("R4 unresolved RectF: handled noop, no op recorded",
               r.handled && cs.ops().empty(),
               "handled=" + std::string(r.handled ? "1" : "0") +
                   " ops=" + std::to_string(cs.ops().size()));
    }

    // R5 — framebuffer equivalence: same geometry through both overloads
    // replays to byte-identical pixels (the real-render proof).
    {
        BitmapFont font;
        FrameBuffer fb_f(64, 40);
        fb_f.clear(RGBA{255, 255, 255, 255});
        SoftwareCanvas cv_f(&fb_f);
        FrameBuffer fb_r(64, 40);
        fb_r.clear(RGBA{255, 255, 255, 255});
        SoftwareCanvas cv_r(&fb_r);

        CanvasShadow cs_f, cs_r;
        cs_f.init(&adapter);
        cs_r.init(&adapter);
        cs_f.set_canvas_size(64, 40);
        cs_r.set_canvas_size(64, 40);
        for (CanvasShadow* s : {&cs_f, &cs_r}) {
            CallContext pc = mk_ctx("Landroid/graphics/Paint;", "setColor",
                                    P_BLUE);
            add_int(pc, (int32_t)C_BLUE);
            s->dispatch(pc);
        }
        CallContext cf = mk_ctx("Landroid/graphics/Canvas;", "drawRoundRect",
                                7001);
        add_float(cf, 10.f); add_float(cf, 20.f);
        add_float(cf, 110.f); add_float(cf, 220.f);
        add_float(cf, 8.f); add_float(cf, 8.f);
        add_object(cf, P_BLUE);
        cs_f.begin_frame();
        cs_f.dispatch(cf);
        cs_f.replay(cv_f, font, 0, 0, 64, 40, INT_MIN, 0, 0, 0);

        CallContext cr = mk_ctx("Landroid/graphics/Canvas;", "drawRoundRect",
                                7001);
        add_object(cr, rect_id);
        add_float(cr, 8.f); add_float(cr, 8.f);
        add_object(cr, P_BLUE);
        cs_r.begin_frame();
        cs_r.dispatch(cr);
        cs_r.replay(cv_r, font, 0, 0, 64, 40, INT_MIN, 0, 0, 0);

        bool identical = true;
        int painted = 0;
        for (int y = 0; y < 40; ++y)
            for (int x = 0; x < 64; ++x) {
                const RGBA a = fb_f.get_pixel(x, y);
                const RGBA b = fb_r.get_pixel(x, y);
                if (a.r != b.r || a.g != b.g || a.b != b.b) identical = false;
                if (a.r != 255 || a.g != 255 || a.b != 255) ++painted;
            }
        record("R5 overload equivalence: byte-identical replay (both paint "
               "the same real pixels)",
               identical && painted > 0,
               identical ? std::to_string(painted) +
                               " painted pixels agree"
                         : "faces differ (painted=" +
                               std::to_string(painted) + ")");
    }

    std::cout << "\n" << g_pass << " passed, " << g_fail << " failed\n";
    return g_fail == 0 ? 0 : 1;
}
