/*
 * UNIFIED_007 — Real Layout Inflater implementation.
 */
#include "layout_inflater.h"
#include "resource_runtime.h"  // S68 W2: ?attr/theme resolution service
#include <unordered_set>

#include "../fonts/text_shaper.h"
#include "../renderer/software_renderer.h"  // G04 §8: header-only image size probe
#include "res_config.h"                     // G04 §4: device density law
#include <algorithm>
#include <cmath>
#include <cstring>
#include <cstdio>
#include <cstdlib>
#include <cctype>
#include <functional>
#include <set>
#include <iostream>
// S14 G4 (IWYU): direct narrow shadow includes — was transitive via carriers
#include "shadow_activity.h"
#include "shadow_view.h"

namespace miniandroid {
namespace resources {

// ---------------------------------------------------------------------------
// helpers
// ---------------------------------------------------------------------------
static inline uint32_t li_parse_hex_color(const std::string& s) {
    // formats: #AARRGGBB, #RRGGBB, #ARGB, #RGB
    std::string h = s;
    if (h.empty() || h[0] != '#') return 0;
    h = h.substr(1);
    auto hexval = [](char c) -> uint32_t {
        if (c >= '0' && c <= '9') return c - '0';
        if (c >= 'a' && c <= 'f') return c - 'a' + 10;
        if (c >= 'A' && c <= 'F') return c - 'A' + 10;
        return 0;
    };
    if (h.size() == 6) {
        return 0xFF000000u | (hexval(h[0]) << 20) | (hexval(h[1]) << 16) |
               (hexval(h[2]) << 12) | (hexval(h[3]) << 8) |
               (hexval(h[4]) << 4) | hexval(h[5]);
    }
    if (h.size() == 8) {
        return (hexval(h[0]) << 28) | (hexval(h[1]) << 24) | (hexval(h[2]) << 20) |
               (hexval(h[3]) << 16) | (hexval(h[4]) << 12) | (hexval(h[5]) << 8) |
               (hexval(h[6]) << 4) | hexval(h[7]);
    }
    if (h.size() == 3) {
        return 0xFF000000u | (hexval(h[0]) << 20) | (hexval(h[0]) << 16) |
               (hexval(h[1]) << 12) | (hexval(h[1]) << 8) |
               (hexval(h[2]) << 4) | hexval(h[2]);
    }
    if (h.size() == 4) {
        return (hexval(h[0]) << 28) | (hexval(h[0]) << 24) | (hexval(h[1]) << 20) |
               (hexval(h[1]) << 16) | (hexval(h[2]) << 12) | (hexval(h[2]) << 8) |
               (hexval(h[3]) << 4) | hexval(h[3]);
    }
    return 0;
}

LayoutInflater::ParsedRef LayoutInflater::parse_ref(const std::string& v) {
    ParsedRef out;
    if (v.empty()) return out;
    if (v[0] == '@') {
        out.is_ref = true;
        std::string body = v.substr(1);
        if (body.compare(0, 8, "android:") == 0) body = body.substr(8);
        size_t slash = body.find('/');
        if (slash != std::string::npos) {
            std::string kind = body.substr(0, slash);
            out.name = body.substr(slash + 1);
            if (kind == "string") out.kind = RefKind::STRING;
            else if (kind == "color" || kind == "colors") out.kind = RefKind::COLOR;
            else if (kind == "dimen") out.kind = RefKind::DIMEN;
            else if (kind == "drawable" || kind == "mipmap") out.kind = RefKind::DRAWABLE;
            else if (kind == "layout") out.kind = RefKind::LAYOUT;
            else if (kind == "style") out.kind = RefKind::STYLE;
            else if (kind == "id") out.kind = RefKind::ID;
            else if (kind == "bool") out.kind = RefKind::BOOL;
            else if (kind == "integer") out.kind = RefKind::INTEGER;
        } else {
            out.name = body;
        }
        // "+id" form
        if (out.name.compare(0, 1, "+") == 0) out.name = out.name.substr(1);
    } else {
        out.literal = v;
    }
    return out;
}

uint32_t LayoutInflater::parse_hex_color(const std::string& s) {
    return li_parse_hex_color(s);
}

int LayoutInflater::gravity_bits(const std::string& s) {
    // GP-LAYOUT-001 (issue #582): the substring matcher collapsed axis-
    // specific tokens — has("fill") matched "fill_horizontal"/"fill_vertical"
    // and set BOTH fill bits (0x77) for each; has("center") relies on the
    // ordering of the following corrections; start/end carried no relative
    // flag. Tokenize on '|' + whitespace and map EXACT tokens instead.
    // AOSP Gravity: LEFT=0x3 RIGHT=0x5 CENTER_HORIZONTAL=0x1
    //               CENTER_VERTICAL=0x10 FILL_HORIZONTAL=0x7
    //               FILL_VERTICAL=0x70 FILL=0x77 TOP=0x30 BOTTOM=0x50.
    // RTL law: START/END are the RELATIVE flags (0x80000003/0x80000005);
    // the renderer consumes the low axis bits — start/end keep the
    // LTR-mapped low bits (documented limitation, RTL resolve is pending).
    int g = 0;
    size_t i = 0;
    auto is_sep = [](char c) {
        return c == '|' || c == ',' || c == ' ' || c == '\t';
    };
    while (i < s.size()) {
        while (i < s.size() && is_sep(s[i])) ++i;
        size_t b = i;
        while (i < s.size() && !is_sep(s[i])) ++i;
        if (i == b) break;
        std::string tok = s.substr(b, i - b);
        if (tok == "center") g |= 0x11;
        else if (tok == "center_horizontal") g = (g & ~0x7) | 0x1;
        else if (tok == "center_vertical") g = (g & ~0x70) | 0x10;
        else if (tok == "left" || tok == "start") g |= 0x3;
        else if (tok == "right" || tok == "end") g |= 0x5;
        else if (tok == "top") g |= 0x30;
        else if (tok == "bottom") g |= 0x50;
        else if (tok == "fill") g |= 0x77;
        else if (tok == "fill_horizontal") g |= 0x7;
        else if (tok == "fill_vertical") g |= 0x70;
        else if (tok == "clip_horizontal") g &= ~0x7;
        else if (tok == "clip_vertical") g &= ~0x70;
    }
    return g;
}

// F-C4-617 (W15): AxmlAttribute → XmlAttrRecord — the SAME conversion the
// F-NEW-309 executor hook performs (resid-typed attr records for the
// AttributeSetStore). Skips attrs without a resource id (the store is
// keyed by attr resid).
std::vector<XmlAttrRecord> LayoutInflater::to_attr_records(
        const std::vector<AxmlAttribute>& attrs) {
    std::vector<XmlAttrRecord> recs;
    recs.reserve(attrs.size());
    for (const auto& a : attrs) {
        if (a.attr_resid == 0) continue;
        XmlAttrRecord r;
        r.resid = a.attr_resid;
        r.type = a.value.type;
        r.data = (int32_t)a.value.data;
        r.ref_id = a.value.ref_id;
        r.str = a.value.string_value;
        recs.push_back(std::move(r));
    }
    return recs;
}

std::string LayoutInflater::class_to_descriptor(const std::string& xml_name) {
    static const std::unordered_map<std::string, std::string> KNOWN = {
        {"TextView", "Landroid/widget/TextView;"},
        {"Button", "Landroid/widget/Button;"},
        {"ImageButton", "Landroid/widget/ImageButton;"},
        {"ImageView", "Landroid/widget/ImageView;"},
        {"EditText", "Landroid/widget/EditText;"},
        {"CheckBox", "Landroid/widget/CheckBox;"},
        {"RadioButton", "Landroid/widget/RadioButton;"},
        {"Switch", "Landroid/widget/Switch;"},
        {"ToggleButton", "Landroid/widget/ToggleButton;"},
        {"ProgressBar", "Landroid/widget/ProgressBar;"},
        {"SeekBar", "Landroid/widget/SeekBar;"},
        {"Spinner", "Landroid/widget/Spinner;"},
        {"ListView", "Landroid/widget/ListView;"},
        {"GridView", "Landroid/widget/GridView;"},
        {"NumberPicker", "Landroid/widget/NumberPicker;"},
        {"TimePicker", "Landroid/widget/TimePicker;"},
        {"DatePicker", "Landroid/widget/DatePicker;"},
        {"LinearLayout", "Landroid/widget/LinearLayout;"},
        {"FrameLayout", "Landroid/widget/FrameLayout;"},
        {"RelativeLayout", "Landroid/widget/RelativeLayout;"},
        {"AbsoluteLayout", "Landroid/widget/AbsoluteLayout;"},
        {"TableLayout", "Landroid/widget/TableLayout;"},
        {"TableRow", "Landroid/widget/TableRow;"},
        {"GridLayout", "Landroid/widget/GridLayout;"},
        {"ScrollView", "Landroid/widget/ScrollView;"},
        {"HorizontalScrollView", "Landroid/widget/HorizontalScrollView;"},
        // G10 FIX-G10-002: ViewAnimator family + RadioGroup keep their REAL
        // descriptors (AOSP: ViewSwitcher/ViewFlipper → ViewAnimator →
        // FrameLayout; RadioGroup → LinearLayout) so the DEX-backed
        // superclass chain classifies their container behavior. The old
        // unknown-short-name→View fallback degraded them to content-less
        // leaves (billthefarmer: FAB ViewSwitcher measured 0x0, FABs pushed
        // offscreen; main editor switcher stacked instead of overlapped).
        {"ViewSwitcher", "Landroid/widget/ViewSwitcher;"},
        {"ViewFlipper", "Landroid/widget/ViewFlipper;"},
        {"ViewAnimator", "Landroid/widget/ViewAnimator;"},
        {"RadioGroup", "Landroid/widget/RadioGroup;"},
        {"View", "Landroid/view/View;"},
        {"ViewGroup", "Landroid/view/ViewGroup;"},
        {"ViewStub", "Landroid/view/ViewStub;"},
        {"Space", "Landroid/widget/Space;"},
        {"TextureView", "Landroid/view/TextureView;"},
        {"SurfaceView", "Landroid/view/SurfaceView;"},
        {"VideoView", "Landroid/widget/VideoView;"},
        {"WebView", "Landroid/webkit/WebView;"},
        {"Toolbar", "Landroid/widget/Toolbar;"},
        {"ActionBar", "Landroid/app/ActionBar;"},
        {"TabHost", "Landroid/widget/TabHost;"},
        {"TabWidget", "Landroid/widget/TabWidget;"},
        {"GestureOverlayView", "Landroid/gesture/GestureOverlayView;"},
        {"PagerTitleStrip", "Landroid/support/v4/view/PagerTitleStrip;"},
        {"ViewPager", "Landroid/support/v4/view/ViewPager;"},
        // appcompat / material-common. S104 R-004 CLASS-IDENTITY LAW
        // (extends the S101 Toolbar law corpus-wide): these classes are
        // compiled INTO the app's own dex (60/201 measured APKs bundle them;
        // the same 60 statically type-test them — instance-of/check-cast —
        // run/s104/r004_typescan.json), and app code does
        // `view instanceof AppCompatButton` / `as MaterialButton` after
        // findViewById. Real Android's AppCompatViewInflater creates the
        // AppCompat class; a REAL ART object IS that class. Inflating under
        // the platform mapping produced a type whose identity diverges from
        // the object the app type-tests. Rendering is unchanged: the view
        // renderer classifies by descriptor substring ("Button;",
        // "TextView;", "EditText;", "ImageView;" — all preserved), and the
        // engine's kFrameworkViews seed carries the extends chain
        // (AppCompatButton -> Button -> TextView -> ...) for
        // is_subclass_of consumers. APKs whose dex lacks the class keep the
        // same rendering through the seed (no instanceof against a class
        // absent from the dex can exist).
        {"androidx.appcompat.widget.AppCompatTextView", "Landroidx/appcompat/widget/AppCompatTextView;"},
        {"androidx.appcompat.widget.AppCompatButton", "Landroidx/appcompat/widget/AppCompatButton;"},
        {"androidx.appcompat.widget.AppCompatEditText", "Landroidx/appcompat/widget/AppCompatEditText;"},
        {"androidx.appcompat.widget.AppCompatImageView", "Landroidx/appcompat/widget/AppCompatImageView;"},
        {"androidx.appcompat.widget.AppCompatCheckBox", "Landroidx/appcompat/widget/AppCompatCheckBox;"},
        {"androidx.appcompat.widget.AppCompatRadioButton", "Landroidx/appcompat/widget/AppCompatRadioButton;"},
        {"androidx.appcompat.widget.AppCompatSpinner", "Landroidx/appcompat/widget/AppCompatSpinner;"},
        // S101 REAL-CLASS-IDENTITY LAW (ballbreak/mykanji decor-toolbar #348):
        // androidx Toolbar must inflate under its REAL class descriptor —
        // the class is compiled INTO every appcompat APK's dex, and app
        // code (AppCompatDelegateImpl/WindowDecorActionBar →
        // ActionBarOverlayLayout.getDecorToolbar) type-checks
        // `view instanceof androidx.appcompat.widget.Toolbar`. The legacy
        // platform-Toolbar mapping produced a type that does not exist in
        // the APK dex at all → instanceof FALSE → ISE "Can't make a decor
        // toolbar out of Toolbar" → APP BOUNDARY unwind. Rendering is
        // unaffected: the widget still classifies as a ViewGroup container
        // through the dex superclass chain (and the kFrameworkViews seed
        // covers APKs whose dex lacks the class).
        {"androidx.appcompat.widget.Toolbar", "Landroidx/appcompat/widget/Toolbar;"},
        {"com.google.android.material.button.MaterialButton", "Lcom/google/android/material/button/MaterialButton;"},
        {"com.google.android.material.textfield.MaterialAutoCompleteTextView", "Lcom/google/android/material/textfield/MaterialAutoCompleteTextView;"},
        {"com.google.android.material.textfield.TextInputEditText", "Lcom/google/android/material/textfield/TextInputEditText;"},
        {"com.google.android.material.floatingactionbutton.FloatingActionButton", "Lcom/google/android/material/floatingactionbutton/FloatingActionButton;"},
    };
    auto it = KNOWN.find(xml_name);
    if (it != KNOWN.end()) return it->second;
    if (xml_name.find('.') != std::string::npos) {
        // ── ADDITIONAL-AUDIT P1-4 (DEX descriptor-form law) ─────────────
        // A fully-qualified XML tag is a Java BINARY NAME; the DEX class
        // index, the ctor hook and every is-a/superclass lookup key on the
        // SLASHED descriptor (JVMS §4.2 / Dalvik type_id "Lcom/pkg/Cls;").
        // The old raw "Lcom.example.MyView;" never matched the app DEX →
        // ctor hook skipped, superclass unknown, render fell back to a
        // bare View. Dots → slashes; inner-class '$' is legal in both
        // forms and passes through unchanged.
        std::string slashed;
        slashed.reserve(xml_name.size());
        for (char c : xml_name) slashed += (c == '.') ? '/' : c;
        return "L" + slashed + ";";
    }
    // unknown short name — treat as generic View (evidence warning added by caller)
    return "Landroid/view/View;";
}

// G11 FIX-G11-001 descriptor gate: "does this descriptor LOOK like app code?"
// Framework/library prefixes are excluded (their tags never carry app
// constructors). The obfuscated-package case (microtimer `Lk/g;`) must PASS
// this gate — the hook's DEX class-index check is the real authority; this
// gate only avoids invoking the hook for framework tags.
// ── CONT-47 T7: native-only measure re-entrancy guard (see the header
// law). Thread-local so parallel engine instances never cross-talk.
namespace {
thread_local bool t7_native_measure_only = false;
}  // namespace
void set_native_measure_only(bool v) { t7_native_measure_only = v; }
bool native_measure_only() { return t7_native_measure_only; }

bool LayoutInflater::is_app_class_descriptor(const std::string& class_desc) {
    static const char* kNonAppPrefixes[] = {
        "Landroid/", "Ljava/", "Ljavax/", "Ldalvik/", "Lkotlin/", "Lkotlinx/",
        // ── ADDITIONAL-AUDIT P1-3 (DEX-existence constructor law) ───────
        // "Lcom/google/android/" and "Lcom/google/" are REMOVED from the
        // blanket-suppression list. AOSP authority for constructor
        // execution is "does the class exist in the APK DEX" — NOT the
        // package prefix. The bundled Material/AppCompat families
        // (MaterialButton, TextInputEditText, FloatingActionButton, …)
        // live under com.google.android.* AND in the APK dex; the old
        // prefix gate silently skipped their real <init> (missing field
        // init / listener wiring → partially-initialized widgets). The
        // ctor hook (run_custom_view_constructor) keeps the REAL
        // authority: its class_info_index_ check fails cleanly for
        // classes genuinely absent from the dex (warning only).
        "Lorg/apache/", "Lorg/json/",
        "Lorg/xml/", "Lorg/w3c/", "Lorg/ccil/", "Lj$/",
    };
    if (class_desc.size() < 3 || class_desc.front() != 'L') return false;
    for (const char* p : kNonAppPrefixes) {
        if (class_desc.compare(0, std::string(p).size(), p) == 0) return false;
    }
    return true;
}

LayoutInflater::LayoutInflater(ArscParser& arsc, apk::ApkParser& apk, const std::string& apk_path,
                               const DeviceMetrics& metrics)
    : arsc_(arsc), apk_(apk), apk_path_(apk_path), metrics_(metrics) {
    auto info = apk.parse(apk_path);
    if (info.is_valid) apk_entries_ = info.all_entries;
}

std::string LayoutInflater::find_apk_file(const std::string& type, const std::string& name) {
    // exact match: res/<type>*/<name>.<ext>
    std::string best;
    for (const auto& e : apk_entries_) {
        const std::string prefix = "res/";
        if (e.compare(0, prefix.size(), prefix) != 0) continue;
        size_t s2 = e.find('/', prefix.size());
        if (s2 == std::string::npos) continue;
        std::string dir = e.substr(prefix.size(), s2 - prefix.size());
        std::string base_dir = dir.substr(0, dir.find('-'));
        if (base_dir != type) continue;
        std::string fname = e.substr(s2 + 1);
        size_t dot = fname.find('.');
        std::string stem = dot == std::string::npos ? fname : fname.substr(0, dot);
        if (stem == name) {
            if (best.empty() || dir.find('-') == std::string::npos || dir.size() < best.size())
                best = e;
        }
    }
    return best;
}

std::string LayoutInflater::drawable_path_for_name(const std::string& name) {
    return drawable_file_for_name(name, nullptr);
}

// G04 §4 (FIND-G04-AUDIT-003): ALL drawable/mipmap/raw path selection goes
// through the canonical ARSC engine (select_file → resolve_full →
// best_for(device) — the same AssetManager2 law every other lookup uses).
// The previous implementations ranked ZIP PATH STRINGS ("prefer xxxhdpi",
// or "shortest dir name"), a parallel resource system that violated the
// AOSP density-bucket law (isBetterThan: exact > both-above→smaller >
// straddle→higher) and could never report the SELECTED config density.
// out_density: selected ResTable_config.density (raw table form: 0 = unset
// → TypedValue DENSITY_DEFAULT 160; 0xFFFF DENSITY_NONE → never scale).
std::string LayoutInflater::drawable_file_for_name(const std::string& name,
                                                   uint16_t* out_density) {
    const char* types[] = {"drawable", "mipmap", "raw"};
    for (const char* t : types) {
        auto id = arsc_.find_id("", t, name);
        if (!id) continue;
        if (auto sel = arsc_.select_file(*id, apk_entries_, device_config())) {
            if (out_density) *out_density = sel->selected_density();
            return sel->path;
        }
    }
    // Table-less fallback (no ARSC entry — e.g. assets-style files): keep the
    // old zip scan as a LAST resort, never as an authority over the table.
    std::string p = find_apk_file("drawable", name);
    if (p.empty()) p = find_apk_file("mipmap", name);
    if (p.empty()) p = find_apk_file("raw", name);
    if (out_density) *out_density = 0;
    return p;
}

std::string LayoutInflater::drawable_path_for_resid(uint32_t resid) {
    return drawable_file_for_resid(resid, nullptr);
}

std::string LayoutInflater::drawable_file_for_resid(uint32_t resid, uint16_t* out_density) {
    if (auto sel = arsc_.select_file(resid, apk_entries_, device_config())) {
        if (out_density) *out_density = sel->selected_density();
        return sel->path;
    }
    if (out_density) *out_density = 0;
    return "";
}

// ---------------------------------------------------------------------------
// attribute value resolution
// ---------------------------------------------------------------------------
std::string LayoutInflater::resolve_string_ref(const std::string& name, InflateStats& stats) {
    auto id = arsc_.find_id("", "string", name);
    if (!id) { stats.unresolved_refs++; stats.warnings.push_back("string not found: " + name); return ""; }
    auto s = arsc_.resolve_string(*id);
    if (s) { stats.strings_resolved++; return *s; }
    stats.unresolved_refs++;
    return "";
}

uint32_t LayoutInflater::resolve_color(const std::string& v, InflateStats& stats) {
    if (v.empty()) return 0;
    auto ref = parse_ref(v);
    if (!ref.is_ref) {
        if (v[0] == '#') return li_parse_hex_color(v);
        return 0;
    }
    if (ref.kind == RefKind::COLOR) {
        auto id = arsc_.find_id("", "color", ref.name);
        if (!id) { stats.unresolved_refs++; return 0; }
        auto val = arsc_.resolve_value(*id);
        if (val && (val->is_color() || val->is_int())) {
            stats.colors_resolved++;
            return val->data;
        }
        stats.unresolved_refs++;
    }
    return 0;
}

int LayoutInflater::resolve_dimen_px(const std::string& v, InflateStats& stats) {
    auto ref = parse_ref(v);
    if (ref.is_ref && ref.kind == RefKind::DIMEN) {
        auto id = arsc_.find_id("", "dimen", ref.name);
        if (!id) { stats.unresolved_refs++; return 0; }
        auto val = arsc_.resolve_value(*id);
        if (val && val->is_dimension()) {
            stats.dimens_resolved++;
            // GOLDEN-03 §9: ONE canonical conversion path (AOSP
            // TypedValue.complexToDimensionPixelSize law — rounding +
            // nonzero-floor tail). Was a local switch that treated PT/IN/MM
            // as plain px.
            return complex_to_dimension_pixel_size(val->data, density_context());
        }
        stats.unresolved_refs++;
        return 0;
    }
    if (!ref.is_ref) {
        // raw string form "12dp" / "12dip" / "14sp" / "8px" / "1in" /
        // "12pt" / "5mm"
        // GOLDEN-03 §9: same canonical law for literal dimensions.
        //
        // GP583-LAYOUT-001 fix: the old code took the FINAL TWO characters
        // as the suffix, so "12dip".substr(size-2) == "ip" — the "dip" arm
        // was UNREACHABLE and every literal `dip` dimension silently
        // answered 0 (Android's resource docs accept dp AND dip). The unit
        // is now the validated non-numeric TAIL, and the numeric prefix is
        // parsed with strtod + endptr: a malformed value ("abc", "12zap",
        // "--5") is REJECTED, never silently converted through atof's
        // partial-prefix acceptance.
        std::string s = v;
        // trim ASCII whitespace (AOSP TypedValue.convertDimension... accepts
        // padded literals in raw attribute strings)
        size_t b = 0, e = s.size();
        while (b < e && (s[b] == ' ' || s[b] == '\t' || s[b] == '\r' ||
                         s[b] == '\n'))
            ++b;
        while (e > b && (s[e - 1] == ' ' || s[e - 1] == '\t' ||
                         s[e - 1] == '\r' || s[e - 1] == '\n'))
            --e;
        s = s.substr(b, e - b);
        // numeric prefix = the longest strtod-acceptable head
        if (s.size() > 1) {
            const char* c = s.c_str();
            char* endp = nullptr;
            const double num = std::strtod(c, &endp);
            if (endp != nullptr && endp != c && s.size() >= 3) {
                // trim the suffix tail as well ("12 dp" ≡ "12dp" — AOSP
                // TypedValue.applyDimension trims both ends)
                std::string suf(endp);
                size_t sb = 0, se = suf.size();
                while (sb < se && (suf[sb] == ' ' || suf[sb] == '\t'))
                    ++sb;
                while (se > sb && (suf[se - 1] == ' ' || suf[se - 1] == '\t'))
                    --se;
                suf = suf.substr(sb, se - sb);
                float val = (float)num;
                uint8_t unit;
                if (suf == "dp" || suf == "dip")      unit = COMPLEX_UNIT_DIP;
                else if (suf == "sp")                 unit = COMPLEX_UNIT_SP;
                else if (suf == "px")                 unit = COMPLEX_UNIT_PX;
                else if (suf == "in")                 unit = COMPLEX_UNIT_IN;
                else if (suf == "pt")                 unit = COMPLEX_UNIT_PT;
                else if (suf == "mm")                 unit = COMPLEX_UNIT_MM;
                else return 0;  // malformed/unsupported suffix → reject
                return complex_unit_to_dimension_pixel_size(unit, val, density_context());
            }
        }
    }
    return 0;
}

int LayoutInflater::parse_dim_attr(const AxmlAttribute* attr, InflateStats& stats) {
    if (!attr) return 0;
    if (attr->value.is_dimension()) {
        stats.dimens_resolved++;
        // GOLDEN-03 §9: canonical TypedValue law (raw complex word + context).
        return complex_to_dimension_pixel_size(attr->value.data, density_context());
    }
    // F-NEW-360 (CONT-66): the TypedValue dimension-REFERENCE law. Aapt2
    // compiles android:paddingLeft="@dimen/activity_horizontal_margin"
    // (and every other dimension attribute referencing a dimen entry) as a
    // typed REFERENCE whose data word is the resource id — NOT as a
    // dimension and NOT reliably as a raw "@dimen/name" string (the raw
    // may be empty or the numeric "@ref/0x…" form). The sibling
    // parse_color_attr already resolves is_reference() values; the
    // dimension path silently returned 0 — BMI v402's root RelativeLayout
    // padding (@dimen/activity_horizontal_margin = 16dp) collapsed to 0
    // and the whole form ran flush to the screen edges (measured: spinner
    // text x=4, EditText/Button cached right=1080; trace-verified
    // padding_left=0). AOSP law: Resources/Theme#resolveAttributes yields
    // TypedValue{type=TYPE_DIMENSION} after typed-value resolution of the
    // reference; complexToDimensionPixelSize converts it.
    if (attr->value.is_reference()) {
        // ── F-NEW-491 (S188): the ?attr/… element-XML dimension law ────────
        // The compiled AXML word may be TYPE_ATTRIBUTE (data = the named
        // attr id, e.g. android:minHeight="?attr/actionBarSize" → the app's
        // renumbered 0x7f04xxxx). Resolving that id through the ARSC reads
        // the attr DEFINITION, not the themed value — return 0 (the old
        // behavior). AOSP law: TypedValue resolution goes through the
        // theme. The theme service surfaces RAW ATTRIBUTE words for 0x01
        // hop targets whose framework-res styles are absent (the degraded
        // fw state) — hop to the terminal value, bounded (AOSP
        // kMaxIterations spirit), then convert.
        if (attr->value.type == DataType::ATTRIBUTE) {
            auto tv = resources::ResourceRuntime::instance()
                          .resolve_theme_attr_typed(
                              apk_path_,
                              attr->value.ref_id ? attr->value.ref_id
                                                 : attr->value.data);
            if (tv) {
                ResValue v = *tv;
                for (int hop = 0;
                     v.type == DataType::ATTRIBUTE && hop < 8; ++hop) {
                    auto tv2 = resources::ResourceRuntime::instance()
                                   .resolve_theme_attr_typed(
                                       apk_path_,
                                       v.ref_id ? v.ref_id : v.data);
                    if (!tv2) break;
                    v = *tv2;
                }
                if (v.is_dimension()) {
                    stats.dimens_resolved++;
                    return complex_to_dimension_pixel_size(v.data,
                                                           density_context());
                }
            }
            stats.unresolved_refs++;
            return 0;
        }
        auto val = arsc_.resolve_value(attr->value.ref_id);
        if (val && val->is_dimension()) {
            stats.dimens_resolved++;
            // GOLDEN-03 §9: the ONE canonical conversion path.
            return complex_to_dimension_pixel_size(val->data, density_context());
        }
        stats.unresolved_refs++;
        return 0;
    }
    if (attr->value.is_string()) return resolve_dimen_px(attr->value.string_value, stats);
    if (!attr->raw_value.empty()) return resolve_dimen_px(attr->raw_value, stats);
    return 0;
}

uint32_t LayoutInflater::parse_color_attr(const AxmlAttribute* attr, InflateStats& stats) {
    if (!attr) return 0;
    if (attr->value.is_color() || attr->value.is_int()) {
        stats.colors_resolved++;
        return attr->value.data;
    }
    if (attr->value.is_reference()) {
        auto val = arsc_.resolve_value(attr->value.ref_id);
        if (val && (val->is_color() || val->is_int())) {
            stats.colors_resolved++;
            return val->data;
        }
        stats.unresolved_refs++;
        return 0;
    }
    if (!attr->raw_value.empty()) return resolve_color(attr->raw_value, stats);
    if (attr->value.is_string()) return resolve_color(attr->value.string_value, stats);
    return 0;
}

int LayoutInflater::resolve_size_or_match(const AxmlAttribute* attr, InflateStats& stats) {
    if (!attr) return -2;
    // aapt compiles "match_parent"/"fill_parent"/"wrap_content" as INT_DEC
    // (-1 / -2) — handle BEFORE the string checks.
    if (attr->value.is_int() || attr->value.type == DataType::INT_DEC ||
        attr->value.type == DataType::INT_HEX) {
        int v = (int)attr->value.data;
        if (v == -1) return -1;
        if (v == -2) return -2;
        return v;
    }
    if (attr->value.is_dimension()) return parse_dim_attr(attr, stats);
    // ── F-NEW-643 (#599 CS-3): the ?attr/… LAYOUT-SIZE law ──────────────
    // Layout widths/heights compiled as TYPE_ATTRIBUTE (Toolbar
    // layout_height="?attr/actionBarSize" → the app's renumbered
    // 0x7f040005) fell through every branch to the string fallbacks and
    // answered wrap_content (-2): the Toolbar measured the FULL window
    // (1080×1920), the CL solver replayed the ScrollView to height 0 @
    // y=1920, and the entire content sat BELOW the visible screen. AOSP
    // law: TypedValue resolution goes through the theme — the same
    // F-NEW-491 hop chain parse_dim_attr uses (bounded 8 hops);
    // dimension terminals via the canonical complex law; MATCH/WRAP int
    // terminals pass through; unresolvable attrs keep the legacy string
    // arms (honestly counted as unresolved_refs).
    if (attr->value.type == DataType::ATTRIBUTE) {
        auto tv = resources::ResourceRuntime::instance()
                      .resolve_theme_attr_typed(
                          apk_path_,
                          attr->value.ref_id ? attr->value.ref_id
                                             : attr->value.data);
        if (tv) {
            ResValue v = *tv;
            for (int hop = 0;
                 v.type == DataType::ATTRIBUTE && hop < 8; ++hop) {
                auto tv2 = resources::ResourceRuntime::instance()
                               .resolve_theme_attr_typed(
                                   apk_path_,
                                   v.ref_id ? v.ref_id : v.data);
                if (!tv2) break;
                v = *tv2;
            }
            if (v.is_dimension())
                return complex_to_dimension_pixel_size(v.data,
                                                       density_context());
            if (v.is_int() || v.type == DataType::INT_DEC ||
                v.type == DataType::INT_HEX)
                return (int)v.data;   // MATCH/WRAP and px terminals pass
        }
        stats.unresolved_refs++;
        // fall through to the legacy string arms (the honest miss face)
    }
    // F-NEW-360 companion: layout_width/height="@dimen/…" arrives typed
    // REFERENCE (raw often empty) — the old path fell through to the
    // empty-string sentinel and answered wrap_content (-2). AOSP law:
    // resolve the TypedValue first; a resolved dimension is a px size.
    if (attr->value.is_reference()) {
        auto val = arsc_.resolve_value(attr->value.ref_id);
        if (val && val->is_dimension())
            return complex_to_dimension_pixel_size(val->data, density_context());
        if (val && (val->is_int() || val->type == DataType::INT_DEC ||
                    val->type == DataType::INT_HEX))
            return (int)val->data;   // AAPT passes -1/-2 through int entries
    }
    std::string s = !attr->raw_value.empty() ? attr->raw_value : attr->value.string_value;
    if (s == "match_parent" || s == "fill_parent") return -1;
    if (s == "wrap_content" || s.empty() || s == "@null") return -2;
    if (s[0] == '@') {
        // dimen ref
        int px = resolve_dimen_px(s, stats);
        return px;
    }
    if (s[0] == '-') {
        if (s == "-1") return -1;
        if (s == "-2") return -2;
    }
    if (isdigit((unsigned char)s[0])) return resolve_dimen_px(s, stats);
    return -2;
}

uint32_t LayoutInflater::resolve_id_attr(const AxmlAttribute* attr, InflateStats& stats) {
    if (!attr) return 0;
    // aapt compiles @id/@+id as a typed REFERENCE — the id is in the data word
    if (attr->value.is_reference()) return attr->value.ref_id;
    std::string s = !attr->raw_value.empty() ? attr->raw_value : attr->value.string_value;
    if (s.empty()) return 0;
    if (s.compare(0, 9, "@android:") == 0) {
        // @android:id/list → well-known system ids
        auto ref = parse_ref(s);
        // system id from data field if typed reference
        if (attr->value.is_reference()) return attr->value.ref_id;
        return 0;
    }
    if (s[0] == '@') {
        auto ref = parse_ref(s);
        if (ref.kind == RefKind::ID || !ref.name.empty()) {
            auto id = arsc_.find_id("", "id", ref.name);
            if (id) { stats.ids_resolved++; return *id; }
            stats.unresolved_refs++;
        }
        return 0;
    }
    return 0;
}

// ---------------------------------------------------------------------------
// style application (complex entries from ARSC)
// ---------------------------------------------------------------------------
// ── GOLDEN-03 §8 — verified framework attribute constants ──────────────
// Every constant below was READ FROM APK BYTES (never from memory):
//   0x01010095 textSize          — helloworld_golden fixture AXML resource map
//   0x01010098 textColor         — EXT-01 AND helloworld_golden maps (agree)
// Framework TextAppearance.Large = 0x01030042 with textSize 22sp — AOSP
// core/res/res/values/styles.xml; the id was verified from the EXT-01 AXML
// (textAppearance attr data=0x01030042) and the 22sp→58px G46 runtime law.
static constexpr uint32_t ATTR_TEXT_SIZE  = 0x01010095;
static constexpr uint32_t ATTR_TEXT_COLOR = 0x01010098;
// M3 FIX-M3-002 (style-bag layout params — AOSP obtainStyledAttributes
// precedence law): the element's `style=` reference participates in
// layout_* attribute resolution on real Android (LayoutInflater derives
// LayoutParams through obtainStyledAttributes, whose resolution chain is
// [direct XML attr] > [style= bag] > [defStyleAttr/theme]). Ground truth:
// org.debian.eugen.headingcalculator v1 res/layout/calculator_keypad.xml —
// every <Button> carries NO layout_width/height/weight but references
// style/keypad_button whose bag holds layout_width=0dp, layout_height=-1
// (match), layout_margin=1dp, layout_weight=1 — a real device renders a
// full-width weighted keypad; ignoring the bag collapsed every button to
// wrap_content 66x123 (keypad filled 1/3 of the row).
static constexpr uint32_t ATTR_LAYOUT_WIDTH  = 0x010100f4;
static constexpr uint32_t ATTR_LAYOUT_HEIGHT = 0x010100f5;
static constexpr uint32_t ATTR_LAYOUT_MARGIN = 0x010100f6;
static constexpr uint32_t ATTR_LAYOUT_WEIGHT = 0x01010181;
static constexpr uint32_t FRAMEWORK_STYLE_TEXTAPPEARANCE_LARGE = 0x01030042;
static constexpr float    TEXTAPPEARANCE_LARGE_SP = 22.0f;

// §9: the ONE TypedValue conversion context for this inflater.
resources::DensityContext LayoutInflater::density_context() const {
    return DensityContext::from_density(metrics_.density, metrics_.scale_fonts);
}

bool LayoutInflater::apply_style_item(Attrs& a, uint32_t attr_key,
                                      const ResValue& item, InflateStats& stats) {
    (void)stats;
    ResValue v = item;
    // S68 W2 (A1/A10): a style item may be a THEME reference
    // (<item name="textColor">?attr/textColorPrimary</item> — TypedValue
    // TYPE_ATTRIBUTE): resolve through the theme service FIRST (a theme
    // attr id is NOT an ARSC entry id — the generic deref below would read
    // the attr DEFINITION, not the themed value).
    if (v.type == DataType::ATTRIBUTE) {
        auto tv = resources::ResourceRuntime::instance().resolve_theme_attr_typed(
            apk_path_, v.ref_id);
        if (!tv) return false;
        v = *tv;
        // F-NEW-491 (S188): the theme service surfaces RAW ATTRIBUTE words
        // when the hop lands on an 0x01 platform attr whose framework-res
        // styles are absent — keep hopping to the terminal value (bounded,
        // AOSP kMaxIterations spirit) instead of dropping the item.
        for (int hop = 0; v.type == DataType::ATTRIBUTE && hop < 8; ++hop) {
            auto tv2 =
                resources::ResourceRuntime::instance().resolve_theme_attr_typed(
                    apk_path_, v.ref_id ? v.ref_id : v.data);
            if (!tv2) return false;
            v = *tv2;
        }
        stats.theme_attrs_resolved++;
    }
    // AOSP Style law: a style item may itself be a reference
    // (e.g. <item name="textColor">@color/foo</item>) — dereference through
    // the canonical resolver before interpreting.
    else if (v.is_reference()) {
        auto rv = arsc_.resolve_value(v.ref_id);
        if (!rv) return false;
        v = *rv;
    }
    // M3 FIX-M3-002: layout_* keys from the style bag. First-writer wins
    // within the style chain (the element's own style beats its parent
    // style — the apply_style walk applies nearest bags first).
    if (attr_key == ATTR_LAYOUT_WIDTH || attr_key == ATTR_LAYOUT_HEIGHT) {
        const bool width_key = attr_key == ATTR_LAYOUT_WIDTH;
        int& slot = width_key ? a.style_layout_width : a.style_layout_height;
        if (slot != INT_MIN) return false;             // first-writer wins
        {
            static const bool m3dbg = std::getenv("MINIANDROID_M3_STYLE_DIAG") != nullptr;
            if (m3dbg)
                fprintf(stderr, "[M3-STYLE] key=0x%x probe type=%d data=%d ref=%d\n",
                        attr_key, (int)v.type, (int)v.data, (int)item.is_reference());
        }
        if (!v.is_dimension() && !v.is_int()) return false;
        int px;
        if (v.is_dimension())
            px = complex_to_dimension_pixel_size(v.data, density_context());
        else px = (int)v.data;                          // -1 match / -2 wrap / raw px
        slot = px;
        return true;
    }
    if (attr_key == ATTR_LAYOUT_MARGIN) {
        if (a.style_margin_all != INT_MIN) return false;
        if (!v.is_dimension() && !v.is_int()) return false;
        a.style_margin_all = v.is_dimension()
                                 ? complex_to_dimension_pixel_size(v.data, density_context())
                                 : (int)v.data;
        return true;
    }
    if (attr_key == ATTR_LAYOUT_WEIGHT) {
        if (a.style_layout_weight >= 0) return false;  // first-writer wins
        float f;
        if (v.type == DataType::FLOAT) {
            memcpy(&f, &v.data, 4);
        } else if (v.is_int()) {
            f = (float)v.data;   // aapt2 may store 1.0 as INT 1
        } else return false;
        a.style_layout_weight = (int)std::lround(f * 1000.0f);
        return true;
    }
    // F-NEW-448 (CONT-111): android:minWidth/minHeight style-bag keys.
    // AOSP Base.Widget.AppCompat.ActionBar carries
    // android:minHeight=?attr/actionBarSize — the theme-attr chain
    // (actionBarSize → @dimen/m3_appbar_size_compact in jwtc chess 298)
    // lands here as a dimension item and feeds View.mMinHeight, the floor
    // Toolbar.onMeasure max()es against (chess toolbar measured 1080x0).
    // F-NEW-458 (CONT-112): the TRUE framework attr ids, verified by
    // compiling <item name="android:minWidth">/<item name="android:minHeight">
    // with aapt2 -I android-34.jar (the linked public.xml is the authority):
    // android:minWidth = 0x0101013F, android:minHeight = 0x01010140. The
    // CONT-111 values (0x01010150/51) matched NO real bag key — every
    // style/theme-bag android:min* item was silently unconsumed (the chess
    // Toolbar's Base.Widget.AppCompat.Toolbar ancestor bag carries
    // android:minHeight=?attr/actionBarSize and the walk never seeded).
    static constexpr uint32_t ATTR_MIN_WIDTH  = 0x0101013Fu;  // aapt2-verified
    static constexpr uint32_t ATTR_MIN_HEIGHT = 0x01010140u;  // aapt2-verified
    if (attr_key == ATTR_MIN_HEIGHT || attr_key == ATTR_MIN_WIDTH) {
        const bool h_key = attr_key == ATTR_MIN_HEIGHT;
        int& slot = h_key ? a.style_min_h : a.style_min_w;
        if (slot != INT_MIN) return false;             // first-writer wins
        if (!v.is_dimension() && !v.is_int()) return false;
        slot = v.is_dimension()
                   ? complex_to_dimension_pixel_size(v.data, density_context())
                   : (int)v.data;
        return true;
    }
    if (attr_key == ATTR_TEXT_SIZE) {
        if (a.from_style_text_size) return false;      // first-writer wins
        if (!v.is_dimension()) return false;
        a.style_text_size_px =
            complex_to_dimension_pixel_size(v.data, density_context());
        a.from_style_text_size = true;
        return true;
    }
    if (attr_key == ATTR_TEXT_COLOR) {
        if (a.style_text_color != 0) return false;
        if (!v.is_color() && !v.is_int()) return false;
        a.style_text_color = v.data;
        return true;
    }
    // ── S124 THEME-BASE: widget-template keys (the themed widget base) ────
    // AOSP View-ctor law: the defStyleAttr tier's bag (e.g. the theme's
    // buttonStyle template) supplies background / padding / textStyle for
    // EVERY widget unless a nearer tier (style= or the XML attrs) provides
    // one. The bag-tier guards keep first-writer precedence correct.
    static constexpr uint32_t ATTR_BACKGROUND = 0x010100d4u;  // public-final.xml
    static constexpr uint32_t ATTR_PADDING    = 0x010100d5u;  // public-final.xml
    static constexpr uint32_t ATTR_TEXT_STYLE = 0x01010097u;  // public-final.xml
    // F-NEW-448 (CONT-111) / F-NEW-458 (CONT-112): android:minWidth/
    // minHeight style-bag keys are declared above (ATTR_MIN_WIDTH/
    // ATTR_MIN_HEIGHT 0x0101013F/0x01010140, aapt2-verified).
    if (attr_key == ATTR_BACKGROUND) {
        if (a.from_style_bg) return false;
        if (v.is_color() || v.is_int()) {
            a.bg_color = (uint32_t)v.data;
            a.from_style_bg = true;
            return true;
        }
        if (v.is_reference()) {
            uint16_t sel_d = 0;
            std::string p = drawable_file_for_resid(v.ref_id, &sel_d);
            if (!p.empty()) {
                a.bg_drawable = p;
                a.bg_drawable_density = sel_d;
                a.from_style_bg = true;
                return true;
            }
            auto val = arsc_.resolve_value(v.ref_id);
            if (val && (val->is_color() || val->is_int())) {
                a.bg_color = (uint32_t)val->data;
                a.from_style_bg = true;
                return true;
            }
            // S125 FRAMEWORK-RES FILE LAW: package-0x01 references whose
            // value is a res/ file (theme windowBackground selectors)
            // resolve through the committed framework res/ tree.
            auto fw_col = resources::ResourceRuntime::instance()
                              .resolve_framework_file_color(v.ref_id);
            if (fw_col) {
                a.bg_color = *fw_col;
                a.from_style_bg = true;
                return true;
            }
            // S127 (R-NEW-423 follow-up, AOSP ResolveAttributeReference
            // law): package-routed deref of color references through the
            // framework table (resolve_full bounded chain walk) — a
            // framework color ref (background_material_light →
            // material_grey_50 → #fffafafa) previously fell through as an
            // honest miss and the widget kept the raw window color.
            auto deref_col = resources::ResourceRuntime::instance()
                                 .resolve_color_reference_argb(v.ref_id);
            if (deref_col) {
                a.bg_color = *deref_col;
                a.from_style_bg = true;
                return true;
            }
        }
        return false;   // shape/selector XML backgrounds: existing laws only
    }
    if (attr_key == ATTR_PADDING) {
        if (a.from_style_padding) return false;
        if (!v.is_dimension() && !v.is_int()) return false;
        a.padding_all = v.is_dimension()
                            ? complex_to_dimension_pixel_size(v.data, density_context())
                            : (int)v.data;
        a.from_style_padding = true;
        return true;
    }
    if (attr_key == ATTR_TEXT_STYLE) {
        if (a.from_style_text_style) return false;
        if (v.is_int()) {
            a.text_style = (int)v.data;   // bit0 bold, bit1 italic (AOSP)
            a.from_style_text_style = true;
            return true;
        }
        return false;
    }
    return false;   // key not consumed by the inflater (honest stats)
}

void LayoutInflater::apply_style(framework::ViewShadow::ViewNode& node, Attrs& a,
                                 uint32_t style_resid, InflateStats& stats) {
    (void)node;
    static const bool fw_style_diag =
        std::getenv("MINIANDROID_FW_STYLE_DIAG") != nullptr;
    // F-NEW-454 (CONT-112): the bag walk is TABLE-PARAMETRIC. AOSP
    // AssetManager2 routes a style reference to the package its id names
    // (app 0x7f → the APK table, android 0x01 → framework-res) — the same
    // ResTable_map_entry bag law in both. Live evidence (jwtc chess 298
    // CONT-112): the Toolbar tag carries style=?attr/toolbarStyle; the
    // active-activity theme resolves the attr to the FRAMEWORK-package
    // style @0x0106000d; the app-table-only walk silently dropped the bag
    // and Toolbar.onMeasure's getSuggestedMinimumHeight() floor answered
    // 0 → Toolbar measured 1080x0 inside its 1080x168 ActionBarContainer.
    auto walk_style_table = [&](const resources::ArscParser& tbl, uint32_t resid,
                                const char* tag) -> bool {
        auto r = tbl.resolve(resid);
        if (!r) return false;
        const ArscEntry* e = r->best();
        if (!e || !e->is_complex) return false;
        // name of style for evidence
        a.style_name = r->name;
        // GOLDEN-03 §8: attribute-KEY-aware application (AOSP ResTable_map law).
        // The previous code iterated complex_items POSITIONALLY and applied any
        // dimension as textSize / any color as textColor regardless of which
        // attribute they actually carried.
        for (size_t i = 0; i < e->complex_keys.size() && i < e->complex_items.size(); ++i) {
            static const bool m3dbg = std::getenv("MINIANDROID_M3_STYLE_DIAG") != nullptr;
            if (m3dbg && !e->complex_keys.empty() && i < 12)
                fprintf(stderr, "[M3-BAG] style=0x%x key[%zu]=0x%x type=%d\n",
                        resid, i, e->complex_keys[i],
                        (int)e->complex_items[i].type);
            if (fw_style_diag && i < 16)
                fprintf(stderr, "[FW-STYLE] %s style=0x%x key[%zu]=0x%x type=%d\n",
                        tag, resid, i, e->complex_keys[i],
                        (int)e->complex_items[i].type);
            if (apply_style_item(a, e->complex_keys[i], e->complex_items[i], stats)) {
                stats.styles_applied++;
            }
        }
        // M3 FIX-M3-002 (AOSP style parent-chain law): attributes resolve
        // through the style's ResTable_map_entry parent chain — a child style
        // (keypad_button_digit) inherits its parent's bag (keypad_button:
        // textColor, layout_width/height/weight/margin). Previously only the
        // own keys were consulted, so parent-supplied attributes were silently
        // dropped. Nearest-bag-first (the loop above already consumed the
        // child's own keys — first-writer-wins inside apply_style_item keeps
        // child > parent precedence). Bounded + cycle-safe like bag_value.
        uint32_t cur = resid;
        int hops = 0;
        std::unordered_set<uint32_t> visited{resid};
        while (hops++ < 8) {
            auto pr = tbl.resolve(cur);
            if (!pr) break;
            const ArscEntry* pe = pr->best();
            if (!pe || !pe->is_complex) break;
            // M3 FIX-M3-003b: parent lives in bag_parent now (entry.value is
            // overwritten with complex_items[0] for single-value compat).
            uint32_t parent = pe->bag_parent;
            if (parent == 0 || parent == cur || visited.count(parent)) break;
            visited.insert(parent);
            cur = parent;
            auto pa = tbl.resolve(cur);
            if (!pa) break;
            const ArscEntry* pae = pa->best();
            if (!pae || !pae->is_complex) break;
            if (fw_style_diag)
                fprintf(stderr, "[FW-STYLE] %s parent style=0x%x keys=%zu\n",
                        tag, cur, pae->complex_keys.size());
            for (size_t i = 0; i < pae->complex_keys.size() && i < pae->complex_items.size(); ++i) {
                if (apply_style_item(a, pae->complex_keys[i], pae->complex_items[i], stats)) {
                    stats.styles_applied++;
                }
            }
        }
        return true;
    };
    if (walk_style_table(arsc_, style_resid, "app")) return;
    // F-NEW-454: the app table missed — framework-package style ids
    // (0x01xxxxxx) resolve in the framework-res table (AOSP package routing;
    // an app style id simply cannot live there, so non-framework misses keep
    // the honest no-op).
    if ((style_resid >> 24) == 0x01u) {
        auto rt = resources::ResourceRuntime::instance().arsc_router();
        if (rt.fw && walk_style_table(*rt.fw, style_resid, "fw")) {
            stats.framework_styles_applied++;
            return;
        }
        if (fw_style_diag)
            fprintf(stderr, "[FW-STYLE] style=0x%x framework table MISS\n",
                    style_resid);
    }
}

void LayoutInflater::apply_style_by_name(framework::ViewShadow::ViewNode& node, Attrs& a,
                                         const std::string& style_name, InflateStats& stats) {
    auto id = arsc_.find_id("", "style", style_name);
    if (id) apply_style(node, a, *id, stats);
}

// ── GOLDEN-03 §8/G46 — textAppearance resolution (generic) ───────────────
bool LayoutInflater::resolve_text_appearance(uint32_t style_resid, Attrs& a,
                                             InflateStats& stats) {
    (void)stats;
    // AOSP TextView.applyTextAppearance: the referenced style's textSize
    // applies unless the view sets an explicit textSize.
    // 1) GENERIC path: query the style bag by the AOSP textSize key through
    //    the canonical resolver — works for ANY app-local style (any package),
    //    parent inheritance included, cycle-safe.
    if (auto item = arsc_.bag_value(style_resid, ATTR_TEXT_SIZE, device_config())) {
        ResValue v = *item;
        if (v.is_reference()) {
            auto rv = arsc_.resolve_value(v.ref_id);
            if (!rv) return false;
            v = *rv;
        }
        if (v.is_dimension()) {
            a.appearance_text_size_px =
                complex_to_dimension_pixel_size(v.data, density_context());
            a.appearance_resolved = true;
            return true;
        }
        return false;
    }
    // 2) Framework style table — byte-verified entries only (see the constant
    //    block above). Unknown framework ids stay unresolved with a warning;
    //    nothing is invented.
    if (style_resid == FRAMEWORK_STYLE_TEXTAPPEARANCE_LARGE) {
        // Encoded exactly as the ARSC would: mantissa 22 @ radix 0, unit SP.
        const uint32_t data22sp = (22u << COMPLEX_MANTISSA_SHIFT) | COMPLEX_UNIT_SP;
        a.appearance_text_size_px =
            complex_to_dimension_pixel_size(data22sp, density_context());
        a.appearance_resolved = true;
        return true;
    }
    return false;
}

// ---------------------------------------------------------------------------
// per-element inflation
// ---------------------------------------------------------------------------
uint32_t LayoutInflater::inflate_element(framework::ViewShadow* views, const AxmlElement& el,
                                         uint32_t parent_view_id, InflateStats& stats) {
    stats.elements_total++;

    // <include layout="@layout/other"/>
    if (el.name == "include") {
        // Namespace law (same trap as the <view class> form documented
        // below): the include `layout` attribute carries NO namespace —
        // attr(n, "") matches any ns; the android-ns default lookup always
        // missed it and every include silently degraded to "unresolved".
        const AxmlAttribute* lay = el.attr("layout", "");
        // S99 FIX (babydots AppCompatDelegateImpl.createSubDecor pc=326
        // evidence chain): aapt2 compiles layout="@layout/x" as a typed
        // REFERENCE whose raw string is frequently STRIPPED (resource
        // shrinker/shorten-paths builds — e.g. appcompat's
        // abc_screen_content_include riding res/rY.xml). The old handler
        // stringified the attr and read an empty name → the include
        // silently resolved to NOTHING → the ContentFrameLayout child of
        // abc_screen_content_include never existed →
        // subDecor.findViewById(action_bar_activity_content) = null →
        // ContentFrameLayout.setAttachListener NPE → onCreate dead.
        // AOSP law (LayoutInflater.parseInclude): the layout attr is a
        // resource ID — read the compiled reference value directly.
        uint32_t included_resid = 0;
        std::string ref_name;
        if (lay) {
            if (lay->value.is_reference()) {
                included_resid = lay->value.ref_id;
            } else {
                auto ref = parse_ref(!lay->raw_value.empty()
                                         ? lay->raw_value
                                         : lay->value.string_value);
                if (ref.kind == RefKind::LAYOUT) ref_name = ref.name;
            }
        }
        uint32_t created = 0;
        if (included_resid != 0 || !ref_name.empty()) {
            auto id = included_resid != 0
                          ? std::optional<uint32_t>(included_resid)
                          : arsc_.find_id("", "layout", ref_name);
            if (id) {
                auto path = arsc_.apk_path_for(*id, apk_entries_);
                if (!path) path = find_apk_file("layout", ref_name);
                if (path) {
                    std::vector<uint8_t> xml = apk_.extract_entry_cached(*path);
                    if (xml.empty()) xml = apk_.extract_entry(apk_path_, *path);
                    AxmlParser sub;
                    if (!xml.empty() && sub.parse(xml)) {
                        stats.includes_expanded++;
                        // ── F-C4-603 (W12): AOSP parseInclude
                        // id/params override law. LayoutInflater.parseInclude
                        // (API 34 source; developer.android.com layout-resource
                        // docs, verified W12): when the <include> TAG itself
                        // carries android:id, the INCLUDED ROOT gets that
                        // id ("Overrides the ID given to the root view in the
                        // included layout" — view.setId(id), so findViewById
                        // finds it); layout_width/layout_height on the tag
                        // override the root's own, and the docs pin the
                        // coupling: height is "only effective if
                        // layout_width is also declared" (and vice versa) —
                        // AOSP applies the LayoutParams override only when
                        // BOTH are present, while the id override applies
                        // alone. Live kill (Nextcloud 35.0.2
                        // activity_show_error.xml):
                        //   <include android:id="@+id/empty_list"
                        //            layout="@layout/empty_list" />
                        // — the engine inflated the subtree but kept the
                        // inner root id, so ViewBindings' findViewById(
                        // R.id.empty_list) answered null → binding.bind
                        // null-field NPE (concat(null)) → the ShowError
                        // flow died. Same shape for every databinding/
                        // viewbinding that binds an included root by the
                        // include-tag id.
                        uint32_t inc_override_id = 0;
                        std::string inc_id_name;
                        int inc_w = INT_MIN, inc_h = INT_MIN;
                        const AxmlAttribute* inc_id = el.attr("id", "");
                        if (inc_id) {
                            inc_override_id = resolve_id_attr(inc_id, stats);
                            if (!inc_id->raw_value.empty()) {
                                auto r = parse_ref(inc_id->raw_value);
                                inc_id_name = r.name;
                            }
                        }
                        const AxmlAttribute* inc_wa = el.attr("layout_width", "");
                        if (inc_wa) inc_w = resolve_size_or_match(inc_wa, stats);
                        const AxmlAttribute* inc_ha = el.attr("layout_height", "");
                        if (inc_ha) inc_h = resolve_size_or_match(inc_ha, stats);
                        // ── F-NEW-641 (CS-1.5, #599): AOSP parseInclude
                        // PLAIN-ROOT law. The old code inflated the
                        // included root's CHILDREN directly into the
                        // parent — that is the <merge> semantics — and
                        // gated the id/params override on
                        // children.size()==1, so every include of a
                        // plain multi-child root (a) DROPPED the included
                        // root view entirely and (b) never applied the
                        // include-tag android:id.
                        // Live kill (jp.takke.cpustats v2.2.2 vc26,
                        // F-Droid sha16 56e916543f7cb36d):
                        // activity_main.xml has 8 ×
                        //   <include android:id="@+id/coreN"
                        //            layout="@layout/activity_preview_core"/>
                        // with a 2-child RelativeLayout root — the row
                        // roots never existed, coreN ids landed nowhere,
                        // hideAllCoreFreqInfo's first
                        // findViewById(R.id.core1).setVisibility →
                        // f141-null-recv NPE → APP-BOUNDARY unwind →
                        // F-NEW-233 DEFAULT_BACKGROUND_ONLY (measured:
                        // the ScrollView census showed children=18 =
                        // 9 includes × 2 spliced inner children; only
                        // freqImage/freqText1 — the roots' OWN inner ids
                        // — were findable, core1..core8/freq were not).
                        // AOSP law (LayoutInflater.parseInclude, API 34
                        // source + developer.android.com include docs):
                        //   · <merge root: children splice into the
                        //     parent, NO id/params override applies;
                        //   · PLAIN root: the root itself inflates as the
                        //     single child under the include's parent,
                        //     the tag's android:id overrides the root's
                        //     (view.setId), and layout_width/height (BOTH
                        //     required) override the root's params.
                        // Supersedes the W12 single-child luck case
                        // (F-C4-603: the override used to land on the lone
                        // spliced child — a merge-shaped accident that
                        // happened to satisfy Nextcloud's empty_list
                        // viewbinding; the root law serves that case too:
                        // the binding id belongs to the ROOT).
                        const bool inc_is_merge = sub.root().name == "merge";
                        if (inc_is_merge) {
                            for (const auto& child : sub.root().children)
                                created = inflate_element(views, child,
                                                          parent_view_id,
                                                          stats);
                        } else {
                            created = inflate_element(views, sub.root(),
                                                      parent_view_id, stats);
                        }
                        // AOSP applies the override to the INCLUDED ROOT
                        // (plain-root case only; merge keeps its own ids).
                        if (!inc_is_merge && inc_override_id != 0 &&
                            created != 0 && views != nullptr) {
                            auto* inc_node = views->find_node(created);
                            if (inc_node != nullptr) {
                                inc_node->android_view_id =
                                    (int32_t)inc_override_id;
                                if (!inc_id_name.empty())
                                    inc_node->android_id_name = inc_id_name;
                                // AOSP/docs: LayoutParams override needs BOTH
                                // width and height on the include tag; either
                                // alone is ignored.
                                if (inc_w != INT_MIN && inc_h != INT_MIN) {
                                    inc_node->width = inc_w;
                                    inc_node->height = inc_h;
                                }
                                stats.ids_overridden++;
                            }
                        }
                        return created;
                    }
                }
            }
        }
        stats.warnings.push_back("include unresolved");
        return 0;
    }

    // <requestFocus/> etc — no view
    if (el.name == "requestFocus" || el.name == "requestLayout" || el.name == "tag") return 0;

    std::string class_desc;
    // S62+ (AOSP LayoutInflater.createViewFromTag law): the custom-view form
    // <view class="com.example.MyView"> carries the class attribute with NO
    // namespace — upstream reads it via getAttributeValue(null, "class").
    // The AXML parser gives no-namespace attributes ns="", so the lookup must
    // use the namespace-agnostic form (attr(n, "") matches any ns). The
    // android-ns-default lookup previously missed it and degraded real custom
    // views to generic Landroid/view/View; (anuto GameView never constructed).
    const AxmlAttribute* class_attr = el.attr("class", "");
    if (class_attr) class_desc = class_to_descriptor(!class_attr->raw_value.empty()
                                                     ? class_attr->raw_value
                                                     : class_attr->value.string_value);
    else class_desc = class_to_descriptor(el.name);

    // ── SECONDARY CAMPAIGN V4 (generic-tag DEX-existence law) ─────────
    // AOSP LayoutInflater.createViewFromTag: a short tag is a PLATFORM
    // widget name — either a known mapping or a real platform class.
    // The old fallback silently created a generic Landroid/view/View;
    // leaf for ANY unknown short tag, losing the real class identity
    // (a custom/platform ViewGroup became a content-less leaf — children
    // attached but container measure/layout semantics were lost).
    // Generic law: resolve against the platform packages BY DEX
    // EXISTENCE (the APK's bundled dex is the authority — bundled
    // platform-family classes keep their real identity); when nothing
    // matches, the generic-View degradation is recorded as EXPLICIT
    // evidence, never silent.
    if (class_desc == "Landroid/view/View;" && !class_attr &&
        el.name.find('.') == std::string::npos &&
        el.name != "view" && el.name != "View" &&
        dex_class_exists_hook_) {
        static const char* kPlatformPkgs[] = {
            "android/widget", "android/view", "android/webkit",
            "com/android/internal/widget",
        };
        bool resolved = false;
        for (const char* pkg : kPlatformPkgs) {
            std::string cand = std::string("L") + pkg + "/" + el.name + ";";
            if (dex_class_exists_hook_(cand)) {
                class_desc = cand;
                resolved = true;
                std::cerr << "[V4-TAG] unknown short tag <" << el.name
                          << "> resolved via DEX existence → " << cand
                          << std::endl;
                break;
            }
        }
        if (!resolved) {
            if (stats.warnings.size() < 64)
                stats.warnings.push_back("unknown tag '" + el.name +
                                         "' inflated as generic View "
                                         "(not in DEX)");
            std::cerr << "[V4-TAG] unknown short tag <" << el.name
                      << "> not in DEX — generic View leaf (evidence"
                      << " recorded, not silent)" << std::endl;
        }
    }

    // <merge> → inflate children into parent directly
    if (el.name == "merge") {
        // G10 FIX-G10-003 (AOSP LayoutInflater merge law): <merge> has no
        // view of its own — its children attach DIRECTLY to the parent.
        // At the ROOT (parent_view_id == 0) the attach target is the window
        // content frame (PhoneWindow DecorView contentParent) — synthesize
        // one FrameLayout so ALL merged children land under ONE rendered
        // root. Returning the LAST merged child orphaned every earlier
        // subtree (billthefarmer: the main editor ViewSwitcher never
        // rendered; only the FAB switcher under the returned id survived).
        if (parent_view_id == 0) {
            uint32_t decor = views->create_view("Landroid/widget/FrameLayout;");
            if (auto* dn = views->find_node(decor)) {
                dn->lp_width = -1;    // window content frame fills the window
                dn->lp_height = -1;
            }
            for (const auto& child : el.children)
                inflate_element(views, child, decor, stats);
            return decor;
        }
        for (const auto& child : el.children)
            inflate_element(views, child, parent_view_id, stats);
        return parent_view_id;
    }

    uint32_t view_id = views->create_view(class_desc);
    auto* node = views->find_node(view_id);
    if (!node) return 0;
    stats.views_created++;
    if (parent_view_id) views->add_child(parent_view_id, view_id);

    // ── S124 THEME-OVERLAY (android:theme subtree law) ──────────────────
    // AOSP MaterialComponents ThemeOverlay law (MaterialThemeOverlay.wrap):
    // a view tag carrying android:theme=@style/… wraps its ENTIRE subtree's
    // inflation context in a ContextThemeWrapper that applies the referenced
    // style — every theme-attr resolution below (the view's own ctor attrs
    // included) consults the overlay FIRST; keys the overlay does not define
    // fall through to the base theme. Balanced push/pop with a depth cookie
    // (ResourceRuntime::ensure_loaded also clears leaked scopes defensively).
    uint32_t overlay_cookie = 0;
    if (const AxmlAttribute* th = el.attr("theme", "android")) {
        uint32_t overlay_resid = 0;
        if (th->value.is_reference()) overlay_resid = th->value.ref_id;
        else {
            std::string sv = !th->raw_value.empty() ? th->raw_value
                                                    : th->value.string_value;
            if (sv.rfind("@style/", 0) == 0) {
                if (auto id = arsc_.find_id("", "style", sv.substr(7)))
                    overlay_resid = *id;
            }
        }
        if (overlay_resid != 0) {
            overlay_cookie = resources::ThemeEngine::instance().push_overlay(overlay_resid);
            stats.theme_overlays_pushed++;
        }
    }

    Attrs a;
    apply_element_attrs(*node, el, a, stats);

    // ── S28 ViewStub.inflate law (capture) ─────────────────────────────
    // AOSP ViewStub: the <ViewStub android:layout="@layout/x"> tag carries
    // the REAL layout to inflate lazily. The inflater keeps the stub as a
    // leaf; ViewStub.inflate() (the bridge arm) re-inflates that layout and
    // replaces the stub in its parent. Without capturing android:layout the
    // stub can never satisfy its contract and every app calling
    // stub.inflate().getLayoutParams() NPEs (live kill: anothermonitor
    // ActivityMain.onCreate pc=1778 — mLWelcome null because
    // ViewStub.inflate answered STUBBED null, TR-classified in S28).
    if (class_desc == "Landroid/view/ViewStub;") {
        const AxmlAttribute* sla = el.attr("layout", "android");
        if (sla) {
            if (sla->value.is_reference()) {
                node->stub_layout_resid = sla->value.ref_id;
            } else {
                std::string sv = !sla->raw_value.empty() ? sla->raw_value
                                                         : sla->value.string_value;
                if (sv.rfind("@layout/", 0) == 0) {
                    if (auto lid = arsc_.find_id("", "layout", sv.substr(8)))
                        node->stub_layout_resid = *lid;
                }
            }
            static const bool stub_diag =
                std::getenv("MINIANDROID_STUB_DIAG") != nullptr;
            if (stub_diag) {
                std::cerr << "[STUB-CAPTURE] view=" << view_id
                          << " layout_resid=0x" << std::hex
                          << node->stub_layout_resid << std::dec << std::endl;
            }
        }
    }

    // android:id
    const AxmlAttribute* ida = el.attr("id");
    if (ida) {
        uint32_t aid = resolve_id_attr(ida, stats);
        if (aid) node->android_view_id = (int32_t)aid;
        static const bool inflate_diag = std::getenv("MINIANDROID_INFLATE_DIAG") != nullptr;
        if (inflate_diag) {
            std::cerr << "[INFLATE-DIAG] el=" << el.name
                      << " ida=" << (ida ? "YES" : "NO")
                      << " aid=0x" << std::hex << aid << std::dec
                      << " raw=\"" << (!ida->raw_value.empty() ? ida->raw_value
                                                               : ida->value.string_value)
                      << "\" view=" << view_id << std::endl;
        }
        if (!ida->raw_value.empty()) {
            auto ref = parse_ref(ida->raw_value);
            node->android_id_name = ref.name;
        }
        if (node->android_id_name.empty() && aid) {
            // aapt strips the raw string for compiled @id/name references —
            // resolve the name through resources.arsc (id → key name) so
            // RelativeLayout sibling rules can bind by name.
            if (id_names_.empty()) {
                for (auto& [rid, nm] : arsc_.list_type("", "id"))
                    id_names_[rid] = nm;
            }
            auto it = id_names_.find(aid);
            if (it != id_names_.end()) node->android_id_name = it->second;
        }
    }
    // ── S25-W1b (PH1): the AOSP View tag law — axml android:tag transfer ─
    // AOSP LayoutInflater stamps android:tag onto the View's mTag exactly
    // like android:id stamps the id — the attribute is part of the INFLATE
    // contract, not a runtime call. DataBinding compilers stamp binding
    // tags on wrapped-layout roots (flip_a_coin: "binding_1" on the
    // activity_main root) and View.getTag() is the bind() entry contract;
    // the engine decoded the attribute only for fragment containers
    // (F-NEW-339/F-C4-614) — the general transfer was missing, so
    // DataBindingUtil.bind(root) answered null and the generated
    // ActivityMainBinding.setPresenter NPE'd (onCreate pc=22, baseline
    // rc=1 ×3). STRING-kind payload; reference tags resolve as their
    // literal form (honest limitation, none in the current corpus).
    if (const AxmlAttribute* vta = el.attr("tag", "android")) {
        std::string vtag = !vta->raw_value.empty() ? vta->raw_value
                                                   : vta->value.string_value;
        if (!vtag.empty()) {
            node->default_tag.kind =
                framework::ViewShadow::ViewNode::TagValue::STRING;
            node->default_tag.string_val = vtag;
            static const bool inflate_diag =
                std::getenv("MINIANDROID_INFLATE_DIAG") != nullptr;
            if (inflate_diag)
                std::cerr << "[S25-W1-TAG] android:tag=\"" << vtag
                          << "\" -> view=" << view_id << " el=" << el.name
                          << std::endl;
        }
    }
    // ── F-NEW-339 (AOSP FragmentLayoutInflaterFactory law) ──────────────
    // A <fragment> short tag instantiates the fragment named in
    // android:name (or class=) through the FragmentFactory and attaches
    // it with the XML id + tag; the tag's view node is the fragment's
    // CONTAINER (the engine's to_started drain attaches onCreateView's
    // view inside it). Reported AFTER the element attrs (id included)
    // were applied so findFragmentById/find_by_android_id both resolve.
    static const bool f339_dbg = std::getenv("MINIANDROID_F339_DIAG") != nullptr;
    if (f339_dbg && el.name == "fragment")
        std::cerr << "[F339-DBG] fragment tag at view=" << view_id
                  << " hook=" << (fragment_tag_hook_ ? "SET" : "EMPTY")
                  << std::endl;
    if (el.name == "fragment" && fragment_tag_hook_) {
        const AxmlAttribute* na = el.attr("name", "android");
        if (!na) na = class_attr;   // AOSP law: the class= fallback form
        std::string fname = na ? (!na->raw_value.empty()
                                      ? na->raw_value
                                      : na->value.string_value)
                               : "";
        const AxmlAttribute* ta = el.attr("tag", "android");
        std::string ftag = ta ? (!ta->raw_value.empty()
                                     ? ta->raw_value
                                     : ta->value.string_value)
                              : "";
        if (!fname.empty()) {
            // F-C4-617: carry the element's OWN attrs (onInflate reads
            // app:navGraph / theme attrs from them). commit_now=false:
            // the AOSP <fragment> short-tag path adds the fragment to the
            // pending transactions (NOT commitNow) — the attach stays at
            // the host's created window (F-M40-909 preserves the previous
            // deferred-drain behavior for this path).
            fragment_tag_hook_(view_id, class_to_descriptor(fname), ftag,
                               node->android_view_id,
                               to_attr_records(el.attributes),
                               /*commit_now=*/false);
        }
    }

    // ── F-C4-614 (W14): the FragmentContainerView android:name law ──────
    // Real androidx (fragment-1.8.5 sources, vendored this wave):
    //   FragmentLayoutInflaterFactory.onCreateView:
    //     if (FragmentContainerView.class.getName().equals(name))
    //         return new FragmentContainerView(context, attrs,
    //                                          mFragmentManager);
    //   FragmentContainerView internal ctor:
    //     name = attrs.classAttribute ?: styleable android:name
    //     if (name != null && fm.findFragmentById(id) == null) {
    //         containerFragment = fm.fragmentFactory.instantiate(
    //             context.classLoader, name);
    //         containerFragment.mFragmentId = id;
    //         containerFragment.mContainerId = id;
    //         containerFragment.mTag = tag;
    //         containerFragment.onInflate(context, attrs, null);
    //         fm.beginTransaction().setReorderingAllowed(true)
    //           .add(this, containerFragment, tag)
    //           .commitNowAllowingStateLoss();
    //     }
    // The engine previously created the FCV element as a plain container
    // view — the NAMED fragment was never instantiated and never committed,
    // so every navigation app died at its first findFragmentById cast
    // (itsfrz #489: "null cannot be cast to non-null type
    // androidx.navigation.fragment.NavHostFragment" ×3 — the named
    // NavHostFragment simply never existed). LAW: the SAME
    // FragmentTagHook as the <fragment> tag fires for any
    // *FragmentContainerView element carrying android:name/class — the
    // engine-side instantiate_fragment_tag performs the FragmentFactory
    // no-arg ctor + the synthetic add (container = the xml id) on the
    // SAME committed queue the DEX path uses; the F-NEW-304 lifecycle
    // drains own onAttach/onCreate/onCreateView and attach the view
    // inside the FCV node. android:id is REQUIRED (the real FCV throws
    // ISE without one — here an honest miss is logged instead).
    if (fragment_tag_hook_ &&
        el.name.size() > 21 &&
        el.name.compare(el.name.size() - 21, 21, "FragmentContainerView") ==
            0) {
        const AxmlAttribute* fna = el.attr("name", "android");
        if (!fna) fna = class_attr;  // class= fallback, same AOSP law
        std::string frag_name =
            fna ? (!fna->raw_value.empty() ? fna->raw_value
                                           : fna->value.string_value)
                : "";
        if (!frag_name.empty()) {
            if (node->android_view_id != 0) {
                const AxmlAttribute* fta = el.attr("tag", "android");
                std::string frag_tag =
                    fta ? (!fta->raw_value.empty()
                               ? fta->raw_value
                               : fta->value.string_value)
                        : "";
                // F-M40-909: commit_now=true — the AOSP
                // FragmentContainerView android:name contract is
                // commitNowAllowingStateLoss: the fragment attaches
                // SYNCHRONOUSLY during the FCV constructor (i.e. during
                // setContentView), so the app's own onCreate body can
                // findFragmentById(...).navController immediately after
                // setContentView (the itsfrz tictactoe-5 lazy ISE
                // frontier: "NavController cannot be created before the
                // fragment is attached").
                fragment_tag_hook_(view_id,
                                   class_to_descriptor(frag_name),
                                   frag_tag, node->android_view_id,
                                   to_attr_records(el.attributes),
                                   /*commit_now=*/true);
            } else {
                static bool f614_miss_logged = false;
                if (!f614_miss_logged) {
                    f614_miss_logged = true;
                    std::cerr
                        << "[F614-FCV] " << el.name
                        << " with android:name=\"" << frag_name
                        << "\" but NO android:id — fragment not "
                           "instantiated (real FCV throws ISE here)"
                        << std::endl;
                }
            }
        }
    }

    // G11 FIX-G11-001 (AOSP LayoutInflater.createView law): a fully-qualified
    // app-class tag is an INSTANTIATION. Execute the class's real DEX
    // constructor BEFORE XML children inflate — the constructor itself may
    // build the child hierarchy (CalculatorDisplay.<init> inflates
    // calculator_display.xml into itself via LayoutInflater.inflate(res, this)).
    // App-class test is a pure descriptor gate (framework prefixes excluded);
    // the hook re-verifies the class actually exists in the app DEX.
    //
    // F-NEW-283: DEX-EXISTENCE CONSTRUCTOR AUTHORITY. The AOSP authority the
    // ADDITIONAL-AUDIT P1-3 note states is "does the class exist in the APK
    // DEX" — NOT the package prefix. The prefix gate above predates that law
    // and blanket-suppresses the whole Landroid/ tree — including
    // support-v7/androidx classes that ARE shipped in the app DEX. Live face
    // (Simple Calculator com.simplemobiletools.calculator vc8):
    // Landroid/support/v7/widget/Toolbar; is a real DEX class, but the prefix
    // gate skipped its <init>, so the ctor-initialized measure-scratch int[]
    // fields stayed null and Toolbar.onMeasure pc=152 died with aput-null NPE
    // (→ APP BOUNDARY → white screen). Gate = prefix rule OR DEX existence
    // (probe result cached per descriptor — classes cannot disappear).
    bool f283_in_dex = false;
    if (dex_class_exists_hook_) {
        // GP S224 (issue #583): the per-descriptor thread_local f283 cache
        // is REMOVED. Evidence: the cache keyed ONLY on the class descriptor
        // — no APK identity, no DEX generation, no invalidation hook. Same
        // process + thread: APK A (no Landroid/support/v7/widget/Toolbar;)
        // cached false; Simple Calculator vc8 (Toolbar IS in its DEX) then
        // read the stale false → the ctor hook skipped → uninitialized
        // measure-scratch fields → onMeasure pc=152 aput-null NPE → white
        // screen REPRODUCED from cache state alone. The probe behind the
        // hook is the O(1) class index (their own profiling note) — the
        // cache bought nothing and poisoned cross-APK sequencing.
        f283_in_dex = dex_class_exists_hook_(node->class_desc);
    }
    if (custom_view_ctor_hook_ &&
        (is_app_class_descriptor(node->class_desc) || f283_in_dex)) {
        // F-NEW-197 XML-AttributeSet law: the constructor receives the SAME
        // XML attribute set AOSP passes (AttributeSet argument) — the parsed
        // attrs travel with the call so obtainStyledAttributes can resolve
        // styleable slots from the XML (AOSP precedence: XML > style >
        // theme > caller default).
        const bool constructed =
            custom_view_ctor_hook_(view_id, node->class_desc, el.attributes);
        if (!constructed) {
            // GP S224 (issue #583): AOSP LayoutInflater law — a class that
            // EXISTS in the app DEX but whose constructor is missing/failing
            // is an INFLATION FAILURE, not a usable View. AOSP createView
            // surfaces the failure (InflateException); it never returns a
            // half-constructed view to keep inflating onto. Three states
            // distinguished: DEX class absent → honest non-app tag path
            // (continue, framework shadow owns it); DEX class present +
            // ctor failed → construction_failed on the node + first-failure
            // warning + XML subtree ABORTED (children of a poisoned node
            // are not inflated — a ctor may already have partially built
            // them); DEX class present + ctor OK → unchanged.
            node->construction_failed = true;
            stats.ctor_failures++;
            if (stats.warnings.size() < 64)
                stats.warnings.push_back(
                    "custom-view constructor FAILED (DEX class present, "
                    "inflation transaction aborted at this node): " +
                    node->class_desc);
            // ── subtree abort: skip the XML children (see above). ──
        }
    }

    // children
    // GP S224: a construction-FAILED node does not take XML children —
    // the inflation transaction aborts at this node (AOSP InflateException
    // semantics; the constructor-failed state stays visible on the node).
    uint32_t last_child = 0;
    for (const auto& child : el.children) {
        if (node->construction_failed) break;
        uint32_t cid = inflate_element(views, child, view_id, stats);
        if (cid) last_child = cid;
    }
    (void)last_child;
    // G10 FIX-G10-002b (AOSP ViewAnimator law): ViewAnimator.initView calls
    // showOnly(mWhichChild=0) — at inflation only the FIRST child is
    // visible; the rest are GONE until showNext/showPrevious. Without this
    // both switcher children render overlapped (billthefarmer FABs drew
    // edit-over-accept; the preview MarkdownView covered the editor).
    if (node->class_desc.find("ViewSwitcher") != std::string::npos ||
        node->class_desc.find("ViewFlipper") != std::string::npos ||
        node->class_desc.find("ViewAnimator") != std::string::npos) {
        for (size_t i = 1; i < node->children.size(); i++) {
            if (auto* cn = views->find_node(node->children[i]))
                cn->visibility = 8;   // GONE (ViewAnimator.showOnly(0) law)
        }
    }
    // S124 THEME-OVERLAY: the subtree scope ends here (AOSP ContextThemeWrapper
    // is scoped to the themed view and its descendants).
    if (overlay_cookie) resources::ThemeEngine::instance().pop_overlay(overlay_cookie);

    // ── F-NEW-309 (AOSP ViewGroup.generateLayoutParams law) ────────────
    // AOSP LayoutInflater.inflate → root.generateLayoutParams(childAttrs)
    // for EVERY child: the generated LayoutParams is the PARENT's own
    // subclass, constructed from THIS child's attrs — android:
    // layout_gravity among them (solitaire DrawerLayout → NavigationView:
    // 0x00800003). For a DEX-defined parent the generation executes the
    // parent's real DEX (Context, AttributeSet) LayoutParams ctor via the
    // executor hook (same dual gate as the view-ctor hook: prefix filter
    // OR DEX existence — DrawerLayout lives under Landroid/support/ AND in
    // the APK DEX). 0 = law not applicable → ROOT-055's semantic
    // materialization stands (AOSP ViewGroup default).
    if (generate_child_lp_hook_ && parent_view_id != 0) {
        if (const auto* pnode = views->find_node(parent_view_id)) {
            const std::string pcls = pnode->class_desc;
            bool parent_in_dex = false;
            if (!pcls.empty() && dex_class_exists_hook_) {
                static thread_local std::unordered_map<std::string, bool>
                    f309_cache;
                auto it = f309_cache.find(pcls);
                if (it != f309_cache.end()) {
                    parent_in_dex = it->second;
                } else {
                    parent_in_dex = dex_class_exists_hook_(pcls);
                    f309_cache.emplace(pcls, parent_in_dex);
                }
            }
            if (!pcls.empty() &&
                (is_app_class_descriptor(pcls) || parent_in_dex)) {
                generate_child_lp_hook_(view_id, pcls, el.attributes,
                                         parent_view_id);
            }
        }
    }
    return view_id;
}

void LayoutInflater::apply_element_attrs(framework::ViewShadow::ViewNode& node,
                                         const AxmlElement& el_in, Attrs& a, InflateStats& stats) {
    // ── S68 W2 (A1/A10): ?attr/theme attribute pre-pass ──────────────────
    // AOSP TypedValue law: TYPE_ATTRIBUTE (0x02) values ("?attr/name") are
    // resolved through the CONTEXT THEME at inflation time — the resolved
    // value replaces the attribute for EVERY downstream consumer (text
    // color, background, textSize, visibility, ...). Resolved here ONCE on
    // a mutable element copy so no consumer can misread an attr id as a
    // resource id. Unresolved app attrs fall back to the View default
    // (AOSP behavior); unresolved FRAMEWORK attrs are reported.
    AxmlElement el = el_in;
    {
        static const bool w2diag = std::getenv("MINIANDROID_W2_DIAG") != nullptr;
        for (auto& at : el.attributes) {
            if (at.value.type != DataType::ATTRIBUTE) continue;
            auto tv = resources::ResourceRuntime::instance().resolve_theme_attr_typed(
                apk_path_, at.value.ref_id);
            if (tv) {
                if (w2diag)
                    fprintf(stderr, "[W2-ATTR] ?0x%08x -> type=%d data=0x%x\n",
                            at.value.ref_id, (int)tv->type, (int)tv->data);
                at.value = *tv;
                stats.theme_attrs_resolved++;
            } else {
                stats.unresolved_theme_attrs++;
                if ((at.value.ref_id >> 24) == 0x01)
                    fprintf(stderr,
                            "[W2-ATTR] framework attr 0x%08x DEFERRED-BY-CONTRACT "
                            "(no theme value, no framework default)\n",
                            at.value.ref_id);
            }
        }
    }
    auto raw_of = [&](const AxmlAttribute* at) -> std::string {
        if (!at) return "";
        return !at->raw_value.empty() ? at->raw_value : at->value.string_value;
    };

    // style attr (may be a style name literal "@style/Foo" or reference)
    const AxmlAttribute* style_attr = el.attr("style", "");
    if (style_attr) {
        std::string sv = raw_of(style_attr);
        if (sv.empty() && style_attr->value.is_reference()) {
            // M3 FIX-M3-002c (compiled-reference law): modern aapt2 emits
            // style="@style/Name" as a typed REFERENCE with NO raw string —
            // the reference id IS the style id. Old-aapt APKs carry the raw
            // "@style/Name" string (handled below). Without this branch the
            // style bag was silently skipped for every aapt2-built APK
            // (fixture m3_style_weight: buttons lost ALL style geometry).
            apply_style(node, a, style_attr->value.ref_id, stats);
        } else if (!sv.empty()) {
            auto ref = parse_ref(sv);
            if (ref.kind == RefKind::STYLE) apply_style_by_name(node, a, ref.name, stats);
            else if (sv[0] == '@') {
                auto id = arsc_.find_id("", "style", sv.substr(1));
                if (id) apply_style(node, a, *id, stats);
            }
        }
    }

    // ── S124 THEME-BASE (AOSP View-ctor defStyleAttr law) ─────────────────
    // AttributeResolution.cpp ApplyStyle priority (source-quoted): "we
    // prioritize values coming from, first XML attributes, then XML style,
    // then default style, and finally the theme." A framework widget tag
    // with NO explicit style= inherits its DEFAULT widget template (Button
    // ctor passes android.R.attr.buttonStyle; the theme maps the attr to
    // the widget style). Applied HERE — after the style= walk, before the
    // direct-attr walk — so the first-writer slots give the correct order:
    // XML attrs > style= bag > defStyleAttr bag. Custom views carry
    // defStyleAttr 0 (AOSP View(Context, AttributeSet) law) — table answers 0.
    if (!style_attr) {
        uint32_t def_style_attr = resources::ThemeEngine::framework_def_style_attr(el.name);
        if (def_style_attr != 0) {
            uint32_t def_style_resid = resources::ResourceRuntime::instance()
                                           .resolve_def_style_resid(apk_path_, def_style_attr);
            if (def_style_resid != 0) {
                apply_style(node, a, def_style_resid, stats);
                stats.def_style_applied++;
            }
        }
    }

    for (const auto& at : el.attributes) {
        if (at.ns != "android" && at.ns != "app") continue;
        const std::string& n = at.name;
        const std::string raw = raw_of(&at);

        if (n == "layout_width") a.layout_width = resolve_size_or_match(&at, stats), a.width_set = true;
        else if (n == "layout_height") a.layout_height = resolve_size_or_match(&at, stats), a.height_set = true;
        else if (n == "layout_margin") { a.ml = a.mt = a.mr = a.mb = parse_dim_attr(&at, stats); a.margin_set = true; }
        // F-NEW-361 (CONT-66): the API-26 MarginLayoutParams axis margins.
        // AOSP ViewGroup.MarginLayoutParams(c, attrs): layout_marginHorizontal
        // sets leftMargin=rightMargin; layout_marginVertical sets
        // topMargin=bottomMargin; explicit single-edge margins win over the
        // axis forms. The attrs were never parsed — microtimer v8's keypad
        // rows (layout_marginHorizontal=@dimen/button_margin_out=2.5dp)
        // laid out full-width with buttons 360px instead of the XML-true
        // 356px inset pair. (Named residual: AOSP resolves the
        // axis-vs-single precedence by TYPE after reading ALL attrs, not by
        // XML file order; the corpus has no conflicting single+axis files.)
        else if (n == "layout_marginHorizontal") { a.ml = a.mr = parse_dim_attr(&at, stats); a.margin_set = true; }
        else if (n == "layout_marginVertical") { a.mt = a.mb = parse_dim_attr(&at, stats); a.margin_set = true; }
        else if (n == "layout_marginLeft") a.ml = parse_dim_attr(&at, stats), a.margin_set = true;
        else if (n == "layout_marginTop") a.mt = parse_dim_attr(&at, stats), a.margin_set = true;
        else if (n == "layout_marginRight") a.mr = parse_dim_attr(&at, stats), a.margin_set = true;
        else if (n == "layout_marginBottom") a.mb = parse_dim_attr(&at, stats), a.margin_set = true;
        // R-NEW-410 (S121): marginStart/marginEnd — AOSP MarginLayoutParams
        // (ViewGroup.java MarginLayoutParams(c, attrs)): in LTR start==left,
        // end==right; this runtime resolves the LTR configuration.
        // Ground truth: one.scarecrow.games.OPMT activity_game.xml positions
        // its board buttons with layout_marginStart/End exclusively.
        else if (n == "layout_marginStart") a.ml = parse_dim_attr(&at, stats), a.margin_set = true;
        else if (n == "layout_marginEnd") a.mr = parse_dim_attr(&at, stats), a.margin_set = true;
        else if (n == "padding") a.padding_all = parse_dim_attr(&at, stats);
        // F-NEW-448 (CONT-111): the element's own android:minWidth/minHeight
        // (AOSP View ctor reads them into mMinWidth/mMinHeight; the element
        // tier outranks the style bag per ApplyStyle precedence).
        else if (n == "minWidth") a.min_w = parse_dim_attr(&at, stats);
        else if (n == "minHeight") a.min_h = parse_dim_attr(&at, stats);
        else if (n == "paddingLeft") a.pl = parse_dim_attr(&at, stats);
        else if (n == "paddingTop") a.pt = parse_dim_attr(&at, stats);
        else if (n == "paddingRight") a.pr = parse_dim_attr(&at, stats);
        else if (n == "paddingBottom") a.pb = parse_dim_attr(&at, stats);
        else if (n == "orientation") {
            a.orientation = (raw == "horizontal") ? 0 : 1;
            if (at.value.is_int()) a.orientation = (int)at.value.data;
        }
        else if (n == "gravity") {
            if (at.value.is_int()) a.gravity = (int)at.value.data;
            else a.gravity = gravity_bits(raw);
        }
        else if (n == "layout_gravity") {
            if (at.value.is_int()) a.layout_gravity = (int)at.value.data;
            else a.layout_gravity = gravity_bits(raw);
        }
        else if (n == "layout_weight") {
            a.weight_set = true;   // M3 FIX-M3-002: direct attr beats style bag
            if (at.value.type == DataType::FLOAT) {
                // float bits
                float f; memcpy(&f, &at.value.data, 4);
                a.layout_weight = (int)std::lround(f * 1000.0f);
                a.weight_sum_valid = false;
            } else if (at.value.is_dimension() || at.value.is_int()) {
                a.layout_weight = (int)at.value.data;
            } else a.layout_weight = (int)(atof(raw.c_str()) * 1000.0f);
            if (a.layout_weight == 0 && raw == "1") a.layout_weight = 1000;
        }
        else if (n == "weightSum") a.weight_sum = (float)atof(raw.c_str()), a.weight_sum_valid = true;
        else if (n == "numColumns") {
            // F-S231-B (#585 §5): GridView android:numColumns. "auto_fit"
            // (and the compiled -1) = AOSP AUTO_FIT; positive = fixed
            // column count. Parsed for ANY element (AOSP AbsListView attr,
            // consumed by the GridView layout law in the renderer).
            if (at.value.is_int()) a.grid_num_columns = (int)at.value.data;
            else if (raw == "auto_fit") a.grid_num_columns = -1;
            else a.grid_num_columns = atoi(raw.c_str());
        }
        else if (n == "columnWidth") a.grid_column_width = parse_dim_attr(&at, stats);
        // ── LAYOUT-GEOMETRY-002 (#713): TableLayout column-law XML inputs.
        // AOSP TableRow.LayoutParams.span/column (TableRow.java:95-99) +
        // TableLayout Pass columns ("*" = all; "1,3" = listed ids).
        else if (n == "layout_span") {
            if (at.value.is_int()) a.layout_span = (int)at.value.data;
            else a.layout_span = std::max(1, atoi(raw.c_str()));
        }
        else if (n == "layout_column") {
            if (at.value.is_int()) a.layout_column = (int)at.value.data;
            else a.layout_column = atoi(raw.c_str());  // -1 = UNDEFINED (flow)
            // ── F-NEW-891b (MC16 / #408): layout_column is ONE AOSP attr
            // serving TWO container families — TableLayout's TableRow cells
            // AND GridLayout's cell columns (the same
            // android:layout_column XML name; the CONTAINER type decides
            // the consumer at layout time). This arm sits EARLIER in the
            // else-if chain than the LAYOUT-PIPE-001 GridLayout arm, so
            // a.gl_col stayed -1 for every GridLayout child →
            // gl_resolve_cells' AUTO branch stacked same-cell children into
            // fresh rows (ballBreak: the options overlay grid at row 1 →
            // its Buttons at y=1920/2046, below the 1920px screen). Write
            // BOTH fields here; the GridLayout arm below remains as a
            // harmless secondary.
            a.gl_col = a.layout_column;
        }
        else if (n == "stretchColumns" || n == "shrinkColumns" ||
                 n == "collapseColumns") {
            std::vector<int>* dst = n == "stretchColumns" ? &a.tl_stretch
                                    : n == "shrinkColumns" ? &a.tl_shrink
                                                           : &a.tl_collapse;
            if (raw == "*") {
                if (n == "stretchColumns") a.tl_stretch_all = true;
                else dst->push_back(-2);  // "*" shrink/collapse = every column
            } else {
                size_t p = 0;
                while (p < raw.size()) {
                    size_t q = raw.find(',', p);
                    if (q == std::string::npos) q = raw.size();
                    dst->push_back(atoi(raw.substr(p, q - p).c_str()));
                    p = q + 1;
                }
            }
        }
        else if (n == "verticalSpacing") a.grid_v_spacing = parse_dim_attr(&at, stats);
        else if (n == "horizontalSpacing") a.grid_h_spacing = parse_dim_attr(&at, stats);
        // ── LAYOUT-PIPE-001 (#606 D-wave): real GridLayout params ──
        // columnCount/rowCount (AOSP GridLayout.GridLayout():
        // `if (mHorizontalAxis.definedCount == UNDEFINED) ...` — -1 = the
        // axis derives the count from maxIndex+span) and the per-child
        // LayoutParams cell family layout_row/column/rowSpan/columnSpan
        // (AOSP DEFAULT_SPAN = 1, DEFAULT_ROW/-COLUMN = UNDEFINED = -1).
        else if (n == "columnCount") a.gl_col_count =
            at.value.is_int() ? (int)at.value.data : atoi(raw.c_str());
        else if (n == "rowCount") a.gl_row_count =
            at.value.is_int() ? (int)at.value.data : atoi(raw.c_str());
        else if (n == "layout_row") {
            a.gl_row = at.value.is_int() ? (int)at.value.data : atoi(raw.c_str());
            if (std::getenv("MINIANDROID_F891_DIAG"))
                std::cerr << "[F891-GLPAR-LI] layout_row=" << a.gl_row
                          << " ns=" << at.ns << " on <" << el.name << ">"
                          << std::endl;
        }
        else if (n == "layout_column") a.gl_col =
            at.value.is_int() ? (int)at.value.data : atoi(raw.c_str());
        else if (n == "layout_rowSpan") a.gl_row_span =
            at.value.is_int() ? (int)at.value.data : atoi(raw.c_str());
        else if (n == "layout_columnSpan") a.gl_col_span =
            at.value.is_int() ? (int)at.value.data : atoi(raw.c_str());
        // layoutDirection (AOSP View.java LAYOUT_DIRECTION_LTR/RTL/INHERIT/
        // LOCALE; the XML default is INHERIT). Resolution happens in
        // measure_layout's top-down walk — the parse stores the REQUEST.
        else if (n == "layoutDirection") {
            if (at.value.is_int()) a.layout_dir = (int)at.value.data;
            else if (raw == "ltr") a.layout_dir = 0;
            else if (raw == "rtl") a.layout_dir = 1;
            else if (raw == "locale") a.layout_dir = 3;
            else a.layout_dir = 2;  // inherit
        }
        else if (n == "stretchMode") {
            if (at.value.is_int()) a.grid_stretch_mode = (int)at.value.data;
            else if (raw == "columnWidth") a.grid_stretch_mode = 1;
            else if (raw == "spacingWidth") a.grid_stretch_mode = 2;
            else if (raw == "spacingWidthUniform") a.grid_stretch_mode = 3;
            else a.grid_stretch_mode = 0;
        }
        else if (n == "text") {
            if (at.value.is_reference()) {
                auto val = arsc_.resolve_value(at.value.ref_id);
                if (val && val->is_string()) { a.text = val->string_value; stats.strings_resolved++; }
                else stats.unresolved_refs++;
            } else if (at.value.is_string()) {
                if (!raw.empty() && raw[0] == '@') a.text = resolve_string_ref(parse_ref(raw).name, stats);
                else a.text = raw;
            } else if (!raw.empty()) {
                if (raw[0] == '@') a.text = resolve_string_ref(parse_ref(raw).name, stats);
                else a.text = raw;
            }
        }
        else if (n == "hint") {
            if (at.value.is_reference()) {
                auto val = arsc_.resolve_value(at.value.ref_id);
                if (val && val->is_string()) { a.hint = val->string_value; stats.strings_resolved++; }
            } else a.hint = raw;
        }
        else if (n == "entries") {
            // F-NEW-337 (AOSP AbsSpinner constructor law): android:entries
            // names an array resource; the Spinner builds an ArrayAdapter
            // from it (setAdapter inside the widget ctor — no DEX call) and
            // the widget's visible content is the SELECTED item, default
            // index 0. Resolution is the canonical getStringArray law
            // (F-NEW-319). A Spinner never carries android:text, so writing
            // the selected item into a.text is unambiguous and flows through
            // the generic text pipeline (layout + paint) unchanged.
            // F-NEW-650 (S235-1, #588 Games-g1 lane): the LIST face — a
            // ListView with android:entries (chess start.xml entries=
            // 0x7f020016) builds its adapter INSIDE the ctor and renders
            // ALL entries as rows. The full resolved array is recorded on
            // the ViewNode; the engine's attach wave synthesizes the
            // S191-convention ArrayAdapter and runs the ONE row
            // materializer (the Spinner text face above is untouched).
            if (at.value.is_reference()) {
                auto items = arsc_.resolve_string_array(at.value.ref_id);
                if (items && !items->empty()) {
                    a.text = (*items)[0];
                    if (node.class_desc.find("ListView") !=
                            std::string::npos ||
                        node.class_desc.find("AbsListView") !=
                            std::string::npos ||
                        node.class_desc.find("GridView") !=
                            std::string::npos)
                        node.entries_items = *items;
                } else stats.unresolved_refs++;
            } else stats.unresolved_refs++;
        }
        else if (n == "textSize") {
            // F-NEW-360: textSize referencing @dimen arrives typed REFERENCE
            // — the is_dimension() gate skipped parse_dim_attr entirely and
            // the raw-string fallback answered 0 for numeric "@ref/0x…"
            // raws. The TypedValue law: resolve the reference first.
            if (at.value.is_dimension() || at.value.is_reference())
                a.text_size_px = parse_dim_attr(&at, stats);
            else a.text_size_px = (float)resolve_dimen_px(raw, stats);
            node.text_size_sp = a.text_size_px / metrics_.density;
        }
        else if (n == "textColor") a.text_color = parse_color_attr(&at, stats);
        else if (n == "fontFamily") {
            // G32: AOSP TextView law — fontFamily names a system family
            // (fonts.xml) or an app font; arrives as a raw AXML string.
            a.font_family = raw;
        }
        else if (n == "textAppearance") {
            // G46/GOLDEN-03 §8: AOSP TextView law (applyTextAppearance): the
            // referenced style's textSize applies UNLESS the view sets an
            // explicit textSize (view attrs are read after the appearance →
            // they win). Resolution is GENERIC: app-local style bags go
            // through the canonical bag resolver (key 0x01010095, parent
            // inheritance included); framework styles fall to the byte-
            // verified framework table.
            uint32_t sid = at.value.is_reference() ? at.value.ref_id : 0;
            if (sid != 0) {
                if (!resolve_text_appearance(sid, a, stats)) {
                    stats.unresolved_refs++;
                    stats.warnings.push_back("framework TextAppearance 0x" + [&]{
                        char b[16]; snprintf(b, sizeof b, "%x", sid);
                        return std::string(b); }() + " not in the verified law table");
                }
            }
        }
        else if (n == "textStyle") {
            if (raw.find("bold") != std::string::npos) { a.text_style |= 1; }
            if (raw.find("italic") != std::string::npos) { a.text_style |= 2; }
        }
        else if (n == "lineSpacingMultiplier") {
            // G47: AOSP TextView L1477 — mSpacingMult = a.getFloat(attr, ...).
            // FLOAT typed value: data holds the IEEE-754 bits.
            if (at.value.type == DataType::FLOAT) {
                float f; memcpy(&f, &at.value.data, 4);
                a.line_spacing_mult = f;
            } else a.line_spacing_mult = (float)atof(raw.c_str());
        }
        else if (n == "lineSpacingExtra") {
            // G47: AOSP TextView L1473 — mSpacingAdd =
            // a.getDimensionPixelSize(attr, ...) (px after unit conversion).
            a.line_spacing_add_px = (float)parse_dim_attr(&at, stats);
        }
        else if (n == "elegantTextHeight") {
            // G36: TextView L4485 setElegantTextHeight — uses the font's own
            // hhea box for the font-padding extents instead of the win-clamped
            // maximum.
            a.elegant_text_height = at.value.type == DataType::INT_BOOLEAN
                                          ? at.value.data != 0
                                          : (raw == "true");
        }
        else if (n == "includeFontPadding") {
            // G47: TextView L1440 — mIncludeFontPadding = a.getBoolean(...)
            // (default TRUE — layout must say false explicitly).
            a.include_font_pad = at.value.type == DataType::INT_BOOLEAN
                                          ? at.value.data != 0
                                          : (raw != "false");
        }
        else if (n == "background") {
            // S68 W2 (A1/A10): theme-resolved values arrive as typed
            // INT_HEX/INT_DEC colors (the pre-pass already dereferenced the
            // ?attr indirection) — consume the data directly.
            if (at.value.is_color() || at.value.is_int()) {
                a.bg_color = (uint32_t)at.value.data;
            }
            else if (at.value.is_reference()) {
                uint16_t sel_d = 0;
                std::string p = drawable_file_for_resid(at.value.ref_id, &sel_d);
                if (!p.empty()) { a.bg_drawable = p; a.bg_drawable_density = sel_d; }
                else {
                    auto val = arsc_.resolve_value(at.value.ref_id);
                    if (val && (val->is_color() || val->is_int())) a.bg_color = val->data;
                }
            } else if (at.value.is_color()) {
                // FIND-G06AUDIT-003: aapt2 compiles android:background="#RRGGBB"
                // into a TYPED COLOR Res_value (COLOR_RGB8/ARGB8/...), not a raw
                // string. Res_value COLOR law: data IS the ARGB constant.
                a.bg_color = at.value.data;
                stats.colors_resolved++;
            } else if (!raw.empty() && raw[0] == '#') {
                a.bg_color = li_parse_hex_color(raw);
            } else if (!raw.empty() && raw[0] == '@') {
                auto ref = parse_ref(raw);
                if (ref.kind == RefKind::DRAWABLE) {
                    uint16_t sel_d = 0;
                    std::string p = drawable_file_for_name(ref.name, &sel_d);
                    if (!p.empty()) { a.bg_drawable = p; a.bg_drawable_density = sel_d; }
                } else if (ref.kind == RefKind::COLOR) {
                    a.bg_color = resolve_color(raw, stats);
                }
            }
        }
        else if (n == "src" || n == "srcCompat") {
            if (at.value.is_reference()) {
                uint16_t sel_d = 0;
                std::string p = drawable_file_for_resid(at.value.ref_id, &sel_d);
                if (!p.empty()) { a.src_drawable = p; a.src_drawable_density = sel_d; }
            } else if (!raw.empty() && raw[0] == '@') {
                auto ref = parse_ref(raw);
                if (ref.kind == RefKind::DRAWABLE) {
                    uint16_t sel_d = 0;
                    a.src_drawable = drawable_file_for_name(ref.name, &sel_d);
                    a.src_drawable_density = sel_d;
                }
            }
            // R-NEW-442 (S132 Wave-2): an .svg src is a TEXT-XML asset —
            // parse into bg_vector (the existing vector paint law renders
            // it in the background slot) and clear the bitmap slot so the
            // image decoder does not record an honest-but-loud failure.
            if (a.src_drawable.size() > 4 &&
                a.src_drawable.compare(a.src_drawable.size() - 4, 4, ".svg") == 0) {
                apply_svg_background(node, a.src_drawable, stats);
                a.src_drawable.clear();
                a.src_drawable_density = 0;
            }
        }
        else if (n == "onClick") a.onClick = raw;
        else if (n == "scaleType") {
            // S83-GFX-BASE (§19 ImageView scale-type law). AOSP
            // ImageView.ScaleType declaration order = XML enum ordinal space:
            // matrix 0, fitXY 1, fitStart 2, fitCenter 3, fitEnd 4, center 5,
            // centerCrop 6, centerInside 7. aapt2 compiles the framework attr
            // enum into that ordinal space (value/data) or the string form
            // survives for legacy layouts.
            static const char* kScaleTypeNames[] = {
                "matrix", "fitXY", "fitStart", "fitCenter",
                "fitEnd", "center", "centerCrop", "centerInside"};
            int st = -1;
            if (at.value.is_int()) st = (int)at.value.data;
            if (st < 0) {
                for (int i = 0; i < 8; i++)
                    if (raw == kScaleTypeNames[i]) { st = i; break; }
            }
            a.scale_type = (st >= 0 && st <= 7) ? st : 3;
        }
        else if (n == "visibility") {
            if (at.value.is_int()) {
                // ────────────────────────────────────────────────────────
                // S67 FOUNDATION (F-124, f06_invisible fixture): AOSP
                // View.java visibility-space law. android:visibility is
                // declared in the framework attrs as the enum
                // {visible=0, invisible=1, gone=2}; aapt2 compiles the
                // XML attribute into THAT space. The View flags live in a
                // DIFFERENT space — VISIBLE=0, INVISIBLE=4, GONE=8 — and
                // ViewProps maps them (VIEW_VISIBILITY_VALUES). The raw
                // attr int was passed through unchanged, so an XML-
                // invisible view stored 1 → the renderer's GONE(8) prune
                // missed it and the view drew. (DEX callers of
                // setVisibility already use the 4/8 constants — only the
                // XML path needed the mapping.)
                // ────────────────────────────────────────────────────────
                const int d = (int)at.value.data;
                a.visibility = d == 1 ? 4 : d == 2 ? 8 : (d == 0 ? 0 : d);
            } else {
                a.visibility = raw == "invisible" ? 4 : raw == "gone" ? 8 : 0;
            }
        }
        else if (n == "clickable") a.clickable = (raw == "true") || at.value.is_reference();
        else if (n == "enabled") node.enabled = raw != "false";
        else if (n == "lines") a.num_lines = atoi(raw.c_str());
        else if (n == "singleLine") a.single_line = at.value.is_bool() ? at.value.data != 0 : raw == "true";
        // MG-073 (S98): android:ellipsize — AOSP TextUtils.TruncateAt value
        // names, mapped to the AOSP ordinals (none/start/middle/end/marquee).
        else if (n == "ellipsize") {
            if (raw == "start") a.ellipsize = 1;
            else if (raw == "middle") a.ellipsize = 2;
            else if (raw == "end") a.ellipsize = 3;
            else if (raw == "marquee") a.ellipsize = 4;
            else a.ellipsize = 0;  // "none" + unknown = NONE (loud future fam)
        }
        else if (n == "elevation") a.elevation_px = parse_dim_attr(&at, stats);
        // F-142b (AOSP ImageView.java L1141+ measure contract, XML path):
        // android:maxWidth / android:maxHeight compile to TYPED DIMENSION
        // (or legacy raw "42.000000dip" strings) — parse through the ONE
        // canonical dimension law (same as every other dim attr).
        // android:adjustViewBounds follows the MASTER-2 compiled-boolean
        // law (TYPED 0x12 bool or raw "true" fallback).
        else if (n == "maxWidth") a.max_w = parse_dim_attr(&at, stats);
        else if (n == "maxHeight") a.max_h = parse_dim_attr(&at, stats);
        else if (n == "adjustViewBounds") a.adjust_view_bounds = at.value.is_bool() ? at.value.data != 0 : raw == "true";
        // layout_* relative positioning params (RelativeLayout) — recorded, best-effort
        // MASTER-2 FIX-MEASURE-002b (compiled-boolean law): layout booleans
        // in release-minified AXML carry NO raw string (value type 0x12,
        // data 0/1) — raw=="true" never matched, silently dropping
        // alignParentTop/Bottom/center* (scope v140: every custom view's
        // cgrav stayed 0xffffffff). The boolean is the TYPED value; the raw
        // string is only a fallback for aapt-opt-compiled sources.
        // MASTER-2 FIX-MEASURE-002c (sentinel-OR law): a.layout_gravity's
        // "absent" sentinel is -1; `-1 | bit` stays -1, so alignParent*/
        // center* bits were DEAD on every node without an explicit
        // android:layout_gravity (scope v140 cgrav stayed 0xffffffff).
        // Accumulate from 0 when the sentinel is unset.
        #define RL_GRAVITY_OR(bit) a.layout_gravity = (a.layout_gravity >= 0 ? a.layout_gravity : 0) | (bit)
        else if (n == "layout_alignParentBottom") { bool b = at.value.is_bool() ? at.value.data != 0 : raw == "true"; if (b) { a.rel_align_parent_bottom = true; RL_GRAVITY_OR(0x50); } }
        else if (n == "layout_alignParentTop") { bool b = at.value.is_bool() ? at.value.data != 0 : raw == "true"; if (b) { a.rel_align_parent_top = true; RL_GRAVITY_OR(0x30); } }
        else if (n == "layout_centerHorizontal") { bool b = at.value.is_bool() ? at.value.data != 0 : raw == "true"; if (b) { a.rel_center_horizontal = true; RL_GRAVITY_OR(0x1); } }
        else if (n == "layout_centerInParent") { bool b = at.value.is_bool() ? at.value.data != 0 : raw == "true"; if (b) { a.rel_center_in_parent = true; RL_GRAVITY_OR(0x11); } }
        else if (n == "layout_centerVertical") { bool b = at.value.is_bool() ? at.value.data != 0 : raw == "true"; if (b) { a.rel_center_vertical = true; RL_GRAVITY_OR(0x10); } }
        // FIX-2c: RelativeLayout sibling-dependency rules. The referenced id
        // name (from "@id/name" / "@+id/name") is resolved later, at layout
        // time, against the inflated sibling set (AOSP applies rules against
        // the dependency graph, not raw ids).
        // MASTER-2 FIX-MEASURE-002: the name resolver is shared by the
        // position family AND the ALIGN_* family (the previous alignLeft/
        // alignRight branch had no compiled-reference fallback, so rules
        // like layout_alignLeft="@id/scope" — value type 0x03, no raw
        // string — resolved to EMPTY and were silently dropped; ground
        // truth org.billthefarmer.scope v140 res/v9.xml XScale).
        else if (n == "layout_below" || n == "layout_above" ||
                 n == "layout_toRightOf" || n == "layout_toLeftOf" ||
                 n == "layout_toStartOf" || n == "layout_toEndOf" ||
                 n == "layout_alignLeft" || n == "layout_alignRight" ||
                 n == "layout_alignStart" || n == "layout_alignEnd" ||
                 n == "layout_alignTop" || n == "layout_alignBottom") {
            std::string nm = parse_ref(raw).name;
            // Strip a leading "+" (android:id=@+id/name convention).
            if (!nm.empty() && nm[0] == '+') nm.erase(nm.begin());
            if (nm.empty() && at.value.is_reference()) {
                // compiled reference without raw string: resolve via arsc
                if (id_names_.empty())
                    for (auto& [rid, rnm] : arsc_.list_type("", "id"))
                        id_names_[rid] = rnm;
                auto it = id_names_.find(at.value.ref_id);
                if (it != id_names_.end()) nm = it->second;
            }
            if (n == "layout_below") a.rel_below = nm;
            else if (n == "layout_above") a.rel_above = nm;
            else if (n == "layout_toRightOf") a.rel_right_of = nm;
            else if (n == "layout_toLeftOf") a.rel_left_of = nm;
            // R-NEW-410 (S121): Start/End aliases — AOSP RelativeLayout
            // normalizes START/END onto LEFT/RIGHT under the LTR resolved
            // direction (RelativeLayout.java mRules mapping in
            // getRelativeLayoutParams/TAG rules; this runtime is LTR).
            // LAYOUT-PIPE-001 (#606 D-wave): the runtime now resolves
            // direction per view (layoutDirection walk) — the aliases keep
            // their directionality markers so the RelativeLayout law can
            // mirror them under RTL (AOSP
            // RelativeLayout.LayoutParams.resolveLayoutDirection: END_OF →
            // LEFT_OF when the container resolves RTL).
            else if (n == "layout_toEndOf") { a.rel_right_of = nm;
                                             a.rel_right_of_is_end = true; }
            else if (n == "layout_toStartOf") { a.rel_left_of = nm;
                                                a.rel_left_of_is_start = true; }
            // ALIGN_* edge alignment — own fields, NOT aliases of the
            // position family (AOSP RelativeLayout.ALIGN_LEFT sets mLeft to
            // the anchor's left EDGE; toLeftOf sets mRight BEFORE the
            // anchor's left edge).
            else if (n == "layout_alignLeft") a.rel_align_left = nm;
            else if (n == "layout_alignRight") a.rel_align_right = nm;
            else if (n == "layout_alignStart") { a.rel_align_left = nm;
                                                 a.rel_align_left_is_start = true; }
            else if (n == "layout_alignEnd") { a.rel_align_right = nm;
                                               a.rel_align_right_is_end = true; }
            else if (n == "layout_alignTop") a.rel_align_top = nm;
            else a.rel_align_bottom = nm;
        }
        // MASTER-2 FIX-MEASURE-002: alignParentLeft/Right had NO parsing at
        // all (only Top/Bottom mapped into layout_gravity bits) — scope's
        // YScale/Unit (alignParentLeft) and Scope/XScale (alignParentRight)
        // lost those anchors.
        else if (n == "layout_alignParentLeft") { a.rel_align_parent_left = at.value.is_bool() ? at.value.data != 0 : raw == "true"; }
        else if (n == "layout_alignParentRight") { a.rel_align_parent_right = at.value.is_bool() ? at.value.data != 0 : raw == "true"; }
        // R-NEW-410 (S121): alignParentStart/End — the RTL-parameterized
        // spellings of alignParentLeft/Right (AOSP RelativeLayout rule
        // constants ALIGN_PARENT_START=20 / ALIGN_PARENT_END=21 normalize to
        // LEFT/RIGHT under LTR). OPMT's whole board anchors its right column
        // with layout_alignParentEnd — previously dropped, collapsing the
        // right buttons onto x=0 over their left twins.
        else if (n == "layout_alignParentStart") { a.rel_align_parent_left = at.value.is_bool() ? at.value.data != 0 : raw == "true"; a.rel_align_parent_left_is_start = true; }
        else if (n == "layout_alignParentEnd") { a.rel_align_parent_right = at.value.is_bool() ? at.value.data != 0 : raw == "true"; a.rel_align_parent_right_is_end = true; }
        // F-148 (S72-W4): ConstraintLayout.LayoutParams anchor family
        // (XML path). The anchor VALUE is either the literal "parent"
        // sentinel or a sibling id reference — resolved to a NAME with the
        // same compiled-reference fallback law as the rel_* family above
        // (AXML value type 0x03 without a raw string resolves via the arsc
        // id table). start/end map onto left/right (LTR).
        else if (n.rfind("layout_constraint", 0) == 0) {
            std::string nm;
            auto cl_anchor = [&]() {
                if (raw == "parent") { nm = "parent"; return; }
                // R-NEW-439 (S132): AOSP ConstraintLayout.LayoutParams
                // PARENT_ID sentinel law. ConstraintLayout.java:
                // `public static final int PARENT_ID = 0` and the attr
                // family layout_constraint*_to*Of is declared as an
                // integer enum with parent=0. Modern AGP/aapt2 compiles
                // app:layout_constraint*_to*Of="parent" as the typed INT
                // value 0 WITHOUT a raw string (opencalculator v53
                // evidence: layout_constraintTop_toTopOf=INT(0) in
                // activity_main AXML) — the old raw=="parent"-only law
                // dropped every parent anchor, so 0dp children under a
                // ConstraintLayout lost their span (both-edges law never
                // fired) and collapsed to 0.
                if (raw.empty() && at.value.is_int() && at.value.data == 0) {
                    nm = "parent";
                    return;
                }
                nm = parse_ref(raw).name;
                if (!nm.empty() && nm[0] == '+') nm.erase(nm.begin());
                if (nm.empty() && at.value.is_reference()) {
                    if (id_names_.empty())
                        for (auto& [rid, rnm] : arsc_.list_type("", "id"))
                            id_names_[rid] = rnm;
                    auto it = id_names_.find(at.value.ref_id);
                    if (it != id_names_.end()) nm = it->second;
                }
            };
            if (n == "layout_constraintLeft_toLeftOf")   { cl_anchor(); a.cl_left_to = nm;  a.cl_left_edge = 1; }
            else if (n == "layout_constraintLeft_toRightOf")  { cl_anchor(); a.cl_left_to = nm;  a.cl_left_edge = 2; }
            else if (n == "layout_constraintStart_toStartOf") { cl_anchor(); a.cl_left_to = nm;  a.cl_left_edge = 1; }
            else if (n == "layout_constraintStart_toEndOf")   { cl_anchor(); a.cl_left_to = nm;  a.cl_left_edge = 2; }
            else if (n == "layout_constraintRight_toRightOf") { cl_anchor(); a.cl_right_to = nm; a.cl_right_edge = 2; }
            else if (n == "layout_constraintRight_toLeftOf")  { cl_anchor(); a.cl_right_to = nm; a.cl_right_edge = 1; }
            else if (n == "layout_constraintEnd_toEndOf")     { cl_anchor(); a.cl_right_to = nm; a.cl_right_edge = 2; }
            else if (n == "layout_constraintEnd_toStartOf")   { cl_anchor(); a.cl_right_to = nm; a.cl_right_edge = 1; }
            else if (n == "layout_constraintTop_toTopOf")     { cl_anchor(); a.cl_top_to = nm;   a.cl_top_edge = 1; }
            else if (n == "layout_constraintTop_toBottomOf")  { cl_anchor(); a.cl_top_to = nm;   a.cl_top_edge = 2; }
            else if (n == "layout_constraintBottom_toBottomOf"){ cl_anchor(); a.cl_bottom_to = nm; a.cl_bottom_edge = 2; }
            else if (n == "layout_constraintBottom_toTopOf")  { cl_anchor(); a.cl_bottom_to = nm; a.cl_bottom_edge = 1; }
            // F-NEW-329: Guideline position family (AOSP Guideline.java).
            // A Guideline is an invisible constraint LINE: it is never
            // measured and never drawn, but it fully participates as an
            // anchor TARGET. position = percent x content span, or an
            // absolute begin/end offset (negative = from the far edge).
            // Evidence: opencalculator v53 activity_main — every display
            // member (inputHorizontalScrollView / resultDisplay... /
            // sliding_layout) chains its top/bottom through guideline1/
            // guideline2 (percents 0.18/0.24); the pre-fix law skipped
            // GONE targets entirely, so those spans collapsed.
            // TYPED-FLOAT LAW: aapt2 compiles percent/bias as typed FLOAT
            // (0x04) with NO raw string — atof("") answered 0 and pinned
            // both guidelines at Y=0 (inputHSV/resultHSV measured 1080x0).
            // FRACTION (0x06) is the percent-by-complex form (data/2^24).
            else if (n == "layout_constraintGuide_percent") {
                if (at.value.type == DataType::FLOAT)
                    std::memcpy(&a.cl_guide_percent, &at.value.data, 4);
                else if (at.value.is_fraction())
                    a.cl_guide_percent = (float)((double)at.value.data
                                                 / (double)(1 << 24));
                else if (!raw.empty())
                    a.cl_guide_percent = (float)atof(raw.c_str());
            }
            else if (n == "layout_constraintGuide_begin")
                a.cl_guide_begin = parse_dim_attr(&at, stats);
            else if (n == "layout_constraintGuide_end")
                a.cl_guide_end = parse_dim_attr(&at, stats);
            // F-NEW-329 (same typed-FLOAT family): XML-set bias — an empty
            // raw must NOT reset the AOSP default 0.5 to 0.
            else if (n == "layout_constraintHorizontal_bias") {
                if (at.value.type == DataType::FLOAT)
                    std::memcpy(&a.cl_bias_x, &at.value.data, 4);
                else if (!raw.empty()) a.cl_bias_x = (float)atof(raw.c_str());
            }
            else if (n == "layout_constraintVertical_bias") {
                if (at.value.type == DataType::FLOAT)
                    std::memcpy(&a.cl_bias_y, &at.value.data, 4);
                else if (!raw.empty()) a.cl_bias_y = (float)atof(raw.c_str());
            }
        }
    }

    // Apply to node
    node.text = a.text;
    node.hint = a.hint;
    if (a.text_size_px > 0) node.text_size_px = a.text_size_px;
    else if (a.style_text_size_px > 0) {
        // GOLDEN-03 §8: style-bag textSize now reaches the node (AOSP order:
        // view explicit attrs win over style attrs; appearance below wins
        // only when no style provided one — TextView applyTextAppearance).
        node.text_size_px = a.style_text_size_px;
        node.text_size_sp = a.style_text_size_px / metrics_.density;
    }
    else if (a.appearance_resolved && a.appearance_text_size_px > 0) {
        // G46/GOLDEN-03 §8: the appearance px was produced by the canonical
        // complexToDimensionPixelSize law at resolution time (22sp → 58px).
        node.text_size_px = a.appearance_text_size_px;
        node.text_size_sp = a.appearance_text_size_px / metrics_.density;
        std::cerr << "[G46-TEXTAPPEARANCE] TextAppearance textSize="
                  << a.appearance_text_size_px << "px (density="
                  << metrics_.density * metrics_.scale_fonts << ")\n";
    }
    // ── ADDITIONAL-AUDIT P1-10 (text-color provenance law) ──────────────
    // A color that came from android:textColor / a style bag is
    // STYLE_RESOLVED provenance — distinguishable from an EXPLICIT_RUNTIME
    // setTextColor() (android_shadows.cpp) and from an unresolved default.
    // The old setTextColor black-heuristic (drop 0xFF000000 when a style
    // color exists) is replaced by this provenance field: explicit runtime
    // black ALWAYS wins; only genuinely unresolved values keep the style.
    if (a.text_color != 0) {
        node.text_color = a.text_color;
        node.text_color_provenance =
            framework::ViewShadow::ViewNode::TEXT_COLOR_STYLE_RESOLVED;
    } else if (a.style_text_color != 0) {
        node.text_color = a.style_text_color;   // GOLDEN-03 §8
        node.text_color_provenance =
            framework::ViewShadow::ViewNode::TEXT_COLOR_STYLE_RESOLVED;
    }
    node.text_style = a.text_style;
    node.text_bold = (a.text_style & 1) != 0;
    node.text_italic = (a.text_style & 2) != 0;
    node.font_family = a.font_family;  // G32
    node.line_spacing_mult = a.line_spacing_mult;      // G47
    node.line_spacing_add_px = a.line_spacing_add_px;  // G47
    node.include_font_pad = a.include_font_pad;        // G47
    node.elegant_text_height = a.elegant_text_height;  // G36
    node.padding_left = a.pl + a.padding_all;
    node.padding_top = a.pt + a.padding_all;
    node.padding_right = a.pr + a.padding_all;
    node.padding_bottom = a.pb + a.padding_all;
    // F-NEW-448 (CONT-111): commit the suggested-minimum seeds — element
    // attr > style/theme bag (first-writer slots) > 0 (AOSP View ctor law).
    if (a.min_h != INT_MIN) node.min_height = a.min_h;
    else if (a.style_min_h != INT_MIN) node.min_height = a.style_min_h;
    if (a.min_w != INT_MIN) node.min_width = a.min_w;
    else if (a.style_min_w != INT_MIN) node.min_width = a.style_min_w;
    if (a.orientation >= 0) node.orientation = a.orientation;
    if (a.gravity >= 0) { node.text_gravity = a.gravity; node.container_gravity = a.gravity; node.gravity_set = true; }
    if (a.layout_gravity >= 0) node.child_gravity = a.layout_gravity;
    node.layout_weight = a.layout_weight;
    node.weight_sum = a.weight_sum;                 // G04 §9: weightSum law
    node.weight_sum_valid = a.weight_sum_valid;
    node.lp_margin_left = a.ml; node.lp_margin_top = a.mt;
    node.lp_margin_right = a.mr; node.lp_margin_bottom = a.mb;
    // F-142b: XML measure caps on the node (consumed by the wrap measure).
    node.max_w = a.max_w; node.max_h = a.max_h;
    node.adjust_view_bounds = a.adjust_view_bounds;
    node.lp_width = a.layout_width; node.lp_height = a.layout_height;
    // F-S231-B (#585 §5): GridView column contract onto the node (consumed
    // by the renderer's grid layout law; a GridView without numColumns
    // keeps the CONT-102 vertical-stack fallback, an explicit AUTO_FIT
    // without columnWidth also stays 1 column per AOSP).
    node.grid_num_columns = a.grid_num_columns;
    node.grid_column_width = a.grid_column_width;
    node.grid_v_spacing = a.grid_v_spacing;
    node.grid_h_spacing = a.grid_h_spacing;
    node.grid_stretch_mode = a.grid_stretch_mode;
    // LAYOUT-GEOMETRY-002 (#713): TableLayout column-law inputs onto the
    // node (consumed by the renderer's layout_children_table column law).
    node.layout_span = std::max(1, a.layout_span);
    node.layout_column = a.layout_column;
    node.tl_stretch_all = a.tl_stretch_all;
    node.tl_stretch = a.tl_stretch;
    node.tl_shrink = a.tl_shrink;
    node.tl_collapse = a.tl_collapse;
    // LAYOUT-PIPE-001 (#606 D-wave): GridLayout cells + RTL request pass-through.
    node.grid_row = a.gl_row;
    node.grid_col = a.gl_col;
    node.grid_row_span = a.gl_row_span;
    node.grid_col_span = a.gl_col_span;
    node.gl_col_count = a.gl_col_count;
    node.gl_row_count = a.gl_row_count;
    node.layout_dir = a.layout_dir;
    node.rel_right_of_is_end = a.rel_right_of_is_end;
    node.rel_left_of_is_start = a.rel_left_of_is_start;
    node.rel_align_parent_right_is_end = a.rel_align_parent_right_is_end;
    node.rel_align_parent_left_is_start = a.rel_align_parent_left_is_start;
    node.rel_align_right_is_end = a.rel_align_right_is_end;
    node.rel_align_left_is_start = a.rel_align_left_is_start;
    // M3 FIX-M3-002: style-bag layout params — AOSP obtainStyledAttributes
    // precedence: the direct XML attribute wins; when the XML is silent the
    // style= bag (and its parent chain) supplies layout_width/height/weight/
    // margin. Ground truth: headingcalculator keypad_button (0dp + weight 1
    // + match_height from the style bag, no direct layout attrs in XML).
    if (!a.width_set && a.style_layout_width != INT_MIN)
        node.lp_width = a.style_layout_width;
    if (!a.height_set && a.style_layout_height != INT_MIN)
        node.lp_height = a.style_layout_height;
    if (!a.weight_set && a.style_layout_weight >= 0)
        node.layout_weight = a.style_layout_weight;
    if (!a.margin_set && a.style_margin_all != INT_MIN) {
        node.lp_margin_left = node.lp_margin_right =
        node.lp_margin_top = node.lp_margin_bottom = a.style_margin_all;
    }
    node.visibility = a.visibility;
    // R-NEW-356 (S44) — BUTTON-FAMILY CLICKABLE-DEFAULT LAW (AOSP View
    // style law): android.widget.Button and its family carry
    // android:clickable=true in their default platform styles
    // (core/res/res/values/styles.xml Widget.Material.Button →
    // <item name="android:clickable">true</item>), so a Button is
    // clickable even when the app XML sets no android:clickable and the
    // click listener is attached later in code
    // (View.setOnClickListener — View.java L5930 setClickable(true)).
    // The inflater only honored EXPLICIT xml attrs, so every XML Button
    // of a code-registered-listener game (TicTacToe Classic board cells:
    // 9 Buttons with findViewById + setOnClickListener in onCreate)
    // arrived clickable=0, the touch-target law
    // (CLICKABLE || LONG_CLICKABLE || handler) found no target and
    // taps bounced with target=0 — the board rendered but was dead.
    static const char* kClickableByDefault[] = {
        "Button", "ImageButton", "CheckBox", "RadioButton",
        "ToggleButton", "CheckedTextView", "CompoundButton",
    };
    {
        const std::string cls = node.class_desc;
        const size_t dot = cls.rfind('/');
        const std::string simple =
            (dot == std::string::npos) ? cls
                                       : cls.substr(dot + 1,
                                                    cls.size() - dot - 2);
        for (const char* k : kClickableByDefault) {
            if (simple == k) {
                node.clickable = true;
                break;
            }
        }
    }
    node.clickable = node.clickable || a.clickable || !a.onClick.empty();
    node.num_lines = a.num_lines;
    node.ellipsize = a.ellipsize;  // MG-073 (S98)
    if (!a.onClick.empty()) node.onClick_handler = a.onClick;
    // FIX-2c: relative-layout sibling rules onto the node
    node.rel_below_name = a.rel_below;
    node.rel_above_name = a.rel_above;
    node.rel_right_of_name = a.rel_right_of;
    node.rel_left_of_name = a.rel_left_of;
    // MASTER-2 FIX-MEASURE-002: ALIGN_* family + alignParentLeft/Right
    node.rel_align_left_name = a.rel_align_left;
    node.rel_align_right_name = a.rel_align_right;
    node.rel_align_top_name = a.rel_align_top;
    node.rel_align_bottom_name = a.rel_align_bottom;
    node.rel_align_parent_left = a.rel_align_parent_left;
    node.rel_align_parent_right = a.rel_align_parent_right;
    node.rel_align_parent_top = a.rel_align_parent_top;
    node.rel_align_parent_bottom = a.rel_align_parent_bottom;
    node.rel_center_in_parent = a.rel_center_in_parent;
    node.rel_center_horizontal = a.rel_center_horizontal;
    node.rel_center_vertical = a.rel_center_vertical;
    // F-148: ConstraintLayout anchors onto the node (same name-resolution
    // contract as the rel_* family; consumed by the CL measure branch).
    node.cl_left_to = a.cl_left_to; node.cl_left_edge = a.cl_left_edge;
    node.cl_right_to = a.cl_right_to; node.cl_right_edge = a.cl_right_edge;
    node.cl_top_to = a.cl_top_to; node.cl_top_edge = a.cl_top_edge;
    node.cl_bottom_to = a.cl_bottom_to; node.cl_bottom_edge = a.cl_bottom_edge;
    node.cl_bias_x = a.cl_bias_x; node.cl_bias_y = a.cl_bias_y;
    // F-NEW-329: guideline position family onto the node.
    node.cl_guide_percent = a.cl_guide_percent;
    node.cl_guide_begin = a.cl_guide_begin;
    node.cl_guide_end = a.cl_guide_end;
    if (a.bg_color != 0) { node.bg_color = a.bg_color; node.bg_from_xml = true; }
    if (!a.bg_drawable.empty()) {
        node.bg_drawable_path = a.bg_drawable; node.bg_from_xml = true;
        node.bg_drawable_density = a.bg_drawable_density;   // G04 §4
        // F-053 (M9): GradientDrawable <shape> law — parse shape XMLs once,
        // here at inflate time (AOSP GradientDrawable.inflate →
        // GradientState). Selectors/other XML roots are no-ops (the draw
        // walk keeps its parse_state_list law).
        if (a.bg_drawable.size() > 4 &&
            a.bg_drawable.compare(a.bg_drawable.size() - 4, 4, ".xml") == 0) {
            apply_shape_background(node, a.bg_drawable, stats);
        }
    }
    if (!a.src_drawable.empty()) {
        node.src_drawable_path = a.src_drawable;
        node.src_density = a.src_drawable_density;          // G04 §4
    }
    // S83-GFX-BASE §19: scale type flows to the render law.
    node.scale_type = a.scale_type;
    // width/height semantics on node
    node.width = a.layout_width;
    node.height = a.layout_height;
}

// ---------------------------------------------------------------------------
// F-053 (M9): GradientDrawable <shape> law — inflate-time parse.
//
// AOSP law (frameworks/base/graphics/java/android/graphics/drawable/
// GradientDrawable.java #inflate → GradientState): the XML root <shape>
// carries android:shape (rectangle|oval|ring|line); child elements
//   <solid android:color>            → mSolidColor
//   <gradient startColor/endColor/angle/centerColor> → gradient state
//   <corners radius / topLeftRadius / ...>            → corner radii
//   <stroke width/color/dashWidth/dashGap>            → stroke state
// Colors accept COLOR_* typed data, @color refs, or raw "#RRGGBB" strings;
// dimensions go through the ONE canonical TypedValue conversion
// (parse_dim_attr → complex_to_dimension_pixel_size with the device
// density context) — no per-caller ad-hoc math.
// This function is a NO-OP unless the root element is <shape>: selector
// backgrounds keep the draw-time parse_state_list law (G06 §5).
// ---------------------------------------------------------------------------
void LayoutInflater::apply_shape_background(framework::ViewShadow::ViewNode& node,
                                            const std::string& xml_path,
                                            InflateStats& stats) {
    // R-NEW-442 (S132 Wave-2): .svg assets are TEXT XML — routed to the
    // SVG-asset law BEFORE the AXML parse (which would fail on plain text).
    if (xml_path.size() > 4 && xml_path.compare(xml_path.size() - 4, 4, ".svg") == 0) {
        apply_svg_background(node, xml_path, stats);
        return;
    }
    std::vector<uint8_t> xml = apk_.extract_entry_cached(xml_path);
    if (xml.empty()) xml = apk_.extract_entry(apk_path_, xml_path);
    if (xml.empty()) {
        stats.warnings.push_back("shape drawable extract failed: " + xml_path);
        return;
    }
    AxmlParser parser;
    if (!parser.parse(xml)) {
        stats.warnings.push_back("shape AXML parse failed: " + xml_path);
        return;
    }
    const AxmlElement& root = parser.root();
    if (root.name == "vector") {
        // S83-GFX-BASE §14: vector drawables ride the SAME background
        // resolution entry (bg_resource_path / bg_drawable_path) but fill
        // the bg_vector_* node state instead of bg_shape_*.
        apply_vector_background(node, xml_path, stats);
        return;
    }
    if (root.name == "layer-list") {
        // S83-B2 §14: LayerDrawable law — parse items bottom→top into
        // node.bg_layers; the draw walk paints each via per-kind laws.
        apply_layer_list_background(node, xml_path, stats);
        return;
    }
    if (root.name != "shape") return;   // selector / other drawable law untouched

    node.bg_shape_valid = true;

    if (const auto* k = root.attr("shape", "android")) {
        // aapt2 compiles android:shape as the GradientDrawableShape ENUM
        // (INT_DEC data = rectangle 0 / oval 1 / ring 2 / line 3); hostile
        // or hand-built AXML may carry the raw string instead.
        if (!k->raw_value.empty()) {
            const std::string& s = k->raw_value;
            if (s == "oval") node.bg_shape_kind = 1;
            else if (s == "line") node.bg_shape_kind = 2;
            else if (s == "ring") node.bg_shape_kind = 3;
            else node.bg_shape_kind = 0;
        } else if (k->value.type == DataType::INT_DEC ||
                   k->value.type == DataType::INT_HEX) {
            node.bg_shape_kind = (int)(uint32_t)k->value.data & 3;
        } else {
            const std::string& s = k->value.string_value;
            if (s == "oval") node.bg_shape_kind = 1;
            else if (s == "line") node.bg_shape_kind = 2;
            else if (s == "ring") node.bg_shape_kind = 3;
            else node.bg_shape_kind = 0;
        }
        static thread_local const bool shape_trace =
            std::getenv("MINIANDROID_SHAPE_TRACE") != nullptr;
        if (shape_trace)
            std::cerr << "[S83B2-SHAPE] root=" << root.name
                      << " kind=" << node.bg_shape_kind
                      << " path=" << xml_path
                      << " node=" << &node << std::endl;
    }
    // S83-B2 §14: GradientDrawable RING state — root-level attrs
    // (GradientState mInnerRadius/mThickness + the two ratios). The ratio
    // law is the documented one: "inner radius equals the drawable's
    // width divided by innerRadiusRatio" (default 9), same for thickness.
    auto root_dim = [&](const char* name, float* dst) {
        if (const auto* a = root.attr(name, "android")) {
            float px = (float)parse_dim_attr(a, stats);
            *dst = px;   // raw px form (may be unset→0, ratio governs)
        }
    };
    root_dim("innerRadius", &node.bg_shape_inner_radius);
    root_dim("thickness", &node.bg_shape_thickness);
    auto root_ratio = [&](const char* name, float* dst) {
        if (const auto* a = root.attr(name, "android")) {
            const std::string& rv = a->raw_value;
            if (!rv.empty()) *dst = atof(rv.c_str());
            else if (a->value.is_int()) *dst = (float)(int32_t)a->value.data;
            else if (a->value.type == DataType::FLOAT) {
                float f; std::memcpy(&f, &a->value.data, sizeof(float));
                *dst = f;
            }
        }
    };
    root_ratio("innerRadiusRatio", &node.bg_shape_inner_ratio);
    root_ratio("thicknessRatio", &node.bg_shape_thick_ratio);

    std::function<void(const AxmlElement&)> walk = [&](const AxmlElement& el) {
        if (el.name == "solid") {
            uint32_t c = parse_color_attr(el.attr("color", "android"), stats);
            if (c != 0) {
                node.bg_shape_has_solid = true;
                node.bg_shape_solid = c;
            }
        } else if (el.name == "stroke") {
            const AxmlAttribute* w = el.attr("width", "android");
            if (w) {
                float px = (float)parse_dim_attr(w, stats);
                if (px > 0) {
                    node.bg_shape_has_stroke = true;
                    node.bg_shape_stroke_width = px;
                }
            }
            uint32_t c = parse_color_attr(el.attr("color", "android"), stats);
            if (c != 0) {
                node.bg_shape_has_stroke = true;
                node.bg_shape_stroke_color = c;
            }
            // AOSP dash state (DashPathEffect): recorded honestly, rendered
            // only when a real fixture demands it (DETECTED-NOT-EXERCISED).
            const AxmlAttribute* dw = el.attr("dashWidth", "android");
            const AxmlAttribute* dg = el.attr("dashGap", "android");
            if (dw || dg) {
                node.bg_shape_has_dash = true;
                if (dw) node.bg_shape_dash_width = (float)parse_dim_attr(dw, stats);
                if (dg) node.bg_shape_dash_gap = (float)parse_dim_attr(dg, stats);
            }
        } else if (el.name == "corners") {
            const AxmlAttribute* r = el.attr("radius", "android");
            if (r) node.bg_shape_corner_radius = (float)parse_dim_attr(r, stats);
            // AOSP per-corner radii (GradientState.mCornerRadii): each corner
            // falls back to the uniform radius when not declared.
            const struct { const char* name; float* dst; } per[4] = {
                {"topLeftRadius", &node.bg_shape_corner_tl},
                {"topRightRadius", &node.bg_shape_corner_tr},
                {"bottomRightRadius", &node.bg_shape_corner_br},
                {"bottomLeftRadius", &node.bg_shape_corner_bl},
            };
            for (const auto& pc : per) {
                const AxmlAttribute* a = el.attr(pc.name, "android");
                if (a) *pc.dst = (float)parse_dim_attr(a, stats);
            }
        } else if (el.name == "gradient") {
            const AxmlAttribute* s = el.attr("startColor", "android");
            const AxmlAttribute* e = el.attr("endColor", "android");
            uint32_t sc = parse_color_attr(s, stats);
            uint32_t ec = parse_color_attr(e, stats);
            if (s && sc != 0) { node.bg_shape_has_gradient = true; node.bg_shape_grad_start = sc; }
            if (e && ec != 0) { node.bg_shape_has_gradient = true; node.bg_shape_grad_end = ec; }
            // AOSP: angle in degrees, must be a multiple of 45 (law enforced
            // by GradientDrawable#inflate). 0 = left→right, counter-clockwise.
            if (const auto* ang = el.attr("angle", "android")) {
                if (ang->value.is_int() || ang->value.type == DataType::INT_DEC ||
                    ang->value.type == DataType::INT_HEX)
                    node.bg_shape_grad_angle = (int)(int32_t)ang->value.data;
                else if (!ang->raw_value.empty())
                    node.bg_shape_grad_angle = atoi(ang->raw_value.c_str());
                node.bg_shape_grad_angle = ((node.bg_shape_grad_angle % 360) + 360) % 360;
            }
        } else if (el.name == "size") {
            // S83-B2 §14: <size width/height> — recorded for completeness;
            // bounds come from the view law, the size element informs
            // getIntrinsicWidth/Height on real Android (no pixel effect here
            // once the view bounds are known).
        }
        for (const auto& ch : el.children) walk(ch);
    };
    for (const auto& ch : root.children) walk(ch);
}

// ---------------------------------------------------------------------------
// S83-B2 §14: LayerDrawable <layer-list> law (AOSP LayerDrawable.inflate).
// Items parse in DOCUMENT ORDER; the draw walk renders index 0 first
// (bottom) and later items over it. Each <item>:
//   * android:drawable="@ref"  → resolved through the canonical ARSC
//     engine into an APK path (bitmap/.9.png/xml drawable);
//   * android:color / "@color/x" → inline color layer (ColorDrawable law);
//   * an inline <shape> child  → parsed into the layer's GradientState
//     subset (same element semantics as the <shape> root walk above);
//   * left/top/right/bottom    → per-layer insets (setLayerInset px law).
// ---------------------------------------------------------------------------
void LayoutInflater::apply_layer_list_background(framework::ViewShadow::ViewNode& node,
                                                 const std::string& xml_path,
                                                 InflateStats& stats) {
    std::vector<uint8_t> xml = apk_.extract_entry_cached(xml_path);
    if (xml.empty()) xml = apk_.extract_entry(apk_path_, xml_path);
    if (xml.empty()) {
        stats.warnings.push_back("layer-list extract failed: " + xml_path);
        return;
    }
    AxmlParser parser;
    if (!parser.parse(xml)) {
        stats.warnings.push_back("layer-list AXML parse failed: " + xml_path);
        return;
    }
    const AxmlElement& root = parser.root();
    if (root.name != "layer-list") return;

    node.bg_layers.clear();
    node.bg_layers_valid = true;

    // Fill a BgLayer's shape subset from an inline <shape> element tree
    // (identical element semantics to the node-level shape walk).
    std::function<void(const AxmlElement&,
                       framework::ViewShadow::ViewNode::BgLayer&)> shape_walk =
        [&](const AxmlElement& el, framework::ViewShadow::ViewNode::BgLayer& L) {
        if (el.name == "solid") {
            uint32_t c = parse_color_attr(el.attr("color", "android"), stats);
            if (c != 0) { L.shape_has_solid = true; L.shape_solid = c; }
        } else if (el.name == "stroke") {
            if (const auto* w = el.attr("width", "android")) {
                float px = (float)parse_dim_attr(w, stats);
                if (px > 0) { L.shape_has_stroke = true; L.shape_sw = px; }
            }
            uint32_t c = parse_color_attr(el.attr("color", "android"), stats);
            if (c != 0) { L.shape_has_stroke = true; L.shape_sc = c; }
            const AxmlAttribute* dw = el.attr("dashWidth", "android");
            const AxmlAttribute* dg = el.attr("dashGap", "android");
            if (dw || dg) {
                L.shape_has_dash = true;
                if (dw) L.shape_dw = (float)parse_dim_attr(dw, stats);
                if (dg) L.shape_dg = (float)parse_dim_attr(dg, stats);
            }
        } else if (el.name == "corners") {
            if (const auto* r = el.attr("radius", "android"))
                L.shape_radius = (float)parse_dim_attr(r, stats);
        } else if (el.name == "gradient") {
            const AxmlAttribute* s = el.attr("startColor", "android");
            const AxmlAttribute* e = el.attr("endColor", "android");
            uint32_t sc = parse_color_attr(s, stats);
            uint32_t ec = parse_color_attr(e, stats);
            if (s && sc != 0) { L.shape_has_gradient = true; L.shape_gs = sc; }
            if (e && ec != 0) { L.shape_has_gradient = true; L.shape_ge = ec; }
            if (const auto* ang = el.attr("angle", "android")) {
                if (ang->value.is_int() || ang->value.type == DataType::INT_DEC ||
                    ang->value.type == DataType::INT_HEX)
                    L.shape_ga = (int)(int32_t)ang->value.data;
                else if (!ang->raw_value.empty())
                    L.shape_ga = atoi(ang->raw_value.c_str());
                L.shape_ga = ((L.shape_ga % 360) + 360) % 360;
            }
        }
        for (const auto& ch : el.children) shape_walk(ch, L);
    };

    for (const auto& item : root.children) {
        if (item.name != "item") continue;
        framework::ViewShadow::ViewNode::BgLayer L;
        if (const auto* a = item.attr("left", "android"))
            L.left = parse_dim_attr(a, stats);
        if (const auto* a = item.attr("top", "android"))
            L.top = parse_dim_attr(a, stats);
        if (const auto* a = item.attr("right", "android"))
            L.right = parse_dim_attr(a, stats);
        if (const auto* a = item.attr("bottom", "android"))
            L.bottom = parse_dim_attr(a, stats);
        // R-NEW-464 closeout: android:id on the <item> — AOSP
        // LayerDrawable.inflate assigns it to the child drawable
        // (mChildren[i].mDrawable.setId(id)); LayerDrawable
        // .findDrawableByLayerId matches this id. Reference values carry
        // the target id in ResValue.ref_id.
        if (const auto* a = item.attr("id", "android")) {
            if (a->value.is_reference() && a->value.ref_id != 0)
                L.layer_id = a->value.ref_id;
        }

        // inline child drawable (shape law)
        for (const auto& ch : item.children) {
            if (ch.name == "color") {
                // <item><color android:color="#..."/></item> — ColorDrawable law
                uint32_t c = parse_color_attr(ch.attr("color", "android"), stats);
                if (c != 0) { L.kind = 1; L.color = c; }
            } else if (ch.name == "shape") {
                L.kind = 2;
                if (const auto* k = ch.attr("shape", "android")) {
                    if (!k->raw_value.empty()) {
                        const std::string& s = k->raw_value;
                        if (s == "oval") L.shape_kind = 1;
                        else if (s == "line") L.shape_kind = 2;
                        else if (s == "ring") L.shape_kind = 3;
                    } else if (k->value.type == DataType::INT_DEC ||
                               k->value.type == DataType::INT_HEX) {
                        L.shape_kind = (int)(uint32_t)k->value.data & 3;
                    } else {
                        const std::string& s = k->value.string_value;
                        if (s == "oval") L.shape_kind = 1;
                        else if (s == "line") L.shape_kind = 2;
                        else if (s == "ring") L.shape_kind = 3;
                    }
                }
                // root-level ring attrs
                if (const auto* a = ch.attr("innerRadius", "android"))
                    L.shape_inner_r = (float)parse_dim_attr(a, stats);
                if (const auto* a = ch.attr("thickness", "android"))
                    L.shape_thick = (float)parse_dim_attr(a, stats);
                if (const auto* a = ch.attr("innerRadiusRatio", "android")) {
                    if (!a->raw_value.empty()) L.shape_ir_ratio = atof(a->raw_value.c_str());
                }
                if (const auto* a = ch.attr("thicknessRatio", "android")) {
                    if (!a->raw_value.empty()) L.shape_tk_ratio = atof(a->raw_value.c_str());
                }
                shape_walk(ch, L);
            }
        }
        // android:drawable / android:color attribute law
        const AxmlAttribute* dr = item.attr("drawable", "android");
        const AxmlAttribute* ca = item.attr("color", "android");
        if (dr) {
            if (dr->value.is_reference()) {
                uint16_t sel_d = 0;
                std::string p = drawable_file_for_resid(dr->value.ref_id, &sel_d);
                if (!p.empty()) { L.path = p; if (L.kind == 0) L.kind = 3; }
            } else if (!dr->raw_value.empty() && dr->raw_value[0] == '@') {
                auto ref = parse_ref(dr->raw_value);
                if (ref.kind == RefKind::DRAWABLE) {
                    std::string p = drawable_path_for_name(ref.name);
                    if (!p.empty()) { L.path = p; if (L.kind == 0) L.kind = 3; }
                } else if (ref.kind == RefKind::COLOR) {
                    L.color = resolve_color(dr->raw_value, stats);
                    if (L.color != 0) L.kind = 1;
                }
            } else if (!dr->raw_value.empty() && dr->raw_value[0] == '#') {
                L.color = li_parse_hex_color(dr->raw_value);
                if (L.color != 0) L.kind = 1;
            }
            // nested xml drawable: kind 5 (shape/selector/vector dispatch at
            // draw time through apply_shape_background's root dispatch)
            if (L.kind == 3 && L.path.size() > 4 &&
                L.path.compare(L.path.size() - 4, 4, ".xml") == 0)
                L.kind = 5;
        } else if (ca) {
            if (ca->value.is_color()) {
                L.color = ca->value.data;
                L.kind = 1;
            } else if (!ca->raw_value.empty() && ca->raw_value[0] == '#') {
                L.color = li_parse_hex_color(ca->raw_value);
                if (L.color != 0) L.kind = 1;
            } else if (!ca->raw_value.empty() && ca->raw_value[0] == '@') {
                L.color = resolve_color(ca->raw_value, stats);
                if (L.color != 0) L.kind = 1;
            }
        }
        if (L.kind != 0) node.bg_layers.push_back(std::move(L));
    }
    if (node.bg_layers.empty()) node.bg_layers_valid = false;
    else stats.drawables_resolved++;
}

// ---------------------------------------------------------------------------
// inflate entry points
// ---------------------------------------------------------------------------
uint32_t LayoutInflater::inflate_layout_resid(framework::ViewShadow* views, uint32_t layout_resid,
                                              InflateStats& stats, uint32_t parent_view_id) {
    auto path = arsc_.apk_path_for(layout_resid, apk_entries_);
    if (!path) {
        auto r = arsc_.resolve(layout_resid);
        if (r) path = find_apk_file("layout", r->name);
    }
    if (!path) {
        stats.warnings.push_back("layout resid not found in ARSC/APK: 0x" + [&]{
            char b[16]; snprintf(b, sizeof b, "%x", layout_resid); return std::string(b); }());
        return 0;
    }
    std::vector<uint8_t> xml = apk_.extract_entry_cached(*path);
    if (xml.empty()) xml = apk_.extract_entry(apk_path_, *path);
    if (xml.empty()) {
        stats.warnings.push_back("layout extract failed: " + *path);
        return 0;
    }
    AxmlParser parser;
    if (!parser.parse(xml)) {
        stats.warnings.push_back("AXML parse failed: " + *path + " (" + parser.last_error() + ")");
        return 0;
    }
    // inflate root element as the content root. parent_view_id != 0 is the
    // LayoutInflater.inflate(resId, root[, attachToRoot=true]) path — the
    // inflated root attaches INTO the given parent (G11 FIX-G11-002).
    //
    // ── ADDITIONAL-AUDIT P0-1 (AOSP attach-before-measure law) ──────────
    // The eager `measure_layout(views, root)` that used to run here is
    // REMOVED. AOSP law (ViewRootImpl.performTraversals): inflation builds
    // the View TREE ONLY — measure NEVER runs before the first traversal's
    // dispatchAttachedToWindow. The old eager pass dispatched REAL DEX
    // onMeasure (custom_view_measure_hook_ → overrides_on_measure) while
    // the tree was UNATTACHED — the exact family that kills Compose-related
    // custom views (onMeasure → windowRecomposer →
    // checkPrecondition(isAttachedToWindow) → ISE → onCreate dies →
    // blank/white screen). Architecture now:
    //   inflation = create tree
    //   authoritative traversal = ATTACH → MEASURE → LAYOUT → DRAW
    // Consumers:
    //   * setContentView(int): the ActivityShadow records
    //     pending_inflate_attach; the engine's frame render consumes it
    //     (attach wave, then the canonical measure) — traversal timing,
    //     NOT inline (the S43 lesson: inline attach raced post-inflate
    //     field setup).
    //   * setContentView(View): unchanged R349 law (record_pending_
    //     setcontent_attach_measure consumed by the engine).
    //   * render path: the canonical per-frame measure_layout (R-NEW-302)
    //     re-measures every frame — geometry stays single-truth.
    //   * inflate(res, root, attachToRoot=true): no measure — the caller's
    //     traversal (or the render pass) owns it.
    // Inflater-only intrinsic/resource parsing (attrs, styles, drawables,
    // ids) is untouched — none of it requires attached state.
    uint32_t root = inflate_element(views, parser.root(), parent_view_id, stats);
    return root;
}

uint32_t LayoutInflater::inflate_layout_by_name(framework::ViewShadow* views, const std::string& name,
                                                InflateStats& stats) {
    auto id = arsc_.find_id("", "layout", name);
    if (!id) return 0;
    return inflate_layout_resid(views, *id, stats);
}

std::string InflateStats::to_json() const {
    std::string out = "{";
    out += "\"elements_total\":" + std::to_string(elements_total);
    out += ",\"views_created\":" + std::to_string(views_created);
    out += ",\"strings_resolved\":" + std::to_string(strings_resolved);
    out += ",\"colors_resolved\":" + std::to_string(colors_resolved);
    out += ",\"dimens_resolved\":" + std::to_string(dimens_resolved);
    out += ",\"drawables_resolved\":" + std::to_string(drawables_resolved);
    out += ",\"styles_applied\":" + std::to_string(styles_applied);
    out += ",\"includes_expanded\":" + std::to_string(includes_expanded);
    out += ",\"ids_overridden\":" + std::to_string(ids_overridden);
    out += ",\"ids_resolved\":" + std::to_string(ids_resolved);
    out += ",\"unresolved_refs\":" + std::to_string(unresolved_refs);
    out += ",\"theme_attrs_resolved\":" + std::to_string(theme_attrs_resolved);
    out += ",\"unresolved_theme_attrs\":" + std::to_string(unresolved_theme_attrs);
    out += ",\"def_style_applied\":" + std::to_string(def_style_applied);
    out += ",\"theme_overlays_pushed\":" + std::to_string(theme_overlays_pushed);
    out += ",\"warnings\":[";
    for (size_t i = 0; i < warnings.size(); i++) {
        if (i) out += ",";
        std::string w;
        for (char c : warnings[i]) { if (c == '"') w += "\\\""; else if (c != '\n') w += c; }
        out += "\"" + w + "\"";
    }
    out += "]}";
    return out;
}

// ===========================================================================
// MEASURE + LAYOUT PASS (real, per AOSP semantics — simplified but honest)
//
// Sizes:  MATCH_PARENT(-1): parent content size
//         WRAP_CONTENT(-2): content size (text or children)
//         >=0: exact px
// Containers: LinearLayout (vertical/horizontal + weights), FrameLayout
// (gravity), RelativeLayout (best-effort top-down), ScrollView (vertical,
// unbounded height child).
// Every node gets left/top/right/bottom/width/height recorded for evidence.
// ===========================================================================

namespace {

struct LNode {
    framework::ViewShadow::ViewNode* n;
    uint32_t id;
    int ml, mt, mr, mb;
};

inline int content_w(const framework::ViewShadow::ViewNode& n) {
    return std::max(0, n.measured_width - n.padding_left - n.padding_right);
}
inline int content_h(const framework::ViewShadow::ViewNode& n) {
    return std::max(0, n.measured_height - n.padding_top - n.padding_bottom);
}

} // namespace

// ── G04 §8: drawable intrinsic size (AOSP Drawable.getIntrinsicWidth law) ──
// ImageView.onMeasure (ImageView.java L1147) uses the drawable's intrinsic
// size as the content dimension. The intrinsic size of a BitmapDrawable is
// the encoded bitmap size SCALED by targetDensity/inDensity
// (BitmapDrawable.cpp scaleFromDensity). Header probe only — no decode
// (measure must not pay decode cost; the renderer decodes at draw time).
bool LayoutInflater::image_intrinsic_size(const std::string& path,
                                          uint16_t sel_density,
                                          int* out_w, int* out_h) {
    if (path.empty() || !out_w || !out_h) return false;
    auto it = image_probe_cache_.find(path);
    if (it == image_probe_cache_.end()) {
        auto bytes = apk_.extract_entry_cached(path);
        renderer::ImageSizeProbe p;
        if (bytes.empty() || !renderer::probe_image_size(bytes, &p)) {
            image_probe_cache_[path] = {-1, -1};
            return false;
        }
        it = image_probe_cache_.emplace(path, std::make_pair(p.width, p.height)).first;
    }
    if (it->second.first <= 0 || it->second.second <= 0) return false;
    int w = it->second.first, h = it->second.second;
    // BitmapFactory density law: 0 → DENSITY_DEFAULT(160); DENSITY_NONE → no
    // scale; else scale by device/selected (the single-device law — the same
    // device_config() the config matcher uses).
    uint16_t src_d = (sel_density == 0xFFFF) ? 0 : (sel_density ? sel_density : 160);
    if (src_d > 0) {
        uint16_t tgt = device_config().density;
        if (tgt > 0 && src_d != tgt) {
            float s = float(tgt) / float(src_d);
            w = std::max(1, (int)std::lround(w * s));
            h = std::max(1, (int)std::lround(h * s));
        }
    }
    *out_w = w;
    *out_h = h;
    return true;
}


// ───────────────────────────────────────────────────────────────────────────
// R-NEW-440 (S132): ONE CANONICAL MEASURE LAW — member functions.
// The former measure_layout lambda, promoted so the engine's DEX measure
// bridge (real container onMeasure → child.measure) can delegate container
// subtrees to the SAME law the render walk uses. AOSP ground truth:
// View.measure dispatches the node's own law — ViewGroup containers run
// their child negotiation INSIDE it; the runtime models those laws once.
// ───────────────────────────────────────────────────────────────────────────
std::pair<int, int> LayoutInflater::measure_node(
    framework::ViewShadow* views, uint32_t vid, const MeasureSpec2& sw,
    const MeasureSpec2& sh, int depth) {
    // M3 §7 convergence memo: identical (view, specs) inside one pass are
    // computed exactly ONCE and replayed byte-identically thereafter
    // (convergence law + DEX-hook single-execution law + complexity bound
    // for the match-parent second pass). The memo is a MEMBER so nested
    // measure_view_spec entries (DEX measure bridge during this pass)
    // dedupe against the same table (purity + termination).
    M3MemoKey k{vid, sw.size, (int)sw.mode, sh.size, (int)sh.mode};
    auto it = m3_measure_memo_.find(k);
    if (it != m3_measure_memo_.end()) return it->second;
    auto r = measure_node_raw(views, vid, sw, sh, depth);
    m3_measure_memo_.emplace(k, r);
    return r;
}

bool LayoutInflater::measure_view_spec(framework::ViewShadow* views,
                                       uint32_t vid, int wspec_word,
                                       int hspec_word, int& out_w,
                                       int& out_h) {
    auto* n = views ? views->find_node(vid) : nullptr;
    if (!n) return false;
    // R-NEW-302 companion: a dirty layout invalidates remembered (view,
    // spec) results — the memo must not replay stale geometry.
    if (views->layout_dirty) m3_measure_memo_.clear();
    auto decode = [](int w) -> MeasureSpec2 {
        return MeasureSpec2{w & 0x3FFFFFFF,
                            (MeasureMode)(((uint32_t)w) >> 30)};
    };
    // ── F-NEW-937 (M49; recovered from the independent A1 lab's #695
    // evidence, commit 391473bb — push-blocked 403, never on main):
    // a size-0 EXACTLY/AT_MOST spec on an axis whose PARENT frame is
    // unset is an ENGINE-ORDERING ARTIFACT, not an app decision — the
    // app's DEX derived the child spec from parent.getHeight()==0
    // BEFORE the traversal assigned any frame (the chess evidence:
    // GridLayoutManager.o1 built every card's height spec from
    // RecyclerView.getHeight()==0 → 72 zero-height views; the same
    // measure wave precedes the window traversal in api_calls).
    // AOSP semantics: on a real device the traversal HAS assigned the
    // parent frame before the app's measure code runs, so a 0-size
    // parent-derived spec cannot occur there. Degrade such an axis to
    // UNSPECIFIED (the AOSP content law): the node measures its own
    // content. Parent frame unset == no parent node, or the parent's
    // measured frame is degenerate on that axis (never laid out).
    {
        auto* pn = (n->parent_id != 0) ? views->find_node(n->parent_id)
                                       : nullptr;
        const bool parent_w_unset =
            (pn == nullptr) ||
            (pn->measured_right - pn->measured_left) <= 0;
        const bool parent_h_unset =
            (pn == nullptr) ||
            (pn->measured_bottom - pn->measured_top) <= 0;
        if (parent_w_unset && ((uint32_t)wspec_word >> 30) != 0u &&
            (wspec_word & 0x3FFFFFFF) == 0) {
            wspec_word = 0;  // UNSPECIFIED size 0 → content law
        }
        if (parent_h_unset && ((uint32_t)hspec_word >> 30) != 0u &&
            (hspec_word & 0x3FFFFFFF) == 0) {
            hspec_word = 0;  // UNSPECIFIED size 0 → content law
        }
    }
    measure_node(views, vid, decode(wspec_word), decode(hspec_word), 0);
    out_w = n->measured_width;
    out_h = n->measured_height;
    return true;
}

// ── LAYOUT-PIPE-001 (#606 FINAL): the AOSP Axis constraint law ──────────
// (GridLayout.java computeLinks + solve — honest port). The grid lines are
// the MINIMAL solution of two arc families:
//   • span-1 cells:      line[i+1] ≥ line[i] + trackMax[i]   (leading arcs)
//   • spanned children:  line[max]  ≥ line[min] + size      (interval arcs)
// Bellman-Ford over these forward-only arcs: forward relaxation iterated to
// a fixpoint (≤ n passes — every arc points forward). Consequence: the
// excess a spanned child needs lands in its TRAILING tracks (earlier lines
// keep their own minimal constraints) — the exact AOSP semantics that
// replaces the D-wave's even-split simplification (the last documented
// approximation of #606).
static void gl_solve_tracks(const std::vector<int>& track_max,
                            const std::vector<int>& span_min,
                            const std::vector<int>& span_max,
                            const std::vector<int>& span_size,
                            std::vector<int>& lines) {
    const int n = (int)track_max.size();
    lines.assign(n + 1, 0);
    for (int pass = 0; pass <= n; ++pass) {
        bool changed = false;
        for (int i = 0; i < n; ++i) {
            const int want = lines[i] + track_max[i];
            if (want > lines[i + 1]) { lines[i + 1] = want; changed = true; }
        }
        for (size_t k = 0; k < span_min.size(); ++k) {
            const int want = lines[span_min[k]] + span_size[k];
            if (want > lines[span_max[k]]) {
                lines[span_max[k]] = want;
                changed = true;
            }
        }
        if (!changed) break;
    }
}

std::pair<int, int> LayoutInflater::measure_node_raw(
    framework::ViewShadow* views, uint32_t vid, const MeasureSpec2& sw,
    const MeasureSpec2& sh, int depth) {
    using Spec = MeasureSpec2;
    const MeasureMode M_UNSPEC = MS_UNSPEC, M_EXACTLY = MS_EXACTLY,
                      M_AT_MOST = MS_AT_MOST;
    // F-NEW-370 (CONT-71) opt-in spec-plumbing diagnostic: the exact
    // (view, spec) chain the canonical walk feeds the DEX measure bridge.
    auto& m3_measure_memo = m3_measure_memo_;
    auto* n = views->find_node(vid);
    if (!n) return {0, 0};
    static const bool m71_trace = std::getenv("MINIANDROID_M71_TRACE") != nullptr;
    if (m71_trace) {
        static const char* mn[3] = {"UNSPEC", "EXACTLY", "AT_MOST"};
        fprintf(stderr, "[M71-MEAS] view=%u %s spec=%d/%s x %d/%s depth=%d\n",
                vid, n->class_desc.c_str(), sw.size, mn[(int)sw.mode],
                sh.size, mn[(int)sh.mode], depth);
    }
    auto child_spec = [](const Spec& p, int padding, int child_dim) -> Spec {
        const int avail = std::max(0, p.size - padding);
        if (child_dim >= 0)  return {child_dim, M_EXACTLY};
        if (child_dim == -1) {  // MATCH_PARENT
            switch (p.mode) {
                case M_EXACTLY: return {avail, M_EXACTLY};
                case M_AT_MOST: return {avail, M_AT_MOST};
                default:        return {avail, M_UNSPEC};
            }
        }
        // WRAP_CONTENT (-2) and any unknown sentinel behave as wrap.
        switch (p.mode) {
            case M_EXACTLY: return {avail, M_AT_MOST};
            case M_AT_MOST: return {avail, M_AT_MOST};
            default:        return {avail, M_UNSPEC};
        }
    };

    auto resolve_final = [](int content, const Spec& s) -> int {
        switch (s.mode) {
            case M_EXACTLY: return s.size;
            case M_AT_MOST: return std::min(content, s.size);
            default:        return content;
        }
    };

    auto is_container_node = [&](const framework::ViewShadow::ViewNode* n) -> bool {
        const std::string& cd = n->class_desc;
        // G10 FIX-G10-002: superclass-chain law first — any ViewGroup
        // subclass (incl. app classes like CalculatorDisplay extends
        // LinearLayout) is a container even when its leaf class name does
        // not contain the ancestor's substring.
        if (is_a(cd, "Landroid/view/ViewGroup;")) return true;
        return cd.find("Layout") != std::string::npos ||
               cd.find("ScrollView") != std::string::npos ||
               cd.find("ListView") != std::string::npos ||
               cd.find("ViewGroup") != std::string::npos ||
               cd.find("Toolbar") != std::string::npos ||
               cd.find("ViewPager") != std::string::npos ||
               cd.find("RecyclerView") != std::string::npos;
    };
        // G12 diagnostic (opt-in): incoming specs + container classification — level 3.
        if (getenv("U007_LAYOUT_DEBUG") &&
            std::string(getenv("U007_LAYOUT_DEBUG") ? getenv("U007_LAYOUT_DEBUG") : "") == "3") {
            static const std::string mode_names[] = {"UNSPEC", "EXACTLY", "AT_MOST"};
            fprintf(stderr, "[U007-SPEC] view %u %s spec=%d/%s x %d/%s depth=%d container=%d vgsub=%d llsub=%d\n",
                    vid, n->class_desc.c_str(), sw.size,
                    mode_names[(int)sw.mode].c_str(), sh.size,
                    mode_names[(int)sh.mode].c_str(), depth,
                    (int)is_container_node(n),
                    (int)is_a(n->class_desc, "Landroid/view/ViewGroup;"),
                    (int)is_a(n->class_desc, "Landroid/widget/LinearLayout;"));
        }
        // Defensive depth cap: a real Android view tree is acyclic and
        // shallow; a cycle here (inflater bug) must fail loudly instead of
        // overflowing the stack.
        if (depth > 100) {
            fprintf(stderr, "[U007-LAYOUT] ERROR: measure depth > 100 at view %u (%s) — cycle suspected\n",
                    vid, n->class_desc.c_str());
            return {0, 0};
        }

        const bool container = is_container_node(n);
        const int hpad = n->padding_left + n->padding_right;
        const int vpad = n->padding_top + n->padding_bottom;

        // 1) measure children with AOSP-derived specs.
        // S100 #345 (fault=0x0 evidence, dooz_23): child_sizes is built AFTER the
        // DEX onMeasure hook below — a hook may legally addView onto this node
        // (compose materializes View-backed children), so a pre-hook build with
        // size 0 left a NULL data pointer while the walk loops read the LIVE
        // children size -> child_sizes[0] wrote at 0x0 (SIGSEGV).
        const bool parent_ll = is_a(n->class_desc, "Landroid/widget/LinearLayout;");
        // MASTER CAMPAIGN FIX (F10 real-DEX onMeasure): custom leaf Views
        // whose DEX chain overrides onMeasure execute the REAL override
        // through the engine hook (View.measure → onMeasure →
        // setMeasuredDimension). The override is authoritative for its
        // subtree measure; the returned size becomes the content size.
        //
        // R-NEW-347 (S42) EXTENSION — containers included. Oracle: AOSP
        // View.measure_node(views, ) dispatches onMeasure for EVERY View subclass —
        // nothing restricts the override to leaf views; a ViewGroup that
        // overrides onMeasure (LinearLayout, GridLayout, Compose's
        // AndroidComposeView, app custom containers) runs ITS OWN measure
        // law, including the child negotiation inside that law.
        // Demand (dooz_23 run_b evidence): AndroidComposeView (Lt4;)
        // overrides onMeasure and measures the COMPOSE LayoutNode root —
        // the native container law below sees zero VIEW children (compose
        // content is not View-backed) and answered 0x0; the F096 stage
        // re-dispatch then re-ran the DEX onMeasure with the stale
        // EXACTLY(0x0) specs, pinning compose at zero space. The DEX
        // override must measure with the INCOMING child specs HERE; the
        // M3 §7 memo above keeps same-spec re-measures pure (no double
        // DEX execution within one pass).
        // Safety: overrides_on_measure is computed ONLY from the APK DEX
        // (class_chain_defines_method at constructor time), so framework
        // content families (TextView/Button/...) and DEX containers that
        // merely INHERIT framework measure behavior keep the native laws.
        if (n->overrides_on_measure &&
            custom_view_measure_hook_ &&
            // CONT-47 T7: the engine's F-NEW-496 native-takeover re-entry
            // skips the DEX-override branch — the inner run answers via the
            // native class laws instead of circularly re-running the hook
            // that just failed.
            !native_measure_only()) {
            auto encode = [](const Spec& s) -> int {
                // Android MeasureSpec encoding: mode in the top 2 bits.
                int mode_bits = s.mode == M_EXACTLY ? 1
                              : s.mode == M_AT_MOST ? 2 : 0;
                return (mode_bits << 30) | (s.size & 0x3FFFFFFF);
            };
            int ow = 0, oh = 0;
            bool m71_hook_ok = custom_view_measure_hook_(vid, encode(sw), encode(sh), ow, oh);
            if (m71_trace)
                fprintf(stderr, "[M71-DISP] view=%u %s hook_ok=%d out=%dx%d spec=%d/%d\n",
                        vid, n->class_desc.c_str(), (int)m71_hook_ok, ow, oh,
                        (int)((encode(sw) & 0x3FFFFFFF) | 0), (int)(encode(sh) & 0x3FFFFFFF));
            if (m71_hook_ok) {
                // R-NEW-438 (S132): INCOMPLETE-EMULATION LAW. A DEX
                // onMeasure override whose result is degenerate (both axes
                // 0) while the incoming specs demand non-zero size
                // (EXACTLY/AT_MOST with size > 0) is evidence the
                // interpreter emulation of that override was INCOMPLETE —
                // the real bytecode measured nothing because its
                // internals (library container machinery, optimization
                // tables, member arrays) did not execute to completion.
                // Evidence: opencalculator v53 — the app-bundled
                // androidx.ConstraintLayout.onMeasure answered 0x0 under
                // EXACTLY(1080)xEXACTLY(1920) ([DEX-MEASURE] line,
                // S132 oc_base run) while its 76-node subtree carried
                // real text content (buttons measured 231x126 intrinsic),
                // collapsing the whole pad. AOSP behavior for the same
                // class IS the native container law (F-148 anchors,
                // LinearLayout weights) — the same AOSP source the
                // library implements. So the degenerate result is not
                // authoritative and the native measure laws take over.
                // Genuine custom views (F10/dooz23 compose) measure to
                // real sizes and are unaffected.
                const bool spec_demands_size =
                    (sw.mode == M_EXACTLY && sw.size > 0) ||
                    (sh.mode == M_EXACTLY && sh.size > 0) ||
                    (sw.mode == M_AT_MOST && sw.size > 0) ||
                    (sh.mode == M_AT_MOST && sh.size > 0);
                bool incomplete_emulation =
                    (ow == 0 && oh == 0 && spec_demands_size);
                // R-NEW-438 arm 2 — AOSP ViewGroup.onMeasure CONTRACT law:
                // a container onMeasure MUST measure its children before
                // setMeasuredDimension (ViewGroup.java measureChildren /
                // dispatchMeasureHover... contract; every AOSP container
                // does). An override that returns a size but left every
                // visible child UNMEASURED (0x0) violated the contract
                // through incomplete emulation. Evidence: opencalculator
                // v53 SlidingUpPanelLayout.onMeasure returned a real size
                // while its whole subtree (ConstraintLayout2 → TableLayout
                // → 8 rows → 34 buttons) stayed measured=0x0 — the native
                // walk never descended, and the render only had the black
                // display bar. The native container law (which models the
                // same AOSP semantics) takes over exactly like arm 1.
                if (!incomplete_emulation && is_container_node(n)) {
                    size_t visible = 0;
                    bool any_child_measured = false;
                    for (uint32_t cid : n->children) {
                        auto* c = views->find_node(cid);
                        if (!c || c->visibility == 8) continue;
                        ++visible;
                        if (c->measured_width > 0 || c->measured_height > 0) {
                            any_child_measured = true;
                            break;
                        }
                    }
                    if (visible > 0 && !any_child_measured)
                        incomplete_emulation = true;
                }
                if (!incomplete_emulation) {
                    ::miniandroid::framework::m35_geo_trace(n, "inf-complete");
                    n->measured_width = ow;
                    n->measured_height = oh;
                    return {ow, oh};
                }
                // F-NEW-453 (CONT-108): the DEX hook already wrote its
                // degenerate answer through setMeasuredDimension
                // (dex_measure_valid=true, dex_measured=0x0). The DEX
                // readback shadow (getMeasuredWidth/Height) prefers that
                // stale degenerate store over measured_* — the
                // SlidingUpPanelLayout fork then laid zero-size child rects
                // and its coverage law hid the keypad (F-NEW-451 blank
                // face). The native takeover is the authoritative answer:
                // invalidate the stale degenerate DEX write so readbacks
                // consume the native result.
                n->dex_measure_valid = false;
                n->dex_measured_w = 0;
                n->dex_measured_h = 0;
                // ── S27-W4 (the layout arm of the R-NEW-438 law): mark the
                // node so the paired DEX onLayout re-dispatch (R-NEW-466/
                // R445) is skipped for this pass when the canonical native
                // frame is non-degenerate — the same incomplete-emulation
                // surface, measured poisoning the canonical frames
                // (flip w4_diag4 [T58-FRAME] child.layout(0,0,0,0) receipts).
                n->dex_measure_takeover = true;
                if (getenv("U007_LAYOUT_DEBUG"))
                    fprintf(stderr, "[U007-LAYOUT] R-NEW-438 degenerate DEX "
                                    "onMeasure (%dx%d) at view %u (%s) — "
                                    "native container law takes over\n",
                            ow, oh, vid, n->class_desc.c_str());
            }
        }
        // ── S100 #345 CHILD-SNAPSHOT LAW ─────────────────────────────────────
        // The measure pass iterates a SNAPSHOT of the child list taken after
        // the DEX onMeasure hook. Children added during the pass are measured
        // on the NEXT traversal (AOSP ViewRootImpl requestLayout scheduling
        // semantics) — never a live-size walk over a mid-pass mutated list.
        const std::vector<uint32_t> kids(n->children.begin(), n->children.end());
        std::vector<std::pair<int,int>> child_sizes(kids.size());
        // G10 FIX-G10-001 (AOSP LinearLayout.java): the orientation field is
        // `mOrientation = a.getInt(..., HORIZONTAL)` with the field itself
        // initialized to HORIZONTAL — an orientation that was never set
        // (XML omitted the attribute / programmatic construction) means
        // HORIZONTAL. ViewNode keeps -1 as the "unset" evidence value; the
        // layout law consumes unset as horizontal at every decision point.
        const bool horiz_ll = n->orientation != 1;
        // ===================================================================
        // MASTER-2 FIX-MEASURE-002 (§13): AOSP RelativeLayout measure law.
        // (RelativeLayout.java, android-15.0.0_r1 onMeasure). Previously RL
        // children were measured in declaration order with plain
        // ViewGroup.getChildMeasureSpec specs — a wrap_content child
        // anchored to siblings (below=/toRightOf=/alignParentRight=...)
        // measured at FULL available size regardless of its anchors, and
        // unparsed rules (alignLeft/alignTop/alignBottom/
        // alignParentLeft/alignParentRight) left whole constraint families
        // missing. Evidence: org.billthefarmer.scope v140 res/v9.xml —
        // Scope (wrap×wrap, toRightOf=yscale, above=xscale,
        // alignParentTop+Right) and Unit measured 0x0/1080x1920 where AOSP
        // resolves Scope to EXACTLY(1035)xEXACTLY(1860) and Unit to
        // EXACTLY(45)xEXACTLY(60) at 1080x1920.
        //
        // AOSP structure implemented here:
        //   1. two dependency-sorted passes (horizontal, vertical) —
        //      anchors measured + positioned before their dependents;
        //   2. applyHorizontalSizeRules / applyVerticalSizeRules — resolve
        //      the child's mLeft/mRight/mTop/mBottom from sibling anchors
        //      (+ their margins) or parent edges;
        //   3. getChildMeasureSpec — constraint-aware spec derivation
        //      (both edges fixed → EXACTLY(end-start); explicit size →
        //      EXACTLY(min(maxAvailable, size)); match_parent →
        //      EXACTLY(maxAvailable); wrap → AT_MOST(maxAvailable));
        //   4. positionChildHorizontal/Vertical — cache the remaining edge
        //      from the measured size at MEASURE time (AOSP onLayout only
        //      replays these cached edges).
        // Hostile deviation (documented): AOSP throws
        // "IllegalStateException: circular dependency in RelativeLayout";
        // the runtime falls back to declaration order + diagnostic so the
        // hostile battery's no-crash law holds.
        // ===================================================================
        const bool is_rl_container =
            container && is_a(n->class_desc, "Landroid/widget/RelativeLayout;");
        // F-148 (S72-W4): ConstraintLayout container law. Descriptor
        // substring match (support + androidx descriptors; the class lives
        // in a LIBRARY, not the platform hierarchy, so is_a() cannot walk
        // an ancestry chain for it — same family law as ViewPager).
        const bool is_cl_container =
            container && n->class_desc.find("ConstraintLayout") != std::string::npos;
        int content_w = 0, content_h = 0;
        bool rl_edges_aggregated = false;
        static const bool rl_trace =
            std::getenv("MINIANDROID_RL_TRACE") != nullptr;
        if (is_rl_container) {
            const int NOT_SET = INT_MIN;
            struct Edge { int l = NOT_SET, r = NOT_SET, t = NOT_SET, b = NOT_SET; };
            std::map<uint32_t, Edge> edges;

            auto name_to_id = [&](const std::string& nm) -> uint32_t {
                if (nm.empty()) return 0;
                for (uint32_t cid : n->children) {
                    auto* cn = views->find_node(cid);
                    if (cn && cn->visibility != 8 && cn->android_id_name == nm)
                        return cid;
                }
                return 0;
            };

            // Kahn topological sort over one axis' anchor rules (AOSP
            // DependencyGraph.getSortedViews). Self-dependency ignored
            // (AOSP da3003 law); cycle → declaration order + diagnostic.
            auto topo = [&](auto&& deps_of) -> std::vector<size_t> {
                const size_t N = kids.size();
                std::vector<size_t> indeg(N, 0), order;
                std::vector<std::vector<size_t>> adj(N);
                for (size_t i = 0; i < N; i++)
                    for (uint32_t dep : deps_of(i)) {
                        if (!dep) continue;
                        for (size_t j = 0; j < N; j++)
                            if (j != i && kids[j] == dep) {
                                adj[j].push_back(i);
                                indeg[i]++;
                            }
                    }
                std::vector<size_t> ready;
                for (size_t i = 0; i < N; i++)
                    if (!indeg[i]) ready.push_back(i);
                while (!ready.empty()) {
                    size_t u = ready.back(); ready.pop_back();
                    order.push_back(u);
                    for (size_t v : adj[u])
                        if (--indeg[v] == 0) ready.push_back(v);
                }
                if (order.size() != N) {
                    if (getenv("U007_LAYOUT_DEBUG"))
                        fprintf(stderr, "[U007-LAYOUT] RelativeLayout circular "
                                        "dependency — declaration order fallback\n");
                    order.resize(N);
                    for (size_t i = 0; i < N; i++) order[i] = i;
                }
                return order;
            };
            auto horiz_deps = [&](size_t i) -> std::vector<uint32_t> {
                auto* cn = views->find_node(kids[i]);
                if (!cn) return {};
                return {name_to_id(cn->rel_right_of_name),
                        name_to_id(cn->rel_left_of_name),
                        name_to_id(cn->rel_align_left_name),
                        name_to_id(cn->rel_align_right_name)};
            };
            auto vert_deps = [&](size_t i) -> std::vector<uint32_t> {
                auto* cn = views->find_node(kids[i]);
                if (!cn) return {};
                return {name_to_id(cn->rel_below_name),
                        name_to_id(cn->rel_above_name),
                        name_to_id(cn->rel_align_top_name),
                        name_to_id(cn->rel_align_bottom_name)};
            };

            // AOSP getChildMeasureSpec (RelativeLayout constraint law).
            auto rl_child_spec = [&](int start, int end, int childSize,
                                     int startMargin, int endMargin,
                                     int startPad, int endPad,
                                     int mySize) -> Spec {
                const bool isUnspec = mySize < 0;
                if (isUnspec) {
                    if (start != NOT_SET && end != NOT_SET)
                        return {std::max(0, end - start), M_EXACTLY};
                    if (childSize >= 0) return {childSize, M_EXACTLY};
                    return {0, M_UNSPEC};
                }
                const int ts = start == NOT_SET ? startPad + startMargin : start;
                const int te = end == NOT_SET ? mySize - endPad - endMargin : end;
                const int maxAvail = te - ts;
                if (start != NOT_SET && end != NOT_SET)
                    return {std::max(0, maxAvail), M_EXACTLY};
                if (childSize >= 0)
                    return {maxAvail >= 0 ? std::min(maxAvail, childSize)
                                          : childSize,
                            M_EXACTLY};
                if (childSize == -1) return {std::max(0, maxAvail), M_EXACTLY};
                // WRAP_CONTENT and unknown sentinels.
                if (maxAvail >= 0) return {maxAvail, M_AT_MOST};
                return {0, M_UNSPEC};
            };

            const int myWidth = sw.mode == M_UNSPEC ? -1 : sw.size;
            const int myHeight = sh.mode == M_UNSPEC ? -1 : sh.size;
            const int cg_default = n->child_gravity >= 0 ? n->child_gravity : 0;
            // AOSP RelativeLayout.onMeasure: `wrapContent = getLayoutParams()
            // .height == WRAP_CONTENT` (width twin identical). The centre
            // branches of positionChildHorizontal/Vertical are gated on
            // `!wrapContent` — a centreInParent/centerVertical child of a
            // WRAPPING RelativeLayout flows to padding+margin instead of
            // being centred, because the parent's own size is not known yet
            // (centring against it would feed the child's height back into
            // the parent's wrap measurement and inflate it). Without the
            // gate a centred child pushes the wrap box to the full AT_MOST
            // bound (#619 header RL measured 1080x1023 for 186px of
            // content).
            const bool rl_wrap_w = n->lp_width == -2;
            const bool rl_wrap_h = n->lp_height == -2;

            // ---- horizontal pass (sorted) ----
            for (size_t i : topo(horiz_deps)) {
                auto* cn = views->find_node(kids[i]);
                if (!cn || cn->visibility == 8) { child_sizes[i] = {0, 0}; continue; }
                Edge& e = edges[kids[i]];
                // ── LAYOUT-PIPE-001 (#606 D-wave): effective rules under the
                // RESOLVED direction (AOSP RelativeLayout.LayoutParams
                // .resolveLayoutDirection) — the directional aliases mirror;
                // literal LEFT/RIGHT rules never move.
                const bool rl_rtl = n->layout_dir_resolved == 1;
                std::string left_of_eff = cn->rel_left_of_name;
                std::string right_of_eff = cn->rel_right_of_name;
                std::string align_left_eff = cn->rel_align_left_name;
                std::string align_right_eff = cn->rel_align_right_name;
                bool apl_eff = cn->rel_align_parent_left;
                bool apr_eff = cn->rel_align_parent_right;
                if (rl_rtl) {
                    if (cn->rel_right_of_is_end) {
                        left_of_eff = cn->rel_right_of_name;   // END_OF → LEFT_OF
                        right_of_eff.clear();
                    }
                    if (cn->rel_left_of_is_start) {
                        right_of_eff = cn->rel_left_of_name;   // START_OF → RIGHT_OF
                        left_of_eff.clear();
                    }
                    if (cn->rel_align_right_is_end) {
                        align_left_eff = cn->rel_align_right_name;  // ALIGN_END → ALIGN_LEFT
                        align_right_eff.clear();
                    }
                    if (cn->rel_align_left_is_start) {
                        align_right_eff = cn->rel_align_left_name;  // ALIGN_START → ALIGN_RIGHT
                        align_left_eff.clear();
                    }
                    if (cn->rel_align_parent_right_is_end) { apl_eff = true; apr_eff = false; }
                    if (cn->rel_align_parent_left_is_start) { apr_eff = true; apl_eff = false; }
                }
                // applyHorizontalSizeRules (anchor margins included, AOSP).
                if (uint32_t a = name_to_id(left_of_eff)) {
                    auto* an = views->find_node(a);
                    if (an) e.r = edges[a].l - (an->lp_margin_left + cn->lp_margin_right);
                }
                if (uint32_t a = name_to_id(right_of_eff)) {
                    auto* an = views->find_node(a);
                    if (an) e.l = edges[a].r + (an->lp_margin_right + cn->lp_margin_left);
                }
                if (uint32_t a = name_to_id(align_left_eff)) {
                    auto* an = views->find_node(a);
                    if (an) e.l = edges[a].l + cn->lp_margin_left;
                }
                if (uint32_t a = name_to_id(align_right_eff)) {
                    auto* an = views->find_node(a);
                    if (an) e.r = edges[a].r - cn->lp_margin_right;
                }
                if (apl_eff)
                    e.l = n->padding_left + cn->lp_margin_left;
                if (apr_eff)
                    e.r = myWidth - n->padding_right - cn->lp_margin_right;

                const Spec wspec = rl_child_spec(e.l, e.r, cn->lp_width,
                                                 cn->lp_margin_left,
                                                 cn->lp_margin_right,
                                                 n->padding_left,
                                                 n->padding_right, myWidth);
                // measureChildHorizontal height law (modern targets:
                // mAllowBrokenMeasureSpecs=false,
                // mMeasureVerticalWithPaddingMargin=false).
                Spec hspec;
                if (myHeight < 0) {
                    if (cn->lp_height >= 0) hspec = {cn->lp_height, M_EXACTLY};
                    else hspec = {0, M_UNSPEC};
                } else if (cn->lp_height == -1) {
                    hspec = {std::max(0, myHeight), M_EXACTLY};
                } else {
                    hspec = {std::max(0, myHeight), M_AT_MOST};
                }
                auto sz = measure_node(views, kids[i], wspec, hspec, depth + 1);
                child_sizes[i] = sz;
                // positionChildHorizontal — cache edges from measured width.
                if (e.l == NOT_SET && e.r != NOT_SET) {
                    e.l = e.r - sz.first;
                } else if (e.l != NOT_SET && e.r == NOT_SET) {
                    e.r = e.l + sz.first;
                } else if (e.l == NOT_SET && e.r == NOT_SET) {
                    if ((cn->rel_center_in_parent || cn->rel_center_horizontal) &&
                        !rl_wrap_w) {
                        // LAYOUT-PIPE-001 (#606): AOSP positionChildHorizontal
                        // center law — centerInParent centers within the
                        // RESOLVED parent width, offset by
                        // (leftMargin - rightMargin). The old `sw.mode !=
                        // M_EXACTLY` guard was INVERTED: a normal full-screen
                        // RL root IS EXACTLY, so every centered child silently
                        // fell to flow-left (probe P5 measured (0,0) instead
                        // of (440,860)). The AOSP condition is on the PARENT's
                        // wrap flag (`!wrapContent`), not on the incoming spec
                        // mode — a wrap_content parent must NOT centre
                        // (F-NEW-673, #619 header RL).
                        e.l = (myWidth - sz.first) / 2 +
                              cn->lp_margin_left - cn->lp_margin_right;
                        e.r = e.l + sz.first;
                    } else {
                        e.l = n->padding_left + cn->lp_margin_left;
                        e.r = e.l + sz.first;
                    }
                }
                // FIX-MEASURE-002e: cache for the onLayout replay.
                cn->rl_cached_left = e.l;
                cn->rl_cached_right = e.r;
                cn->rl_edges_valid = true;
            }

            // ---- vertical pass (sorted) ----
            for (size_t i : topo(vert_deps)) {
                auto* cn = views->find_node(kids[i]);
                if (!cn || cn->visibility == 8) { child_sizes[i] = {0, 0}; continue; }
                Edge& e = edges[kids[i]];
                // applyVerticalSizeRules.
                if (uint32_t a = name_to_id(cn->rel_above_name)) {
                    auto* an = views->find_node(a);
                    if (an) e.b = edges[a].t - (an->lp_margin_top + cn->lp_margin_bottom);
                }
                if (uint32_t a = name_to_id(cn->rel_below_name)) {
                    auto* an = views->find_node(a);
                    if (an) e.t = edges[a].b + (an->lp_margin_bottom + cn->lp_margin_top);
                }
                if (uint32_t a = name_to_id(cn->rel_align_top_name)) {
                    auto* an = views->find_node(a);
                    if (an) e.t = edges[a].t + cn->lp_margin_top;
                }
                if (uint32_t a = name_to_id(cn->rel_align_bottom_name)) {
                    auto* an = views->find_node(a);
                    if (an) e.b = edges[a].b - cn->lp_margin_bottom;
                }
                // MASTER-2 FIX-MEASURE-002d: explicit RL rule booleans
                // (the legacy gravity-bit masks overlap — 0x50 & 0x30 =
                // 0x10 — and cannot encode RL rules unambiguously).
                if (cn->rel_align_parent_top)
                    e.t = n->padding_top + cn->lp_margin_top;
                if (cn->rel_align_parent_bottom)
                    e.b = myHeight - n->padding_bottom - cn->lp_margin_bottom;

                const Spec wspec = rl_child_spec(e.l, e.r, cn->lp_width,
                                                 cn->lp_margin_left,
                                                 cn->lp_margin_right,
                                                 n->padding_left,
                                                 n->padding_right, myWidth);
                const Spec hspec = rl_child_spec(e.t, e.b, cn->lp_height,
                                                 cn->lp_margin_top,
                                                 cn->lp_margin_bottom,
                                                 n->padding_top,
                                                 n->padding_bottom, myHeight);
                auto sz = measure_node(views, kids[i], wspec, hspec, depth + 1);
                child_sizes[i] = sz;
                // positionChildVertical — cache edges from measured height.
                if (e.t == NOT_SET && e.b != NOT_SET) {
                    e.t = e.b - sz.second;
                } else if (e.t != NOT_SET && e.b == NOT_SET) {
                    e.b = e.t + sz.second;
                } else if (e.t == NOT_SET && e.b == NOT_SET) {
                    if ((cn->rel_center_in_parent || cn->rel_center_vertical) &&
                        !rl_wrap_h) {
                        // LAYOUT-PIPE-001 (#606): the same AOSP
                        // positionChildVertical center law — margin offset
                        // applied (see the horizontal twin above). Gated on
                        // the parent's wrap flag exactly like AOSP's
                        // `!wrapContent` (F-NEW-673): centring a child inside
                        // a WRAPPING parent would resolve its top against a
                        // height that is itself derived from that child.
                        e.t = (myHeight - sz.second) / 2 +
                              cn->lp_margin_top - cn->lp_margin_bottom;
                        e.b = e.t + sz.second;
                    } else {
                        e.t = n->padding_top + cn->lp_margin_top;
                        e.b = e.t + sz.second;
                    }
                }
                // FIX-MEASURE-002e: cache for the onLayout replay.
                cn->rl_cached_top = e.t;
                cn->rl_cached_bottom = e.b;
                if (rl_trace) {
                    fprintf(stderr,
                            "[RL-TRACE-M] child=%u %s above='%s' below='%s'"
                            " alignTop='%s' alignBottom='%s' mt=%d mb=%d"
                            " -> t=%d b=%d sz=%dx%d\n",
                            kids[i], cn->class_desc.c_str(),
                            cn->rel_above_name.c_str(),
                            cn->rel_below_name.c_str(),
                            cn->rel_align_top_name.c_str(),
                            cn->rel_align_bottom_name.c_str(),
                            cn->lp_margin_top, cn->lp_margin_bottom,
                            e.t, e.b, sz.first, sz.second);
                }
            }

            // AOSP wrap-RL content: max extents over resolved EDGES (not
            // child content sizes), margins included.
            content_w = 0; content_h = 0;
            for (size_t i = 0; i < kids.size(); i++) {
                auto* cn = views->find_node(kids[i]);
                if (!cn || cn->visibility == 8) continue;
                const Edge& e = edges[kids[i]];
                if (e.r != INT_MIN) content_w = std::max(content_w, e.r + cn->lp_margin_right);
                if (e.b != INT_MIN) content_h = std::max(content_h, e.b + cn->lp_margin_bottom);
            }
            (void)cg_default;
            rl_edges_aggregated = true;
        } else if (is_cl_container) {
        // ===================================================================
        // F-148 (S72-W4): ConstraintLayout measure law (AOSP
        // ConstraintLayout resolving, anchor subset; ground truth:
        // zhangman.github.snake activity_main @ b4968c39 — every child
        // measured 0-wide / stacked at x=0 before this law, AOSP resolves
        // snake_view to EXACTLY(1080) and each button to its fixed dp size
        // at a biased position).
        //
        // AOSP structure implemented here (per-axis, topological):
        //   1. anchors resolve to target EDGES with the child's own margin
        //      on the anchored side; "parent" anchors bind to the padding
        //      box (paddingLeft/paddingRight law);
        //   2. dimension law:
        //        MATCH_CONSTRAINT (lp == 0) + both anchors → EXACTLY span
        //        fixed size + both anchors  → EXACTLY min(lp, span), then
        //                                     bias-positioned in the span
        //        wrap + both anchors        → AT_MOST span, bias-positioned
        //        one anchor                 → edge = anchor ± margin; the
        //                                     other edge from measured size
        //        no anchors                 → (0,0) + margins (AOSP default)
        //   3. bias law (ConstraintLayout.LayoutParams): leftover = span −
        //      size; offset = bias × leftover; default bias 0.5 (centered);
        //   4. resolved edges cache into the SAME onLayout-replay contract
        //      the RelativeLayout pass uses (rl_cached_* + rl_edges_valid),
        //      consumed by the is_cl layout branch below.
        // Hostile deviations (documented, same no-crash law as RL):
        //   - AOSP resolves one global Cassowary system (Guideline/chains/
        //     RATIO/groups included); the runtime resolves per-axis
        //     topologically and falls back to declaration order on cycles.
        //   - baseline anchors, dimensionRatio, percent sizes and chains
        //     are NOT in this subset (unparsed attrs fall back to the
        //     no-anchor law; recorded in the F-148 registry entry).
        // ===================================================================
        const int NOT_SET = INT_MIN;
        struct CEdge { int l = NOT_SET, r = NOT_SET, t = NOT_SET, b = NOT_SET; };
        std::map<uint32_t, CEdge> cedges;

        auto cl_name_to_id = [&](const std::string& nm) -> uint32_t {
            if (nm.empty() || nm == "parent") return 0;
            for (uint32_t cid : n->children) {
                auto* cn = views->find_node(cid);
                // F-NEW-329: GONE nodes REMAIN legal anchor targets (AOSP
                // ConstraintLayout: constraints may bind to a GONE widget —
                // it collapses to a point but its resolved edges still
                // anchor dependents; Guideline children are ALWAYS flagged
                // GONE-for-draw). Only the id NAME matters here.
                if (cn && cn->android_id_name == nm)
                    return cid;
            }
            return 0;
        };
        // Same Kahn law as the RL pass above (AOSP DependencyGraph).
        auto cl_topo = [&](auto&& deps_of) -> std::vector<size_t> {
            const size_t N = kids.size();
            std::vector<size_t> indeg(N, 0), order;
            std::vector<std::vector<size_t>> adj(N);
            for (size_t i = 0; i < N; i++)
                for (uint32_t dep : deps_of(i)) {
                    if (!dep) continue;
                    for (size_t j = 0; j < N; j++)
                        if (j != i && kids[j] == dep) {
                            adj[j].push_back(i);
                            indeg[i]++;
                        }
                }
            std::vector<size_t> ready;
            for (size_t i = 0; i < N; i++)
                if (!indeg[i]) ready.push_back(i);
            while (!ready.empty()) {
                size_t u = ready.back(); ready.pop_back();
                order.push_back(u);
                for (size_t v : adj[u])
                    if (--indeg[v] == 0) ready.push_back(v);
            }
            if (order.size() != N) {
                if (getenv("U007_LAYOUT_DEBUG"))
                    fprintf(stderr, "[U007-LAYOUT] ConstraintLayout circular "
                                    "dependency — declaration order fallback\n");
                order.resize(N);
                for (size_t i = 0; i < N; i++) order[i] = i;
            }
            return order;
        };

        const int myWidth = sw.mode == M_UNSPEC ? -1 : sw.size;
        const int myHeight = sh.mode == M_UNSPEC ? -1 : sh.size;

        // ---- horizontal pass (sorted) ----
        for (size_t i : cl_topo([&](size_t i) -> std::vector<uint32_t> {
                 auto* cn = views->find_node(kids[i]);
                 if (!cn) return {};
                 return {cl_name_to_id(cn->cl_left_to),
                         cl_name_to_id(cn->cl_right_to)};
             })) {
            auto* cn = views->find_node(kids[i]);
            if (!cn) { child_sizes[i] = {0, 0}; continue; }
            // F-NEW-329: Guideline law (AOSP Guideline.java). A guideline is
            // an invisible constraint LINE — never measured, never drawn,
            // but its resolved edge anchors dependents. orientation 0 =
            // HORIZONTAL (fixes Y — resolved in the vertical pass),
            // 1 = VERTICAL (fixes X — resolved HERE against the container
            // content width). Evidence: opencalculator v53 guideline1/2.
            if (cn->class_desc.find("Guideline") != std::string::npos) {
                child_sizes[i] = {0, 0};
                if (cn->orientation == 1) {
                    CEdge& ge = cedges[kids[i]];
                    const int cw = std::max(0, myWidth - n->padding_left
                                            - n->padding_right);
                    int pos = INT_MIN;
                    if (cn->cl_guide_begin != INT_MIN)
                        pos = n->padding_left + (cn->cl_guide_begin >= 0
                                 ? cn->cl_guide_begin : cw + cn->cl_guide_begin);
                    else if (cn->cl_guide_end != INT_MIN)
                        pos = (myWidth - n->padding_right)
                              - (cn->cl_guide_end >= 0
                                 ? cn->cl_guide_end : cw + cn->cl_guide_end);
                    else if (cn->cl_guide_percent >= 0.0f)
                        pos = n->padding_left + (int)std::lround(
                                  cn->cl_guide_percent * (float)cw);
                    if (pos != INT_MIN) { ge.l = pos; ge.r = pos; }
                }
                continue;
            }
            if (cn->visibility == 8) { child_sizes[i] = {0, 0}; continue; }
            CEdge& e = cedges[kids[i]];
            if (cn->cl_left_edge) {
                if (cn->cl_left_to == "parent")
                    e.l = n->padding_left + cn->lp_margin_left;
                else if (uint32_t a = cl_name_to_id(cn->cl_left_to)) {
                    const int ax = (cn->cl_left_edge == 1) ? cedges[a].l
                                                           : cedges[a].r;
                    e.l = ax + cn->lp_margin_left;
                }
            }
            if (cn->cl_right_edge) {
                if (cn->cl_right_to == "parent")
                    e.r = myWidth - n->padding_right - cn->lp_margin_right;
                else if (uint32_t a = cl_name_to_id(cn->cl_right_to)) {
                    const int ax = (cn->cl_right_edge == 1) ? cedges[a].l
                                                            : cedges[a].r;
                    e.r = ax - cn->lp_margin_right;
                }
            }
            // width spec (both-anchors law; single/no-anchor fallback)
            Spec wspec;
            const bool h_both = e.l != NOT_SET && e.r != NOT_SET;
            if (h_both) {
                const int span = std::max(0, e.r - e.l);
                // F-NEW-329 dimension law (AOSP ConstraintLayout): a child
                // anchored on BOTH edges fills the span — MATCH_CONSTRAINT
                // (0) spans it and MATCH_PARENT (-1) is FIXED to it. The
                // pre-fix AT_MOST law let content-sized subtrees shrink
                // inside their span (sliding_layout measured 579/1080).
                if (cn->lp_width == 0 || cn->lp_width == -1)
                    wspec = {span, M_EXACTLY};
                else if (cn->lp_width >= 0)       wspec = {std::min(cn->lp_width, span), M_EXACTLY};
                else                              wspec = {span, M_AT_MOST};
            } else if (cn->lp_width >= 1) {
                wspec = {cn->lp_width, M_EXACTLY};
            } else {
                // F-NEW-329: MATCH_CONSTRAINT with an unresolved anchor on
                // this axis degrades to WRAP (AOSP solver: a one-anchor 0dp
                // widget wraps its content). The old child_spec(...,0) path
                // answered EXACTLY(0) and collapsed whole families
                // (opencalc inputHSV/resultHSV measured 52x0).
                wspec = child_spec(sw, hpad + cn->lp_margin_left + cn->lp_margin_right,
                                   cn->lp_width == 0 ? -2 : cn->lp_width);
            }
            // height spec: resolved in the vertical pass; fixed stays exact.
            Spec hspec = cn->lp_height > 0 ? Spec{cn->lp_height, M_EXACTLY}
                                            : child_spec(sh, vpad + cn->lp_margin_top + cn->lp_margin_bottom,
                                                         cn->lp_height == 0 ? -2 : cn->lp_height);
            auto sz = measure_node(views, kids[i], wspec, hspec, depth + 1);
            child_sizes[i] = sz;
            if (h_both) {
                if (cn->lp_width != 0) {
                    const int span = std::max(0, e.r - e.l);
                    const int w = sz.first;
                    const int off = (int)(cn->cl_bias_x * (float)(span - w));
                    e.l += off; e.r = e.l + w;
                }  // MATCH_CONSTRAINT: edges already span the full width
            } else if (e.l != NOT_SET) {
                e.r = e.l + sz.first;
            } else if (e.r != NOT_SET) {
                e.l = e.r - sz.first;
            } else {
                e.l = n->padding_left + cn->lp_margin_left;  // AOSP (0,0) default
                e.r = e.l + sz.first;
            }
            cn->rl_cached_left = e.l;
            cn->rl_cached_right = e.r;
        }

        // ---- vertical pass (sorted) ----
        for (size_t i : cl_topo([&](size_t i) -> std::vector<uint32_t> {
                 auto* cn = views->find_node(kids[i]);
                 if (!cn) return {};
                 return {cl_name_to_id(cn->cl_top_to),
                         cl_name_to_id(cn->cl_bottom_to)};
             })) {
            auto* cn = views->find_node(kids[i]);
            if (!cn) { child_sizes[i] = {0, 0}; continue; }
            // F-NEW-329: Guideline law — HORIZONTAL guideline (orientation 0)
            // fixes its Y against the container content height; VERTICAL
            // guidelines fixed their X in the horizontal pass.
            if (cn->class_desc.find("Guideline") != std::string::npos) {
                child_sizes[i] = {0, 0};
                if (cn->orientation == 0) {
                    CEdge& ge = cedges[kids[i]];
                    const int chh = std::max(0, myHeight - n->padding_top
                                             - n->padding_bottom);
                    int pos = INT_MIN;
                    if (cn->cl_guide_begin != INT_MIN)
                        pos = n->padding_top + (cn->cl_guide_begin >= 0
                                 ? cn->cl_guide_begin : chh + cn->cl_guide_begin);
                    else if (cn->cl_guide_end != INT_MIN)
                        pos = (myHeight - n->padding_bottom)
                              - (cn->cl_guide_end >= 0
                                 ? cn->cl_guide_end : chh + cn->cl_guide_end);
                    else if (cn->cl_guide_percent >= 0.0f)
                        pos = n->padding_top + (int)std::lround(
                                  cn->cl_guide_percent * (float)chh);
                    if (pos != INT_MIN) { ge.t = pos; ge.b = pos; }
                }
                continue;
            }
            if (cn->visibility == 8) { child_sizes[i] = {0, 0}; continue; }
            CEdge& e = cedges[kids[i]];
            if (cn->cl_top_edge) {
                if (cn->cl_top_to == "parent")
                    e.t = n->padding_top + cn->lp_margin_top;
                else if (uint32_t a = cl_name_to_id(cn->cl_top_to)) {
                    const int ay = (cn->cl_top_edge == 1) ? cedges[a].t
                                                          : cedges[a].b;
                    e.t = ay + cn->lp_margin_top;
                }
            }
            if (cn->cl_bottom_edge) {
                if (cn->cl_bottom_to == "parent")
                    e.b = myHeight - n->padding_bottom - cn->lp_margin_bottom;
                else if (uint32_t a = cl_name_to_id(cn->cl_bottom_to)) {
                    const int ay = (cn->cl_bottom_edge == 1) ? cedges[a].t
                                                             : cedges[a].b;
                    e.b = ay - cn->lp_margin_bottom;
                }
            }
            // width spec: horizontal edges are final now (both-anchors law).
            const bool w_both = e.l != NOT_SET && e.r != NOT_SET;
            Spec wspec;
            if (w_both) {
                const int span = std::max(0, e.r - e.l);
                // F-NEW-329 dimension law: both anchors — 0dp and match_parent
                // both FILL the span (AOSP ConstraintLayout).
                if (cn->lp_width == 0 || cn->lp_width == -1)
                    wspec = {span, M_EXACTLY};
                else if (cn->lp_width >= 0)       wspec = {std::min(cn->lp_width, span), M_EXACTLY};
                else                              wspec = {span, M_AT_MOST};
            } else if (cn->lp_width >= 1) {
                wspec = {cn->lp_width, M_EXACTLY};
            } else {
                // F-NEW-329: unresolved-anchor MATCH_CONSTRAINT degrades to
                // WRAP (never EXACTLY(0)).
                wspec = child_spec(sw, hpad + cn->lp_margin_left + cn->lp_margin_right,
                                   cn->lp_width == 0 ? -2 : cn->lp_width);
            }
            Spec hspec;
            const bool v_both = e.t != NOT_SET && e.b != NOT_SET;
            if (v_both) {
                const int span = std::max(0, e.b - e.t);
                // F-NEW-329 dimension law (vertical axis): 0dp spans, and
                // MATCH_PARENT (-1) is FIXED to the span. Evidence:
                // opencalc sliding_layout lp=-1/0 — the pre-fix law measured
                // it AT_MOST and its content-sized subtree shrank to 579.
                if (cn->lp_height == 0 || cn->lp_height == -1)
                    hspec = {span, M_EXACTLY};
                else if (cn->lp_height >= 0)       hspec = {std::min(cn->lp_height, span), M_EXACTLY};
                else                               hspec = {span, M_AT_MOST};
            } else if (cn->lp_height >= 1) {
                hspec = {cn->lp_height, M_EXACTLY};
            } else {
                // F-NEW-329: unresolved-anchor MATCH_CONSTRAINT degrades to
                // WRAP (never EXACTLY(0)).
                hspec = child_spec(sh, vpad + cn->lp_margin_top + cn->lp_margin_bottom,
                                   cn->lp_height == 0 ? -2 : cn->lp_height);
            }
            auto sz = measure_node(views, kids[i], wspec, hspec, depth + 1);
            child_sizes[i] = sz;
            if (v_both) {
                if (cn->lp_height != 0) {
                    const int span = std::max(0, e.b - e.t);
                    const int h = sz.second;
                    const int off = (int)(cn->cl_bias_y * (float)(span - h));
                    e.t += off; e.b = e.t + h;
                }  // MATCH_CONSTRAINT: edges already span the full height
            } else if (e.t != NOT_SET) {
                e.b = e.t + sz.second;
            } else if (e.b != NOT_SET) {
                e.t = e.b - sz.second;
            } else {
                e.t = n->padding_top + cn->lp_margin_top;  // AOSP (0,0) default
                e.b = e.t + sz.second;
            }
            // F-148: cache the FULL resolved edge set (onLayout replay).
            cn->rl_cached_left = e.l;
            cn->rl_cached_top = e.t;
            cn->rl_cached_right = e.r;
            cn->rl_cached_bottom = e.b;
            cn->rl_edges_valid = true;
        }

        // AOSP wrap-CL content: max extents over resolved EDGES, margins
        // included (same law as the RL aggregation above). F-NEW-329:
        // guidelines NEVER contribute to the wrap content (they are
        // constraint lines, not widgets).
        content_w = 0; content_h = 0;
        for (size_t i = 0; i < kids.size(); i++) {
            auto* cn = views->find_node(kids[i]);
            if (!cn || cn->visibility == 8) continue;
            if (cn->class_desc.find("Guideline") != std::string::npos) continue;
            const CEdge& e = cedges[kids[i]];
            if (e.r != INT_MIN) content_w = std::max(content_w, e.r + cn->lp_margin_right);
            if (e.b != INT_MIN) content_h = std::max(content_h, e.b + cn->lp_margin_bottom);
        }
        } else for (size_t i = 0; i < kids.size(); i++) {
            auto* cn = views->find_node(kids[i]);
            if (!cn) { child_sizes[i] = {0, 0}; continue; }
            int cw_ = cn->lp_width  == INT_MIN ? -2 : cn->lp_width;
            int ch_ = cn->lp_height == INT_MIN ? -2 : cn->lp_height;
            // F-NEW-228 LEG-A (AOSP TableLayout.findLargestCells,
            // TableLayout.java L527-529: `layoutParams.height =
            // LayoutParams.WRAP_CONTENT` forced on every visible TableRow
            // BEFORE super.measureVertical): a table row's first-pass
            // main-axis measurement is its CONTENT height, never the
            // match-parent inflation. The match+weight rows measured
            // against the table's full spec poisoned mTotalLength →
            // negative excess → weighted rows collapsed to 0 and the last
            // row was pushed off-screen (opencalc: rows 731/738 h=0, row
            // 753 at y=2274 h=1056; expected ≈ equal ~358px rows).
            if (is_a(n->class_desc, "Landroid/widget/TableLayout;") &&
                is_a(cn->class_desc, "Landroid/widget/TableRow;") && ch_ == -1)
                ch_ = -2;
            Spec csw = child_spec(sw, hpad + cn->lp_margin_left + cn->lp_margin_right, cw_);
            Spec csh = child_spec(sh, vpad + cn->lp_margin_top + cn->lp_margin_bottom, ch_);
            // G04 §9 (LinearLayout.java L855 useExcessSpace law): a
            // 0dp+weight child is NOT measured at its content size in the
            // first pass — it contributes only its margins to mTotalLength
            // and is sized from scratch with an EXACTLY share in the weight
            // pass. Measure it with an EXACTLY-0 main-axis spec (cross axis
            // still normal) so its cross-axis content size stays correct.
            //
            // R-NEW-438 (S132) — AOSP measureHorizontal/Vertical AT_MOST
            // branch (LinearLayout.java android-14: `else { if
            // (useExcessSpace) lp.width = WRAP_CONTENT; …
            // measureChildBeforeLayout(...) }`): when the parent's MAIN-axis
            // spec is AT_MOST/UNSPECIFIED (wrap measurement), the weighted
            // child IS measured — with WRAP_CONTENT on the main axis — so
            // its content size feeds the container's own wrap size and its
            // CROSS-axis content (the button text height inside a
            // wrap-height TableRow) reaches maxHeight. The old
            // always-EXACTLY-0 law collapsed every wrap container whose
            // children were all 0dp+weight (opencalculator v53 rows:
            // buttons content 231x126 measured 0 main → row wrap 0x0 →
            // the whole pad collapsed to 42x1921 padding-only).
            if (parent_ll && cn->layout_weight > 0) {
                const bool main_exact =
                    horiz_ll ? (sw.mode == M_EXACTLY) : (sh.mode == M_EXACTLY);
                if (main_exact) {
                    if (!horiz_ll && ch_ == 0) csh = {0, M_EXACTLY};
                    if (horiz_ll && cw_ == 0)  csw = {0, M_EXACTLY};
                } else {
                    // AT_MOST/UNSPEC main axis: measure the weighted child
                    // WRAP (AOSP lp.width = WRAP_CONTENT restore-after law;
                    // the weight pass re-sizes it with the EXACTLY share).
                    if (!horiz_ll && ch_ == 0) ch_ = -2;
                    if (horiz_ll && cw_ == 0)  cw_ = -2;
                    // The child's own resolve must answer its MEASURED
                    // content, not re-apply the XML 0dp lp shortcut.
                    cn->measure_weight_wrap = true;
                    csw = child_spec(sw, hpad + cn->lp_margin_left + cn->lp_margin_right, cw_);
                    csh = child_spec(sh, vpad + cn->lp_margin_top + cn->lp_margin_bottom, ch_);
                }
            }
            // ScrollView measures its single child with UNSPECIFIED height
            // (AOSP ScrollView.onMeasure law).
            if (n->class_desc.find("ScrollView;") != std::string::npos &&
                n->class_desc.find("Horizontal") == std::string::npos)
                csh = {std::max(0, sh.size - vpad), M_UNSPEC};
            // LAYOUT-PIPE-001 (#606): HorizontalScrollView measures its
            // child with UNSPECIFIED WIDTH — the exact AOSP mirror of the
            // vertical law (HorizontalScrollView.onMeasure). Without it the
            // wrap content child got EXACTLY(viewport) and paged content
            // wider than the screen collapsed to 1080 (probe P7).
            if (n->class_desc.find("HorizontalScrollView") !=
                std::string::npos)
                csw = {std::max(0, sw.size - hpad), M_UNSPEC};
            child_sizes[i] = measure_node(views, kids[i], csw, csh, depth + 1);
        }

        // ===================================================================
        // MASTER-2 FIX-MEASURE-004 (§16): AOSP LinearLayout weight re-
        // distribution happens INSIDE onMeasure (measureVertical
        // L985-1045 / measureHorizontal) — EVERY measure pass must produce
        // the weighted share, because a later measure-only pass (renderer,
        // re-layout) would otherwise reset 0dp+weight children to their
        // first-pass EXACTLY(0) size. Evidence: headingcalculator v1 —
        // weight=1000 button rows measured EXACTLY(480) in the layout-
        // phase weight pass, then a renderer measure pass reset them to
        // 1080x0 (SPEC trace: depth=3 EXACTLY(0) with no re-measure
        // afterwards). The layout-phase weight law stays: it recomputes
        // the same shares for positioning (idempotent).
        // ===================================================================
        if (!is_rl_container && container &&
            is_a(n->class_desc, "Landroid/widget/LinearLayout;")) {
            // F-NEW-228 LEG-B: the TableLayout/TableRow exclusion is
            // REMOVED — AOSP TableLayout.onMeasure → measureVertical →
            // super.measureVertical (TableLayout.java L470-476) means the
            // LinearLayout weight pass RUNS for table rows, and TableRow is
            // a plain horizontal LinearLayout (same law for its cells).
            bool main_horiz = n->orientation != 1;   // FIX-G10-001
            // F-NEW-228 LEG-B2 (AOSP TableLayout.java L433-437: onMeasure
            // enforces VERTICAL — rows are its only children): the
            // TableLayout orientation field is never XML-set (orient=-1),
            // so the FIX-G10-001 default-horizontal law misroutes the
            // weight pass to the WIDTH axis (rows received EXACTLY(width)
            // shares and EXACTLY(screen) cross heights: measured 0x1920).
            // Same force as the first pass (FIX-G12-001) and the layout
            // phase (G12).
            if (is_a(n->class_desc, "Landroid/widget/TableLayout;"))
                main_horiz = false;
            const Spec& mspec = main_horiz ? sw : sh;
            const Spec& cspec = main_horiz ? sh : sw;
            if (mspec.mode != M_UNSPEC) {
                const int mpad = main_horiz ? hpad : vpad;
                const int cpad = main_horiz ? vpad : hpad;
                std::vector<size_t> vis;
                for (size_t i = 0; i < kids.size(); i++) {
                    auto* cn = views->find_node(kids[i]);
                    if (cn && cn->visibility != 8) vis.push_back(i);
                }
                int total_length = 0;
                float weight_total = 0.0f;
                bool has_weight = false;
                for (size_t i : vis) {
                    auto* cn = views->find_node(kids[i]);
                    const int m = main_horiz
                                      ? cn->lp_margin_left + cn->lp_margin_right
                                      : cn->lp_margin_top + cn->lp_margin_bottom;
                    const int lp_main = main_horiz ? cn->lp_width : cn->lp_height;
                    if (cn->layout_weight > 0) {
                        has_weight = true;
                        weight_total += cn->layout_weight / 1000.0f;
                        if (lp_main != 0)
                            // F-NEW-228 FIX (AOSP mTotalLength law): the
                            // weighted child's main-axis measurement —
                            // measured_HEIGHT for a vertical container (the
                            // old measured_width poisoned total_length for
                            // wrap/match+weight rows: opencalc rows added
                            // 1038/945 widths instead of 126 heights →
                            // negative excess → rows collapsed to 0).
                            total_length +=
                                (lp_main >= 0 ? lp_main
                                              : (main_horiz ? cn->measured_width
                                                            : cn->measured_height)) + m;
                        else
                            total_length += m;
                    } else {
                        total_length += (lp_main >= 0 ? lp_main
                                                      : (main_horiz ? cn->measured_width
                                                                    : cn->measured_height)) + m;
                    }
                }
                if (has_weight && weight_total > 0.0f) {
                    // F-NEW-228 LEG-C (AOSP LinearLayout.java L978-985):
                    // remainingExcess is computed against the RESOLVED
                    // container size — resolveSizeAndState caps a wrap
                    // (AT_MOST) container at min(content, spec), so a wrap
                    // container NEVER expands its weighted children (excess
                    // <= 0 there); only an EXACTLY container distributes
                    // positive excess. The old raw `spec.size - content`
                    // expanded weighted rows of every wrap-content
                    // container to the full available height.
                    // NOTE: ssw/headingcalc/secuso frames are identical
                    // under both laws at HEAD (bisected 2026-10-02) — their
                    // banked goldens are stale-config, not law-sensitive.
                    const int content_with_pad = mpad + total_length;
                    const int resolved = (mspec.mode == M_EXACTLY)
                                             ? mspec.size
                                             : std::min(content_with_pad,
                                                        mspec.size);
                    int excess = resolved - content_with_pad;
                    float rws = (n->weight_sum_valid && n->weight_sum > 0.0f)
                                    ? n->weight_sum : weight_total;
                    for (size_t i : vis) {
                        auto* cn = views->find_node(kids[i]);
                        if (cn->layout_weight <= 0) continue;
                        const float wgt = cn->layout_weight / 1000.0f;
                        int share = 0;
                        if (rws > 0.0f) {
                            share = (int)(wgt * (float)excess / rws);
                            excess -= share;
                            rws -= wgt;
                        }
                        const int lp_main = main_horiz ? cn->lp_width
                                                       : cn->lp_height;
                        const int base = lp_main == 0 ? 0
                                       : (lp_main >= 0 ? lp_main
                                                       : (main_horiz ? cn->measured_width
                                                                     : cn->measured_height));
                        const int final_main = std::max(0, base + share);
                        // Cross-axis spec law: the weighted re-measure uses
                        // the SAME cross spec the first pass used (AOSP
                        // measureChildBeforeLayout passes the container's
                        // own spec through getChildMeasureSpec) — for a
                        // wrap/match cross child that is child_spec's
                        // mode-preserving law, NOT EXACTLY(available).
                        // FIX-MEASURE-004b: EXACTLY(available) inflated
                        // match-height buttons inside a wrap-height row to
                        // the full 1920 (unote buttons row covered the
                        // whole screen after the measure-phase weight law).
                        const int lp_cross = main_horiz ? cn->lp_height
                                                        : cn->lp_width;
                        const int cm = main_horiz
                                           ? cn->lp_margin_top + cn->lp_margin_bottom
                                           : cn->lp_margin_left + cn->lp_margin_right;
                        const Spec main_s{std::max(0, final_main), M_EXACTLY};
                        const Spec cross_s = child_spec(cspec, cm, lp_cross);
                        child_sizes[i] = main_horiz
                                             ? measure_node(views, kids[i], main_s,
                                                       cross_s, depth + 1)
                                             : measure_node(views, kids[i], cross_s,
                                                       main_s, depth + 1);
                    }
                }
            }
        }

        // ===================================================================
        // M3 FIX-M3-004 (§4/§6 — AOSP LinearLayout match-parent second-pass
        // remeasure, LinearLayout.java measureVertical/measureHorizontal
        // "Remeasure the match-parent children" block): a MATCH_PARENT
        // child is FIRST measured with the parent's full spec size, then
        // REMEASURED against the space LEFT by the non-match siblings —
        // EXACTLY(specSize - usedByOthers) when the container spec is
        // exact/at-most. Without the second pass a [wrap header, match
        // body] vertical pair gives the body the FULL parent height and
        // the pair overflows (headingcalculator: keypad measured
        // EXACTLY(1920) next to a 158px display → keypad rows pitched
        // 480px and the bottom rows fell off-screen; the AOSP result is
        // EXACTLY(1762) → rows share the remainder). This is a
        // measurement-semantics law (not layout-time geometry): every
        // later pass recomputes the same share.
        // ===================================================================
        if (!is_rl_container && container &&
            is_a(n->class_desc, "Landroid/widget/LinearLayout;") &&
            !is_a(n->class_desc, "Landroid/widget/TableLayout;") &&
            !is_a(n->class_desc, "Landroid/widget/TableRow;")) {
            const bool main_horiz2 = n->orientation != 1;   // FIX-G10-001
            const Spec& mspec2 = main_horiz2 ? sw : sh;
            if (mspec2.mode != M_UNSPEC) {
                const int mpad2 = main_horiz2 ? hpad : vpad;
                // 1) used = main-axis size consumed by NON-match children
                //    (final values after the weight pass above).
                int used = 0;
                bool has_match = false;
                std::vector<size_t> match_idx;
                for (size_t i = 0; i < kids.size(); i++) {
                    auto* cn = views->find_node(kids[i]);
                    if (!cn || cn->visibility == 8) continue;
                    const int lp_main = main_horiz2 ? cn->lp_width : cn->lp_height;
                    const int m = main_horiz2
                                      ? cn->lp_margin_left + cn->lp_margin_right
                                      : cn->lp_margin_top + cn->lp_margin_bottom;
                    if (lp_main == -1) {
                        has_match = true;
                        match_idx.push_back(i);
                    } else {
                        used += (main_horiz2 ? child_sizes[i].first
                                             : child_sizes[i].second) + m;
                    }
                }
                // 2) remeasure every match-parent child with the remainder.
                if (has_match) {
                    const int remaining =
                        std::max(0, mspec2.size - mpad2 - used);
                    const Spec& cspec2 = main_horiz2 ? sh : sw;
                    const int cpad2 = main_horiz2 ? vpad : hpad;
                    for (size_t i : match_idx) {
                        auto* cn = views->find_node(kids[i]);
                        // AOSP getChildMeasureSpec for a MATCH_PARENT child:
                        // the spec excludes the PARENT padding AND the
                        // child's own margins on BOTH axes.
                        const int m_main = main_horiz2
                                               ? cn->lp_margin_left + cn->lp_margin_right
                                               : cn->lp_margin_top + cn->lp_margin_bottom;
                        const int m_cross = main_horiz2
                                                ? cn->lp_margin_top + cn->lp_margin_bottom
                                                : cn->lp_margin_left + cn->lp_margin_right;
                        const int lp_cross = main_horiz2 ? cn->lp_height
                                                        : cn->lp_width;
                        const Spec main_s{std::max(0, remaining - m_main),
                                          M_EXACTLY};
                        const Spec cross_s = child_spec(cspec2, cpad2 + m_cross,
                                                        lp_cross);
                        child_sizes[i] = main_horiz2
                                             ? measure_node(views, kids[i], main_s,
                                                       cross_s, depth + 1)
                                             : measure_node(views, kids[i], cross_s,
                                                       main_s, depth + 1);
                    }
                }
            }
        }

        if (!rl_edges_aggregated) {
        if (!container) {
            // ---- leaf: real text/image content size ----
            const std::string& t = !n->text.empty() ? n->text : n->hint;
            float ts = n->text_size_px > 0 ? n->text_size_px
                                           : 14.0f * metrics_.density;
            if (!t.empty()) {
                // Real shaped measurement with word wrap against the
                // available content width (SINGLE SOURCE OF TRUTH with the
                // draw path — fonts::layout_text).
                const float avail_w = sw.mode == M_UNSPEC ? 0.0f
                                          : (float)std::max(0, sw.size - hpad);
                // G32: measure with the SAME face the draw path resolves
                // (AOSP fonts.xml family law).
                int face_idx = fonts::FACE_SYSTEM;
                if (!n->font_family.empty())
                    face_idx = fonts::TextShaper::instance().resolve_family(
                        n->font_family, n->text_bold);
                auto lay = fonts::layout_text(t, ts, n->text_bold, avail_w,
                                              n->num_lines, face_idx,
                                              n->line_spacing_mult,
                                              n->line_spacing_add_px,
                                              n->include_font_pad,
                                              n->elegant_text_height,
                                              n->ellipsize);  // MG-073
                content_w = std::max(content_w, (int)std::ceil(
                    avail_w > 0 ? std::min(lay.max_line_width, avail_w)
                                : lay.max_line_width));
                content_h = std::max(content_h, (int)std::ceil(lay.block_height()));
                // Evidence: remember the measured line count (task §3 log).
                n->num_lines = (n->num_lines > 0)
                             ? std::min(n->num_lines, (int)lay.lines.size())
                             : (int)lay.lines.size();
            }
            // G04 §8 (ImageView.java onMeasure L1141+ law): the drawable's
            // density-scaled intrinsic size IS the image content dimension.
            // The 48dp default applies ONLY when no intrinsic size is
            // knowable (no file / unprobeable image) — the AOSP wrap
            // fallback for an unresolvable drawable.
            int iw = 0, ih = 0;
            if (image_intrinsic_size(n->src_drawable_path, n->src_density, &iw, &ih) ||
                image_intrinsic_size(n->image_drawable_path, n->src_density, &iw, &ih)) {
                // F-142b (AOSP ImageView.java onMeasure L1141+ law): the
                // desired size is the density-scaled intrinsic, THEN the
                // XML measure caps apply:
                //   widthFit  = maxWidth>0  && desiredW > maxWidth
                //   heightFit = maxHeight>0 && desiredH > maxHeight
                //   both fit  → aspect-true fit into the max box;
                //   one fits  → cap that axis, rescale the other by the
                //               SAME factor (adjustViewBounds keeps aspect);
                //   no caps   → intrinsic unchanged.
                // Evidence: fishrings 300x300 mdpi fish on a 420dpi device
                // measured 788x788 (and clamped 896x1113 by AT_MOST) where
                // AOSP measures 110x110 (maxWidth=42dip/maxHeight=60dip +
                // adjustViewBounds). Applied BEFORE the AT_MOST spec clamp.
                const bool is_img_family =
                    n->class_desc.find("ImageView") != std::string::npos ||
                    n->class_desc.find("ImageButton") != std::string::npos;
                if (is_img_family && (n->max_w > 0 || n->max_h > 0)) {
                    const bool width_fit = n->max_w > 0 && iw > n->max_w;
                    const bool height_fit = n->max_h > 0 && ih > n->max_h;
                    if (width_fit && height_fit) {
                        const float aspect = (float)iw / (float)ih;
                        if ((float)n->max_w / (float)n->max_h > aspect) {
                            iw = (int)std::lround(n->max_h * aspect);
                            ih = n->max_h;
                        } else {
                            ih = (int)std::lround(n->max_w / aspect);
                            iw = n->max_w;
                        }
                    } else if (width_fit) {
                        if (n->adjust_view_bounds)
                            ih = (int)std::lround((float)ih * n->max_w / iw);
                        iw = n->max_w;
                    } else if (height_fit) {
                        if (n->adjust_view_bounds)
                            iw = (int)std::lround((float)iw * n->max_h / ih);
                        ih = n->max_h;
                    }
                }
                content_w = std::max(content_w, iw);
                content_h = std::max(content_h, ih);
                n->src_w = iw; n->src_h = ih;   // evidence + draw-path reuse
            } else if (!n->src_drawable_path.empty() ||
                (n->image_drawable_path.empty() && n->class_desc.find("ImageView") != std::string::npos)) {
                // image default 48dp when no intrinsic size is known (AOSP
                // ImageView wrap fallback).
                content_w = std::max(content_w, (int)std::lround(48 * metrics_.density));
                content_h = std::max(content_h, (int)std::lround(48 * metrics_.density));
            }
            // M3 F-005 FIX-B (AG, 2026-09-08): View foreground intrinsic —
            // AOSP View.java measure law: a view's wrap size includes its
            // foreground drawable's intrinsic minimum (getForeground ->
            // mForeground.getWidth/Height feed getSuggestedMinimumWidth).
            // Microtimer row buttons carry ONLY a foreground icon: without
            // this they measured 0x0 and stayed invisible (FINDING-005).
            if (!n->fg_drawable_path.empty()) {
                if (image_intrinsic_size(n->fg_drawable_path, n->src_density,
                                         &iw, &ih)) {
                    content_w = std::max(content_w, iw);
                    content_h = std::max(content_h, ih);
                } else {
                    // AOSP default-drawable fallback: 48dp minimum.
                    content_w = std::max(content_w, (int)std::lround(48 * metrics_.density));
                    content_h = std::max(content_h, (int)std::lround(48 * metrics_.density));
                }
            }
            if (n->class_desc.find("EditText") != std::string::npos &&
                content_h < (int)std::lround(40 * metrics_.density))
                content_h = (int)std::lround(40 * metrics_.density);
            if (n->class_desc.find("ProgressBar") != std::string::npos) {
                content_w = std::max(content_w, (int)std::lround(48 * metrics_.density));
                content_h = std::max(content_h, (int)std::lround(48 * metrics_.density));
            }
            // L-S95-BTNMIN-1 (S95 Wave-B, AOSP Widget.Material.Button style
            // law): core/res/res/values/styles_material.xml @ aosp-mirror
            // HEAD 1cdfff555f4a21f71ccc978290e2e212e2f8b168 (file sha256
            // 10eca71aaa2b3e49f63a6aa8a8fbb1a533a1e925fe428999d023f6cf81bd0
            // b07) — <style name="Widget.Material.Button"> carries
            // minHeight 48dip / minWidth 88dip; Widget.Material.Button
            // .Toggle inherits them via implicit name-chain parent, while
            // CheckBox/RadioButton (control_background_40dp style) and
            // ImageButton (Widget.ImageButton chain) do NOT. AOSP
            // TextView.onMeasure clamps
            // want = Math.max(want, getSuggestedMinimumHeight()) BEFORE
            // getDefaultSize, so a wrap_content Button measures
            // >= 48dip x 88dip density-scaled regardless of text size.
            // Evidence: bobball menu_main Buttons (layout_height=-2,
            // no min honored) measured 44px tall on a 3x-density device
            // where AOSP measures >= 144px — text ink then touched the
            // node bounds (semantic CLIPPED_TEXT on every descender
            // button) and the menu row pitch collapsed.
            {
                static const char* kMinSizeByDefault[] = {
                    "Button", "ToggleButton",
                };
                const std::string cls = n->class_desc;
                const size_t dot = cls.rfind('/');
                const std::string simple =
                    (dot == std::string::npos)
                        ? cls
                        : cls.substr(dot + 1, cls.size() - dot - 2);
                for (const char* k : kMinSizeByDefault) {
                    if (simple == k) {
                        content_w = std::max(content_w,
                            (int)std::lround(88 * metrics_.density));
                        content_h = std::max(content_h,
                            (int)std::lround(48 * metrics_.density));
                        break;
                    }
                }
            }
            // MASTER CAMPAIGN FIX (F8 default-onMeasure law — AOSP
            // View.java getDefaultSize): a custom leaf View whose chain
            // defines NO onMeasure override measures itself with
            // getDefaultSize(suggestedMinimum, spec): AT_MOST/EXACTLY →
            // specSize (the parent-available size), NOT the content size.
            // The flag is computed by the DEX engine at constructor time
            // (class_chain_defines_method — semantic ancestry, no name
            // heuristics). Evidence: org.billthefarmer.scope v140 —
            // Scope/YScale/XScale/Unit (plain View subclasses, wrap_content)
            // measured 0x0/0x1920 under the content-only model where AOSP
            // measures them at the available size.
            if (n->aosp_default_measure && content_w == 0 && content_h == 0 &&
                n->src_drawable_path.empty() && n->image_drawable_path.empty()) {
                // ── F-NEW-880 (S42, #599) note: the CONTENT law supersedes
                // the bound-taking at the DEX-measure DEFAULT sites (the
                // bridge direct/S109 laws + the ViewShadow measure arm —
                // the five dispatch sites of the law). THIS inflater F8 arm
                // is deliberately NOT one of them: it serves the window's
                // XML measure pass for custom views with no onMeasure and
                // no content model, where AOSP View.getDefaultSize answers
                // the spec size (the org.billthefarmer.scope evidence) —
                // the arm stays the AOSP law here.
                if (sw.mode != M_UNSPEC)
                    content_w = std::max(0, sw.size - hpad);
                if (sh.mode != M_UNSPEC)
                    content_h = std::max(0, sh.size - vpad);
            }
            // ── ROOT-064 (AOSP Space law — frameworks/base Space.java
            // getDefaultSize2, "Compare to: View.getDefaultSize"): Space
            // REPLACES the plain-View default measure with a variant where
            // AT_MOST answers the CHILD'S OWN SIZE (suggested minimum = 0),
            // NOT the spec size; only EXACTLY forces the spec size. A bare
            // addView(Space) spacer (generateDefaultLayoutParams → wrap/wrap)
            // must therefore measure 0 under AT_MOST and leave the leftover
            // to its weighted siblings. Evidence: forkgram nr1 login — the
            // spacer measured 1080x1920 under the plain-View
            // aosp_default_measure law, consumed the whole vertical
            // LinearLayout, the 0dp weight=1 content column collapsed to 0,
            // and the entire login content stacked at y>=1920 (off-screen;
            // [VSTACK] parent=11184 Space y=0 h=1920 / nr1$f y=1920 h=0).
            {
                const std::string& sc = n->class_desc;
                const size_t sdot = sc.rfind('/');
                const bool is_space =
                    sc == "Landroid/widget/Space;" ||
                    (sdot != std::string::npos && sc.compare(sdot, 7, "/Space;") == 0);
                if (is_space) {
                    if (sh.mode == M_AT_MOST) content_h = 0;
                    if (sw.mode == M_AT_MOST) content_w = 0;
                }
            }
            // Compound minimum (AOSP getSuggestedMinimum: 0 + padding).
            content_w = std::max(content_w, 0);
            content_h = std::max(content_h, 0);
        } else {
            // ---- container: children determine content size ----
            const bool is_ll = is_a(n->class_desc, "Landroid/widget/LinearLayout;");
            const bool is_scrollv = n->class_desc.find("ScrollView") != std::string::npos &&
                                    n->class_desc.find("Horizontal") == std::string::npos;
            const bool is_scrollh = n->class_desc.find("HorizontalScrollView") != std::string::npos;
            bool horizontal = n->orientation != 1;   // FIX-G10-001: unset (-1) = HORIZONTAL
            // G12 FIX-G12-001: AOSP TableLayout stacks its rows VERTICALLY
            // (android.widget.TableLayout — rows are its only children, its
            // own LinearLayout orientation field is never XML-set). Without
            // this the table measured as a horizontal row (content_w = sum
            // of row widths).
            if (is_a(n->class_desc, "Landroid/widget/TableLayout;"))
                horizontal = false;
            if (is_scrollv) horizontal = false;
            if (is_scrollh) horizontal = true;
            // F-S231-B (#585 §5): GridView column-contract measure law —
            // an ACTIVE grid wraps to rows·(row-max-h + vSpacing) − vSpacing
            // and its width usage is cols·track + (cols−1)·hSpacing
            // (AOSP GridView.onMeasure column math). An INACTIVE grid
            // (unparsed numColumns / 1 / AUTO_FIT without columnWidth)
            // keeps the pre-existing arm — no silent behavior change.
            int grid_cols_m = 0;
            if (n->class_desc.find("GridView;") != std::string::npos) {
                if (n->grid_num_columns > 1) grid_cols_m = n->grid_num_columns;
                else if (n->grid_num_columns == -1 && n->grid_column_width > 0) {
                    const int avail_w = std::max(0, sw.size - hpad);
                    grid_cols_m = std::max(1, (avail_w + n->grid_h_spacing) /
                        (n->grid_column_width + n->grid_h_spacing));
                }
            }
            if (grid_cols_m > 1) {
                const int avail_w = std::max(0, sw.size - hpad);
                int track = (avail_w - (grid_cols_m - 1) * n->grid_h_spacing) /
                            grid_cols_m;
                track = std::max(1, track);
                const size_t rows = (kids.size() + grid_cols_m - 1) / grid_cols_m;
                int stride_sum = 0;
                for (size_t r = 0; r < rows; ++r) {
                    int row_max = 0;
                    for (size_t k = 0; k < (size_t)grid_cols_m; ++k) {
                        size_t idx = r * grid_cols_m + k;
                        if (idx >= kids.size()) break;
                        auto* cn = views->find_node(kids[idx]);
                        int m = cn ? cn->lp_margin_top + cn->lp_margin_bottom : 0;
                        row_max = std::max(row_max, child_sizes[idx].second + m);
                    }
                    stride_sum += row_max + n->grid_v_spacing;
                }
                content_h = std::max(0, stride_sum - n->grid_v_spacing);
                content_w = grid_cols_m * track + (grid_cols_m - 1) * n->grid_h_spacing;
            } else if (is_a(n->class_desc, "Landroid/widget/GridLayout;")) {
                // ── LAYOUT-PIPE-001 (#606 D-wave): AOSP GridLayout track
                // law. Track size = max over its span-1 cells (margins
                // included); a spanned child's excess over its track sum is
                // split EVENLY across the spanned tracks — the documented
                // engine simplification of the AOSP linear-constraint
                // solver (arc links + Bellman-Ford in GridLayout.java);
                // identical result for the common single-largest-spanned
                // case. Wrap content = Σ tracks (GridLayout has NO spacing
                // attr — margins carry the gaps).
                int gl_cols = 0, gl_rows = 0;
                gl_resolve_cells(views, n, kids, gl_cols, gl_rows);
                // E-wave (#606 FINAL): the REAL AOSP constraint solve
                // replaces the D-wave even-split simplification — arc
                // families collected, fixpoint solved, content = Σ tracks.
                {
                    std::vector<int> tmax_c(gl_cols, 0), tmax_r(gl_rows, 0);
                    std::vector<int> smin_c, smax_c, ssz_c, smin_r, smax_r, ssz_r;
                    for (size_t i = 0; i < kids.size(); ++i) {
                        auto* cn = views->find_node(kids[i]);
                        if (!cn || cn->visibility == 8) continue;
                        const int cs = std::max(1, cn->grid_col_span);
                        const int rs = std::max(1, cn->grid_row_span);
                        const int mw = child_sizes[i].first +
                                       cn->lp_margin_left + cn->lp_margin_right;
                        const int mh = child_sizes[i].second +
                                       cn->lp_margin_top + cn->lp_margin_bottom;
                        if (cn->grid_col >= 0 && cn->grid_col < gl_cols) {
                            if (cs <= 1)
                                tmax_c[cn->grid_col] =
                                    std::max(tmax_c[cn->grid_col], mw);
                            else if (cn->grid_col + cs <= gl_cols) {
                                smin_c.push_back(cn->grid_col);
                                smax_c.push_back(cn->grid_col + cs);
                                ssz_c.push_back(mw);
                            }
                        }
                        if (cn->grid_row >= 0 && cn->grid_row < gl_rows) {
                            if (rs <= 1)
                                tmax_r[cn->grid_row] =
                                    std::max(tmax_r[cn->grid_row], mh);
                            else if (cn->grid_row + rs <= gl_rows) {
                                smin_r.push_back(cn->grid_row);
                                smax_r.push_back(cn->grid_row + rs);
                                ssz_r.push_back(mh);
                            }
                        }
                    }
                    std::vector<int> lc, lr;
                    gl_solve_tracks(tmax_c, smin_c, smax_c, ssz_c, lc);
                    gl_solve_tracks(tmax_r, smin_r, smax_r, ssz_r, lr);
                    content_w = lc.empty() ? 0 : lc.back();
                    content_h = lr.empty() ? 0 : lr.back();
                }
            } else if (is_a(n->class_desc, "Landroid/widget/FrameLayout;") ||
                is_a(n->class_desc, "Landroid/widget/RelativeLayout;") ||
                (!is_ll && !is_scrollv && !is_scrollh)) {
                for (const auto& cs : child_sizes) {
                    content_w = std::max(content_w, cs.first);
                    content_h = std::max(content_h, cs.second);
                }
            } else if (horizontal) {
                for (size_t i = 0; i < kids.size(); i++) {
                    auto* cn = views->find_node(kids[i]);
                    int m = cn ? cn->lp_margin_left + cn->lp_margin_right : 0;
                    content_w += child_sizes[i].first + m;
                    content_h = std::max(content_h, child_sizes[i].second +
                                    (cn ? cn->lp_margin_top + cn->lp_margin_bottom : 0));
                }
            } else {
                for (size_t i = 0; i < kids.size(); i++) {
                    auto* cn = views->find_node(kids[i]);
                    int m = cn ? cn->lp_margin_top + cn->lp_margin_bottom : 0;
                    content_h += child_sizes[i].second + m;
                    content_w = std::max(content_w, child_sizes[i].first +
                                    (cn ? cn->lp_margin_left + cn->lp_margin_right : 0));
                }
            }
        }
        } // !rl_edges_aggregated (RL content came from resolved edges)

        // 2) resolve own lp against the incoming spec (resolveSizeAndState).
        // G04 §8 FIX (caught by the law battery): the spec size INCLUDES the
        // view's own padding (AOSP View.measure → setMeasuredDimension
        // resolves the TOTAL size against the spec; LinearLayout adds
        // mPadding* into the content BEFORE resolve). Resolving the padding-
        // exclusive content and then re-adding padding double-counted it for
        // EXACTLY/AT_MOST specs (a 1080px EXACTLY container with 100px
        // padding measured 1180px and laid children out 100px too wide).
        int lpw = n->lp_width  == INT_MIN ? -2 : n->lp_width;
        int lph = n->lp_height == INT_MIN ? -2 : n->lp_height;
        int total_content_w = content_w + hpad;
        int total_content_h = content_h + vpad;
        // MASTER-2 FIX-MEASURE-003 (AOSP resolveSizeAndState law): an
        // EXACTLY spec is the PARENT'S COMMAND and ALWAYS wins — the view's
        // own lp never enters its own resolve (LinearLayout's weight re-
        // measure constructs the spec directly via
        // makeMeasureSpec(share, EXACTLY), so a 0dp+weight child resolves
        // to its WEIGHT SHARE, not back to lp=0). The previous
        // `lph >= 0 ? lph : …` shortcut re-applied the XML 0dp on top of
        // the share: headingcalculator's weight=1000 button rows measured
        // EXACTLY(480) then collapsed to 0 (SPEC-OUT evidence: content=
        // 296x123 -> 1080x0 under EXACTLY(480)). The lp shortcut is kept
        // ONLY for non-EXACTLY specs (conservative: fixed-lp children
        // measured through paths whose spec does not encode the lp).
        // R-NEW-438: a 0dp+weight child measured under the AOSP AT_MOST
        // wrap branch resolves to its MEASURED content size (the XML 0dp
        // was temporarily WRAP_CONTENT for the measure — restore happens
        // in the weight pass, not in the resolve).
        const bool wrap_weight = n->measure_weight_wrap;
        n->measure_weight_wrap = false;
        int final_w = (lpw >= 0 && sw.mode != M_EXACTLY && !wrap_weight)
                          ? lpw : resolve_final(total_content_w, sw);
        int final_h = (lph >= 0 && sh.mode != M_EXACTLY && !wrap_weight)
                          ? lph : resolve_final(total_content_h, sh);
        // EXACTLY spec wins for match_parent too (already EXACTLY from
        // child_spec); explicit lp never shrinks below the spec EXACTLY size
        // when larger (AOSP chooses the child's explicit size).
        // ── M35 (#573): THE DEGENERATE-COLLAPSE REJECTION LAW for the native
        // measure resolve ── a native fallback must never COLLAPSE a view to
        // a degenerate size (≤2×2) when a valid non-degenerate DEX-measured
        // contract exists. THE DEFECT (dooz v23, probe
        // run/m35/probe_1547, GEO-WRITE evidence): the wall-budget halt
        // froze the parent's DEX onMeasure at entry; the F-NEW-496 NATIVE
        // (T7) takeover re-measured the subtree through here — the
        // ComposeView (wrap_content, its only Android child = the 1x1
        // placeholder View) resolved natively to 1x1 and CLOBBERED the
        // healthy DEX answer (dex=(1080x1920), dexv=1 stayed live in the
        // same store) → LocalWindowInfo.containerSize=(1,1) → boxSize
        // NEGATIVE → the LazyVerticalGrid materialized ZERO cells → the
        // Game screen rendered chrome-only (the #573 board band). The same
        // poison-signature family as S27-W4 (degenerate DEX onLayout write
        // rejected over a canonical frame) and the R-NEW-438 degenerate
        // guards — an incomplete-emulation resolve never collapses a
        // healthy measured contract. SCOPE (the cpustats A/B,
        // run/m35/pristine_ab): the BROAD one-store form (any valid DEX
        // answer overrides the native resolve) regressed cpustats — its
        // nav button (Ll/x;, node 695) has an early 90x147 DEX answer
        // that the native image-intrinsic re-measure legitimately refines
        // to 236x147 (pin d200915c, matched M33+M34 machines); only the
        // DEGENERATE side is rejected, healthy native refinements pass.
        if (n->dex_measure_valid && n->dex_measured_w > 2 &&
            n->dex_measured_h > 2 && final_w <= 2 && final_h <= 2) {
            final_w = n->dex_measured_w;
            final_h = n->dex_measured_h;
        }
        n->measured_width = final_w;
        n->measured_height = final_h;
        ::miniandroid::framework::m35_geo_trace(n, "inf-final");
        // G12 diagnostic (opt-in): measure result — level 3.
        if (getenv("U007_LAYOUT_DEBUG") &&
            std::string(getenv("U007_LAYOUT_DEBUG") ? getenv("U007_LAYOUT_DEBUG") : "") == "3") {
            fprintf(stderr, "[U007-SPEC-OUT] view %u %s content=%dx%d -> %dx%d\n",
                    vid, n->class_desc.c_str(), content_w, content_h,
                    final_w, final_h);
        }
        return {n->measured_width, n->measured_height};
}

// ── LAYOUT-PIPE-001 (#606 D-wave): AOSP GridLayout cell resolution ──────
// (GridLayout.java validateLayoutParams, honest subset):
//  • explicit layout_row/layout_column are FIXED cells (spans marked used);
//  • auto children scan row-major from the cursor for the first FREE run
//    that fits (AOSP fits(maxSizes, major, minor, minor+minorSpan));
//  • wrap law: `if (minor + minorSpan <= count) minor++ else {minor=0;
//    major++}` — wrap at the COUNT, never at the screen width;
//  • count = max(definedCount, maxIndex+span) (Axis.getCount law) — so an
//    unconfigured GridLayout is a ONE-column grid (the classic default);
//  • resolved cells are written back to grid_row/grid_col (setCellGroup).
void LayoutInflater::gl_resolve_cells(framework::ViewShadow* views,
                                      framework::ViewShadow::ViewNode* n,
                                      const std::vector<uint32_t>& kids,
                                      int& cols, int& rows) {
    int defined_cols = n->gl_col_count >= 0 ? n->gl_col_count : -1;
    int max_idx = 1;
    for (uint32_t cid : kids) {
        auto* cn = views->find_node(cid);
        if (!cn || cn->visibility == 8) continue;
        if (cn->grid_col >= 0)
            max_idx = std::max(max_idx,
                               cn->grid_col + std::max(1, cn->grid_col_span));
        else if (defined_cols < 0 && cn->grid_col_span > 1)
            max_idx = std::max(max_idx, cn->grid_col_span);
    }
    cols = defined_cols >= 0 ? std::max(defined_cols, max_idx)
                             : std::max(1, max_idx);
    std::set<std::pair<int, int>> used;
    int cur_r = 0, cur_c = 0, max_row = 0;
    for (uint32_t cid : kids) {
        auto* cn = views->find_node(cid);
        if (!cn || cn->visibility == 8) continue;
        const int rs = std::max(1, cn->grid_row_span);
        const int cs = std::max(1, cn->grid_col_span);
        if (cn->grid_row >= 0 && cn->grid_col >= 0) {
            for (int r = 0; r < rs; ++r)
                for (int c = 0; c < cs; ++c)
                    used.insert({cn->grid_row + r, cn->grid_col + c});
            max_row = std::max(max_row, cn->grid_row + rs - 1);
            continue;
        }
        if (cn->grid_row >= 0) cur_r = cn->grid_row;  // row pinned, col auto
        if (cn->grid_col >= 0) cur_c = cn->grid_col;  // col pinned
        int r = cur_r, c = cur_c;
        for (;;) {
            if (c + cs > cols) { c = 0; ++r; }   // the wrap-at-count law
            bool ok = true;
            for (int rr = r; rr < r + rs && ok; ++rr)
                for (int cc = c; cc < c + cs && ok; ++cc)
                    if (used.count({rr, cc})) ok = false;
            if (ok) break;
            ++c;                                  // fits() scan advance
        }
        cn->grid_row = r;
        cn->grid_col = c;                         // setCellGroup write-back
        for (int rr = 0; rr < rs; ++rr)
            for (int cc = 0; cc < cs; ++cc)
                used.insert({r + rr, c + cc});
        max_row = std::max(max_row, r + rs - 1);
        cur_r = r;
        cur_c = c + cs;                           // minor += minorSpan
    }
    int defined_rows = n->gl_row_count >= 0 ? n->gl_row_count : -1;
    rows = std::max(defined_rows, max_row + 1);
}

void LayoutInflater::measure_layout(framework::ViewShadow* views, uint32_t root_id) {
    if (std::getenv("MINIANDROID_PROBE"))
        fprintf(stderr, "[ROOT064-ENTRY] measure_layout root=%u\n", root_id);
    // R-NEW-440: the measure law is a MEMBER function now (the engine's
    // DEX measure bridge delegates container subtrees to the SAME law via
    // measure_view_spec). Type aliases keep the law body verbatim; the
    // M3 §7 memo is a member (shared with measure_view_spec) and is reset
    // at the start of every top-level pass (R-NEW-302: tree mutations
    // between passes invalidate remembered results).
    using Spec = MeasureSpec2;
    const MeasureMode M_UNSPEC = MS_UNSPEC, M_EXACTLY = MS_EXACTLY,
                      M_AT_MOST = MS_AT_MOST;
    auto& m3_measure_memo = m3_measure_memo_;
    m3_measure_memo_.clear();

    // ── LAYOUT-PIPE-001 (#606 D-wave): layoutDirection resolution walk ──
    // AOSP View.resolveLayoutDirection: an INHERIT view takes its parent's
    // RESOLVED direction; an explicit ltr/rtl wins; locale falls back to
    // LTR on this runtime (no locale service — honest, documented). The
    // ROOT that inherits is LTR: the Jellybean-MR1 compat law — apps that
    // do not declare android:supportsRtl stay LTR (the engine has no
    // per-app manifest rtl flag, so the compat default IS the law).
    {
        std::function<void(uint32_t, int)> rdir =
            [&](uint32_t vid, int parent_dir) {
            auto* n = views->find_node(vid);
            if (!n) return;
            n->layout_dir_resolved =
                n->layout_dir == 1 ? 1
                : (n->layout_dir == 0 || n->layout_dir == 3) ? 0
                : parent_dir;  // inherit (2) / unset
            for (uint32_t cid : n->children)
                rdir(cid, n->layout_dir_resolved);
        };
        rdir(root_id, 0);
    }
    // =======================================================================
    // MEASURE PASS — AOSP MeasureSpec semantics (FIX-2, generic; no app
    // special-casing). Replaces the fixed 0.62f char-width text estimate:
    // leaf text desired size now comes from the REAL shaping pipeline
    // (FriBidi/HarfBuzz/FreeType via fonts::layout_text), and parent/child
    // size negotiation follows ViewGroup.getChildMeasureSpec:
    //
    //   child dim >= 0        -> EXACTLY child
    //   MATCH_PARENT (-1)     -> EXACTLY(parent) | AT_MOST(parent) | UNSPEC
    //   WRAP_CONTENT (-2)     -> AT_MOST(parent)  | UNSPEC
    //
    // Every node records the full geometry evidence (class, lp, measured,
    // bounds, text metrics) for the proof artifacts.
    // =======================================================================
    // -----------------------------------------------------------------------
    // measure(vid, spec_w, spec_h) -> desired (w, h) including own padding.
    // Children are measured FIRST (bottom-up) exactly like AOSP.
    // (R-NEW-440: the law lives in the member measure_node_raw; the M3 §7
    //  memo struct/map moved to the header — shared with measure_view_spec.)
    // -----------------------------------------------------------------------

    // Root fills the screen (EXACTLY), per AOSP window measure.
    // Root spec: the window hands the content root EXACTLY(screen); the
    // root's OWN lp then shapes its spec per ViewGroup.getChildMeasureSpec
    // (explicit px → EXACTLY(lp); match_parent → EXACTLY(screen);
    // wrap_content → AT_MOST(screen)). MASTER-2 FIX-MEASURE-003 companion:
    // with resolve now spec-pure under EXACTLY, the root's explicit lp
    // must be encoded HERE (a 0-height root measures 0, not the window
    // size — g10 law test [13]).
    std::pair<int,int> root_size_first;
    {
        auto* rn = views->find_node(root_id);
        MeasureMode rwm = MS_EXACTLY, rhm = MS_EXACTLY;
        int rws = metrics_.screen_width, rhs = metrics_.screen_height;
        if (rn) {
            // R-NEW-302 FIX (AOSP ViewRootImpl window law): the window ALWAYS
            // hands the content root MATCH_PARENT params
            // (ViewRootImpl.setView → root.setLayoutParams(new
            //  ViewGroup.LayoutParams(MATCH_PARENT, MATCH_PARENT))). A
            // programmatic root created with no LayoutParams carries the
            // runtime's UNSET sentinel (INT_MIN); AOSP fills that with
            // MATCH_PARENT — NOT wrap_content. The old mapping (INT_MIN →
            // -2 wrap) made every programmatic root shrink-wrap to its
            // content (demo stage rendered 600x1432 inside a 1080x1920
            // window). Unset now means MATCH_PARENT for the ROOT ONLY
            // (children keep the wrap fallback in child_spec).
            const int lpw = rn->lp_width  == INT_MIN ? -1 : rn->lp_width;
            const int lph = rn->lp_height == INT_MIN ? -1 : rn->lp_height;
            if (lpw >= 0) rws = lpw;
            else if (lpw == -2) rwm = MS_AT_MOST;
            if (lph >= 0) rhs = lph;
            else if (lph == -2) rhm = MS_AT_MOST;
        }
        root_size_first = measure_node(views, root_id, {rws, rwm}, {rhs, rhm}, 0);
    }
    (void)root_size_first;

    // Full per-view geometry evidence (task §3 log format). Gated by env to
    // keep normal runs quiet; U007_LAYOUT_DEBUG=2 also dumps every node.
    if (getenv("U007_LAYOUT_DEBUG")) {
        fprintf(stderr, "[U007-LAYOUT] root measured %dx%d\n",
                root_size_first.first, root_size_first.second);
        std::function<void(uint32_t, int)> dump = [&](uint32_t vid, int depth) {
            auto* n = views->find_node(vid);
            if (!n) return;
            fprintf(stderr,
                "[U007-LAYOUT] %*sview %u %s id_name=%s lp=%d/%d m=%d,%d,%d,%d weight=%d "
                "orient=%d measured=%dx%d at=(%d,%d) vis=%d clickable=%d "
                "text_size=%.1f lines=%d below='%s' above='%s' "
                "right_of='%s' left_of='%s' cgrav=0x%x "
                "clL='%s'%d clT='%s'%d edges=%d cached=(l%d r%d t%d b%d) "
                "text='%s'\n",
                depth * 2, "", vid, n->class_desc.c_str(),
                n->android_id_name.c_str(), n->lp_width, n->lp_height,
                n->lp_margin_left, n->lp_margin_top,
                n->lp_margin_right, n->lp_margin_bottom,
                n->layout_weight, n->orientation, n->measured_width,
                n->measured_height,
                n->measured_left, n->measured_top, n->visibility,
                (int)(n->clickable || !n->onClick_handler.empty()),
                n->text_size_px, n->num_lines,
                n->rel_below_name.c_str(), n->rel_above_name.c_str(),
                n->rel_right_of_name.c_str(), n->rel_left_of_name.c_str(),
                n->child_gravity,
                n->cl_left_to.c_str(), n->cl_left_edge,
                n->cl_top_to.c_str(), n->cl_top_edge,
                (int)n->rl_edges_valid, n->rl_cached_left, n->rl_cached_right,
                n->rl_cached_top, n->rl_cached_bottom,
                n->text.substr(0, 40).c_str());
            for (uint32_t cid : n->children) dump(cid, depth + 1);
        };
        dump(root_id, 1);
    }


    // ---- layout (top-down): assign geometry ----
    struct Task { uint32_t id; int left, top, width, height; };
    std::vector<Task> stack;
    stack.push_back({root_id, 0, 0, root_size_first.first, root_size_first.second});
    while (!stack.empty()) {
        Task t = stack.back(); stack.pop_back();
        auto* n = views->find_node(t.id);
        if (!n) continue;
        n->measured_left = t.left; n->measured_top = t.top;
        ::miniandroid::framework::m35_geo_trace_rect(n, "inf-taskwalk", t.left, t.top, t.left + t.width, t.top + t.height);
        n->measured_width = t.width; n->measured_height = t.height;
        n->measured_right = t.left + t.width;
        n->measured_bottom = t.top + t.height;
        n->x = t.left; n->y = t.top;
        // F-NEW-762 (O1 closure): inflater Task walk — ABSOLUTE window
        // frame; clears the DEX verbatim convention flag.
        n->dex_layout_frame = false;
        // TRAIN-58 (S144) shrink-event diag: this walk writing a degenerate
        // Task box OVER a materialized larger frame is the dooz compose
        // surface kill (1080x1920 -> 1x1 every frame). Render-neutral,
        // stderr-only, env-gated.
        static const bool t58_sdiag =
            std::getenv("MINIANDROID_LAYOUT_DIAG") != nullptr;
        if (t58_sdiag && n->width > 1 && n->height > 1 &&
            t.width <= 1 && t.height <= 1) {
            static thread_local uint64_t t58_s = 0;
            if (t58_s < 24) {
                t58_s++;
                fprintf(stderr,
                        "[T58-SHRINK] view=%u %s had %dx%d -> Task %dx%d "
                        "(lp=%d/%d measured_pre=%dx%d dex=%dx%d valid=%d)\n",
                        t.id, n->class_desc.c_str(), n->width, n->height,
                        t.width, t.height, n->lp_width, n->lp_height,
                        n->measured_width, n->measured_height,
                        n->dex_measured_w, n->dex_measured_h,
                        (int)n->dex_measure_valid);
            }
        }
        n->width = t.width; n->height = t.height;
        n->laid_out = true;
        if (n->visibility == 8 /*GONE*/) continue;

        int cl = t.left + n->padding_left;
        int ct = t.top + n->padding_top;
        int cw = std::max(0, t.width - n->padding_left - n->padding_right);
        int ch = std::max(0, t.height - n->padding_top - n->padding_bottom);

        bool is_ll = is_a(n->class_desc, "Landroid/widget/LinearLayout;");
        bool is_fl = is_a(n->class_desc, "Landroid/widget/FrameLayout;");
        bool is_rl = is_a(n->class_desc, "Landroid/widget/RelativeLayout;");
        // F-148: CL layout branch (descriptor match, same law as measure).
        bool is_cl = n->class_desc.find("ConstraintLayout") != std::string::npos;
        bool is_scroll = n->class_desc.find("ScrollView") != std::string::npos &&
                         n->class_desc.find("Horizontal") == std::string::npos;
        // F-NEW-305 (CONT-44): appcompat ActionBarOverlayLayout — the inset
        // dispatch host (see the layout branch below for the law).
        bool is_abol = n->class_desc.find("ActionBarOverlayLayout") !=
                       std::string::npos;
        bool horizontal = n->orientation != 1;   // FIX-G10-001: unset (-1) = HORIZONTAL
        // G12 FIX-G12-001: TableLayout stacks rows VERTICALLY (see measure).
        if (is_ll && is_a(n->class_desc, "Landroid/widget/TableLayout;"))
            horizontal = false;

        // gather visible children + margins
        std::vector<uint32_t> kids;
        for (uint32_t cid : n->children) {
            auto* cn = views->find_node(cid);
            if (cn && cn->visibility != 8) kids.push_back(cid);
        }

        // ── LAYOUT-GEOMETRY-002 (#713): the TableLayout three-pass COLUMN
        // law (the canonical production site — AOSP TableLayout.java
        // Passes 1-3 + TableRow.java:95-99/191-249). The row STACK law is
        // the G12 vertical arm; the COLUMN law is what was missing: ragged
        // columns (col 1 at x=33 vs x=242 across rows), the 94px span
        // fragment, no stretch/shrink/collapse, no layout_span.
        //   Pass 1 findLargestCells (:497-556): column width = the max
        //     preferred cell width across ALL rows; a span cell's preferred
        //     width joins EVERY spanned column, split evenly (remainder on
        //     the first); MATCH_PARENT cells contribute 0 (they resolve at
        //     the slice).
        //   Pass 2 shrinkAndStretchColumns/mutateColumnsWidth (:558-632):
        //     collapseColumns force a 0-width slice; stretchColumns split
        //     the leftover EQUALLY (remainder on the first listed column,
        //     "*" = all); shrinkColumns give the deficit back widest-first;
        //     NO spec → columns keep preferred widths, leftover stays on
        //     the RIGHT (AOSP left-packed default).
        //   Pass 3 cell-at-slice (TableRow.java:191-249): x = the slice
        //     start, width = the slice (match_parent) or the cell's own
        //     measured/spec width clamped into the slice (AOSP child-spec
        //     law — a fixed cell never inflates); span slice = the SUM of
        //     the spanned columns. Row height = the G12-measured content
        //     height; rows stack top-down, cells top-aligned (baseline
        //     alignment stays the recorded Phase-3 simplification).
        if (is_a(n->class_desc, "Landroid/widget/TableLayout;")) {
            struct TCell { framework::ViewShadow::ViewNode* v; int col; int span; };
            std::vector<std::vector<TCell>> rows;
            int total_cols = 0;
            for (uint32_t rid : kids) {
                auto* row = views->find_node(rid);
                if (!row) continue;
                std::vector<TCell> cells;
                if (!is_a(row->class_desc, "Landroid/widget/TableRow;")) {
                    // AOSP: non-TableRow children flow as a full-width row.
                    cells.push_back({row, 0, 1});
                } else {
                    int cur = 0;
                    std::vector<bool> occupied;
                    for (uint32_t cid : row->children) {
                        auto* c = views->find_node(cid);
                        if (!c || c->visibility == 8) continue;
                        int col = c->layout_column >= 0 ? c->layout_column : cur;
                        int span = std::max(1, c->layout_span);
                        if (col < cur) col = cur;  // never backwards
                        while ((int)occupied.size() < col + span)
                            occupied.push_back(false);
                        // overlap guard: skip slots a previous cell owns
                        while (occupied[col] && col + span <= (int)occupied.size()) {
                            ++col;
                            if (col + span > (int)occupied.size())
                                occupied.resize(col + span, false);
                        }
                        for (int k = col; k < col + span; ++k) occupied[k] = true;
                        cells.push_back({c, col, span});
                        cur = col + span;
                    }
                }
                rows.push_back(cells);
                for (auto& cell : cells)
                    total_cols = std::max(total_cols, cell.col + cell.span);
            }
            if (total_cols > 0) {
                auto in_set = [&](const std::vector<int>& v, int col) {
                    for (int k : v) if (k == col) return true;
                    return false;
                };
                std::vector<int> col_w((size_t)total_cols, 0);
                for (auto& cells : rows)
                    for (auto& cell : cells) {
                        auto* c = cell.v;
                        int pref = c->lp_width >= 0
                                       ? c->lp_width
                                       : c->measured_width;  // wrap → measured
                        if (c->lp_width == -1) pref = 0;      // MATCH_PARENT
                        pref += c->lp_margin_left + c->lp_margin_right;
                        int base = pref / cell.span, rem = pref % cell.span;
                        for (int k = 0; k < cell.span; ++k) {
                            int idx = cell.col + k;
                            if (idx >= total_cols) break;
                            int share = base + (k == 0 ? rem : 0);
                            col_w[(size_t)idx] =
                                std::max(col_w[(size_t)idx], share);
                        }
                    }
                // Pass 2: collapse → stretch/shrink.
                for (int col = 0; col < total_cols; ++col)
                    if (in_set(n->tl_collapse, col) || in_set(n->tl_collapse, -2))
                        col_w[(size_t)col] = 0;
                long long wsum = 0;
                for (int w : col_w) wsum += w;
                int leftover = cw - (int)wsum;
                bool stretch_any =
                    n->tl_stretch_all || !n->tl_stretch.empty();
                if (leftover > 0 && stretch_any) {
                    std::vector<int> st;
                    for (int col = 0; col < total_cols; ++col)
                        if (n->tl_stretch_all || in_set(n->tl_stretch, col))
                            st.push_back(col);
                    if (!st.empty()) {
                        int share = leftover / (int)st.size();
                        int rem = leftover % (int)st.size();
                        for (size_t i = 0; i < st.size(); ++i)
                            col_w[(size_t)st[i]] +=
                                share + (i == 0 ? rem : 0);
                    }
                } else if (leftover < 0 && !n->tl_shrink.empty()) {
                    int deficit = -leftover;
                    while (deficit > 0) {
                        int widest = -1;
                        for (int col = 0; col < total_cols; ++col)
                            if (in_set(n->tl_shrink, col) &&
                                col_w[(size_t)col] > 0 &&
                                (widest < 0 ||
                                 col_w[(size_t)col] > col_w[(size_t)widest]))
                                widest = col;
                        if (widest < 0) break;
                        col_w[(size_t)widest] =
                            std::max(0, col_w[(size_t)widest] - deficit);
                        deficit = 0;
                    }
                }
                std::vector<int> col_x((size_t)total_cols + 1, 0);
                for (int col = 0; col < total_cols; ++col)
                    col_x[(size_t)col + 1] =
                        col_x[(size_t)col] + col_w[(size_t)col];
                // Pass 3: rows inline, cell Tasks at their slices.
                int y_cur = ct;
                for (size_t ri = 0; ri < kids.size() && ri < rows.size(); ++ri) {
                    auto* row = views->find_node(kids[ri]);
                    if (!row) continue;
                    auto& cells = rows[ri];
                    int row_h = row->measured_height;
                    if (row_h <= 0 && !cells.empty())
                        for (auto& cell : cells)
                            row_h = std::max(row_h,
                                             cell.v->measured_height +
                                                 cell.v->lp_margin_top +
                                                 cell.v->lp_margin_bottom);
                    // row node geometry (the walk writes these at Task pop —
                    // the row Task is never pushed; cells carry the walk).
                    row->measured_left = cl; row->measured_top = y_cur;
                    ::miniandroid::framework::m35_geo_trace_rect(row, "inf-row", cl, y_cur, cl + cw, y_cur + row_h);
                    row->measured_width = cw;
                    row->measured_right = cl + cw;
                    row->measured_bottom = y_cur + row_h;
                    row->x = cl; row->y = y_cur;
                    row->width = cw; row->height = row_h;
                    row->laid_out = true;
                    // F-NEW-762 (O1 closure): engine-side row geometry —
                    // ABSOLUTE walk frame; clears the DEX verbatim flag.
                    row->dex_layout_frame = false;
                    bool non_table_row =
                        !is_a(row->class_desc, "Landroid/widget/TableRow;");
                    if (non_table_row) {
                        stack.push_back({kids[ri], cl, y_cur, cw, row_h});
                    } else {
                        for (auto& cell : cells) {
                            auto* c = cell.v;
                            int slice_w = 0;
                            for (int k = cell.col;
                                 k < cell.col + cell.span; ++k)
                                slice_w += col_w[(size_t)k];
                            int cml = c->lp_margin_left;
                            int cmr = c->lp_margin_right;
                            int w;
                            if (slice_w <= 0)
                                w = 0;   // collapsed/empty slice
                            else if (c->lp_width == -1)
                                w = slice_w - cml - cmr;  // fills the slice
                            else if (c->lp_width >= 0)
                                w = std::min(c->lp_width,
                                             slice_w - cml - cmr);
                            else
                                w = std::min(c->measured_width,
                                             slice_w - cml - cmr);
                            w = std::max(0, w);
                            stack.push_back({c->view_id,
                                             cl + col_x[(size_t)cell.col] + cml,
                                             y_cur + c->lp_margin_top, w,
                                             c->measured_height});
                        }
                    }
                    y_cur += row_h;
                }
                continue;   // the table law owns this subtree's placement
            }
        }

        if (is_ll && (horizontal || !is_scroll) && (horizontal || true)) {
            if (horizontal) {
                // ── G04 §9: AOSP LinearLayout weight law, EXACT port ────
                // (LinearLayout.java @android-14 L1385-1445 measureHorizontal;
                //  sequential share distribution with remainingWeightSum
                //  decrement — NOT one division by the total).
                //   remainingExcess = size − mTotalLength   (may be negative →
                //                             weighted children SHRINK)
                //   remainingWeightSum = weightSum > 0 ? weightSum : totalWeight
                //   per weighted child (in order):
                //     share = (int)(childWeight * remainingExcess / remainingWeightSum)
                //     remainingExcess −= share; remainingWeightSum −= childWeight
                //     main size = (lp == 0) ? share : measuredBase + share   [≥ 0]
                // The 0dp+weight child is measured FROM SCRATCH with EXACTLY
                // share; a nonzero-base child keeps its base and takes the
                // share on top (shrinkable). Every weighted child is
                // effectively re-measured with an EXACTLY spec (second pass).
                int total_length = 0;
                float weight_total = 0.0f;
                for (uint32_t cid : kids) {
                    auto* cn = views->find_node(cid);
                    int m = cn->lp_margin_left + cn->lp_margin_right;
                    if (cn->layout_weight > 0) {
                        weight_total += cn->layout_weight / 1000.0f;
                        if (cn->lp_width != 0)
                            total_length += (cn->lp_width >= 0 ? cn->lp_width
                                                        : cn->measured_width) + m;
                        else
                            total_length += m;   // 0dp+weight: measured from scratch
                    } else {
                        total_length += (cn->lp_width >= 0 ? cn->lp_width
                                                    : cn->measured_width) + m;
                    }
                }
                int remaining_excess = cw - total_length;   // shrinkable (§9 law)
                float remaining_weight_sum =
                    (n->weight_sum_valid && n->weight_sum > 0.0f)
                        ? n->weight_sum : weight_total;
                // sequential shares (exact AOSP rounding/decrement order)
                std::vector<int> final_w(kids.size());
                for (size_t i = 0; i < kids.size(); i++) {
                    auto* cn = views->find_node(kids[i]);
                    if (cn->layout_weight > 0 && weight_total > 0.0f) {
                        float wgt = cn->layout_weight / 1000.0f;
                        int share = 0;
                        if (remaining_weight_sum > 0.0f) {
                            share = (int)(wgt * (float)remaining_excess /
                                          remaining_weight_sum);
                            remaining_excess -= share;
                            remaining_weight_sum -= wgt;
                        }
                        int base = cn->lp_width == 0 ? 0
                                 : (cn->lp_width >= 0 ? cn->lp_width
                                                      : cn->measured_width);
                        final_w[i] = std::max(0, base + share);
                        // AOSP second pass (LinearLayout.java L1435): EXACTLY
                        // re-measure of the weighted subtree (see vertical).
                        int cross = std::max(0, ch - cn->lp_margin_top - cn->lp_margin_bottom);
                        Spec rsh = cn->lp_height >= 0 ? Spec{cn->lp_height, M_EXACTLY}
                                 : cn->lp_height == -1 ? Spec{cross, M_EXACTLY}
                                 : Spec{cross, M_AT_MOST};
                        measure_node(views, kids[i], {std::max(0, final_w[i]), M_EXACTLY}, rsh, 0);
                    } else if (cn->lp_width >= 0) {
                        final_w[i] = cn->lp_width;
                    } else {
                        final_w[i] = cn->measured_width;
                    }
                }
                // FIND-GRAVITY-VERTICAL FIX (AOSP LinearLayout@1cdfff55
                // layoutHorizontal): the container's main-axis gravity
                // (mGravity & HORIZONTAL_GRAVITY_MASK) positions the WHOLE
                // CHILD BLOCK when leftover width exists — LEFT (default),
                // CENTER_HORIZONTAL → half the leftover left of the block,
                // RIGHT → all of it. Child layout_gravity still governs only
                // the cross axis (below), identical to AOSP.
                int content_w = 0;
                for (size_t i = 0; i < kids.size(); i++) {
                    auto* cn = views->find_node(kids[i]);
                    content_w += final_w[i] + cn->lp_margin_left + cn->lp_margin_right;
                }
                int hg_main = n->gravity_set ? n->container_gravity : -1;
                int block_x = cl;
                if (hg_main >= 0 && content_w < cw) {
                    // Axis-field equality law: mask the axis field FIRST
                    // (HORIZONTAL = 0x7) then compare — a bare `& 0x5` test
                    // misfires on CENTER (0x11 & 0x5 = 0x1 ≠ 0).
                    int hf = hg_main & 0x7;
                    if (hf == 0x5)           block_x = cl + (cw - content_w);   // RIGHT
                    else if (hf == 0x1)      block_x = cl + (cw - content_w) / 2; // CENTER_HORIZONTAL
                }
                int x = block_x;
                for (size_t i = 0; i < kids.size(); i++) {
                    uint32_t cid = kids[i];
                    auto* cn = views->find_node(cid);
                    x += cn->lp_margin_left;
                    int w = final_w[i];
                    // G04 §8 FIX: cross axis uses the measured height (same
                    // View.layout law as the vertical fix above).
                    int h = cn->lp_height >= 0 ? cn->lp_height : cn->measured_height;
                    int y = ct;
                    // EXT-AOSP-001: same container-gravity fallback for the
                    // horizontal row's cross axis (LinearLayout.java L1777-1778).
                    int vg = cn->child_gravity >= 0 ? cn->child_gravity
                           : (n->gravity_set ? n->container_gravity : -1);
                    // Cross-axis vertical law (EXT-AOSP-001), masked-field
                    // equality: BOTTOM (0x50 field) → bottom; otherwise
                    // center (covers CENTER 0x10 and the no-bit default).
                    // Pre-fix a bare `& 0x50` test misfired on CENTER 0x11.
                    // FIND-G06AUDIT-004: the margin law holds on this axis
                    // too (layoutHorizontal placeChild: topMargin added on
                    // TOP/center, rightMargin subtracted on BOTTOM).
                    int cmt = cn->lp_margin_top, cmb = cn->lp_margin_bottom;
                    if (vg >= 0) {
                        int vf = vg & 0x70;
                        // ────────────────────────────────────────────────
                        // S67 FOUNDATION (C3, f18_lltop fixture): AOSP
                        // LinearLayout.layoutHorizontal cross-axis switch
                        // (LinearLayout.java @android-14 L1445-1470):
                        //   TOP (0x30)    → childTop = parentTop + topMargin
                        //   CENTER (0x10) → parentTop + (pH-ch)/2 + margins
                        //   BOTTOM (0x50) → parentBottom - ch - bottomMargin
                        // Previously TOP fell through the two-way test into
                        // the CENTER branch — an explicit
                        // layout_gravity="top" child was vertically CENTERED
                        // (f18_lltop pixel evidence: child at y=760 in a
                        // 1920px container; AOSP law y=0).
                        // ────────────────────────────────────────────────
                        if (vf == 0x50)      y = ct + ch - h - cmb;
                        else if (vf == 0x10) y = ct + (ch - h) / 2 + cmt - cmb;
                        else                 y = ct + cmt;  // TOP + default
                    } else {
                        y = ct + cmt;
                    }
                    if (w > cw) w = cw;
                    // G04 §9: the weight distribution IS the EXACTLY
                    // re-measure — record the final main size on the node so
                    // evidence/dumps see post-weight measured dims.
                    cn->measured_width = w;
                    ::miniandroid::framework::m35_geo_trace(cn, "inf-weight");
                    // LAYOUT-PIPE-001 (#606 D-wave): AOSP LinearLayout
                    // layoutHorizontal RTL law — the whole row mirrors:
                    // every child sits at the mirrored distance from the
                    // LEFT content edge (LinearLayout.java isLayoutRtl
                    // branch: childLeft = parentRight - childWidth - ...).
                    // Main-axis container gravity flips with the mirror.
                    if (n->layout_dir_resolved == 1) {
                        const int mx = cl + cw - (x - cl) - w;
                        stack.push_back({cid, mx, y, w, h});
                    } else {
                        stack.push_back({cid, x, y, w, h});
                    }
                    x += w + cn->lp_margin_right;
                }
            } else {
                // ── G04 §9: AOSP LinearLayout weight law, EXACT port ────
                // (LinearLayout.java @android-14 L985-1045 measureVertical.)
                // Sequential share distribution with remainingWeightSum
                // decrement; 0dp+weight measured from scratch with EXACTLY
                // share; nonzero-base child keeps base and takes the share on
                // top (shrinkable when remainingExcess < 0). weightSum caps
                // the sum when > 0.
                int total_length = 0;
                float weight_total = 0.0f;
                for (uint32_t cid : kids) {
                    auto* cn = views->find_node(cid);
                    int m = cn->lp_margin_top + cn->lp_margin_bottom;
                    if (cn->layout_weight > 0) {
                        weight_total += cn->layout_weight / 1000.0f;
                        if (cn->lp_height != 0)
                            total_length += (cn->lp_height >= 0 ? cn->lp_height
                                                          : cn->measured_height) + m;
                        else
                            total_length += m;   // 0dp+weight: measured from scratch
                    } else {
                        total_length += (cn->lp_height >= 0 ? cn->lp_height
                                                      : cn->measured_height) + m;
                    }
                }
                int remaining_excess = ch - total_length;   // shrinkable (§9 law)
                float remaining_weight_sum =
                    (n->weight_sum_valid && n->weight_sum > 0.0f)
                        ? n->weight_sum : weight_total;
                std::vector<int> final_h(kids.size());
                for (size_t i = 0; i < kids.size(); i++) {
                    auto* cn = views->find_node(kids[i]);
                    if (cn->layout_weight > 0 && weight_total > 0.0f) {
                        float wgt = cn->layout_weight / 1000.0f;
                        int share = 0;
                        if (remaining_weight_sum > 0.0f) {
                            share = (int)(wgt * (float)remaining_excess /
                                          remaining_weight_sum);
                            remaining_excess -= share;
                            remaining_weight_sum -= wgt;
                        }
                        int base = cn->lp_height == 0 ? 0
                                 : (cn->lp_height >= 0 ? cn->lp_height
                                                       : cn->measured_height);
                        final_h[i] = std::max(0, base + share);
                        // AOSP second pass (LinearLayout.java L1031): the
                        // weighted child (and its whole subtree) is RE-
                        // MEASURED with an EXACTLY share on the main axis —
                        // first-pass specs were resolved against the
                        // pre-weight container size and are stale.
                        int cross = std::max(0, cw - cn->lp_margin_left - cn->lp_margin_right);
                        Spec rsw = cn->lp_width >= 0 ? Spec{cn->lp_width, M_EXACTLY}
                                 : cn->lp_width == -1 ? Spec{cross, M_EXACTLY}
                                 : Spec{cross, M_AT_MOST};
                        measure_node(views, kids[i], rsw, {std::max(0, final_h[i]), M_EXACTLY}, 0);
                    } else if (cn->lp_height >= 0) {
                        final_h[i] = cn->lp_height;
                    } else {
                        final_h[i] = cn->measured_height;
                    }
                }
                // FIND-GRAVITY-VERTICAL FIX (AOSP LinearLayout@1cdfff55
                // layoutVertical): the container's main-axis gravity
                // (mGravity & VERTICAL_GRAVITY_MASK) positions the whole
                // CHILD BLOCK when leftover height exists — TOP (default),
                // CENTER_VERTICAL → half the leftover above the block,
                // BOTTOM → all of it. Child layout_gravity still governs only
                // the cross axis (below), identical to AOSP.
                int content_h = 0;
                for (size_t i = 0; i < kids.size(); i++) {
                    auto* cn = views->find_node(kids[i]);
                    content_h += final_h[i] + cn->lp_margin_top + cn->lp_margin_bottom;
                }
                int vg_main = n->gravity_set ? n->container_gravity : -1;
                int block_y = ct;
                if (vg_main >= 0 && content_h < ch) {
                    // Axis-field equality law: mask the axis field FIRST
                    // (VERTICAL = 0x70) then compare — a bare `& 0x50` test
                    // misfires on CENTER (0x11 & 0x50 = 0x10 ≠ 0), which
                    // pushed the block to the BOTTOM in the first attempt.
                    int vf = vg_main & 0x70;
                    if (vf == 0x50)          block_y = ct + (ch - content_h);      // BOTTOM
                    else if (vf == 0x10)     block_y = ct + (ch - content_h) / 2;  // CENTER_VERTICAL
                }
                int y = block_y;
                for (size_t i = 0; i < kids.size(); i++) {
                    uint32_t cid = kids[i];
                    auto* cn = views->find_node(cid);
                    y += cn->lp_margin_top;
                    int h = final_h[i];
                    // G04 §8 FIX: layout consumes the MEASURED cross size
                    // (View.layout law). The old recomputation
                    // `lp == -1 ? cw : measured` ignored the margins the
                    // measure pass had already subtracted, inflating
                    // match_parent children back to the full content width.
                    int w = cn->lp_width >= 0 ? cn->lp_width : cn->measured_width;
                    int x = cl;
                    // EXT-AOSP-001 (LinearLayout.java@1cdfff55 L1284/L1466):
                    // `lp.gravity < 0 ? mGravity : lp.gravity` — a child with
                    // no explicit layout_gravity inherits the container's
                    // gravity (set via XML android:gravity or the programmatic
                    // setGravity intercept). child_gravity == -1 encodes
                    // "unset" identically to AOSP's -1 sentinel.
                    int vg = cn->child_gravity >= 0 ? cn->child_gravity
                           : (n->gravity_set ? n->container_gravity : -1);
                    // FIND-G06AUDIT-004 (LinearLayout.layoutVertical
                    // placeChild law): every branch adds the child's own
                    // horizontal margins — LEFT (default) childLeft =
                    // paddingLeft + lp.leftMargin; CENTER adds
                    // leftMargin − rightMargin; RIGHT subtracts rightMargin.
                    int cml = cn->lp_margin_left, cmr = cn->lp_margin_right;
                    // LAYOUT-PIPE-001 (#606 D-wave): the engine's OWN
                    // axis-field equality law (mask 0x7 FIRST, then
                    // compare — the same law the horizontal row and the
                    // FrameLayout branches apply). The old bit-test
                    // `vg & 0x1` fired for LEFT(0x3) and RIGHT(0x5) too —
                    // both fell into the CENTER branch. Plus the
                    // relative-flag RTL flip (Gravity.getAbsoluteGravity):
                    // START/END mirror under a resolved RTL column.
                    int vg_eff = vg;
                    if ((vg_eff & 0x00800000) &&
                        n->layout_dir_resolved == 1) {
                        const int hf0 = vg_eff & 0x7;
                        if (hf0 == 0x3)      vg_eff = (vg_eff & ~0x7) | 0x5;
                        else if (hf0 == 0x5) vg_eff = (vg_eff & ~0x7) | 0x3;
                    }
                    const int hf_v = vg_eff & 0x7;
                    if (vg >= 0 && hf_v == 0x1)
                        x = cl + (cw - w) / 2 + cml - cmr;
                    else if (vg >= 0 && hf_v == 0x5)
                        x = cl + cw - w - cmr;
                    else x = cl + cml;
                    if (w > cw) w = cw;
                    // G04 §9: the weight distribution IS the EXACTLY
                    // re-measure — record the final main size on the node so
                    // evidence/dumps see post-weight measured dims.
                                        cn->measured_height = h;
                    // MASTER-2 §22 diagnostic (U007_LAYOUT_DEBUG=4): vertical
                    // stacking contract per child.
                    if (getenv("U007_LAYOUT_DEBUG") &&
                        std::string(getenv("U007_LAYOUT_DEBUG")) == "4") {
                        fprintf(stderr,
                                "[VSTACK] parent=%u %s kid=%u %s y=%d h=%d "
                                "lp=%d/%d measured=%dx%d kids=%zu\n",
                                t.id, n->class_desc.c_str(), cid,
                                cn->class_desc.c_str(), y, h, cn->lp_width,
                                cn->lp_height, cn->measured_width,
                                cn->measured_height, kids.size());
                    }
                    stack.push_back({cid, x, y, w, h});
                    y += h + cn->lp_margin_bottom;
                }
            }
        } else if (is_cl) {
            // F-148 (S72-W4): ConstraintLayout.onLayout — pure replay of
            // the edges the measure-phase solver resolved (same AOSP replay
            // contract as RelativeLayout above; every visible CL child got
            // rl_cached_* + rl_edges_valid there). A child without cached
            // edges (programmatic addView) keeps the AOSP (0,0)+margins
            // default.
            for (uint32_t cid : kids) {
                auto* cn = views->find_node(cid);
                if (!cn) continue;
                const int bx = cn->rl_edges_valid
                                   ? cl + cn->rl_cached_left - n->padding_left
                                   : cl + cn->lp_margin_left;
                const int by = cn->rl_edges_valid
                                   ? ct + cn->rl_cached_top - n->padding_top
                                   : ct + cn->lp_margin_top;
                const int bw = cn->rl_edges_valid
                                   ? std::max(0, cn->rl_cached_right - cn->rl_cached_left)
                                   : cn->measured_width;
                const int bh = cn->rl_edges_valid
                                   ? std::max(0, cn->rl_cached_bottom - cn->rl_cached_top)
                                   : cn->measured_height;
                if (getenv("U007_LAYOUT_DEBUG"))
                    fprintf(stderr,
                            "[U007-CLL] parent=%u child=%u box=(%d,%d %dx%d) "
                            "edges=%d cached=(l%d r%d t%d b%d)\n",
                            t.id, cid, bx, by, bw, bh,
                            (int)cn->rl_edges_valid, cn->rl_cached_left,
                            cn->rl_cached_right, cn->rl_cached_top,
                            cn->rl_cached_bottom);
                stack.push_back({cid, bx, by, bw, bh});
            }
        } else if (is_fl || is_rl || is_scroll) {
            if (is_rl) {
                static const bool rl_trace =
                    std::getenv("MINIANDROID_RL_TRACE") != nullptr;
                // FIX-2c: RelativeLayout with REAL dependency rules (AOSP
                // applyVerticalSizeRules/applyHorizontalSizeRules, simplified
                // to the common subset). Fixed-point over children: a child
                // positioned relative to a sibling resolves once that
                // sibling's geometry is known.
                auto name_to_id = [&](const std::string& nm) -> uint32_t {
                    if (nm.empty()) return 0;
                    for (uint32_t cid : kids) {
                        auto* cn = views->find_node(cid);
                        if (cn && cn->android_id_name == nm) return cid;
                    }
                    return 0;
                };
                // F-NEW-340: a box resolved from the measure-time edge
                // replay (rl_edges_valid) is FINAL — the AOSP onLayout
                // replay law (RelativeLayout.onLayout reuses the edges
                // cached by applyVerticalSizeRules/
                // applyHorizontalSizeRules at measure; it never re-derives
                // positions from the rule set). The fixed-point loop below
                // must therefore skip replay boxes, or its simplified
                // else-if chain overwrites them (BMI v402 weightSpinner:
                // replay box y=231 (alignTop=weightNum) was clobbered by
                // the chain's above-law answer y=315 — the 84px top-margin
                // anchor-gap law missing from the chain made the spinner
                // row staggered against its EditText).
                struct Box { int x, y, w, h; bool done; bool replay; };
                std::map<uint32_t, Box> boxes;
                for (uint32_t cid : kids) {
                    auto* cn = views->find_node(cid);
                    // MASTER-2 FIX-MEASURE-002e (AOSP onLayout replay law):
                    // RelativeLayout.onLayout replays the edges cached at
                    // MEASURE time — it never recomputes from measured
                    // sizes. Prefer the cached edges when the measure pass
                    // resolved them; the legacy fixed-point below stays as
                    // fallback for children without cached edges
                    // (programmatic addView paths).
                    if (cn && cn->rl_edges_valid) {
                        const int bx = cl + cn->rl_cached_left - n->padding_left;
                        const int by = ct + cn->rl_cached_top - n->padding_top;
                        const int bw = std::max(0, cn->rl_cached_right - cn->rl_cached_left);
                        const int bh = std::max(0, cn->rl_cached_bottom - cn->rl_cached_top);
                        if (rl_trace) {
                            fprintf(stderr,
                                    "[RL-TRACE-L] child=%u %s FAST-PATH box=(%d,%d)"
                                    " %dx%d cached=(l%d r%d t%d b%d)\n",
                                    cid, cn->class_desc.c_str(), bx, by, bw, bh,
                                    cn->rl_cached_left, cn->rl_cached_right,
                                    cn->rl_cached_top, cn->rl_cached_bottom);
                        }
                        boxes[cid] = {bx, by, bw, bh, true, true};
                        continue;
                    }
                    if (rl_trace) {
                        fprintf(stderr, "[RL-TRACE-L] child=%u %s FALLBACK"
                                        " (rl_edges_valid=%d)\n",
                                cid, cn ? cn->class_desc.c_str() : "?",
                                cn ? (int)cn->rl_edges_valid : -1);
                    }
                    // TRAIN-58 (S144) the Lt4; frame law — same R-NEW-347
                    // ONE-STORE read as the default arm below: the wrap/unset
                    // child's layout size is the DEX measure capture when
                    // valid (dooz Lho; resolves is_a FrameLayout through the
                    // framework ancestry law and takes THIS arm; the compose
                    // surface Lt4; addView'd with default lp -2/-2 must size
                    // from its captured 1080x1920, not the native 1x1
                    // fallback).
                    const int cn_mw = (cn->dex_measure_valid &&
                                       cn->dex_measured_w > 1)
                                          ? cn->dex_measured_w
                                          : cn->measured_width;
                    const int cn_mh = (cn->dex_measure_valid &&
                                       cn->dex_measured_h > 1)
                                          ? cn->dex_measured_h
                                          : cn->measured_height;
                    int w = cn->lp_width >= 0 ? cn->lp_width
                          : (cn->lp_width == -1 ? cw : cn_mw);
                    int h = cn->lp_height >= 0 ? cn->lp_height
                          : (cn->lp_height == -1 ? ch : cn_mh);
                    w = std::min(w, cw); h = std::min(h, ch > 0 ? ch : h);
                    boxes[cid] = {cl, ct, std::max(0, w), std::max(0, h), false, false};
                }
                // heights first (layout_below chains), then widths, 3 passes.
                for (int pass = 0; pass < 3; ++pass) {
                    int resolved = 0;
                    for (uint32_t cid : kids) {
                        auto* cn = views->find_node(cid);
                        Box& b = boxes[cid];
                        // F-NEW-340: measure-time replay boxes are final —
                        // the fixed-point chain exists for the FALLBACK
                        // children only (programmatic addView paths).
                        if (b.replay) continue;
                        int vg = cn->child_gravity >= 0 ? cn->child_gravity
                                                       : n->container_gravity;
                        (void)vg;
                        // ── vertical ──
                        // MASTER-2 FIX-MEASURE-002d: explicit RL rule
                        // booleans (overlapping legacy masks misrouted
                        // alignParentTop into the alignParentBottom branch).
                        // ALIGN_TOP/ALIGN_BOTTOM edge alignment added —
                        // AOSP RelativeLayout.applyVerticalSizeRules.
                        int y = b.y;
                        if (!cn->rel_below_name.empty()) {
                            if (uint32_t bid = name_to_id(cn->rel_below_name)) {
                                y = boxes[bid].y + boxes[bid].h + cn->lp_margin_top;
                            }
                        } else if (!cn->rel_above_name.empty()) {
                            if (uint32_t bid = name_to_id(cn->rel_above_name)) {
                                y = boxes[bid].y - b.h - cn->lp_margin_bottom;
                            }
                        } else if (!cn->rel_align_top_name.empty()) {
                            if (uint32_t bid = name_to_id(cn->rel_align_top_name)) {
                                y = boxes[bid].y + cn->lp_margin_top;
                            }
                        } else if (!cn->rel_align_bottom_name.empty()) {
                            if (uint32_t bid = name_to_id(cn->rel_align_bottom_name)) {
                                y = boxes[bid].y + boxes[bid].h - b.h - cn->lp_margin_bottom;
                            }
                        } else if (cn->rel_align_parent_bottom) {
                            y = ct + ch - b.h - cn->lp_margin_bottom;
                        // F-142a (AOSP RelativeLayout applyVerticalSizeRules /
                        // positionChildVertical law): an alignParentTop child
                        // sits at paddingTop + topMargin; the flow-top default
                        // is the SAME law (no-rule child → padding + margin).
                        // centerVertical: the margin box is centered —
                        // topMargin − bottomMargin offsets the center (same
                        // law the LinearLayout/FrameLayout branches apply).
                        // Evidence: fishrings activity_game 41 fish/arrows
                        // measured margins m=184,184 but painted stacked at
                        // (0,0) — only bottom/right-anchored views landed.
                        } else if (cn->rel_center_in_parent || cn->rel_center_vertical) {
                            y = ct + (ch - b.h) / 2 + cn->lp_margin_top - cn->lp_margin_bottom;
                        } else if (cn->rel_align_parent_top || pass == 0) {
                            y = ct + cn->lp_margin_top;   // alignParentTop / flow top
                        }
                        if (y != b.y || b.done) {
                            b.y = y;
                            if (pass == 0 || !b.done) resolved++;
                        }
                        // ── horizontal ──
                        // LAYOUT-PIPE-001 (#606 D-wave): the legacy
                        // fixed-point fallback applies the SAME effective
                        // directional rules as the measure-time pass (the
                        // replay path inherits them through the cached
                        // edges; this path re-derives — literals never
                        // move, Start/End aliases mirror under RTL).
                        const bool rl_rtl = n->layout_dir_resolved == 1;
                        std::string right_of_eff = cn->rel_right_of_name;
                        std::string left_of_eff = cn->rel_left_of_name;
                        std::string align_left_eff = cn->rel_align_left_name;
                        std::string align_right_eff = cn->rel_align_right_name;
                        bool apr_eff = cn->rel_align_parent_right;
                        bool apl_eff = cn->rel_align_parent_left;
                        if (rl_rtl) {
                            if (cn->rel_right_of_is_end) {
                                left_of_eff = cn->rel_right_of_name;
                                right_of_eff.clear();
                            }
                            if (cn->rel_left_of_is_start) {
                                right_of_eff = cn->rel_left_of_name;
                                left_of_eff.clear();
                            }
                            if (cn->rel_align_right_is_end) {
                                align_left_eff = cn->rel_align_right_name;
                                align_right_eff.clear();
                            }
                            if (cn->rel_align_left_is_start) {
                                align_right_eff = cn->rel_align_left_name;
                                align_left_eff.clear();
                            }
                            if (cn->rel_align_parent_right_is_end) { apl_eff = true; apr_eff = false; }
                            if (cn->rel_align_parent_left_is_start) { apr_eff = true; apl_eff = false; }
                        }
                        int x = b.x;
                        if (!right_of_eff.empty()) {
                            if (uint32_t rid = name_to_id(right_of_eff)) {
                                x = boxes[rid].x + boxes[rid].w + cn->lp_margin_left;
                            }
                        } else if (!left_of_eff.empty()) {
                            if (uint32_t lid = name_to_id(left_of_eff)) {
                                x = boxes[lid].x - b.w - cn->lp_margin_right;
                            }
                        } else if (!align_left_eff.empty()) {
                            if (uint32_t lid = name_to_id(align_left_eff)) {
                                x = boxes[lid].x + cn->lp_margin_left;
                            }
                        } else if (!align_right_eff.empty()) {
                            if (uint32_t rid = name_to_id(align_right_eff)) {
                                x = boxes[rid].x + boxes[rid].w - b.w - cn->lp_margin_right;
                            }
                        } else if (cn->rel_center_in_parent || cn->rel_center_horizontal) {
                            x = cl + (cw - b.w) / 2 + cn->lp_margin_left - cn->lp_margin_right;
                        } else if (apr_eff) {
                            x = cl + cw - b.w - cn->lp_margin_right;
                        // F-142a (AOSP applyHorizontalSizeRules law):
                        // alignParentLeft → mLeft = paddingLeft + leftMargin;
                        // flow-left default = the same law; centerHorizontal
                        // offsets by leftMargin − rightMargin (gravity law
                        // shared with the LinearLayout branch above).
                        } else if (apl_eff || pass == 0) {
                            x = cl + cn->lp_margin_left;  // alignParentLeft / flow left
                        }
                        if (x != b.x || b.done) {
                            b.x = x;
                            if (pass == 0 || !b.done) resolved++;
                        }
                        b.done = true;
                    }
                    if (resolved == 0) break;
                }
                for (uint32_t cid : kids) {
                    const Box& b = boxes[cid];
                                        stack.push_back({cid, b.x, b.y, b.w, b.h});
                }
            } else {
                for (uint32_t cid : kids) {
                    auto* cn = views->find_node(cid);
                    // TRAIN-58 (S144) the Lt4; frame law — R-NEW-347 ONE-STORE
                    // law at the layout consumer: a WRAP/unset-lp child's
                    // layout size is ITS MEASURED SIZE, and when a DEX
                    // measure write-back is valid the measured store IS the
                    // dex capture (the same store the getMeasuredWidth
                    // shadow reads — View.java getMeasuredWidth() =
                    // mMeasuredWidth). Reading the raw measured_* here fed
                    // the native fallback's 1x1 over the compose surface's
                    // captured 1080x1920 (dooz evidence: [T58-SHRINK] view=
                    // 1547 had 1080x1920 -> Task 1x1, lp=-2/-2 measured_pre=
                    // 1x1 dex_valid=1) — the frame the app's OWN onLayout
                    // (Lr;.h, FrameLayout.onLayout verbatim) wrote was then
                    // clobbered every frame and every tap hit-test rejected
                    // the surface. Guard = dex_measure_valid (nonzero sizes
                    // only) — native-measured trees are byte-identical.
                    const int cn_mw = (cn->dex_measure_valid &&
                                       cn->dex_measured_w > 1)
                                          ? cn->dex_measured_w
                                          : cn->measured_width;
                    const int cn_mh = (cn->dex_measure_valid &&
                                       cn->dex_measured_h > 1)
                                          ? cn->dex_measured_h
                                          : cn->measured_height;
                    int w = cn->lp_width >= 0 ? cn->lp_width
                          : (cn->lp_width == -1 ? cw : cn_mw);
                    int h = cn->lp_height >= 0 ? cn->lp_height
                          : (cn->lp_height == -1 ? ch : cn_mh);
                    // R-NEW-302 FIX (AOSP FrameLayout.layoutChildren /
                    // onLayout law, FrameLayout.java): default placement is
                    //   childLeft = parentLeft + lp.leftMargin
                    //   childTop  = parentTop  + lp.topMargin
                    // and gravity axes offset by the margins:
                    //   CENTER_H: parentLeft + (parentRight-parentLeft-w)/2
                    //             + leftMargin - rightMargin
                    //   RIGHT:    parentRight - w - rightMargin
                    //   CENTER_V / BOTTOM: symmetric on the vertical axis.
                    // The old code pinned EVERY child at (parentLeft,
                    // parentTop) — programmatic margins (the demo stage box,
                    // FrameLayout.LayoutParams + leftMargin/topMargin via
                    // addView(view, params)) were silently dropped, and
                    // lp_gravity (set by setLayoutParams capture) was never
                    // consulted in this pass.
                    int x = cl + cn->lp_margin_left;
                    int y = ct + cn->lp_margin_top;
                    // Gravity resolution: XML layout_gravity wins, then the
                    // programmatic lp_gravity captured from real
                    // LayoutParams objects, then the container's default
                    // gravity (AOSP mForegroundGravity fallback law).
                    int vg = cn->child_gravity >= 0 ? cn->child_gravity
                           : cn->lp_gravity > 0 ? cn->lp_gravity
                           : n->container_gravity;
                    // G10 FIX-G10-004 (AOSP Gravity axis-field equality law —
                    // same masked-field rule as the LinearLayout fixes):
                    // mask the axis field FIRST, then compare. Raw bit tests
                    // misroute combined gravities: bottom|end (0x00800055)
                    // has bit0 set, so `vg & 0x1` turned RIGHT into CENTER;
                    // 0x55 also carries 0x10, so `vg & 0x10` turned BOTTOM
                    // into CENTER_VERTICAL (billthefarmer FAB pair was
                    // centered instead of bottom-right).
                    if (vg > 0) {
                        // LAYOUT-PIPE-001 (#606 D-wave): AOSP Gravity
                        // relative-flag law — a gravity carrying the
                        // RELATIVE_LAYOUT_DIRECTION bit (0x00800000:
                        // START=0x800003, END=0x800005) resolves LEFT/RIGHT
                        // by the container's RESOLVED direction
                        // (Gravity.getAbsoluteGravity): under RTL START→
                        // RIGHT, END→LEFT. Literal LEFT/RIGHT (no relative
                        // bit) never move.
                        if ((vg & 0x00800000) && n->layout_dir_resolved == 1) {
                            const int hf0 = vg & 0x7;
                            if (hf0 == 0x3)      vg = (vg & ~0x7) | 0x5;
                            else if (hf0 == 0x5) vg = (vg & ~0x7) | 0x3;
                        }
                        const int hf = vg & 0x7;
                        if (hf == 0x1) x = cl + (cw - w) / 2 + cn->lp_margin_left - cn->lp_margin_right;
                        else if (hf == 0x5) x = cl + cw - w - cn->lp_margin_right;
                        const int vf = vg & 0x70;
                        if (vf == 0x10) y = ct + (ch - h) / 2 + cn->lp_margin_top - cn->lp_margin_bottom;
                        else if (vf == 0x50) y = ct + ch - h - cn->lp_margin_bottom;
                    }
                    // LAYOUT-PIPE-001 (#606): scroll-container content is
                    // the ONE legal overflow — AOSP ScrollView.onLayout
                    // places the child at its measured size and the viewport
                    // CLIPS it (that is what scrolling IS). The oversized
                    // clamp below stays for plain FrameLayout children (the
                    // g10 [12] law) but must not eat scrollable content
                    // (probe P7: HSV content 3000 wide clamped to 1080 —
                    // the page simply disappeared).
                    const bool scroll_parent =
                        n->class_desc.find("ScrollView") != std::string::npos;
                    if (!scroll_parent &&
                        x + w > t.left + t.width)
                        w = std::max(0, t.left + t.width - x);
                    stack.push_back({cid, x, y, w, h});
                }
            }
        } else if (is_abol) {
            // ── F-NEW-305 (CONT-44): AOSP ActionBarOverlayLayout inset law ──
            // (ActionBarOverlayLayout.java @android-34, non-overlay measure
            // path: mContentInsets.top += mActionBarTop.getMeasuredHeight();
            // applyInsets() writes content lp.topMargin; onLayout places the
            // bar at (paddingLeft, paddingTop) and the content BELOW it.)
            //
            // WHY HERE: the appcompat DEX onMeasure runs but degenerates —
            // ViewGroup.measureChildWithMargins has no engine shadow yet, so
            // the bar measures 0 inside the DEX body and the R-NEW-438
            // incomplete-emulation guard demotes to the native laws, which
            // had no ActionBarOverlayLayout branch: the content landed at
            // y=0 and the bar parked offscreen at y=1920 (tananaev: the
            // preference rows rendered UNDER the bar band).
            //
            // LAW (generic, class-dispatched, zero app knowledge): the
            // ActionBarContainer child lays out at (paddingLeft, paddingTop)
            // with its REAL measured size; every other visible child (the
            // content — ContentFrameLayout family) lays out at
            //   top    = paddingTop + bar.measured_height + lp.topMargin
            //   height = ch − bar.measured_height − margins
            // and is RE-MEASURED with EXACTLY(ch − bar_h) first (the AOSP
            // second-pass law — first-pass specs resolved against the full
            // container size are stale).
            //
            // SCOPE: the non-overlay path (the AOSP default when the theme
            // requests a normal action bar). An overlay-mode window would
            // keep the content at paddingTop — the overlay theme attr is not
            // yet read by the engine; recorded as the law's scope boundary
            // in the registry (no byte-exact anchor uses ActionBarOverlay
            // Layout at all — the branch is a structural no-op for them).
            // NoActionBar themes measure the bar at 0 height → content top
            // = paddingTop → also a structural no-op.
            uint32_t bar_id = 0;
            int bar_h = 0, bar_w = 0;
            for (uint32_t cid : kids) {
                auto* cn = views->find_node(cid);
                if (cn && cn->class_desc.find("ActionBarContainer") !=
                              std::string::npos) {
                    bar_id = cid;
                    bar_h = cn->measured_height;
                    bar_w = cn->measured_width;
                    break;
                }
            }
            // ── F-NEW-305 companion: the AOSP bar-height floor from the THEME ──
            // The engine's DEX measure chain degenerates for the decor action
            // bar (ViewGroup.measureChildWithMargins has no shadow yet): the
            // ActionBarContainer measures 0 where AOSP measures the theme's
            // actionBarSize (appcompat's ToolbarWidgetWrapper applies the
            // action-bar size as the decor toolbar's minimum height — the
            // exact attr the appcompat DEX reads in ActionBarOverlayLayout
            // .<init>: R.attr.actionBarSize). Resolve it from the APP THEME
            // (never a constant): the app-package attr/actionBarSize first
            // (the appcompat attr — every appcompat app carries it), then
            // the framework android:actionBarSize (the platform bridge
            // theme), then NO floor — the branch stays a no-op (honest
            // absence, not a fabricated bar).
            int bar_h_eff = bar_h;
            if (bar_h <= 0) {
                std::optional<uint32_t> attr_id =
                    arsc_.find_id("", "attr", "actionBarSize");
                if (!attr_id) attr_id = 0x010102EBu;  // android:actionBarSize
                if (attr_id) {
                    auto tv = resources::ResourceRuntime::instance()
                                  .resolve_theme_attr_typed(apk_path_, *attr_id);
                    if (tv && tv->is_reference()) {
                        auto rv = arsc_.resolve_value(tv->ref_id);
                        if (rv) tv = *rv;
                    }
                    if (tv && (tv->is_dimension() || tv->is_int())) {
                        bar_h_eff = std::max(0, complex_to_dimension_pixel_size(
                                                     tv->data, density_context()));
                    }
                }
            }
            for (uint32_t cid : kids) {
                if (cid == bar_id) continue;
                auto* cn = views->find_node(cid);
                int w = cn->lp_width >= 0 ? cn->lp_width : cw;
                // AOSP applyInsets offsets the content top; a fixed-height
                // content keeps its own measured height (only match_parent
                // shrinks by the inset).
                int h = cn->lp_height >= 0
                          ? cn->lp_height
                          : std::max(0, ch - bar_h_eff - cn->lp_margin_top -
                                             cn->lp_margin_bottom);
                // AOSP second pass: re-measure the content subtree with the
                // EXACTLY inset height (first-pass specs are stale).
                measure_node(views, cid, Spec{std::min(w, cw), M_EXACTLY},
                             Spec{h, M_EXACTLY}, 0);
                stack.push_back({cid, cl + cn->lp_margin_left,
                                 ct + bar_h_eff + cn->lp_margin_top,
                                 std::min(w, cw), h});
            }
            if (bar_id) {
                // The bar's own rect uses the same effective height (its
                // measured height is the degenerate 0; the theme floor is
                // the honest AOSP answer the toolbar would have measured).
                stack.push_back(
                    {bar_id, cl, ct, std::min(bar_w, cw),
                     bar_h > 0 ? bar_h : bar_h_eff});
            }
        } else if (n->class_desc.find("GridView;") != std::string::npos &&
                   [cw](const framework::ViewShadow::ViewNode& g) {
                       int gc = 0;
                       if (g.grid_num_columns > 1) gc = g.grid_num_columns;
                       else if (g.grid_num_columns == -1 && g.grid_column_width > 0)
                           gc = std::max(1, (cw + g.grid_h_spacing) /
                                            (g.grid_column_width + g.grid_h_spacing));
                       return gc;
                   }(*n) > 1) {
            // ── F-S231-B (#585 §5): GridView column layout law (AOSP
            // GridView.onLayout) — row-major flow into the resolved column
            // tracks. Row stride = row-max-h + vSpacing; stretchMode
            // columnWidth(1) fills the cell, no_stretch(0) keeps
            // columnWidth/measured width (leftover right-packed); spacing
            // strides both axes. INACTIVE grids (unparsed/1/AUTO_FIT
            // without columnWidth) keep the generic vertical stack — the
            // CONT-102 fallback, no silent behavior change. Items do NOT
            // span tracks (span is GridLayout semantics; the ViewNode note
            // records this approximation — structured, never silent).
            int grid_cols = 0;
            {
                const auto& g = *n;
                if (g.grid_num_columns > 1) grid_cols = g.grid_num_columns;
                else if (g.grid_num_columns == -1 && g.grid_column_width > 0)
                    grid_cols = std::max(1, (cw + g.grid_h_spacing) /
                                            (g.grid_column_width + g.grid_h_spacing));
            }
            int track = n->grid_stretch_mode == 0
                ? (n->grid_column_width > 0 ? n->grid_column_width
                                            : cw / grid_cols)
                : (cw - (grid_cols - 1) * n->grid_h_spacing) / grid_cols;
            track = std::max(1, track);
            const size_t nk = kids.size();
            const size_t rows = (nk + grid_cols - 1) / grid_cols;
            std::vector<int> row_h(rows, 0);
            std::vector<std::pair<int, int>> box(nk, {0, 0});
            for (size_t i = 0; i < nk; ++i) {
                auto* cn = views->find_node(kids[i]);
                if (!cn) continue;
                // TRAIN-58 R-NEW-347 ONE-STORE read (same law as the
                // generic arm below): the DEX measure capture wins when
                // valid — adapter rows carry real onMeasure answers too.
                const int mw = (cn->dex_measure_valid && cn->dex_measured_w > 1)
                                   ? cn->dex_measured_w : cn->measured_width;
                const int mh = (cn->dex_measure_valid && cn->dex_measured_h > 1)
                                   ? cn->dex_measured_h : cn->measured_height;
                box[i] = {mw, mh};
                row_h[i / grid_cols] = std::max(row_h[i / grid_cols], mh);
            }
            int y = ct;
            for (size_t r = 0; r < rows; ++r) {
                for (size_t k = 0; k < (size_t)grid_cols; ++k) {
                    size_t i = r * grid_cols + k;
                    if (i >= nk) break;
                    auto* cn = views->find_node(kids[i]);
                    if (!cn) continue;
                    // Item-width law: stretch 1 → the track fills the cell;
                    // stretch 2/3 → the fixed columnWidth (gaps absorb the
                    // leftover); stretch 0 / WRAP items → the measured width
                    // capped to the track.
                    int w_final = box[i].first;
                    if (n->grid_stretch_mode == 1 && cn->lp_width != -2)
                        w_final = track;
                    else if ((n->grid_stretch_mode == 2 ||
                              n->grid_stretch_mode == 3) &&
                             n->grid_column_width > 0)
                        w_final = n->grid_column_width;
                    else if (n->grid_stretch_mode == 0)
                        w_final = std::min(box[i].first > 0 ? box[i].first : track,
                                           track);
                    if (w_final <= 0) w_final = track;
                    // LAYOUT-PIPE-001 (#606 D-wave): AbsListView RTL law —
                    // the column order mirrors (first item at the RIGHT
                    // edge under a resolved RTL direction); rows keep
                    // their vertical law.
                    const int col_k = n->layout_dir_resolved == 1
                        ? (grid_cols - 1 - (int)k) : (int)k;
                    stack.push_back({kids[i], cl + col_k * (track + n->grid_h_spacing),
                                     y, std::min(w_final, cw), box[i].second > 0
                                                            ? box[i].second
                                                            : row_h[r]});
                }
                y += row_h[r] + n->grid_v_spacing;
            }
        } else if (is_a(n->class_desc, "Landroid/widget/GridLayout;")) {
            // ── LAYOUT-PIPE-001 (#606 D-wave): AOSP GridLayout.onLayout ──
            // Children sit at their resolved cell's track origin + margins;
            if (std::getenv("MINIANDROID_F891_DIAG")) {
                std::cerr << "[F891-GLLAYOUT] GridLayout layout branch node="
                          << n->view_id << " kids=" << kids.size();
                for (uint32_t f891_k : kids) {
                    const auto* f891_c = views->find_node(f891_k);
                    if (f891_c)
                        std::cerr << " [o" << f891_k << " r" << f891_c->grid_row
                                  << "c" << f891_c->grid_col << " "
                                  << f891_c->class_desc.substr(0, 24) << "]";
                }
                std::cerr << std::endl;
            }
            // Spec.getAbsoluteAlignment: weight 0 → horizontal START,
            // vertical BASELINE — a non-text view has no baseline, which
            // lawfully falls back to top); FILL stretches to the cell
            // INNER box (cell minus margins); RTL mirrors the X component
            // only (onLayout: cx = targetWidth - width - paddingRight -
            // rightMargin - dx).
            int gl_cols = 0, gl_rows = 0;
            gl_resolve_cells(views, n, kids, gl_cols, gl_rows);
            // E-wave (#606 FINAL): tracks and line positions come from the
            // REAL AOSP constraint solve (the same law the measure branch
            // applies) — the solved lines ARE the cell origins.
            std::vector<int> colX(gl_cols + 1, 0), rowY(gl_rows + 1, 0);
            {
                std::vector<int> tmax_c(gl_cols, 0), tmax_r(gl_rows, 0);
                std::vector<int> smin_c, smax_c, ssz_c, smin_r, smax_r, ssz_r;
                for (uint32_t cid : kids) {
                    auto* cn = views->find_node(cid);
                    if (!cn || cn->visibility == 8) continue;
                    const int cs = std::max(1, cn->grid_col_span);
                    const int rs = std::max(1, cn->grid_row_span);
                    const int mw = cn->measured_width +
                                   cn->lp_margin_left + cn->lp_margin_right;
                    const int mh = cn->measured_height +
                                   cn->lp_margin_top + cn->lp_margin_bottom;
                    if (cn->grid_col >= 0 && cn->grid_col < gl_cols) {
                        if (cs <= 1)
                            tmax_c[cn->grid_col] =
                                std::max(tmax_c[cn->grid_col], mw);
                        else if (cn->grid_col + cs <= gl_cols) {
                            smin_c.push_back(cn->grid_col);
                            smax_c.push_back(cn->grid_col + cs);
                            ssz_c.push_back(mw);
                        }
                    }
                    if (cn->grid_row >= 0 && cn->grid_row < gl_rows) {
                        if (rs <= 1)
                            tmax_r[cn->grid_row] =
                                std::max(tmax_r[cn->grid_row], mh);
                        else if (cn->grid_row + rs <= gl_rows) {
                            smin_r.push_back(cn->grid_row);
                            smax_r.push_back(cn->grid_row + rs);
                            ssz_r.push_back(mh);
                        }
                    }
                }
                std::vector<int> lc, lr;
                gl_solve_tracks(tmax_c, smin_c, smax_c, ssz_c, lc);
                gl_solve_tracks(tmax_r, smin_r, smax_r, ssz_r, lr);
                colX = lc;
                rowY = lr;
            }
            for (uint32_t cid : kids) {
                auto* cn = views->find_node(cid);
                if (!cn || cn->visibility == 8) continue;
                const int cs = std::max(1, cn->grid_col_span);
                const int rs = std::max(1, cn->grid_row_span);
                const int gc = std::min(std::max(cn->grid_col, 0), gl_cols - 1);
                const int gr = std::min(std::max(cn->grid_row, 0), gl_rows - 1);
                const int cell_l = cl + colX[gc];
                const int cell_t = ct + rowY[gr];
                const int cell_w = colX[std::min(gl_cols, gc + cs)] - colX[gc];
                const int cell_h = rowY[std::min(gl_rows, gr + rs)] - rowY[gr];
                int w = cn->measured_width, h = cn->measured_height;
                int x = cell_l + cn->lp_margin_left;   // START default
                int y = cell_t + cn->lp_margin_top;    // TOP/BASELINE default
                int vg = cn->child_gravity >= 0 ? cn->child_gravity : 0;
                if ((vg & 0x00800000) && n->layout_dir_resolved == 1) {
                    const int hf0 = vg & 0x7;
                    if (hf0 == 0x3)      vg = (vg & ~0x7) | 0x5;
                    else if (hf0 == 0x5) vg = (vg & ~0x7) | 0x3;
                }
                const int hf = vg & 0x7, vf = vg & 0x70;
                const int inner_w = cell_w - cn->lp_margin_left -
                                    cn->lp_margin_right;
                const int inner_h = cell_h - cn->lp_margin_top -
                                    cn->lp_margin_bottom;
                if (hf == 0x7)      w = std::max(0, inner_w);            // FILL
                else if (hf == 0x1) x = cell_l + (cell_w - w) / 2;       // CENTER
                else if (hf == 0x5)
                    x = cell_l + cell_w - w - cn->lp_margin_right;       // END
                if (vf == 0x70)     h = std::max(0, inner_h);
                else if (vf == 0x10) y = cell_t + (cell_h - h) / 2;
                else if (vf == 0x50)
                    y = cell_t + cell_h - h - cn->lp_margin_bottom;
                if (n->layout_dir_resolved == 1) {
                    const int dx = x - cl;
                    x = cl + cw - dx - w;      // the X-only mirror law
                }
                stack.push_back({cid, x, y, w, h});
            }
        } else {
            // generic ViewGroup: stack children vertically top-down
            int y = ct;
            for (uint32_t cid : kids) {
                auto* cn = views->find_node(cid);
                // ── F-NEW-876 (S40, #599): the DEX-onLayout authority law.
                // AOSP ViewRootImpl.performLayout → View.layout dispatches
                // the container's OVERRIDDEN onLayout — its child.layout()
                // calls (through the ViewShadow layout store,
                // dex_layout_frame == true, F-NEW-762 PARENT-LOCAL
                // convention: (0,0) = the container's top-left, padding
                // NOT included) are the placement authority for its
                // children. The generic vertical stack is the FALLBACK for
                // containers the runtime emulates; running it over a live
                // DEX frame every pass overwrote the appcompat Toolbar's
                // own placement (title at (100,10,335,137) → stacked at
                // (0,147,1080,147) below the bar, menu at y=294/441/…,
                // covered by the sibling ScrollView — the S39 F-NEW-876
                // frontier). Guard 1: only a LIVE DEX frame (written since
                // the last pass — the Task walk clears the flag on every
                // node it assigns) defers; fallback-placed children stack
                // as before. Guard 2: the DEX frame is parent-local while
                // the stack writes window-absolute frames; they coincide
                // ONLY when the container itself sits at the window
                // origin (t.left/t.top — the container's own task rect,
                // NOT the padded content box) — preserve exactly there
                // (the toolbar case). A non-origin container (RecyclerView
                // mid-screen) keeps today's stack-and-clobber behavior
                // until the renderer-side parent-origin rebasing law (the
                // pinned frontier; the RV corpus renders correctly
                // through the absolute stack today — do NOT regress it).
                if (cn->dex_layout_frame && cn->laid_out &&
                    t.left == 0 && t.top == 0) {
                    static const bool f876_diag =
                        std::getenv("MINIANDROID_F876_DIAG") != nullptr;
                    if (f876_diag) {
                        static thread_local uint64_t f876_n = 0;
                        if (f876_n < 32) {
                            f876_n++;
                            fprintf(stderr,
                                    "[F876-PRESERVE] child=%u %s keeps DEX "
                                    "frame (%d,%d %dx%d) — generic stack "
                                    "skipped (container %u at origin)\n",
                                    cid, cn->class_desc.c_str(),
                                    cn->measured_left, cn->measured_top,
                                    cn->measured_width, cn->measured_height,
                                    n->view_id);
                        }
                    }
                    continue;  // the DEX frame stands
                }
                // TRAIN-58 (S144) the Lt4; frame law — R-NEW-347 ONE-STORE
                // read: a wrap/unset-lp child of a generic (R8-mangled,
                // framework-unresolved) ViewGroup sizes from its DEX measure
                // capture when valid — the same store getMeasuredWidth
                // answers. The raw measured_* here was the native 1x1
                // fallback for the compose surface whose REAL measure is
                // 1080x1920 ([T58-POP] view=1547 task=1x1 evidence; the app's
                // own onLayout Lr;.h wrote 0,0,1080,1920 and this arm
                // clobbered it every frame → every tap hit-test REJECTed the
                // compose surface). dex_valid+>1x1 guard keeps native trees
                // byte-identical.
                const int cn_mw = (cn->dex_measure_valid &&
                                   cn->dex_measured_w > 1)
                                      ? cn->dex_measured_w
                                      : cn->measured_width;
                const int cn_mh = (cn->dex_measure_valid &&
                                   cn->dex_measured_h > 1)
                                      ? cn->dex_measured_h
                                      : cn->measured_height;
                int w = cn->lp_width == -1 ? cw
                      : (cn->lp_width >= 0 ? cn->lp_width : cn_mw);
                int h = cn->lp_height >= 0 ? cn->lp_height : cn_mh;
                if (h <= 0) h = (int)std::lround(40 * metrics_.density);
                stack.push_back({cid, cl, y, std::min(w, cw), h});
                y += h;
            }
        }
    }
}

} // namespace resources
} // namespace miniandroid
