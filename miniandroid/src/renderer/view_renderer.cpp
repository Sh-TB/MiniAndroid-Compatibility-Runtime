/* UNIFIED_007 EXP-122 — ViewRenderer implementation. */

#include "view_renderer.h"
#include "text_shaper.h"
#include "../apk/apk_parser.h"
#include <algorithm>
#include <cmath>
#include <functional>

namespace miniandroid {
namespace renderer {

using framework::ViewShadow;

static const int kGravityCenterV = 0x10;
static const int kGravityCenterH = 0x01;
static const int kGravityBottom = 0x50;
static const int kGravityRight = 0x05;

static RGBA argb(uint32_t c) {
    return RGBA{uint8_t((c >> 16) & 0xff), uint8_t((c >> 8) & 0xff),
                uint8_t(c & 0xff), uint8_t((c >> 24) & 0xff)};
}

ViewRenderer::ViewRenderer(ViewShadow* views, int screen_w, int screen_h)
    : views_(views), screen_w_(screen_w), screen_h_(screen_h) {}

bool ViewRenderer::is_linear(const ViewShadow::ViewNode& n) const {
    return n.class_desc.find("LinearLayout;") != std::string::npos ||
           n.class_desc.find("RadioGroup;") != std::string::npos ||
           n.class_desc.find("TableRow;") != std::string::npos ||
           // ── CONT-102 (F-NEW-432): ListView/GridView children stack
           // vertically (AOSP AbsListView layout law — children fill the
           // item-decorated column top-down, no recycler window here).
           n.class_desc.find("ListView;") != std::string::npos ||
           n.class_desc.find("GridView;") != std::string::npos;
}
bool ViewRenderer::is_relative(const ViewShadow::ViewNode& n) const {
    return n.class_desc.find("RelativeLayout;") != std::string::npos;
}

// F-S231-B (#585 §5): the ACTIVE GridView column law (AOSP GridView.java
// onMeasure/onLayout column math):
//   * numColumns=N > 1  → N columns.
//   * numColumns=AUTO_FIT(-1) → columns = floor((avail + hSpacing) /
//     (columnWidth + hSpacing)) when columnWidth>0; 1 column when no
//     columnWidth was given (AOSP AUTO_FIT needs columnWidth to fit).
//   * anything else (unparsed / 1 / 0) → 0 = grid law OFF, the CONT-102
//     vertical stack stays the behavior (no silent behavior change for
//     existing corpus apps).
int ViewRenderer::grid_columns(const ViewShadow::ViewNode& n,
                               int content_w) const {
    if (n.class_desc.find("GridView;") == std::string::npos) return 0;
    if (n.grid_num_columns > 1) return n.grid_num_columns;
    if (n.grid_num_columns == -1 && n.grid_column_width > 0 && content_w > 0) {
        int hsp = n.grid_h_spacing;
        int fit = (content_w + hsp) / (n.grid_column_width + hsp);
        return std::max(1, fit);
    }
    return 0;
}
bool ViewRenderer::is_scroll(const ViewShadow::ViewNode& n) const {
    return n.class_desc.find("ScrollView;") != std::string::npos ||
           n.class_desc.find("HorizontalScrollView;") != std::string::npos;
}
bool ViewRenderer::is_frame(const ViewShadow::ViewNode& n) const {
    return n.class_desc.find("FrameLayout;") != std::string::npos ||
           n.class_desc.find("CoordinatorLayout;") != std::string::npos ||
           n.class_desc.find("AppBarLayout;") != std::string::npos ||
           n.class_desc.find("ConstraintLayout;") != std::string::npos;
}
bool ViewRenderer::is_image(const ViewShadow::ViewNode& n) const {
    return n.class_desc.find("ImageView;") != std::string::npos ||
           n.class_desc.find("ImageButton;") != std::string::npos;
}
bool ViewRenderer::is_edit_text(const ViewShadow::ViewNode& n) const {
    return n.class_desc.find("EditText;") != std::string::npos;
}

static bool is_text_like(const ViewShadow::ViewNode& n) {
    // S109: any node whose text/hint was captured (setText/EXP-066) IS
    // text-carrying — Telegram's buttons/labels are CUSTOM view classes
    // (he1$d "StartMessaging", ov0$d, ...) that draw their own text via
    // onDraw on real Android; the renderer's semantic equivalent paints
    // the captured text for every node that has one.
    if (!n.text.empty() || !n.hint.empty()) return true;
    return n.class_desc.find("TextView;") != std::string::npos ||
           n.class_desc.find("Button;") != std::string::npos ||
           n.class_desc.find("EditText;") != std::string::npos ||
           n.class_desc.find("CheckBox;") != std::string::npos ||
           n.class_desc.find("RadioButton;") != std::string::npos ||
           n.class_desc.find("Switch;") != std::string::npos;
}

// ---------------------------------------------------------------------------
// Measure
// ---------------------------------------------------------------------------
ViewRenderer::Box ViewRenderer::measure_view(ViewShadow::ViewNode& n,
                                             int avail_w, int avail_h) {
    stats_.laid_out++;
    Box b{0, 0, 0, 0};
    b.w = (n.lp_width == -1) ? avail_w
          : (n.lp_width >= 0) ? n.lp_width
                              : avail_w;  // WRAP/INT_MIN refined below
    b.h = (n.lp_height == -1) ? avail_h
          : (n.lp_height >= 0) ? n.lp_height
                               : avail_h;
    bool wrap_w = n.lp_width == -2;
    bool wrap_h = n.lp_height == -2;

    if (wrap_w || wrap_h) {
        if (is_image(n) && !n.image_drawable_path.empty()) {
            auto it = bitmap_cache_.find(n.image_drawable_path);
            if (it != bitmap_cache_.end() && !it->second.rgba.empty()) {
                float bucket = 1.f;
                const std::string& p = n.image_drawable_path;
                if (p.find("-xxxhdpi") != std::string::npos) bucket = 4.f;
                else if (p.find("-xxhdpi") != std::string::npos) bucket = 3.f;
                else if (p.find("-xhdpi") != std::string::npos) bucket = 2.f;
                else if (p.find("-hdpi") != std::string::npos) bucket = 1.5f;
                float scale = 2.f / bucket;  // runtime density / asset bucket
                b.w = int(std::lround(it->second.width * scale)) + n.padding_l + n.padding_r;
                b.h = int(std::lround(it->second.height * scale)) + n.padding_t + n.padding_b;
            }
        } else if (is_text_like(n) || is_image(n)) {
            float ts = n.text_size_px > 0 ? n.text_size_px : 14.f * 2;
            std::string t = !n.text.empty() ? n.text : n.hint;
            if (wrap_w) {
                float tw = 0;
                if (!t.empty()) {
                    TextShaper::Options o;
                    o.size_px = ts;
                    o.bold = n.text_style_bold;
                    tw = TextShaper::instance().measure(t, o);
                }
                b.w = int(std::lround(tw)) + n.padding_l + n.padding_r + 2;
            }
            if (wrap_h) {
                TextShaper::Metrics m =
                    TextShaper::instance().metrics(ts, n.text_style_bold);
                b.h = int(std::lround(m.line_height)) + n.padding_t + n.padding_b + 8;
            }
        } else {
            // container wrap: sum children (single pass)
            int cw = 0, ch = 0;
            bool is_list = n.class_desc.find("ListView;") != std::string::npos ||
                           n.class_desc.find("GridView;") != std::string::npos;
            // ── F-S231-B (#585 §5): GridView wrap law — an ACTIVE grid
            // wraps to rows·(row-max-h + vSpacing) − vSpacing, NOT the
            // vertical-stack sum (CONT-102 fallback stays for the
            // law-off case).
            int gc = grid_columns(n, b.w - n.padding_l - n.padding_r);
            if (gc > 1) {
                int track_w = (b.w - n.padding_l - n.padding_r -
                               (gc - 1) * n.grid_h_spacing) / gc;
                track_w = std::max(1, track_w);
                int rows = int((n.children.size() + gc - 1) / gc);
                int row_max = 0, stride_sum = 0;
                for (int r = 0; r < rows; ++r) {
                    row_max = 0;
                    for (int k = 0; k < gc; ++k) {
                        size_t idx = size_t(r) * gc + k;
                        if (idx >= n.children.size()) break;
                        ViewShadow::ViewNode* c =
                            views_->find_node(n.children[idx]);
                        if (!c || c->visibility == 8) continue;
                        Box cb = measure_view(*c, track_w, avail_h);
                        row_max = std::max(row_max,
                                           cb.h + c->lp_margin_top +
                                               c->lp_margin_bottom);
                    }
                    stride_sum += row_max + n.grid_v_spacing;
                }
                ch = std::max(0, stride_sum - n.grid_v_spacing);
                cw = gc * track_w + (gc - 1) * n.grid_h_spacing;
            } else {
            bool horiz = is_linear(n) && !is_list && n.orientation != 1;  // FIX-G10-001
            for (uint32_t cid : n.children) {
                ViewShadow::ViewNode* c = views_->find_node(cid);
                if (!c || c->visibility == 8) continue;
                // Android: match_parent children inside a wrap_content
                // parent do not grow the parent (they resolve against its
                // final size afterwards). Treat them as 0 along the main
                // axis during the wrap measurement.
                int cmain = horiz ? c->lp_width : c->lp_height;
                if (cmain == -1 || c->layout_weight > 0) {
                    if (horiz) cw += 0;
                    else ch += 0;
                    continue;
                }
                Box cb = measure_view(*c, b.w, b.h);
                if (horiz) {
                    cw += cb.w + c->lp_margin_left + c->lp_margin_right;
                    ch = std::max(ch, cb.h + c->lp_margin_top + c->lp_margin_bottom);
                } else {
                    ch += cb.h + c->lp_margin_top + c->lp_margin_bottom;
                    cw = std::max(cw, cb.w + c->lp_margin_left + c->lp_margin_right);
                }
            }
            }  // F-S231-B grid wrap arm
            if (wrap_w) b.w = cw + n.padding_l + n.padding_r;
            if (wrap_h) b.h = ch + n.padding_t + n.padding_b;
        }
    }
    if (avail_w > 0 && b.w > avail_w) b.w = avail_w;
    if (avail_h > 0 && b.h > avail_h && n.lp_height != -1) b.h = avail_h;
    return b;
}

// ---------------------------------------------------------------------------
// Layout children
// ---------------------------------------------------------------------------
// ── TRAIN-58 (S144): the Lt4; frame law — DEX-authored frames are ──────
// authoritative over a DEGENERATE native-walk box. AOSP: one traversal
// (ViewRootImpl.performTraversals → measure → layout → draw); when the
// app's own DEX onMeasure/onLayout ran (View.setMeasuredDimension +
// View.layout write-backs on the node), the placement IS final — the
// native walk fallback exists to size trees with NO dex placement, never
// to shrink an already-materialized frame. Evidence (dooz 23): Lr;.h
// (FrameLayout.onLayout verbatim: pad-adjusted child.layout) writes
// Lt4;(AndroidComposeView) = 1080x1920 from the R347 dex measure, then
// this walk's measure_view fallback (lp-less DEX-created child, no text/
// image/content) answers 1x1 and CLOBBERS the frame → the tap hit-test
// walks a 1x1 compose surface → dispatchTouchEvent 0 enters (S142
// TRAIN-51 frontier). Narrowness: the guard fires ONLY on a degenerate
// walk box (≤1x1) over a live dex frame (dex_measure_valid + laid_out +
// >1x1) — opencalc's dex-measured ConstraintLayouts walk real boxes and
// are untouched (anchor-wall A/B below).
static bool dex_frame_authoritative(const framework::ViewShadow::ViewNode& c,
                                    const Box& walk_box) {
    return c.dex_measure_valid && c.laid_out && c.width > 1 && c.height > 1 &&
           walk_box.w <= 1 && walk_box.h <= 1;
}

void ViewRenderer::layout_children_linear(ViewShadow::ViewNode& n, const Box& b) {
    bool is_list = n.class_desc.find("ListView;") != std::string::npos ||
                   n.class_desc.find("GridView;") != std::string::npos;
    bool horiz = !is_list && n.orientation != 1;  // FIX-G10-001: unset = HORIZONTAL; lists stack VERTICALLY (F-NEW-432)
    int content_w = b.w - n.padding_l - n.padding_r;
    int content_h = b.h - n.padding_t - n.padding_b;

    struct Entry {
        ViewShadow::ViewNode* v;
        Box box;
    };
    std::vector<Entry> entries;
    for (uint32_t cid : n.children) {
        ViewShadow::ViewNode* c = views_->find_node(cid);
        if (!c || c->visibility == 8) continue;
        entries.push_back({c, Box{0, 0, 0, 0}});
    }

    // Pass 1: fixed sizes
    int fixed_size = 0;
    for (auto& e : entries) {
        ViewShadow::ViewNode& c = *e.v;
        if (horiz) {
            if (c.lp_width >= 0) e.box.w = c.lp_width;
            else if (c.lp_width == -2 || c.lp_width == INT_MIN) {
                e.box.w = measure_view(c, content_w, content_h).w;
            } else e.box.w = 0;  // weighted
            if (c.lp_height == -1) e.box.h = content_h;
            else if (c.lp_height >= 0) e.box.h = c.lp_height;
            else e.box.h = measure_view(c, e.box.w > 0 ? e.box.w : content_w, content_h).h;
            if (e.box.w > 0) fixed_size += e.box.w + c.lp_margin_left + c.lp_margin_right;
        } else {
            if (c.lp_height >= 0) e.box.h = c.lp_height;
            else if (c.lp_height == -2 || c.lp_height == INT_MIN) {
                e.box.h = measure_view(c, content_w, content_h).h;
            } else e.box.h = 0;
            if (c.lp_width == -1) e.box.w = content_w;
            else if (c.lp_width >= 0) e.box.w = c.lp_width;
            else e.box.w = measure_view(c, content_w, e.box.h > 0 ? e.box.h : content_h).w;
            if (e.box.h > 0) fixed_size += e.box.h + c.lp_margin_top + c.lp_margin_bottom;
        }
    }

    // Pass 2: weighted children share the remaining free space
    // proportionally to layout_weight (Android: width/height=0dp + weight).
    float weight_sum = 0;
    for (auto& e : entries) {
        ViewShadow::ViewNode& c = *e.v;
        if ((horiz && c.lp_width == -1) || (!horiz && c.lp_height == -1))
            weight_sum += c.layout_weight > 0 ? c.layout_weight : 1;
        else if ((horiz && c.lp_width == 0 && c.layout_weight > 0) ||
                 (!horiz && c.lp_height == 0 && c.layout_weight > 0))
            weight_sum += c.layout_weight;
    }
    int free_space = (horiz ? content_w : content_h) - fixed_size;
    free_space = std::max(0, free_space);
    float unit = weight_sum > 0 ? float(free_space) / weight_sum : 0;

    int cursor = horiz ? n.padding_l : n.padding_t;
    int cursor_pre = horiz ? n.padding_l : n.padding_t;
    (void)cursor_pre;
    for (auto& e : entries) {
        ViewShadow::ViewNode& c = *e.v;
        int ml = c.lp_margin_left, mr = c.lp_margin_right;
        int mt = c.lp_margin_top, mb = c.lp_margin_bottom;
        // weighted share for this child
        float my_weight = 0;
        if (horiz && ((c.lp_width == -1) || (c.lp_width == 0 && c.layout_weight > 0)))
            my_weight = c.layout_weight > 0 ? c.layout_weight : 1;
        if (!horiz && ((c.lp_height == -1) || (c.lp_height == 0 && c.layout_weight > 0)))
            my_weight = c.layout_weight > 0 ? c.layout_weight : 1;
        if (horiz) {
            if (my_weight > 0 && weight_sum > 0)
                e.box.w = int(std::lround(float(free_space) * my_weight / weight_sum)) - ml - mr;
            e.box.w = std::max(0, e.box.w);
            e.box.h = std::min(e.box.h, std::max(0, content_h));
            e.box.x = cursor + ml;
            int y = n.padding_t + mt;
            int g = c.layout_gravity >= 0 ? c.layout_gravity : n.gravity;
            if (g & kGravityCenterV) y = n.padding_t + (content_h - e.box.h) / 2;
            else if (g & kGravityBottom) y = n.padding_t + content_h - e.box.h - mb;
            e.box.y = y;
            cursor += e.box.w + ml + mr;
        } else {
            if (my_weight > 0 && weight_sum > 0)
                e.box.h = int(std::lround(float(free_space) * my_weight / weight_sum)) - mt - mb;
            e.box.h = std::max(0, e.box.h);
            e.box.w = std::min(e.box.w, std::max(0, content_w));
            e.box.y = cursor + mt;
            int x = n.padding_l + ml;
            int g = c.layout_gravity >= 0 ? c.layout_gravity : n.gravity;
            if (g & kGravityCenterH) x = n.padding_l + (content_w - e.box.w) / 2;
            else if (g & kGravityRight) x = n.padding_l + content_w - e.box.w - mr;
            e.box.x = x;
            cursor += e.box.h + mt + mb;
        }
        if (!dex_frame_authoritative(*c, Box{0, 0, e.box.w, e.box.h})) {
            c->x = b.x + e.box.x;
            c->y = b.y + e.box.y;
            c->width = e.box.w;
            c->height = e.box.h;
        }
        Box cb{c->x, c->y, c->width, c->height};
        int gc = grid_columns(c, cb.w - c->padding_l - c->padding_r);
        if (gc > 1) layout_children_grid(c, cb, gc);
        else if (is_linear(c)) layout_children_linear(c, cb);
        else if (is_relative(c)) layout_children_relative(c, cb);
        else layout_children_frame(c, cb);
    }
}

// ── F-S231-B (#585 §5): GridView column layout law ────────────────────
// AOSP GridView.java: items flow row-major into `cols` column tracks.
//   * stretchMode=columnWidth (corpus default): every track stretches to
//     (content_w − (cols−1)·hSpacing) / cols — items fill their cell.
//   * stretchMode=no_stretch: tracks keep columnWidth (or the item's own
//     measured width); leftover width stays on the RIGHT (left-packed).
//   * stretchMode=spacingWidth/uniform: item width fixed, the leftover is
//     distributed into the gaps (uniform = gaps on both edges).
//   * Row stride = the max item height in the row + vSpacing (top-aligned
//     items — the AOSP stretch-row-height face is the recorded PARTIAL
//     simplification, exposed in the layout dump, never silent).
// Disposition: items do NOT span multiple tracks (AOSP GridView items
// never span either — span is GridLayout semantics; the structured note
// lives on the ViewNode comment).
void ViewRenderer::layout_children_grid(ViewShadow::ViewNode& n, const Box& b,
                                        int cols) {
    int content_w = b.w - n.padding_l - n.padding_r;
    int content_h = b.h - n.padding_t - n.padding_b;
    int hsp = n.grid_h_spacing, vsp = n.grid_v_spacing;

    struct Entry {
        ViewShadow::ViewNode* v;
        Box box;   // measured box (cell-local origin)
    };
    std::vector<Entry> entries;
    for (uint32_t cid : n.children) {
        ViewShadow::ViewNode* c = views_->find_node(cid);
        if (!c || c->visibility == 8) continue;
        entries.push_back({c, Box{0, 0, 0, 0}});
    }
    if (entries.empty()) return;

    // Track width per stretch law.
    int track_w = 0;
    if (n.grid_stretch_mode == 0) {
        track_w = n.grid_column_width > 0 ? n.grid_column_width : content_w / cols;
    } else {
        // columnWidth / spacingWidth / uniform: tracks evenly divide the
        // content box after the horizontal gaps (spacingWidth grows the
        // gaps instead — the fixed-width arm below handles the item box).
        track_w = (content_w - (cols - 1) * hsp) / cols;
    }
    track_w = std::max(1, track_w);
    // spacingWidth/uniform: item width fixed at columnWidth (or measured),
    // gaps absorb the leftover.
    int gap = hsp;
    int item_w_fixed = 0;
    if (n.grid_stretch_mode == 2 || n.grid_stretch_mode == 3) {
        item_w_fixed = n.grid_column_width;
    }

    // Measure + bucket into rows of `cols`.
    int rows = int((entries.size() + cols - 1) / cols);
    int y_cursor = 0;
    for (int r = 0; r < rows; ++r) {
        int row_h = 0;
        for (int k = 0; k < cols; ++k) {
            int idx = r * cols + k;
            if (idx >= int(entries.size())) break;
            Entry& e = entries[idx];
            e.box.w = item_w_fixed > 0 ? item_w_fixed
                      : (n.grid_stretch_mode == 0 ? 0 : track_w);
            Box mb = measure_view(*e.v,
                                  e.box.w > 0 ? e.box.w : track_w,
                                  content_h);
            if (e.box.w <= 0 || e.box.w > track_w) e.box.w = mb.w;
            e.box.h = mb.h;
            row_h = std::max(row_h, mb.h);
        }
        // Place the row (cell-local coordinates; written back with the
        // node origin like the linear path).
        int gap_eff = gap;
        if (n.grid_stretch_mode == 2 || n.grid_stretch_mode == 3) {
            int fixed = item_w_fixed > 0 ? item_w_fixed : track_w;
            int leftover = content_w - cols * fixed;
            int gaps = n.grid_stretch_mode == 3 ? cols + 1 : cols + 1;
            if (leftover > 0 && gaps > 0) gap_eff = leftover / gaps;
        }
        for (int k = 0; k < cols; ++k) {
            int idx = r * cols + k;
            if (idx >= int(entries.size())) break;
            Entry& e = entries[idx];
            int x = k * (e.box.w + gap_eff);
            if (n.grid_stretch_mode == 3) x += gap_eff;  // uniform leading gap
            e.v->x = b.x + n.padding_l + x;
            e.v->y = b.y + n.padding_t + y_cursor;
            // Item-width law: stretch 1 → track fills the cell;
            // stretch 2/3 → the FIXED item width (gaps absorb leftover);
            // stretch 0 / WRAP_CONTENT items → the measured width.
            int w_final = e.box.w;
            if (n.grid_stretch_mode == 1 && e.v->lp_width != -2)
                w_final = track_w;
            else if ((n.grid_stretch_mode == 2 || n.grid_stretch_mode == 3) &&
                     item_w_fixed > 0)
                w_final = item_w_fixed;
            e.v->width = w_final > 0 ? w_final : e.box.w;
            e.v->height = e.box.h;
            Box cb{e.v->x, e.v->y, e.v->width, e.v->height};
            int gc = grid_columns(*e.v, cb.w - e.v->padding_l - e.v->padding_r);
            if (gc > 1) layout_children_grid(*e.v, cb, gc);
            else if (is_linear(*e.v)) layout_children_linear(*e.v, cb);
            else if (is_relative(*e.v)) layout_children_relative(*e.v, cb);
            else layout_children_frame(*e.v, cb);
        }
        y_cursor += row_h + vsp;
    }
    stats_.laid_out += int(entries.size());
}

void ViewRenderer::layout_children_relative(ViewShadow::ViewNode& n, const Box& b) {
    int content_w = b.w - n.padding_l - n.padding_r;
    int content_h = b.h - n.padding_t - n.padding_b;
    for (uint32_t cid : n.children) {
        ViewShadow::ViewNode* c = views_->find_node(cid);
        if (!c || c->visibility == 8) continue;
        Box cb = measure_view(*c, content_w, content_h);
        int x = n.padding_l, y = n.padding_t;
        int g = c->layout_gravity >= 0 ? c->layout_gravity : n.gravity;
        if (c->rel_parent_right && c->rel_parent_bottom) {
            x = n.padding_l + content_w - cb.w - c->lp_margin_right;
            y = n.padding_t + content_h - cb.h - c->lp_margin_bottom;
        } else if (c->rel_parent_bottom) {
            y = n.padding_t + content_h - cb.h - c->lp_margin_bottom;
            if (g & kGravityCenterH) x = n.padding_l + (content_w - cb.w) / 2;
        } else if (c->rel_parent_top) {
            y = n.padding_t + c->lp_margin_top;
            if (g & kGravityCenterH) x = n.padding_l + (content_w - cb.w) / 2;
        } else if (c->rel_center) {
            x = n.padding_l + (content_w - cb.w) / 2;
            y = n.padding_t + (content_h - cb.h) / 2;
        } else if (c->rel_center_h) {
            x = n.padding_l + (content_w - cb.w) / 2;
        } else if (c->rel_center_v) {
            y = n.padding_t + (content_h - cb.h) / 2;
        } else {
            y = n.padding_t + c->lp_margin_top;
        }
        if (!dex_frame_authoritative(*c, cb)) {
            c->x = b.x + x;
            c->y = b.y + y;
            c->width = cb.w;
            c->height = cb.h;
        }
        Box nb{c->x, c->y, c->width, c->height};
        int gc = grid_columns(*c, nb.w - c->padding_l - c->padding_r);
        if (gc > 1) layout_children_grid(*c, nb, gc);
        else if (is_linear(*c)) layout_children_linear(*c, nb);
        else if (is_relative(*c)) layout_children_relative(*c, nb);
        else layout_children_frame(*c, nb);
    }
}

void ViewRenderer::layout_children_frame(ViewShadow::ViewNode& n, const Box& b) {
    int content_w = b.w - n.padding_l - n.padding_r;
    int content_h = b.h - n.padding_t - n.padding_b;
    for (uint32_t cid : n.children) {
        ViewShadow::ViewNode* c = views_->find_node(cid);
        if (!c || c->visibility == 8) continue;
        Box cb = measure_view(*c, content_w, content_h);
        int x = n.padding_l + c->lp_margin_left;
        int y = n.padding_t + c->lp_margin_top;
        int g = c->layout_gravity >= 0 ? c->layout_gravity
                : c->gravity >= 0 ? c->gravity : n.gravity;
        // G10 FIX-G10-004: axis-field equality — mask each gravity field
        // before comparing (combined values like bottom|end 0x00800055 have
        // both bits set; raw bit tests misroute them to center).
        if ((g & 0x7) == kGravityCenterH) x = n.padding_l + (content_w - cb.w) / 2;
        else if ((g & 0x7) == kGravityRight) x = n.padding_l + content_w - cb.w - c->lp_margin_right;
        if ((g & 0x70) == kGravityCenterV) y = n.padding_t + (content_h - cb.h) / 2;
        else if ((g & 0x70) == kGravityBottom) y = n.padding_t + content_h - cb.h - c->lp_margin_bottom;
        if (!dex_frame_authoritative(*c, cb)) {
            c->x = b.x + x;
            c->y = b.y + y;
            c->width = cb.w;
            c->height = cb.h;
        }
        Box nb{c->x, c->y, c->width, c->height};
        int gc = grid_columns(*c, nb.w - c->padding_l - c->padding_r);
        if (gc > 1) layout_children_grid(*c, nb, gc);
        else if (is_linear(*c)) layout_children_linear(*c, nb);
        else if (is_relative(*c)) layout_children_relative(*c, nb);
        else layout_children_frame(*c, nb);
    }
}

int ViewRenderer::layout(uint32_t root_id) {
    stats_ = Stats{};
    ViewShadow::ViewNode* root = views_->find_node(root_id);
    if (!root) return 0;
    root->x = 0;
    root->y = 0;
    root->width = root->lp_width >= 0 ? root->lp_width : screen_w_;
    root->height = root->lp_height >= 0 ? root->lp_height : screen_h_;
    Box b{0, 0, root->width, root->height};
    int root_gc = grid_columns(*root, b.w - root->padding_l - root->padding_r);
    if (root_gc > 1) layout_children_grid(*root, b, root_gc);
    else if (is_linear(*root)) layout_children_linear(*root, b);
    else if (is_relative(*root)) layout_children_relative(*root, b);
    else layout_children_frame(*root, b);
    return stats_.laid_out;
}

// ---------------------------------------------------------------------------
// Draw
// ---------------------------------------------------------------------------
static void fill_rect(FrameBuffer& fb, int x, int y, int w, int h, RGBA c) {
    for (int row = std::max(0, y); row < std::min(int(fb.get_height()), y + h); ++row)
        for (int col = std::max(0, x); col < std::min(int(fb.get_width()), x + w); ++col)
            fb.set_pixel(col, row, c);
}

static void fill_round_rect(FrameBuffer& fb, int x, int y, int w, int h,
                            float r, RGBA c) {
    int ri = int(std::lround(r));
    if (ri <= 0) { fill_rect(fb, x, y, w, h, c); return; }
    ri = std::min(ri, std::min(w, h) / 2);
    for (int row = 0; row < h; ++row)
        for (int col = 0; col < w; ++col) {
            int dx = col < ri ? ri - col : (col >= w - ri ? col - (w - ri - 1) : 0);
            int dy = row < ri ? ri - row : (row >= h - ri ? row - (h - ri - 1) : 0);
            if (dx > 0 && dy > 0) {
                int d2 = (ri - dx) * (ri - dx) + (ri - dy) * (ri - dy);
                if (d2 > ri * ri) continue;
            }
            fb.set_pixel(x + col, y + row, c);
        }
}

static void blit_image(FrameBuffer& fb, const DecodedImage& img, int dx, int dy,
                       int dw, int dh, int& images_drawn) {
    if (img.rgba.empty() || img.width <= 0 || img.height <= 0 || dw <= 0 || dh <= 0)
        return;
    float sx = float(img.width) / dw;
    float sy = float(img.height) / dh;
    for (int row = 0; row < dh; ++row)
        for (int col = 0; col < dw; ++col) {
            int ix = std::min(img.width - 1, int(col * sx));
            int iy = std::min(img.height - 1, int(row * sy));
            size_t o = (size_t(iy) * img.width + ix) * 4;
            RGBA c{img.rgba[o], img.rgba[o + 1], img.rgba[o + 2], img.rgba[o + 3]};
            fb.set_pixel(dx + col, dy + row, c);
        }
    images_drawn++;
}

bool ViewRenderer::decode_into(const std::string& zip_path, apk::ApkParser& apk) {
    auto& entry = bitmap_cache_[zip_path];
    if (!entry.rgba.empty()) return true;
    auto bytes = apk.extract_entry_cached(zip_path);
    if (bytes.empty()) return false;
    DecodedImage d;
    if (bytes.size() >= 8 && bytes[0] == 0x89 && bytes[1] == 'P') {
        d = PNGDecoder::decode(bytes);
    } else if (bytes.size() >= 12 && bytes[0] == 'R' && bytes[1] == 'I') {
        d = WebPDecoder::decode(bytes);
    } else if (bytes.size() >= 2 && bytes[0] == 0xFF && bytes[1] == 0xD8) {
        d = JPEGDecoder::decode(bytes);
    }
    if (d.rgba.empty()) return false;
    entry = std::move(d);
    return true;
}

void ViewRenderer::preload_bitmaps(uint32_t root_id, apk::ApkParser& apk) {
    std::function<void(uint32_t)> walk = [&](uint32_t id) {
        ViewShadow::ViewNode* n = views_->find_node(id);
        if (!n) return;
        if (!n->image_drawable_path.empty())
            decode_into(n->image_drawable_path, apk);
        if (!n->bg_drawable_path.empty())
            decode_into(n->bg_drawable_path, apk);
        for (uint32_t cid : n->children) walk(cid);
    };
    walk(root_id);
}

void ViewRenderer::draw_text_into(ViewShadow::ViewNode& n, FrameBuffer& fb,
                                  int left, int top, int w, int h) {
    std::string t = !n.text.empty() ? n.text : n.hint;
    // ── Issue #757: TextView.setAllCaps draw-time law (TextView.java
    // mAllCaps + TransformationMethod): the STORED text stays original
    // (getText() must return what was set); the UPPERCASE applies at DRAW
    // time only — same shape as AOSP's AllCapsTransformationMethod.
    if (n.all_caps && !t.empty()) {
        for (auto& ch : t)
            ch = static_cast<char>(
                std::toupper(static_cast<unsigned char>(ch)));
    }
    if (t.empty()) return;
    // S81: opt-in text-draw trace (visual root-cause workflow §43 LOCATE step)
    static const bool s_text_trace = std::getenv("MINIANDROID_TEXT_TRACE") != nullptr;
    if (s_text_trace) {
        std::cerr << "[S81-TEXT] class=" << n.class_desc << " at(" << left
                  << "," << top << ") wh(" << w << "," << h << ") text=\""
                  << t.substr(0, 60) << "\" vis=" << n.visibility
                  << " maxLines=" << n.max_lines
                  << " ell=" << (int)n.ellipsize_mode
                  << " ifp=" << n.include_font_pad << std::endl;
    }
    float ts = n.text_size_px > 0 ? n.text_size_px : 28.f;
    RGBA col{0, 0, 0, 255};
    if (n.text_color) {
        col = argb(n.text_color);
    } else if (n.class_desc.find("Button;") != std::string::npos &&
               n.class_desc.find("ImageButton;") == std::string::npos) {
        col = RGBA{0xff, 0xff, 0xff, 0xff};  // button label default
    }
    // ── #757 follow-up: AOSP TextView hint-color law (mHintTextColor on
    // the hint runs): when the view is showing its HINT (no text set) and
    // the app called setHintTextColor EXPLICITLY, the hint renders in that
    // color. Provenance-gated (hint_text_color != 0 = an explicit runtime
    // call), so apps that never call it keep the default — no drift.
    if (n.text.empty() && !n.hint.empty() && n.hint_text_color) {
        col = argb(n.hint_text_color);
    }
    TextShaper::Options o;
    o.size_px = ts;
    o.bold = n.text_style_bold;
    TextShaper::Metrics m = TextShaper::instance().metrics(ts, n.text_style_bold);
    auto& sh = TextShaper::instance();

    // ── F-NEW-421 (CONT-101 T5): AOSP TextView Layout draw law ──────────
    // Pre-fix: the text was drawn as ONE line (pen_x = left + padL, tail
    // silently painted past the measured box or clipped only by the walk).
    // AOSP law (TextView.onDraw → Layout.draw):
    //   L4  the text WRAPS at the view's content width (word wrap;
    //       overlong words hard-break);
    //   L3  maxLines caps the visible lines; ellipsize truncates the
    //       visible tail with the … marker (TruncateAt END/START/MIDDLE);
    //   L1  ink never paints outside the view's own bounds (AOSP
    //       ViewGroup.drawChild clips each child to its bounds — the same
    //       law S130 implemented for the walk; enforced here per glyph).
    // G47 includeFontPadding law: first-line above = fm.top when
    // includeFontPadding else fm.ascent (AOSP-signed FontMetrics; for the
    // primary face top == ascent, so the default render is unchanged).
    const int pad_l = n.padding_l, pad_r = n.padding_r;
    float max_w = (float)(w - pad_l - pad_r);
    if (max_w < 1.0f) max_w = 1.0f;

    auto width_of = [&](const std::string& s) -> float {
        return s.empty() ? 0.0f : sh.measure(s, o);
    };
    auto pop_cp = [](std::string& s) {
        if (s.empty()) return;
        size_t i = s.size() - 1;
        while (i > 0 && ((unsigned char)s[i] & 0xC0) == 0x80) --i;
        s.resize(i);
    };
    auto erase_first_cp = [](std::string& s) {
        if (s.empty()) return;
        size_t i = 1;
        while (i < s.size() && ((unsigned char)s[i] & 0xC0) == 0x80) ++i;
        s.erase(0, i);
    };

    // Build wrapped lines: hard breaks on '\n', greedy word wrap, and a
    // char-level hard break for words wider than the content box.
    std::vector<std::string> lines;
    {
        size_t base = 0;
        for (size_t i = 0; i <= t.size(); ++i) {
            if (i == t.size() || t[i] == '\n') {
                std::string para = t.substr(base, i - base);
                base = i + 1;
                if (para.empty()) { lines.push_back(""); continue; }
                std::string line, piece;
                for (size_t j = 0; j <= para.size(); ++j) {
                    if (j == para.size() || para[j] == ' ') {
                        if (!piece.empty()) {
                            float lw = width_of(line);
                            float ww = width_of(piece);
                            float sp = line.empty() ? 0.0f : width_of(" ");
                            if (line.empty() || lw + sp + ww <= max_w) {
                                if (!line.empty()) line += " ";
                                line += piece;
                            } else {
                                lines.push_back(line);
                                line = piece;
                            }
                            piece.clear();
                        }
                        if (j == para.size()) {
                            // trailing space of the paragraph is dropped
                            if (!line.empty() || lines.empty())
                                lines.push_back(line);
                        }
                    } else {
                        piece += para[j];
                        if (width_of(piece) > max_w && piece.size() > 1) {
                            // hard break: the piece alone exceeds the box
                            if (!line.empty()) {
                                lines.push_back(line);
                                line.clear();
                            }
                            lines.push_back(piece);
                            piece.clear();
                        }
                    }
                }
                if (!piece.empty()) {
                    float lw = width_of(line);
                    float ww = width_of(piece);
                    float sp = line.empty() ? 0.0f : width_of(" ");
                    if (line.empty() || lw + sp + ww <= max_w) {
                        if (!line.empty()) line += " ";
                        line += piece;
                    } else {
                        lines.push_back(line);
                        line = piece;
                    }
                }
                if (!line.empty()) lines.push_back(line);
            }
        }
    }

    // maxLines cap + ellipsize (AOSP TruncateAt law).
    const int max_lines = n.max_lines > 0 ? n.max_lines : 1;
    bool truncated = (int)lines.size() > max_lines;
    if (truncated) lines.resize(max_lines);
    if (truncated && !lines.empty() && n.ellipsize_mode != 0) {
        const std::string ell = "\xe2\x80\xa6";  // U+2026 HORIZONTAL ELLIPSIS
        float ew = sh.measure(ell, o);
        std::string& L = lines.back();
        if (n.ellipsize_mode == 1) {  // START: keep the tail
            while (!L.empty() && sh.measure(L, o) + ew > max_w)
                erase_first_cp(L);
            L = ell + L;
        } else if (n.ellipsize_mode == 2) {  // MIDDLE: head … tail
            float avail = max_w - ew;
            std::string head, tail;
            size_t i = 0;
            while (i < L.size()) {
                size_t cl = 1;
                while (i + cl < L.size() &&
                       ((unsigned char)L[i + cl] & 0xC0) == 0x80) ++cl;
                if (sh.measure(head + L.substr(i, cl), o) > avail * 0.5f)
                    break;
                head += L.substr(i, cl);
                i += cl;
            }
            size_t e = L.size();
            while (e > i) {
                size_t cs = e - 1;
                while (cs > i && ((unsigned char)L[cs] & 0xC0) == 0x80) --cs;
                std::string cand = L.substr(cs, e - cs) + tail;
                if (sh.measure(head + cand, o) > avail) break;
                tail = cand;
                e = cs;
            }
            L = head + ell + tail;
        } else {  // END (default) and MARQUEE (static first frame boundary)
            while (!L.empty() && sh.measure(L, o) + ew > max_w) pop_cp(L);
            L += ell;
        }
    }

    if (lines.empty()) lines.push_back("");
    const int nlines = (int)lines.size();

    // Vertical block positioning (G47 includePad law, AOSP-signed metrics).
    fonts::FontMetrics fmm = sh.font_metrics(ts, n.text_style_bold, 0);
    int above = n.include_font_pad ? int(std::lround(-fmm.top))
                                   : int(std::lround(-fmm.ascent));
    int below = n.include_font_pad ? int(std::lround(fmm.bottom))
                                   : int(std::lround(fmm.descent));
    const int line_h = int(std::lround(m.line_height));
    const int block_h = (nlines - 1) * line_h + above + below;

    int g = n.text_gravity ? n.text_gravity : (n.gravity >= 0 ? n.gravity : 0);
    bool is_btn = n.class_desc.find("Button;") != std::string::npos &&
                  n.class_desc.find("ImageButton;") == std::string::npos;
    if (is_btn && !n.text_gravity && n.gravity < 0)
        g = kGravityCenterH | 0x10;  // Android Button default: center both
    int pen_y0;
    if (g & kGravityCenterV || (is_btn && !n.text_gravity && n.gravity < 0))
        pen_y0 = top + (h - block_h) / 2 + above;
    else
        pen_y0 = top + n.padding_t + above;

    // ── Issue #757: TextView.setPaintFlags draw-time law — STRIKE_THRU_
    // TEXT_FLAG (0x10) / UNDERLINE_TEXT_FLAG (0x8) run decorations
    // (Paint.drawText). Strike bar ≈ half the ascent above the baseline;
    // underline sits just below it. Same child-bounds clip as the glyph
    // ink (F-NEW-421 L1). Bar thickness follows the pixel text size.
    auto draw_flag_lines = [&](int x0, int x1, int base_y) {
        if (!(n.paint_flags & 0x10) && !(n.paint_flags & 0x8)) return;
        x0 = std::max(x0, left);
        x1 = std::min(x1, left + w);
        if (x1 <= x0) return;
        const int thick = std::max(1, int(ts / 14.0f));
        if (n.paint_flags & 0x10) {
            const int sy = base_y - std::max(1, above / 2);
            for (int ty = 0; ty < thick; ++ty) {
                if (sy + ty < top || sy + ty >= top + h) break;
                for (int x = x0; x < x1; ++x)
                    fb.set_pixel(x, sy + ty, col);
            }
        }
        if (n.paint_flags & 0x8) {
            const int uy = base_y + 2;
            for (int ty = 0; ty < thick; ++ty) {
                if (uy + ty < top || uy + ty >= top + h) break;
                for (int x = x0; x < x1; ++x)
                    fb.set_pixel(x, uy + ty, col);
            }
        }
    };

    for (int li = 0; li < nlines; ++li) {
        const std::string& L = lines[li];
        if (L.empty()) continue;
        float lw = width_of(L);
        int pen_x = left + pad_l;
        if (g & kGravityCenterH) pen_x = left + (w - (int)lw) / 2;
        else if (g & kGravityRight) pen_x = left + w - (int)lw - pad_r;
        int pen_y = pen_y0 + li * line_h;
        auto runs = sh.shape(L, o);
        if (runs.empty()) {
            stats_.texts_bitmap_fallback++;
            SoftwareCanvas cv(&fb);
            cv.draw_text(L, float(pen_x), float(pen_y), col, nullptr);
            draw_flag_lines(pen_x, pen_x + (int)lw, pen_y);
            continue;
        }
        stats_.texts_shaped++;
        float pen = float(pen_x);
        for (const auto& gr : runs) {
            if (!gr.coverage.empty()) {
                for (unsigned r = 0; r < gr.bmp_h; ++r)
                    for (unsigned c = 0; c < gr.bmp_w; ++c) {
                        uint8_t a = gr.coverage[size_t(r) * gr.bmp_w + c];
                        if (!a) continue;
                        int px = pen + gr.x_offset + gr.bmp_left + int(c);
                        int py = pen_y - gr.bmp_top + int(r);
                        // F-NEW-421 L1: AOSP drawChild child-bounds clip —
                        // ink never paints outside the view's own box.
                        if (px < left || px >= left + w ||
                            py < top || py >= top + h)
                            continue;
                        RGBA pxl = col;
                        pxl.a = a;
                        fb.set_pixel(px, py, pxl);
                    }
            }
            pen += gr.x_advance;
        }
        draw_flag_lines(pen_x, (int)std::lround(pen), pen_y);
    }
}

void ViewRenderer::draw_view(ViewShadow::ViewNode& n, FrameBuffer& fb,
                             const RGBA& window_bg) {
    if (n.visibility != 0) return;  // INVISIBLE(4)/GONE(8) skipped
    // F-NEW-359: AOSP view-scale render law (View.java mTransformationInfo):
    // scaleX/Y scale the rendered view about (pivotX,pivotY); the pivot
    // defaults to the view CENTER until setPivotX/Y overrides (mSetPivotX/Y).
    // The walk is an axis-aligned software raster: the scale applies to THIS
    // view's drawn geometry (background/stroke/gradient/content box) for the
    // duration of the draw only (guard-restored — never compounds across
    // frames). Children keep their laid-out absolute positions (recorded
    // approximation: a scaled container's subtree re-transform is the named
    // frontier; rotation-about-pivot stays the recorded rotation frontier).
    struct GeoGuard {
        ViewShadow::ViewNode& n;
        bool on;
        int x, y, w, h;
        GeoGuard(ViewShadow::ViewNode& nn) : n(nn), on(false), x(0), y(0),
                                             w(0), h(0) {
            on = (n.width > 0 && n.height > 0) &&
                 (n.scale_x != 1.0f || n.scale_y != 1.0f);
            static thread_local const bool f359_diag =
                std::getenv("MINIANDROID_STRCTOR") != nullptr;
            if (f359_diag && (n.scale_x != 1.0f || n.scale_y != 1.0f))
                std::cerr << "[F359] node id=" << n.view_id << " "
                          << n.class_desc << " scale=" << n.scale_x << "/"
                          << n.scale_y << " wh=" << n.width << "x" << n.height
                          << " applied=" << (on ? 1 : 0) << std::endl;
            if (!on) return;
            x = n.x; y = n.y; w = n.width; h = n.height;
            float px = n.pivot_x_set ? n.pivot_x : w / 2.0f;
            float py = n.pivot_y_set ? n.pivot_y : h / 2.0f;
            int nw = std::max(0, int(std::lround(w * n.scale_x)));
            int nh = std::max(0, int(std::lround(h * n.scale_y)));
            n.x += int(std::lround(px * (1.0f - n.scale_x)));
            n.y += int(std::lround(py * (1.0f - n.scale_y)));
            n.width = nw;
            n.height = nh;
        }
        ~GeoGuard() {
            if (!on) return;
            n.x = x; n.y = y; n.width = w; n.height = h;
        }
    } f359_guard(n);
    int w = std::max(0, n.width), h = std::max(0, n.height);

    bool have_bg = false;
    RGBA bg{0, 0, 0, 255};
    if (n.bg_color) { bg = argb(n.bg_color); have_bg = bg.a > 0; }
    else if (n.bg_shape_has_solid) {
        bg = argb(n.bg_shape_solid);
        have_bg = bg.a > 0;  // fully-transparent shape = no visible background
    } else if (n.parent_id == 0) { bg = window_bg; have_bg = true; }

    if (n.bg_shape_has_gradient && w > 0 && h > 0) {
        RGBA g0 = argb(n.bg_shape_grad_start), g1 = argb(n.bg_shape_grad_end);
        double ang = (n.bg_shape_grad_angle % 360) * 3.14159265 / 180.0;
        float cx = w / 2.f, cy = h / 2.f;
        float denom = std::max(1.f, std::abs(w * float(std::cos(ang))) +
                                        std::abs(h * float(std::sin(ang))));
        for (int row = 0; row < h; ++row)
            for (int col = 0; col < w; ++col) {
                float t = 0.5f + 0.5f * ((col - cx) * float(std::cos(ang)) +
                                         (row - cy) * float(std::sin(ang))) / denom;
                t = std::min(1.f, std::max(0.f, t));
                RGBA c{uint8_t(g0.r * (1 - t) + g1.r * t),
                       uint8_t(g0.g * (1 - t) + g1.g * t),
                       uint8_t(g0.b * (1 - t) + g1.b * t),
                       uint8_t(g0.a * (1 - t) + g1.a * t)};
                fb.set_pixel(n.x + col, n.y + row, c);
            }
        stats_.bg_shapes_drawn++;
    } else if (have_bg && n.bg_shape_corner_radius > 0) {
        fill_round_rect(fb, n.x, n.y, w, h, n.bg_shape_corner_radius, bg);
        stats_.bg_shapes_drawn++;
    } else if (have_bg && w > 0 && h > 0) {
        fill_rect(fb, n.x, n.y, w, h, bg);
    }
    if (n.bg_shape_has_stroke && w > 0 && h > 0) {
        RGBA sc = argb(n.bg_shape_stroke_color);
        int sw = std::max(1, int(std::lround(n.bg_shape_stroke_width)));
        fill_rect(fb, n.x, n.y, w, sw, sc);
        fill_rect(fb, n.x, n.y + h - sw, w, sw, sc);
        fill_rect(fb, n.x, n.y, sw, h, sc);
        fill_rect(fb, n.x + w - sw, n.y, sw, h, sc);
    }

    // Button theme fallback: real Android draws a theme-provided button
    // background (framework resources are not shipped inside APKs). When the
    // APK defines none explicitly, approximate the Holo/Material default so
    // buttons remain visible (documented approximation, UNIFIED_007).
    bool is_button = n.class_desc.find("Button;") != std::string::npos &&
                     n.class_desc.find("ImageButton;") == std::string::npos;
    if (is_button && !have_bg && !n.bg_shape_has_solid &&
        !n.bg_shape_has_gradient && n.bg_drawable_path.empty() && w > 0 && h > 0) {
        fill_round_rect(fb, n.x, n.y, w, h, 6.f, RGBA{0x3a, 0x3f, 0x44, 0xff});
        RGBA rim{0x5a, 0x60, 0x66, 0xff};
        for (int i = 0; i < 2 && i < h; ++i)
            fill_rect(fb, n.x, n.y + i, w, 1, rim);
        stats_.bg_shapes_drawn++;
    }
    if (!n.bg_drawable_path.empty()) {
        auto& entry = bitmap_cache_[n.bg_drawable_path];
        if (!entry.rgba.empty()) {
            blit_image(fb, entry, n.x, n.y, w, h, stats_.images_drawn);
            stats_.bg_bitmaps_drawn++;
        }
    }

    stats_.drawn++;

    if (is_image(n) && !n.image_drawable_path.empty()) {
        auto& entry = bitmap_cache_[n.image_drawable_path];
        if (!entry.rgba.empty()) {
            blit_image(fb, entry, n.x + n.padding_l, n.y + n.padding_t,
                       std::max(1, w - n.padding_l - n.padding_r),
                       std::max(1, h - n.padding_t - n.padding_b), stats_.images_drawn);
        }
    }

    if (is_edit_text(n) && w > 0 && h > 0) {
        RGBA line{128, 128, 128, 255};
        fill_rect(fb, n.x + n.padding_l, n.y + h - 2,
                  std::max(1, w - n.padding_l - n.padding_r), 2, line);
    }

    if (!n.anim_frame_rgba.empty() && n.anim_w > 0 && n.anim_h > 0) {
        DecodedImage di;
        di.width = n.anim_w;
        di.height = n.anim_h;
        di.rgba = n.anim_frame_rgba;
        blit_image(fb, di, n.x, n.y, std::min(n.anim_w, std::max(1, w)),
                   std::min(n.anim_h, std::max(1, h)), stats_.images_drawn);
    } else {
        draw_text_into(n, fb, n.x, n.y, w, h);
    }

    for (uint32_t cid : n.children) {
        ViewShadow::ViewNode* c = views_->find_node(cid);
        if (c) draw_view(*c, fb, window_bg);
    }
}

bool ViewRenderer::render_png(uint32_t root_id, const std::string& path,
                              const RGBA& window_bg) {
    ViewShadow::ViewNode* root = views_->find_node(root_id);
    if (!root) return false;
    if (root->width <= 0) layout(root_id);
    // S38/R-NEW-336: env-gated view-tree dump — laid-out bounds + bg + text
    // of every reachable node, to prove where a container background lands
    // and which node a post-click setText actually mutated.
    if (std::getenv("MINIANDROID_VIEWTREE_DUMP") != nullptr) {
        std::function<void(const ViewShadow::ViewNode*, int)> vtree_rec =
            [&](const ViewShadow::ViewNode* n, int depth) {
            for (int i = 0; i < depth; ++i) std::cerr << "  ";
            std::cerr << "[VTREE] id=" << n->view_id << " " << n->class_desc
                      << " x=" << n->x << " y=" << n->y
                      << " w=" << n->width << " h=" << n->height
                      << " bg=0x" << std::hex << n->bg_color << std::dec
                      << " lpw=" << n->lp_width << " lph=" << n->lp_height
                      << " vis=" << n->visibility
                      << " text=\"" << (n->text.size() > 48 ? n->text.substr(0, 48) : n->text)
                      << "\"" << std::endl;
            for (uint32_t cid : n->children) {
                const ViewShadow::ViewNode* c = views_->find_node(cid);
                if (c) vtree_rec(c, depth + 1);
            }
        };
        vtree_rec(root, 0);
    }
    FrameBuffer fb(screen_w_, screen_h_);
    fb.clear(RGBA{255, 255, 255, 255});
    draw_view(*root, fb, window_bg);
    int nonwhite = 0;
    for (int y = 0; y < screen_h_; y += 4)
        for (int x = 0; x < screen_w_; x += 4) {
            RGBA c = fb.get_pixel(x, y);
            if (!(c.r == 255 && c.g == 255 && c.b == 255)) nonwhite++;
        }
    stats_.nonwhite_pixels = nonwhite * 16;
    return PNGWriter::write_png(path, fb);
}

uint32_t ViewRenderer::hit_test(uint32_t root_id, int x, int y) const {
    uint32_t best_clickable = 0, best_any = 0;
    std::function<void(uint32_t)> walk = [&](uint32_t id) {
        ViewShadow::ViewNode* n = views_->find_node(id);
        if (!n || n->visibility != 0) return;
        if (x >= n->x && x < n->x + std::max(1, n->width) && y >= n->y &&
            y < n->y + std::max(1, n->height)) {
            if (!best_any) best_any = id;
            // GOLDEN-02: AOSP View touchability law — a view is a touch
            // target when it is CLICKABLE or LONG_CLICKABLE
            // (View.java: setOnLongClickListener sets LONG_CLICKABLE;
            // onTouchEvent handles press sequences for either flag).
            // The legacy predicate only covered clickable, so a view with
            // ONLY a long-click listener (the AOSP-legal pattern in the
            // EXT-01 fixture) was invisible to hit testing.
            bool clickable = n->clickable || !n->on_click_method.empty() ||
                             n->click_listener_id != 0 ||
                             !n->click_listener_class.empty() ||
                             n->long_click_listener_id != 0;
            if (clickable) best_clickable = id;
            for (uint32_t cid : n->children) walk(cid);
        }
    };
    walk(root_id);
    return best_clickable ? best_clickable : best_any;
}

nlohmann::json ViewRenderer::layout_dump(uint32_t root_id) const {
    std::function<void(uint32_t, nlohmann::json&)> walk = [&](uint32_t id,
                                                              nlohmann::json& out) {
        ViewShadow::ViewNode* n = views_->find_node(id);
        if (!n) {
            out = nullptr;
            return;
        }
        out = {
            {"id", id},
            {"class", n->class_desc},
            {"android_id", n->android_view_id},
            {"x", n->x}, {"y", n->y}, {"w", n->width}, {"h", n->height},
            {"text", n->text},
            {"text_size_px", n->text_size_px},
            {"text_color", n->text_color},
            {"bg_color", n->bg_color},
            {"bg_drawable", n->bg_drawable_path},
            {"image", n->image_drawable_path},
            {"onClick", n->on_click_method},
            {"clickable", n->clickable || !n->on_click_method.empty()},
            {"visibility", n->visibility},
        };
        out["children"] = nlohmann::json::array();
        for (uint32_t cid : n->children) {
            nlohmann::json cj;
            walk(cid, cj);
            out["children"].push_back(cj);
        }
    };
    nlohmann::json out;
    walk(root_id, out);
    return out;
}

}  // namespace renderer
}  // namespace miniandroid
