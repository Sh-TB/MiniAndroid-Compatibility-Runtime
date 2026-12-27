// CAMPAIGN 013 — Canvas/Paint shadow implementation. See canvas_shadow.h.
#include "canvas_shadow.h"
#include "shadow_allocator.h"  // S13 split: heap_-> field/element access
#include "bitmap_shadow.h"
#include "../diagnostics/gfx_provenance.h"
#include "../fonts/text_shaper.h"
#include "../renderer/software_renderer.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <iostream>

namespace miniandroid { namespace framework {

namespace {

renderer::RGBA to_rgba(uint32_t argb) {
    return renderer::RGBA{
        static_cast<uint8_t>((argb >> 16) & 0xFF),
        static_cast<uint8_t>((argb >> 8) & 0xFF),
        static_cast<uint8_t>(argb & 0xFF),
        static_cast<uint8_t>((argb >> 24) & 0xFF)};
}

// Java float args arrive as CallContext::Arg::FLOAT (or DOUBLE).
float arg_as_float(const CallContext& ctx, size_t i, float def = 0.f) {
    if (i >= ctx.args.size()) return def;
    const auto& a = ctx.args[i];
    if (a.kind == CallContext::Arg::Kind::FLOAT) return a.float_val;
    if (a.kind == CallContext::Arg::Kind::DOUBLE) return static_cast<float>(a.double_val);
    if (a.kind == CallContext::Arg::Kind::INT) return static_cast<float>(a.int_val);
    return def;
}

// ── F-NEW-351: bitmap-argument resolution with the WRAPPER-UNWRAP law ───
// AOSP: android.graphics.Bitmap-consuming APIs (Canvas bind + drawBitmap
// family) take a Bitmap. Compose hands the engine an ImageBitmap WRAPPER
// (AndroidImageBitmap holds the Bitmap in an instance field), and any
// future app wrapper class shares the shape. When the arg object does not
// resolve DIRECTLY in the BitmapStore, scan its heap fields (bounded 2
// levels) for an object-ref field that does. Generic: no compose class
// knowledge — BitmapStore membership is the identity law (the R-NEW-360
// field-probing API, the same mechanism the wrapper-collection laws use).
static uint32_t resolve_bitmap_arg(HeapAllocator* heap, uint32_t id) {
    if (id == 0) return 0;
    if (BitmapStore::instance().get(id) != nullptr) return id;
    if (heap == nullptr) return 0;
    uint32_t cur = id;
    for (int level = 0; level < 2; ++level) {
        const std::vector<std::string> names =
            heap->get_object_field_names(cur);
        uint32_t fallback = 0;   // first non-bitmap object field (chain walk)
        for (const auto& name : names) {
            uint32_t ref = 0;
            if (!heap->get_object_ref_field(cur, name, ref) || ref == 0)
                continue;
            if (BitmapStore::instance().get(ref) != nullptr) return ref;
            if (fallback == 0) fallback = ref;
        }
        if (fallback == 0) return 0;
        cur = fallback;
    }
    return 0;
}

// ── CYCLE-E: Path geometry helpers ──────────────────────────────────────
using PointList = std::vector<std::pair<float, float>>;

// Circle ≈ 4 cubic Béziers: |P0C - P0| = kappa * r (AOSP/Skia constant).
constexpr float kKappa = 0.552284749831f;
constexpr float kDegToRad = 3.14159265358979323846f / 180.0f;

void flatten_cubic(PointList& out, float x0, float y0,
                   float x1, float y1, float x2, float y2,
                   float x3, float y3, int segs = 12) {
    for (int i = 1; i <= segs; ++i) {
        const float t = (float)i / segs, u = 1.0f - t;
        const float a = u * u * u, b = 3 * u * u * t;
        const float c = 3 * u * t * t, d = t * t * t;
        out.push_back({a * x0 + b * x1 + c * x2 + d * x3,
                       a * y0 + b * y1 + c * y2 + d * y3});
    }
}

void flatten_quad(PointList& out, float x0, float y0,
                  float x1, float y1, float x2, float y2, int segs = 8) {
    for (int i = 1; i <= segs; ++i) {
        const float t = (float)i / segs, u = 1.0f - t;
        out.push_back({u * u * x0 + 2 * u * t * x1 + t * t * x2,
                       u * u * y0 + 2 * u * t * y1 + t * t * y2});
    }
}

// Full-oval contour: 4 cubic quadrant arcs starting at (cx+rx, cy),
// travelling clockwise on screen (y-down) — the Skia addOval convention.
void append_oval_contour(PointList& out, float cx, float cy,
                         float rx, float ry) {
    const float k = kKappa;
    out.push_back({cx + rx, cy});
    // right → bottom → left → top → right
    flatten_cubic(out, cx + rx, cy, cx + rx, cy + k * ry, cx + k * rx, cy + ry, cx, cy + ry);
    flatten_cubic(out, cx, cy + ry, cx - k * rx, cy + ry, cx - rx, cy + k * ry, cx - rx, cy);
    flatten_cubic(out, cx - rx, cy, cx - rx, cy - k * ry, cx - k * rx, cy - ry, cx, cy - ry);
    flatten_cubic(out, cx, cy - ry, cx + k * rx, cy - ry, cx + rx, cy - k * ry, cx + rx, cy);
}

// Android angle semantics: degrees, 0° = 3 o'clock, POSITIVE sweep is
// CLOCKWISE on screen (y-down): x = cx + rx·cos(a), y = cy + ry·sin(a)
// with a increasing — 90° lands at 6 o'clock (cy + ry), matching AOSP.
void append_arc_points(PointList& out, float cx, float cy,
                       float rx, float ry, float start_deg, float sweep_deg) {
    if (sweep_deg == 0.f || rx <= 0.f || ry <= 0.f) return;
    float sweep = sweep_deg;
    if (sweep > 360.f) sweep = 360.f;
    if (sweep < -360.f) sweep = -360.f;
    const int segs = std::max(2, (int)std::ceil(std::fabs(sweep) / 5.0f));
    const float a0 = start_deg * kDegToRad;
    const float sw = sweep * kDegToRad;
    for (int i = 1; i <= segs; ++i) {
        const float a = a0 + sw * (float)i / segs;
        out.push_back({cx + rx * std::cos(a), cy + ry * std::sin(a)});
    }
}

// First point of an arc (for addArc/arcTo moveTo semantics).
std::pair<float, float> arc_start_point(float cx, float cy, float rx, float ry,
                                        float start_deg) {
    const float a = start_deg * kDegToRad;
    return {cx + rx * std::cos(a), cy + ry * std::sin(a)};
}

// Honest Path.isConvex: single contour whose turns never flip sign.
bool contour_is_convex(const PointList& pts) {
    if (pts.size() < 3) return false;
    int sign = 0;
    const size_t n = pts.size();
    for (size_t i = 0; i < n; ++i) {
        const auto& p0 = pts[i];
        const auto& p1 = pts[(i + 1) % n];
        const auto& p2 = pts[(i + 2) % n];
        const float cross = (p1.first - p0.first) * (p2.second - p1.second)
                          - (p1.second - p0.second) * (p2.first - p1.first);
        if (std::fabs(cross) < 1e-6f) continue;
        const int s = cross > 0 ? 1 : -1;
        if (sign == 0) sign = s;
        else if (sign != s) return false;
    }
    return true;
}

// Rounded-rect contour: 4 lines + 4 quarter arcs (real corners, not a
// rect approximation). Wind direction per Skia convention (y-down).
void append_roundrect_contour(PointList& out, float l, float t,
                              float r, float b, float rx, float ry, bool ccw) {
    rx = std::min(rx, (r - l) / 2.f);
    ry = std::min(ry, (b - t) / 2.f);
    if (rx <= 0.f || ry <= 0.f) {
        out.push_back({l, t}); out.push_back({r, t});
        out.push_back({r, b}); out.push_back({l, b});
        return;
    }
    if (!ccw) {  // CW: top-left → top-right → bottom-right → bottom-left
        out.push_back({l + rx, t});
        out.push_back({r - rx, t});
        append_arc_points(out, r - rx, t + ry, rx, ry, -90.f, 90.f);   // → right
        out.push_back({r, b - ry});
        append_arc_points(out, r - rx, b - ry, rx, ry, 0.f, 90.f);     // → bottom
        out.push_back({l + rx, b});
        append_arc_points(out, l + rx, b - ry, rx, ry, 90.f, 90.f);    // → left
        out.push_back({l, t + ry});
        append_arc_points(out, l + rx, t + ry, rx, ry, 180.f, 90.f);   // → top
    } else {     // CCW: reverse the CW order
        out.push_back({l + rx, t});
        out.push_back({l, t + ry});
        append_arc_points(out, l + rx, t + ry, rx, ry, 180.f, -90.f);
        out.push_back({l, b - ry});
        out.push_back({l + rx, b});
        append_arc_points(out, l + rx, b - ry, rx, ry, 90.f, -90.f);
        out.push_back({r - rx, b});
        out.push_back({r, b - ry});
        append_arc_points(out, r - rx, b - ry, rx, ry, 0.f, -90.f);
        out.push_back({r, t + ry});
        out.push_back({r - rx, t});
        append_arc_points(out, r - rx, t + ry, rx, ry, -90.f, -90.f);
    }
}

// CYCLE-E: read android.graphics.RectF left/top/right/bottom from the heap
// through the generic shadow HeapAllocator float-field hook.
bool read_rectf_fields(HeapAllocator* heap, uint32_t rect_id,
                       float& l, float& t, float& r, float& b) {
    if (!heap || rect_id == 0) return false;
    return heap->get_object_float_field(rect_id, "left", l) &&
           heap->get_object_float_field(rect_id, "top", t) &&
           heap->get_object_float_field(rect_id, "right", r) &&
           heap->get_object_float_field(rect_id, "bottom", b);
}

}  // namespace

// ── S71 R-NEW-389 FIRST-PIXEL-DIVERGENCE instrumentation ────────────────
// Env-gated (MINIANDROID_CANVAS_OP_TRACE=<path>) per-op evidence line:
//   seq kind x y w h r color stroke stroke_w text_size bold
//   clip_l clip_t clip_r clip_b  a b c d e f  text
// Everything is the RESOLVED record-time state (what the rasterizer sees).
void CanvasShadow::push_op(DrawOp op) {
    if (op_trace_seq_ < kOpTraceCap) {
        if (!op_trace_) {
            const char* p = std::getenv("MINIANDROID_CANVAS_OP_TRACE");
            if (p && *p) op_trace_ = std::fopen(p, "w");
        }
        if (op_trace_) {
            const char* kind_names[] = {"COLOR", "RECT", "ROUNDRECT",
                                        "CIRCLE", "LINE", "TEXT", "PAINT",
                                        "PATH", "BITMAP", "POINTS", "LINES",
                                        "POSTEXT", "SAVELAYER", "ENDLAYER"};
            const int ki = static_cast<int>(op.kind);
            const char* kn = (ki >= 0 && ki < 14) ? kind_names[ki] : "?";
            std::fprintf(op_trace_,
                         // AUDIT-L7 (2026-11-23): the four clip fields are
                         // FLOAT members — %d read them as ints (UB/garbage
                         // trace). Matched to %.3f.
                         "%llu %s %.3f %.3f %.3f %.3f %.3f %08x %d %.3f "
                         "%.3f %d %.3f %.3f %.3f %.3f %.6f %.6f %.6f %.6f "
                         "%.6f %.6f \"%s\"\n",
                         static_cast<unsigned long long>(op_trace_seq_++),
                         kn, op.x, op.y, op.w, op.h, op.r, op.color,
                         op.stroke ? 1 : 0, op.stroke_w, op.text_size_px,
                         op.text_bold ? 1 : 0, op.clip_l, op.clip_t,
                         op.clip_r, op.clip_b, mat_.a, mat_.b, mat_.c,
                         mat_.d, mat_.e, mat_.f, op.text.c_str());
        }
    }
    target().push_back(std::move(op));
}

void CanvasShadow::begin_frame() {
    ops_.clear();
    capturing_ = true;
    // UC009: fresh frame = fresh canvas state (AOSP Canvas lifecycle).
    mat_ = Affine2D{};
    clip_ = ClipRect{};
    save_stack_.clear();
    recording_node_ = 0;
}

// ── F-NEW-164 (S86): SurfaceView surface capture ─────────────────────────
// lockCanvas() hands the app a Canvas whose ops must land on the VIEW's
// own surface buffer (not the onDraw op list). We reuse the shared op
// recorder — between lock and unlock the single-threaded engine records
// ONLY the app's draw calls — and stamp the surface owner so end_surface_
// frame() can move the snapshot to the posted buffer.
void CanvasShadow::begin_surface_frame(uint32_t view_id) {
    begin_frame();
    surface_target_ = view_id;
}

bool CanvasShadow::end_surface_frame() {
    if (surface_target_ == 0) return false;   // no lockCanvas active
    surface_ops_[surface_target_] = ops_;     // POST the buffer
    ops_.clear();
    capturing_ = false;
    surface_target_ = 0;
    return true;
}

size_t CanvasShadow::replay_surface(uint32_t view_id,
                                    renderer::SoftwareCanvas& canvas,
                                    renderer::BitmapFont& font,
                                    float left, float top, float w, float h) {
    auto it = surface_ops_.find(view_id);
    if (it == surface_ops_.end() || it->second.empty()) return 0;
    // AOSP law: the surface canvas reports the SURFACE dims = view bounds
    // (same CANVAS-GEOMETRY clause as onDraw).
    set_canvas_size((int)w, (int)h);
    // Replay the posted op list through the same replay body as onDraw
    // (identical law: view-space ops offset by (left,top)).
    const std::vector<DrawOp> posted = it->second;  // stable snapshot
    // Delegate to replay() against the snapshot: replay() reads ops_, so
    // temporarily swap it in (replay is const w.r.t. ops_ contents).
    std::vector<DrawOp> saved;
    saved.swap(ops_);
    ops_ = posted;
    size_t n = replay(canvas, font, left, top, w, h);
    ops_.swap(saved);
    return n;
}

// CYCLE-E §34: no silent fallbacks — accepted-but-ignored operations are
// reported once per (class, op) so compat gaps are observable in every run.
void CanvasShadow::warn_noop(const std::string& cls, const std::string& op) {
    const std::string key = cls + "::" + op;
    if (noop_warned_.count(key)) return;
    noop_warned_[key] = true;
    std::cerr << "UNSUPPORTED_CANVAS_OPERATION class=" << cls
              << " op=" << op
              << " effect=accepted_not_reproduced" << std::endl;
}

// ── F-NEW-345: bitmap-target canvases (AOSP graphics/Canvas.java law) ─────
// CanvasShadow owns a fwd-declared BitmapFont for bitmap-canvas flushes; the
// engine's own replay font is a frame-local stack object (execution_engine
// render stage), so a stable owned instance with the same default law is the
// correct standalone equivalent.
CanvasShadow::~CanvasShadow() = default;

// AOSP Canvas(Bitmap)/setBitmap: bind the canvas object to the bitmap's
// pixel buffer. The sub-recorder starts with FRESH canvas state (AOSP: a new
// Canvas has an identity matrix and a full-bitmap clip) sized to the bitmap.
void CanvasShadow::bind_bitmap_canvas(uint32_t canvas_id, uint32_t bitmap_id) {
    {
        static const bool bb_on =
            std::getenv("MINIANDROID_DRAWABLE_DRAW_TRACE") != nullptr;
        static thread_local uint64_t bb_n = 0;
        if (bb_on && bb_n++ < 600) {
            const StoredBitmap* sbb = BitmapStore::instance().get(bitmap_id);
            std::cerr << "[S232-BIND] canvas=" << canvas_id
                      << " bitmap=" << bitmap_id
                      << " wh=" << (sbb ? sbb->width : 0) << "x"
                      << (sbb ? sbb->height : 0) << std::endl;
        }
    }
    StoredBitmap* sb = BitmapStore::instance().get_mut(bitmap_id);
    if (!sb || sb->width <= 0 || sb->height <= 0) {
        // Honest diagnostic: binding to an unknown/zero-sized bitmap cannot
        // rasterize (AOSP Canvas(Bitmap) throws on a recycled bitmap).
        warn_noop("Canvas", "bindBitmap(unresolved-or-empty)");
        bitmap_target_.erase(canvas_id);
        bitmap_recorders_.erase(canvas_id);
        return;
    }
    if (!sb->has_pixels) {
        // createBitmap law (bitmap_shadow.h): zero-filled = transparent black.
        sb->rgba.assign((size_t)sb->width * sb->height * 4, 0);
        sb->has_pixels = true;
    }
    bitmap_target_[canvas_id] = bitmap_id;
    auto& rec = bitmap_recorders_[canvas_id];
    if (!rec) rec = std::make_unique<CanvasShadow>();
    rec->init(heap_);
    rec->begin_frame();                       // fresh state; capturing_ = true
    rec->set_canvas_size(sb->width, sb->height);
}

// Paint/Path state lives on the singleton shadow (Paint and Path dispatch
// never route to the sub-recorder — only Canvas methods do). Mirror it into
// the sub-recorder before each delegated op so bitmap-canvas draws resolve
// the app's real paint colors/styles and path geometry.
void CanvasShadow::sync_shared_state(CanvasShadow& rec) const {
    rec.paint_color_ = paint_color_;
    rec.paint_stroke_w_ = paint_stroke_w_;
    rec.paint_style_ = paint_style_;
    rec.paint_text_size_ = paint_text_size_;
    rec.paint_fake_bold_ = paint_fake_bold_;
    rec.paint_filter_bitmap_ = paint_filter_bitmap_;
    rec.paint_blendmode_ = paint_blendmode_;   // F-NEW-351: blend law parity
    rec.paint_colorfilter_ = paint_colorfilter_;  // F-NEW-352: tint parity
    rec.paths_ = paths_;
}

// Eager rasterization (AOSP law): replay the ops recorded since the last
// flush into a temp SoftwareCanvas over the bitmap's pixels, then clear the
// op list while KEEPING the sub-recorder's matrix/clip/save state (the app's
// canvas state persists across ops on the same Canvas object).
void CanvasShadow::flush_bitmap_canvas(CanvasShadow& rec, uint32_t bitmap_id) {
    if (rec.ops_.empty()) return;
    StoredBitmap* sb = BitmapStore::instance().get_mut(bitmap_id);
    if (!sb || sb->width <= 0 || sb->height <= 0) return;
    const int bw = sb->width, bh = sb->height;
    const size_t n = (size_t)bw * bh;
    if (sb->rgba.size() < n * 4) sb->rgba.resize(n * 4, 0);

    // Copy-in: StoredBitmap bytes are R,G,B,A (premultiplied OFF) — the same
    // layout FrameBuffer's RGBA raster holds (see drawBitmap(int[]) variant).
    renderer::FrameBuffer fb(bw, bh);
    {
        auto& px = fb.get_pixels_mut();
        for (size_t i = 0; i < n; ++i) {
            const uint8_t* s = &sb->rgba[i * 4];
            px[i] = renderer::RGBA{s[0], s[1], s[2], s[3]};
        }
    }
    renderer::SoftwareCanvas sc(&fb);
    if (!flush_font_) flush_font_ = std::make_unique<renderer::BitmapFont>();
    // Bitmap-target replay: full-bitmap clip baseline (0,0,bw,bh) — the same
    // CANVAS-GEOMETRY clause the view path applies to its own bounds.
    rec.replay(sc, *flush_font_, 0.f, 0.f, (float)bw, (float)bh);
    // replay() ends with capturing_ = false (view-frame lifecycle law: the
    // capture closes when the frame replays). A bitmap-target canvas is NOT
    // a frame — it stays live for its whole object lifetime (AOSP Canvas:
    // usable until release()), so re-arm the sub-recorder after every flush.
    rec.capturing_ = true;
    rec.ops_.clear();                         // state persists, ops consumed

    // Copy-out: the bitmap now holds the rasterized result — the next
    // drawBitmap(view) / getPixel / decode-style read sees real pixels.
    const std::vector<renderer::RGBA>& out = fb.get_pixels();
    for (size_t i = 0; i < n; ++i) {
        uint8_t* d = &sb->rgba[i * 4];
        d[0] = out[i].r; d[1] = out[i].g; d[2] = out[i].b; d[3] = out[i].a;
    }
    sb->has_pixels = true;
    {
        static const char* dmp = std::getenv("MINIANDROID_BITMAP_DUMP_DIR");
        if (dmp && *dmp) {
            std::string p = std::string(dmp) + "/bitmap_" +
                            std::to_string(bitmap_id) + "_" +
                            std::to_string(bw) + "x" + std::to_string(bh) +
                            ".png";
            renderer::PNGWriter::write_png(p, fb);
        }
    }
}

// Route one op arriving on a bitmap-target canvas: delegate to the bound
// sub-recorder (its own matrix/clip/save stack), then flush whatever new
// drawable ops it recorded. State-only ops (save/translate/clipRect/…)
// record nothing and keep their effect in the sub-recorder's state.
CallResult CanvasShadow::dispatch_bitmap_op(const CallContext& ctx,
                                            uint32_t canvas_id,
                                            uint32_t bitmap_id) {
    const auto rec_it = bitmap_recorders_.find(canvas_id);
    if (rec_it == bitmap_recorders_.end() || !rec_it->second)
        return CallResult::not_handled();
    CanvasShadow& rec = *rec_it->second;
    sync_shared_state(rec);
    const size_t before = rec.ops_.size();
    const CallResult r = rec.dispatch(ctx);
    {
        static const bool dp_on =
            std::getenv("MINIANDROID_DRAWABLE_DRAW_TRACE") != nullptr;
        static thread_local uint64_t dp_n = 0;
        if (dp_on && dp_n++ < 200) {
            std::cerr << "[S232-BOP] canvas=" << canvas_id
                      << " bmp=" << bitmap_id << " ops_before=" << before
                      << " ops_after=" << rec.ops_.size() << std::endl;
        }
    }
    if (rec.ops_.size() != before)
        flush_bitmap_canvas(rec, bitmap_id);
    return r;
}

size_t CanvasShadow::replay(renderer::SoftwareCanvas& canvas,
                            renderer::BitmapFont& font,
                            float left, float top, float w, float h,
                            int anc_l, int anc_t, int anc_r, int anc_b) {
    // ── F-NEW-777 (#757, M32): the ancestor-clip window enters as the ──
    // CLAMP BASELINE INTERSECTION at the per-op call site below — AOSP
    // ViewGroup.drawChild hands the child a canvas already clipped to the
    // parent's bounds; every op the app records inherits that clip (it is
    // not something the app can restore() past — restore only returns to
    // the clip the canvas had when save() was called, which is INSIDE the
    // ancestor window). Op GEOMETRY (left/top/w/h) stays the view's own
    // space — only the clamp tightens, so ops render where they were
    // recorded but pixels outside the ancestor window clip away. The
    // INT_MIN sentinel = no clipping ancestor (the pre-law behavior,
    // byte-identical).
    const bool anc_active_777 = (anc_l != INT_MIN);
    // ── S83-GFX-BASE: real layer isolation (saveLayer) + path clips ──────
    // S68 §12 view-clip law retained: View.onDraw's canvas is clipped to
    // the view bounds; the app's clip stack further intersects it. S83 adds
    // (a) SAVE_LAYER/END_LAYER markers replayed into offscreen alpha
    // layers composited at end (Contract C6), and (b) per-op path-clip
    // snapshots rasterized into scanline spans (Contract C1).

    // Per-op replay body. (left, top) = op-space → target-space offset;
    // (w, h) = the target's full-view dims; (vl..vb) = the target-space
    // clamp baseline. Parameter names match the historical body so the
    // switch below stays byte-identical on the base path (regression law).
    auto replay_one =
        [&](const DrawOp& op, renderer::SoftwareCanvas& canvas,
            float left, float top, float w, float h,
            float vl, float vt, float vr, float vb) {
    float cl_ = vl, ct_ = vt, cr_ = vr, cb_ = vb;   // effective device clip
    // Per-op clip snapshot (AOSP law — see DrawOp.has_clip): each op carries
    // the clip that was in effect when the app recorded it; ops recorded
    // after restore() carry the restored (outer) clip.
    auto apply_op_clip = [&](const DrawOp& op) {
        float cl = vl, ct = vt, cr = vr, cb = vb;
        if (op.has_clip) {
            // Op-space clip → device = +left/top, then intersect w/ bounds.
            cl = std::max(cl, op.clip_l + left);
            ct = std::max(ct, op.clip_t + top);
            cr = std::min(cr, op.clip_r + left);
            cb = std::min(cb, op.clip_b + top);
        }
        canvas.set_clip(cl, ct, cr, cb);
        cl_ = cl; ct_ = ct; cr_ = cr; cb_ = cb;
        // ── S83: path-clip spans (Contract C1 clipPath) ──────────────────
        if (op.has_path_clip && !op.path_clip_contours.empty()) {
            // Memo: consecutive ops usually share one clip path — rasterize
            // spans once per distinct signature (contour count + point
            // count + first point).
            size_t pts = 0;
            for (const auto& ct2 : op.path_clip_contours) pts += ct2.size();
            struct Sig { size_t n; size_t pts; float x, y; };
            Sig sig{op.path_clip_contours.size(), pts,
                    op.path_clip_contours[0][0].first,
                    op.path_clip_contours[0][0].second};
            static thread_local Sig last_sig{0, 0, 0.f, 0.f};
            static thread_local int last_left = -2147483647, last_top = -2147483647;
            static thread_local int last_y0 = 0, last_y1 = 0;
            static thread_local std::vector<std::vector<std::pair<float, float>>> last_spans;
            if (sig.n == last_sig.n && sig.pts == last_sig.pts &&
                sig.x == last_sig.x && sig.y == last_sig.y &&
                (int)left == last_left && (int)top == last_top &&
                !last_spans.empty()) {
                canvas.set_path_clip(last_y0, last_y1, last_spans);
            } else {
            struct Edge { float x1, y1, x2, y2; };
            std::vector<Edge> pedges;
            float pmin_y = 1e30f, pmax_y = -1e30f;
            for (const auto& ct2 : op.path_clip_contours) {
                for (size_t i = 0; i < ct2.size(); ++i) {
                    const auto& a = ct2[i];
                    const auto& b = ct2[(i + 1) % ct2.size()];
                    if (a.second != b.second) {
                        pedges.push_back({a.first + left, a.second + top,
                                          b.first + left, b.second + top});
                    }
                    pmin_y = std::min(pmin_y, std::min(a.second, b.second) + top);
                    pmax_y = std::max(pmax_y, std::max(a.second, b.second) + top);
                }
            }
            int py0 = 0, py1 = 0;
            std::vector<std::vector<std::pair<float, float>>> pspans;
            if (!pedges.empty() && pmax_y >= pmin_y) {
                py0 = std::max((int)std::floor(pmin_y), (int)std::floor(vt));
                py1 = std::min((int)std::ceil(pmax_y), (int)std::ceil(vb));
                const bool winding_rule = (op.path_clip_fill == 0);
                pspans.reserve(std::max(0, py1 - py0));
                for (int y = py0; y < py1; ++y) {
                    const float sy = (float)y + 0.5f;
                    std::vector<std::pair<float, int>> xs;
                    for (const auto& e : pedges) {
                        if ((sy >= e.y1 && sy < e.y2) || (sy >= e.y2 && sy < e.y1)) {
                            float t = (sy - e.y1) / (e.y2 - e.y1);
                            xs.push_back({e.x1 + t * (e.x2 - e.x1),
                                          e.y2 > e.y1 ? 1 : -1});
                        }
                    }
                    std::sort(xs.begin(), xs.end(),
                              [](const auto& a, const auto& b) {
                                  return a.first < b.first;
                              });
                    std::vector<std::pair<float, float>> row;
                    if (winding_rule) {
                        int winding = 0; float span_start = 0.f; bool inside = false;
                        for (const auto& cr3 : xs) {
                            if (!inside) { span_start = cr3.first; inside = true; winding = cr3.second; }
                            else {
                                winding += cr3.second;
                                if (winding == 0) { row.push_back({span_start, cr3.first}); inside = false; }
                            }
                        }
                        if (inside) row.push_back({span_start, xs.back().first});
                    } else {
                        for (size_t i = 0; i + 1 < xs.size(); i += 2)
                            row.push_back({xs[i].first, xs[i + 1].first});
                    }
                    pspans.push_back(std::move(row));
                }
            }
            canvas.set_path_clip(py0, py1, pspans);
            last_sig = sig; last_left = (int)left; last_top = (int)top;
            last_y0 = py0; last_y1 = py1;
            last_spans = pspans;
            }
        } else if (!op.has_path_clip) {
            // Op recorded with no path clip → drop any stale mask.
            canvas.set_path_clip(0, 0, {});
        }
    };

        apply_op_clip(op);
        renderer::RGBA c = to_rgba(op.color);
        switch (op.kind) {
            case DrawOp::Kind::DRAW_COLOR: {
                if (op.x < 0.5f) {  // x flag = full-view rect
                    canvas.draw_rect(left, top, left + w, top + h, c);
                } else {
                    canvas.draw_rect(left + op.x, top + op.y,
                                     left + op.x + op.w, top + op.y + op.h, c);
                }
                break;
            }
            case DrawOp::Kind::DRAW_RECT: {
                const float x1 = left + op.x, y1 = top + op.y;
                const float x2 = left + op.w, y2 = top + op.h;
                // F-NEW-351: BlendMode.CLEAR = destination ERASE (Skia
                // BlendMode::kClear — dst replaced with transparent; compose
                // DrawCache.clear() resets the vector cache with this).
                if (op.blend_mode == 0 && !op.stroke) {
                    const int ex0 = std::max((int)std::ceil(x1), (int)cl_);
                    const int ex1 = std::min((int)std::floor(x2), (int)cr_);
                    const int ey0 = std::max((int)std::ceil(y1), (int)ct_);
                    const int ey1 = std::min((int)std::floor(y2), (int)cb_);
                    {
                        static thread_local uint64_t er_n = 0;
                        if (er_n++ < 8)
                            std::cerr << "[F351-ERASE] rect(" << ex0 << ","
                                      << ey0 << ")-(" << ex1 << "," << ey1
                                      << ") opclip=" << op.clip_l << ","
                                      << op.clip_t << "," << op.clip_r << ","
                                      << op.clip_b << " devclip=" << cl_
                                      << "," << ct_ << "," << cr_ << "," << cb_
                                      << std::endl;
                    }
                    for (int py = ey0; py < ey1; ++py)
                        for (int px = ex0; px < ex1; ++px)
                            canvas.fb().clear_pixel(px, py);
                    {
                        static thread_local uint64_t erchk_n = 0;
                        if (erchk_n++ < 2 && ex1 > ex0 && ey1 > ey0) {
                            renderer::RGBA chk =
                                canvas.fb().get_pixel((ex0 + ex1) / 2,
                                                      (ey0 + ey1) / 2);
                            std::cerr << "[F351-ERASE-CHK] center=("
                                      << (ex0 + ex1) / 2 << ","
                                      << (ey0 + ey1) / 2 << ") readback="
                                      << (int)chk.r << "," << (int)chk.g
                                      << "," << (int)chk.b << "," << (int)chk.a
                                      << " fb=" << (const void*)&canvas.fb()
                                      << std::endl;
                        }
                    }
                    break;
                }
                if (op.stroke) {
                    canvas.draw_rect(x1, y1, x2, y1 + op.stroke_w, c);
                    canvas.draw_rect(x1, y2 - op.stroke_w, x2, y2, c);
                    canvas.draw_rect(x1, y1, x1 + op.stroke_w, y2, c);
                    canvas.draw_rect(x2 - op.stroke_w, y1, x2, y2, c);
                } else {
                    canvas.draw_rect(x1, y1, x2, y2, c);
                }
                break;
            }
            case DrawOp::Kind::DRAW_ROUNDRECT: {
                // Recorded with width/height convention (unlike DRAW_RECT).
                const float x1 = left + op.x, y1 = top + op.y;
                const float x2 = x1 + op.w, y2 = y1 + op.h;
                // S67 FOUNDATION (B7): real rounded-corner rasterization.
                // Upstream law (AOSP Skia RRect / Canvas.drawRoundRect): the
                // shape is the rect minus its four corners, each corner an
                // axis-aligned quarter-circle of radius min(rx, geometry).
                // Rasterized by per-row spans: rows outside the corner bands
                // span the full width; rows inside a corner band span from
                // the quarter-circle chord. Previously v1 drew a plain rect
                // (radius recorded but not rasterized) — every Compose card /
                // Material shape rendered with square corners.
                const float rad = std::min({op.r, op.w * 0.5f, op.h * 0.5f});
                if (rad <= 0.5f) {
                    if (op.stroke) {
                        canvas.draw_rect(x1, y1, x2, y1 + op.stroke_w, c);
                        canvas.draw_rect(x1, y2 - op.stroke_w, x2, y2, c);
                        canvas.draw_rect(x1, y1, x1 + op.stroke_w, y2, c);
                        canvas.draw_rect(x2 - op.stroke_w, y1, x2, y2, c);
                    } else {
                        canvas.draw_rect(x1, y1, x2, y2, c);
                    }
                    break;
                }
                const float rad_sq = rad * rad;
                for (int yy = (int)std::floor(y1); yy < (int)std::ceil(y2); yy++) {
                    // Row-center space (pixel centers at +0.5).
                    const float py = (float)yy + 0.5f;
                    float row_l = x1, row_r = x2;
                    // Top/bottom corner bands: shrink the span by the chord.
                    float dy_top = (y1 + rad) - py;
                    float dy_bot = py - (y2 - rad);
                    float inset = 0.f;
                    if (dy_top > 0.f) {
                        inset = rad - std::sqrt(std::max(0.f, rad_sq - dy_top * dy_top));
                    } else if (dy_bot > 0.f) {
                        inset = rad - std::sqrt(std::max(0.f, rad_sq - dy_bot * dy_bot));
                    }
                    row_l += inset;
                    row_r -= inset;
                    if (row_r <= row_l) continue;
                    if (op.stroke) {
                        // Stroke: top/bottom edge rows + side columns of this
                        // span (approximation: constant stroke width, honest
                        // AOSP-equivalent geometry for the frame-evidence law).
                        if (py - y1 < (float)op.stroke_w || y2 - py <= (float)op.stroke_w) {
                            canvas.draw_rect(row_l, py - 0.5f, row_r, py + 0.5f, c);
                        } else {
                            canvas.draw_rect(row_l, py - 0.5f, row_l + op.stroke_w, py + 0.5f, c);
                            canvas.draw_rect(row_r - op.stroke_w, py - 0.5f, row_r, py + 0.5f, c);
                        }
                    } else {
                        canvas.draw_rect(row_l, py - 0.5f, row_r, py + 0.5f, c);
                    }
                }
                break;
            }
            case DrawOp::Kind::DRAW_CIRCLE: {
                // Rasterize by horizontal spans (framebuffer has no circle op).
                const float cx = left + op.x, cy = top + op.y, rr = op.r;
                if (op.stroke) {
                    for (int dy = -int(rr); dy <= int(rr); dy++) {
                        float t = std::sqrt(std::max(0.f, rr*rr - dy*dy));
                        float band = op.stroke_w;
                        float outer = std::sqrt(std::max(0.f, (rr+band)*(rr+band) - dy*dy));
                        float inner = rr - band > 0 ? std::sqrt(std::max(0.f, (rr-band)*(rr-band) - dy*dy)) : -1;
                        canvas.draw_rect(cx - outer, top + op.y + dy, cx + outer,
                                         top + op.y + dy + 1, c);
                        (void)t; (void)inner;
                    }
                } else {
                    for (int dy = -int(rr); dy <= int(rr); dy++) {
                        float dx = std::sqrt(std::max(0.f, rr*rr - dy*dy));
                        canvas.draw_rect(cx - dx, top + op.y + dy, cx + dx,
                                         top + op.y + dy + 1, c);
                    }
                }
                break;
            }
            case DrawOp::Kind::DRAW_LINE: {
                // Bresenham-lite via rects (axis-dominant lines).
                float x1 = left + op.x, y1 = top + op.y;
                float x2 = left + op.w, y2 = top + op.h;
                float dx = x2 - x1, dy = y2 - y1;
                int steps = int(std::max(std::fabs(dx), std::fabs(dy)));
                if (steps <= 0) steps = 1;
                for (int i = 0; i <= steps; i++) {
                    float px = x1 + dx * i / steps;
                    float py = y1 + dy * i / steps;
                    canvas.draw_rect(px, py, px + std::max(op.stroke_w, 1.f),
                                     py + std::max(op.stroke_w, 1.f), c);
                }
                break;
            }
            case DrawOp::Kind::DRAW_PATH: {
                // FIX-5: even-odd scanline fill across ALL recorded contours
                // (digit glyphs with counters — '0','4','6','8','9' — come
                // out with real holes). Stroke mode outlines each contour.
                if (op.contours.empty()) break;
                // Gather all edges once.
                struct Edge { float x1, y1, x2, y2; };
                std::vector<Edge> edges;
                float min_y = 1e30f, max_y = -1e30f;
                for (const auto& ct : op.contours) {
                    for (size_t i = 0; i < ct.size(); ++i) {
                        const auto& a = ct[i];
                        const auto& b = ct[(i + 1) % ct.size()];
                        if (a.second != b.second) {
                            edges.push_back({a.first + left, a.second + top,
                                             b.first + left, b.second + top});
                        }
                        min_y = std::min(min_y, std::min(a.second, b.second) + top);
                        max_y = std::max(max_y, std::max(a.second, b.second) + top);
                    }
                }
                if (edges.empty() || max_y < min_y) break;
                if (op.stroke) {
                    // Outline: walk each contour with the line rasterizer.
                    for (const auto& ct : op.contours) {
                        for (size_t i = 0; i + 1 < ct.size(); ++i) {
                            float ax = ct[i].first + left, ay = ct[i].second + top;
                            float bx = ct[i + 1].first + left, by = ct[i + 1].second + top;
                            float ddx = bx - ax, ddy = by - ay;
                            int st = int(std::max({std::fabs(ddx), std::fabs(ddy), 1.f}));
                            for (int s = 0; s <= st; ++s) {
                                float px = ax + ddx * s / st;
                                float py = ay + ddy * s / st;
                                canvas.draw_rect(px, py,
                                                 px + std::max(op.stroke_w, 1.f),
                                                 py + std::max(op.stroke_w, 1.f), c);
                            }
                        }
                    }
                    break;
                }
                const int y0 = std::max((int)std::floor(min_y), 0);
                const int y1 = (int)std::ceil(max_y);
                // F-NEW-351: BlendMode.CLEAR spans erase the destination
                // (Skia kClear) — compose DrawCache clears the vector cache
                // with a full-bounds CLEAR rect; when the vector paths are
                // themselves recorded with CLEAR the spans erase too.
                const bool path_erase = (op.blend_mode == 0);
                auto fill_span = [&](float xa, float ya, float xb, float yb) {
                    if (!path_erase) {
                        canvas.draw_rect(xa, ya, xb, yb, c);
                        return;
                    }
                    const int ex0 = std::max((int)std::ceil(xa), (int)cl_);
                    const int ex1 = std::min((int)std::floor(xb), (int)cr_);
                    const int ey0 = std::max((int)std::ceil(ya), (int)ct_);
                    const int ey1 = std::min((int)std::floor(yb), (int)cb_);
                    for (int py = ey0; py < ey1; ++py)
                        for (int px = ex0; px < ex1; ++px)
                            canvas.fb().clear_pixel(px, py);
                };
                // CYCLE-E: direction-aware crossings for the winding rule.
                std::vector<std::pair<float, int>> xs;
                const bool winding_rule = (op.fill_type == 0);
                for (int y = y0; y <= y1; ++y) {
                    const float sy = (float)y + 0.5f;
                    xs.clear();
                    for (const auto& e : edges) {
                        float ey1 = e.y1, ey2 = e.y2;
                        if ((sy >= ey1 && sy < ey2) || (sy >= ey2 && sy < ey1)) {
                            float t = (sy - ey1) / (ey2 - ey1);
                            xs.push_back({e.x1 + t * (e.x2 - e.x1),
                                          ey2 > ey1 ? 1 : -1});
                        }
                    }
                    if (xs.size() < 2) continue;
                    std::sort(xs.begin(), xs.end(),
                              [](const auto& a, const auto& b) {
                                  return a.first < b.first;
                              });
                    if (winding_rule) {
                        // CYCLE-E: AOSP default — nonzero winding rule.
                        // Same-direction overlapping contours stay filled;
                        // opposite-direction counters punch holes.
                        int winding = 0;
                        float span_start = 0.f;
                        bool inside = false;
                        for (const auto& cr : xs) {
                            if (!inside) {
                                span_start = cr.first;
                                inside = true;
                                winding = cr.second;
                            } else {
                                winding += cr.second;
                                if (winding == 0) {
                                    if (cr.first - span_start >= 0.5f)
                                        fill_span(span_start, (float)y,
                                                  cr.first, (float)y + 1);
                                    inside = false;
                                }
                            }
                        }
                        if (inside && xs.back().first - span_start >= 0.5f)
                            fill_span(span_start, (float)y,
                                      xs.back().first, (float)y + 1);
                    } else {
                        // Even-odd: fill between crossing pairs.
                        for (size_t i = 0; i + 1 < xs.size(); i += 2) {
                            float xa = xs[i].first, xb = xs[i + 1].first;
                            if (xb - xa < 0.5f) continue;
                            fill_span(xa, (float)y, xb, (float)y + 1);
                        }
                    }
                }
                break;
            }
            case DrawOp::Kind::DRAW_TEXT: {
                // S68 §14: paint text size set → REAL shaping pipeline
                // (FreeType/HarfBuzz/FriBidi — full Unicode/RTL/Persian, the
                // SAME engine TextView uses; was ASCII-only bitmap font).
                // No text size → legacy bitmap-font path (byte-identical).
                if (op.text_size_px > 0.f && fonts::TextShaper::instance().available()) {
                    if (getenv("MINIANDROID_S109_BITMAP")) {
                        std::cerr << "[S109-DRAWTEXT] replay '"
                                  << op.text.substr(0, 30) << "' at ("
                                  << (left + op.x) << "," << (top + op.y)
                                  << ") size=" << op.text_size_px
                                  << " color=0x" << std::hex << op.color << std::dec
                                  << std::endl;
                    }
                    fonts::TextShaper::instance().draw(
                        canvas.fb(), op.text, left + op.x, top + op.y,
                        op.text_size_px, c, op.text_bold, op.text_face);
                } else {
                    canvas.draw_text(op.text, left + op.x, top + op.y, c, &font);
                }
                break;
            }
            case DrawOp::Kind::DRAW_BITMAP: {
                // S68 §12: drawBitmap replay — pixels from BitmapStore,
                // src/dst rect law, nearest sampling (FilterBitmap=false).
                const StoredBitmap* sb = BitmapStore::instance().get(op.bitmap_id);
                {
                    static const bool dbt_on =
                        std::getenv("MINIANDROID_DRAWABLE_DRAW_TRACE") != nullptr;
                    static thread_local uint64_t dbt_n = 0;
                    if (dbt_on && dbt_n++ < 3000) {
                        uint64_t sum = 0, nz = 0;
                        if (sb && !sb->rgba.empty()) {
                            const size_t lim = sb->rgba.size();
                            for (size_t i = 0; i + 3 < lim; i += 4 * 997) {
                                sum += sb->rgba[i] + sb->rgba[i+1] +
                                       sb->rgba[i+2] + sb->rgba[i+3];
                                if (sb->rgba[i+3]) ++nz;
                            }
                        }
                        std::cerr << "[S232-REPLAY-BMP] id=" << op.bitmap_id
                                  << " have=" << (sb ? 1 : 0)
                                  << " rgba=" << (sb ? sb->rgba.size() : 0)
                                  << " wh=" << (sb ? sb->width : 0) << "x"
                                  << (sb ? sb->height : 0)
                                  << " sum=" << sum << " nz=" << nz
                                  << " dst=" << op.has_dst
                                  << " x=" << op.x << " y=" << op.y
                                  << " w=" << op.w << " h=" << op.h
                                  << " left=" << left << " top=" << top
                                  << " clip=" << canvas.has_clip() << std::endl;
                    }
                }
                if (!sb || sb->rgba.empty()) {
                    // S82-GFX §6: CANVAS chain bit — bitmap unresolved at replay.
                    if (diagnostics::GfxProvenance::instance().enabled())
                        diagnostics::GfxProvenance::instance().record_canvas_bitmap(
                            op.bitmap_id, false, 0, 0, false);
                    break;
                }
                int sw = sb->width, sh = sb->height;
                int sx = 0, sy = 0;
                if (op.has_src) {
                    sx = (int)op.src_l; sy = (int)op.src_t;
                    sw = (int)(op.src_r - op.src_l);
                    sh = (int)(op.src_b - op.src_t);
                }
                int dx = (int)(left + op.x), dy = (int)(top + op.y);
                // S83: op.w/h = -1 → natural-size law (Matrix overload where
                // the dst space IS the bitmap pixel space).
                int dw = op.has_dst ? (op.w > 0 ? (int)op.w : sw) : sw;
                int dh = op.has_dst ? (op.h > 0 ? (int)op.h : sh) : sh;
                if (sw <= 0 || sh <= 0 || dw <= 0 || dh <= 0) break;
                // CONT-64 W2 (F-NEW-352): the PorterDuff color-filter law —
                // per-pixel tint applied to the SOURCE pixels before the
                // blend. AOSP PorterDuffColorFilter(color, mode): SRC = the
                // filter color, DST = the drawn pixel. The canonical
                // consumer is the icon tint (SRC_IN over a glyph shape: the
                // tint's RGB replaces the shape's RGB, the shape's alpha
                // survives). Mode ordinals = AOSP PorterDuff.Mode.values()
                // order; unknown/unresolved modes = honest no-tint.
                auto tint_apply = [&](renderer::RGBA dst) -> renderer::RGBA {
                    const int sr = (op.tint_color >> 16) & 0xFF;
                    const int sg = (op.tint_color >> 8) & 0xFF;
                    const int sb = op.tint_color & 0xFF;
                    const int sa = (op.tint_color >> 24) & 0xFF;
                    const int dr = dst.r, dg = dst.g, db = dst.b, da = dst.a;
                    int orr, og, ob, oa;
                    switch (op.tint_mode) {
                        case 5:  // SRC_IN: out = src * dst.a
                            orr = sr * da / 255; og = sg * da / 255;
                            ob = sb * da / 255; oa = sa * da / 255;
                            break;
                        case 9:  // SRC_ATOP: src over dst where dst opaque
                            orr = (sr * da + dr * (255 - da)) / 255;
                            og = (sg * da + dg * (255 - da)) / 255;
                            ob = (sb * da + db * (255 - da)) / 255;
                            oa = da;
                            break;
                        case 14:  // MULTIPLY
                            orr = sr * dr / 255; og = sg * dg / 255;
                            ob = sb * db / 255;
                            oa = sa + da - sa * da / 255;
                            break;
                        case 15:  // SCREEN
                            orr = 255 - (255 - sr) * (255 - dr) / 255;
                            og = 255 - (255 - sg) * (255 - dg) / 255;
                            ob = 255 - (255 - sb) * (255 - db) / 255;
                            oa = sa + da - sa * da / 255;
                            break;
                        case 3:  // SRC_OVER (plain tint over the shape)
                            orr = sr * sa / 255 + dr * (255 - sa) / 255;
                            og = sg * sa / 255 + dg * (255 - sa) / 255;
                            ob = sb * sa / 255 + db * (255 - sa) / 255;
                            oa = sa + da * (255 - sa) / 255;
                            break;
                        case 4:  // DST_OVER: the drawn pixel wins where opaque
                            orr = dr * da / 255 + sr * (255 - da) / 255;
                            og = dg * da / 255 + sg * (255 - da) / 255;
                            ob = db * da / 255 + sb * (255 - da) / 255;
                            oa = da + sa * (255 - da) / 255;
                            break;
                        case 6:  // DST_IN: keep dst inside src alpha
                            orr = dr * sa / 255; og = dg * sa / 255;
                            ob = db * sa / 255; oa = da * sa / 255;
                            break;
                        case 8:  // DST_OUT
                            orr = dr * (255 - sa) / 255;
                            og = dg * (255 - sa) / 255;
                            ob = db * (255 - sa) / 255;
                            oa = da * (255 - sa) / 255;
                            break;
                        case 1:  // SRC: the tint replaces the pixel
                            orr = sr; og = sg; ob = sb; oa = sa;
                            break;
                        default:  // honest no-tint for unimplemented modes
                            return dst;
                    }
                    return renderer::RGBA(
                        (uint8_t)std::min(255, std::max(0, orr)),
                        (uint8_t)std::min(255, std::max(0, og)),
                        (uint8_t)std::min(255, std::max(0, ob)),
                        (uint8_t)std::min(255, std::max(0, oa)));
                };
                if (op.has_affine && (op.affine.b != 0.f || op.affine.c != 0.f ||
                                      op.affine_exact)) {
                    // Rotated/skewed dst: inverse-map per-pixel sampling.
                    const Affine2D& m = op.affine;
                    const float det = m.a * m.d - m.b * m.c;
                    if (std::fabs(det) < 1e-9f) break;
                    const float alpha = ((op.color >> 24) & 0xFF) / 255.f;
                    for (int pyi = dy; pyi < dy + dh; pyi++) {
                        for (int pxi = dx; pxi < dx + dw; pxi++) {
                            const float X = (float)pxi - left - m.e;
                            const float Y = (float)pyi - top - m.f;
                            const float u = ( m.d * X - m.c * Y) / det;
                            const float v = (-m.b * X + m.a * Y) / det;
                            if (u < 0.f || v < 0.f || u >= (float)dw || v >= (float)dh) continue;
                            const int spx = sx + (int)(u * (float)sw / (float)dw);
                            const int spy = sy + (int)(v * (float)sh / (float)dh);
                            if (spx < 0 || spy < 0 || spx >= sb->width || spy >= sb->height) continue;
                            const uint8_t* p = &sb->rgba[((size_t)spy * sb->width + spx) * 4];
                            renderer::RGBA src(p[0], p[1], p[2],
                                               (uint8_t)std::min(255.f, p[3] * alpha));
                            // F-NEW-352: the draw-time tint (SRC = the filter
                            // color, DST = the sampled bitmap pixel).
                            if (op.has_tint && op.tint_mode >= 1)
                                src = tint_apply(src);
                            if (!canvas.has_clip() ||
                                (pxi >= (int)cl_ && pxi < (int)cr_ && pyi >= (int)ct_ && pyi < (int)cb_)) {
                                renderer::RGBA dstc = canvas.fb().get_pixel(pxi, pyi);
                                canvas.fb().set_pixel(pxi, pyi, renderer::blend(src, dstc));
                            }
                        }
                    }
                } else {
                    if (op.has_tint && op.tint_mode >= 1) {
                        // F-NEW-352: tint the source region into a temp
                        // buffer (the draw_image_region fast path is
                        // byte-identical for untinted ops).
                        std::vector<uint8_t> tinted((size_t)sw * sh * 4);
                        for (int yy = 0; yy < sh; yy++) {
                            for (int xx = 0; xx < sw; xx++) {
                                const uint8_t* p = &sb->rgba[
                                    ((size_t)(sy + yy) * sb->width + (sx + xx)) * 4];
                                renderer::RGBA px = tint_apply(renderer::RGBA(
                                    p[0], p[1], p[2], p[3]));
                                uint8_t* q = &tinted[((size_t)yy * sw + xx) * 4];
                                q[0] = px.r; q[1] = px.g; q[2] = px.b; q[3] = px.a;
                            }
                        }
                        canvas.draw_image_region(tinted.data(), sw, sh,
                                                 0, 0, sw, sh, dx, dy, dw, dh);
                    } else {
                        canvas.draw_image_region(sb->rgba.data(), sb->width, sb->height,
                                                 sx, sy, sw, sh, dx, dy, dw, dh);
                    }
                }
                // S82-GFX §6: bitmap resolved + CANVAS_WRITTEN evidence.
                if (diagnostics::GfxProvenance::instance().enabled())
                    diagnostics::GfxProvenance::instance().record_canvas_bitmap(
                        op.bitmap_id, true, sb->width, sb->height, true);
                break;
            }
            case DrawOp::Kind::DRAW_PAINT: {
                canvas.draw_rect(left, top, left + w, top + h, c);
                break;
            }
            case DrawOp::Kind::DRAW_POINTS: {
                // S83-GFX-BASE: each point = strokeWidth square centered on
                // the mapped coordinate (same law as drawPoint).
                if (op.contours.empty()) break;
                const float side = std::max(op.stroke_w, 1.f);
                for (const auto& p : op.contours[0]) {
                    canvas.draw_rect(left + p.first - side / 2.f,
                                     top + p.second - side / 2.f,
                                     left + p.first + side / 2.f,
                                     top + p.second + side / 2.f, c);
                }
                break;
            }
            case DrawOp::Kind::DRAW_LINES: {
                // S83-GFX-BASE: consecutive point pairs → segments (the
                // DRAW_LINE raster law: stepped rects along the segment).
                if (op.contours.empty()) break;
                const auto& pts = op.contours[0];
                for (size_t i = 0; i + 1 < pts.size(); i += 2) {
                    float x1 = left + pts[i].first, y1 = top + pts[i].second;
                    float x2 = left + pts[i + 1].first, y2 = top + pts[i + 1].second;
                    float dx = x2 - x1, dy = y2 - y1;
                    int steps = int(std::max(std::fabs(dx), std::fabs(dy)));
                    if (steps <= 0) steps = 1;
                    // OOM guard: a garbage-coordinate segment (uninitialized
                    // app state — e.g. the fill-array-data float[] law bug
                    // fixed in the same wave) must not flood the command
                    // trace with millions of CanvasCommand records.
                    // 1<<20 >> any on-canvas diagonal; real pixels unaffected.
                    if (steps > (1 << 20)) {
                        warn_noop("Canvas", "drawLines(steps-capped)");
                        steps = (1 << 20);
                    }
                    const float side = std::max(op.stroke_w, 1.f);
                    for (int s = 0; s <= steps; s++) {
                        float px = x1 + dx * s / steps;
                        float py = y1 + dy * s / steps;
                        canvas.draw_rect(px, py, px + side, py + side, c);
                    }
                }
                break;
            }
            case DrawOp::Kind::DRAW_POS_TEXT: {
                // S83-GFX-BASE: char i at pos[2i] (baseline origin law —
                // identical to DRAW_TEXT's origin handling).
                if (op.contours.empty()) break;
                const auto& pos = op.contours[0];
                for (size_t i = 0; i < pos.size() && i < op.text.size(); i++) {
                    const std::string glyph(1, op.text[i]);
                    renderer::RGBA tc = to_rgba(op.color);
                    if (op.text_size_px > 0.f &&
                        fonts::TextShaper::instance().available()) {
                        fonts::TextShaper::instance().draw(
                            canvas.fb(), glyph, left + pos[i].first,
                            top + pos[i].second, op.text_size_px, tc,
                            op.text_bold, op.text_face);
                    } else {
                        canvas.draw_text(glyph, left + pos[i].first,
                                         top + pos[i].second, tc, &font);
                    }
                }
                break;
            }
        }
    };

    // ── S83: layer stack (Contract C6 render-target model) ───────────────
    struct LayerFrame {
        std::unique_ptr<renderer::FrameBuffer> fb;
        std::unique_ptr<renderer::SoftwareCanvas> cnv;
        int ox = 0, oy = 0;    // origin RELATIVE to the parent target
        int vx = 0, vy = 0;    // origin in view space (op shift for children)
        float alpha = 1.f;
    };
    std::vector<LayerFrame> layers;

    for (const auto& op : ops_) {
        if (op.kind == DrawOp::Kind::SAVE_LAYER) {
            // Layer bounds in view space: op bounds ∩ op clip ∩ view bounds.
            float L = left + op.x, T = top + op.y;
            float R = L + op.w, B = T + op.h;
            if (op.has_clip) {
                L = std::max(L, left + op.clip_l);
                T = std::max(T, top + op.clip_t);
                R = std::min(R, left + op.clip_r);
                B = std::min(B, top + op.clip_b);
            }
            L = std::max(L, left); T = std::max(T, top);
            R = std::min(R, left + w); B = std::min(B, top + h);
            LayerFrame lf;
            lf.vx = (int)std::floor(L); lf.vy = (int)std::floor(T);
            const int lw = std::max(0, (int)std::ceil(R) - lf.vx);
            const int lh = std::max(0, (int)std::ceil(B) - lf.vy);
            lf.ox = lf.vx - (layers.empty() ? 0 : layers.back().vx);
            lf.oy = lf.vy - (layers.empty() ? 0 : layers.back().vy);
            lf.alpha = ((op.color >> 24) & 0xFF) / 255.f;
            if (lw > 0 && lh > 0) {
                lf.fb = std::make_unique<renderer::FrameBuffer>(lw, lh);
                lf.fb->set_alpha_preserve(true);
                lf.fb->clear(renderer::Colors::TRANSPARENT);
                lf.cnv = std::make_unique<renderer::SoftwareCanvas>(lf.fb.get());
            }
            layers.push_back(std::move(lf));
            continue;
        }
        if (op.kind == DrawOp::Kind::END_LAYER) {
            if (layers.empty()) continue;
            LayerFrame lf = std::move(layers.back());
            layers.pop_back();
            if (!lf.fb) continue;
            // AUDIT-H4 (2026-11-23): the parent pick checked ONLY the stack
            // — a frame whose cnv is null (SAVE_LAYER zero-area boundary)
            // deref'd null here while the normal-op path below guards
            // !layers.back().cnv. Same guard, both composite legs.
            renderer::SoftwareCanvas* parent_c =
                layers.empty() || !layers.back().cnv ? &canvas : layers.back().cnv.get();
            renderer::SoftwareCanvas& parent = *parent_c;
            // Composite: src_over(layer_px × layer_alpha, parent_px) —
            // set_pixel picks the correct law per target (opaque base =
            // legacy blend; nested layer = alpha accumulation).
            // F-NEW-777 (#757, M32): compositing into the BASE canvas
            // honours the ancestor-clip window (the raw set_pixel bypasses
            // the canvas clip); nested layers are guarded at their own
            // outer composite, where absolute coordinates exist.
            const bool base_777 = (parent_c == &canvas);
            for (int yy = 0; yy < lf.fb->get_height(); yy++) {
                for (int xx = 0; xx < lf.fb->get_width(); xx++) {
                    const renderer::RGBA sp = lf.fb->get_pixel(xx, yy);
                    if (sp.a == 0) continue;
                    const uint8_t la = (uint8_t)std::min(
                        255.f, std::round(sp.a * lf.alpha));
                    if (la == 0) continue;
                    const renderer::RGBA src(sp.r, sp.g, sp.b, la);
                    if (base_777 && anc_active_777) {
                        const int apx = lf.ox + xx, apy = lf.oy + yy;
                        if (apx < anc_l || apx >= anc_r ||
                            apy < anc_t || apy >= anc_b)
                            continue;
                    }
                    parent.target()->set_pixel(lf.ox + xx, lf.oy + yy, src);
                }
            }
            continue;
        }
        // Normal op → the current target (base canvas or innermost layer).
        if (layers.empty() || !layers.back().cnv) {
            // F-NEW-777 (#757, M32): the clamp baseline = view bounds ∩
            // the ancestor-clip window (anc_l..anc_b args). Op geometry
            // (left, top) keeps the ORIGINAL view space — only the clamp
            // tightens, so ops render where they were recorded but
            // pixels outside the ancestor window clip away (the AOSP
            // inherited-clip law).
            float vl777 = left, vt777 = top, vr777 = left + w, vb777 = top + h;
            if (anc_active_777) {
                vl777 = std::max(vl777, (float)anc_l);
                vt777 = std::max(vt777, (float)anc_t);
                vr777 = std::min(vr777, (float)anc_r);
                vb777 = std::min(vb777, (float)anc_b);
            }
            replay_one(op, canvas, left, top, w, h,
                       vl777, vt777, vr777, vb777);
        } else {
            LayerFrame& lf = layers.back();
            replay_one(op, *lf.cnv, left - lf.vx, top - lf.vy,
                       (float)lf.fb->get_width(), (float)lf.fb->get_height(),
                       0.f, 0.f, (float)lf.fb->get_width(),
                       (float)lf.fb->get_height());
        }
    }
    // Defensive: close any unclosed layers (record side pairs them; a
    // malformed stream must still produce honest pixels).
    while (!layers.empty()) {
        LayerFrame lf = std::move(layers.back());
        layers.pop_back();
        if (!lf.fb) continue;
        // AUDIT-H4: same parent-null guard as the END_LAYER leg.
        renderer::SoftwareCanvas& parent =
            layers.empty() || !layers.back().cnv
                ? canvas
                : *layers.back().cnv;
        for (int yy = 0; yy < lf.fb->get_height(); yy++)
            for (int xx = 0; xx < lf.fb->get_width(); xx++) {
                const renderer::RGBA sp = lf.fb->get_pixel(xx, yy);
                if (sp.a == 0) continue;
                const uint8_t la = (uint8_t)std::min(255.f, std::round(sp.a * lf.alpha));
                if (la == 0) continue;
                parent.target()->set_pixel(lf.ox + xx, lf.oy + yy,
                                           renderer::RGBA(sp.r, sp.g, sp.b, la));
            }
    }
    capturing_ = false;
    canvas.clear_clip();   // S68: the clip is per-view — never leak it
    return ops_.size();
}

CallResult CanvasShadow::dispatch(const CallContext& ctx) {
    const std::string& cls = ctx.class_name;
    const std::string& m = ctx.method;


    // ── RenderNode (UC009 H-072: Compose recording model) ─────────────
    if (cls == "Landroid/view/RenderNode;" || cls.find("RenderNode;") != std::string::npos) {
        const uint32_t recv = ctx.receiver_id;
        if (m == "beginRecording") {
            // AOSP: switches this node into a FRESH recording mode and
            // returns the node's RecordingCanvas. We route subsequent Canvas
            // ops into the node's op list; the returned object is a shared
            // RecordingCanvas receiver (single-threaded draw = safe).
            //
            // F-NEW-380 (CONT-77, ROOT-CAUSED-FIXED): AOSP RecordingCanvas
            // beginRecording law — "The previous recording is discarded":
            // every beginRecording starts a FRESH display list. The old code
            // kept appending to the node's prior op list, so every re-record
            // of a layer ACCUMULATED its previous content (C77-RECORD rows:
            // node 9348 prior_ops 1→9 growing within one frame; the flooded
            // op stream carried 1562 identical 'New game' TEXT ops). Replay
            // (drawRenderNode) then copied the ever-growing list per level —
            // the compose draw burned the whole wall budget re-recording and
            // replaying duplicate content, the frame never completed, and
            // the F-NEW-298 honesty law (correctly) never presented it —
            // dooz's DEFAULT_BACKGROUND_ONLY face. Clearing on begin is the
            // faithful AOSP semantic, generic (no app/R8-specific code), and
            // makes re-recording IDEMPOTENT under any invalidation cadence.
            render_nodes_[recv].clear();
            recording_node_ = recv;
            uint32_t canvas_id = heap_ ? heap_->get_or_create("Landroid/graphics/RecordingCanvas;") : recv;
            return CallResult::handled_object(canvas_id, "Landroid/graphics/RecordingCanvas;");
        }
        if (m == "endRecording") {
            recording_node_ = 0;
            return CallResult::handled_void();
        }
        if (m == "setPosition") {
            // setPosition(left, top, right, bottom)
            if (ctx.args.size() >= 4) {
                node_pos_l_[recv] = arg_as_float(ctx, 0, 0.f);
                node_pos_t_[recv] = arg_as_float(ctx, 1, 0.f);
            }
            return CallResult::handled_bool(true);
        }
        if (m == "setTranslationX" || m == "setTranslationY" || m == "setElevation" ||
            m == "setAlpha" || m == "setCameraDistance" || m == "setPivotX" || m == "setPivotY" ||
            m == "setScaleX" || m == "setScaleY" || m == "setRotation" || m == "setClipToBounds" ||
            m == "setClipToOutline" || m == "setOutline" || m == "setHasDisplayList" ||
            m == "setUsageHint" || m == "isValid" || m == "discardDisplayList") {
            return CallResult::handled_bool(true);
        }
        return CallResult::not_handled();
    }

    // ── Paint ──────────────────────────────────────────────────────────
    if (cls.find("Paint;") != std::string::npos) {
        const uint32_t recv = ctx.receiver_id;
        if (m == "setColor") {
            paint_color_[recv] = (uint32_t)ctx.arg_as_int(0, 0xFF000000);
            // CONT-37 diag (bounded): which objects receive setColor and
            // with what color — the Layout.draw text law resolves the op
            // color from THIS map; a missed setColor = black-on-black text.
            // S164 D3-diag: MINIANDROID_SETCOLOR_TRACE=1 raises the cap to
            // 200000 (the 60-row cap hid the real color history behind it).
            {
                static thread_local uint64_t sc_n = 0;
                static const uint64_t sc_cap =
                    std::getenv("MINIANDROID_SETCOLOR_TRACE") ? 200000ULL
                                                              : 60ULL;
                if (sc_n++ < sc_cap)
                    std::cerr << "[F298-SETCOLOR] recv=" << recv
                              << " cls=" << cls
                              << " color=0x" << std::hex
                              << paint_color_[recv] << std::dec
                              << " caller=" << ctx.caller
                              << std::endl;
            }
            return CallResult::handled_void();
        }
        if (m == "setARGB") {
            // ────────────────────────────────────────────────────────────
            // S67 FOUNDATION (A5, f08_canvasops fixture): Paint.setARGB was
            // UNHANDLED — the call fell through to not_handled(), the paint
            // color stayed 0xFF000000, and every setARGB-colored shape drew
            // black (or was silently dropped). Upstream law (AOSP Paint
            // .java setARGB): setARGB(a,r,g,b) == setColor((a<<24)|(r<<16)|
            // (g<<8)|b) with per-channel 8-bit truncation. Same storage as
            // setColor so every downstream consumer (paint_color()) sees it.
            // ────────────────────────────────────────────────────────────
            uint32_t a = (uint32_t)ctx.arg_as_int(0, 255) & 0xFF;
            uint32_t r = (uint32_t)ctx.arg_as_int(1, 0) & 0xFF;
            uint32_t g = (uint32_t)ctx.arg_as_int(2, 0) & 0xFF;
            uint32_t b = (uint32_t)ctx.arg_as_int(3, 0) & 0xFF;
            paint_color_[recv] = (a << 24) | (r << 16) | (g << 8) | b;
            return CallResult::handled_void();
        }
        if (m == "getColor") {
            return CallResult::handled_int((int32_t)paint_color(recv));
        }
        if (m == "setAlpha") {
            uint32_t cur = paint_color(recv);
            uint32_t a = (uint32_t)ctx.arg_as_int(0, 255) & 0xFF;
            paint_color_[recv] = (cur & 0x00FFFFFF) | (a << 24);
            return CallResult::handled_void();
        }
        if (m == "setAntiAlias" || m == "setDither" ||
            m == "setFakeBoldText" || m == "setUnderlineText" || m == "setFlags") {
            if (m == "setFakeBoldText")
                paint_fake_bold_[recv] = ctx.arg_as_bool(0, false);
            return CallResult::handled_void();
        }
        if (m == "setFilterBitmap") {
            // S68 §12: consumed by Canvas.drawBitmap (nearest vs bilinear).
            paint_filter_bitmap_[recv] = ctx.arg_as_bool(0, false);
            return CallResult::handled_void();
        }
        // CONT-64 W2 (F-NEW-352): the Paint color filter law — the draw-time
        // tint. AOSP Paint.java: setColorFilter(ColorFilter filter) stores
        // the filter on the paint; every draw with this paint applies it.
        // The engine records the ColorFilter heap object id (the color +
        // PorterDuff mode live on the object, captured by the ctor law in
        // the engine — F-NEW-352); drawBitmap snapshots op.tint_* at record
        // time and the replay applies the filter per pixel.
        if (m == "setColorFilter") {
            const uint32_t cf = ctx.arg_as_object(0, 0);
            if (cf != 0)
                paint_colorfilter_[recv] = cf;
            else
                paint_colorfilter_.erase(recv);   // AOSP: null clears it.
            return CallResult::handled_void();
        }
        if (m == "getColorFilter") {
            auto it = paint_colorfilter_.find(recv);
            if (it != paint_colorfilter_.end() && it->second != 0)
                return CallResult::handled_object(
                    it->second, "Landroid/graphics/ColorFilter;");
            return CallResult::handled_null();
        }
        if (m == "setStrokeWidth") {
            paint_stroke_w_[recv] = arg_as_float(ctx, 0, 1.f);
            return CallResult::handled_void();
        }
        if (m == "setStyle") {
            // CYCLE-E: accept the AOSP ordinal (int callers) OR the framework
            // enum object synthesized by the engine (Paint.Style.* — the arg
            // previously arrived as NULL and the call silently degraded to
            // FILL). Ordinals: 0 FILL, 1 STROKE, 2 FILL_AND_STROKE.
            int style = enum_arg_ordinal(ctx, 0, -1);
            if (style < 0 || style > 2) style = 0;
            paint_style_[recv] = style;
            return CallResult::handled_void();
        }
        if (m == "setBlendMode") {
            // F-NEW-351 (AOSP Paint.java setBlendMode law): record the
            // BlendMode ordinal per paint; the replay honors CLEAR as a
            // destination ERASE (Skia BlendMode::kClear — dst replaced with
            // transparent, never painted). The canonical consumer is
            // compose DrawCache.clear() = drawRect(Black, BlendMode.Clear)
            // — the vector-icon cache reset that previously painted the
            // cache bitmap SOLID BLACK (the dooz material-icon squares).
            // Ordinals = AOSP android.graphics.BlendMode decl order:
            // 0 CLEAR, 1 SRC, 2 DST, 3 SRC_OVER, 4 DST_OVER, 5 SRC_IN,
            // 6 DST_IN, 7 SRC_OUT, 8 DST_OUT, 9 SRC_ATOP, 10 DST_ATOP,
            // 11 XOR, 12 DARKEN, 13 LIGHTEN, 14 MULTIPLY, 15 SCREEN,
            // 16 PLUS, 17 OVERLAY, 18 REDUCE.
            paint_blendmode_[recv] = enum_arg_ordinal(ctx, 0, -1);
            {
                static thread_local uint64_t sbm_n = 0;
                if (sbm_n++ < 8)
                    std::cerr << "[F351-SBM] recv=" << recv
                              << " ordinal=" << paint_blendmode_[recv]
                              << " caller=" << ctx.caller << std::endl;
            }
            return CallResult::handled_void();
        }
        if (m == "getBlendMode") {
            return CallResult::not_handled();
        }
        if (m == "setTextSize") {
            paint_text_size_[recv] = arg_as_float(ctx, 0, 32.f);
            return CallResult::handled_void();
        }
        if (m == "setTypeface") {
            // cont70 ANT-6: carry the app face (__font_face_idx__ on the
            // Typeface object minted by the ANT-6 factory law) into the
            // paint state; the drawText family passes it to TextShaper.draw.
            // Null arg or absent field = system face (legacy behavior).
            const uint32_t tf = ctx.arg_as_object(0, 0);
            int fidx = -1;
            if (tf != 0 && heap_ &&
                heap_->get_object_int_field(tf, "__font_face_idx__", fidx) &&
                fidx >= 0) {
                paint_face_idx_[recv] = fidx;
            } else {
                paint_face_idx_.erase(recv);
            }
            {
                static thread_local uint64_t ant6_stf = 0;
                if (ant6_stf++ < 12)
                    std::cerr << "[ANT6-STF] recv=" << recv
                              << " tf=" << tf
                              << " face=" << fidx
                              << " caller=" << ctx.caller << std::endl;
            }
            return CallResult::handled_void();
        }
        if (m == "setTextAlign" || m == "setShadowLayer") {
            return CallResult::handled_void();
        }
        if (m == "<init>") {
            paint_color_[recv] = 0xFF000000;
            return CallResult::handled_void();
        }
        return CallResult::not_handled();
    }

    // ── Path (FIX-5 + CYCLE-E: real geometry recording) ──────────────
    if (cls.find("graphics/Path;") != std::string::npos) {
        const uint32_t recv = ctx.receiver_id;
        PathData& pd = paths_[recv];
        // Android docs: a segment call on an empty path implies moveTo(0,0).
        auto ensure_open = [&pd]() {
            if (!pd.open) {
                pd.contours.push_back({});
                pd.open = true;
                pd.sx = pd.sy = 0.f;
                pd.contours.back().push_back({0.f, 0.f});
            }
        };
        // ── S88 F-NEW-180: Path constructor law ──────────────────────────
        // AOSP Path.java: Path() starts empty; Path(Path src) copies the
        // geometry. Ground truth: simplestopwatch's MiniFont glyph table is
        // built as `map.put(c, new Glyph(width, lsb, pm.makePath()))` where
        // makePath() returns `new Path()` — with no <init> law the shadow
        // chain fell through and the Glyph.path field stayed null, and
        // tweakWidth's g.path.transform(m) NPE'd at APP BOUNDARY (the whole
        // onCreate family died → button/time fields never assigned).
        if (m == "<init>") {
            const uint32_t src = ctx.arg_as_object(0, 0);
            auto sit = paths_.find(src);
            if (src != 0 && src != recv && sit != paths_.end())
                pd = sit->second;   // Path(Path src) copy law
            else
                pd = PathData{};    // Path() — empty
            return CallResult::handled_void();
        }
        if (m == "reset" || m == "rewind") {
            pd = PathData{};
            return CallResult::handled_void();
        }
        if (m == "moveTo") {
            pd.contours.push_back({});
            pd.cx = pd.sx = arg_as_float(ctx, 0);
            pd.cy = pd.sy = arg_as_float(ctx, 1);
            pd.open = true;
            pd.contours.back().push_back({pd.cx, pd.cy});
            return CallResult::handled_void();
        }
        if (m == "rMoveTo") {
            // CYCLE-E: relative move — starts a NEW sub-path offset from the
            // last point; empty path behaves as moveTo(dx,dy) per AOSP.
            float bx = 0.f, by = 0.f;
            if (!pd.contours.empty() && !pd.contours.back().empty()) {
                bx = pd.contours.back().back().first;
                by = pd.contours.back().back().second;
            }
            pd.contours.push_back({});
            pd.cx = pd.sx = bx + arg_as_float(ctx, 0);
            pd.cy = pd.sy = by + arg_as_float(ctx, 1);
            pd.open = true;
            pd.contours.back().push_back({pd.cx, pd.cy});
            return CallResult::handled_void();
        }
        if (m == "lineTo") {
            ensure_open();
            pd.cx = arg_as_float(ctx, 0);
            pd.cy = arg_as_float(ctx, 1);
            pd.contours.back().push_back({pd.cx, pd.cy});
            return CallResult::handled_void();
        }
        if (m == "rLineTo") {
            // CYCLE-E: relative line from the current point.
            ensure_open();
            pd.cx += arg_as_float(ctx, 0);
            pd.cy += arg_as_float(ctx, 1);
            pd.contours.back().push_back({pd.cx, pd.cy});
            return CallResult::handled_void();
        }
        if (m == "quadTo") {
            ensure_open();
            const float x1 = arg_as_float(ctx, 0), y1 = arg_as_float(ctx, 1);
            const float x2 = arg_as_float(ctx, 2), y2 = arg_as_float(ctx, 3);
            // Flatten the quadratic Bézier (8 segments — plenty at UI size).
            flatten_quad(pd.contours.back(), pd.cx, pd.cy, x1, y1, x2, y2);
            pd.cx = x2; pd.cy = y2;
            return CallResult::handled_void();
        }
        if (m == "rQuadTo") {
            // CYCLE-E: relative quadratic control/end points.
            ensure_open();
            const float dx1 = arg_as_float(ctx, 0), dy1 = arg_as_float(ctx, 1);
            const float dx2 = arg_as_float(ctx, 2), dy2 = arg_as_float(ctx, 3);
            flatten_quad(pd.contours.back(), pd.cx, pd.cy,
                         pd.cx + dx1, pd.cy + dy1, pd.cx + dx2, pd.cy + dy2);
            pd.cx += dx2; pd.cy += dy2;
            return CallResult::handled_void();
        }
        if (m == "cubicTo") {
            // CYCLE-E: cubic Bézier — the workhorse behind real glyph
            // outlines, bubble tails, and curved dividers. Flattened to a
            // 12-segment polyline (sub-pixel accuracy at UI sizes).
            ensure_open();
            const float x1 = arg_as_float(ctx, 0), y1 = arg_as_float(ctx, 1);
            const float x2 = arg_as_float(ctx, 2), y2 = arg_as_float(ctx, 3);
            const float x3 = arg_as_float(ctx, 4), y3 = arg_as_float(ctx, 5);
            flatten_cubic(pd.contours.back(), pd.cx, pd.cy,
                          x1, y1, x2, y2, x3, y3);
            pd.cx = x3; pd.cy = y3;
            return CallResult::handled_void();
        }
        if (m == "rCubicTo") {
            // CYCLE-E: relative cubic — all six offsets from current point.
            ensure_open();
            const float dx1 = arg_as_float(ctx, 0), dy1 = arg_as_float(ctx, 1);
            const float dx2 = arg_as_float(ctx, 2), dy2 = arg_as_float(ctx, 3);
            const float dx3 = arg_as_float(ctx, 4), dy3 = arg_as_float(ctx, 5);
            flatten_cubic(pd.contours.back(), pd.cx, pd.cy,
                          pd.cx + dx1, pd.cy + dy1,
                          pd.cx + dx2, pd.cy + dy2,
                          pd.cx + dx3, pd.cy + dy3);
            pd.cx += dx3; pd.cy += dy3;
            return CallResult::handled_void();
        }
        if (m == "close") {
            if (pd.open && !pd.contours.empty()) {
                pd.contours.back().push_back({pd.sx, pd.sy});
                pd.cx = pd.sx; pd.cy = pd.sy;
                pd.open = false;
            }
            return CallResult::handled_void();
        }
        if (m == "offset") {
            // CYCLE-E: REAL geometry offset (was: silently ignored).
            // offset(dx,dy) shifts the recorded path; offset(dx,dy,dst)
            // stores the shifted copy into dst and leaves this path alone.
            const float dx = arg_as_float(ctx, 0, 0.f);
            const float dy = arg_as_float(ctx, 1, 0.f);
            if (ctx.args.size() >= 3) {
                const uint32_t dst_id = ctx.arg_as_object(2, 0);
                PathData& dst = paths_[dst_id];
                dst = pd;
                for (auto& c : dst.contours)
                    for (auto& p : c) { p.first += dx; p.second += dy; }
                dst.cx += dx; dst.cy += dy; dst.sx += dx; dst.sy += dy;
            } else if (dx != 0.f || dy != 0.f) {
                for (auto& c : pd.contours)
                    for (auto& p : c) { p.first += dx; p.second += dy; }
                pd.cx += dx; pd.cy += dy; pd.sx += dx; pd.sy += dy;
            }
            return CallResult::handled_void();
        }
        if (m == "setFillType") {
            // CYCLE-E: recorded and honored by the rasterizer (was: ignored).
            // Accepts an int ordinal or the synthesized Path.FillType enum
            // object. Android ordinals: 0 WINDING, 1 EVEN_ODD,
            // 2 INVERSE_WINDING, 3 INVERSE_EVEN_ODD.
            int ft = enum_arg_ordinal(ctx, 0, -1);
            if (ft < 0 || ft > 3) ft = 0;
            if (ft == 2 || ft == 3)
                warn_noop(cls, "setFillType(INVERSE_*) base-rule-applied");
            pd.fill_type = ft;
            return CallResult::handled_void();
        }
        if (m == "isEmpty") {
            // CYCLE-E: honest answer (was: constant 0).
            return CallResult::handled_int(pd.contours.empty() ? 1 : 0);
        }
        if (m == "isConvex") {
            // CYCLE-E: honest geometric answer (was: constant 1).
            const bool convex = pd.contours.size() == 1 &&
                                contour_is_convex(pd.contours.front());
            return CallResult::handled_int(convex ? 1 : 0);
        }
        if (m == "set") {
            // CYCLE-E: copy another path's geometry + fill type.
            const uint32_t src_id = ctx.arg_as_object(0, 0);
            auto sit = paths_.find(src_id);
            if (sit != paths_.end() && src_id != recv) pd = sit->second;
            return CallResult::handled_void();
        }
        if (m == "addRect") {
            // addRect(l,t,r,b,dir) | addRect(RectF,dir); dir 0=CCW 1=CW.
            float l, t, r, b;
            if (ctx.args.size() >= 5) {
                l = arg_as_float(ctx, 0); t = arg_as_float(ctx, 1);
                r = arg_as_float(ctx, 2); b = arg_as_float(ctx, 3);
            } else if (!read_rectf_fields(heap_, ctx.arg_as_object(0), l, t, r, b)) {
                warn_noop(cls, "addRect(RectF-unresolved)");
                return CallResult::handled_void();
            }
            const bool ccw = ctx.arg_as_int(ctx.args.size() >= 5 ? 4 : 1, 0) != 1;
            PointList c;
            if (ccw) { c = {{l, t}, {l, b}, {r, b}, {r, t}}; }   // visually CCW (y-down)
            else     { c = {{l, t}, {r, t}, {r, b}, {l, b}}; }   // visually CW
            pd.contours.push_back(std::move(c));
            pd.open = false;
            pd.cx = pd.sx = l; pd.cy = pd.sy = t;
            return CallResult::handled_void();
        }
        if (m == "addOval") {
            // addOval(l,t,r,b,dir) | addOval(RectF,dir).
            float l, t, r, b;
            if (ctx.args.size() >= 5) {
                l = arg_as_float(ctx, 0); t = arg_as_float(ctx, 1);
                r = arg_as_float(ctx, 2); b = arg_as_float(ctx, 3);
            } else if (!read_rectf_fields(heap_, ctx.arg_as_object(0), l, t, r, b)) {
                warn_noop(cls, "addOval(RectF-unresolved)");
                return CallResult::handled_void();
            }
            PointList c;
            append_oval_contour(c, (l + r) / 2.f, (t + b) / 2.f,
                                (r - l) / 2.f, (b - t) / 2.f);
            pd.contours.push_back(std::move(c));
            pd.open = false;
            pd.cx = pd.sx = l + (r - l) / 2.f; pd.cy = pd.sy = t;
            return CallResult::handled_void();
        }
        if (m == "addCircle") {
            PointList c;
            append_oval_contour(c, arg_as_float(ctx, 0), arg_as_float(ctx, 1),
                                arg_as_float(ctx, 2), arg_as_float(ctx, 2));
            pd.contours.push_back(std::move(c));
            pd.open = false;
            return CallResult::handled_void();
        }
        if (m == "addRoundRect") {
            // addRoundRect(l,t,r,b,rx,ry[,dir]) | (RectF,rx,ry[,dir]).
            float l, t, r, b;
            size_t base = 0;
            if (ctx.args.size() >= 6 && ctx.args[0].kind != CallContext::Arg::Kind::OBJECT) {
                l = arg_as_float(ctx, 0); t = arg_as_float(ctx, 1);
                r = arg_as_float(ctx, 2); b = arg_as_float(ctx, 3);
                base = 4;
            } else if (read_rectf_fields(heap_, ctx.arg_as_object(0), l, t, r, b)) {
                base = 1;   // rx/ry start after the RectF argument
            } else {
                warn_noop(cls, "addRoundRect(RectF-unresolved)");
                return CallResult::handled_void();
            }
            const float rx = arg_as_float(ctx, base, 0.f);
            const float ry = arg_as_float(ctx, base + 1, rx);
            const bool ccw = ctx.arg_as_int(base + 2, 0) != 1;
            PointList c;
            append_roundrect_contour(c, l, t, r, b, rx, ry, ccw);
            pd.contours.push_back(std::move(c));
            pd.open = false;
            return CallResult::handled_void();
        }
        if (m == "addArc" || m == "arcTo") {
            // addArc(oval, start, sweep) — new open contour.
            // arcTo(oval, start, sweep, forceMoveTo) — appends/continues.
            float l, t, r, b;
            size_t rect_args = 0;      // oval arg count (4 floats | RectF=1)
            bool force_move = true;
            if (m == "addArc") rect_args = (ctx.args.size() >= 7) ? 4 : 1;
            else               rect_args = (ctx.args.size() >= 8) ? 4 : 1;
            const size_t ai = rect_args;   // start/sweep start index
            if (rect_args == 4) {
                l = arg_as_float(ctx, 0); t = arg_as_float(ctx, 1);
                r = arg_as_float(ctx, 2); b = arg_as_float(ctx, 3);
            } else if (!read_rectf_fields(heap_, ctx.arg_as_object(0), l, t, r, b)) {
                warn_noop(cls, m + "(RectF-unresolved)");
                return CallResult::handled_void();
            }
            if (m == "arcTo") force_move = ctx.arg_as_bool(rect_args + 3, true);
            const float start = arg_as_float(ctx, ai, 0.f);
            const float sweep = arg_as_float(ctx, ai + 1, 0.f);
            const float cx = (l + r) / 2.f, cy = (t + b) / 2.f;
            const float rx = (r - l) / 2.f, ry = (b - t) / 2.f;
            const auto ep = arc_start_point(cx, cy, rx, ry, start + sweep);
            if (!force_move && pd.open && !pd.contours.empty()) {
                const auto sp = arc_start_point(cx, cy, rx, ry, start);
                pd.contours.back().push_back(sp);       // lineTo the arc start
                append_arc_points(pd.contours.back(), cx, cy, rx, ry, start, sweep);
                pd.cx = ep.first; pd.cy = ep.second;
            } else {
                PointList c;
                c.push_back(arc_start_point(cx, cy, rx, ry, start));
                append_arc_points(c, cx, cy, rx, ry, start, sweep);
                pd.contours.push_back(std::move(c));
                pd.open = true;
                pd.cx = pd.sx = ep.first;
                pd.cy = pd.sy = ep.second;
            }
            return CallResult::handled_void();
        }
        if (m == "addPath") {
            // addPath(src) | addPath(src, dx, dy) — append contours.
            const uint32_t src_id = ctx.arg_as_object(0, 0);
            auto sit = paths_.find(src_id);
            if (sit != paths_.end() && src_id != recv) {
                const float dx = ctx.args.size() >= 3 ? arg_as_float(ctx, 1, 0.f) : 0.f;
                const float dy = ctx.args.size() >= 3 ? arg_as_float(ctx, 2, 0.f) : 0.f;
                for (const auto& c : sit->second.contours) {
                    PointList copy = c;
                    if (dx != 0.f || dy != 0.f)
                        for (auto& p : copy) { p.first += dx; p.second += dy; }
                    pd.contours.push_back(std::move(copy));
                }
            }
            return CallResult::handled_void();
        }
        // ── S88 F-NEW-180: real transform + computeBounds ────────────────
        // AOSP Path.java: transform(Matrix) maps THIS path's geometry;
        // transform(Matrix, Path dst) leaves this path untouched and writes
        // the mapped copy into dst. computeBounds(RectF, boolean) fills the
        // rect with the path's bounding box (the boolean is "prefer speed
        // over accuracy" — irrelevant for the deterministic rasterizer).
        if (m == "transform") {
            const uint32_t mid = ctx.arg_as_object(0, 0);
            Affine2D c;
            bool ok = false;
            float v = 0.f;
            auto try_read = [&](const char* name, float& out) {
                return heap_ && heap_->get_object_float_field(mid, name, out);
            };
            if (mid != 0 && try_read("m0", c.a) && try_read("m1", c.c) &&
                try_read("m2", c.e) && try_read("m3", c.b) &&
                try_read("m4", c.d) && try_read("m5", c.f)) {
                ok = true;
            }
            if (!ok) {
                warn_noop(cls, "transform(Matrix-unresolved)");
                return CallResult::handled_void();
            }
            PathData* target = &pd;
            uint32_t dst_id = 0;
            if (ctx.args.size() >= 2) {
                dst_id = ctx.arg_as_object(1, 0);
                if (dst_id != 0 && dst_id != recv)
                    target = &paths_[dst_id];
            }
            PathData mapped = pd;   // map every recorded point
            for (auto& cont : mapped.contours)
                for (auto& p : cont) {
                    float px, py;
                    c.map(p.first, p.second, px, py);
                    p = {px, py};
                }
            c.map(mapped.cx, mapped.cy, mapped.cx, mapped.cy);
            c.map(mapped.sx, mapped.sy, mapped.sx, mapped.sy);
            if (dst_id != 0) mapped.open = pd.open;
            *target = std::move(mapped);
            return CallResult::handled_void();
        }
        if (m == "computeBounds") {
            // computeBounds(RectF bounds, boolean unused) — fill the RectF
            // heap fields with the recorded contour bounding box.
            const uint32_t rid = ctx.arg_as_object(0, 0);
            float l = 0.f, t = 0.f, r = 0.f, b = 0.f;
            bool first = true;
            for (const auto& cont : pd.contours)
                for (const auto& p : cont) {
                    if (first) { l = r = p.first; t = b = p.second; first = false; }
                    else {
                        l = l < p.first ? l : p.first;  r = r > p.first ? r : p.first;
                        t = t < p.second ? t : p.second; b = b > p.second ? b : p.second;
                    }
                }
            if (heap_ && rid != 0) {
                heap_->set_object_float_field(rid, "left", l);
                heap_->set_object_float_field(rid, "top", t);
                heap_->set_object_float_field(rid, "right", r);
                heap_->set_object_float_field(rid, "bottom", b);
            }
            return CallResult::handled_void();
        }
        return CallResult::not_handled();
    }

    // ── Canvas ─────────────────────────────────────────────────────────
    // F-NEW-345 (AOSP graphics/Canvas.java law): `new Canvas(bitmap)` /
    // setBitmap bind the canvas to a BITMAP target with its OWN matrix/clip
    // state; every op rasterizes eagerly INTO that bitmap (BitmapStore).
    // Previously such ops were silently dropped whenever the canvas was used
    // outside the view-draw capture window (capturing_ == false) — in-memory
    // bitmaps stayed transparent (W4 ladder: drawBitmap RECORDED but 0
    // app-owned pixels) — and polluted the VIEW op list when used inside it.
    if (cls.find("graphics/Canvas;") != std::string::npos ||
        cls.find("graphics/RecordingCanvas;") != std::string::npos) {
        const uint32_t recv = ctx.receiver_id;
        if (m == "<init>" || m == "setBitmap") {
            // F-NEW-351: resolve the bind arg through the wrapper-unwrap law
            // (compose ImageBitmap/AndroidImageBitmap wrappers carry the
            // Bitmap in a field; an unresolved bind left the cache canvas
            // recording into the WRONG stream).
            const uint32_t bmp = resolve_bitmap_arg(heap_, ctx.arg_as_object(0, 0));
            if (bmp != 0) {
                bind_bitmap_canvas(recv, bmp);
                return CallResult::handled_void();
            }
            // Unbound canvas()/setBitmap(null): preserve the historical
            // behavior (fall through / not_handled).
            if (m == "setBitmap") return CallResult::handled_void();
        } else {
            const auto bt = bitmap_target_.find(recv);
            if (bt != bitmap_target_.end()) {
                if (m == "getWidth" || m == "getHeight") {
                    const StoredBitmap* sb = BitmapStore::instance().get(bt->second);
                    return CallResult::handled_int(
                        sb ? (m == "getWidth" ? sb->width : sb->height) : 0);
                }
                return dispatch_bitmap_op(ctx, bt->first, bt->second);
            }
        }
        // Unbound canvas object → fall through to the view-recording path.
    }
    if (!capturing_) return CallResult::not_handled();  // outside draw dispatch

    const uint32_t recv = ctx.receiver_id;
    if (m == "drawColor" || m == "drawARGB" || m == "drawRGB") {
        DrawOp op; op.kind = DrawOp::Kind::DRAW_COLOR; op.x = 0.f;  // full view
        if (m == "drawColor") op.color = (uint32_t)ctx.arg_as_int(0, 0xFFFFFFFF);
        else if (m == "drawARGB") {
            op.color = ((uint32_t)ctx.arg_as_int(0, 255) << 24) |
                       ((uint32_t)ctx.arg_as_int(1, 0) << 16) |
                       ((uint32_t)ctx.arg_as_int(2, 0) << 8) |
                       (uint32_t)ctx.arg_as_int(3, 0);
        } else {
            op.color = 0xFF000000u |
                       ((uint32_t)ctx.arg_as_int(0, 0) << 16) |
                       ((uint32_t)ctx.arg_as_int(1, 0) << 8) |
                       (uint32_t)ctx.arg_as_int(2, 0);
        }
        stamp_clip(op);
        push_op(std::move(op));
        return CallResult::handled_void();
    }
    if (m == "drawRect") {
        // CONT-48 (F-NEW-314 decode): env-gated caller diagnostic — which DEX
        // site drives the black 24dp-icon-bounding RECT (EXP-055/S24/F040
        // diagnostic convention; evidence-only, no behavior change).
        {
            static const bool rect_caller_diag = [] {
                const char* p = std::getenv("MINIANDROID_DRAW_CALLER_TRACE");
                return p && *p;
            }();
            if (rect_caller_diag)
                std::cerr << "[DRAW-CALLER] drawRect caller=" << ctx.caller
                          << std::endl;
        }
        DrawOp op; op.kind = DrawOp::Kind::DRAW_RECT;
        // ── S86 §F-NEW-169: RectF/Rect-object overloads ──────────────────
        // AOSP Canvas.drawRect has two entry points:
        //   drawRect(float l, float t, float r, float b, Paint)
        //   drawRect(RectF r, Paint) / drawRect(Rect r, Paint)
        // Ground truth: dozingcat Dodge FieldView.drawField calls
        //   c.drawRect(bounds, blackPaint)           (RectF field)
        //   c.drawRect(new RectF(0,0,w,goal), zone)  (fresh RectF)
        // With only the float overload modeled, the object form recorded
        // (0,0,0,0) — the game field painted nothing (white surface).
        // RectF/Rect heap fields: left/top/right/bottom (AOSP AndroidRect).
        if (!ctx.args.empty() &&
            ctx.args[0].kind == CallContext::Arg::Kind::OBJECT &&
            heap_) {
            auto rf = [&](const char* f, uint32_t obj) -> float {
                float v = 0.f; heap_->get_object_float_field(obj, f, v);
                return v;
            };
            const uint32_t robj = ctx.args[0].object_id;
            float l = rf("left", robj), t = rf("top", robj);
            float r = rf("right", robj), b = rf("bottom", robj);
            // Paint is the 2nd arg in the object overload.
            uint32_t paint_id = ctx.arg_as_object(1);
            op.color = paint_color(paint_id);
            op.blend_mode = paint_blend_mode(paint_id);   // F-NEW-351
            op.stroke = paint_style_.count(paint_id) && paint_style_[paint_id] >= 1;
            auto sw0 = paint_stroke_w_.find(paint_id);
            op.stroke_w = sw0 != paint_stroke_w_.end() ? sw0->second : 1.f;
            // ── F-897 probe (bounds receipt, env-gated
            // MINIANDROID_F897_DIAG): the exact RectF field values the
            // app fed the draw — the #408 brick-field chain ends here
            // (degenerate bounds = invisible bricks).
            {
                static thread_local const bool f897b =
                    std::getenv("MINIANDROID_F897_DIAG") != nullptr;
                if (f897b) {
                    static thread_local uint64_t f897b_n = 0;
                    if (f897b_n++ < 60)
                        std::cerr << "[F897-DRAWRECT] rectf=o" << robj
                                  << " l=" << l << " t=" << t
                                  << " r=" << r << " b=" << b
                                  << " caller=" << ctx.caller << std::endl;
                }
            }
            op.x = l; op.w = r; op.y = t; op.h = b;
            stamp_clip(op);
            push_op(std::move(op));
            return CallResult::handled_void();
        }
        // (l,t,r,b,paint) — floats
        float l = arg_as_float(ctx, 0), t = arg_as_float(ctx, 1);
        float r = arg_as_float(ctx, 2), b = arg_as_float(ctx, 3);
        uint32_t paint_id = ctx.arg_as_object(4);
        op.color = paint_color(paint_id);
        op.blend_mode = paint_blend_mode(paint_id);   // F-NEW-351
        {
            static thread_local uint64_t drm_n = 0;
            if (op.blend_mode >= 0 && drm_n++ < 8)
                std::cerr << "[F351-DRECT] blend=" << op.blend_mode
                          << " paint=" << paint_id
                          << " caller=" << ctx.caller << std::endl;
        }
        op.stroke = paint_style_.count(paint_id) && paint_style_[paint_id] >= 1;  // 1=STROKE, 2=FILL_AND_STROKE (CYCLE-E)
        auto sw = paint_stroke_w_.find(paint_id);
        op.stroke_w = sw != paint_stroke_w_.end() ? sw->second : 1.f;
        // NOTE: drawRect stores ABSOLUTE edges in x,y,w,h (existing replay
        // convention). S68: the matrix bakes all four corners — under a
        // translate this is byte-identical to the old tx_/ty_ adds; under
        // scale the corners normalize; under rotate/skew the rect becomes a
        // quad polygon drawn through the DRAW_PATH scanline rasterizer.
        if (mat_.is_translate_only()) {
            op.x = l + mat_.e; op.w = r + mat_.e;
            op.y = t + mat_.f; op.h = b + mat_.f;
        } else if (mat_.b == 0.f && mat_.c == 0.f) {
            // Axis-aligned scale/translate: normalized corner box.
            const float x1 = mat_.a * l + mat_.e, x2 = mat_.a * r + mat_.e;
            const float y1 = mat_.d * t + mat_.f, y2 = mat_.d * b + mat_.f;
            op.x = std::min(x1, x2); op.w = std::max(x1, x2);
            op.y = std::min(y1, y2); op.h = std::max(y1, y2);
            op.stroke_w *= mat_.mean_scale();
        } else {
            // Rotated/skewed: quad → winding-filled polygon.
            const float cx[4] = {l, r, r, l}, cy[4] = {t, t, b, b};
            PointList quad;
            for (int i = 0; i < 4; i++) {
                float px, py; mat_.map(cx[i], cy[i], px, py);
                quad.push_back({px, py});
            }
            op = DrawOp{}; op.kind = DrawOp::Kind::DRAW_PATH;
            op.color = paint_color(paint_id);
            op.stroke = paint_style_.count(paint_id) && paint_style_[paint_id] >= 1;
            op.stroke_w = (sw != paint_stroke_w_.end() ? sw->second : 1.f) * mat_.mean_scale();
            op.fill_type = 0;
            op.contours.push_back(std::move(quad));
        }
        stamp_clip(op);
        push_op(std::move(op));
        return CallResult::handled_void();
    }
    if (m == "drawRoundRect") {
        // S67 FOUNDATION (F-123, f08_canvasops fixture): AOSP arg-index law.
        // The float overload signature is drawRoundRect(left, top, right,
        // bottom, rx, ry, Paint) — PAINT LAST (index 6). The handler
        // previously assumed (l,t,r,b,paint,rx,ry), so the paint id was
        // read from the rx float slot: every drawRoundRect rendered with
        // the default paint color (black) regardless of the app's Paint —
        // fan-out across every card/rounded-shape UI in the corpus.
        //
        // F-D (#606, source-confirmed 2026-12-24): AOSP defines TWO public
        // overloads — the 7-arg float form above AND drawRoundRect(RectF,
        // rx, ry, Paint) (4 args, the RectF OBJECT at slot 0, Paint at
        // slot 3). The handler previously read float slots only, so the
        // RectF form degenerated to (0,0,0,0) rx=0 paint=0 — nothing
        // drawn for every rounded-card UI using the RectF form. Same
        // overload-dispatch law as Path.addRoundRect (line ~1696): >=7
        // leading non-object args = float form; else read the RectF heap
        // fields (left/top/right/bottom) through read_rectf_fields.
        float l, t, r, b;
        size_t base = 0;                 // rx/ry slot base after the rect args
        uint32_t paint_id = 0;
        if (ctx.args.size() >= 7 &&
            ctx.args[0].kind != CallContext::Arg::Kind::OBJECT) {
            l = arg_as_float(ctx, 0); t = arg_as_float(ctx, 1);
            r = arg_as_float(ctx, 2); b = arg_as_float(ctx, 3);
            base = 4;                    // rx at 4, ry at 5, Paint at 6
            paint_id = ctx.arg_as_object(6);
        } else if (read_rectf_fields(heap_, ctx.arg_as_object(0), l, t, r, b)) {
            base = 1;                    // rx at 1, ry at 2, Paint at 3
            paint_id = ctx.arg_as_object(3);
        } else {
            warn_noop(cls, "drawRoundRect(RectF-unresolved)");
            return CallResult::handled_void();
        }
        DrawOp op; op.kind = DrawOp::Kind::DRAW_ROUNDRECT;
        const float rx = arg_as_float(ctx, base, 0.f);       // rx (AOSP slot)
        if (mat_.b != 0.f || mat_.c != 0.f) {
            // S68: rotated/skewed rounded rect — bake to a corner-arc polygon
            // (8 segments per corner) through the DRAW_PATH rasterizer.
            PointList c;
            append_roundrect_contour(c, l, t, r, b, rx, arg_as_float(ctx, base + 1, rx), true);
            for (auto& p : c) { float px, py; mat_.map(p.first, p.second, px, py); p = {px, py}; }
            DrawOp pop; pop.kind = DrawOp::Kind::DRAW_PATH;
            pop.color = paint_color(paint_id);
            pop.stroke = paint_style_.count(paint_id) && paint_style_[paint_id] >= 1;
            pop.stroke_w = (paint_stroke_w_.count(paint_id) ? paint_stroke_w_[paint_id] : 1.f)
                           * mat_.mean_scale();
            pop.fill_type = 0;
            pop.contours.push_back(std::move(c));
            stamp_clip(pop);
            push_op(std::move(pop));
            return CallResult::handled_void();
        }
        const float sx = mat_.a, sy = mat_.d;
        op.x = l * sx + mat_.e; op.y = t * sy + mat_.f;
        op.w = (r - l) * std::fabs(sx); op.h = (b - t) * std::fabs(sy);
        op.r = rx * mat_.mean_scale();
        op.color = paint_color(paint_id);
        op.stroke = paint_style_.count(paint_id) && paint_style_[paint_id] >= 1;
        auto sw2 = paint_stroke_w_.find(paint_id);
        op.stroke_w = sw2 != paint_stroke_w_.end() ? sw2->second : 1.f;
        stamp_clip(op);
        push_op(std::move(op));
        return CallResult::handled_void();
    }
    if (m == "drawCircle") {
        float cx0 = arg_as_float(ctx, 0), cy0 = arg_as_float(ctx, 1);
        float rad = arg_as_float(ctx, 2);
        uint32_t paint_id = ctx.arg_as_object(3);
        if (mat_.b != 0.f || mat_.c != 0.f || std::fabs(mat_.a - mat_.d) > 1e-6f) {
            // S68: circle under rotate/skew/unequal-scale → oval polygon
            // (kappa 4-cubic approximation) through the DRAW_PATH rasterizer.
            PointList c;
            append_oval_contour(c, cx0, cy0, rad, rad);
            for (auto& p : c) { float px, py; mat_.map(p.first, p.second, px, py); p = {px, py}; }
            DrawOp pop; pop.kind = DrawOp::Kind::DRAW_PATH;
            pop.color = paint_color(paint_id);
            pop.stroke = paint_style_.count(paint_id) && paint_style_[paint_id] >= 1;
            pop.stroke_w = (paint_stroke_w_.count(paint_id) ? paint_stroke_w_[paint_id] : 1.f)
                           * mat_.mean_scale();
            pop.fill_type = 0;
            pop.contours.push_back(std::move(c));
            stamp_clip(pop);
            push_op(std::move(pop));
            return CallResult::handled_void();
        }
        DrawOp op; op.kind = DrawOp::Kind::DRAW_CIRCLE;
        mat_.map(cx0, cy0, op.x, op.y);
        op.r = rad * mat_.mean_scale();
        op.color = paint_color(paint_id);
        op.stroke = paint_style_.count(paint_id) && paint_style_[paint_id] >= 1;  // 1=STROKE, 2=FILL_AND_STROKE (CYCLE-E)
        auto sw = paint_stroke_w_.find(paint_id);
        op.stroke_w = sw != paint_stroke_w_.end() ? sw->second : 1.f;
        stamp_clip(op);
        push_op(std::move(op));
        return CallResult::handled_void();
    }
    if (m == "drawLine") {
        DrawOp op; op.kind = DrawOp::Kind::DRAW_LINE;
        float x1 = arg_as_float(ctx, 0), y1 = arg_as_float(ctx, 1);
        float x2 = arg_as_float(ctx, 2), y2 = arg_as_float(ctx, 3);
        mat_.map(x1, y1, x1, y1);
        mat_.map(x2, y2, x2, y2);
        op.x = x1; op.y = y1;
        op.w = x2; op.h = y2;
        uint32_t paint_id = ctx.arg_as_object(4);
        op.color = paint_color(paint_id);
        auto sw = paint_stroke_w_.find(paint_id);
        op.stroke_w = (sw != paint_stroke_w_.end() ? sw->second : 1.f) * mat_.mean_scale();
        stamp_clip(op);
        push_op(std::move(op));
        return CallResult::handled_void();
    }
    if (m == "drawText") {
        DrawOp op; op.kind = DrawOp::Kind::DRAW_TEXT;
        op.text = ctx.arg_as_string(0);
        // S81: opt-in canvas text trace (§43 LOCATE step — app-drawn text)
        static const bool s_ctext_trace = std::getenv("MINIANDROID_TEXT_TRACE") != nullptr;
        if (s_ctext_trace) {
            float tx_ = 0.f, ty_ = 0.f;
            mat_.map(op.x, op.y, tx_, ty_);
            // CONT-77: caller attribution on the same env gate (bounded).
            static thread_local uint64_t ct_n = 0;
            if (ct_n++ < 4000)
                std::cerr << "[S81-CANVAS-TEXT] op=(" << op.x << "," << op.y
                          << ")->(" << tx_ << "," << ty_ << ") text=\""
                          << op.text.substr(0, 60) << "\" caller="
                          << ctx.caller << std::endl;
            else
                std::cerr << "[S81-CANVAS-TEXT] op=(" << op.x << "," << op.y
                          << ")->(" << tx_ << "," << ty_ << ") text=\""
                          << op.text.substr(0, 60) << "\"" << std::endl;
        }
        op.x = arg_as_float(ctx, 1);
        op.y = arg_as_float(ctx, 2);
        uint32_t paint_id = ctx.arg_as_object(ctx.args.size() >= 4 ? 3 : 0);
        op.color = paint_color(paint_id);
        // S68 §14: carry the paint text styling so replay can use the REAL
        // shaping pipeline (FreeType/HarfBuzz/FriBidi — Persian/Arabic/RTL
        // were 0-px on this path under the ASCII bitmap font).
        auto ts = paint_text_size_.find(paint_id);
        op.text_size_px = ts != paint_text_size_.end() ? ts->second : 0.f;
        if (op.text_size_px <= 0.f && heap_ && paint_id != 0) {
            // cont70 ANT-6 decode fix: the engine's F-NEW-226 law handles
            // Paint.setTextSize BEFORE the shadow layer and stores the px
            // size as the heap field __text_size_px__ — the paint map stays
            // empty, so the op fell back to the legacy bitmap font (tiny
            // text + no app face). Read the F-NEW-226 state first-class.
            float f226 = 0.f;
            if (heap_->get_object_float_field(paint_id, "__text_size_px__",
                                              f226) &&
                f226 > 0.f)
                op.text_size_px = f226;
        }
        op.text_bold = paint_fake_bold_.count(paint_id) && paint_fake_bold_[paint_id];
        // cont70 ANT-6: paint-carried app face (createFromAsset product).
        auto pfi = paint_face_idx_.find(paint_id);
        op.text_face = pfi != paint_face_idx_.end() ? pfi->second : -1;
        {
            static thread_local uint64_t ant6_dt = 0;
            if (ant6_dt++ < 12)
                std::cerr << "[ANT6-DT] paint=" << paint_id
                          << " size=" << op.text_size_px
                          << " face=" << op.text_face
                          << " caller=" << ctx.caller << std::endl;
        }
        mat_.map(op.x, op.y, op.x, op.y);
        stamp_clip(op);
        push_op(std::move(op));
        return CallResult::handled_void();
    }
    if (m == "drawPath") {
        // CONT-48 (F-NEW-316 decode): env-gated caller diagnostic — the
        // 1721 empty-PATH ops' DEX producer (EXP-055 diagnostic convention).
        {
            static const bool path_caller_diag = [] {
                const char* p = std::getenv("MINIANDROID_DRAW_CALLER_TRACE");
                return p && *p;
            }();
            if (path_caller_diag)
                std::cerr << "[DRAW-CALLER] drawPath caller=" << ctx.caller
                          << std::endl;
        }
        // FIX-5 + CYCLE-E: real path rasterization — apps that build their own
        // glyphs (stopwatch digits, clock hands) now produce real pixels.
        const uint32_t path_id = ctx.arg_as_object(0, 0);
        const uint32_t paint_id = ctx.arg_as_object(ctx.args.size() >= 2 ? 1 : 0);
        auto pit = paths_.find(path_id);
        if (pit != paths_.end() && !pit->second.contours.empty()) {
            DrawOp op; op.kind = DrawOp::Kind::DRAW_PATH;
            op.color = paint_color(paint_id);
            op.blend_mode = paint_blend_mode(paint_id);   // F-NEW-351
            op.stroke = paint_style_.count(paint_id) && paint_style_[paint_id] >= 1;  // 1=STROKE, 2=FILL_AND_STROKE (CYCLE-E)
            op.stroke_w = paint_stroke_w_.count(paint_id) ? paint_stroke_w_[paint_id] : 1.0f;
            op.contours = pit->second.contours;
            // CYCLE-E: honor the path's recorded fill rule (AOSP default is
            // WINDING; EVEN_ODD and the INVERSE_* variants map per Android).
            const int ft = pit->second.fill_type;
            op.fill_type = (ft == 1 || ft == 3) ? 1 : 0;
            // S68: bake contours with the FULL matrix (was: translate only).
            if (!mat_.is_identity()) {
                for (auto& c : op.contours)
                    for (auto& p : c) { float px, py; mat_.map(p.first, p.second, px, py); p = {px, py}; }
                op.stroke_w *= mat_.mean_scale();
            }
            stamp_clip(op);
            push_op(std::move(op));
        }
        return CallResult::handled_void();
    }
    if (m == "drawOval") {
        // CYCLE-E: REAL oval rasterization (was: silently swallowed).
        // Overloads: drawOval(l,t,r,b,paint) | drawOval(RectF,paint).
        float l, t, r, b;
        uint32_t paint_id = 0;
        bool ok = false;
        if (ctx.args.size() >= 5) {
            l = arg_as_float(ctx, 0); t = arg_as_float(ctx, 1);
            r = arg_as_float(ctx, 2); b = arg_as_float(ctx, 3);
            paint_id = ctx.arg_as_object(4);
            ok = true;
        } else if (read_rectf_fields(heap_, ctx.arg_as_object(0), l, t, r, b)) {
            paint_id = ctx.arg_as_object(1);
            ok = true;
        }
        if (ok && r > l && b > t) {
            DrawOp op; op.kind = DrawOp::Kind::DRAW_PATH;
            op.color = paint_color(paint_id);
            op.stroke = paint_style_.count(paint_id) && paint_style_[paint_id] >= 1;  // 1=STROKE, 2=FILL_AND_STROKE (CYCLE-E)
            op.stroke_w = paint_stroke_w_.count(paint_id) ? paint_stroke_w_[paint_id] : 1.0f;
            op.fill_type = 0;   // convex — fill rule irrelevant
            // 4-cubic oval approximation (Skia kappa) — real curve pixels,
            // NOT a rounded rect and NOT the bounding box.
            PointList c;
            append_oval_contour(c, (l + r) / 2.f, (t + b) / 2.f,
                                (r - l) / 2.f, (b - t) / 2.f);
            op.contours.push_back(std::move(c));
            if (!mat_.is_identity()) {
                for (auto& cc : op.contours)
                    for (auto& p : cc) { float px, py; mat_.map(p.first, p.second, px, py); p = {px, py}; }
                op.stroke_w *= mat_.mean_scale();
            }
            stamp_clip(op);
            push_op(std::move(op));
        } else if (!ok) {
            // Degenerate rects legitimately draw nothing (AOSP); unresolved
            // ARGUMENTS are a compat problem worth reporting.
            warn_noop(cls, "drawOval(unresolved-args)");
        }
        return CallResult::handled_void();
    }
    if (m == "drawArc") {
        // CYCLE-E: REAL arc rasterization (was: silently swallowed).
        // Overloads: drawArc(l,t,r,b,start,sweep,useCenter,paint) — 8 args;
        //            drawArc(RectF,start,sweep,useCenter,paint) — 5 args.
        float l, t, r, b, start, sweep;
        bool use_center;
        uint32_t paint_id = 0;
        bool ok = false;
        if (ctx.args.size() >= 8) {
            l = arg_as_float(ctx, 0); t = arg_as_float(ctx, 1);
            r = arg_as_float(ctx, 2); b = arg_as_float(ctx, 3);
            start = arg_as_float(ctx, 4);
            sweep = arg_as_float(ctx, 5);
            use_center = ctx.arg_as_bool(6, false);
            paint_id = ctx.arg_as_object(7);
            ok = true;
        } else if (ctx.args.size() >= 5 &&
                   ctx.args[0].kind == CallContext::Arg::Kind::OBJECT) {
            if (read_rectf_fields(heap_, ctx.arg_as_object(0), l, t, r, b)) {
                start = arg_as_float(ctx, 1);
                sweep = arg_as_float(ctx, 2);
                use_center = ctx.arg_as_bool(3, false);
                paint_id = ctx.arg_as_object(4);
                ok = true;
            }
        }
        if (ok && r > l && b > t) {
            if (sweep == 0.f) return CallResult::handled_void();  // AOSP: nothing
            const float cx = (l + r) / 2.f, cy = (t + b) / 2.f;
            const float rx = (r - l) / 2.f, ry = (b - t) / 2.f;
            const bool full = sweep >= 360.f || sweep <= -360.f;
            DrawOp op; op.kind = DrawOp::Kind::DRAW_PATH;
            op.color = paint_color(paint_id);
            op.stroke = paint_style_.count(paint_id) && paint_style_[paint_id] >= 1;  // 1=STROKE, 2=FILL_AND_STROKE (CYCLE-E)
            op.stroke_w = paint_stroke_w_.count(paint_id) ? paint_stroke_w_[paint_id] : 1.0f;
            op.fill_type = 0;
            PointList c;
            if (full) {
                append_oval_contour(c, cx, cy, rx, ry);
            } else {
                c.push_back(arc_start_point(cx, cy, rx, ry, start));
                append_arc_points(c, cx, cy, rx, ry, start, sweep);
                if (use_center) {
                    // Pie wedge: arc + two radii (close via wrap-around edge).
                    c.push_back({cx, cy});
                    c.push_back(c.front());
                } else if (!op.stroke) {
                    // Chord close for filled arcs.
                    c.push_back(c.front());
                }
                // stroke open arc: polyline only — handled by the stroke walk
            }
            op.contours.push_back(std::move(c));
            if (!mat_.is_identity()) {
                for (auto& cc : op.contours)
                    for (auto& p : cc) { float px, py; mat_.map(p.first, p.second, px, py); p = {px, py}; }
                op.stroke_w *= mat_.mean_scale();
            }
            stamp_clip(op);
            push_op(std::move(op));
        } else if (!ok) {
            warn_noop(cls, "drawArc(unresolved-args)");
        }
        return CallResult::handled_void();
    }
    if (m == "drawPaint") {
        DrawOp op; op.kind = DrawOp::Kind::DRAW_PAINT;
        op.color = paint_color(ctx.arg_as_object(0));
        stamp_clip(op);
        push_op(std::move(op));
        return CallResult::handled_void();
    }
    if (m == "translate") {
        // AOSP Canvas.translate — pre-concatenates onto the current matrix.
        mat_.pre_translate(arg_as_float(ctx, 0, 0.f), arg_as_float(ctx, 1, 0.f));
        return CallResult::handled_void();
    }
    if (m == "scale") {
        // S68 §12 (was accepted_not_reproduced NO-OP — S67 pixel-proven):
        // scale(sx,sy[,px,py]) pre-concatenates; pivot variants translate
        // around first (AOSP Canvas.scale(sx,sy,pivotX,pivotY) law).
        const float sx = arg_as_float(ctx, 0, 1.f), sy = arg_as_float(ctx, 1, sx);
        if (ctx.args.size() >= 4) {
            const float px = arg_as_float(ctx, 2, 0.f), py = arg_as_float(ctx, 3, 0.f);
            mat_.pre_translate(px, py);
            mat_.pre_scale(sx, sy);
            mat_.pre_translate(-px, -py);
        } else {
            mat_.pre_scale(sx, sy);
        }
        return CallResult::handled_void();
    }
    if (m == "rotate") {
        // S68 §12: rotate(degrees[,px,py]) — positive = clockwise in y-down
        // space (Skia law); pivot variants rotate around (px, py).
        const float deg = arg_as_float(ctx, 0, 0.f);
        if (ctx.args.size() >= 3) {
            const float px = arg_as_float(ctx, 1, 0.f), py = arg_as_float(ctx, 2, 0.f);
            mat_.pre_translate(px, py);
            mat_.pre_rotate(deg);
            mat_.pre_translate(-px, -py);
        } else {
            mat_.pre_rotate(deg);
        }
        return CallResult::handled_void();
    }
    if (m == "skew") {
        mat_.pre_skew(arg_as_float(ctx, 0, 0.f), arg_as_float(ctx, 1, 0.f));
        return CallResult::handled_void();
    }
    if (m == "concat") {
        // S83-GFX-BASE: android.graphics.Matrix values live in heap fields
        // m0..m8 (MatrixShadow writes the AOSP layout). AOSP Matrix.java:
        //   MSCALE_X=0, MSKEW_X=1, MTRANS_X=2, MSKEW_Y=3, MSCALE_Y=4,
        //   MTRANS_Y=5, MPERSP_0..2=6..8 — x' = m0*x + m1*y + m2,
        //   y' = m3*x + m4*y + m5. (The pre-S83 read used the transposed
        //   layout; no Matrix producer existed so no fixture pinned it.)
        const uint32_t mid = ctx.arg_as_object(0, 0);
        Affine2D c;
        bool ok = false;
        float v = 0.f;
        auto try_read = [&](const char* name, float& out) {
            return heap_ && heap_->get_object_float_field(mid, name, out);
        };
        if (mid != 0 && try_read("m0", c.a) && try_read("m1", c.c) &&
            try_read("m2", c.e) && try_read("m3", c.b) &&
            try_read("m4", c.d) && try_read("m5", c.f)) {
            ok = true;   // affine rows of the 3x3 (perspective row ignored)
        }
        if (ok) {
            mat_.pre_concat(c);
            return CallResult::handled_void();
        }
        warn_noop(cls, "concat(Matrix-unresolved)");
        return CallResult::handled_void();
    }
    if (m == "save") {
        // AOSP: save() snapshots BOTH matrix and clip; flags accepted.
        SavedState st;
        st.mat = mat_; st.clip = clip_;
        st.path_clip = clip_path_active_; st.path_fill = clip_path_fill_;
        st.path = clip_path_;
        save_stack_.push_back(std::move(st));
        return CallResult::handled_int((int)save_stack_.size() + 1);  // AOSP saveCount starts at 1
    }
    if (m == "restore") {
        if (!save_stack_.empty()) {
            SavedState st = save_stack_.back();
            save_stack_.pop_back();
            mat_ = st.mat;
            clip_ = st.clip;
            clip_path_active_ = st.path_clip;
            clip_path_fill_ = st.path_fill;
            clip_path_ = st.path;
            if (st.is_layer) {
                // S83: close the layer this state opened (AOSP: restore pops
                // the offscreen layer back onto its parent target).
                DrawOp e; e.kind = DrawOp::Kind::END_LAYER;
                push_op(std::move(e));
            }
        }
        return CallResult::handled_void();
    }
    if (m == "restoreToCount") {
        // AOSP: restore to the state save() returned n → keep first n-1
        // entries of the save stack (saveCount baseline 1). S83: every popped
        // layer state closes its layer, in pop order (innermost first).
        const int n = ctx.arg_as_int(0, 1);
        if (n >= 1) {
            while ((int)save_stack_.size() >= n) {
                SavedState st = save_stack_.back();
                save_stack_.pop_back();
                mat_ = st.mat; clip_ = st.clip;
                clip_path_active_ = st.path_clip;
                clip_path_fill_ = st.path_fill;
                clip_path_ = st.path;
                if (st.is_layer) {
                    DrawOp e; e.kind = DrawOp::Kind::END_LAYER;
                    push_op(std::move(e));
                }
            }
        } else {
            // AOSP restoreToCount(0) = pop everything incl. the base state.
            while (!save_stack_.empty()) {
                SavedState st = save_stack_.back();
                save_stack_.pop_back();
                if (st.is_layer) {
                    DrawOp e; e.kind = DrawOp::Kind::END_LAYER;
                    push_op(std::move(e));
                }
            }
            mat_ = Affine2D{}; clip_ = ClipRect{};
            clip_path_active_ = false; clip_path_.clear();
        }
        return CallResult::handled_void();
    }
    if (m == "saveLayer" || m == "saveLayerAlpha") {
        // S83-GFX-BASE (was DEFERRED-BY-CONTRACT): REAL layer isolation.
        // AOSP law: saveLayer(bounds) allocates an offscreen layer, the
        // current clip INTERSECTS with the bounds, and restore() composites
        // the layer onto the parent target with the layer alpha (paint or
        // explicit saveLayerAlpha int).
        // Overloads:
        //   saveLayer(l,t,r,b,paint) | (bounds RectF, paint)
        //   saveLayer(l,t,r,b,paint,flags) | (bounds, paint, flags)
        //   saveLayerAlpha(bounds, alpha) | (l,t,r,b, alpha)
        float l = 0, t = 0, r = 0, b = 0;
        bool have_bounds = false;
        int alpha = 255;
        if (m == "saveLayerAlpha") {
            alpha = ctx.arg_as_int(ctx.args.size() - 1, 255);
            if (ctx.args.size() >= 5) {
                l = arg_as_float(ctx, 0); t = arg_as_float(ctx, 1);
                r = arg_as_float(ctx, 2); b = arg_as_float(ctx, 3);
                have_bounds = true;
            } else if (read_rectf_fields(heap_, ctx.arg_as_object(0), l, t, r, b)) {
                have_bounds = true;
            }
        } else {
            const uint32_t paint_id =
                (ctx.args.size() >= 2 &&
                 ctx.args[0].kind == CallContext::Arg::Kind::OBJECT)
                    ? ctx.arg_as_object(1, 0)   // (bounds, paint[, flags])
                    : ctx.arg_as_object(ctx.args.size() - 1, 0);  // (l,t,r,b,paint)
            alpha = (paint_color(paint_id) >> 24) & 0xFF;
            if (ctx.args[0].kind == CallContext::Arg::Kind::OBJECT) {
                read_rectf_fields(heap_, ctx.arg_as_object(0), l, t, r, b);
                have_bounds = true;
            } else if (ctx.args.size() >= 4) {
                l = arg_as_float(ctx, 0); t = arg_as_float(ctx, 1);
                r = arg_as_float(ctx, 2); b = arg_as_float(ctx, 3);
                have_bounds = true;
            }
        }
        // No bounds = whole current clip region (AOSP: bounds=null → clip).
        if (!have_bounds || r <= l || b <= t) {
            if (clip_.active) {
                l = clip_.l; t = clip_.t; r = clip_.r; b = clip_.b;
            } else {
                l = 0; t = 0; r = (float)canvas_w_; b = (float)canvas_h_;
            }
            have_bounds = true;
        }
        // Bake the bounds through the CURRENT matrix (op space, same law as
        // rects) and record the SAVE_LAYER op with the alpha.
        const float cx[4] = {l, r, l, r}, cy[4] = {t, t, b, b};
        float bl = 1e30f, bt = 1e30f, br = -1e30f, bb = -1e30f;
        for (int i = 0; i < 4; i++) {
            float px, py; mat_.map(cx[i], cy[i], px, py);
            bl = std::min(bl, px); br = std::max(br, px);
            bt = std::min(bt, py); bb = std::max(bb, py);
        }
        DrawOp op; op.kind = DrawOp::Kind::SAVE_LAYER;
        op.x = bl; op.y = bt; op.w = br - bl; op.h = bb - bt;
        op.color = ((uint32_t)alpha & 0xFF) << 24;
        stamp_clip(op);
        push_op(std::move(op));
        // S83 ORDER LAW (SkCanvas::saveLayer): the pushed save state holds
        // the OUTER clip (what restore() returns to); the bounds
        // intersection applies only WHILE the layer is active. Intersecting
        // before the push made restore() return the layer-intersected clip
        // and clipped every post-restore op to the layer box (l5b pixel
        // evidence: green rect + all later ops invisible).
        SavedState st;
        st.mat = mat_; st.clip = clip_;
        st.path_clip = clip_path_active_; st.path_fill = clip_path_fill_;
        st.path = clip_path_;
        st.is_layer = true;
        save_stack_.push_back(std::move(st));
        // The clip intersects with the layer bounds (AOSP SkCanvas law).
        if (!clip_.active) {
            clip_ = {bl, bt, br, bb, true};
        } else {
            clip_ = {std::max(clip_.l, bl), std::max(clip_.t, bt),
                     std::min(clip_.r, br), std::min(clip_.b, bb), true};
        }
        return CallResult::handled_int((int)save_stack_.size() + 1);
    }
    if (m == "getSaveCount") {
        return CallResult::handled_int((int)save_stack_.size() + 1);
    }
    if (m == "drawRenderNode") {
        // AOSP compositing: replay a recorded RenderNode's display list into
        // this canvas, offset by the node's position (transformed through
        // the current matrix — S68: map() covers translate + scale/rotate).
        const uint32_t node_id = ctx.arg_as_object(0, 0);
        auto it = render_nodes_.find(node_id);
        if (it != render_nodes_.end()) {
            float ox = node_pos_l_.count(node_id) ? node_pos_l_[node_id] : 0.f;
            float oy = node_pos_t_.count(node_id) ? node_pos_t_[node_id] : 0.f;
            mat_.map(ox, oy, ox, oy);
            // Node-local translate is the only recorded matrix inside a
            // node (RecordingCanvas starts fresh) — the outer affine folds
            // into the offset for translate-only inner state, which is what
            // Compose child positioning produces.
            for (const DrawOp& op : it->second) {
                DrawOp c = op;
                stamp_clip(c);
                c.x += ox; c.y += oy;
                if (c.kind == DrawOp::Kind::DRAW_RECT || c.kind == DrawOp::Kind::DRAW_LINE)
                    { c.w += ox; c.h += oy; }
                push_op(std::move(c));
            }
        }
        return CallResult::handled_void();
    }
    if (m == "clipRect" || m == "clipPath") {
        if (m == "clipPath") {
            // S83-GFX-BASE (was DEFERRED-BY-CONTRACT): path clip via
            // scanline-span masks. The path's contours are snapshotted in
            // op space; stamp_clip bakes them to device space per op and
            // replay rasterizes spans (fill rule honored). RegionOp variants
            // beyond INTERSECT (DIFFERENCE/REPLACE/...) are rare; the
            // default-intersect law applies (reported when present).
            const uint32_t pid = ctx.arg_as_object(0, 0);
            auto pit = paths_.find(pid);
            if (pit != paths_.end() && !pit->second.contours.empty()) {
                clip_path_ = pit->second.contours;
                clip_path_fill_ = pit->second.fill_type == 1 ? 1 : 0;
                clip_path_active_ = true;
                return CallResult::handled_bool(true);
            }
            warn_noop(cls, "clipPath(path-unresolved)");
            return CallResult::handled_bool(false);
        }
        // clipRect(l,t,r,b[,op]) | clipRect(l,t,w,h[,op]) | clipRect(RectF[,op])
        float l, t, r, b;
        if (ctx.args.size() >= 4 &&
            ctx.args[0].kind != CallContext::Arg::Kind::OBJECT) {
            l = arg_as_float(ctx, 0); t = arg_as_float(ctx, 1);
            const float a2 = arg_as_float(ctx, 2), a3 = arg_as_float(ctx, 3);
            // AOSP overload disambiguation: (l,t,r,b) or (l,t,w,h). The
            // width/height variant passes right/bottom == l+w / t+h.
            const int op_idx = ctx.args.size() >= 5 ? 4 : -1;
            (void)op_idx;
            r = l + a2;   // resolve via heuristic below
            b = t + a3;
            // Heuristic law: a2>a3 or a2==a3 both plausible... AOSP apps use
            // the (l,t,r,b) form overwhelmingly; we follow the ABSOLUTE form
            // when a2 > l and a3 > t (edges ahead of origin), else the W/H form.
            if (a2 > l && a3 > t) { r = a2; b = a3; }
        } else if (!read_rectf_fields(heap_, ctx.arg_as_object(0), l, t, r, b)) {
            warn_noop(cls, "clipRect(RectF-unresolved)");
            return CallResult::handled_bool(false);
        }
        // Bake with the CURRENT matrix into op space (same space as draws).
        float cl, ct, cr, cb;
        if (mat_.is_translate_only()) {
            cl = l + mat_.e; ct = t + mat_.f;
            cr = r + mat_.e; cb = b + mat_.f;
        } else {
            const float cx[4] = {l, r, l, r}, cy[4] = {t, t, b, b};
            cl = ct = 1e30f; cr = cb = -1e30f;
            for (int i = 0; i < 4; i++) {
                float px, py; mat_.map(cx[i], cy[i], px, py);
                cl = std::min(cl, px); cr = std::max(cr, px);
                ct = std::min(ct, py); cb = std::max(cb, py);
            }
        }
        if (!clip_.active) {
            clip_ = {cl, ct, cr, cb, true};
        } else {
            // AOSP RegionOp.INTERSECT default law.
            clip_ = {std::max(clip_.l, cl), std::max(clip_.t, ct),
                     std::min(clip_.r, cr), std::min(clip_.b, cb), true};
        }
        return CallResult::handled_bool(clip_.r > clip_.l && clip_.b > clip_.t);
    }
    if (m == "quickReject") {
        // F-NEW-420 (CONT-101 T7): AOSP Canvas.quickReject — true when the
        // rect does NOT intersect the CURRENT CLIP (empty clip ⇒ everything
        // is rejected). ROOT CAUSE (c99cv PRE probe): unimplemented →
        // answered false unconditionally even under an EMPTY clipRect —
        // app culling logic (onDraw guards, RenderNode rejections) drew
        // what AOSP would have skipped. Same op-space baking as clipRect.
        // Boundary (honest): with NO clip active the device rect is not
        // tracked in op space, so only degenerate rects reject.
        float l = 0, t = 0, r = 0, b = 0;
        bool have = false;
        if (ctx.args.size() >= 4) {
            l = arg_as_float(ctx, 0, 0.f);
            t = arg_as_float(ctx, 1, 0.f);
            r = arg_as_float(ctx, 2, 0.f);
            b = arg_as_float(ctx, 3, 0.f);
            have = true;
        } else if (!ctx.args.empty() &&
                   read_rectf_fields(heap_, ctx.arg_as_object(0), l, t, r, b)) {
            have = true;
        }
        if (!have) {
            warn_noop(cls, "quickReject(unresolved)");
            return CallResult::handled_bool(false);
        }
        // Bake with the CURRENT matrix into op space (same as clipRect).
        float ql, qt, qr, qb;
        if (mat_.is_translate_only()) {
            ql = l + mat_.e; qt = t + mat_.f;
            qr = r + mat_.e; qb = b + mat_.f;
        } else {
            const float cx[4] = {l, r, l, r}, cy[4] = {t, t, b, b};
            ql = qt = 1e30f; qr = qb = -1e30f;
            for (int i = 0; i < 4; i++) {
                float px, py; mat_.map(cx[i], cy[i], px, py);
                ql = std::min(ql, px); qr = std::max(qr, px);
                qt = std::min(qt, py); qb = std::max(qb, py);
            }
        }
        if (!clip_.active) {
            bool degenerate = !(qr > ql && qb > qt);
            return CallResult::handled_bool(degenerate);
        }
        float il = std::max(ql, clip_.l), it = std::max(qt, clip_.t);
        float ir = std::min(qr, clip_.r), ib = std::min(qb, clip_.b);
        bool rej = !(ir > il && ib > it);
        return CallResult::handled_bool(rej);
    }
    if (m == "getClipBounds") {
        // CONT-37 diag: bounded visibility for the F-NEW-298 law.
        {
            static thread_local uint64_t gcb_n = 0;
            if (gcb_n++ < 40)
                std::cerr << "[F298-GCB] clip_active=" << (clip_.active ? 1 : 0)
                          << " clip=" << clip_.l << "," << clip_.t << ","
                          << clip_.r << "," << clip_.b
                          << " canvas=" << canvas_w_ << "x" << canvas_h_
                          << std::endl;
        }
        // ────────────────────────────────────────────────────────────────
        // F-NEW-298 (CONT-37): AOSP Canvas.getClipBounds — the bounds of
        // the CURRENT clip in device coordinates; true when non-empty.
        // UPSTREAM: frameworks/base/graphics/java/android/graphics/Canvas.java
        //   getClipBounds(Rect bounds): "Returns the bounds of the current
        //   clip (in device coordinates)... returns true if non-empty".
        //   nGetClipBounds fills the Rect with the clip; the INITIAL clip
        //   is the whole device surface — never empty.
        // Live face (composeStopwatch, CONT-37 trace): the Compose
        // paragraph paint funnel (R8: Lg6.d — decoded from AOSP
        // AndroidParagraph.paint → layout.paint(nativeCanvas) →
        // Layout.draw) gates the ENTIRE Layout.draw on
        // getClipBounds(Rect): `if (!canvas.getClipBounds(r)) return;`.
        // The engine had NO getClipBounds handling → the unhandled-bridge
        // typed-default answered false → every paragraph paint silently
        // aborted BEFORE Layout.draw (the F-NEW-297 text law never even
        // reached) — text invisible with zero exceptions.
        // FIX (generic, no app knowledge): answer the tracked clip when
        // active (empty → false per AOSP), else the device bounds
        // (canvas_w_/canvas_h_ — the initial full-surface clip).
        // ────────────────────────────────────────────────────────────────
        if (clip_.active) {
            const bool nonempty = clip_.r > clip_.l && clip_.b > clip_.t;
            if (ctx.args.size() >= 1) {
                const uint32_t rid = ctx.arg_as_object(0, 0);
                if (rid) {
                    heap_->set_object_int_field(rid, "left", (int)clip_.l);
                    heap_->set_object_int_field(rid, "top", (int)clip_.t);
                    heap_->set_object_int_field(rid, "right", (int)clip_.r);
                    heap_->set_object_int_field(rid, "bottom", (int)clip_.b);
                }
            }
            return CallResult::handled_bool(nonempty);
        }
        if (ctx.args.size() >= 1) {
            const uint32_t rid = ctx.arg_as_object(0, 0);
            if (rid) {
                heap_->set_object_int_field(rid, "left", 0);
                heap_->set_object_int_field(rid, "top", 0);
                heap_->set_object_int_field(rid, "right", canvas_w_);
                heap_->set_object_int_field(rid, "bottom", canvas_h_);
            }
        }
        return CallResult::handled_bool(true);
    }
    if (m == "drawBitmap") {
        {
            static const bool db_on =
                std::getenv("MINIANDROID_DRAWABLE_DRAW_TRACE") != nullptr;
            static thread_local uint64_t db_n = 0;
            if (db_on && db_n++ < 5000) {
                const uint32_t b0 = resolve_bitmap_arg(heap_, ctx.arg_as_object(0, 0));
                const StoredBitmap* sbr = BitmapStore::instance().get(b0);
                std::cerr << "[S232-DB] recv=" << ctx.receiver_id
                          << " argc=" << ctx.args.size() << " id=" << b0
                          << " have=" << (sbr ? 1 : 0) << " wh="
                          << (sbr ? sbr->width : 0) << "x"
                          << (sbr ? sbr->height : 0) << std::endl;
            }
        }
        // S68 §12 (was accepted_not_reproduced): drawBitmap family.
        //   (Bitmap, float l, float t, Paint)                     args: obj,f,f,obj
        //   (Bitmap, Rect src, RectF|Rect dst, Paint)             args: obj,obj,obj,obj
        //   (int[] colors, int off, int stride, x,y,w,h, hasAlpha, Paint)
        const uint32_t paint_id = ctx.arg_as_object(ctx.args.size() - 1, 0);
        DrawOp op; op.kind = DrawOp::Kind::DRAW_BITMAP;
        op.color = paint_color(paint_id);
        op.blend_mode = paint_blend_mode(paint_id);   // F-NEW-351
        bool baked_matrix = false;   // S83: Matrix overload pre-bakes its affine
        auto fb = paint_filter_bitmap_.find(paint_id);
        op.filter_bitmap = fb != paint_filter_bitmap_.end() && fb->second;
        // CONT-64 W2 (F-NEW-352): the draw-time tint snapshot. The paint's
        // recorded ColorFilter object carries the tint color + PorterDuff
        // mode (captured by the ctor law in the engine). Read the fields
        // with the honest multi-name probe — framework-synthesized objects
        // may carry either the AOSP or the engine field name.
        {
            const uint32_t cf = paint_colorfilter(paint_id);
            if (cf != 0 && heap_) {
                int32_t c = 0, mo = -1;
                bool have_c = heap_->get_object_int_field(cf, "__filter_color__", c);
                if (!have_c) have_c = heap_->get_object_int_field(cf, "mColor", c);
                bool have_m = heap_->get_object_int_field(cf, "__filter_mode__", mo);
                if (!have_m) have_m = heap_->get_object_int_field(cf, "mMode", mo);
                // PorterDuff.Mode ordinal sanity: the tint family lives in
                // [SRC=1 .. OVERLAY=17]; mode 0 (CLEAR) on a COLOR filter is
                // an AOSP nonsensical face and the honest answer for an
                // unreadable mode is -1 (no tint), never erase.
                if (have_m && (mo < 1 || mo > 17)) mo = -1;
                if (have_c) {
                    op.has_tint = true;
                    op.tint_color = (uint32_t)c;
                    op.tint_mode = mo;
                }
            }
        }
        if (ctx.args.size() >= 9 && ctx.args[0].kind == CallContext::Arg::Kind::INT) {
            // int[] variant — materialize pixels into a synthetic Bitmap.
            const uint32_t colors = ctx.arg_as_object(0, 0);
            const int off = ctx.arg_as_int(1, 0), stride = ctx.arg_as_int(2, 0);
            const int bx = ctx.arg_as_int(3, 0), by = ctx.arg_as_int(4, 0);
            const int bw = ctx.arg_as_int(5, 0), bh = ctx.arg_as_int(6, 0);
            if (heap_ && bw > 0 && bh > 0) {
                std::vector<uint8_t> rgba((size_t)bw * bh * 4, 0);
                int32_t alen = 0;
                heap_->get_object_array_length(colors, alen);
                int filled = 0;
                for (int row = 0; row < bh; row++) {
                    for (int col = 0; col < bw; col++) {
                        const int idx = off + row * stride + col;
                        int32_t argb = 0;
                        if (idx < alen && heap_->get_object_int_field(
                                colors, "array[" + std::to_string(idx) + "]", argb)) {
                            rgba[((size_t)row * bw + col) * 4 + 0] = (argb >> 16) & 0xFF;
                            rgba[((size_t)row * bw + col) * 4 + 1] = (argb >> 8) & 0xFF;
                            rgba[((size_t)row * bw + col) * 4 + 2] = argb & 0xFF;
                            rgba[((size_t)row * bw + col) * 4 + 3] = (argb >> 24) & 0xFF;
                            filled++;
                        }
                    }
                }
                if (filled > 0) {
                    const uint32_t obj = heap_->allocate("Landroid/graphics/Bitmap;");
                    framework::BitmapStore::instance().store(obj, bw, bh, std::move(rgba),
                                                             "drawBitmap(int[])");
                    op.bitmap_id = obj;
                    op.x = bx; op.y = by; op.w = (float)bw; op.h = (float)bh;
                    op.has_dst = true;
                }
            }
        } else if (ctx.args.size() >= 4 &&
                   ctx.args[2].kind == CallContext::Arg::Kind::OBJECT) {
            // (Bitmap, src Rect, dst Rect/RectF, Paint)
            op.bitmap_id = resolve_bitmap_arg(heap_, ctx.arg_as_object(0, 0));
            float sl, st, sr, sbl;
            if (read_rectf_fields(heap_, ctx.arg_as_object(1), sl, st, sr, sbl)) {
                op.has_src = true;
                op.src_l = sl; op.src_t = st; op.src_r = sr; op.src_b = sbl;
            }
            float dl, dt, dr, db;
            if (read_rectf_fields(heap_, ctx.arg_as_object(2), dl, dt, dr, db)) {
                op.has_dst = true;
                op.x = dl; op.y = dt; op.w = dr - dl; op.h = db - dt;
            }
        } else if (ctx.args.size() == 3 &&
                   ctx.args[1].kind == CallContext::Arg::Kind::OBJECT &&
                   ctx.args[1].object_class.find("Matrix") != std::string::npos) {
            // S83-GFX-BASE (Contract C1): drawBitmap(Bitmap, Matrix, Paint).
            // AOSP law: device = canvas_matrix ∘ arg_matrix ∘ bitmap-pixel.
            // The dst is the bitmap's own pixel space — record the composed
            // affine; replay inverse-samples per pixel (existing has_affine
            // path). Translate-only composed result folds into op.x/y so the
            // byte-identical fast path stays intact.
            op.bitmap_id = resolve_bitmap_arg(heap_, ctx.arg_as_object(0, 0));
            Affine2D arg;
            bool have_arg = false;
            const uint32_t mid = ctx.args[1].object_id;
            float v = 0.f;
            auto try_read = [&](const char* name, float& out) {
                return heap_ && heap_->get_object_float_field(mid, name, out);
            };
            if (mid != 0 && try_read("m0", arg.a) && try_read("m1", arg.c) &&
                try_read("m2", arg.e) && try_read("m3", arg.b) &&
                try_read("m4", arg.d) && try_read("m5", arg.f)) {
                have_arg = true;
            }
            Affine2D eff = mat_;
            if (have_arg) eff.pre_concat(arg);
            baked_matrix = true;
            op.has_dst = true;
            op.x = 0; op.y = 0;
            op.w = -1; op.h = -1;   // replay resolves natural size from store
            if (eff.is_translate_only()) {
                float px = 0, py = 0;
                eff.map(0, 0, px, py);
                op.x = px; op.y = py;
                op.has_affine = false;
                op.has_dst = false;   // natural size at (op.x, op.y)
            } else {
                float px = 0, py = 0;
                eff.map(0, 0, px, py);
                op.x = px; op.y = py;
                op.affine = eff;
                op.has_affine = true;
                op.affine_exact = true;   // per-pixel law for scale/rotate/skew
            }
        } else {
            // (Bitmap, float l, float t, Paint) — dst = natural size.
            op.bitmap_id = resolve_bitmap_arg(heap_, ctx.arg_as_object(0, 0));
            {
                static const bool dr_on =
                    std::getenv("MINIANDROID_DRAWABLE_DRAW_TRACE") != nullptr;
                static thread_local uint64_t dr_n = 0;
                if (dr_on && dr_n++ < 60) {
                    const StoredBitmap* sbr =
                        BitmapStore::instance().get(op.bitmap_id);
                    std::cerr << "[S232-REC-BMP] recv=" << ctx.receiver_id
                              << " id=" << op.bitmap_id
                              << " have=" << (sbr ? 1 : 0)
                              << " wh=" << (sbr ? sbr->width : 0) << "x"
                              << (sbr ? sbr->height : 0) << std::endl;
                }
            }
            float l = arg_as_float(ctx, 1), t = arg_as_float(ctx, 2);
            mat_.map(l, t, l, t);
            op.x = l; op.y = t;
            op.has_dst = false;   // replay resolves natural size from the store
        }
        if (op.has_dst && !baked_matrix) {
            // Bake the dst rect with the CURRENT matrix (same law as rects).
            if (!op.has_src || true) { /* dst baking below */ }
            float dl = op.x, dt = op.y, dr = op.x + op.w, db = op.y + op.h;
            float bl, bt, br, bb;
            if (mat_.is_translate_only()) {
                bl = dl + mat_.e; bt = dt + mat_.f; br = dr + mat_.e; bb = db + mat_.f;
                op.x = bl; op.y = bt; op.w = br - bl; op.h = bb - bt;
                op.affine = Affine2D{};
                op.has_affine = false;
            } else {
                const float cx[4] = {dl, dr, dl, dr}, cy[4] = {dt, dt, db, db};
                bl = bt = 1e30f; br = bb = -1e30f;
                for (int i = 0; i < 4; i++) {
                    float px, py; mat_.map(cx[i], cy[i], px, py);
                    bl = std::min(bl, px); br = std::max(br, px);
                    bt = std::min(bt, py); bb = std::max(bb, py);
                }
                op.x = bl; op.y = bt; op.w = br - bl; op.h = bb - bt;
                op.affine = mat_;
                op.has_affine = true;   // rotated/scaled → per-pixel sampling
            }
        }
        if (op.bitmap_id != 0) { stamp_clip(op); push_op(std::move(op)); }
        else {
            // F-NEW-351: bounded evidence for the unresolved arg — answers
            // WHICH wrapper shape still escapes the unwrap law (field names
            // only, values never printed).
            {
                static thread_local uint64_t bu_n = 0;
                if (bu_n++ < 20) {
                    const uint32_t raw = ctx.arg_as_object(0, 0);
                    std::string names;
                    if (heap_ && raw != 0) {
                        for (const auto& n : heap_->get_object_field_names(raw))
                            names += " " + n;
                    }
                    warn_noop(cls, "drawBitmap(bitmap-unresolved arg_fields=" +
                                       (names.empty() ? std::string("(none)")
                                                      : names) + ")");
                }
            }
            warn_noop(cls, "drawBitmap(bitmap-unresolved)");
        }
        return CallResult::handled_void();
    }
    if (m == "drawPoint") {
        // AOSP: a point is a SQUARE of side strokeWidth centered on (x,y)
        // (Paint.Cap.SQUARE butt default for points law).
        DrawOp op; op.kind = DrawOp::Kind::DRAW_RECT;
        float px = arg_as_float(ctx, 0), py = arg_as_float(ctx, 1);
        uint32_t paint_id = ctx.arg_as_object(2);
        op.color = paint_color(paint_id);
        auto sw = paint_stroke_w_.find(paint_id);
        const float width = sw != paint_stroke_w_.end() && sw->second > 0.f ? sw->second : 1.f;
        mat_.map(px, py, px, py);
        op.x = px - width / 2; op.y = py - width / 2;
        op.w = op.x + width; op.h = op.y + width;   // absolute-edges convention
        op.stroke = false;
        stamp_clip(op);
        push_op(std::move(op));
        return CallResult::handled_void();
    }
    if (m == "drawPoints" || m == "drawLines") {
        // S83-GFX-BASE (was accepted-then-NO-OP). AOSP law:
        //   drawPoints(float[] pts, int offset, int count, Paint) — count is
        //   the number of FLOATS consumed (2 per point). Each point renders
        //   as a square of side strokeWidth (Paint.Cap law, same as drawPoint).
        //   drawLines draws consecutive PAIRS as line segments.
        //   Overloads: (pts, Paint) with implicit offset=0/count=length.
        DrawOp op;
        op.kind = m == "drawPoints" ? DrawOp::Kind::DRAW_POINTS
                                    : DrawOp::Kind::DRAW_LINES;
        const uint32_t paint_id = ctx.arg_as_object(ctx.args.size() - 1, 0);
        op.color = paint_color(paint_id);
        op.stroke = false;
        auto sw = paint_stroke_w_.find(paint_id);
        op.stroke_w = sw != paint_stroke_w_.end() && sw->second > 0.f ? sw->second : 1.f;
        const uint32_t arr = ctx.arg_as_object(0, 0);
        int32_t alen = 0;
        if (heap_ && arr != 0 && heap_->get_object_array_length(arr, alen) && alen > 0) {
            int offset = ctx.args.size() >= 3 ? ctx.arg_as_int(1, 0) : 0;
            int count = ctx.args.size() >= 3 ? ctx.arg_as_int(2, alen) : alen;
            if (count <= 0) count = alen - offset;
            if (offset < 0) offset = 0;
            if (offset + count > alen) count = alen - offset;
            op.contours.emplace_back();
            auto& pts = op.contours.back();
            for (int i = 0; i + 1 < count; i += 2) {
                // S83: array-element read reinterprets raw-bit INT32 stores
                // (F-028 register law) — see get_object_array_float_element.
                float x = 0.f, y = 0.f;
                heap_->get_object_array_float_element(arr, (size_t)(offset + i), x);
                heap_->get_object_array_float_element(arr, (size_t)(offset + i + 1), y);
                float mx = 0.f, my = 0.f;
                mat_.map(x, y, mx, my);
                pts.push_back({mx, my});
            }
            if (!pts.empty()) { stamp_clip(op); push_op(std::move(op)); }
        } else {
            warn_noop(cls, m + "(pts-unresolved)");
        }
        return CallResult::handled_void();
    }
    if (m == "drawPosText") {
        // S83-GFX-BASE: drawPosText(char[] text, int index, int count,
        // float[] pos, Paint) | drawPosText(String text, float[] pos, Paint).
        // Each char is drawn at pos[2i], pos[2i+1] (baseline origin).
        DrawOp op;
        op.kind = DrawOp::Kind::DRAW_POS_TEXT;
        const uint32_t paint_id = ctx.arg_as_object(ctx.args.size() - 1, 0);
        op.color = paint_color(paint_id);
        auto ts = paint_text_size_.find(paint_id);
        op.text_size_px = ts != paint_text_size_.end() ? ts->second : 0.f;
        auto tbold = paint_fake_bold_.find(paint_id);
        op.text_bold = tbold != paint_fake_bold_.end() && tbold->second;
        std::string chars;
        if (ctx.args[0].kind == CallContext::Arg::Kind::STRING) {
            // (String, float[], Paint)
            chars = ctx.args[0].string_val;
            const uint32_t arr = ctx.arg_as_object(1, 0);
            op.contours.emplace_back();
            if (heap_ && arr != 0) {
                int32_t alen = 0;
                heap_->get_object_array_length(arr, alen);
                for (int i = 0; i * 2 + 1 < alen; i++) {
                    float x = 0.f, y = 0.f;
                    heap_->get_object_array_float_element(arr, (size_t)(i * 2), x);
                    heap_->get_object_array_float_element(arr, (size_t)(i * 2 + 1), y);
                    float mx = 0.f, my = 0.f;
                    mat_.map(x, y, mx, my);
                    op.contours.back().push_back({mx, my});
                }
            }
        } else {
            // (char[], index, count, float[], Paint)
            const uint32_t carr = ctx.arg_as_object(0, 0);
            const int index = ctx.arg_as_int(1, 0);
            const int count = ctx.arg_as_int(2, 0);
            const uint32_t parr = ctx.arg_as_object(3, 0);
            int32_t clen = 0;
            if (heap_ && carr != 0 && heap_->get_object_array_length(carr, clen)) {
                for (int i = 0; i < count && index + i < clen; i++) {
                    int32_t ch = 0;
                    if (heap_->get_object_int_field(carr, "array[" + std::to_string(index + i) + "]", ch))
                        chars.push_back((char)ch);
                }
            }
            op.contours.emplace_back();
            if (heap_ && parr != 0) {
                int32_t plen = 0;
                heap_->get_object_array_length(parr, plen);
                for (int i = 0; i < count && i * 2 + 1 < plen; i++) {
                    float x = 0.f, y = 0.f;
                    heap_->get_object_array_float_element(parr, (size_t)(i * 2), x);
                    heap_->get_object_array_float_element(parr, (size_t)(i * 2 + 1), y);
                    float mx = 0.f, my = 0.f;
                    mat_.map(x, y, mx, my);
                    op.contours.back().push_back({mx, my});
                }
            }
        }
        op.text = chars;
        if (!chars.empty() && !op.contours.empty() && !op.contours[0].empty()) {
            stamp_clip(op);
            push_op(std::move(op));
        } else {
            warn_noop(cls, "drawPosText(unresolved)");
        }
        return CallResult::handled_void();
    }
    if (m == "drawBitmapMesh" || m == "drawVertices" || m == "drawPicture" ||
        m == "drawTextRun" || m == "drawTextOnPath") {
        // Accepted but geometry not reproduced (registered, honest).
        warn_noop(cls, m);
        return CallResult::handled_void();
    }
    if (m == "getWidth") return CallResult::handled_int(canvas_w_);
    if (m == "getHeight") return CallResult::handled_int(canvas_h_);
    // F-095 (R-NEW-328) software-renderer truth law: the runtime renders
    // through a software framebuffer — Canvas.isHardwareAccelerated() MUST
    // answer false. Upstream consumers branch on it: compose 1.6.7
    // ViewLayer.dispatchDraw clips manually when the canvas is software
    // (ViewLayer.android.kt: `if (clipPath != null || !canvas.isHardwareAccelerated)`)
    // and RenderNodeLayer.drawLayer falls back to direct drawBlock drawing
    // (RenderNodeLayer.android.kt) — the honest answer keeps both on their
    // correct software path. The default (unhandled → false) already matched,
    // but answering EXPLICITLY documents the law and guards against a future
    // default flip silently re-routing compose into the hardware/RenderNode
    // path we cannot reproduce.
    if (m == "isHardwareAccelerated") return CallResult::handled_bool(false);
    return CallResult::not_handled();
}

} } // namespace miniandroid::framework
