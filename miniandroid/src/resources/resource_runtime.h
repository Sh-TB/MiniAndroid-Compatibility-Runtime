/*
 * UNIFIED_007 — ResourceRuntime: process-wide ARSC + LayoutInflater access.
 * Loaded lazily from the APK being executed; reused by ActivityShadow
 * (setContentView), TextView.setText(resid), renderer (drawable extraction),
 * and touch dispatch (onClick handler resolution).
 */
#ifndef MINIANDROID_RESOURCE_RUNTIME_H
#define MINIANDROID_RESOURCE_RUNTIME_H

#include <string>
#include <vector>
#include <memory>
#include <functional>
#include <optional>

#include "arsc_parser.h"
#include "axml_parser.h"
#include "layout_inflater.h"
#include "theme_engine.h"
#include "../apk/apk_parser.h"
#include <sys/utsname.h>
#include <unistd.h>
#include <climits>

namespace miniandroid {
namespace resources {

class ResourceRuntime {
public:
    static ResourceRuntime& instance();

    // Ensure ARSC + APK cache loaded for this APK. Returns false on failure.
    bool ensure_loaded(const std::string& apk_path);

    ArscParser& arsc() { return arsc_; }
    apk::ApkParser& apk() { return apk_; }
    // TICTACTOE-GOLDEN campaign: always return a usable inflater. The old
    // accessor dereferenced a null unique_ptr for APKs with no
    // resources.arsc (fixtures, plain-asset apps) the moment any code path
    // needed the layout engine without ARSC — e.g. the generic
    // setContentView(View) measure pass for programmatic View trees.
    LayoutInflater& inflater() {
        if (!inflater_) {
            metrics_ = DeviceMetrics{};
            inflater_ = std::make_unique<LayoutInflater>(arsc_, apk_, apk_path_, metrics_);
            apply_custom_view_ctor_hook();
            apply_is_a();
            apply_dex_class_exists_hook();
            apply_generate_child_lp_hook();
            apply_fragment_tag_hook();
        }
        return *inflater_;
    }

    // ── G11 FIX-G11-001 (AOSP LayoutInflater Factory law) ───────────
    // The custom-view constructor hook is a PROCESS-WIDE framework
    // setting (like AppCompatDelegateImpl installing Factory2), NOT a
    // property of one LayoutInflater instance: ensure_loaded() recreates
    // the inflater whenever the APK path changes, and AOSP's law is that
    // the phone process (re)applies the Factory to EVERY newly created
    // LayoutInflater (AppCompatDelegateImpl.installViewFactory →
    // LayoutInflater.setFactory2 on each new PhoneLayoutInflater).
    // ResourceRuntime owns the hook and propagates it to every inflater
    // it creates — the engine installs it once, order-independent.
    void set_custom_view_ctor_hook(LayoutInflater::CustomViewCtorHook fn) {
        custom_view_ctor_hook_ = std::move(fn);
        if (inflater_) inflater_->set_custom_view_ctor_hook(custom_view_ctor_hook_);
    }

    // MASTER CAMPAIGN FIX (F10): same Factory law for the real-DEX
    // onMeasure hook.
    void set_custom_view_measure_hook(LayoutInflater::CustomViewMeasureHook fn) {
        custom_view_measure_hook_ = std::move(fn);
        if (inflater_) inflater_->set_custom_view_measure_hook(custom_view_measure_hook_);
    }

    // G12 FIX-G12-002: same Factory law for the superclass classifier —
    // an is_a installed on one instance was silently wiped by the next
    // ensure_loaded (app containers classified as leaves on the window
    // path). Owned process-wide, re-applied on every (re)creation.
    void set_is_a(std::function<bool(const std::string&, const std::string&)> fn) {
        is_a_ = std::move(fn);
        if (inflater_) inflater_->set_is_a(is_a_);
    }

    // SECONDARY CAMPAIGN V4: same Factory law for the DEX-existence hook
    // (unknown short-tag resolution — see LayoutInflater).
    void set_dex_class_exists_hook(LayoutInflater::DexClassExistsHook fn) {
        dex_class_exists_hook_ = std::move(fn);
        if (inflater_) inflater_->set_dex_class_exists_hook(dex_class_exists_hook_);
    }

    // F-NEW-309: same Factory law for the generateLayoutParams hook (the
    // child-of-DEX-container LayoutParams generation — see LayoutInflater).
    void set_generate_child_lp_hook(LayoutInflater::GenerateChildLpHook fn) {
        generate_child_lp_hook_ = std::move(fn);
        if (inflater_) inflater_->set_generate_child_lp_hook(generate_child_lp_hook_);
    }

    // F-NEW-339: same Factory law for the <fragment> tag hook — the
    // inflater reports the tag element; the engine owns the DEX lifecycle.
    void set_fragment_tag_hook(LayoutInflater::FragmentTagHook fn) {
        fragment_tag_hook_ = std::move(fn);
        if (inflater_) inflater_->set_fragment_tag_hook(fragment_tag_hook_);
    }

private:
    // M26 (#582 RUNTIME-STRUCT-006): after a FAILED APK switch nothing of
    // the previously loaded package may stay reachable: the parsed table
    // (arsc() consumers resolve ids through it), the inflater built
    // against it, and the cached ZIP data/entries all belonged to the
    // previous package while apk_path_ already names the new (failed) APK.
    // Replayed here as the isolation law the m26 lifecycle test pins.
    void invalidate_loaded_state_() {
        arsc_ = ArscParser{};
        inflater_.reset();
        apk_ = apk::ApkParser{};
    }
    void apply_custom_view_ctor_hook() {
        if (inflater_ && custom_view_ctor_hook_)
            inflater_->set_custom_view_ctor_hook(custom_view_ctor_hook_);
    }
    void apply_custom_view_measure_hook() {
        if (inflater_ && custom_view_measure_hook_)
            inflater_->set_custom_view_measure_hook(custom_view_measure_hook_);
    }
    void apply_is_a() {
        if (inflater_ && is_a_)
            inflater_->set_is_a(is_a_);
    }
    void apply_dex_class_exists_hook() {
        if (inflater_ && dex_class_exists_hook_)
            inflater_->set_dex_class_exists_hook(dex_class_exists_hook_);
    }
    void apply_generate_child_lp_hook() {
        if (inflater_ && generate_child_lp_hook_)
            inflater_->set_generate_child_lp_hook(generate_child_lp_hook_);
    }
    void apply_fragment_tag_hook() {
        if (inflater_ && fragment_tag_hook_)
            inflater_->set_fragment_tag_hook(fragment_tag_hook_);
    }

public:
    const DeviceMetrics& metrics() const { return metrics_; }
    bool loaded() const { return loaded_; }
    const std::string& apk_path() const { return apk_path_; }

    // VISUAL-CAMPAIGN (EXT-01 gate G49) — theme window background.
    // AOSP law (PhoneWindow.generateLayout → DecorView): the window
    // background comes from the activity/application theme attribute
    // android:windowBackground (0x01010054) of the style referenced by
    // <application android:theme>. It paints BEHIND all content — for
    // HelloWorldSelfAware this is the black behind the white text.
    // Returns nullopt when the APK declares no resolvable theme item
    // (caller falls back to the plain default surface).
    std::optional<uint32_t> resolve_window_background_argb(const std::string& apk_path);

    // ── F-NEW-952 (M55): AOSP PhoneWindow.installDecor → ActionBar ───────
    // Android materialises the platform ActionBar in the window DECOR when
    // the theme keeps the default (windowActionBar absent ⇒ true) and
    // windowNoTitle is not set: PhoneWindow.generateLayout() asks
    // hasFeature(FEATURE_ACTION_BAR), then DecorView.addView(mActionBar).
    // Its height is android:actionBarSize (0x010102eb), its background
    // android:colorPrimary (0x01010433) on Material, its title the
    // ActivityInfo.loadLabel text. Apps that never call any ActionBar API
    // (gmdice, Hungarian Rings — 0 DEX hits) depend on exactly this decor
    // node; MiniAndroid rendered only AppCompat seats and no bar.
    struct DecorActionBar {
        bool present = false;
        int height_px = 0;
        uint32_t color_argb = 0;
        uint32_t text_argb = 0xFFFFFFFFu;
        std::string title;
    };
    DecorActionBar resolve_decor_action_bar(const std::string& apk_path);
    // S125 FRAMEWORK-RES FILE LAW: package-0x01 references whose entry is a
    // res/ FILE (theme windowBackground selectors — files the arsc-only
    // framework package does not carry) resolve from the committed
    // framework_res/res/ tree (REAL AOSP framework-res.apk files,
    // byte-verified; reuse-first SS31). A color-bearing selector resolves
    // through the StateListDrawable first-match/default law and its
    // @color reference through the framework table. No invented colors,
    // no package-name checks (the 0x01 test IS the AOSP package router).
    std::optional<uint32_t> resolve_framework_file_color(uint32_t resid);

    // CONT-58 (F-NEW-336) APP-PACKAGE FILE-COLOR LAW: library ColorStateList
    // files (appcompat abc_* / Material mtrl_* — e.g.
    // res/color/abc_primary_text_material_light.xml) are file-backed entries
    // of the APP package, NOT the framework table. A theme attr whose value
    // is a STRING "res/color/…" (the aapt2 file-reference form) resolves by
    // extracting that entry from the APK itself and applying the same
    // ColorStateList default-state law as resolve_framework_file_color
    // (tri-state first match: window_focused=true, enabled=true, everything
    // else false). In-item @color/… references deref through the APP table
    // (bounded depth). Returns the default-state ARGB, or nullopt (honest
    // miss — the caller keeps its existing fallback).
    std::optional<uint32_t> resolve_apk_file_color(const std::string& res_path,
                                                   int depth = 0);

    // S127 (R-NEW-423 follow-up, AOSP AssetManager2 ResolveAttributeReference
    // law): a REFERENCE whose target is a COLOR resolves package-routed —
    // package-0x01 ids through the framework table, app ids through the app
    // table — with resolve_full's bounded reference-chain walk terminating on
    // the first non-reference value (e.g. Theme.Material.Light
    // windowBackground = @color/background_material_light
    // = @color/material_grey_50 = #fffafafa). A terminal STRING "res/…"
    // (file-backed drawable/color) resolves through the committed framework
    // res/ tree. Returns the final ARGB, or nullopt (honest miss).
    std::optional<uint32_t> resolve_color_reference_argb(uint32_t resid);

    // ── F-M39-905 (M39 follow-up): CROSS-PACKAGE VALUE RESOLUTION ─────────
    // AOSP AssetManager2 ResolveReference law: a reference chain routes
    // EVERY hop by its package byte — 0x7f hops through the app table,
    // 0x01 hops through the framework-res table (loaded by the S124 law).
    // The app-only resolve_value died at the FIRST framework hop:
    // live failure (Suntimes 135, WelcomeActivity.onCreate):
    //   getValue(0x7f0602dd color/monet_window_bg)
    //     (v31) → @color/monet_light_window_bg (0x7f0602c5)
    //       (v31) → @0x0106001f  ← FRAMEWORK color
    //   → MISSING_REFERENCE_TARGET → Resources$NotFoundException uncaught
    //   → the welcome screen died before inflation (DEFAULT_BACKGROUND_
    //   ONLY). Routed law: same bounded chain, per-hop parser selection
    //   (ArscRouter::for_id), cycle-safe, @null terminal is a value.
    // deref=false answers the FIRST entry's value verbatim (the AOSP
    // getValue resolveRefs=false contract).
    std::optional<ResValue> resolve_value_routed(uint32_t resid,
                                                 bool deref = true);

    // F-093 (R-NEW-326, S25): theme attribute resolution through the
    // APPLICATION theme's style parent chain (ArscParser::bag_value —
    // ResTable_map key query with cycle-safe parent hops). Upstream law:
    // ContextThemeWrapper.obtainStyledAttributes(styleable[]) resolves
    // every attr id against the activity theme (attribute > style bag >
    // parent chain). Used by the AppCompat theme gate
    // (AppCompatDelegateImpl.createSubDecor → TypedArray.getBoolean(
    // windowActionBar)) — without it every AppCompatActivity app throws
    // ISE "You need to use a Theme.AppCompat theme (or descendant)".
    std::optional<ResValue> resolve_theme_attr_value(const std::string& apk_path,
                                                     uint32_t attr_key);

    // ── S68 W2 (A1/A10): ?attr resolution service ────────────────────────
    // AOSP law: ?attr/name (TypedValue TYPE_ATTRIBUTE) resolves through the
    // THEME of the context — the LAUNCH activity's theme when set, else the
    // application theme. When the theme chain lacks the attr and the id is
    // a FRAMEWORK attr (0x01xxxxxx), the AOSP framework theme default
    // applies (framework_theme_attrs.h, generated from AOSP law files).
    // Flavor (dark=Theme.Material vs light=Theme.Material.Light) follows
    // the framework's *.Light naming convention on the parent chain.
    struct LaunchTheme {
        uint32_t resid = 0;      // resolved theme style id (0 = none)
        int flavor = 0;          // 0 = dark (Theme.Material), 1 = light
        bool valid = false;
    };
    LaunchTheme resolve_launch_theme(const std::string& apk_path);
    // ── CONT-68 (F-NEW-366): the ACTIVE ACTIVITY theme ───────────────────
    // AOSP ActivityInfo.getThemeResource(): an activity's effective theme
    // is its own android:theme, else the <application android:theme>. On a
    // real device every Activity is a ContextThemeWrapper over its base:
    // framework ContextThemeWrapper.initializeTheme() builds a FRESH theme
    // (newTheme + setTo(base theme if any) + applyStyle(resid, force=true)),
    // so the activity theme's own parent-chain bag IS the theme state.
    // AppCompat 1.4.2 attachBaseContext2 wraps the activity in a
    // ContextThemeWrapper(R.style.Theme_AppCompat_Empty) whose
    // initializeTheme CLONES the base activity theme via Theme.setTo and
    // then applies the Empty style on top — and Theme.AppCompat.Empty is a
    // SIZE-0 PARENTLESS style (verified in the app arsc + appcompat 1.4.2
    // sources.jar), contributing nothing. createSubDecor's
    // obtainStyledAttributes(AppCompatTheme) therefore resolves through the
    // ACTIVITY's theme bag — never through Empty, never through the
    // launcher's theme. The engine models this with one active-activity
    // theme: set at activity onCreate dispatch (main launch driver + G08
    // second-activity law), consulted FIRST by resolve_theme_attr_typed;
    // the launch/base theme stays the fallback authority (anchor stability
    // + non-activity contexts).
    void set_activity_theme(uint32_t resid);   // 0 = clear the override
    // AOSP ActivityInfo.getThemeResource law (activity theme > application
    // theme; F-094 reference-string fallback) for one activity class.
    // Returns 0 when nothing is declared.
    uint32_t resolve_activity_theme(const std::string& apk_path,
                                    const std::string& activity_class);
    // ── F-NEW-875 (S39, #599): AOSP ActivityInfo.loadLabel for one
    // activity class — the ActivityThread.performLaunchActivity title
    // source. Resolution order (the loadLabel law): the component's
    // nonLocalizedLabel literal, else its labelRes through the ARSC
    // (resolve_string), else the plain-text label_ref via find_id (the
    // F-094 pattern), else the <application android:label> (resolved
    // the same way). Returns "" on an honest miss — never invented.
    std::string resolve_activity_label(const std::string& apk_path,
                                       const std::string& activity_class);
    // ── F-C4-565 (W4): the <application android:theme> of the loaded APK
    // (ActivityInfo.getThemeResource base authority + ContextThemeWrapper
    // initializeTheme setTo seed — see set_activity_theme). Cached per APK.
    uint32_t application_theme_resid();
    const Theme* active_activity_theme() const {
        return activity_theme_valid_ ? &activity_theme_ : nullptr;
    }
    // Shared post-hit conversion (CONT-58 ATTRRAW diag + S127 CSL/drawable
    // file laws) for BOTH theme authorities — extracted verbatim from the
    // base-theme branch so the activity-theme path converts identically.
    std::optional<ResValue> finish_theme_attr_value(const std::string& apk_path,
                                                    uint32_t attr_key,
                                                    const ResValue& raw);
    // flavor_hint: 0 dark / 1 light; -1 = detect from the theme chain.
    std::optional<ResValue> resolve_theme_attr_typed(const std::string& apk_path,
                                                     uint32_t attr_key,
                                                     int flavor_hint = -1);
    // ── F-NEW-364 (CONT-67): AOSP Resources.Theme.applyStyle ─────────────
    // AOSP Theme.java: applyStyle(resid, force) applies the style's
    // attribute bag onto the theme state — with force=false the style
    // fills ONLY values the base theme lacks (AssetManager2::Theme::applyStyle
    // merge semantics). The appcompat 1.4+ attachBaseContext2 chain applies
    // R.style.Theme_AppCompat_Empty (which defines the FULL AppCompatTheme
    // attr family with default values) onto EVERY AppCompatActivity
    // context — on real devices this is why a non-AppCompat-descendant
    // activity theme still passes the createSubDecor theme gate
    // (hasValue(windowActionBar) answers true via the Empty-theme bag).
    // Evidence: notes_secuso 105 — ContextThemeWrapper
    // .onApplyThemeResource → Resources$Theme.applyStyle had NO law (the
    // style application no-op'd) → F-093 resolved 125/127 AppCompatTheme
    // attrs as MISS → the ISE gate fired → SplashActivity APP-BOUNDARY
    // unwind, blank face.
    // LAW: the applied styles record (in apply order) is consulted when
    // the base theme chain MISSES an attr — the exact force=false merge
    // subset. Deterministic per-apk (single-activity subset documented).
    // CONT-68 (probe F5): the record now carries the AOSP force flag per
    // entry. AOSP Theme.applyStyle(resid, force) merge law over the
    // ORDERED record: a force=true entry OVERWRITES values written by
    // earlier entries; force=false fills only what is absent at its point
    // in the order. Equivalent resolution rule: an attr's effective
    // writer = the NEWEST force=true entry carrying the attr, else the
    // OLDEST entry carrying the attr (it wrote first and took). Dedup:
    // re-applying the same (resid, force) is a no-op; re-applying with a
    // different force re-records (the force state changes).
    struct AppliedThemeStyle {
        uint32_t resid;
        bool force;
    };
    void record_applied_theme_style(uint32_t style_resid, bool force = false) {
        for (auto& e : applied_theme_style_records_)
            if (e.resid == style_resid && e.force == force) return;
        applied_theme_style_records_.push_back({style_resid, force});
    }
    const std::vector<AppliedThemeStyle>& applied_theme_style_records() const {
        return applied_theme_style_records_;
    }
    const std::vector<uint32_t>& applied_theme_styles() const {
        return applied_theme_styles_;
    }
    // ── F-NEW-327 (CONT-55): the AOSP AttributeResolution DEF-STYLE stages ──
    // The F-093 producer's chain had only XML (stage 1) + theme (stage 5);
    // the AOSP law (frameworks/base/libs/androidfw/AttributeResolution.cpp
    // ApplyStyle) walks, BETWEEN them: (2) the tag XML's own style=
    // reference, (3) the defStyleAttr (the theme's style reference — e.g.
    // navigationViewStyle → Widget.Design.NavigationView, the ONLY source
    // of the drawer android:maxWidth=320dp law), (4) the explicit
    // defStyleRes. Each style stage walks the style's bag INCLUDING the
    // ResTable_map_entry parent chain (bag_value law) and derefs the
    // REFERENCE-typed result to the referenced entry's table value
    // (AOSP ResolveAttributeReference; package-routed app → framework).
    // Evidence (solitaire): NavigationView.<init> mMaxWidth =
    // getDimensionPixelSize(android:maxWidth, 0) — the style-stage miss
    // answered 0 → onMeasure AT_MOST → min(912, 0) = 0 → the drawer
    // measured 0 wide → the menu content never rendered.
    std::optional<ResValue> resolve_def_style_attr_value(
        const std::string& apk_path, uint32_t attr_id,
        int32_t def_style_attr, int32_t def_style_res,
        int32_t xml_style_resid = 0,
        // F-NEW-900 (#599): out-param — the style bag's ORIGINAL reference
        // id (pre-deref). TypedArray.getResourceId answers that raw word
        // (AOSP: the data word of a TYPE_REFERENCE slot IS the resource
        // id), never the dereferenced terminal value (a FILE entry's
        // terminal is a STRING whose data word is a string-pool index —
        // the cpustats ConfigActivity layout-#691 garbage).
        uint32_t* f900_raw_ref = nullptr);
    // S124 THEME-BASE: the AOSP-law Theme object for the launch theme
    // (activity > application), built ONCE per APK with Theme::apply_style
    // overlay semantics (AssetManager2.cpp Theme::ApplyStyle law). The
    // resolution order for every theme attr becomes: android:theme subtree
    // overlays (ThemeEngine stack) → base theme → framework default table.
    const Theme& base_theme();
    bool base_theme_valid() const { return base_theme_valid_; }
    // S124: the View-ctor defStyleAttr law — resolve a widget's default-style
    // ATTR (e.g. buttonStyle 0x01010048) through the theme chain (overlays →
    // base) to the STYLE RESID it names, WITHOUT dereferencing the style
    // entry (a style is a bag, not a value — AOSP ApplyStyle loads the bag
    // from the raw resid). Returns 0 when the chain carries none.
    uint32_t resolve_def_style_resid(const std::string& apk_path,
                                     uint32_t def_style_attr);
    // S124 FW-PACKAGE: load the ORIGINAL framework resource table
    // (framework-res resources.arsc, package 0x01) once per process. This is
    // the base every Android app's themes/templates resolve against (AOSP
    // AssetManager2 multi-package law). Returns false when the table file is
    // absent — the engine then degrades to the generated attr-default table.
    bool ensure_framework_resources();
    ArscRouter arsc_router() {
        ensure_framework_resources();
        ArscRouter r;
        r.app = &arsc_;
        r.fw = fw_arsc_loaded_ ? &fw_arsc_ : nullptr;
        return r;
    }

    // Evidence dump
    std::string stats_json() const;

private:
    ResourceRuntime() = default;
    ArscParser arsc_;
    apk::ApkParser apk_;
    std::unique_ptr<LayoutInflater> inflater_;
    DeviceMetrics metrics_;
    bool loaded_ = false;
    std::string apk_path_;
    std::string load_error_;
    // F-NEW-364: the Theme.applyStyle record (apply order; deduped).
    std::vector<uint32_t> applied_theme_styles_;
    std::vector<AppliedThemeStyle> applied_theme_style_records_;
    // G11 FIX-G11-001: process-wide custom-view constructor hook (Factory
    // law — survives LayoutInflater recreation in ensure_loaded()).
    LayoutInflater::CustomViewCtorHook custom_view_ctor_hook_;
    // MASTER CAMPAIGN FIX (F10): process-wide real-DEX onMeasure hook
    // (same Factory law).
    LayoutInflater::CustomViewMeasureHook custom_view_measure_hook_;
    LayoutInflater::DexClassExistsHook dex_class_exists_hook_;
    // F-NEW-309: process-wide generateLayoutParams hook (same Factory law).
    LayoutInflater::GenerateChildLpHook generate_child_lp_hook_;
    LayoutInflater::FragmentTagHook fragment_tag_hook_;
    // G12 FIX-G12-002: process-wide superclass classifier (same Factory law).
    std::function<bool(const std::string&, const std::string&)> is_a_;
    // S124 THEME-BASE: cached AOSP-law Theme for the loaded APK.
    Theme base_theme_;
    // CONT-68: the ACTIVE ACTIVITY theme (fresh Theme per activity — the
    // AOSP ContextThemeWrapper.initializeTheme clone law, see above).
    Theme activity_theme_;
    uint32_t activity_theme_resid_ = 0;
    bool activity_theme_valid_ = false;
    // F-C4-565: cached <application android:theme> resid (per APK).
    uint32_t app_theme_resid_cache_ = 0;
    bool app_theme_resid_ready_ = false;
    bool base_theme_valid_ = false;
    bool base_theme_built_ = false;
    // S124 FW-PACKAGE: the ORIGINAL framework resource table (package 0x01).
    ArscParser fw_arsc_;
    bool fw_arsc_loaded_ = false;
};

} // namespace resources
} // namespace miniandroid

#endif // MINIANDROID_RESOURCE_RUNTIME_H
