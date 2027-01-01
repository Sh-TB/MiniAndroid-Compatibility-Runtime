/*
 * UNIFIED_007 — ResourceRuntime implementation.
 */
#include "resource_runtime.h"
#include "framework_theme_attrs.h"
#include "framework/state_list.h"
#include "material_you_palette.h"
#include "../apk/manifest_reader.h"
// S20 lifecycle: the RESOURCE_TABLE_DECODE stage marker (header-only,
// first terminal result wins — the lazy-load law is unchanged)
#include "../diagnostics/execution_lifecycle.h"
#include <cmath>
#include <fstream>
#include <iostream>
// S14 G4 (IWYU): direct narrow shadow includes — was transitive via carriers
#include "shadow_view_types.h"

namespace miniandroid {
namespace resources {

ResourceRuntime& ResourceRuntime::instance() {
    static ResourceRuntime rt;
    return rt;
}

bool ResourceRuntime::ensure_loaded(const std::string& apk_path) {
    // M26 (#582 RUNTIME-STRUCT-005/006): the resource-table evidence must be
    // PER-RUN, not process-first-attempt. The cached fast path below still
    // IS this run's resource-table evidence (the table is loaded and matches
    // the requested APK) — it records PASSED for the CURRENT run unless a
    // terminal outcome for this run already exists. begin_run() resets the
    // lifecycle rows, so "already terminal" is naturally per-run and the
    // S20 one-terminal-outcome-per-run law below is preserved.
    // The retired `first_attempt = !loaded_ && load_error_.empty()` gate
    // keyed the row on PROCESS history: a second run of the same APK stayed
    // NOT_REACHED (the cached return predated any write), and any run after
    // a failure — or after a success with a different APK — wrote no row at
    // all while resources were in fact served.
    auto& lc = diagnostics::ExecutionLifecycle::instance();
    const auto row_terminal = [&lc]() {
        using S = diagnostics::ExecutionLifecycle::State;
        const S s = lc.state_of(
            diagnostics::ExecutionLifecycle::RESOURCE_TABLE_DECODE);
        return s == S::PASSED || s == S::FAILED || s == S::PARTIAL || s == S::BLOCKED;
    };
    if (loaded_ && apk_path_ == apk_path) {
        if (!row_terminal())
            lc.pass(diagnostics::ExecutionLifecycle::RESOURCE_TABLE_DECODE,
                    "resources.arsc served from the loaded table (same APK, cached)");
        return true;
    }
    loaded_ = false;
    apk_path_ = apk_path;
    // S124 THEME-BASE: the cached AOSP-law Theme is invalid for a new APK,
    // and unbalanced inflate scopes must not leak overlays across APKs.
    base_theme_built_ = false;
    base_theme_valid_ = false;
    base_theme_ = Theme{};
    ThemeEngine::instance().clear_overlays();

    // read arsc through the APK parser (caches ZIP data for later extraction)
    auto info = apk_.parse(apk_path);
    if (!info.is_valid) {
        load_error_ = "apk parse failed: " + apk_path;
        if (!row_terminal())
            lc.fail(diagnostics::ExecutionLifecycle::RESOURCE_TABLE_DECODE,
                    load_error_);
        invalidate_loaded_state_();
        return false;
    }
    std::vector<uint8_t> arsc_data = apk_.extract_entry_cached("resources.arsc");
    if (arsc_data.empty()) {
        load_error_ = "no resources.arsc in " + apk_path;
        if (!row_terminal())
            lc.fail(diagnostics::ExecutionLifecycle::RESOURCE_TABLE_DECODE,
                    load_error_);
        invalidate_loaded_state_();
        return false;
    }
    if (!arsc_.parse(arsc_data)) {
        load_error_ = "arsc parse failed: " + arsc_.last_error();
        if (!row_terminal())
            lc.fail(diagnostics::ExecutionLifecycle::RESOURCE_TABLE_DECODE,
                    load_error_);
        invalidate_loaded_state_();
        return false;
    }
    if (!row_terminal())
        lc.pass(diagnostics::ExecutionLifecycle::RESOURCE_TABLE_DECODE,
                "resources.arsc parsed (" + std::to_string(arsc_data.size()) + " bytes)");
    // F-NEW-953: ONE device identity. DeviceMetrics (the inflater's dp/sp
    // authority) must mirror the SAME surface the resource selection and the
    // frame pump use — device_config() carries --width/--height and
    // MINIANDROID_DENSITY. The old `DeviceMetrics{}` reset silently restored
    // 1080x1920 @420dpi, so a run at any other size laid out in a 1080-wide
    // space and clipped (gmdice text centred at x=540 in a 768 frame).
    metrics_ = DeviceMetrics{};
    {
        const ResTableConfig& dc = device_config();
        if (dc.screenWidth > 0) metrics_.screen_width = dc.screenWidth;
        if (dc.screenHeight > 0) metrics_.screen_height = dc.screenHeight;
        if (dc.density > 0) metrics_.density = float(dc.density) / 160.0f;
    }
    inflater_ = std::make_unique<LayoutInflater>(arsc_, apk_, apk_path_, metrics_);
    // G11 FIX-G11-001 (AOSP Factory law): a freshly created LayoutInflater
    // starts factory-less — re-apply the process-wide custom-view ctor hook
    // (AppCompatDelegateImpl.installViewFactory re-applies Factory2 on every
    // new PhoneLayoutInflater).
    apply_custom_view_ctor_hook();
    // MASTER CAMPAIGN FIX (F10): same Factory law for the real-DEX
    // onMeasure hook.
    apply_custom_view_measure_hook();
    // M3 FIX-M3-001 (§7 cross-pass geometry law): re-apply the DEX
    // superclass classifier too. apply_is_a() existed but was never wired
    // into ensure_loaded — the recreated inflater silently fell back to
    // substring classification, so the AUTHORITATIVE window measure ran
    // with a different ancestry law than the render pass
    // (headingcalculator: CalculatorDisplay extends LinearLayout measured
    // 1080x1920 via View-default in the window pass vs 1080x158 via the
    // inherited container law in the render pass — the cross-pass
    // oscillation root cause). One classification law for EVERY pass.
    apply_is_a();
    // SECONDARY CAMPAIGN V4: same Factory law for the DEX-existence hook
    // (unknown short-tag resolution).
    apply_dex_class_exists_hook();
    // F-NEW-309: same Factory law for the generateLayoutParams hook
    // (child-of-DEX-container LayoutParams generation).
    apply_generate_child_lp_hook();
    // F-NEW-339: same Factory law for the <fragment> tag hook.
    apply_fragment_tag_hook();
    loaded_ = true;
    // M26 RUNTIME-STRUCT-006: a successful load must clear a previous
    // failure — a sticky load_error_ after success would keep suppressing
    // every later per-run lifecycle outcome.
    load_error_.clear();
    std::cerr << "[U007-RES] ResourceRuntime loaded: " << apk_path
              << " named_ids=" << arsc_.stats().named_ids
              << " types=" << arsc_.stats().entries_by_type.size() << std::endl;
    return true;
}

std::string ResourceRuntime::stats_json() const {
    if (!loaded_) return "{\"loaded\":false,\"error\":\"" + load_error_ + "\"}";
    return arsc_.to_json(400);
}

// ─────────────────────────────────────────────────────────────────────────────
// VISUAL-CAMPAIGN (EXT-01 gate G49): theme → windowBackground → ARGB.
//
// AOSP chain (frameworks/base):
//   PhoneWindow.generateLayout()
//     → a.getWindowBackground from theme attribute android:windowBackground
//     → DecorView paints it behind all content.
// Manifest ground truth (aapt2 dump xmltree, EXT-01 fixture):
//   <application android:theme(0x01010000)=@0x7f060000>
//   style/AppTheme: bag { 0x01010054 (@android:windowBackground) = @color/colorPrimary }
//   @color/colorPrimary = #000000
// Attribute ids 0x01010000 (theme) / 0x01010054 (windowBackground) verified
// from the aapt2 dump above — NOT hardcoded from memory.
// ─────────────────────────────────────────────────────────────────────────────
// ── S125 FRAMEWORK-RES FILE LAW ─────────────────────────────────────────────
// AOSP law: framework-res.apk carries res/drawable + res/color FILES (theme
// windowBackground selectors, text color state lists). The committed
// framework package is table-only, so a package-0x01 reference to such a
// file previously resolved to an honest miss and the window fell back to a
// non-themed surface. This law resolves those references from the committed
// framework_res/res/ tree — the REAL files, byte-verified from the same
// framework-res.apk the table came from (reuse-first: zero invented
// constants). Selector resolution follows the StateListDrawable
// first-match law (first item whose state spec matches the default view
// state) and the item's @color reference derefs through the framework
// table (AssetManager2 ResolveAttributeReference).
std::optional<uint32_t> ResourceRuntime::resolve_framework_file_color(uint32_t resid) {
    if ((resid >> 24) != 0x01) return std::nullopt;
    ArscRouter rt = arsc_router();
    if (!rt.fw) return std::nullopt;
    auto r = rt.fw->resolve_full(resid, device_config());
    if (!r.ok || r.entry_name.empty()) return std::nullopt;
    const std::string& name = r.entry_name;

    // Same search law as ensure_framework_resources (exe-relative + cwd).
    std::vector<std::string> roots;
    if (const char* env = std::getenv("MINIANDROID_FRAMEWORK_RES_DIR"))
        roots.push_back(env);
    char exe_buf[PATH_MAX] = {0};
    ssize_t n = readlink("/proc/self/exe", exe_buf, sizeof(exe_buf) - 1);
    if (n > 0) {
        std::string exe_dir(exe_buf, (size_t)n);
        auto slash = exe_dir.rfind('/');
        if (slash != std::string::npos) exe_dir.resize(slash);
        roots.push_back(exe_dir + "/../framework_res");
        roots.push_back(exe_dir + "/framework_res");
    }
    roots.push_back("framework_res");
    roots.push_back("miniandroid/framework_res");

    static const char* kDirs[] = {"res/drawable/", "res/color/"};
    for (const auto& root : roots) {
        for (const char* dir : kDirs) {
            std::string path = root + "/" + dir + name + ".xml";
            std::ifstream f(path, std::ios::binary);
            if (!f) continue;
            std::vector<uint8_t> axml((std::istreambuf_iterator<char>(f)),
                                      std::istreambuf_iterator<char>());
            std::vector<framework::ViewNode::BgStateItem> items;
            if (!framework::parse_state_list(axml, &items)) return std::nullopt;
            // StateListDrawable first-match law with the DEFAULT view state
            // (window focused, not pressed / enabled / unselected /
            // unchecked / not activated). S127: the full tri-state law —
            // framework ColorStateLists declare window_focused/activated
            // items that the old 3-state skip mis-ordered.
            auto tri_matches = [](int req, bool cur) {
                return req < 0 || req == (cur ? 1 : 0);
            };
            // Bounded file-recursion depth for @color chains whose target
            // is itself a file-backed ColorStateList.
            std::function<std::optional<uint32_t>(uint32_t, int)> deref =
                [&](uint32_t ref, int depth) -> std::optional<uint32_t> {
                if (depth > 4) return std::nullopt;
                // F-NEW-337b (AOSP ColorStateList law): an item color may be
                // a THEME ATTRIBUTE reference (?attr/… — TypedValue
                // TYPE_ATTRIBUTE, ids 0x0101xxxx). Those resolve through the
                // THEME service, never the resource table: an attr id fed to
                // resolve_full reads the attr-DEFINITION row (an INT format
                // byte) and its data was painted as ARGB → the alpha-0
                // (0,0,16,0) face on every themed framework selector.
                if ((ref >> 16 & 0xFFFF) == 0x0101) {
                    auto ta = resolve_theme_attr_typed(apk_path_, ref, -1);
                    if (!ta) return std::nullopt;
                    if (ta->is_int()) return (uint32_t)ta->data;
                    if (ta->is_color())
                        return color_data_to_argb((uint8_t)ta->type, ta->data);
                    if (ta->is_string() &&
                        ta->string_value.rfind("res/color/", 0) == 0)
                        return resolve_apk_file_color(ta->string_value,
                                                      depth + 1);
                    return std::nullopt;   // F-NEW-336 type law: not a color
                }
                ResolutionResult r = rt.fw->resolve_full(ref, device_config());
                if (!r.ok || !r.value()) return std::nullopt;
                const ResValue& tv = *r.value();
                if (tv.is_int()) return (uint32_t)tv.data;
                if (tv.is_color())
                    return color_data_to_argb((uint8_t)tv.type, tv.data);
                if (tv.is_string() && tv.string_value.rfind("res/", 0) == 0 &&
                    !r.chain.empty()) {
                    return resolve_framework_file_color(r.chain.back().id);
                }
                return std::nullopt;
            };
            for (const auto& it : items) {
                if (!tri_matches(it.state_pressed, false) ||
                    !tri_matches(it.state_enabled, true) ||
                    !tri_matches(it.state_selected, false) ||
                    !tri_matches(it.state_checked, false) ||
                    !tri_matches(it.state_window_focused, true) ||
                    !tri_matches(it.state_activated, false) ||
                    !tri_matches(it.state_focused, false) ||
                    !tri_matches(it.state_hovered, false))
                    continue;   // requires a non-default state — not first match
                if (it.has_color && it.color != 0) return it.color;
                if (it.has_color && it.color_ref_id != 0)
                    return deref(it.color_ref_id, 0);
                if (!it.drawable_path.empty() &&
                    it.drawable_path.rfind("@color/", 0) == 0) {
                    auto id = rt.fw->find_id("", "color",
                                             it.drawable_path.substr(7));
                    if (!id) return std::nullopt;
                    auto v = rt.fw->resolve_value(*id);
                    if (v && (v->is_color() || v->is_int()))
                        return (uint32_t)v->data;
                    return std::nullopt;
                }
            }
            return std::nullopt;
        }
    }
    return std::nullopt;
}

// CONT-58 (F-NEW-336): the APP-package counterpart of
// resolve_framework_file_color. Library ColorStateList files (appcompat
// abc_* / Material mtrl_*) ship INSIDE the APK — the framework router has
// no entry for them (find_id MISS is the measured tanana face). The file
// path arrives complete ("res/color/name.xml"), so: extract the entry from
// the APK, parse the <selector>, apply the SAME default-state tri-match
// law (window_focused=true, enabled=true, pressed/selected/checked/
// activated=false), and deref in-item @color references through the APP
// table (bounded depth — mirrors the framework deref law).
std::optional<uint32_t> ResourceRuntime::resolve_apk_file_color(
        const std::string& res_path, int depth) {
    if (depth > 4) return std::nullopt;
    // Only color-list files answer the COLOR question. A res/drawable file
    // is not a ColorStateList — honest miss (the state-list bg law owns it).
    if (res_path.rfind("res/color/", 0) != 0) return std::nullopt;
    std::vector<uint8_t> axml = apk_.extract_entry_cached(res_path);
    if (axml.empty()) return std::nullopt;
    std::vector<framework::ViewNode::BgStateItem> items;
    if (!framework::parse_state_list(axml, &items) || items.empty())
        return std::nullopt;
    // Same default-state first-match law as the framework file path.
    auto tri_matches = [](int req, bool cur) {
        return req < 0 || req == (cur ? 1 : 0);
    };
    for (const auto& it : items) {
        if (!tri_matches(it.state_pressed, false) ||
            !tri_matches(it.state_enabled, true) ||
            !tri_matches(it.state_selected, false) ||
            !tri_matches(it.state_checked, false) ||
            !tri_matches(it.state_window_focused, true) ||
            !tri_matches(it.state_activated, false))
            continue;   // requires a non-default state — not first match
        if (it.has_color && it.color != 0) return it.color;
        if (it.has_color && it.color_ref_id != 0) {
            // F-NEW-337b (same AOSP law, app-package path): a THEME
            // ATTRIBUTE item color (?attr/…, 0x0101xxxx) resolves through
            // the theme service — the resource-table deref below would read
            // the attr-DEFINITION row and paint its INT data as ARGB.
            if ((it.color_ref_id >> 16 & 0xFFFF) == 0x0101) {
                auto ta = resolve_theme_attr_typed(apk_path_, it.color_ref_id, -1);
                if (!ta) return std::nullopt;
                if (ta->is_int()) return (uint32_t)ta->data;
                if (ta->is_color())
                    return color_data_to_argb((uint8_t)ta->type, ta->data);
                if (ta->is_string() &&
                    ta->string_value.rfind("res/color/", 0) == 0)
                    return resolve_apk_file_color(ta->string_value, depth + 1);
                return std::nullopt;   // F-NEW-336 type law: not a color
            }
            // In-item @color reference — APP-table terminal value (bounded).
            ResolutionResult r = arsc_.resolve_full(it.color_ref_id,
                                                    device_config());
            if (!r.ok || !r.value()) return std::nullopt;
            const ResValue& tv = *r.value();
            if (tv.is_int()) return (uint32_t)tv.data;
            if (tv.is_color())
                return color_data_to_argb((uint8_t)tv.type, tv.data);
            if (tv.is_string() && tv.string_value.rfind("res/", 0) == 0)
                return resolve_apk_file_color(tv.string_value, depth + 1);
            return std::nullopt;
        }
        return std::nullopt;
    }
    return std::nullopt;
}

// ─────────────────────────────────────────────────────────────────────────────
// Coder-3 A17 (issue #527): the dynamic-color baseline Material You palette.
// With no framework_res table in-tree (S153 purge) every android:color/system_*
// lookup nullopted → Compose Unspecified → black fills + black text over the
// black window = the all-black UI (dooz face 11a38a5a, #527 step 7). The
// baseline palette table (material_you_palette.h, 165 entries, AOSP
// android-14.0.0_r1 values + android-34 R$color IDs) answers the app's
// system_* queries exactly like a real API-34 framework table would.
// BYTE-INERT default path: a table miss returns nullopt exactly like the
// code path it falls back from — apps that never query system_* colors are
// untouched. Bounded [S156-MYCULAR] census: the #527 one-command recipe greps
// exactly 40 rows, so the census caps at 40 rows per process (env-independent;
// hits and misses both count — a MISS row is honest, never a fake pass).
namespace {
uint32_t s_mycular_rows = 0;
std::optional<uint32_t> resolve_material_you_palette(uint32_t resid) {
    auto hit = resources::material_you_palette_lookup(resid);
    if (s_mycular_rows < resources::kMaterialYouCensusCap) {
        ++s_mycular_rows;
        std::cerr << "[S156-MYCULAR] " << std::dec << s_mycular_rows
                  << " resid=0x" << std::hex << resid;
        if (hit)
            std::cerr << " -> 0x" << *hit;
        else
            std::cerr << " MISS";
        std::cerr << std::dec << std::endl;
    }
    return hit;
}
}  // namespace

std::optional<ResValue> ResourceRuntime::resolve_value_routed(
    uint32_t resid, bool deref) {
    // F-M39-905: per-hop package-routed reference walk (see header law).
    ArscRouter rt = arsc_router();
    const ArscParser* first = rt.for_id(resid);
    if (!first) return std::nullopt;
    auto rr = first->resolve(resid);
    if (!rr) return std::nullopt;
    const ArscEntry* e = rr->best_for(device_config());
    if (!e) return std::nullopt;
    if (!deref) return e->value;
    // Bounded, cycle-safe, package-routed chain walk.
    std::vector<uint32_t> visited{resid};
    std::optional<ResValue> v = e->value;
    for (int hop = 0; hop < 16; ++hop) {
        if (!v->is_reference() || v->ref_id == 0) return v;
        const uint32_t next = v->ref_id;
        if (std::find(visited.begin(), visited.end(), next) != visited.end())
            return v;   // cycle: answer the reference itself (AOSP stops)
        const ArscParser* p = rt.for_id(next);
        if (!p) return v;  // no table for that package: the reference stands
        auto nr = p->resolve(next);
        if (!nr) return v; // MISSING_REFERENCE_TARGET: reference stands
        const ArscEntry* ne = nr->best_for(device_config());
        if (!ne) return v;
        visited.push_back(next);
        v = ne->value;
    }
    return v;
}

std::optional<uint32_t> ResourceRuntime::resolve_color_reference_argb(uint32_t resid) {
    // S127: package-routed terminal-value color law (see resource_runtime.h).
    ArscRouter rt = arsc_router();
    if ((resid >> 24) == 0x01) {
        if (rt.fw) {
            ResolutionResult r = rt.fw->resolve_full(resid, device_config());
            if (r.ok && r.value()) {
                const ResValue& tv = *r.value();
                if (tv.is_string() && tv.string_value.rfind("res/", 0) == 0)
                    return resolve_framework_file_color(resid);
                if (tv.is_int()) return (uint32_t)tv.data;
                return color_data_to_argb((uint8_t)tv.type, tv.data);
            }
        }
        // A17 (#527): BOTH 0x01-package exits fall back to the baseline
        // Material You palette — the framework-table miss (or no framework
        // table at all) is exactly the failure the palette law exists for.
        return resolve_material_you_palette(resid);
    }
    ResolutionResult r = arsc_.resolve_full(resid, device_config());
    if (r.ok && r.value()) {
        const ResValue& tv = *r.value();
        if (tv.is_int()) return (uint32_t)tv.data;
        return color_data_to_argb((uint8_t)tv.type, tv.data);
    }
    return std::nullopt;
}

std::optional<uint32_t> ResourceRuntime::resolve_window_background_argb(
        const std::string& apk_path) {
    if (!ensure_loaded(apk_path)) return std::nullopt;

    // 1. Theme from the binary manifest — AOSP law (PhoneWindow.generateLayout /
    //    ActivityInfo.theme): the LAUNCHER activity's android:theme overrides
    //    the application-level theme for the launch window. S68 W2 already
    //    captures the launcher theme (mi.activity_theme_resid); it was never
    //    consulted here, so apps declaring their theme per-activity (gmdice)
    //    fell through to the no-theme fallback.
    std::vector<uint8_t> mf = apk_.extract_entry_cached("AndroidManifest.xml");
    if (mf.empty()) return std::nullopt;
    apk::ManifestReader mr;
    apk::ManifestInfo mi = mr.parse(mf);
    uint32_t theme_resid = mi.activity_theme_resid != 0
                               ? mi.activity_theme_resid
                               : mi.application_theme_resid;
    if (theme_resid == 0) return std::nullopt;

    // 2. GOLDEN-03 §8: attribute-KEY bag query through the canonical
    //    resolver — ResTable_map key 0x01010054 (android:windowBackground)
    //    with ResTable_map_entry parent-chain inheritance (cycle-safe,
    //    hop-bounded). Replaces the hand-rolled positional scan.
    //    S95: a FRAMEWORK style root (package 0x01, e.g. Theme.Material.Light
    //    = 0x01030237) never appears in the app ARSC — skip the bag query
    //    for it (a false bag hit with an unresolvable ref would nullopt the
    //    whole chain) and let the framework table answer below.
    std::optional<ResValue> wb;
    if ((theme_resid >> 24) != 0x01) {
        wb = arsc_.bag_value(theme_resid, 0x01010054, device_config());
    }
    static const bool s95_dbg = std::getenv("MINIANDROID_S95_DBG") != nullptr;
    if (s95_dbg) std::cerr << "[S95-THEME] resid=0x" << std::hex << theme_resid
                           << " bag=" << (wb.has_value() ? "hit" : "miss")
                           << std::dec << std::endl;
    if (wb) {
        // 3. GOLDEN-03 §7: follow reference hops through the canonical
        //    bounded/cycle-safe path, then decode the color via the ONE
        //    color law.
        ResValue v = *wb;
        if (std::getenv("MINIANDROID_S95_DBG"))
            std::cerr << "[S95-WINBG0] ref=" << (v.is_reference() ? 1 : 0)
                      << " type=" << (int)(uint8_t)v.type
                      << " data=0x" << std::hex << v.data << std::dec
                      << " str='" << v.string_value << "'" << std::endl;
        if (v.is_reference()) {
            // F-NEW-342: a FRAMEWORK ATTR ref (the Theme.Material
            // windowBackground form ?android:attr/colorBackground =
            // 0x01010031) has NO resource-table row — the table deref
            // fails and the whole chain nullopted to the dark default,
            // masking the themed window (OpenCalc v53: the pad's
            // borderless ImageButtons then sat on the fallback dark
            // instead of the theme's colorBackground). AOSP law:
            // Theme::ResolveAttribute — the THEME SERVICE answers attr
            // keys (the F-NEW-337b/336 law, site #4).
            const uint32_t rid = v.ref_id;
            const bool fw_attr =
                (rid >> 24) == 0x01 && ((rid >> 16) & 0xff) == 0x01;
            if (fw_attr) {
                auto ta = resolve_theme_attr_typed(apk_path, rid, -1);
                if (!ta) return std::nullopt;
                v = *ta;
                if (v.is_string() &&
                    v.string_value.rfind("res/", 0) == 0) {
                    auto c = resolve_framework_file_color(rid);
                    if (!c) c = resolve_apk_file_color(v.string_value);
                    if (!c) return std::nullopt;
                    return *c;
                }
                if (!(v.is_color() || v.is_int())) return std::nullopt;
                return color_data_to_argb((uint8_t)v.type, v.data);
            }
            ResolutionResult r = arsc_.resolve_full(v.ref_id, device_config());
            if (std::getenv("MINIANDROID_S95_DBG"))
                std::cerr << "[S95-WINBG1] deref 0x" << std::hex << v.ref_id
                          << " ok=" << (r.ok ? 1 : 0) << std::dec << std::endl;
            if (!r.ok) return std::nullopt;
            v = *r.value();
        }
        if (std::getenv("MINIANDROID_S95_DBG"))
            std::cerr << "[S95-WINBG] type=" << (int)(uint8_t)v.type
                      << " data=0x" << std::hex << v.data << std::dec
                      << " str='" << v.string_value << "'" << std::endl;
        return color_data_to_argb((uint8_t)v.type, v.data);
    }
    // 2b. S95 (L-S95-DEFTHEME-1): a theme whose bag lacks
    //     android:windowBackground (e.g. a FRAMEWORK root style like
    //     Theme.Material.Light — aapt2 does not embed framework-res in
    //     the app ARSC) inherits the framework default through the same
    //     S68 chain (flavor law: *.Light naming / framework style id).
    auto fb = resolve_theme_attr_typed(apk_path, 0x01010054, -1);
    if (s95_dbg) std::cerr << "[S95-THEME] typed fb=" << (fb.has_value() ? "hit" : "miss") << std::endl;
    if (fb.has_value()) {
        // S127 (R-NEW-423 follow-up): a REFERENCE attribute value derefs
        // through the AOSP ResolveAttributeReference law — package-routed
        // resolve_full (bounded chain walk), file-backed entries through
        // the committed framework res/ tree, terminal INT/COLOR via the
        // one color law. Previously only file references / raw constants
        // were handled and a @color reference's RAW data (e.g. 0x0106010e)
        // was painted as a color — the black Material.Light window.
        if (fb->is_reference()) {
            if ((fb->ref_id >> 24) == 0x01) {
                if (auto file_color = resolve_framework_file_color(fb->ref_id))
                    return file_color;
            }
            return resolve_color_reference_argb(fb->ref_id);
        }
        // The framework table emits INT_HEX (data IS the #AARRGGBB
        // constant — the same law everywhere an INT_HEX color resolves);
        // only literal COLOR_* types go through the named decoder.
        if (fb->is_int()) return (uint32_t)fb->data;
        return color_data_to_argb((uint8_t)fb->type, fb->data);
    }
    return std::nullopt;
}

// ── F-NEW-952 (M55): AOSP PhoneWindow.installDecor → platform ActionBar ──
//
// AOSP chain (frameworks/base core/java/com/android/internal/policy):
//   PhoneWindow.generateLayout(): if (a.getBoolean(R.styleable.Window_windowActionBar, false))
//       requestFeature(FEATURE_ACTION_BAR); DecorView.addView(mActionBar).
//   PhoneWindow.installDecor() → mDecor.setWindowTitle(getTitle())
//   ActionBarView measures with com.android.internal.R.attr.actionBarSize and
//   paints android:colorPrimary on Material (Holo: @color/action_bar_solid).
//
// Manifest ground truth used here (never guessed):
//   windowNoTitle     = 0x01010057  (theme_engine.h F-NEW-491 probe table)
//   windowActionBar   = 0x010100ab  (same table)
//   actionBarSize     = 0x010102eb  (framework_theme_attrs.h F-NEW-491 row)
//   colorPrimary      = 0x01010433  (framework_theme_attrs.h row)
//   textColorPrimary  = 0x01010036  (AOSP public-final; ink of the bar title)
// Absent windowActionBar ⇒ the theme keeps the platform default (true); a
// NoTitleBar / NoActionBar theme answers false and the decor stays bare.
ResourceRuntime::DecorActionBar ResourceRuntime::resolve_decor_action_bar(
        const std::string& apk_path) {
    DecorActionBar ab;
    if (!ensure_loaded(apk_path)) return ab;
    std::vector<uint8_t> mf = apk_.extract_entry_cached("AndroidManifest.xml");
    if (mf.empty()) return ab;
    apk::ManifestReader mr;
    apk::ManifestInfo mi = mr.parse(mf);
    const uint32_t theme_resid = mi.activity_theme_resid != 0
                                     ? mi.activity_theme_resid
                                     : mi.application_theme_resid;
    if (theme_resid == 0) return ab;

    // Theme flavor from the window background luminance (AOSP picks the
    // dark/light framework table row by the theme family, not by name
    // string). A dark window ⇒ Theme.Material/Holo dark ⇒ dark row.
    int flavor_hint = -1;
    if (auto wb = resolve_window_background_argb(apk_path)) {
        const int lum = (int)((((*wb >> 16) & 0xFF) * 299 +
                               ((*wb >> 8) & 0xFF) * 587 +
                               (*wb & 0xFF) * 114) / 1000);
        flavor_hint = lum < 128 ? 0 : 1;
    }

    auto attr_bool = [&](uint32_t key) -> std::optional<bool> {
        auto v = resolve_theme_attr_typed(apk_path, key, flavor_hint);
        if (!v) return std::nullopt;
        if (v->is_bool() || v->is_int()) return v->data != 0;
        return std::nullopt;
    };
    if (auto nt = attr_bool(0x01010057u); nt && *nt) return ab;   // windowNoTitle
    if (auto wa = attr_bool(0x010100abu); wa && !*wa) return ab;  // windowActionBar=false

    // actionBarSize: Material declares @dimen/action_bar_default_height_material
    // = 56dp; the framework table row carries the same complex word.
    int h_px = (int)std::lround(56.0f * metrics().density);
    if (auto sv = resolve_theme_attr_typed(apk_path, 0x010102ebu, flavor_hint)) {
        const float v = sv->is_dimension() ? sv->dim_value
                                          : complex_to_float(sv->data);
        const uint8_t unit = sv->is_dimension() ? sv->dim_unit
                                                : (uint8_t)(sv->data & 0xFu);
        if (v > 0.0f) {
            if (unit == 0)      h_px = (int)std::lround(v);                       // px
            else if (unit == 2) h_px = (int)std::lround(v * metrics().density *
                                                       metrics().scale_fonts);    // sp
            else                h_px = (int)std::lround(v * metrics().density);    // dp/pt/in/mm
        }
    }
    if (h_px <= 0 || h_px > metrics().screen_height / 3) return ab;

    auto resolve_argb = [&](uint32_t key) -> std::optional<uint32_t> {
        auto v = resolve_theme_attr_typed(apk_path, key, flavor_hint);
        if (!v) return std::nullopt;
        if (v->is_reference()) {
            if ((v->ref_id >> 24) == 0x01) {
                if (auto fc = resolve_framework_file_color(v->ref_id)) return fc;
            }
            return resolve_color_reference_argb(v->ref_id);
        }
        if (v->is_int()) return (uint32_t)v->data;
        if (v->is_color()) return color_data_to_argb((uint8_t)v->type, v->data);
        return std::nullopt;
    };

    // Material themes declare colorPrimary in the APP theme bag; Holo /
    // DeviceDefault themes do not (the attr is API 21+). AOSP law for the
    // Holo bar is @color/action_bar_solid (colors_holo.xml / device
    // defaults): #ff303030 dark, #ffdddddd light — the theme family's own
    // values, not invented. Family comes from the theme entry name
    // (Theme.DeviceDefault.Light etc.).
    bool theme_light = false;
    if (auto tr = arsc_.resolve_full(theme_resid, device_config()); tr.ok) {
        theme_light = tr.entry_name.find("Light") != std::string::npos;
    }
    const bool material_theme =
        arsc_.bag_value(theme_resid, 0x01010433u, device_config()).has_value();
    uint32_t color = material_theme
                         ? resolve_argb(0x01010433u).value_or(
                               theme_light ? 0xFFF5F5F5u : 0xFF212121u)
                         : (theme_light ? 0xFFDDDDDDu : 0xFF303030u);
    uint32_t ink = 0;
    if (auto t = resolve_argb(0x01010036u)) ink = *t;                  // textColorPrimary
    if (!material_theme)  // Holo bar ink follows the bar's own family
        ink = theme_light ? 0xFF000000u : 0xFFFFFFFFu;
    if (ink == 0) {
        const int lum = (int)((((color >> 16) & 0xFF) * 299 +
                               ((color >> 8) & 0xFF) * 587 +
                               (color & 0xFF) * 114) / 1000);
        ink = lum > 150 ? 0xFF000000u : 0xFFFFFFFFu;
    }

    ab.present = true;
    ab.height_px = h_px;
    ab.color_argb = color;
    ab.text_argb = ink;
    const std::string& cls = mi.main_activity_full.empty() ? mi.main_activity
                                                           : mi.main_activity_full;
    ab.title = cls.empty() ? std::string() : resolve_activity_label(apk_path, cls);
    return ab;
}

// F-093 (R-NEW-326, S25): theme attribute resolution — see resource_runtime.h.
// S124 LAW UPGRADE: the old body resolved against the APPLICATION theme only
// (a single bag_value). Every obtainStyledAttributes consumer (the F-NEW-175
// shadow) runs under an ACTIVITY context whose theme chain is activity >
// application — so this service now delegates to resolve_theme_attr_typed:
// overlays → base Theme object → framework default table (the AOSP
// ContextThemeWrapper chain), keeping the "raw reference still meaningful"
// contract for unresolvable refs.
std::optional<ResValue> ResourceRuntime::resolve_theme_attr_value(
        const std::string& apk_path, uint32_t attr_key) {
    static const bool f93_diag = std::getenv("MINIANDROID_F093_DIAG") != nullptr;
    auto out = resolve_theme_attr_typed(apk_path, attr_key, -1);
    if (f93_diag)
        std::cerr << "[F093-DIAG] S124 engine path attr=0x" << std::hex
                  << attr_key << std::dec
                  << " hit=" << (out ? "YES" : "no") << std::endl;
    return out;
}

// ─────────────────────────────────────────────────────────────────────────
// F-NEW-327 (CONT-55): the AOSP AttributeResolution DEF-STYLE stages —
// see resource_runtime.h for the law. Bounded diagnostics (F327) expose
// which stage answered for which attr; zero behavior beyond the new stages
// (the XML and theme stages keep their existing code paths untouched).
// ─────────────────────────────────────────────────────────────────────────
std::optional<ResValue> ResourceRuntime::resolve_def_style_attr_value(
        const std::string& apk_path, uint32_t attr_id,
        int32_t def_style_attr, int32_t def_style_res,
        int32_t xml_style_resid, uint32_t* f900_raw_ref) {
    if (!ensure_loaded(apk_path)) return std::nullopt;
    static const bool f327_diag =
        std::getenv("MINIANDROID_F327_DIAG") != nullptr;
    ResTableConfig dev = device_config();
    ArscRouter rt = arsc_router();

    // AOSP ResolveAttributeReference law: a REFERENCE-typed value resolves
    // to the referenced entry's TERMINAL table value, package-routed
    // (app ARSC first, then the framework table for 0x01xxxxxx ids).
    auto deref = [&](const ResValue& v) -> std::optional<ResValue> {
        if (v.type != DataType::REFERENCE &&
            v.type != DataType::DYNAMIC_REFERENCE)
            return v;
        uint32_t rid = (uint32_t)v.data;
        if (rid == 0) return std::nullopt;
        if ((rid >> 24) == 0x01) {
            if (!rt.fw) return std::nullopt;
            ResolutionResult r = rt.fw->resolve_full(rid, dev);
            if (r.ok && r.value()) return *r.value();
            return std::nullopt;
        }
        ResolutionResult r = arsc_.resolve_full(rid, dev);
        if (r.ok && r.value()) return *r.value();
        return std::nullopt;
    };

    // Style-bag probe helper: bag_value walks the ResTable_map_entry parent
    // chain (style inheritance), then the terminal REFERENCE derefs.
    auto style_probe = [&](uint32_t style_resid,
                           const char* stage) -> std::optional<ResValue> {
        if (style_resid == 0) return std::nullopt;
        auto bv = arsc_.bag_value(style_resid, attr_id, dev);
        // F-NEW-900: capture the bag's ORIGINAL reference (pre-deref) —
        // the raw resource id getResourceId must answer.
        if (f900_raw_ref != nullptr &&
            (bv->type == DataType::REFERENCE ||
             bv->type == DataType::DYNAMIC_REFERENCE) &&
            bv->data != 0) {
            *f900_raw_ref = bv->data;
        }
        if (!bv) {
            if (f327_diag)
                std::cerr << "[F-NEW-327] " << stage << " style=0x"
                          << std::hex << style_resid << std::dec
                          << " attr=0x" << std::hex << attr_id << std::dec
                          << " bag=MISS" << std::endl;
            return std::nullopt;
        }
        auto out = deref(*bv);
        if (f327_diag)
            std::cerr << "[F-NEW-327] " << stage << " style=0x"
                      << std::hex << style_resid << std::dec
                      << " attr=0x" << std::hex << attr_id << std::dec
                      << " hit=" << (out ? "YES" : "no") << std::endl;
        return out;
    };

    // (2) the tag XML's own style= reference (AOSP stage 2).
    if (xml_style_resid != 0) {
        if (auto v = style_probe((uint32_t)xml_style_resid, "xml-style"))
            return v;
    }
    // (3) defStyleAttr — the theme's style reference (AOSP stage 3): the
    // theme table stores navigationViewStyle → @style/...; the theme attr
    // service answers the reference (raw REFERENCE stays meaningful per
    // the S124 contract), and the style bag walk takes it from there.
    if (def_style_attr != 0) {
        uint32_t style_resid = 0;
        if (auto tref =
                resolve_theme_attr_typed(apk_path, (uint32_t)def_style_attr, -1)) {
            if (tref->type == DataType::REFERENCE ||
                tref->type == DataType::DYNAMIC_REFERENCE) {
                style_resid = (uint32_t)tref->data;
            } else if (tref->is_int() && tref->data != 0 &&
                       ((uint32_t)tref->data >> 24) == 0x7f) {
                // some merged tables inline the style id as a plain int
                style_resid = (uint32_t)tref->data;
            }
        }
        if (style_resid != 0) {
            if (auto v = style_probe(style_resid, "defStyleAttr"))
                return v;
        }
    }
    // (4) defStyleRes — the explicit style resource (AOSP stage 4).
    if (def_style_res != 0) {
        if (auto v = style_probe((uint32_t)def_style_res, "defStyleRes"))
            return v;
    }
    return std::nullopt;
}

// ─────────────────────────────────────────────────────────────────────────
// S68 W2 (A1/A10): ?attr resolution service (see resource_runtime.h law).
// ─────────────────────────────────────────────────────────────────────────
ResourceRuntime::LaunchTheme ResourceRuntime::resolve_launch_theme(
        const std::string& apk_path) {
    LaunchTheme out;
    if (!ensure_loaded(apk_path)) return out;

    uint32_t theme_resid = 0;
    std::string theme_ref;
    std::vector<uint8_t> mf = apk_.extract_entry_cached("AndroidManifest.xml");
    if (mf.empty()) return out;
    apk::ManifestReader mr;
    apk::ManifestInfo mi = mr.parse(mf);
    // AOSP ActivityInfo.theme law: the ACTIVITY theme overrides the
    // application theme for the launch window.
    if (mi.activity_theme_resid != 0) theme_resid = mi.activity_theme_resid;
    else if (mi.application_theme_resid != 0) theme_resid = mi.application_theme_resid;
    else {
        // F-094 law: plain-text manifests carry android:theme as a
        // reference string — resolve through the canonical ARSC find_id.
        theme_ref = !mi.activity_theme_ref.empty() ? mi.activity_theme_ref
                                                   : mi.application_theme_ref;
        std::string ref = theme_ref;
        if (ref.rfind("@", 0) == 0) ref.erase(0, 1);
        std::string type = "style", name = ref;
        size_t slash = ref.find('/');
        if (slash != std::string::npos) {
            type = ref.substr(0, slash);
            name = ref.substr(slash + 1);
        }
        if (type.rfind("android:", 0) == 0) type.erase(0, 8);
        if (auto id = arsc_.find_id(mi.package_name, type, name))
            theme_resid = *id;
    }
    if (theme_resid == 0) return out;
    out.resid = theme_resid;

    // Flavor law: walk the theme style NAME + parent chain; the framework's
    // *.Light convention decides dark vs light (generic, never app-specific).
    // Framework style ids (0x0103xxxx) do not resolve through the app ARSC
    // (aapt2 does not embed framework-res) — the walk consults the AOSP
    // public.xml style-id law for the framework theme roots.
    //
    // ── S164 D3 (COMPOSITE train): the 6-entry roots table dead-ended on
    // the NoActionBar/Dialog VARIANTS — dooz v23's Theme.Dooz parent IS
    // 0x01030241 (Theme.Material.Light.NoActionBar, verified against the
    // AOSP public.xml table this session) and the unknown id left
    // flavor=dark → windowBackground #303030 under an app that paints
    // black-family content (2124 setColor rows, zero white) → the uniform
    // dark cover. The table now carries the FULL AOSP variant families as
    // (lo, hi, light) ranges — data straight from
    // aosp-mirror/platform_frameworks_base core/res/res/values/public.xml:
    //   Theme.Material        0x01030224..0x01030236  dark
    //   Theme.Material.Light  0x01030237..0x01030246  light
    //   Theme.DeviceDefault         0x01030128..0x0103012a  dark
    //   Theme.DeviceDefault.Light   0x0103012b..0x0103012d  light
    //   Theme.DeviceDefault.Dialog        0x0103012e..0x01030131  dark
    //   Theme.DeviceDefault.Light.Dialog  0x01030132..0x01030135  light
    //   Theme.DeviceDefault.DialogWhenLarge          0x01030136..0x01030137 dark
    //   Theme.DeviceDefault.Light.DialogWhenLarge    0x01030138..0x01030139 light
    //   Theme.DeviceDefault (Panel/Wallpaper/InputMethod/DarkActionBar)
    //                                0x0103013a..0x0103013f mixed → per-id
    //   Theme.Holo         0x0103006b..0x0103006d  dark
    //   Theme.Holo.Light   0x0103006e..0x01030076  light (Light.Dialog family)
    // The name-based "Light" substring law below stays as the catch-all.
    static const struct { uint32_t lo, hi; bool light; } FRAMEWORK_THEME_RANGES[] = {
        {0x01030224u, 0x01030236u, false},  // Theme.Material family
        {0x01030237u, 0x01030246u, true},   // Theme.Material.Light family
        {0x01030128u, 0x0103012au, false},  // DeviceDefault roots
        {0x0103012bu, 0x0103012du, true},   // DeviceDefault.Light roots
        {0x0103012eu, 0x01030131u, false},  // DeviceDefault.Dialog family
        {0x01030132u, 0x01030135u, true},   // DeviceDefault.Light.Dialog
        {0x01030136u, 0x01030137u, false},  // DeviceDefault.DialogWhenLarge
        {0x01030138u, 0x01030139u, true},   // ..Light.DialogWhenLarge
        {0x0103013cu, 0x0103013du, false},  // DeviceDefault.Wallpaper
        {0x0103013fu, 0x0103013fu, true},   // DeviceDefault.Light.DarkActionBar
        {0x0103006bu, 0x0103006du, false},  // Theme.Holo family
        {0x0103006eu, 0x01030076u, true},   // Theme.Holo.Light family
    };
    uint32_t cur = theme_resid;
    for (int hop = 0; hop < 8 && cur != 0; hop++) {
        bool resolved_framework = false;
        // S164 D3 diag: the flavor walk's every hop (env-gated) — without
        // it the dead-end parent id was invisible and the dark default won.
        static const bool s164_flavor_diag =
            std::getenv("MINIANDROID_FLAVOR_DIAG") != nullptr;
        for (const auto& ft : FRAMEWORK_THEME_RANGES) {
            if (cur >= ft.lo && cur <= ft.hi) {
                out.flavor = ft.light ? 1 : 0;
                resolved_framework = true;
                break;
            }
        }
        if (s164_flavor_diag)
            std::cerr << "[FLAVOR-WALK] hop=" << hop
                      << " resid=0x" << std::hex << cur << std::dec
                      << " framework_hit=" << (resolved_framework ? 1 : 0)
                      << " flavor_so_far=" << out.flavor << std::endl;
        if (resolved_framework) break;
        auto e = arsc_.resolve(cur);
        if (!e) break;
        if (e->name.find("Light") != std::string::npos) { out.flavor = 1; break; }
        const ArscEntry* best = e->best();
        cur = best ? best->bag_parent : 0;
    }
    out.valid = true;
    return out;
}

// ── CONT-68 (F-NEW-366): the ACTIVE ACTIVITY theme state ────────────────
// AOSP law chain (all verified from exact sources this wave):
//   * ActivityInfo.getThemeResource() = activity android:theme, else the
//     <application android:theme> (android.content.pm.ActivityInfo).
//   * framework ContextThemeWrapper.initializeTheme(): the activity's
//     theme OBJECT is FRESH per activity — newTheme() + setTo(base theme
//     when one exists) + onApplyThemeResource → applyStyle(resid,
//     force=true). The engine has no outer platform theme to clone here
//     (the activity base is a bare context), so the fresh theme carries
//     exactly the effective resid's own parent-chain bag — the same state
//     a real device serves for an activity without an outer themed wrapper.
//   * AppCompat 1.4.2 attachBaseContext2 then wraps the activity in
//     ContextThemeWrapper(R.style.Theme_AppCompat_Empty) whose
//     initializeTheme CLONES the base (activity) theme via Theme.setTo and
//     applies Empty (size-0, parentless) on top — the activity bag survives
//     intact (androidx.appcompat.view.ContextThemeWrapper.java +
//     ResourcesCompat$ThemeCompat.rebase semantics).
// A fresh Theme per activity (not an overlay on the previous activity's
// theme) is what makes the appcompat ContextThemeWrapper clone law and the
// sequential-app isolation requirement hold: nothing from a previous
// activity's theme leaks into the next one.
// ── F-C4-565 (W4): the <application android:theme> resid of the loaded
// APK — the base authority of AOSP ActivityInfo.getThemeResource() and the
// SEED of the ContextThemeWrapper.initializeTheme clone law below. Parsed
// once per APK (manifest extract + ARSC find_id for the F-094 string-ref
// form) and cached.
uint32_t ResourceRuntime::application_theme_resid() {
    if (app_theme_resid_ready_) return app_theme_resid_cache_;
    app_theme_resid_ready_ = true;
    app_theme_resid_cache_ = 0;
    if (!ensure_loaded(apk_path_)) return 0;
    std::vector<uint8_t> mf = apk_.extract_entry_cached("AndroidManifest.xml");
    if (mf.empty()) return 0;
    apk::ManifestReader mr;
    apk::ManifestInfo mi = mr.parse(mf);
    uint32_t resid = mi.application_theme_resid;
    if (resid == 0 && !mi.application_theme_ref.empty()) {
        // F-094 law: "@style/Name" → ARSC find_id (same walk as
        // resolve_launch_theme / resolve_activity_theme).
        std::string ref = mi.application_theme_ref;
        if (ref.rfind("@", 0) == 0) ref.erase(0, 1);
        std::string type = "style", name = ref;
        size_t slash = ref.find('/');
        if (slash != std::string::npos) {
            type = ref.substr(0, slash);
            name = ref.substr(slash + 1);
        }
        if (type.rfind("android:", 0) == 0) type.erase(0, 8);
        if (auto id = arsc_.find_id(mi.package_name, type, name)) resid = *id;
    }
    app_theme_resid_cache_ = resid;
    return resid;
}

void ResourceRuntime::set_activity_theme(uint32_t resid) {
    static const bool diag = std::getenv("MINIANDROID_F366_DIAG") != nullptr;
    // ── F-C4-565 (W4): AOSP ContextThemeWrapper.initializeTheme CLONE law.
    // Upstream (frameworks/base core/java/android/view/ContextThemeWrapper
    // .java, android-14.0.0_r2 L206-217):
    //
    //   private void initializeTheme() {
    //       final boolean first = mTheme == null;
    //       if (first) {
    //           mTheme = getResources().newTheme();
    //           final Resources.Theme theme = getBaseContext().getTheme();
    //           if (theme != null) {
    //               mTheme.setTo(theme);          ← the BASE theme is CLONED
    //           }
    //       }
    //       onApplyThemeResource(mTheme, mThemeResource, first);
    //   }
    //   protected void onApplyThemeResource(...) { theme.applyStyle(resId, true); }
    //
    // The activity's base ContextImpl serves the APPLICATION theme (the
    // manifest <application android:theme> — ActivityThread/ContextImpl
    // initializeTheme law), so a device activity's theme state STARTS as
    // the full application-theme bag and the activity style overlays it
    // with force=true. The engine previously built the fresh activity theme
    // from the activity resid's own parent chain ONLY ("no outer platform
    // theme to clone" — true only for bare contexts), which stripped every
    // application-theme attr. Measured kill (4APP4 Tusky v33.1): MainActivity
    // theme SplashTheme (chain: core-splashscreen styles → framework
    // Theme.Material.Light.NoActionBar — NO AppCompat attrs) left
    // AppCompatDelegateImpl.createSubDecor's windowActionBar presence check
    // (obfuscated k/z.A pc=722) unanswered → the "You need to use a
    // Theme.AppCompat theme" ISE at every launch, while Tusky's manifest
    // application theme = Theme.Material3.DayNight.NoActionBar
    // (TuskyBaseTheme → full AppCompat chain) answers it on every device.
    // Law: seed the fresh activity theme with the APPLICATION theme bag
    // first (the setTo clone), then applyStyle(activity resid, force=true).
    //
    // AOSP ActivityInfo.getThemeResource(): resid 0 (no activity override)
    // means the APPLICATION theme IS the activity theme — resolve it here so
    // every call site with a raw activity resid gets the same law.
    if (resid == 0) resid = application_theme_resid();
    // AOSP identity law: EVERY activity owns a FRESH Resources.Theme object
    // (framework ContextThemeWrapper.initializeTheme: newTheme + setTo) and
    // a fresh applyStyle state — Theme.applyStyle state is PER-THEME-OBJECT,
    // never process-wide (TspProbe F7: MainActivity's applyStyle overlays
    // leaked into SecondActivity through the shared record; on a device the
    // second activity's theme never saw them). The per-apk applied-styles
    // record is this engine's model of that per-theme state, so an activity
    // theme bind resets it — the appcompat Empty apply re-records during the
    // new activity's own attachBaseContext2 chain. No short-circuit on an
    // unchanged resid: a new activity instance means a new theme object.
    activity_theme_ = Theme{};   // AOSP initializeTheme: FRESH theme object
    activity_theme_resid_ = resid;
    activity_theme_valid_ = resid != 0;
    applied_theme_style_records_.clear();
    applied_theme_styles_.clear();
    if (activity_theme_valid_) {
        // setTo(base) clone: the application theme seeds the bag first.
        // (Same-resid short-circuit is safe: force-apply is idempotent.)
        const uint32_t seed = application_theme_resid();
        const bool seeded = seed != 0 && seed != resid;
        if (seeded) {
            activity_theme_.apply_style(arsc_router(), device_config(), seed,
                                        /*force=*/true);
        }
        activity_theme_.apply_style(arsc_router(), device_config(), resid,
                                    /*force=*/true);
        if (diag)
            std::cerr << "[F565-CLONE] activity resid=0x" << std::hex << resid
                      << std::dec << " seed(app-theme)=0x" << std::hex << seed
                      << std::dec << (seeded ? " SEEDED" : "")
                      << " keys=" << activity_theme_.size() << std::endl;
    }
    if (diag)
        std::cerr << "[F366-ACTIVITY-THEME] set resid=0x" << std::hex << resid
                  << std::dec << " valid=" << activity_theme_valid_
                  << " keys=" << activity_theme_.size()
                  << " (record reset — fresh per-activity theme object)"
                  << std::endl;
}

// AOSP ActivityInfo.getThemeResource(): the activity's own android:theme
// wins; without one the <application android:theme> applies. F-094: the
// plain-text manifest form carries "@style/Name" reference strings —
// resolved through the ARSC find_id law at use time (the parser has no
// ARSC access). Matching accepts the descriptor form (Lcom/x/Y;), the
// dotted full form (com.x.Y) and the short form (.Y) the manifest may
// store, mirroring the main-activity matching conventions.
uint32_t ResourceRuntime::resolve_activity_theme(
        const std::string& apk_path, const std::string& activity_class) {
    if (!ensure_loaded(apk_path)) return 0;
    std::vector<uint8_t> mf = apk_.extract_entry_cached("AndroidManifest.xml");
    if (mf.empty()) return 0;
    apk::ManifestReader mr;
    apk::ManifestInfo mi = mr.parse(mf);

    // Normalize the incoming class to its dotted full name.
    std::string want = activity_class;
    if (!want.empty() && want[0] == 'L' && want.back() == ';') {
        want = want.substr(1, want.size() - 2);
        for (auto& c : want)
            if (c == '/') c = '.';
    }
    // The manifest stores names relative to the package (".MainActivity").
    std::string want_short;
    {
        size_t last_dot = want.rfind('.');
        want_short = last_dot == std::string::npos ? want
                                                   : want.substr(last_dot);
        if (!want_short.empty() && want_short[0] == '.') want_short.erase(0, 1);
    }
    const apk::ManifestInfo::ActivityInfo* hit = nullptr;
    for (const auto& act : mi.activities) {
        std::string nm = act.name;
        std::string full = nm;
        if (!full.empty() && full[0] == '.')
            full = mi.package_name + full;
        else if (!full.empty() && full.find('.') == std::string::npos)
            full = mi.package_name + "." + full;
        if (full == want || nm == want) {
            hit = &act;
            break;
        }
    }
    // activity-alias note: when the launcher is an <activity-alias>, the
    // launched class IS the alias's targetActivity — the target's own
    // ActivityInfo record (with its theme) is matched by the loops above.
    if (!hit) {
        // Fall back to short-name matching (".MainActivity" vs descriptor).
        for (const auto& act : mi.activities) {
            std::string nm = act.name;
            if (nm.rfind('.') != std::string::npos &&
                nm.substr(nm.rfind('.') + 1) == want_short) {
                hit = &act;
                break;
            }
        }
    }
    if (!hit) return 0;

    uint32_t resid = hit->theme_resid;
    if (resid == 0 && !hit->theme_ref.empty()) {
        // F-094 law: "@style/AppTheme.NoActionBar" → ARSC find_id.
        std::string ref = hit->theme_ref;
        if (ref.rfind("@", 0) == 0) ref.erase(0, 1);
        std::string type = "style", name = ref;
        size_t slash = ref.find('/');
        if (slash != std::string::npos) {
            type = ref.substr(0, slash);
            name = ref.substr(slash + 1);
        }
        if (type.rfind("android:", 0) == 0) type.erase(0, 8);
        if (auto id = arsc_.find_id(mi.package_name, type, name)) resid = *id;
    }
    if (resid == 0) resid = mi.application_theme_resid;
    return resid;
}

// F-NEW-875 (S39, #599): AOSP ActivityInfo.loadLabel for one activity —
// the ActivityThread.performLaunchActivity title source. Mirrors the
// resolve_activity_theme matching conventions (descriptor/dotted/short
// forms), then applies the loadLabel resolution order: the component's
// own nonLocalizedLabel literal → labelRes through the ARSC → the
// plain-text label_ref (find_id, the F-094 pattern) → the application
// label (label literal → application_label_resid through the ARSC →
// label_ref form). "" = honest miss, never invented.
std::string ResourceRuntime::resolve_activity_label(
        const std::string& apk_path, const std::string& activity_class) {
    if (!ensure_loaded(apk_path)) return std::string();
    std::vector<uint8_t> mf = apk_.extract_entry_cached("AndroidManifest.xml");
    if (mf.empty()) return std::string();
    apk::ManifestReader mr;
    apk::ManifestInfo mi = mr.parse(mf);

    std::string want = activity_class;
    if (!want.empty() && want[0] == 'L' && want.back() == ';') {
        want = want.substr(1, want.size() - 2);
        for (auto& c : want)
            if (c == '/') c = '.';
    }
    std::string want_short;
    {
        size_t last_dot = want.rfind('.');
        want_short = last_dot == std::string::npos ? want
                                                   : want.substr(last_dot);
        if (!want_short.empty() && want_short[0] == '.') want_short.erase(0, 1);
    }
    const apk::ManifestInfo::ActivityInfo* hit = nullptr;
    for (const auto& act : mi.activities) {
        std::string nm = act.name;
        std::string full = nm;
        if (!full.empty() && full[0] == '.')
            full = mi.package_name + full;
        else if (!full.empty() && full.find('.') == std::string::npos)
            full = mi.package_name + "." + full;
        if (full == want || nm == want) {
            hit = &act;
            break;
        }
    }
    if (!hit) {
        for (const auto& act : mi.activities) {
            std::string nm = act.name;
            if (nm.rfind('.') != std::string::npos &&
                nm.substr(nm.rfind('.') + 1) == want_short) {
                hit = &act;
                break;
            }
        }
    }

    // The component's own label chain.
    if (hit) {
        if (!hit->non_localized_label.empty()) return hit->non_localized_label;
        if (hit->label_resid != 0) {
            auto s = arsc_.resolve_string(hit->label_resid);
            if (s.has_value() && !s->empty()) return *s;
        }
        if (!hit->label_ref.empty()) {
            std::string ref = hit->label_ref;
            if (ref.rfind("@", 0) == 0) ref.erase(0, 1);
            std::string type = "string", name = ref;
            size_t slash = ref.find('/');
            if (slash != std::string::npos) {
                type = ref.substr(0, slash);
                name = ref.substr(slash + 1);
            }
            if (type.rfind("android:", 0) == 0) type.erase(0, 8);
            if (auto id = arsc_.find_id(mi.package_name, type, name)) {
                auto s = arsc_.resolve_string(*id);
                if (s.has_value() && !s->empty()) return *s;
            }
        }
    }

    // The application-label fallback (the loadLabel law tail).
    if (!mi.application_label.empty()) return mi.application_label;
    if (mi.application_label_resid != 0) {
        auto s = arsc_.resolve_string(mi.application_label_resid);
        if (s.has_value() && !s->empty()) return *s;
    }
    return std::string();
}

// CONT-68: shared post-hit conversion for theme attr answers (was inline in
// resolve_theme_attr_typed's base-theme branch; the active-activity-theme
// authority #1 path reuses it verbatim so both authorities convert values
// identically). Contains the CONT-58 ATTRRAW diagnostic and the S127
// framework + app-package ColorStateList/drawable-file laws.
std::optional<ResValue> ResourceRuntime::finish_theme_attr_value(
        const std::string& apk_path, uint32_t attr_key, const ResValue& raw) {
    ResValue v = raw;
    // CONT-58 decode diagnostic (generic, env-gated, read-only): the raw
    // typed attr answer — type/data/string_value — for painted-color
    // root-cause work (the 0x61 STRING-type textColorPrimary case).
    if (std::getenv("MINIANDROID_THEME_ATTR_DIAG"))
        std::cerr << "[S124-ATTRRAW] attr=0x" << std::hex << attr_key
                  << std::dec << " type=" << (int)(uint8_t)v.type
                  << " data=0x" << std::hex << (uint32_t)v.data
                  << std::dec << " str='" << v.string_value << "'"
                  << std::endl;

    // S127 ColorStateList/DRAWABLE FILE LAW (AOSP ResourcesImpl
    // .loadColorStateList / loadDrawable): framework color/drawable
    // entries are FILE-BACKED — the entry value is a STRING carrying
    // the res/ path (aapt2 file-reference law; e.g. Theme.Light
    // textColorPrimary = @color/primary_text_light whose table value
    // is "res/color/primary_text_light.xml"). Consumers need the
    // COLOR, so the attr service loads the XML from the committed
    // framework_res/res tree (FILE_MANIFEST.txt, byte-verified from
    // the same framework-res.apk as the table) and converts it
    // through the StateListDrawable/ColorStateList default-state law.
    // Conversion happens ONLY when the file parses and yields a
    // color; otherwise the raw value returns untouched (honest).
    if (v.is_string() && v.string_value.rfind("res/", 0) == 0) {
        static const bool csl_diag = std::getenv("MINIANDROID_CSL_DIAG") != nullptr;
        if (csl_diag)
            std::cerr << "[S127-CSL] attr file value '" << v.string_value
                      << "'" << std::endl;
        size_t slash = v.string_value.find('/', 4);
        size_t dot = v.string_value.rfind('.');
        if (slash != std::string::npos && dot != std::string::npos && dot > slash) {
            std::string dir = v.string_value.substr(4, slash - 4);   // color | drawable
            std::string name = v.string_value.substr(slash + 1, dot - slash - 1);
            ArscRouter rt = arsc_router();
            if (rt.fw) {
                auto fid = rt.fw->find_id("", dir, name);
                if (csl_diag)
                    std::cerr << "[S127-CSL] find_id " << dir << "/" << name
                              << " -> " << (fid ? "HIT" : "MISS") << std::endl;
                if (fid) {
                    auto col = resolve_framework_file_color(*fid);
                    if (csl_diag)
                        std::cerr << "[S127-CSL] file_color="
                                  << (col ? "HIT" : "MISS") << std::endl;
                    if (col) {
                        ResValue out;
                        out.type = DataType::INT_HEX;
                        out.data = (int32_t)*col;
                        return out;
                    }
                }
            }
            // CONT-58 (F-NEW-336) APP-PACKAGE FILE LAW: library color
            // files (appcompat abc_* / Material mtrl_*) are entries of
            // the APP package — the framework router legitimately has
            // no row for them. When the file value is a res/color/…
            // path, resolve it FROM THE APK (extract + parse_state_list
            // + default-state tri-match). AOSP ResourcesImpl
            // .loadColorStateList is package-routed the same way.
            if (v.string_value.rfind("res/color/", 0) == 0) {
                auto col = resolve_apk_file_color(v.string_value);
                if (csl_diag)
                    std::cerr << "[S127-CSL] apk_file_color="
                              << (col ? "HIT" : "MISS") << std::endl;
                if (col) {
                    ResValue out;
                    out.type = DataType::INT_HEX;
                    out.data = (int32_t)*col;
                    return out;
                }
            }
        }
    }
    (void)apk_path;
    return v;
}

std::optional<ResValue> ResourceRuntime::resolve_theme_attr_typed(
        const std::string& apk_path, uint32_t attr_key, int flavor_hint) {
    if (!ensure_loaded(apk_path)) return std::nullopt;

    // S124 THEME-BASE — the original-framework resolution order (fetched
    // AOSP libs/androidfw/AttributeResolution.cpp ApplyStyle + AssetManager2
    // Theme): (a) android:theme subtree overlays (ThemeOverlay law, newest
    // first), (b) the base Theme object (activity > application, attr-hop
    // + reference deref per Theme::GetAttribute / ResolveAttributeReference,
    // package-routed into framework-res), then (c) the generated framework
    // default table.
    // CONT-68 (F-NEW-366): the ACTIVE ACTIVITY theme is authority #1 (AOSP
    // ContextThemeWrapper.initializeTheme + AppCompat 1.4.2 attachBaseContext2
    // clone law — see the header comment). The launch/base theme remains the
    // fallback so every pre-existing resolution surface keeps its answers.
    // CONT-68 (probe F6c): a force=true applied style OVERWRITES the theme
    // bag (AOSP Theme.applyStyle merges onto the CURRENT state — the theme
    // bag is the starting state, each force=true apply replaces values it
    // carries). The appcompat Empty apply (force=true, size-0 bag) is a
    // no-op by construction, so this precedence never disturbs that chain.
    if (!applied_theme_style_records_.empty()) {
        ResTableConfig dev = device_config();
        for (auto it = applied_theme_style_records_.rbegin();
             it != applied_theme_style_records_.rend(); ++it) {
            if (!it->force) continue;
            if (auto bv = arsc_.bag_value(it->resid, attr_key, dev)) {
                if (std::getenv("MINIANDROID_F093_DIAG"))
                    std::cerr << "[F364-APPLIED] style=0x" << std::hex
                              << it->resid << std::dec << " force=1"
                              << " attr=0x" << std::hex << attr_key
                              << std::dec << " bag=HIT(newest-force)"
                              << std::endl;
                return finish_theme_attr_value(apk_path, attr_key, *bv);
            }
        }
    }
    const Theme* theme_ptr = active_activity_theme();
    if (theme_ptr) {
        auto av = ThemeEngine::instance().resolve_attr(
            arsc_router(), device_config(), theme_ptr, attr_key);
        if (av) {
            auto v = av;
            if (std::getenv("MINIANDROID_F366_DIAG"))
                std::cerr << "[F366-ACTIVITY-THEME] resid=0x" << std::hex
                          << activity_theme_resid_ << std::dec
                          << " attr=0x" << std::hex << attr_key << std::dec
                          << " HIT" << std::endl;
            // Fall through to the shared post-processing below by executing
            // the same conversion path as the base-theme hit.
            return finish_theme_attr_value(apk_path, attr_key, *v);
        }
    }
    auto v = ThemeEngine::instance().resolve_attr(arsc_router(), device_config(),
                                                  &base_theme(), attr_key);
    if (v) {
        return finish_theme_attr_value(apk_path, attr_key, *v);
    }

    // ── F-NEW-364 (CONT-67): the Theme.applyStyle overlay record ──────────
    // AOSP AssetManager2::Theme::applyStyle(resid, force) merge law over
    // the ORDERED record (CONT-68 correction from the F5 probe case):
    //   * a force=true entry OVERWRITES values written by earlier entries;
    //   * a force=false entry fills only what is absent at its point in
    //     the order.
    // Equivalent single-pass resolution: an attr's effective writer is the
    // NEWEST force=true record carrying the attr, else the OLDEST record
    // carrying it (the first writer always took). Consulted after the
    // base/activity theme (the record supplements the launch/theme-bag
    // state, exactly the appcompat attachBaseContext2 subset) and before
    // the framework defaults (the last resort for 0x01 attrs).
    if (!applied_theme_style_records_.empty()) {
        ResTableConfig dev = device_config();
        // Fill law on the miss path: the OLDEST record carrying the attr
        // answers (it wrote first and took; later force=false entries
        // cannot overwrite it — the newest-force writers were already
        // consulted above).
        for (const auto& e : applied_theme_style_records_) {
            if (auto bv = arsc_.bag_value(e.resid, attr_key, dev)) {
                if (std::getenv("MINIANDROID_F093_DIAG"))
                    std::cerr << "[F364-APPLIED] style=0x" << std::hex
                              << e.resid << std::dec << " force="
                              << (e.force ? 1 : 0)
                              << " attr=0x" << std::hex << attr_key
                              << std::dec << " bag=HIT(oldest)" << std::endl;
                return finish_theme_attr_value(apk_path, attr_key, *bv);
            }
        }
    }

    // 2. Framework theme defaults (AOSP law; generated table).
    if ((attr_key >> 24) == 0x01) {
        LaunchTheme lt = resolve_launch_theme(apk_path);
        const int flavor = flavor_hint >= 0 ? flavor_hint : lt.flavor;
        for (size_t i = 0; i < FRAMEWORK_THEME_ATTR_COUNT; i++) {
            const auto& fa = FRAMEWORK_THEME_ATTRS[i];
            if (fa.id != attr_key) continue;
            ResValue out;
            const uint32_t raw = flavor == 1 ? fa.light : fa.dark;
            // disabledAlpha is an AOSP FRACTION (TypedValue FRACTION_UNIT:
            // data = value * (1<<15)); booleans carry INT_BOOLEAN; the rest
            // are colors/ints (INT_HEX consumers accept is_int()).
            if (attr_key == 0x01010033 /*disabledAlpha*/) {
                out.type = DataType::FRACTION;
                out.data = (int32_t)raw;
            } else if (attr_key == 0x0101020d /*windowFullscreen*/) {
                out.type = DataType::INT_BOOLEAN;
                out.data = (int32_t)raw;
            } else if (attr_key == 0x010102eb /*actionBarSize*/) {
                // F-NEW-491 (S188): dimension attrs keep their TypedValue
                // DIMENSION word (56dp = 0x3810) — readers convert px at
                // read time (complex_to_dimension_pixel_size), exactly like
                // the F-NEW-454c TypedArray reader deref contract. Serving
                // the raw word as INT_HEX would corrupt every dimension
                // consumer (Toolbar/AppBarLayout heights).
                out.type = DataType::DIMENSION;
                out.data = (int32_t)raw;
            } else {
                out.type = DataType::INT_HEX;
                out.data = (int32_t)raw;
            }
            return out;
        }
    }
    return std::nullopt;
}

// S124 THEME-BASE (the original-framework loading base — user directive: apps
// carry themes/templates; load them through the REAL framework law). The base
// Theme is built once per APK with Theme::apply_style (AssetManager2
// Theme::ApplyStyle law): the launch theme merges its bag through the parent
// chain into a sorted key→value overlay set; normal apply (force=false) keeps
// the nearest-writer — the AOSP precedence inside one theme chain.
// ─────────────────────────────────────────────────────────────────────────
// S124 FW-PACKAGE: load the ORIGINAL framework resource table once. Paths
// tried in order: $MINIANDROID_FRAMEWORK_ARSC, <exe_dir>/../framework_res/
// resources.arsc, <exe_dir>/framework_res/resources.arsc, cwd-relative
// framework_res/resources.arsc. The table is the AOSP multi-package base
// (AssetManager2 ApkAssets[framework-res, app]): Theme.Material + the whole
// framework style/attr/color system become resolvable for app themes.
// ─────────────────────────────────────────────────────────────────────────
bool ResourceRuntime::ensure_framework_resources() {
    if (fw_arsc_loaded_) return true;
    static bool attempted = false;
    if (attempted) return false;
    attempted = true;

    std::vector<std::string> candidates;
    if (const char* env = std::getenv("MINIANDROID_FRAMEWORK_ARSC"))
        candidates.push_back(env);
    char exe_buf[PATH_MAX] = {0};
    ssize_t n = readlink("/proc/self/exe", exe_buf, sizeof(exe_buf) - 1);
    if (n > 0) {
        std::string exe_dir(exe_buf, (size_t)n);
        auto slash = exe_dir.rfind('/');
        if (slash != std::string::npos) exe_dir.resize(slash);
        candidates.push_back(exe_dir + "/../framework_res/resources.arsc");
        candidates.push_back(exe_dir + "/framework_res/resources.arsc");
    }
    candidates.push_back("framework_res/resources.arsc");
    candidates.push_back("miniandroid/framework_res/resources.arsc");

    for (const auto& p : candidates) {
        std::ifstream f(p, std::ios::binary);
        if (!f) continue;
        std::vector<uint8_t> data((std::istreambuf_iterator<char>(f)),
                                  std::istreambuf_iterator<char>());
        if (data.empty()) continue;
        if (fw_arsc_.parse(data)) {
            fw_arsc_loaded_ = true;
            std::cerr << "[S124-FWRES] framework-res table loaded: " << p
                      << " bytes=" << data.size()
                      << " types=" << fw_arsc_.stats().entries_by_type.size()
                      << std::endl;
            return true;
        }
        std::cerr << "[S124-FWRES] parse FAILED for " << p << ": "
                  << fw_arsc_.last_error() << std::endl;
        return false;
    }
    std::cerr << "[S124-FWRES] framework-res table NOT FOUND (degrading to "
              << "generated attr-default table)" << std::endl;
    return false;
}

const Theme& ResourceRuntime::base_theme() {
    if (base_theme_built_) return base_theme_;
    base_theme_built_ = true;
    LaunchTheme lt = resolve_launch_theme(apk_path_);
    if (lt.valid && lt.resid != 0) {
        base_theme_.apply_style(arsc_router(), device_config(), lt.resid, /*force=*/false);
        base_theme_valid_ = base_theme_.size() > 0;
    }
    static const bool diag = std::getenv("MINIANDROID_THEME_DIAG") != nullptr;
    if (diag)
        fprintf(stderr, "[S124-THEME] base_theme apk=%s resid=0x%x valid=%d keys=%zu\n",
                apk_path_.c_str(), lt.resid, base_theme_valid_ ? 1 : 0,
                base_theme_.size());
    return base_theme_;
}

// S124: the View-ctor defStyleAttr law — raw theme entry → style resid
// (references stay raw: a style entry is a bag, not a value).
uint32_t ResourceRuntime::resolve_def_style_resid(const std::string& apk_path,
                                                  uint32_t def_style_attr) {
    if (def_style_attr == 0 || !ensure_loaded(apk_path)) return 0;
    auto raw = ThemeEngine::instance().resolve_attr_raw(
        arsc_router(), device_config(), &base_theme(), def_style_attr);
    if (!raw) return 0;
    if (raw->type == DataType::REFERENCE || raw->type == DataType::DYNAMIC_REFERENCE)
        return raw->ref_id;
    // legacy plain-text themes carry "@style/Foo" string items
    if (raw->type == DataType::STRING &&
        raw->string_value.rfind("@style/", 0) == 0) {
        const ArscParser* arsc = arsc_router().for_id(0x7f000000);
        if (arsc) {
            if (auto id = arsc->find_id("", "style", raw->string_value.substr(7)))
                return *id;
        }
    }
    return 0;
}

} // namespace resources
} // namespace miniandroid
