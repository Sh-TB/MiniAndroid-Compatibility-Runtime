/*
 * UNIFIED_007 — REAL Layout Inflater.
 *
 * Inflates compiled binary layout XML (AXML) from the APK into a real
 * ViewShadow view tree. Everything comes from the APK itself:
 *   - layout XML:            res/layout/<name>.xml   (found via ARSC)
 *   - strings/colors/dimens: resources.arsc
 *   - drawables:             res/drawable-xxx/name.ext  (extracted from APK)
 *   - styles/themes:         resources.arsc complex entries
 *
 * No JSON sidecars, no manual caches — the exact anti-pattern UNIFIED_007
 * forbids. This module replaces layout_cache.json inflation.
 */

#ifndef MINIANDROID_LAYOUT_INFLATER_H
#define MINIANDROID_LAYOUT_INFLATER_H

#include <string>
#include <map>
#include <vector>
#include <functional>
#include <unordered_map>
#include <climits>   // M3 FIX-M3-002: INT_MIN sentinels for style-bag layout params

#include "res_value.h"  // S16 #767: the value model (ArscParser is held by
                       // reference — forward-declared below)
#include "res_id.h"     // S16 #767: DensityContext (L5 census miss —
                       // apply_style_item's density context member)
#include "axml_parser.h"
#include "attribute_set_store.h"  // F-C4-617: XmlAttrRecord for the onInflate hook
#include "../framework/view_ancestry.h"  // G12 FIX-G12-001: framework ancestry law
#include "shadow_view.h"
#include "../apk/apk_parser.h"

namespace miniandroid {
namespace resources {

class ArscParser;   // S16 #767 (fwd): reference member only

// Virtual device metrics for dp→px (Pixel-1-like: 1080×1920 @ 420dpi)
struct DeviceMetrics {
    int screen_width = 1080;
    int screen_height = 1920;
    float density = 2.625f;   // px per dp
    float scale_fonts = 1.0f; // user font scale
};

struct InflateStats {
    int elements_total = 0;
    int views_created = 0;
    int strings_resolved = 0;
    int colors_resolved = 0;
    int dimens_resolved = 0;
    int drawables_resolved = 0;
    int styles_applied = 0;
    int framework_styles_applied = 0;  // F-NEW-454: fw-package style bags walked
    int includes_expanded = 0;
    int ids_overridden = 0;   // F-C4-603 (W12): <include android:id=...> root overrides
    int ids_resolved = 0;
    int unresolved_refs = 0;
    int theme_attrs_resolved = 0;      // S68 W2: ?attr resolved via theme
    int unresolved_theme_attrs = 0;    // S68 W2: unresolvable ?attr (reported)
    int ctor_failures = 0;             // GP S224 (#583): DEX-present ctor failures
    int def_style_applied = 0;         // S124: defStyleAttr tier bags applied
    int theme_overlays_pushed = 0;     // S124: android:theme subtree overlays
    std::vector<std::string> warnings;
    std::string to_json() const;
};

// ── R-NEW-442 (S132): shared path-law helpers (definitions live in
// vector_inflater.cpp; used by both the vector law and the SVG-asset law).
struct VMat {
    float a = 1, b = 0, c = 0, d = 1, e = 0, f = 0;
    void map(float x, float y, float& ox, float& oy) const {
        ox = a * x + c * y + e;
        oy = b * x + d * y + f;
    }
    void pre_concat(const VMat& r);   // this = this ∘ r
};
bool parse_floats(const std::string& s, size_t& pos, float& out);
void flatten_path_data(const std::string& d, const VMat& m,
                       std::vector<std::vector<std::pair<float, float>>>& contours);

class LayoutInflater {
public:
    LayoutInflater(ArscParser& arsc, apk::ApkParser& apk, const std::string& apk_path,
                   const DeviceMetrics& metrics = DeviceMetrics{});

    // Inflate layout by resource id (e.g. 0x7f030000 from setContentView).
    // Returns root view_id (0 on failure).
    // G11 FIX-G11-002 (AOSP LayoutInflater.inflate law): parent_view_id lets
    // LayoutInflater.inflate(resId, root[, attachToRoot]) attach the inflated
    // tree INTO an existing view (app constructors inflate their own
    // children this way — CalculatorDisplay.<init>). parent 0 = window path.
    uint32_t inflate_layout_resid(framework::ViewShadow* views, uint32_t layout_resid,
                                  InflateStats& stats, uint32_t parent_view_id = 0);

    // Inflate layout by name ("act_gmdice").
    uint32_t inflate_layout_by_name(framework::ViewShadow* views, const std::string& name,
                                    InflateStats& stats);

    // Resolve a drawable resource id → APK entry path ("" if not resolvable)
    std::string drawable_path_for_resid(uint32_t resid);
    // Resolve drawable by name
    std::string drawable_path_for_name(const std::string& name);
    // G04 §4: canonical selection that ALSO reports the SELECTED config
    // density (raw ResTable_config form: 0=unset→DENSITY_DEFAULT 160,
    // 0xFFFF=DENSITY_NONE → caller must not scale). Single implementation
    // of the density-bucket law; the plain-path variants delegate here.
    std::string drawable_file_for_resid(uint32_t resid, uint16_t* out_density);
    std::string drawable_file_for_name(const std::string& name, uint16_t* out_density);

    // Measure + layout pass: compute real geometry for the tree under root.
    // Fills node x/y/width/height (+padding) — the renderer uses these.
    void measure_layout(framework::ViewShadow* views, uint32_t root_id);

    const DeviceMetrics& metrics() const { return metrics_; }

    // G10 FIX-G10-002 (AOSP class-hierarchy law): container behavior
    // (LinearLayout/FrameLayout/RelativeLayout measure+layout semantics)
    // follows the RESOLVED SUPERCLASS CHAIN of the view's class, not the
    // leaf class-name substring. App-defined subclasses (CalculatorDisplay
    // extends LinearLayout) and framework containers (ViewSwitcher extends
    // FrameLayout) must classify by their real ancestors. The executor
    // wires its DEX-backed is_subclass_of here; without it the inflater
    // falls back to the legacy substring law (keeps law-test harnesses
    // that drive the inflater standalone green).
    void set_is_a(std::function<bool(const std::string&, const std::string&)> fn) {
        is_a_ = std::move(fn);
    }
    bool is_a(const std::string& class_desc, const std::string& ancestor) const {
        if (is_a_) return is_a_(class_desc, ancestor);
        // G12 FIX-G12-001: framework ancestry law before the legacy
        // substring fallback (TableRow extends LinearLayout — the substring
        // test called it a leaf and measured 0x0 rows).
        if (framework::framework_is_subclass(class_desc, ancestor)) return true;
        // legacy fallback: descriptor-substring containment
        return !ancestor.empty() && class_desc.find(ancestor) != std::string::npos;
    }

    // G11 FIX-G11-001: descriptor gate for the constructor hook — true when
    // the descriptor does not belong to a framework/library package.
    static bool is_app_class_descriptor(const std::string& class_desc);

    // after inflate, call this to register android:onClick handlers on nodes
    std::unordered_map<uint32_t, std::string> onClick_handlers;

    // ── G11 FIX-G11-001 (AOSP LayoutInflater.createView law) ────────────
    // A fully-qualified app-class XML tag (<org.debian.eugen…CalculatorKeypad/>)
    // is an INSTANTIATION: the runtime must execute the class's REAL DEX
    // constructor <init>(Context, AttributeSet)/(Context) so the app-side
    // hierarchy built inside it (LayoutInflater.inflate(res, this), addView,
    // findViewById) exists. The resources layer cannot depend on the dex
    // layer, so the executor installs this hook (same law as set_is_a).
    // Hook returns true when a constructor executed (class found in app DEX).
    using CustomViewCtorHook =
        std::function<bool(uint32_t view_id, const std::string& class_desc,
                           const std::vector<AxmlAttribute>& xml_attrs)>;
    void set_custom_view_ctor_hook(CustomViewCtorHook fn) {
        custom_view_ctor_hook_ = std::move(fn);
    }
    const CustomViewCtorHook& custom_view_ctor_hook() const {
        return custom_view_ctor_hook_;
    }

    // MASTER CAMPAIGN FIX (F10 real-DEX onMeasure): the executor installs
    // this hook (same law as the ctor hook — resources layer cannot depend
    // on the dex layer). The measure pass calls it for a leaf node whose
    // DEX chain overrides onMeasure; the hook executes the REAL bytecode
    // and returns the setMeasuredDimension write-back.
    using CustomViewMeasureHook =
        std::function<bool(uint32_t view_id, int wspec, int hspec,
                           int& out_w, int& out_h)>;
    void set_custom_view_measure_hook(CustomViewMeasureHook fn) {
        custom_view_measure_hook_ = std::move(fn);
    }
    const CustomViewMeasureHook& custom_view_measure_hook() const {
        return custom_view_measure_hook_;
    }

    // ── SECONDARY CAMPAIGN V4 (generic-tag DEX-existence law) ─────────
    // Unknown short XML tags must not silently degrade to a generic
    // Landroid/view/View; leaf. The executor installs this hook (same
    // law as the ctor/measure hooks — resources cannot depend on dex)
    // answering "does this descriptor exist in the APK DEX"; inflation
    // resolves unknown tags against the platform package candidates and
    // records honest evidence when nothing matches.
    using DexClassExistsHook = std::function<bool(const std::string& desc)>;
    void set_dex_class_exists_hook(DexClassExistsHook fn) {
        dex_class_exists_hook_ = std::move(fn);
    }
    const DexClassExistsHook& dex_class_exists_hook() const {
        return dex_class_exists_hook_;
    }
    // ── F-NEW-339: the XML <fragment> short-tag law ─────────────────
    // AOSP FragmentLayoutInflaterFactory: <fragment android:name="…">
    // instantiates the named fragment through the FragmentFactory and
    // attaches it with the XML id + tag; the tag's view node is the
    // container. The engine owns the DEX lifecycle; the inflater only
    // reports (view_id, class, tag, xml_id) after the element's attrs
    // (id included) were applied. Unset → the V4-TAG generic-View
    // degradation continues (honest evidence, never silent).
    // F-C4-617 (W15): the hook now also carries the element's OWN XML
    // attr records (resid-typed) so the engine can dispatch the REAL
    // onInflate(Context, AttributeSet, Bundle) — the AOSP
    // FragmentLayoutInflaterFactory law (NavHostFragment reads
    // app:navGraph here). Resources-layer XmlAttrRecord carries no DEX
    // dependency (resource ids + typed values only).
    using FragmentTagHook = std::function<void(
        uint32_t view_id, const std::string& frag_class_desc,
        const std::string& tag, int32_t xml_id,
        const std::vector<XmlAttrRecord>& xml_attrs)>;
    void set_fragment_tag_hook(FragmentTagHook fn) {
        fragment_tag_hook_ = std::move(fn);
    }
    // F-C4-617 helper: AxmlAttribute → XmlAttrRecord conversion (same
    // shape the F-NEW-309 hook uses at the executor boundary).
    static std::vector<XmlAttrRecord> to_attr_records(
        const std::vector<AxmlAttribute>& attrs);
    // ── F-NEW-309 (AOSP ViewGroup.generateLayoutParams law) ──────────
    // At XML inflation the PARENT container generates each child's
    // LayoutParams (ViewGroup.LayoutParams generateLayoutParams(
    // AttributeSet) — the child's own attrs). For a DEX-defined parent the
    // generated class is the parent's OWN LayoutParams subclass
    // constructed by its real DEX (Context, AttributeSet) ctor — the
    // android:layout_gravity resolution solitaire's DrawerLayout$g runs.
    // The resources layer cannot depend on the dex layer, so the executor
    // installs this hook (same Factory law as the ctor/measure hooks).
    // Returns the generated heap object id, 0 = law not applicable (the
    // AOSP ViewGroup default then stands).
    using GenerateChildLpHook =
        std::function<uint32_t(uint32_t child_view_id,
                               const std::string& parent_class_desc,
                               const std::vector<AxmlAttribute>& xml_attrs,
                               uint32_t parent_view_id)>;
    void set_generate_child_lp_hook(GenerateChildLpHook fn) {
        generate_child_lp_hook_ = std::move(fn);
    }
    const GenerateChildLpHook& generate_child_lp_hook() const {
        return generate_child_lp_hook_;
    }

    // S82-GFX F-NEW-158: exposed — the render stage resolves programmatic
    // setBackgroundResource(resid) shape drawables through the SAME
    // inflate-time parse the XML layout path uses (one parse law).
    void apply_shape_background(framework::ViewShadow::ViewNode& node,
                                const std::string& xml_path, InflateStats& stats);

    // S83-GFX-BASE §14: VectorDrawable <vector> inflation — parses the XML
    // (viewport, groups with transform composition, path pathData flattened
    // through the composed matrix) into node.bg_vector. Called by
    // apply_shape_background when the drawable root is <vector>.
    void apply_vector_background(framework::ViewShadow::ViewNode& node,
                                 const std::string& xml_path, InflateStats& stats);

    // ── R-NEW-442 (S132 Wave-2): SVG-ASSET law ─────────────────────────
    // Telegram SvgHelper family loads PLAIN-TEXT .svg assets through the
    // drawable slot (res/*.svg entries). The runtime already owns the SVG
    // path grammar (PathParser/PathEvaluator laws in vector_inflater.cpp)
    // and the scanline fill — this adapter adds only the text-XML reader
    // for the MEASURED Telegram feature subset (50 files: <path>/<circle>/
    // <rect>/<ellipse>; zero gradients/masks/clips/strokes) and reuses
    // flatten_path_data + the bg_vector paint law. Reuse decision recorded
    // in reuse_registry: nanoSVG (4k LOC parser+rasterizer, frozen upstream)
    // would duplicate both existing laws for the same measured subset.
    bool apply_svg_background(framework::ViewShadow::ViewNode& node,
                              const std::string& svg_path,
                              InflateStats& stats);

    // S83-B2 §14: LayerDrawable <layer-list> inflation — AOSP
    // LayerDrawable.inflate: items in DOCUMENT ORDER render bottom→top;
    // each <item> carries android:drawable (ref) OR an inline child
    // drawable (<shape>), plus optional left/top/right/bottom insets.
    // Parses into node.bg_layers; draw walk paints via the per-kind laws.
    void apply_layer_list_background(framework::ViewShadow::ViewNode& node,
                                     const std::string& xml_path,
                                     InflateStats& stats);

    // ── R-NEW-440 (S132): ONE CANONICAL MEASURE LAW ────────────────────
    // AOSP View.measure dispatches the node's own measure law (ViewGroup
    // containers run THEIR law incl. child negotiation). The runtime
    // models the framework container laws ONCE, in measure_layout
    // (ConstraintLayout anchors F-148, LinearLayout weights G04 §9,
    // TableLayout rows G12, RelativeLayout FIX-MEASURE-002). The engine's
    // DEX measure bridge (real container onMeasure calling child.measure)
    // delegates CONTAINER subtrees here so the SAME canonical law sizes
    // them — instead of the engine's primitive spec fallback that knows
    // no anchors/weights (opencalculator v53: SlidingUpPanelLayout's real
    // DEX onMeasure measured its ConstraintLayout child through the
    // primitive law → TableLayout 0dp collapsed → 34 buttons 0x0).
    // Decodes Android MeasureSpec words (mode in the top 2 bits) and runs
    // the canonical law for the subtree rooted at vid. Returns false when
    // the node is unknown (caller keeps its own default law).
    bool measure_view_spec(framework::ViewShadow* views, uint32_t vid,
                           int wspec_word, int hspec_word,
                           int& out_w, int& out_h);

    // S17 (AUD-54): element-level inflation is a PUBLIC entry point — the
    // #632 focused-law battery (s17_focus_laws_test) drives real AxmlElements
    // through the decode layer without a packaged APK. Implementation and
    // behavior unchanged; only the access moved from private.
    uint32_t inflate_element(framework::ViewShadow* views, const AxmlElement& el,
                             uint32_t parent_view_id, InflateStats& stats);

private:
    // G04 §8: drawable intrinsic-size probe cache (path → natural dims;
    // {-1,-1} = probe failed — never retried, honest 48dp fallback applies).
    std::map<std::string, std::pair<int,int>> image_probe_cache_;
    bool image_intrinsic_size(const std::string& path, uint16_t sel_density,
                              int* out_w, int* out_h);
    struct Attrs {
        int  id_resid = 0;
        int  layout_width = -2;   // -1 match, -2 wrap, >0 px
        int  layout_height = -2;
        bool width_set = false, height_set = false;
        bool weight_set = false;  // M3 FIX-M3-002: direct layout_weight present
        bool margin_set = false;  // M3 FIX-M3-002: any direct layout_margin*
        // M3 FIX-M3-002: style-bag layout params (style= > theme, direct
        // XML attr > style). INT_MIN/-1 = "absent from every bag".
        int  style_layout_width = INT_MIN;
        int  style_layout_height = INT_MIN;
        int  style_layout_weight = -1;   // ×1000 scale, -1 = absent
        int  style_margin_all = INT_MIN; // layout_margin px (all edges)
        int  ml = 0, mt = 0, mr = 0, mb = 0;
        int  pl = 0, pt = 0, pr = 0, pb = 0;
        // F-142b: android:maxWidth/maxHeight (px) + adjustViewBounds —
        // AOSP ImageView.java onMeasure measure-cap contract (XML path).
        int  max_w = 0, max_h = 0;
        bool adjust_view_bounds = false;
        int  orientation = -1;
        int  gravity = -1;        // android:gravity (container content gravity)
        int  layout_gravity = -1; // child gravity inside parent
        int  layout_weight = 0;
        // F-S231-B (#585 §5): GridView column contract (AOSP GridView.java
        // AbsListView spinner/abslist attrs). numColumns=-1 = AUTO_FIT
        // (default); UNSET sentinel = 0 so the node can distinguish "no
        // attribute seen" from an explicit AUTO_FIT.
        int  grid_num_columns = 0;
        int  grid_column_width = 0;
        int  grid_v_spacing = 0;
        int  grid_h_spacing = 0;
        int  grid_stretch_mode = 0; // 0 none / 1 columnWidth / 2 spacingWidth / 3 uniform
        // ── LAYOUT-GEOMETRY-002 (#713): TableLayout column-law inputs
        // (AOSP TableRow.java:95-99 span parse + TableLayout.java column
        // passes). layout_column uses -1 as the AOSP UNDEFINED sentinel.
        int  layout_span = 1;
        int  layout_column = -1;
        bool tl_stretch_all = false;              // stretchColumns="*"
        std::vector<int> tl_stretch, tl_shrink, tl_collapse;
        // LAYOUT-PIPE-001 (#606 D-wave): real GridLayout cells + RTL params.
        int  gl_row = -1, gl_col = -1;                  // layout_row / layout_column
        int  gl_row_span = 1, gl_col_span = 1;          // layout_rowSpan / layout_columnSpan
        int  gl_col_count = -1, gl_row_count = -1;      // columnCount / rowCount (-1 UNDEFINED)
        int  layout_dir = 2;                            // 0 ltr / 1 rtl / 2 inherit / 3 locale
        bool rel_right_of_is_end = false, rel_left_of_is_start = false;
        bool rel_align_parent_right_is_end = false;
        bool rel_align_parent_left_is_start = false;
        bool rel_align_right_is_end = false, rel_align_left_is_start = false;
        std::string text, hint;
        float text_size_px = 0;
        uint32_t text_color = 0;
        int  text_style = 0;      // bit0 bold, bit1 italic
        std::string font_family;  // G32: android:fontFamily (raw string)
        // G46/GOLDEN-03 §8: TextAppearance textSize, ALREADY converted to px
        // through the canonical TypedValue law (complexToDimensionPixelSize —
        // 22sp → 58px at density 2.625).
        float appearance_text_size_px = 0;
        bool  appearance_resolved = false;
        // G47: android:lineSpacingMultiplier / lineSpacingExtra /
        // elegantTextHeight / includeFontPadding (TextView defaults).
        float line_spacing_mult = 1.0f;
        float line_spacing_add_px = 0.0f;
        bool include_font_pad = true;
        bool elegant_text_height = false;
        uint32_t bg_color = 0;    // resolved ARGB (opaque)
        std::string bg_drawable;  // APK path
        std::string src_drawable; // APK path (ImageView)
        // G04 §4: SELECTED config density (raw form) for the file-backed
        // drawables above — drives the BitmapFactory inDensity→inTargetDensity
        // scaling law at draw and intrinsic-size measurement.
        uint16_t bg_drawable_density = 0;
        uint16_t src_drawable_density = 0;
        std::string onClick;      // handler method name
        int  visibility = 0;      // 0 visible, 4 invisible, 8 gone
        // S83-GFX-BASE §19: android:scaleType ordinal (AOSP ScaleType order)
        int  scale_type = 3;      // FIT_CENTER = AOSP default
        bool clickable = false;
        int  num_lines = -1;
        bool single_line = false;
        // MG-073 (S98): android:ellipsize — TextUtils.TruncateAt ordinal.
        int  ellipsize = 0;
        // ── F-NEW-448 (CONT-111): android:minWidth/minHeight ────────────────
        // INT_MIN = unset sentinel. The element-attr loop writes min_w/min_h
        // directly; the style/theme bag (apply_style_item, attr keys
        // 0x01010150/0x01010151) writes the style slots under the
        // first-writer-wins guard; the commit resolves
        // element > style-bag > 0 (AOSP ApplyStyle precedence).
        int  min_w = INT_MIN, min_h = INT_MIN;
        int  style_min_w = INT_MIN, style_min_h = INT_MIN;
        int  padding_all = 0;
        int  elevation_px = 0;
        bool weight_sum_valid = false;
        float weight_sum = 0;
        std::string style_name;   // resolved style for evidence
        // FIX-2c: RelativeLayout sibling-dependency rules (referenced id names)
        std::string rel_below, rel_above, rel_right_of, rel_left_of;
        // MASTER-2 FIX-MEASURE-002: ALIGN_* edge-alignment family (distinct
        // semantics from toLeftOf/toRightOf) + alignParentLeft/Right flags.
        std::string rel_align_left, rel_align_right, rel_align_top, rel_align_bottom;
        bool rel_align_parent_left = false, rel_align_parent_right = false;
        bool rel_align_parent_top = false, rel_align_parent_bottom = false;
        bool rel_center_in_parent = false, rel_center_horizontal = false;
        bool rel_center_vertical = false;
        // F-148 (S72-W4): ConstraintLayout.LayoutParams anchor family.
        // cl_*_to = anchor target (sibling id NAME, or the literal
        // "parent" sentinel); cl_*_edge = which EDGE of the target the
        // child edge binds to (1 = target LEFT/TOP, 2 = target
        // RIGHT/BOTTOM). start/end map onto left/right (LTR law; RTL
        // mapping is a recorded future family). Biases default 0.5 per
        // AOSP ConstraintLayout.LayoutParams.
        std::string cl_left_to, cl_right_to, cl_top_to, cl_bottom_to;
        int cl_left_edge = 0, cl_right_edge = 0;
        int cl_top_edge = 0, cl_bottom_edge = 0;
        float cl_bias_x = 0.5f, cl_bias_y = 0.5f;
        // F-NEW-329: Guideline position family (AOSP Guideline.java).
        // percent/begin/end resolve the guideline's fixed offset inside the
        // parent ConstraintLayout's content box; orientation 0 = HORIZONTAL
        // (fixes Y), 1 = VERTICAL (fixes X). INT_MIN = unset for begin/end,
        // negative percent = unset.
        float cl_guide_percent = -1.0f;
        int cl_guide_begin = INT_MIN, cl_guide_end = INT_MIN;
        // applied style values
        bool from_style_text_size = false;
        uint32_t style_text_color = 0;
        float style_text_size_px = 0;
        // S124 THEME-BASE: bag-tier guards — the defStyleAttr tier may fill a
        // slot ONLY when neither an explicit style= bag nor a previous bag
        // wrote it (AOSP ApplyStyle priority: XML > style= > defStyleAttr).
        bool from_style_bg = false;
        bool from_style_padding = false;
        bool from_style_text_style = false;
    };

    // S17 (AUD-54): element-level inflation is a PUBLIC entry point — the
    // #632 focused-law battery (s17_focus_laws_test) drives real AxmlElements
    // through the decode layer without a packaged APK. Implementation and
    // behavior unchanged; only the access moved from private.
    void apply_element_attrs(framework::ViewShadow::ViewNode& node,
                             const AxmlElement& el, Attrs& a, InflateStats& stats);
    // F-053 (M9): GradientDrawable <shape> law — parse the bg .xml drawable
    // ONCE at inflate time into the node's bg_shape_* fields (AOSP
    // GradientDrawable.inflate). No-op when the XML root is not <shape>
    // (selectors keep the draw-time parse_state_list law).
    // Declaration lives in the PUBLIC section (S82-GFX F-NEW-158: the
    // render stage reuses this one parse law for programmatic bg resids).
    void apply_style(framework::ViewShadow::ViewNode& node, Attrs& a,
                     uint32_t style_resid, InflateStats& stats);
    void apply_style_by_name(framework::ViewShadow::ViewNode& node, Attrs& a,
                             const std::string& style_name, InflateStats& stats);

    // attribute value helpers
    enum class RefKind { NONE, STRING, COLOR, DIMEN, DRAWABLE, LAYOUT, STYLE, ID, BOOL, INTEGER };
    struct ParsedRef {
        RefKind kind = RefKind::NONE;
        std::string name;      // e.g. "app_name"
        std::string literal;   // raw literal if not a ref
        bool is_ref = false;
    };
    static ParsedRef parse_ref(const std::string& v);
    std::string resolve_string_ref(const std::string& name, InflateStats& stats);
    uint32_t resolve_color(const std::string& v, InflateStats& stats);   // @color or #hex or literal
    int      resolve_dimen_px(const std::string& v, InflateStats& stats); // @dimen or "Ndp"/"Nsp"/"Npx"
    int      parse_dim_attr(const AxmlAttribute* attr, InflateStats& stats); // typed or raw dim
    uint32_t parse_color_attr(const AxmlAttribute* attr, InflateStats& stats);
    int      resolve_size_or_match(const AxmlAttribute* attr, InflateStats& stats); // -1/-2/px
    uint32_t resolve_id_attr(const AxmlAttribute* attr, InflateStats& stats);
    static uint32_t parse_hex_color(const std::string& s);

    // ── GOLDEN-03 §8/§9 ─────────────────────────────────────────────────
    // §9: the ONE TypedValue conversion context for this inflater.
    DensityContext density_context() const;
    // §8: apply ONE style-bag item selected by its AOSP attribute KEY
    // (ResTable_map law) — textSize/textColor with reference dereferencing.
    // Returns true when the item was applied (counted in stats).
    bool apply_style_item(Attrs& a, uint32_t attr_key, const ResValue& item,
                          InflateStats& stats);
    // §8/G46: textAppearance resolution — generic app-style bags via the
    // canonical bag resolver (parent inheritance included) + the byte-verified
    // framework TextAppearance table. Returns false when unresolvable.
    bool resolve_text_appearance(uint32_t style_resid, Attrs& a, InflateStats& stats);

    static std::string class_to_descriptor(const std::string& xml_name);
    static int gravity_bits(const std::string& s);
    std::string find_apk_file(const std::string& type, const std::string& name);

    ArscParser& arsc_;
    apk::ApkParser& apk_;
    std::string apk_path_;
    DeviceMetrics metrics_;
    // G10 FIX-G10-002: DEX-backed superclass-chain classifier (may be null)
    std::function<bool(const std::string&, const std::string&)> is_a_;
    // G11 FIX-G11-001: DEX constructor-execution bridge (may be unset —
    // standalone law-test harnesses drive the inflater without the engine).
    CustomViewCtorHook custom_view_ctor_hook_;
    CustomViewMeasureHook custom_view_measure_hook_;
    DexClassExistsHook dex_class_exists_hook_;
    FragmentTagHook fragment_tag_hook_;
    GenerateChildLpHook generate_child_lp_hook_;
    // FIX-2c: id → key-name map (lazily built from resources.arsc) used to
    // name compiled android:id references and bind RelativeLayout rules.
    std::map<uint32_t, std::string> id_names_;
    std::vector<std::string> apk_entries_;  // cached entry list
    int pending_id_counter_ = 0;

    // ── R-NEW-440: canonical measure law plumbing ──────────────────────
    // AOSP MeasureSpec model shared by measure_layout and measure_view_spec.
    enum MeasureMode { MS_UNSPEC = 0, MS_EXACTLY = 1, MS_AT_MOST = 2 };
    struct MeasureSpec2 {
        int size = 0;
        MeasureMode mode = MS_UNSPEC;
    };
    // M3 §7 memo key: (view, incoming specs) — the pure-function law.
    struct M3MemoKey {
        uint32_t vid;
        int w_size, w_mode, h_size, h_mode;
        bool operator<(const M3MemoKey& o) const {
            if (vid != o.vid) return vid < o.vid;
            if (w_size != o.w_size) return w_size < o.w_size;
            if (w_mode != o.w_mode) return w_mode < o.w_mode;
            if (h_size != o.h_size) return h_size < o.h_size;
            return h_mode < o.h_mode;
        }
    };
    std::map<M3MemoKey, std::pair<int, int>> m3_measure_memo_;
    // ── LAYOUT-PIPE-001 (#606 D-wave): AOSP GridLayout cell resolution ──
    // validateLayoutParams law: explicit (row,col) win; auto children fill
    // row-major with a cursor that wraps at the minor COUNT (count =
    // max(definedCount, maxIndex+span) per Axis.getCount); resolved cells
    // are written back to grid_row/grid_col like AOSP setCellGroup.
    void gl_resolve_cells(framework::ViewShadow* views,
                          framework::ViewShadow::ViewNode* n,
                          const std::vector<uint32_t>& kids,
                          int& cols, int& rows);
    // Raw measure law (the former measure_layout lambda, promoted) + the
    // memo wrapper every call site routes through.
    std::pair<int, int> measure_node_raw(framework::ViewShadow* views,
                                         uint32_t vid, const MeasureSpec2& sw,
                                         const MeasureSpec2& sh, int depth);
    std::pair<int, int> measure_node(framework::ViewShadow* views,
                                     uint32_t vid, const MeasureSpec2& sw,
                                     const MeasureSpec2& sh, int depth);
};

// ── CONT-47 T7: native-only measure re-entrancy guard (thread-local).
// The engine's F-NEW-496 no-write-back fallback takes over with the NATIVE
// class law (measure_view_spec). Without this guard the re-entry hits the
// DEX-override branch again (the same hook that just failed) and the
// guarded inner fallback answers the plain specSize — the takeover
// circularly reproduces the answer it was replacing (telegram ba0; dialog
// evidence). With the flag set, measure_node_raw SKIPS the DEX-override
// branch for that call and answers via the native container/leaf laws
// (the shaped-text TextView law).
void set_native_measure_only(bool v);
bool native_measure_only();

} // namespace resources
} // namespace miniandroid

#endif // MINIANDROID_LAYOUT_INFLATER_H
