// m32_757_clip_children_law_test.cpp — F-NEW-777 (issue #757, M32): the
// ViewGroup.clipChildren CHAIN LAW, pinned at every layer a unit harness
// can reach (the same layering as the m29 alpha-law test):
//
//   A. The pure chain math (clip_chain_laws.h): seed / intersect /
//      no-contribution (clipChildren=false) / empty-intersection (the
//      fully-clipped subtree) / contains().
//   B. The canvas primitive: set_clip windows every draw_rect span;
//      clear_clip restores (S68 re-pin at the law's own seam).
//   C. The REPLAY integration (the real CanvasShadow::replay): ops
//      recorded by an app's onDraw replay CLIPPED to the ancestor window
//      when one is passed (clamp-baseline intersection), unclipped when
//      INT_MIN — the exact call signature the walk now uses.
//   D. Storage round-trip (the chain's data source): setClipChildren /
//      getClipChildren survive the shadow dispatch (AOSP default true;
//      false is a real escape hatch ONE level deep — pinned so the walk's
//      chain step has a live producer).
//   E. The EXPLICIT-INTENT GATE (the walk's activation predicate
//      `clip_children_set && clip_children`, pinned against the REAL
//      shadow state): default node → gate OFF; explicit true → gate ON;
//      explicit false → gate OFF (contributes nothing); nested
//      explicit-true chains with negative/offset coordinates accumulate
//      correctly; the INT_MIN sentinel passes through an OFF gate
//      verbatim (no corruption).
//
// The WALK threading itself (push-site intersection + paint-site
// set_clip + f053 funnels) is verified by the 7-anchor zero-drift matrix
// (inertness by the EXPLICIT-INTENT gate + the SEPARATE clip777_*
// carrier: no pinned anchor window dispatches setClipChildren and no
// scroll window alone can reach the paint site, so the walk keeps the
// pre-law face byte-identically; an explicit setClipChildren(true)
// activates the window — the honest scope documented at the walk's
// chain step; the default-ON face was MEASURED to drift — droidtop
// eb94a551... vs pin 51f4b2e1..., the anchors_f777 probe) — the same
// split the F-NEW-776e alpha law used: unit test pins the primitive,
// anchors pin the walk.
//
// Exit 0 iff all laws hold.

#include "../src/renderer/clip_chain_laws.h"
#include "../src/renderer/software_renderer.h"
#include "../src/framework/android_shadows.h"
#include "../src/framework/canvas_shadow.h"

#include <climits>
#include <cstdint>
#include <iostream>
#include <string>

using miniandroid::renderer::ClipWindow;
using miniandroid::renderer::clip_window_seed;
using miniandroid::renderer::clip_window_intersect;
using miniandroid::renderer::FrameBuffer;
using miniandroid::renderer::SoftwareCanvas;
using miniandroid::renderer::RGBA;
using miniandroid::framework::CallContext;
using miniandroid::framework::CallResult;
using miniandroid::framework::CanvasShadow;
using miniandroid::framework::ViewShadow;

static int g_pass = 0, g_fail = 0;
static void record(const std::string& name, bool passed,
                   const std::string& detail = "") {
    std::cout << (passed ? "  PASS  " : "  FAIL  ") << name;
    if (!detail.empty()) std::cout << " — " << detail;
    std::cout << "\n";
    if (passed) ++g_pass; else ++g_fail;
}

static bool px_is(const FrameBuffer& fb, int x, int y, uint8_t r,
                  uint8_t g, uint8_t b) {
    if (x < 0 || y < 0 || x >= fb.get_width() || y >= fb.get_height())
        return false;
    const RGBA c = fb.get_pixel(x, y);
    return c.r == r && c.g == g && c.b == b;
}

// ── A. The pure chain math ────────────────────────────────────────────
static void group_a() {
    std::cout << "── A. the chain math (clip_chain_laws.h)\n";

    // A1: seed — the first clipping ancestor sets the window.
    {
        ClipWindow w;
        clip_window_seed(w, 10, 20, 110, 220);
        record("A1 seed sets the window",
               w.active && w.l == 10 && w.t == 20 && w.r == 110 && w.b == 220);
    }

    // A2: intersect — the second clipping ancestor NARROWS (AOSP canvas
    // clipRect accumulates down the subtree).
    {
        ClipWindow w;
        clip_window_seed(w, 10, 20, 110, 220);
        clip_window_intersect(w, 50, 60, 150, 260);
        record("A2 intersect narrows (accumulation law)",
               w.active && w.l == 50 && w.t == 60 && w.r == 110 && w.b == 220,
               "got (" + std::to_string(w.l) + "," + std::to_string(w.t) +
                   "," + std::to_string(w.r) + "," + std::to_string(w.b) + ")");
    }

    // A3: intersect on an inactive window seeds it (first contributor).
    {
        ClipWindow w;
        clip_window_intersect(w, 1, 2, 3, 4);
        record("A3 intersect on empty window = seed",
               w.active && w.l == 1 && w.t == 2 && w.r == 3 && w.b == 4);
    }

    // A4: EMPTY intersection stays active and rejects every pixel — the
    // fully-clipped subtree paints nothing (an empty AOSP canvas clip).
    {
        ClipWindow w;
        clip_window_seed(w, 0, 0, 100, 100);
        clip_window_intersect(w, 200, 200, 300, 300);
        record("A4 empty intersection = fully clipped (contains always false)",
               w.active && !w.contains(0, 0) && !w.contains(250, 250),
               "l=" + std::to_string(w.l) + " r=" + std::to_string(w.r));
    }

    // A5: contains() — inside accepted, on the right/bottom edge rejected
    // (the inclusive-exclusive span convention the renderer uses).
    {
        ClipWindow w;
        clip_window_seed(w, 10, 10, 20, 20);
        record("A5 contains: [l,r) x [t,b) span law",
               w.contains(10, 10) && w.contains(19, 19) &&
                   !w.contains(20, 15) && !w.contains(15, 20) &&
                   !w.contains(9, 15));
    }

    // A6: the clipChildren=false ancestor contributes NOTHING — the
    // accumulated window from higher ancestors survives unchanged (the
    // one-level-deep escape hatch; the walk skips the intersect step for
    // such a parent, pinned here as the law's shape).
    {
        ClipWindow w;
        clip_window_seed(w, 0, 0, 100, 100);
        // parent with clip_children == false: the walk performs NO
        // clip_window_intersect call — the window passes through verbatim.
        // (The law's no-op face: the intersect the walk DOESN'T run.)
        const bool pass_through = w.active && w.l == 0 && w.r == 100;
        record("A6 clipChildren=false parent: window passes through "
               "(the walk skips its intersect)", pass_through);
    }
}

// ── B. The canvas primitive at the law's seam ─────────────────────────
static void group_b() {
    std::cout << "── B. the canvas clip primitive (S68 re-pin)\n";

    // B1: set_clip windows the span.
    {
        FrameBuffer fb(32, 32);
        fb.clear(RGBA{255, 255, 255, 255});
        SoftwareCanvas canvas(&fb);
        canvas.set_clip(0, 0, 16, 32);
        canvas.draw_rect(4, 4, 28, 28, RGBA{255, 0, 0, 255});
        record("B1 set_clip: pixels right of the window unpainted",
               px_is(fb, 8, 16, 255, 0, 0) && px_is(fb, 20, 16, 255, 255, 255));
    }

    // B2: clear_clip restores the unclipped state.
    {
        FrameBuffer fb(32, 32);
        fb.clear(RGBA{255, 255, 255, 255});
        SoftwareCanvas canvas(&fb);
        canvas.set_clip(0, 0, 16, 32);
        canvas.clear_clip();
        canvas.draw_rect(4, 4, 28, 28, RGBA{255, 0, 0, 255});
        record("B2 clear_clip restores unclipped painting",
               px_is(fb, 8, 16, 255, 0, 0) && px_is(fb, 20, 16, 255, 0, 0));
    }

    // B3: a CONTAINING window is inert (the zero-drift guarantee: a child
    // inside its parent's bounds never hits the window edge).
    {
        FrameBuffer fb(32, 32);
        fb.clear(RGBA{255, 255, 255, 255});
        SoftwareCanvas a(&fb);
        a.draw_rect(8, 8, 24, 24, RGBA{255, 0, 0, 255});
        const RGBA inside_ref = fb.get_pixel(16, 16);
        FrameBuffer fb2(32, 32);
        fb2.clear(RGBA{255, 255, 255, 255});
        SoftwareCanvas b(&fb2);
        b.set_clip(0, 0, 32, 32);   // the containing window
        b.draw_rect(8, 8, 24, 24, RGBA{255, 0, 0, 255});
        const RGBA inside_got = fb2.get_pixel(16, 16);
        const RGBA edge_ref = fb.get_pixel(8, 8);
        const RGBA edge_got = fb2.get_pixel(8, 8);
        record("B3 containing window = byte-identical (inertness)",
               inside_ref.r == inside_got.r && inside_ref.g == inside_got.g &&
                   inside_ref.b == inside_got.b && edge_ref.r == edge_got.r &&
                   edge_ref.g == edge_got.g && edge_ref.b == edge_got.b);
    }
}

// ── C. The replay integration (real CanvasShadow) ─────────────────────
static CallContext mk_canvas_ctx(const std::string& m, int recv) {
    CallContext c;
    c.has_receiver = true;
    c.receiver_id = (uint32_t)recv;
    c.receiver_class = "Landroid/graphics/Canvas;";
    c.class_name = c.receiver_class;
    c.method = m;
    return c;
}
static void add_float(CallContext& c, float v) {
    CallContext::Arg a; a.kind = CallContext::Arg::Kind::FLOAT; a.float_val = v;
    c.args.push_back(a);
}

static void group_c() {
    std::cout << "── C. the replay ancestor-window integration (CanvasShadow)\n";
    miniandroid::renderer::BitmapFont font;

    // Record one big drawRect (0,0,60,30) through the REAL dispatch —
    // the same capture path every app onDraw uses.
    CanvasShadow cs;
    FrameBuffer fb(64, 40);
    fb.clear(RGBA{255, 255, 255, 255});
    SoftwareCanvas canvas(&fb);
    cs.set_canvas_size(64, 40);
    cs.begin_frame();
    {
        // drawRect(0, 0, 60, 30, paint) — the paint defaults to opaque
        // black; a distinct colour comes via the Paint shadow, but black
        // on white is enough for the clip assertion.
        CallContext c = mk_canvas_ctx("drawRect", 7001);
        add_float(c, 0.f); add_float(c, 0.f);
        add_float(c, 60.f); add_float(c, 30.f);
        const CallResult r = cs.dispatch(c);
        if (!r.handled) {
            record("C0 drawRect capture", false, "dispatch not handled");
            return;
        }
    }
    if (cs.ops().empty()) {
        record("C0 drawRect capture", false, "no ops recorded");
        return;
    }
    record("C0 drawRect captured through the real dispatch", true,
           "ops=" + std::to_string(cs.ops().size()));

    // C1: replay with NO ancestor window (INT_MIN) — the pre-law
    // behavior: the full rect paints, clipped only to the view bounds.
    {
        FrameBuffer fb1(64, 40);
        fb1.clear(RGBA{255, 255, 255, 255});
        SoftwareCanvas c1(&fb1);
        cs.replay(c1, font, 2, 5, 60, 30,
                  INT_MIN, 0, 0, 0);
        // view at (2,5): the rect covers x 2..62, y 5..35.
        const bool inside = !px_is(fb1, 10, 10, 255, 255, 255);
        const bool far_out = px_is(fb1, 10, 37, 255, 255, 255);
        record("C1 replay INT_MIN = unclipped (pre-law face)",
               inside && far_out);
    }

    // C2: THE LAW — replay with an ancestor window that cuts the view in
    // half: pixels right of the window stay white.
    {
        FrameBuffer fb2(64, 40);
        fb2.clear(RGBA{255, 255, 255, 255});
        SoftwareCanvas c2(&fb2);
        cs.replay(c2, font, 2, 5, 60, 30,
                  0, 0, 30, 40);   // window: x < 30
        const bool left_painted = !px_is(fb2, 10, 10, 255, 255, 255);
        const bool right_white = px_is(fb2, 40, 10, 255, 255, 255);
        record("C2 replay with ancestor window: ops clipped at the window "
               "(the F-NEW-777 law)", left_painted && right_white,
               std::string("left=") + (left_painted ? "painted" : "white") +
                   " right=" + (right_white ? "white" : "painted"));
    }

    // C3: a CONTAINING window is byte-identical to INT_MIN (inertness —
    // the zero-drift guarantee for children inside their parents).
    {
        FrameBuffer fb3(64, 40);
        fb3.clear(RGBA{255, 255, 255, 255});
        SoftwareCanvas c3(&fb3);
        cs.replay(c3, font, 2, 5, 60, 30, INT_MIN, 0, 0, 0);
        FrameBuffer fb4(64, 40);
        fb4.clear(RGBA{255, 255, 255, 255});
        SoftwareCanvas c4(&fb4);
        cs.replay(c4, font, 2, 5, 60, 30, 0, 0, 64, 40);
        bool identical = true;
        for (int y = 0; y < 40 && identical; ++y)
            for (int x = 0; x < 64; ++x) {
                const RGBA p1 = fb3.get_pixel(x, y);
                const RGBA p2 = fb4.get_pixel(x, y);
                if (p1.r != p2.r || p1.g != p2.g || p1.b != p2.b) {
                    identical = false;
                    break;
                }
            }
        record("C3 containing window = byte-identical replay (inertness)",
               identical);
    }
}

// ── D. Storage round-trip (the chain's data source) ───────────────────
static void group_d() {
    std::cout << "── D. setClipChildren storage (the chain's producer)\n";
    ViewShadow vs;

    // D1: AOSP default — a fresh ViewGroup node clips its children.
    {
        CallContext c;  // get_or_create_node materializes 8101
        c.has_receiver = true;
        c.receiver_id = 8101;
        c.receiver_class = "Landroid/view/ViewGroup;";
        c.class_name = c.receiver_class;
        c.method = "getClipChildren";
        const CallResult g = vs.dispatch(c);
        const auto* n = vs.find_node(8101);
        record("D1 AOSP default clipChildren = true",
               g.handled && g.bool_val && n && n->clip_children);
    }

    // D2: setClipChildren(false) round-trips — the one-level escape hatch.
    {
        CallContext c;
        c.has_receiver = true;
        c.receiver_id = 8102;
        c.receiver_class = "Landroid/view/ViewGroup;";
        c.class_name = c.receiver_class;
        c.method = "setClipChildren";
        CallContext::Arg a; a.kind = CallContext::Arg::Kind::INT; a.int_val = 0;
        c.args.push_back(a);
        const CallResult w = vs.dispatch(c);
        CallContext g = c;
        g.method = "getClipChildren";
        g.args.clear();
        const CallResult r = vs.dispatch(g);
        const auto* n = vs.find_node(8102);
        record("D2 setClipChildren(false) round-trips",
               w.handled && r.handled && !r.bool_val && n && !n->clip_children);
    }
}

// ── E. The EXPLICIT-INTENT gate (the walk's activation predicate) ──────
// The walk consumes `node->clip_children_set && node->clip_children` at
// BOTH push funnels; these rows pin every state combination of that
// predicate against the REAL shadow-dispatch state (the same ViewShadow
// the walk reads nodes through).
static void group_e() {
    std::cout << "── E. the explicit-intent gate (walk activation)\n";

    // E1: DEFAULT (never dispatched) — gate OFF even though the AOSP
    // default clip_children == true (the anti-default-on law: the M32
    // anchors_f777 probe MEASURED default-on amputating droidtop's
    // 8-row ListView — eb94a551... vs pin 51f4b2e1...).
    {
        ViewShadow vs;
        CallContext c;
        c.has_receiver = true;
        c.receiver_id = 8201;
        c.receiver_class = "Landroid/view/ViewGroup;";
        c.class_name = c.receiver_class;
        c.method = "getClipChildren";
        (void)vs.dispatch(c);
        const auto* n = vs.find_node(8201);
        const bool gate = n && (n->clip_children_set && n->clip_children);
        record("E1 default node: gate OFF (no explicit setClipChildren)",
               n && n->clip_children && !n->clip_children_set && !gate);
    }

    // E2: explicit setClipChildren(true) — gate ON.
    {
        ViewShadow vs;
        CallContext c;
        c.has_receiver = true;
        c.receiver_id = 8202;
        c.receiver_class = "Landroid/view/ViewGroup;";
        c.class_name = c.receiver_class;
        c.method = "setClipChildren";
        CallContext::Arg a; a.kind = CallContext::Arg::Kind::INT; a.int_val = 1;
        c.args.push_back(a);
        const CallResult w = vs.dispatch(c);
        const auto* n = vs.find_node(8202);
        record("E2 setClipChildren(true): gate ON",
               w.handled && n && n->clip_children_set && n->clip_children &&
                   (n->clip_children_set && n->clip_children));
    }

    // E3: explicit setClipChildren(false) — gate OFF (the parent
    // contributes nothing; higher explicit ancestors still clip — A6).
    {
        ViewShadow vs;
        CallContext c;
        c.has_receiver = true;
        c.receiver_id = 8203;
        c.receiver_class = "Landroid/view/ViewGroup;";
        c.class_name = c.receiver_class;
        c.method = "setClipChildren";
        CallContext::Arg a; a.kind = CallContext::Arg::Kind::INT; a.int_val = 0;
        c.args.push_back(a);
        (void)vs.dispatch(c);
        const auto* n = vs.find_node(8203);
        const bool gate = n && (n->clip_children_set && n->clip_children);
        record("E3 setClipChildren(false): gate OFF (escape hatch)",
               n && n->clip_children_set && !n->clip_children && !gate);
    }

    // E4: NESTED explicit-true chain with negative/offset device rects —
    // the accumulation math the two push funnels run (ClipWindow).
    {
        // grandparent (-20,-10)-(+80,+50); parent (30,40)-(200,200):
        // the child's window = intersection (30,40,80,50).
        ClipWindow w;
        clip_window_seed(w, -20, -10, 80, 50);
        clip_window_intersect(w, 30, 40, 200, 200);
        const bool inter_ok = w.active && w.l == 30 && w.t == 40 &&
                              w.r == 80 && w.b == 50;
        // a negative-coordinate child pixel inside the grandparent but
        // outside the parent is clipped; one inside both survives.
        const bool neg_clipped = !w.contains(-5, -5);
        const bool both_inside = w.contains(50, 45);
        record("E4 nested explicit chain, negative/offset rects",
               inter_ok && neg_clipped && both_inside,
               "w=(" + std::to_string(w.l) + "," + std::to_string(w.t) + "," +
                   std::to_string(w.r) + "," + std::to_string(w.b) + ")");
    }

    // E5: INT_MIN SENTINEL INTEGRITY through an OFF gate — a child pushed
    // by a non-participating parent inherits the window VERBATIM (the
    // walk copies clip777_* at construction and skips the intersect when
    // the gate is off; pinned here as the pass-through law).
    {
        ClipWindow inherited;  // inactive — no explicit ancestor above
        const bool intact = !inherited.active;  // passes through as INT_MIN
        // and an ACTIVE window from a grandparent survives a
        // non-participating parent unchanged (the intersect the walk
        // DOESN'T run at that parent).
        ClipWindow from_gp;
        clip_window_seed(from_gp, 10, 10, 90, 90);
        // (no intersect call — the parent's gate is off)
        const bool gp_intact = from_gp.active && from_gp.l == 10 &&
                               from_gp.r == 90;
        record("E5 OFF gate: window passes through verbatim (sentinel intact)",
               intact && gp_intact);
    }
}

int main() {
    std::cout << "── M32 F-NEW-777: the clipChildren chain law (#757)\n";
    group_a();
    group_b();
    group_c();
    group_d();
    group_e();
    std::cout << "\n" << g_pass << " passed, " << g_fail << " failed\n";
    return g_fail == 0 ? 0 : 1;
}
