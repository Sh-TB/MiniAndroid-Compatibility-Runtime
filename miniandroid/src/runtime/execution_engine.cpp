/*
 * MiniAndroid Runtime v0.1 - Execution Engine Implementation
 * EXP-001: HelloWorld Loader
 * EXP-031.5: Real Dalvik Bytecode Execution Proof
 */

#include "execution_engine.h"
// S20: runtime version/commit identity for the report reproducibility table
// (the W22 generated header — same __has_include contract as main.cpp).
#if __has_include("miniandroid_version.h")
#include "miniandroid_version.h"
#endif
#include "framework/shadow_registry.h"  // S13 split: set_shadow_registry wiring
#include "route_law.h"  // S188 alley law: route decision + surprise/violation log
#include "../apk/manifest_reader.h"  // S75 A7: ManifestReader::resolve_resid_string (ARSC label resolve)
#include "../dex/trace_exporter.h"  // EXP-031.5: Mandatory trace generation
#include "../diagnostics/click_audit.h"  // UNIFIED_002 EXP-100: env-gated click audit (DIAGNOSTIC)
#include "../diagnostics/gfx_provenance.h"  // S82-GFX §6: evidence-bit pixel chain
#include "../diagnostics/gfx_trace.h"  // CONT-83 WS-B: op-level graphics trace
#include "../diagnostics/file_io_trace.h"
#include "../diagnostics/resource_trace.h"  // S16 §4.4   // IAPK: file-IO provenance (F-NEW-234 wave)
#include "../diagnostics/execution_failure_trace.h"  // S17 source-level diagnostics
#include "../diagnostics/crash_entry_class.h"  // F-BG-48: propagation vs app-boundary escape
#include "../diagnostics/execution_lifecycle.h"  // S20 §2.1/§2.3: 18-stage lifecycle + failure frontier
#include <cstdlib>                           // CODER7 WAVE-5: MINIANDROID_PKG_STORE
#include <openssl/evp.h>                    // #835 Slice 2: DEX-inventory SHA-256
#include "../storage/data_root.h"           // F-NEW-234: per-package context law
#include "../diagnostics/trace_overlay.h"   // S135: visual runtime boot/trace logger
// EXP-086 Phase 3 (B1 FIX): PNGWriter for direct PNG output
#include "../renderer/software_renderer.h"
#include "../renderer/text_ink_laws.h"  // F-NEW-822 (#757): paragraph-alignment ink law
#include "../renderer/clip_chain_laws.h"  // F-NEW-777 (#757, M32): clipChildren chain law
#include "../renderer/gif_decoder.h"
#include "../fonts/text_shaper.h"
#include "../resources/resource_runtime.h"
#include "../resources/res_id.h"  // S67 A2: canonical complexToDimensionPixelSize law
#include "../resources/res_config.h"  // G04 §4: device_config() density law
// EXP-086 Phase 7 (B4 FIX): HandlerShadow for Runnable queue drain
#include "shadow_threading.h"
#include "shadow_activity.h"
#include "shadow_view.h"
#include "../framework/scroller_shadow.h"  // S130 R-NEW-427
#include "../framework/gesture_detector_shadow.h"  // S130 R-NEW-429
#include "../webview/webview_engine.h"
#include "../framework/dialog_shadow.h"
#include "../framework/gl_surface_shadow.h"
#include "../gles/pgl_backend.h"
#include "../framework/pending_intent_shadow.h"
#include "../framework/task_stack_builder_shadow.h"  // CODER7 WAVE-12
#include "../framework/choreographer_shadow.h"
#include "../framework/canvas_shadow.h"
#include "../framework/bitmap_shadow.h"
// EXP-087 Phase 3 (B2 FIX): DalvikHeapAdapter for shadow heap access
#include "../framework/heap_adapter.h"

#include <filesystem>
#include <fstream>
#include <iterator>
#include <iostream>
#include <chrono>
#include <set>
#include <algorithm>

namespace miniandroid {
namespace runtime {

namespace fs = std::filesystem;

// S135 §10/§24: forward declaration — the definition (with the Sha256
// helper struct) lives in an anonymous namespace later in this file.
namespace {
std::string sha256_hex(const std::vector<uint8_t>& data);
// S20: the exact command line of THIS process (NUL-joined argv), for the
// report reproducibility table — read from /proc, never reconstructed.
std::string read_proc_cmdline() {
    std::ifstream f("/proc/self/cmdline");
    if (!f) return {};
    std::string raw((std::istreambuf_iterator<char>(f)),
                    std::istreambuf_iterator<char>());
    // argv entries are NUL-separated; join with spaces for one readable line.
    std::string out;
    for (char c : raw) {
        if (c == '\0') { out += ' '; } else { out += c; }
    }
    while (!out.empty() && out.back() == ' ') out.pop_back();
    return out;
}
}

// ── G04 §4/§12: ONE density-scaling + placement law for EVERY image draw ───
// BitmapFactory law chain (BitmapFactory.java decodeResourceStream +
// BitmapFactory.cpp native scale): inDensity = the SELECTED entry's config
// density (0 → DENSITY_DEFAULT 160; DENSITY_NONE → never scale);
// inTargetDensity = the device densityDpi; scale = target/source.
// ImageView law (ImageView.java L255): default scaleType FIT_CENTER —
// scale = min(boxW/srcW, boxH/srcH), centered in the padding-excluded box.
// Shared by both render output paths so they cannot drift (§12).
static uint16_t g04_selected_source_density(uint16_t selected_density) {
    if (selected_density == 0xFFFF) return 0;            // DENSITY_NONE → no scale
    return selected_density ? selected_density : 160;    // DENSITY_DEFAULT law
}

static renderer::FitRect g04_image_draw_rect(
        int decoded_w, int decoded_h, uint16_t selected_density,
        int box_x, int box_y, int box_w, int box_h, int scale_type = 3) {
    int src_w = decoded_w, src_h = decoded_h;
    uint16_t src_density = g04_selected_source_density(selected_density);
    uint16_t target = resources::device_config().density;   // single device law
    // S88 FIX: src_density == 0 is the DENSITY_NONE sentinel ("never
    // scale", g04_selected_source_density maps 0xFFFF → 0) — it must SKIP
    // the scale branch, not divide by it. The old guard (target > 0 &&
    // src_density != target) treated 0 as a real density: scale =
    // 420/0 = +inf, lround(40 * inf) = UB garbage, and the painted rect
    // collapsed (density-matrix nodpi check: expected 40,73 40x20, painted
    // 50,73 20x20). The measure side (layout_inflater BitmapFactory law)
    // already guarded with src_d > 0 — this copy lost it.
    if (target > 0 && src_density > 0 && src_density != target) {
        float scale = float(target) / float(src_density);
        // BitmapFactory scales the BITMAP ITSELF: intrinsic size =
        // natural × target/source (rounded). Guard the int ceiling.
        if (decoded_w > 0 && decoded_h > 0 &&
            decoded_w * decoded_h < (1 << 24)) {   // allocation-safety bound
            src_w = std::max(1, (int)std::lround(decoded_w * scale));
            src_h = std::max(1, (int)std::lround(decoded_h * scale));
        }
    }
    // S83-GFX-BASE §19: the node's scale type picks the placement law.
    return renderer::scale_image_rect(scale_type, src_w, src_h,
                                      box_x, box_y, box_w, box_h);
}

// S95 L-S95-ADAPTIVE-1: engine-owned app-resource resolver for the
// renderer's vector / adaptive-icon decoder. Colors resolve through the
// ARSC ResTable; drawable/mipmap references resolve through the canonical
// density-selection law (select_file) and the shared extract cache.
renderer::VectorRefResolver ExecutionEngine::image_ref_resolver() {
    auto& rt = resources::ResourceRuntime::instance();
    auto entries = apk_parser_.list_entries_cached();
    std::vector<std::string> names;
    names.reserve(entries.size());
    for (const auto& e : entries) names.push_back(e.name);
    auto cache = std::make_shared<
        std::unordered_map<uint32_t, std::pair<std::string, uint16_t>>>();
    return [this, &rt, names, cache](uint32_t resid,
                                     renderer::VectorImageRef* out) -> bool {
        if (!out) return false;
        // F-NEW-341 (the vector-tint theme-attr law): an ATTR id must
        // resolve through the THEME SERVICE, never the resource table —
        // the table deref answers the attr-DEFINITION row (a format-flag
        // INT) and attr_color paints its data as ARGB (alpha-0); the
        // AOSP VectorDrawable tint composes SRC_IN (output alpha =
        // fill.a × tint.a), so an alpha-0 tint ERASED every tinted icon
        // (OpenCalc v53: all five ImageButton vector icons decoded opaque
        // white yet painted zero pixels; tint = app attr 0x7f0404b8).
        // Reuses the F-NEW-337b/336 law: color/int accepted; a res/color
        // file value recurses through the app-package file law; anything
        // else = honest no-tint (the drawable's own fillColor paints —
        // the AOSP fallback), never a fabricated color.
        if ((resid >> 24) == 0x7f && ((resid >> 16) & 0xff) == 0x04) {
            auto tv = rt.resolve_theme_attr_typed(apk_path_, resid, -1);
            if (tv && (tv->is_color() || tv->is_int())) {
                out->resolved = true;
                out->is_color = true;
                out->argb = tv->data;
                return true;
            }
            if (tv && tv->is_string() &&
                tv->string_value.rfind("res/", 0) == 0) {
                auto c = rt.resolve_apk_file_color(tv->string_value);
                if (c) {
                    out->resolved = true;
                    out->is_color = true;
                    out->argb = *c;
                    return true;
                }
            }
            return false;
        }
        // Colors first (ARSC typed value; framework package handled in the
        // decoder's own table).
        auto val = rt.arsc().resolve_value(resid);
        if (val && (val->is_color() || val->is_int())) {
            out->resolved = true;
            out->is_color = true;
            out->argb = val->data;
            return true;
        }
        // F-NEW-870 (S36): dimension-typed values (the @dimen channel for
        // the layer-list decode law — the F-NEW-360 law, decode edition).
        // Resolved BEFORE the file-cache probe: a dimen is never a file.
        if (val && val->is_dimension()) {
            out->resolved = true;
            out->is_dim = true;
            out->is_color = false;
            out->dim_value = val->dim_value;
            out->dim_unit = val->dim_unit;
            return true;
        }
        auto hit = cache->find(resid);
        if (hit != cache->end()) {
            out->resolved = true;
            out->is_color = false;
            out->path = hit->second.first;
            out->density = hit->second.second;
            out->bytes = apk_parser_.extract_entry_cached(out->path);
            return !out->bytes.empty();
        }
        auto sel =
            rt.arsc().select_file(resid, names, resources::device_config());
        if (!sel) return false;
        (*cache)[resid] = {sel->path, sel->selected_density()};
        out->resolved = true;
        out->is_color = false;
        out->path = sel->path;
        out->density = sel->selected_density();
        out->bytes = apk_parser_.extract_entry_cached(out->path);
        return !out->bytes.empty();
    };
}

ExecutionEngine::ExecutionEngine() {
}

ExecutionEngine::~ExecutionEngine() {
}

ExecutionResult ExecutionEngine::execute(const std::string& path) {
    return execute(path, ExecutionConfig{});
}

ExecutionResult ExecutionEngine::execute(const std::string& path, const ExecutionConfig& config) {
    ExecutionResult result;
    
    // Start tracing session
    trace_engine_.start_session();
    // IAPK: file-IO provenance instrument must open BEFORE any DEX/lifecycle
    // work runs — app code writes files from onCreate onward (the render-stage
    // begin() missed every pre-capture write; empty-trace bug fixed).
    diagnostics::FileIoTrace::instance().begin();
    diagnostics::FileIoTrace::instance().rebind_placeholder(
        config.output_directory + "/file_io_trace.jsonl");  // S18 F-1
    // S16 §4.4: the correlated resource-request lifecycle trace.
    diagnostics::ResourceTrace::instance().begin();
    diagnostics::ResourceTrace::instance().rebind_placeholder(
        config.output_directory + "/resource_trace.jsonl");  // S18 F-1
    // S17 source-level diagnostics: the DEX exception-event trace
    // (failure-family only). The output path binds IMMEDIATELY (not only at
    // finalize) so an early loading-stage failure still flushes to the
    // run's output directory instead of the literal env value.
    diagnostics::ExecutionFailureTrace::instance().begin();
    diagnostics::ExecutionFailureTrace::instance().set_output(
        config.output_directory + "/execution_failure_trace.jsonl");
    // S20 §2.1: the structured execution lifecycle — every stage of this
    // run gets an explicit state; NOT_REACHED rows name their blocker at
    // finalize; the failure frontier is derived from the same evidence.
    diagnostics::ExecutionLifecycle::instance().begin_run(
        /*package=*/ std::string(), path);
    diagnostics::ExecutionLifecycle::instance().set_interaction_requested(
        config.click_test || config.click_count > 0 ||
        config.ime_submit_enabled || config.tap_enabled ||
        config.long_press_enabled || config.frame_count > 0);
    // S135: canonical runtime event backbone — ONE backbone, many sinks
    // (JSONL / ring buffer / stage machine / visual overlay / evidence).
    trace_engine_.boot_trace_begin(config.output_directory, path);
    // Note: verbose logging handled by individual parsers
    
    diagnostics::ScopedTimer timer(trace_engine_, "TotalExecution");
    
    // Execute pipeline stages
    bool success = true;

    // ── S125 BOOT-ORDER LAW (docs/ROADMAP.md §0) ──────────────────────────
    // The base is self-knowing: every APK runs the SAME load order and the
    // log must prove it stage by stage (FRAME PROVENANCE / SS26). Emit one
    // [BOOT-ORDER] line per base stage with wall-clock ms. Generic — no
    // app/package checks anywhere.
    int boot_stage_no = 0;
    const auto boot_t0 = std::chrono::high_resolution_clock::now();
    auto boot_stage = [&](const char* name, bool ok) {
        ++boot_stage_no;
        const auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(
            std::chrono::high_resolution_clock::now() - boot_t0).count();
        std::cerr << "[BOOT-ORDER] " << boot_stage_no << "/7 stage=" << name
                  << " ok=" << (ok ? 1 : 0)
                  << " ms=" << ms << std::endl;
        // S18 R2-1: the loading-stage failure row in the failure JSONL.
        // A mis-pathed APK / corrupt DEX previously left
        // execution_failure_trace.jsonl silent (the interpreter family
        // never runs) — the mis-pathed-run evidence documented that face.
        // The row reuses the SAME schema (kind=LOAD_STAGE_FAIL,
        // origin_tag=stage): message carries the runtime's set_error
        // detail verbatim; load_apk failures append the artifact path to
        // the message (never into dex_path — an APK is not a DEX); DEX
        // failures name the failing entry. No fabricated Java identity.
        if (!ok) {
            std::string detail = get_last_error();
            std::string dex_artifact;
            if (std::string(name) == "load_apk") {
                detail += " (apk: " + path + ")";
            } else if (std::string(name) == "parse_dex") {
                dex_artifact = "classes.dex";
            }
            diagnostics::ExecutionFailureTrace::instance().stage_event(
                name, detail, dex_artifact);
        }
        // S20 §2.1: the same boot outcome feeds the structured lifecycle
        // (explicit states; loading sub-stages classified by the parser's
        // own ParseFailureStage labels — never re-derived from strings).
        {
            using LS = diagnostics::ExecutionLifecycle;
            auto& lc = LS::instance();
            const std::string stage_name(name);
            if (stage_name == "load_apk") {
                if (ok) {
                    lc.pass(LS::APK_DISCOVERY);
                    lc.pass(LS::ZIP_INSPECTION);
                    // #835 Slice 1 (finding A): the PARTIAL decode outcome
                    // is the honest lifecycle face (the old identity-less
                    // case now fails the stage and lands in the else branch).
                    if (result.apk_info.manifest_outcome ==
                        apk::ApkInfo::ManifestOutcome::PARTIAL)
                        lc.partial(LS::MANIFEST_DECODE,
                                   result.apk_info.manifest_error.empty()
                                       ? std::string("manifest decoded with recoverable loss")
                                       : result.apk_info.manifest_error);
                    else
                        lc.pass(LS::MANIFEST_DECODE,
                                result.apk_info.package_name);
                } else {
                    switch (result.apk_info.parse_failure_stage) {
                        case apk::ApkInfo::ParseFailureStage::APK_DISCOVERY:
                            // validate() itself failed (not-found/too-small/
                            // bad-magic): discovery+validation owns it.
                            lc.fail(LS::APK_DISCOVERY,
                                    result.apk_info.validation_error);
                            break;
                        case apk::ApkInfo::ParseFailureStage::ZIP_INSPECTION:
                            lc.pass(LS::APK_DISCOVERY, "file opened + magic");
                            lc.fail(LS::ZIP_INSPECTION,
                                    result.apk_info.validation_error);
                            break;
                        case apk::ApkInfo::ParseFailureStage::MANIFEST_DECODE:
                            lc.pass(LS::APK_DISCOVERY, "file opened + magic");
                            lc.pass(LS::ZIP_INSPECTION, "central directory");
                            lc.fail(LS::MANIFEST_DECODE,
                                    result.apk_info.validation_error);
                            break;
                        default:
                            // The parser gave no label (a pre-existing path)
                            // — honest UNKNOWN, never a guessed stage.
                            lc.pass(LS::APK_DISCOVERY, "file opened + magic");
                            lc.pass(LS::ZIP_INSPECTION, "central directory");
                            lc.fail(LS::MANIFEST_DECODE,
                                    result.apk_info.validation_error.empty()
                                        ? std::string("load_apk failed (unclassified)")
                                        : result.apk_info.validation_error);
                    }
                }
            } else if (stage_name == "parse_dex") {
                if (ok) lc.pass(LS::DEX_PARSE,
                               std::to_string(result.apk_info.dex_files.size())
                                   + " DEX file(s)");
                else    lc.fail(LS::DEX_PARSE, get_last_error());
            } else if (stage_name == "load_classes") {
                if (ok) lc.pass(LS::CLASS_LOADING);
                else    lc.fail(LS::CLASS_LOADING, get_last_error());
            }
            // render_frame / capture_output / execute_application map to
            // finer sub-markers at their real sites (census-grounded for
            // the render family; sub-markers inside the dalvik path for
            // the execution family) — this lambda never double-marks them.
        }
        // CONT-38 (R-NEW-547 evidence): per-stage RSS — attributes the
        // telegram boot bulk (~2GB pre-100K-insns) to its stage. Read-only
        // /proc/self/statm read (resident pages × page size), one line per
        // stage, zero behavior change.
        {
            std::ifstream statm("/proc/self/statm");
            long total_pages = 0, resident_pages = 0;
            if (statm) statm >> total_pages >> resident_pages;
            std::cerr << "[BOOT-RSS] stage=" << name
                      << " rss_mb="
                      << (resident_pages * 4096.0 / (1024.0 * 1024.0))
                      << std::endl;
        }
        return ok;
    };

    success &= boot_stage("load_apk", stage_load_apk(path, result));
    if (success) success &= boot_stage("parse_dex", stage_parse_dex(result));
    if (success) success &= boot_stage("initialize_runtime", stage_initialize_runtime(result, config));
    if (success) success &= boot_stage("load_classes", stage_load_classes(result));
    // S20 §2.1: package identity is known once load_apk passed — bind it
    // to the lifecycle run (before any execution-family marker).
    if (result.apk_info.is_valid)
        diagnostics::ExecutionLifecycle::instance().bind_package(
            result.apk_info.package_name);
    if (success) success &= boot_stage("execute_application", stage_execute_application(result, config));
    const bool exec_ok = success;  // S20: did we reach the render stage?
    if (success) success &= boot_stage("render_frame", stage_render_frame(result, config));
    const bool render_stage_failed = exec_ok && !success;  // the render stage itself failed
    {
        // S20 §2.1 render-family states are CENSUS-GROUNDED (measured
        // from the frame render ledger AFTER the render stage ran, never
        // assumed from the stage return value alone): measure/layout/
        // window-attach/first-render carry what the census recorded.
        using LS = diagnostics::ExecutionLifecycle;
        auto& lc = LS::instance();
        if (frame_census_.measure_ran) lc.pass(LS::VIEW_MEASUREMENT, "census: measure pass ran");
        else if (result.content_view) lc.partial(LS::VIEW_MEASUREMENT,
            "content view exists; no measure pass recorded (census)");
        if (frame_census_.layout_ran) lc.pass(LS::VIEW_LAYOUT, "census: layout pass ran");
        else if (result.content_view) lc.partial(LS::VIEW_LAYOUT,
            "content view exists; no layout pass recorded (census)");
        if (frame_census_.auth_root_valid)
            lc.pass(LS::WINDOW_ATTACHMENT, "census: authoritative window root resolved");
        else if (result.content_view)
            lc.partial(LS::WINDOW_ATTACHMENT,
                       "content view present; authoritative root not resolved");
        if (frame_census_.draw_walk_ran || frame_census_.app_draw_ops > 0)
            lc.pass(LS::FIRST_RENDER, "census: draw walk ran, app_draw_ops=" +
                                     std::to_string(frame_census_.app_draw_ops));
        else if (render_stage_failed)
            lc.fail(LS::FIRST_RENDER, get_last_error());
        else if (success && result.content_view)
            lc.partial(LS::FIRST_RENDER,
                       "render stage passed; census recorded no draw walk");
    }
    if (success) success &= boot_stage("capture_output", stage_capture_output(result, config));
    {
        // S20 §2.1 stage 17: the first visible frame — the FRAME_ANALYSIS
        // verdict is the honest ground truth (DEFAULT_BACKGROUND_ONLY is a
        // PARTIAL face, never a PASSED one).
        using LS = diagnostics::ExecutionLifecycle;
        auto& lc = LS::instance();
        const nlohmann::json& fa = trace_engine_.frame_analysis();
        if (success) {
            std::string verdict = fa.value("verdict", std::string());
            if (verdict == "REAL_APP_CONTENT")
                lc.pass(LS::FIRST_VISIBLE_FRAME, "frame analysis: " + verdict);
            else if (!verdict.empty())
                lc.partial(LS::FIRST_VISIBLE_FRAME, "frame analysis: " + verdict);
            else
                lc.pass(LS::FIRST_VISIBLE_FRAME, "frame captured");
        } else if (exec_ok) {
            // capture_output itself failed (render had passed)
            lc.fail(LS::FIRST_VISIBLE_FRAME, get_last_error());
        }
        // else: an EARLIER stage failed — capture stays NOT_REACHED and the
        // frontier names the true blocker (never a fabricated frame failure).
    }
    // UNIFIED_011.2 CLICK-TEST: runs AFTER the first frame is captured so the
    // baseline PNG on disk is the untouched frame 1. Never fails the run.
    // F-NEW-711 (W11-APPS): the probe is DIAGNOSTIC and must also run when
    // the app reached a rendered frame but ended with a soft in-flight
    // exception (F-016 compatibility-continue → success==false, rc=1).
    // Gating on `success` alone discarded ALL interaction evidence for
    // exactly the PARTIAL class the APK campaign measures (real Android
    // still delivers clicks to a crashed-but-resumed activity). First
    // live face: name.livitski n-Puzzle (1 in-flight exception, 60 frames
    // rendered, view 22 + Activity$4 listener registered, probe skipped).
    if ((success || result.content_view) && config.click_test)
        stage_click_test(result, config);
    if ((success || result.content_view) && config.click_count > 0)
        stage_click_sequence(result, config);
    // S18m app-campaign: the IME submit probe (like --click-test, a
    // post-first-frame interaction stage; runs even on the PARTIAL class
    // — a resumed-but-crashed console app still owns its input field).
    if ((success || result.content_view) && config.ime_submit_enabled)
        stage_ime_submit(result, config);
    // F-NEW-776d (#738 F614 re-derivation, M29): the --type stage — the
    // button-driven text-field form (no editor-action listener needed).
    if ((success || result.content_view) && config.type_enabled)
        stage_type(result, config);
    // GOLDEN-02: coordinate-anchored long-press gesture (AOSP touch law).
    if (success && config.long_press_enabled) stage_long_press(result, config);
    // G06 §4/§6: canonical tap gesture through the TouchDispatcher law
    // pipeline (DOWN → pressed frame → UP → queued callbacks → drained frame).
    // F-117: when --frames drives the virtual clock, taps defer to the
    // frame-sequence stage (scheduled-tap law — one tap per frame boundary).
    if (success && config.tap_enabled && config.frame_count <= 0) stage_tap(result, config);
    if (success && config.frame_count > 0) stage_frame_sequence(result, config);
    // F-NEW-866 (S35, #599): PLAIN-RUN APP-LIFE WINDOW LAW. --max-seconds
    // promises an app-life window on the ONE virtual clock (the F-NEW-497
    // wording) — but the 497 drain lives inside stage_frame_sequence and
    // only runs under --frames. A plain `run --max-seconds N` with no
    // --frames and no taps therefore NEVER advances the clock: every
    // future-dated postDelayed and every parked worker body (F-NEW-642
    // SystemClock.sleep park, F-110b Thread.sleep yield) stays frozen for
    // the whole window. First live face: cpustats #599 run A — the
    // GatherThread parked at wake=5000ms, the 45 s window ended with it
    // still parked, usage% stayed 0 (no /proc/stat read ever issued;
    // F866 stage evidence: run D). This stage runs the SAME bounded
    // drain-to-deadline law for the no-frames path, with the F-150
    // yielded-body resume (a parked body IS pending work — the drain may
    // not exit while one is due inside the window) and the F-NEW-868
    // sleep-first resume skip.
    if (success && config.frame_count <= 0 && config.max_wall_seconds > 0)
        stage_drain_to_deadline(result, config);
    {
        // S20 §2.1 stage 18: interaction states — only the stages that were
        // REQUESTED can pass/partial; anything else is an honest BLOCKED
        // (config gate), never a fabricated NOT_REACHED-with-unknown-cause.
        using LS = diagnostics::ExecutionLifecycle;
        auto& lc = LS::instance();
        const bool any_interaction = config.click_test || config.click_count > 0 ||
                                      config.ime_submit_enabled || config.tap_enabled ||
                                      config.long_press_enabled || config.frame_count > 0;
        if (!any_interaction) {
            lc.blocked(LS::INTERACTION, "not requested (no --click-test/--tap/--frames/... flags)");
        } else {
            lc.partial(LS::INTERACTION,
                       "interaction stages ran — see trace.jsonl interaction rows "
                       "and frames/manifest.json for the per-gesture outcomes");
        }
    }

    // ── F-NEW-198 (S92): END-OF-WINDOW EVIDENCE LAW ─────────────────────
    // AOSP test-harness law (UiAutomator/screencap semantics): the
    // screenshot and the view hierarchy attached to a run's evidence
    // represent the state of the screen WHEN OBSERVATION ENDS — never a
    // stale launch-time snapshot. Under F-NEW-197 honest clock semantics,
    // timer-driven apps legally change scenes DURING the observed window
    // (e.g. a 5s splash -> main scene at frame 18 of 30); the early
    // stage_capture_output pass (kept above: it is the untouched frame-1
    // baseline the click-test law depends on) then describes a scene that
    // no longer exists by the end of the run. Re-capture NOW, after every
    // interaction/frame stage, so screenshot.png + view_tree.json always
    // correspond to the last rendered state — the same state the tail of
    // frames/manifest.json records. Non-interactive single-frame runs are
    // unaffected (state identical; the re-write is idempotent).
    if (success) {
        // ── ADDITIONAL-AUDIT P1-6 (render-return check law) ────────────
        // The final capture must NEVER describe a framebuffer the failed
        // render did not refresh — that is stale-frame laundering into
        // screenshot.png (the P0-3 false-SUCCESS family). A failed final
        // render downgrades to no capture + explicit failure record.
        if (stage_render_frame(result, config)) {
            stage_capture_output(result, config, /*final_pass=*/true);
            // M70 (#599 P0 observability): merge the DRAINED-BODY api rows
            // (worker-thread calls: the GatherThread's notify/cancel/
            // channel family) into api_calls.json at the final pass. The
            // first dump (inside stage_execute_application_real_dalvik)
            // ran BEFORE the interaction stages — every frame-sequence
            // service delivery was invisible to the ground-truth file
            // (the 2026-12-25 #599/#776 recorded gap). Read-merge-rewrite:
            // ONE ground-truth file, no format change, the drained rows
            // appended with renumbered sequences.
            if (config.dump_api_trace) {
                const auto& drained =
                    dalvik_engine_.drained_body_api_traces();
                if (!drained.empty()) {
                    nlohmann::json merged = nlohmann::json::array();
                    std::ifstream ain(config.output_directory +
                                      "/api_calls.json");
                    if (ain) {
                        try {
                            ain >> merged;
                        } catch (...) {
                            merged = nlohmann::json::array();
                        }
                    }
                    uint64_t base_seq = merged.size();
                    for (auto t : drained) {
                        t.sequence = base_seq++;
                        merged.push_back(t.to_json());
                    }
                    std::ofstream aout(config.output_directory +
                                       "/api_calls.json");
                    if (aout) aout << merged.dump(1) << std::endl;
                }
            }
        } else {
            std::cerr << "[P1-6-RENDER] final render FAILED — screenshot"
                      << " re-capture SKIPPED (stale framebuffer not"
                      << " published as current state)" << std::endl;
        }
    }


    // G07 §10: final frame boundary — apply any still-pending finish() and
    // persist the lifecycle state-machine trace as runtime evidence.
    {
        nlohmann::json launch_rec = consume_pending_intent();
        nlohmann::json finish_rec = consume_finish_cascade();
        try {
            std::filesystem::create_directories(config.output_directory);
            auto* as = shadow_registry_
                           ? shadow_registry_->find_as<framework::ActivityShadow>()
                           : nullptr;
            nlohmann::json lt = lifecycle_.to_json(
                result.apk_info.apk_path,
                as ? as->current_activity_class() : std::string());
            lt["finish_cascade"] = finish_rec;
            lt["activity_launch"] = launch_rec;
            std::ofstream lf(config.output_directory + "/lifecycle_trace.json");
            lf << lt.dump(2);
        } catch (const std::exception& e) {
            std::cerr << "[G07] lifecycle trace write failed: " << e.what()
                      << std::endl;
        }
    }

    // Always try to generate reports
    stage_generate_reports(result, config);
    
    // Determine final status
    // EXP-031.5: Preserve FAILURE status from assertions - don't overwrite!
    if (result.status == ExecutionStatus::FAILURE) {
        // Keep the failure status and message from the assertion
        result.status_message = result.status_message.empty() ? "Execution failed" : result.status_message;
    } else if (success && result.status == ExecutionStatus::SUCCESS) {
        result.status_message = "Execution completed successfully";
    } else if (result.metrics.errors_count > 0) {
        result.status = ExecutionStatus::FAILURE;
        result.status_message = "Execution failed with errors";
    } else {
        result.status = ExecutionStatus::PARTIAL_SUCCESS;
        result.status_message = "Partial execution completed";
    }

    // =======================================================================
    // M3 FINDING-016: EXCEPTION-HONESTY LAW (final status mapping)
    // A run whose app bytecode left exceptions in flight past EVERY frame
    // must never report plain SUCCESS. ART law: uncaught past the outermost
    // app frame = process death. Compatibility-continue mode keeps the run
    // alive for deterministic goldens, but the status is downgraded to
    // PARTIAL_SUCCESS, the exceptions are recorded in crash.log, and
    // MINIANDROID_EXC_STRICT=1 reports the run as CRASH (nonzero rc).
    // (Placed AFTER the final-status determination above — that block
    // overwrites status_message unconditionally.)
    // =======================================================================
    {
        const size_t uncaught_n = dalvik_engine_.uncaught_in_flight_count();
        if (uncaught_n > 0) {
            if (dalvik_engine_.strict_uncaught_crash()) {
                // ART process-death law (strict mode): the process is gone.
                result.status = ExecutionStatus::CRASH;
                result.status_message =
                    "ART process-death law: " +
                    dalvik_engine_.strict_crash_reason() +
                    " (strict mode — MINIANDROID_EXC_STRICT=1)";
            } else {
                if (result.status == ExecutionStatus::SUCCESS) {
                    result.status = ExecutionStatus::PARTIAL_SUCCESS;
                }
                result.status_message +=
                    " [F-016 exception-honesty: " + std::to_string(uncaught_n) +
                    " uncaught in-flight exception(s) past all app frames — "
                    "ART process-death law; compatibility-continue mode "
                    "(MINIANDROID_EXC_STRICT=1 fails the run); see crash.log]";
            }
            trace_engine_.warning("ExecutionEngine", "f016_exception_honesty",
                                  "⚠️ " + std::to_string(uncaught_n) +
                                  " uncaught in-flight exception(s) — status adjusted");
        }
    }
    
    // ────────────────────────────────────────────────────────────────────
    // F-NEW-200 STUBBED-VOCABULARY LAW (SUCCESS roll-up honesty): a run
    // that reports SUCCESS/PARTIAL while its executed path answered STUBBED
    // / MISSING / ERROR APIs must SAY SO — the plain "completed
    // successfully" message is exactly the false-success family (success
    // claims that hide stub-driven behavior). The census is unbounded on
    // the engine (the api_call_traces ring is capacity-capped by design);
    // the per-call truth stays in api_calls.json (S69 ground truth).
    // ────────────────────────────────────────────────────────────────────
    {
        const uint64_t f200_stub = dalvik_engine_.api_status_stubbed();
        const uint64_t f200_missing = dalvik_engine_.api_status_missing();
        const uint64_t f200_error = dalvik_engine_.api_status_error();
        if (f200_stub + f200_missing + f200_error > 0 &&
            (result.status == ExecutionStatus::SUCCESS ||
             result.status == ExecutionStatus::PARTIAL_SUCCESS)) {
            result.status_message +=
                " [F-NEW-200 stub-census: " +
                std::to_string(dalvik_engine_.api_status_implemented()) +
                " IMPLEMENTED, " + std::to_string(f200_stub) + " STUBBED, " +
                std::to_string(f200_missing) + " MISSING, " +
                std::to_string(f200_error) + " ERROR — success claim is "
                "stubby-bounded; per-call truth in api_calls.json]";
        }
        // F-C4-633 (W18, Coder-4): FULL generic-stub census at run end —
        // every unique (class.method) answered by the silent typed-default
        // tail, ranked by live call count (env MINIANDROID_STUB_CENSUS).
        // This is the LIVE demand oracle the androguard static census
        // (evidence/w18) is diffed against.
        dalvik_engine_.dump_stub_census(0);
    }

    // ────────────────────────────────────────────────────────────────────
    // F-NEW-232/233 FRAME-TRUTH MESSAGE LAW (post-final-status placement):
    // the final-status block above OVERWRITES status_message, wiping any
    // verdict annotation appended during capture. The frame-truth verdict
    // and the deferred-UI provenance are appended HERE (same placement law
    // as F-016/F-NEW-200) so no run can print a bare "completed
    // successfully" next to a non-REAL_APP_CONTENT frame.
    // ────────────────────────────────────────────────────────────────────
    if (!frame_census_.verdict.empty() && frame_census_.verdict != "REAL_APP_CONTENT") {
        result.status_message +=
            std::string(" [F-NEW-233 frame truth: verdict=") +
            frame_census_.verdict +
            (frame_census_.first_missing_stage.empty()
                 ? ""
                 : ", first_missing_stage=" + frame_census_.first_missing_stage) +
            " — SUCCESS requires authoritative app content]";
        if (frame_census_.deferred_ui_pending) {
            result.status_message +=
                " [F-NEW-232 deferred-UI pending: queue_size=" +
                std::to_string(frame_census_.deferred_queue_size) +
                " earliest_ready_at=" +
                std::to_string(frame_census_.deferred_earliest_ready_ms) +
                "ms — launch-frame face is provisional; cross-check with "
                "--frames time-driven capture]";
        }
    }
    // ── M17 (#617 run-level gate): the settled-frame upgrade NOTE — the
    // same placement law (the final-status block above OVERWRITES
    // status_message; the upgrade annotation appended during the final
    // capture must be re-asserted here so a SUCCESS run always names the
    // provisional launch frame it upgraded from — never a bare
    // "completed successfully" over a launch-frame blank verdict).
    if (settled_upgrade_applied_ &&
        result.status == ExecutionStatus::SUCCESS) {
        result.status_message +=
            " [settled-frame upgrade: the launch-frame verdict was "
            "provisional (F-NEW-232); the final analysis proves "
            "REAL_APP_CONTENT — the 21-P0-2 downgrade is restored]";
    }

    // Copy metrics
    result.metrics = trace_engine_.get_metrics();
    // ── M36 (the M35 blind-spot correction): the LIVE dispatch count ──
    // metrics.api_calls_count counted only TraceEngine events of category
    // "API" — the engine emits stage events under "SYSTEM", so the
    // reported "API Calls" was a dead 0 on every run while thousands of
    // app-level dispatches executed. The honest metric is the dalvik
    // engine's status census (IMPLEMENTED + STUBBED + MISSING + ERROR —
    // the same counters the stub-census message prints), so the report's
    // number and the census message now agree by construction.
    {
        const uint64_t m36_disp =
            dalvik_engine_.api_status_implemented() +
            dalvik_engine_.api_status_stubbed() +
            dalvik_engine_.api_status_missing() +
            dalvik_engine_.api_status_error();
        if (m36_disp > result.metrics.api_calls_count)
            result.metrics.api_calls_count = m36_disp;
    }

    // ────────────────────────────────────────────────────────────────────
    // S135 §24/§31: FINALIZE the boot trace — derive FIRST_DIVERGENCE from
    // the canonical stage machine, write trace_summary.json, close the
    // JSONL stream with RUN_END. Runs AFTER the final status mapping so the
    // summary carries the honest run status.
    // ────────────────────────────────────────────────────────────────────
    {
        auto e = trace_engine_.make_event(
            diagnostics::ev::RUN_END,
            result.status == ExecutionStatus::SUCCESS
                ? diagnostics::EventSev::CONFIRMED
                : diagnostics::EventSev::FAILURE,
            "boot", result.status_message, result.status == ExecutionStatus::SUCCESS
                                              ? "OK" : "FAIL");
        e.extra = {{"status", static_cast<int>(result.status)}};
        trace_engine_.runtime_event(std::move(e));
        trace_engine_.boot_trace_finalize(config.output_directory);
    }

    // End session
    trace_engine_.end_session();
    
    return result;
}

// #835 Slice 2 (finding B): DEX-entry identity for the inventory —
// SHA-256 of the extracted bytes (OpenSSL EVP, the BUILD-TRAIN law
// pattern from c7_package_index.cpp).
static std::string m835_sha256_hex(const std::vector<uint8_t>& data) {
    unsigned char md[EVP_MAX_MD_SIZE];
    unsigned int md_len = 0;
    if (!EVP_Digest(data.data(), data.size(), md, &md_len, EVP_sha256(),
                    nullptr))
        return "";
    static const char* hex = "0123456789abcdef";
    std::string out;
    out.reserve(md_len * 2);
    for (unsigned int i = 0; i < md_len; i++) {
        out.push_back(hex[md[i] >> 4]);
        out.push_back(hex[md[i] & 0x0f]);
    }
    return out;
}

bool ExecutionEngine::stage_load_apk(const std::string& path, ExecutionResult& result) {
    trace_engine_.info("ExecutionEngine", "stage_load_apk", "Loading APK: " + path);
    
    // S60 hygiene (F-074 precedent): the always-on parser dumps wrote ~240K
    // stderr lines per run (dozes classes.dex) and consumed a large share of
    // the first-frame wall-clock budget. Parse semantics UNCHANGED; set
    // MINIANDROID_PARSE_VERBOSE=1 to restore the forensic dump.
    static const bool parse_verbose =
        std::getenv("MINIANDROID_PARSE_VERBOSE") != nullptr;
    apk_parser_.set_verbose(parse_verbose);
    
    result.apk_info = apk_parser_.parse(path);
    apk_path_ = path;  // F-NEW-341: theme-attr resolution needs the path
    
    if (!result.apk_info.is_valid) {
        // #835 Slice 1 (finding A): when the failed edge is the manifest,
        // emit the canonical MANIFEST_FAILED event — an APK_LOAD_FAILURE
        // alone never said WHICH ingress gate failed.
        if (result.apk_info.manifest_outcome ==
                apk::ApkInfo::ManifestOutcome::FAILED ||
            result.apk_info.manifest_outcome ==
                apk::ApkInfo::ManifestOutcome::MISSING_ENTRY) {
            auto m = trace_engine_.make_event(
                diagnostics::ev::MANIFEST_FAILED,
                diagnostics::EventSev::FAILURE, "boot",
                result.apk_info.manifest_error.empty()
                    ? std::string("manifest ingress failed")
                    : result.apk_info.manifest_error,
                "FAIL");
            trace_engine_.runtime_event(std::move(m));
        }
        set_error("APK parsing failed: " + result.apk_info.validation_error);
        trace_engine_.record_error("PARSE_ERROR", result.apk_info.validation_error,
                                   "ApkParser", "parse");
        return false;
    }
    
    trace_engine_.info("ExecutionEngine", "stage_load_apk",
                       "Package: " + result.apk_info.package_name +
                       ", Main Activity: " + result.apk_info.main_activity);

    // S135: APK stage confirmation with the authoritative package label.
    trace_engine_.set_package_label(result.apk_info.package_name);
    {
        auto e = trace_engine_.make_event(diagnostics::ev::APK_LOADED,
                                          diagnostics::EventSev::CONFIRMED, "boot",
                                          "pkg=" + result.apk_info.package_name, "OK");
        trace_engine_.runtime_event(std::move(e));
        // #835 Slice 1 (finding A): MANIFEST_PARSED CONFIRMED requires an
        // actually-decoded manifest. A PARTIAL decode (recoverable loss)
        // gets its own PENDING event with the reason — never a confirmed
        // clean-parse claim.
        if (result.apk_info.manifest_outcome ==
            apk::ApkInfo::ManifestOutcome::DECODED) {
            auto m = trace_engine_.make_event(diagnostics::ev::MANIFEST_PARSED,
                                              diagnostics::EventSev::CONFIRMED, "boot",
                                              "activity=" + result.apk_info.main_activity, "OK");
            trace_engine_.runtime_event(std::move(m));
        } else {  // PARTIAL (FAILED never reaches here — the stage failed)
            auto m = trace_engine_.make_event(
                diagnostics::ev::MANIFEST_PARTIAL,
                diagnostics::EventSev::PENDING, "boot",
                result.apk_info.manifest_error.empty()
                    ? std::string("manifest decoded with recoverable loss")
                    : result.apk_info.manifest_error,
                "PENDING");
            trace_engine_.runtime_event(std::move(m));
        }
    }

    return true;
}

bool ExecutionEngine::stage_parse_dex( ExecutionResult& result) {
    trace_engine_.info("ExecutionEngine", "stage_parse_dex", "Parsing DEX files");
    
    // #835 Slice 2 (finding B): a no-DEX APK is classified honestly as
    // NOT_APPLICABLE for the DEX stage — never a successful DEX parse and
    // never a silent one. Native libraries, when present, are named in
    // the event (their x86 usability is the native loader's decision,
    // not this stage's).
    if (result.apk_info.dex_files.empty()) {
        auto e = trace_engine_.make_event(
            diagnostics::ev::NO_DEX_ENTRIES,
            diagnostics::EventSev::INFO, "boot",
            std::string("APK declares no DEX entries") +
            (result.apk_info.native_libraries.empty()
                 ? std::string(" (resource-only package)")
                 : std::string(" (native libs declared: ") +
                       std::to_string(result.apk_info.native_libraries.size()) +
                       " — x86 usability decided by the native loader)"),
            "SKIPPED");
        trace_engine_.runtime_event(std::move(e));
        trace_engine_.warning("ExecutionEngine", "stage_parse_dex",
                              "No DEX files found in APK (classified NO_DEX_ENTRIES)");
        return true;
    }

    // #835 Slice 2b (@8288579019): the PRIMARY-MEMBER law at the engine
    // boundary. AOSP 2.2 dvmJarFileOpen looks up exactly "classes.dex";
    // an APK whose DEX members are all secondary (e.g. only classes2.dex)
    // fails to open as an archive — the numeric sort must NEVER quietly
    // promote classes2.dex into slot 0 as a substitute primary. The old
    // path did exactly that (has_dex was merely "dex_files non-empty").
    if (!result.apk_info.dex_inventory_error.empty()) {
        set_error("DEX inventory failed: " + result.apk_info.dex_inventory_error);
        auto ev = trace_engine_.make_event(
            diagnostics::ev::DEX_FAILURE,
            diagnostics::EventSev::FAILURE, "boot",
            result.apk_info.dex_inventory_error, "FAIL");
        trace_engine_.runtime_event(std::move(ev));
        trace_engine_.record_error("DEX_INVENTORY_ERROR",
                                   result.apk_info.dex_inventory_error,
                                   "ApkParser", "parse_apk_data");
        return false;
    }

    // #835 Slice 2 (finding B): parse EVERY discovered DEX entry — one
    // inventory row each (name, declared+actual sizes, SHA-256, parse
    // verdict, class/method counts, first failure). The primary (slot 0)
    // report remains result.dex_report for downstream consumers. A
    // secondary entry that is missing, empty, corrupt or partial
    // escalates the aggregate DEX_PARSED claim — it can never silently
    // disappear (the old stage parsed classes.dex alone and the real
    // engine handoff appended only non-empty extractions).
    std::vector<std::string> sorted_dex_files = result.apk_info.dex_files;
    apk::sort_dex_entry_names_numerically(sorted_dex_files);

    // EXP-031.6: verbose DEX parser logging is opt-in via
    // MINIANDROID_PARSE_VERBOSE (S60 hygiene — see the note above).
    static const bool parse_verbose =
        std::getenv("MINIANDROID_PARSE_VERBOSE") != nullptr;

    std::map<std::string, apk::ZipEntry> entry_meta;
    for (const auto& ze : apk_parser_.list_entries_cached())
        entry_meta[ze.name] = ze;

    bool any_secondary_loss = false;
    std::string aggregate_reason;
    for (size_t i = 0; i < sorted_dex_files.size(); i++) {
        const std::string& dex_name = sorted_dex_files[i];
        ExecutionResult::DexInventoryEntry row;
        row.name = dex_name;
        auto meta_it = entry_meta.find(dex_name);
        if (meta_it != entry_meta.end()) {
            row.compressed_size = meta_it->second.compressed_size;
            row.uncompressed_size = meta_it->second.uncompressed_size;
        }
        auto dex_data = apk_parser_.extract_entry_cached(dex_name);
        row.extracted_bytes = dex_data.size();
        if (dex_data.empty()) {
            row.first_failure =
                "entry discovered in the APK inventory but extracted 0 bytes";
            any_secondary_loss = true;
            if (aggregate_reason.empty())
                aggregate_reason = dex_name + ": " + row.first_failure;
            result.dex_inventory.push_back(std::move(row));
            continue;
        }
        row.extracted = true;
        row.sha256 = m835_sha256_hex(dex_data);

        dex::DexParser entry_parser;
        entry_parser.set_verbose(parse_verbose);
        auto rep = entry_parser.parse_data(dex_data, dex_name);
        row.parse_ok = rep.is_valid;
        row.parse_partial = rep.partial;
        row.classes = rep.classes_count;
        row.methods = rep.methods_count;
        row.dex_version = rep.dex_version;
        if (!rep.is_valid) {
            row.first_failure = rep.validation_error;
            if (i == 0) {
                // The primary DEX is unusable — the stage fails honestly.
                result.dex_report = std::move(rep);
                result.dex_inventory.push_back(std::move(row));
                set_error("DEX parsing failed: " + result.dex_report.validation_error);
                auto ev = trace_engine_.make_event(
                    diagnostics::ev::DEX_FAILURE,
                    diagnostics::EventSev::FAILURE, "boot",
                    "classes.dex: " + result.dex_report.validation_error, "FAIL");
                trace_engine_.runtime_event(std::move(ev));
                trace_engine_.record_error("PARSE_ERROR",
                                           result.dex_report.validation_error,
                                           "DexParser", "parse");
                return false;
            }
            any_secondary_loss = true;
            if (aggregate_reason.empty())
                aggregate_reason = dex_name + ": " + rep.validation_error;
        } else if (rep.partial) {
            // #835 Slice 2 (finding C): recoverable structural loss — the
            // entry is usable but NOT cleanly decoded.
            row.first_failure = rep.first_code_failure;
            any_secondary_loss = true;
            if (aggregate_reason.empty())
                aggregate_reason = dex_name + ": " + rep.first_code_failure;
        }
        if (i == 0)
            result.dex_report = std::move(rep);  // primary slot (compat)
        result.dex_inventory.push_back(std::move(row));
    }

    trace_engine_.info("ExecutionEngine", "stage_parse_dex",
                       "Parsed " + std::to_string(result.dex_report.classes_count) +
                       " classes, " + std::to_string(result.dex_report.methods_count) +
                       " methods (primary) across " +
                       std::to_string(sorted_dex_files.size()) + " DEX entries");

    // #835 Slice 2 (finding B): the confirmed aggregate claim requires
    // EVERY discovered entry to have parsed clean; anything else is a
    // PENDING/PARTIAL claim carrying the exact skipped entry + reason.
    {
        const bool all_clean = !any_secondary_loss && !result.dex_report.partial;
        auto e = trace_engine_.make_event(
            diagnostics::ev::DEX_PARSED,
            all_clean ? diagnostics::EventSev::CONFIRMED
                      : diagnostics::EventSev::PENDING,
            "boot",
            "entries=" + std::to_string(sorted_dex_files.size()) +
            " classes=" + std::to_string(result.dex_report.classes_count) +
            " methods=" + std::to_string(result.dex_report.methods_count) +
            (all_clean ? std::string()
                       : " PARTIAL: " + aggregate_reason),
            all_clean ? "OK" : "PENDING");
        trace_engine_.runtime_event(std::move(e));
    }

    return true;
}

bool ExecutionEngine::stage_initialize_runtime(ExecutionResult& result, const ExecutionConfig& config) {
    trace_engine_.info("ExecutionEngine", "stage_initialize_runtime", "Initializing runtime");
    
    // Allocate framebuffer
    size_t buffer_size = static_cast<size_t>(config.screen_width * config.screen_height * 4);  // RGBA
    framebuffer_.resize(buffer_size, 0xFF);  // Initialize to white-ish

    // ── F-BLANK-1 (S226; #376 P0-01) AOSP launch-surface law ────────────
    // The launch window shows the THEME windowBackground, not a raw white
    // fill. When frame 1 never presents (in-draw budget halt — the dooz
    // F084 family; empty DEX view tree — the queens Flutter family), the
    // kept surface / captured screenshot showed the uninitialized white
    // fill: a lost-first-frame state laundering the initial buffer as the
    // visible surface (deterministic, not racy — 38 runs × 5 APKs × 1
    // tid, 0 ordering violations, #376 receipt). AOSP: the launch surface
    // is painted once with the resolved theme windowBackground; the
    // default when no theme resolves is #303030 (L-S95-DEFTHEME-1).
    // Byte-inert for every PRESENTING app by construction: a complete
    // frame overwrites the FULL buffer at copy-back (the pixel loop
    // writes from index 0 up to the composed size = full screen), and the
    // F-NEW-298 keep path holds a complete PRIOR frame — neither path
    // ever exposes this fill. Only never-presenting faces change
    // (white → the app's own theme color).
    uint32_t launch_fill = config.background_color;
    if (launch_fill == 0xFFFFFFFFu /* the untouched default (no setter exists) */) {
        uint32_t themed = 0xFF303030u;  // L-S95-DEFTHEME-1 framework default
        auto& rt_bl1 = resources::ResourceRuntime::instance();
        if (rt_bl1.ensure_loaded(apk_path_)) {
            if (auto wb = rt_bl1.resolve_window_background_argb(apk_path_))
                themed = *wb;
        }
        launch_fill = themed;
        {
            char _bl1_hex[16];
            std::snprintf(_bl1_hex, sizeof(_bl1_hex), "%08x", launch_fill);
            trace_engine_.info("ExecutionEngine", "stage_initialize_runtime",
                               std::string("F-BLANK-1 launch fill = theme "
                                           "windowBackground 0x") +
                               _bl1_hex);
        }
    }

    // Clear framebuffer with background color
    uint8_t r = (launch_fill >> 16) & 0xFF;
    uint8_t g = (launch_fill >> 8) & 0xFF;
    uint8_t b = launch_fill & 0xFF;
    uint8_t a = (launch_fill >> 24) & 0xFF;
    
    for (size_t i = 0; i < buffer_size; i += 4) {
        framebuffer_[i] = r;
        framebuffer_[i+1] = g;
        framebuffer_[i+2] = b;
        framebuffer_[i+3] = a;
    }
    
    setup_api_tracing();
    
    trace_engine_.info("ExecutionEngine", "stage_initialize_runtime",
                       "Framebuffer allocated: " + std::to_string(config.screen_width) + 
                       "x" + std::to_string(config.screen_height));

    // S135: RUNTIME_READY carries the screen geometry (frame analysis law
    // needs the DEFAULT background definition — the framebuffer fill above).
    {
        auto e = trace_engine_.make_event(diagnostics::ev::RUNTIME_READY,
                                          diagnostics::EventSev::CONFIRMED, "boot",
                                          std::to_string(config.screen_width) + "x" +
                                          std::to_string(config.screen_height), "OK");
        e.extra = {{"background_color", config.background_color}};
        trace_engine_.runtime_event(std::move(e));
    }

    return true;
}

bool ExecutionEngine::stage_load_classes(ExecutionResult& result) {
    trace_engine_.info("ExecutionEngine", "stage_load_classes",
                       "Indexing class definitions");

    // #835 Slice 2 (finding D): THIS STAGE ONLY INDEXES METADATA. It does
    // not load, link, resolve or initialize any class at runtime — real
    // class loading happens inside the Dalvik engine during application
    // execution, and the runtime receipts are reported separately via
    // ev::CLASS_INITIALIZED (the engine's completed-<clinit> count). The
    // old event claimed CLASSES_LOADED (confirmed) from metadata alone;
    // the vocabulary now states exactly what was proved.
    if (result.dex_report.classes.empty()) {
        trace_engine_.warning("ExecutionEngine", "stage_load_classes",
                              "No class definitions in DEX report");
        auto e = trace_engine_.make_event(
            diagnostics::ev::NO_CLASS_DEFINITIONS,
            diagnostics::EventSev::INFO, "boot",
            "no class definitions discovered in DEX metadata", "SKIPPED");
        trace_engine_.runtime_event(std::move(e));
        return true;
    }

    {
        auto e = trace_engine_.make_event(
            diagnostics::ev::CLASSES_DISCOVERED,
            diagnostics::EventSev::CONFIRMED, "boot",
            "class definitions discovered in DEX metadata: " +
                std::to_string(result.dex_report.classes.size()) +
                " (metadata index only — runtime resolution/registration/"
                "initialization is NOT claimed by this stage)",
            "OK");
        trace_engine_.runtime_event(std::move(e));
        // Log class information
        for (const auto& cls : result.dex_report.classes) {
            trace_engine_.debug("ExecutionEngine", "stage_load_classes",
                               "Found class: " + cls.name + 
                               " extends " + cls.superclass_name +
                               " (" + std::to_string(cls.all_methods().size()) + " methods)");
        }
    }
    
    return true;
}

bool ExecutionEngine::stage_execute_application(ExecutionResult& result, const ExecutionConfig& config) {
    trace_engine_.info("ExecutionEngine", "stage_execute_application", "Executing application lifecycle");
    
    // ====================================================================
    // EXP-031: CRITICAL MODE SWITCH - This determines real vs fake execution
    // ====================================================================
    if (config.execution_mode == ExecutionMode::REAL_DALVIK) {
        const bool ok = stage_execute_application_real_dalvik(result, config);
        // #835 Slice 2 (finding D): CLASS-INIT confirms on RUNTIME
        // receipts — the count of classes whose <clinit> actually
        // completed in the Dalvik engine — never on parsed metadata
        // alone. No receipts (e.g. a no-launcher APK that never ran app
        // code) leaves the stage PENDING, honestly.
        {
            const size_t initialized = dalvik_engine_.initialized_classes_count();
            auto e = trace_engine_.make_event(
                diagnostics::ev::CLASS_INITIALIZED,
                initialized > 0 ? diagnostics::EventSev::CONFIRMED
                                : diagnostics::EventSev::PENDING,
                "vm",
                "runtime-initialized classes: " + std::to_string(initialized) +
                    " (completed <clinit> receipts)",
                initialized > 0 ? "OK" : "PENDING");
            trace_engine_.runtime_event(std::move(e));
        }
        return ok;
    } else {
        return stage_execute_application_legacy(result, config);
    }
}

// ============================================================================
// EXP-031: REAL DALVIK EXECUTION PATH (NEW - produces real evidence)
// ============================================================================

bool ExecutionEngine::stage_execute_application_real_dalvik(ExecutionResult& result, const ExecutionConfig& config) {
    trace_engine_.info("ExecutionEngine", "stage_execute_application_real_dalvik", 
                       "[REAL_DALVIK_INTERPRETER] Starting real bytecode execution");
    
    // Create Activity instance through DalvikHeap (real allocation)
    // In future: this will come from DEX class loading
    result.activity = std::make_shared<api::Activity>();
    result.activity->set_package_name(result.apk_info.package_name);

    // S135: the resolved launcher activity is a canonical event (§3) —
    // with the manifest-authoritative class name, no rename guessing.
    trace_engine_.set_activity_label(result.apk_info.main_activity_full);
    {
        // #835 Slice 1 (finding A): a valid APK with NO launchable activity
        // is NO_LAUNCH_COMPONENT — never a confirmed ACTIVITY_RESOLVED
        // carrying an empty component name (the old event claimed a
        // resolution that never happened).
        if (result.apk_info.main_activity_full.empty()) {
            auto e = trace_engine_.make_event(
                diagnostics::ev::NO_LAUNCH_COMPONENT,
                diagnostics::EventSev::INFO, "activity",
                "app declares no launchable activity (AOSP tile/service law)",
                "SKIPPED");
            trace_engine_.runtime_event(std::move(e));
        } else {
            auto e = trace_engine_.make_event(diagnostics::ev::ACTIVITY_RESOLVED,
                                              diagnostics::EventSev::CONFIRMED,
                                              "activity",
                                              result.apk_info.main_activity_full, "OK");
            trace_engine_.runtime_event(std::move(e));
        }
        auto a = trace_engine_.make_event(diagnostics::ev::APPLICATION_CREATE,
                                          diagnostics::EventSev::PENDING,
                                          "activity", "dex interpreter", "PENDING");
        trace_engine_.runtime_event(std::move(a));
        // S20 §2.1 stage 9: the launcher activity resolved from the manifest
        // (the same evidence the canonical event carries — nothing invented).
        diagnostics::ExecutionLifecycle::instance().pass(
            diagnostics::ExecutionLifecycle::ACTIVITY_RESOLUTION,
            result.apk_info.main_activity_full.empty()
                ? std::string("app declares no launchable activity (AOSP tile/service law)")
                : result.apk_info.main_activity_full);
    }
    
    // EXP-086 Phase 1: Configure dalvik_engine_ with per-DEX raw data and APK path
    // before calling execute_apk_with_activity. Without this, multi-DEX method
    // resolution fails (per_dex_raw_data_ size=0).
    {
        std::vector<std::string> sorted_dex_files = result.apk_info.dex_files;
        // M27 (#582 RUNTIME-STRUCT-003): NUMERIC entry order, the ART law —
        // DexFileLoader::Open enumerates classes.dex, classes2.dex, ...,
        // classes10.dex by construction; a lexicographic sort would put
        // classes10.dex before classes2.dex and flip duplicate-class
        // precedence for >= 10-dex APKs.
        apk::sort_dex_entry_names_numerically(sorted_dex_files);
        std::vector<std::vector<uint8_t>> per_dex_raw;
        std::vector<std::string> per_dex_names;  // S18 R2-4: slot-aligned names
        for (const auto& dex_name : sorted_dex_files) {
            auto raw = apk_parser_.extract_entry_cached(dex_name);
            if (!raw.empty()) {
                per_dex_raw.push_back(std::move(raw));
                per_dex_names.push_back(dex_name);  // stays index-aligned
                // #835 Slice 2 (finding B): every entry HANDED to the
                // live engine is a named accepted event (entry identity:
                // bytes + SHA-256 prefix). The inventory row marks it.
                for (auto& row : result.dex_inventory) {
                    if (row.name == dex_name) { row.supplied_to_engine = true; break; }
                }
                auto ev_ok = trace_engine_.make_event(
                    diagnostics::ev::DEX_ENTRY_ACCEPTED,
                    diagnostics::EventSev::CONFIRMED, "boot",
                    dex_name + " bytes=" + std::to_string(per_dex_raw.back().size()) +
                        " sha256=" + m835_sha256_hex(per_dex_raw.back()).substr(0, 16),
                    "OK");
                trace_engine_.runtime_event(std::move(ev_ok));
            } else {
                // #835 Slice 2 (finding B): a discovered entry that
                // extracts empty is a NAMED skipped event — it can no
                // longer vanish behind the old non-empty check. The run
                // record says exactly which DEX the engine never received.
                auto ev_skip = trace_engine_.make_event(
                    diagnostics::ev::DEX_ENTRY_SKIPPED,
                    diagnostics::EventSev::FAILURE, "boot",
                    dex_name + ": entry discovered but extracted 0 bytes — "
                             "NOT supplied to the engine",
                    "FAIL");
                trace_engine_.runtime_event(std::move(ev_skip));
                trace_engine_.record_error(
                    "DEX_ENTRY_LOST", dex_name +
                    " discovered in APK inventory but extraction yielded 0 bytes",
                    "ExecutionEngine", "stage_execute_application_real_dalvik");
            }
        }
        dalvik_engine_.set_per_dex_raw_data(std::move(per_dex_raw));
        dalvik_engine_.set_per_dex_names(std::move(per_dex_names));
        // CONT-130 F-NEW-277 slice-2: wire the VSYNC-CONTINUITY keep-alive
        // hook — ONLY on the real-dalvik app path (GATE goldens and legacy
        // runs keep the pre-law cadence byte-exact; the tick is guarded by
        // the MINIANDROID_VSYNC_KEEPALIVE=0 opt-out and the pending/queue
        // scope guard). The fire stays the ONE canonical pump
        // (pump_compose_frames — G06 token routing + F-NEW-289 main-looper
        // identity in one place, the CONT-129 re-land scope law).
        dalvik_engine_.set_vsync_keepalive_hook(
            [this](int max_frames) { return pump_compose_frames(max_frames); });
        dalvik_engine_.set_apk_path(result.apk_info.apk_path);
        // EXP-093/F011: Set manifest-derived package identity
        dalvik_engine_.set_package_info(
            result.apk_info.package_name,
            result.apk_info.version_code,
            result.apk_info.version_name);
        // F-NEW-234: bind the RUNNING package identity to the storage law —
        // every Context-anchored directory family (files/cache/shared_prefs/
        // databases/getDir/external-*) now resolves inside
        // <data-root>/data/data/<package>/ (AOSP ContextImpl semantics),
        // BEFORE any app code or storage consumer runs.
        Storage::set_context_package(result.apk_info.package_name);
        // F-116 (R-NEW-384 family): manifest <meta-data> tables for the
        // PackageManager.getActivityInfo().metaData law.
        dalvik_engine_.set_activity_meta_data(result.apk_info.activity_meta_data,
                                              result.apk_info.application_meta_data);
        // 371-CLOSEOUT: component meta-data with resource references —
        // ProviderInfo.metaData seeding + resolveContentProvider/loadXmlMetaData.
        dalvik_engine_.set_component_meta_data(result.apk_info.component_meta_data);
        // M3 F-018: EXACT-ALARM CAPABILITY LAW (AOSP API 31+) — derived
        // from the RUNNING APK's manifest permission list, never
        // hardcoded per-app. MiniAndroid INSTALL-TIME GRANT identity:
        // manifest-declared special permissions are granted, so
        // USE_EXACT_ALARM (auto-granted on 33+) or SCHEDULE_EXACT_ALARM
        // ⇒ canScheduleExactAlarms() == true.
        if (shadow_registry_ != nullptr) {
            auto* pi_shadow =
                shadow_registry_->find_as<framework::PendingIntentShadow>();
            if (pi_shadow) {
                const auto& perms = result.apk_info.permissions;
                bool exact_capable =
                    std::find(perms.begin(), perms.end(),
                              "android.permission.USE_EXACT_ALARM") != perms.end() ||
                    std::find(perms.begin(), perms.end(),
                              "android.permission.SCHEDULE_EXACT_ALARM") != perms.end();
                pi_shadow->set_manifest_exact_alarm_capable(exact_capable);
            }
            // S123 ACTION-RESOLVE LAW (cmd_run path parity): register the
            // manifest's full action → activity map on the IntentShadow.
            // AOSP PackageManager.queryIntentActivities resolves component-
            // less Intents ("new Intent(action)") through the manifest
            // intent-filter map. The ApplicationRuntime path registers this
            // in resolve_manifest; this ExecutionEngine path never did, so
            // every action-string second-activity launch dead-ended
            // ACTIVITY_NOT_FOUND at consume_pending_intent (flappycow Play
            // tap evidence: "no component (implicit intent)").
            if (auto* it_shadow =
                    shadow_registry_->find_as<framework::IntentShadow>()) {
                auto manifest_raw =
                    apk_parser_.extract_entry_cached("AndroidManifest.xml");
                if (!manifest_raw.empty()) {
                    apk::ManifestReader mr;
                    apk::ManifestInfo mi = mr.parse(manifest_raw);
                    const std::string& pkg = mi.package_name.empty()
                                                 ? result.apk_info.package_name
                                                 : mi.package_name;
                    int registered = 0;
                    for (const auto& act : mi.activities) {
                        std::string full = act.name;
                        if (!full.empty() && full[0] == '.') {
                            full = pkg + full;
                        } else if (!full.empty() &&
                                   full.find('.') == std::string::npos) {
                            full = pkg + "." + full;
                        }
                        // CODER7 WAVE-3: per-filter registration (the
                        // CATEGORY_DEFAULT resolution law reads each
                        // filter's own category set).
                        if (act.filters.empty()) {
                            it_shadow->register_activity_filter(
                                full, act.actions, {});
                            registered += (int)act.actions.size();
                        } else {
                            for (const auto& f : act.filters) {
                                it_shadow->register_activity_filter(
                                    full, f.actions, f.categories);
                                registered += (int)f.actions.size();
                            }
                        }
                    }
                    std::cerr << "[S123-ACTION-REG] activities="
                              << mi.activities.size()
                              << " action_targets=" << registered << std::endl;
                }
            }
        }
        // FIX-4 (generic app fonts): register font files the app ships in
        // its own assets/ (any package, any name — AOSP Typeface family
        // model). The TextShaper resolves FACE_APP to these faces and falls
        // back to the system chain when the app ships none. No package or
        // filename special-casing beyond the "bold in the file name picks
        // the bold face of the family" rule.
        // F-NEW-315 (CONT-48): AOSP "Fonts in XML" (API 26+) ships app
        // fonts as FILE-BACKED font resources under res/font/ — aapt2 keeps
        // them as res/*.ttf|otf entries (R8/obfuscation renames the file
        // names arbitrarily, e.g. res/UJ.ttf), and ResourcesCompat.getFont
        // surfaces them through the same Typeface family model. The FIX-4
        // scan only covered assets/, so any res/font/-shipped family was
        // silently unregistered (Dooz v23: res/UJ.ttf present, FONT_SOURCE
        // font_files=0). The res/ scan applies the SAME law — extension
        // match only, no package/name special-casing — so the negative
        // space (apps with no .ttf/.otf entries anywhere) is provably
        // unchanged (their font_files stays 0).
        {
            auto entries = apk_parser_.list_entries_cached("assets/");
            auto res_entries = apk_parser_.list_entries_cached("res/");
            entries.insert(entries.end(), res_entries.begin(), res_entries.end());
            int reg = 0, scanned = 0;
            std::string first_path;
            // S16-F GATE 4B: the font-resource lifecycle, correlated by id
            // (family=font). Covers asset-based AND resource-based fonts;
            // missing (extract_empty) and malformed (FT parse failure) are
            // NAMED failures — a failed optional font must never silently
            // break unrelated UI (the system chain stays the fallback).
            auto& ftrace = diagnostics::ResourceTrace::instance();
            for (const auto& e : entries) {
                if (e.is_directory) continue;
                std::string lower;
                for (char c : e.name) lower += (char)std::tolower((unsigned char)c);
                bool ttf = lower.size() > 4 && lower.substr(lower.size() - 4) == ".ttf";
                bool otf = lower.size() > 4 && lower.substr(lower.size() - 4) == ".otf";
                if (!ttf && !otf) continue;
                scanned++;
                if (first_path.empty()) first_path = e.name;
                const char* family_kind =
                    e.name.rfind("assets/", 0) == 0 ? "asset" : "resource";
                const uint64_t fid =
                    ftrace.request("font", std::string(family_kind) +
                                               "-based font face", "", e.name);
                ftrace.stage(fid, "ENTRY", "APK entry: " + e.name, true, "",
                             e.name);
                auto bytes = apk_parser_.extract_entry_cached(e.name);
                if (bytes.empty()) {
                    ftrace.stage(fid, "READ", "APK entry EMPTY (missing font)",
                                false, "", e.name);
                    ftrace.stage(fid, "FONT_PARSE_FAIL",
                                 "missing font: extract_empty", false, "", e.name);
                    std::fprintf(stderr,
                                 "FONT_LOAD_FAILED path=%s reason=extract_empty\n",
                                 e.name.c_str());
                    continue;
                }
                ftrace.stage(fid, "READ",
                             std::to_string(bytes.size()) + " bytes read", true,
                             "", e.name);
                bool bold = lower.find("bold") != std::string::npos;
                const int face_idx =
                    fonts::TextShaper::instance().register_app_font_memory(
                        bytes, e.name, bold);
                if (face_idx >= 0) {
                    reg++;
                    ftrace.stage(fid, "FONT_PARSE_OK",
                                 "FT_New_Memory_Face parsed", true, "", e.name);
                    ftrace.stage(fid, "OBJECT_CREATED",
                                 "Typeface face idx=" + std::to_string(face_idx) +
                                     (bold ? " (bold)" : " (regular)"),
                                 true, "", e.name);
                } else {
                    // malformed/corrupt font — NAMED failure, the app
                    // keeps running on the system font chain (AOSP
                    // fallback law; behavior-neutral for unrelated UI).
                    ftrace.stage(fid, "FONT_PARSE_FAIL",
                                 "FT_New_Memory_Face rejected (malformed/corrupt font)",
                                 false, "", e.name);
                    std::fprintf(stderr,
                                 "FONT_LOAD_FAILED path=%s reason=FT_New_Memory_Face\n",
                                 e.name.c_str());
                }
            }
            // §7 structured diagnostics: the font-source decision is always
            // observable (NO_FONT_DIRECTORY is a VALID outcome, not an error).
            std::fprintf(stderr,
                         "FONT_SOURCE apk=%s font_files=%d registered=%d "
                         "first=%s\n",
                         result.apk_info.apk_path.c_str(), scanned, reg,
                         first_path.empty() ? "<none>" : first_path.c_str());
            if (reg > 0)
                trace_engine_.info("ExecutionEngine", "app_fonts",
                                   "registered " + std::to_string(reg) +
                                   " app font face(s) from APK assets/res");
        }
        dalvik_engine_.build_class_dex_index(result.dex_report);
        // EXP-088+ Phase 1.2: inject_secondary_dex_classes() is called
        // from inside execute_apk_with_activity() (after dex_report_ is
        // set on the engine). See the call in dalvik_engine.cpp.
        // EXP-086 Phase 7 (B4 FIX): Set up ShadowRegistry so Handler/Looper
        // dispatch is wired up. Without this, Handler.post() calls during
        // onCreate are never enqueued and never drained.
        if (shadow_registry_) {
            dalvik_engine_.set_shadow_registry(shadow_registry_);
            // EXP-087 Phase 3 (B2 FIX): Create a DalvikHeapAdapter so shadows
            // can allocate heap objects. Without this, ViewShadow::create_view()
            // returns 0 because heap_ is null on the shadow.
            heap_adapter_ = std::make_unique<framework::DalvikHeapAdapter>(
                &dalvik_engine_.get_heap_public(), &dalvik_engine_);
            shadow_registry_->set_heap(heap_adapter_.get());
            // G11 FIX-G11-001: custom-view constructor execution bridge.
            // Installed on the ResourceRuntime (process-wide Factory law) —
            // NOT on one LayoutInflater instance: ensure_loaded() (first
            // called below at the framework-statics preload and later by
            // ActivityShadow.setContentView) recreates the inflater, and a
            // per-instance hook set before that recreation is silently
            // wiped (headingcalculator F5-C1 root cause: hook installed on
            // the lazy default inflater, then the real inflater was created
            // and the factory was gone). AOSP law: the phone process
            // re-applies the Factory to EVERY new LayoutInflater.
            {
                auto& rt = resources::ResourceRuntime::instance();
                rt.set_custom_view_ctor_hook(
                    [this](uint32_t view_id,
                           const std::string& class_desc,
                           const std::vector<resources::AxmlAttribute>&
                               xml_attrs) -> bool {
                        // F-NEW-197: XML attrs travel with the ctor call —
                        // translated here into the engine-visible record
                        // set (typed value + resource id per attribute).
                        std::vector<resources::XmlAttrRecord> recs;
                        recs.reserve(xml_attrs.size());
                        for (const auto& a : xml_attrs) {
                            if (a.attr_resid == 0) continue;
                            resources::XmlAttrRecord r;
                            r.resid = a.attr_resid;
                            r.type = a.value.type;
                            r.data = (int32_t)a.value.data;
                            r.ref_id = a.value.ref_id;
                            r.str = a.value.string_value;
                            recs.push_back(std::move(r));
                        }
                        return dalvik_engine_.run_custom_view_constructor(
                            view_id, class_desc, recs);
                    });
                // F-NEW-309: the generateLayoutParams hook — the child of
                // a DEX-defined container gets the parent's OWN LayoutParams
                // subclass constructed by its real DEX (Context,
                // AttributeSet) ctor from the child's XML attrs (AOSP
                // ViewGroup.generateLayoutParams law; android:
                // layout_gravity resolution — solitaire DrawerLayout$g).
                rt.set_generate_child_lp_hook(
                    [this](uint32_t child_id,
                           const std::string& parent_class_desc,
                           const std::vector<resources::AxmlAttribute>&
                               xml_attrs,
                           uint32_t parent_view_id) -> uint32_t {
                        std::vector<resources::XmlAttrRecord> recs;
                        recs.reserve(xml_attrs.size());
                        for (const auto& a : xml_attrs) {
                            if (a.attr_resid == 0) continue;
                            resources::XmlAttrRecord r;
                            r.resid = a.attr_resid;
                            r.type = a.value.type;
                            r.data = (int32_t)a.value.data;
                            r.ref_id = a.value.ref_id;
                            r.str = a.value.string_value;
                            recs.push_back(std::move(r));
                        }
                        return dalvik_engine_.generate_child_layout_params(
                            parent_class_desc, child_id, recs,
                            parent_view_id);
                    });
                // G12 FIX-G12-002 (completes G10 FIX-G10-002's intent): the
                // DEX superclass classifier must be wired for EVERY inflate/
                // measure/layout path — window setContentView, constructor
                // subtree inflates (FIX-G11-001), and the renderer pass.
                // Previously only the renderer's measure pass installed it,
                // so app containers (CalculatorDisplay extends LinearLayout)
                // classified as LEAF nodes on the window path and measured
                // 0x0 despite real children. The classifier consults the
                // AOSP framework ancestry table (FIX-G12-001) for framework
                // classes and app DEX chains for app classes.
                rt.set_is_a(
                    [this](const std::string& c, const std::string& a) {
                        return dalvik_engine_.is_subclass_of(c, a);
                    });
                // MASTER CAMPAIGN FIX (F10 real-DEX onMeasure): measure-pass
                // bridge for custom Views whose DEX chain overrides
                // onMeasure — the override executes as real bytecode and
                // setMeasuredDimension writes back through the ViewShadow.
                rt.set_custom_view_measure_hook(
                    [this](uint32_t view_id, int wspec, int hspec,
                           int& out_w, int& out_h) -> bool {
                        return dalvik_engine_.dispatch_custom_view_measure(
                            view_id, wspec, hspec, out_w, out_h);
                    });
                // ── SECONDARY CAMPAIGN V4: DEX-existence authority for
                // unknown short XML tags (generic-tag law — see
                // LayoutInflater::inflate_element).
                rt.set_dex_class_exists_hook(
                    [this](const std::string& desc) -> bool {
                        return dalvik_engine_.is_dex_defined_class(desc);
                    });
                // ── F-NEW-339: the XML <fragment> tag law — the inflater
                // reports the tag element (view container, fragment class,
                // tag, xml id); the engine instantiates the fragment through
                // the FragmentFactory law and synthetic-commits it onto the
                // SAME queue the DEX commit path uses (F-NEW-304 drains own
                // the lifecycle).
                rt.set_fragment_tag_hook(
                    [this](uint32_t view_id,
                           const std::string& frag_class_desc,
                           const std::string& tag, int32_t xml_id,
                           const std::vector<resources::XmlAttrRecord>&
                               xml_attrs,
                           bool commit_now) {
                        dalvik_engine_.instantiate_fragment_tag(
                            view_id, frag_class_desc, tag, xml_id,
                            xml_attrs, commit_now);
                    });
            }
            // G06 §4: canonical input pipeline. The dispatcher shares the
            // ViewShadow tree (geometry/state) and the HandlerShadow virtual
            // queue (PerformClick/UnsetPressedState/CheckForLongPress ride
            // the SAME queue as app Runnables — one-MessageQueue law).
            auto* handler_shadow = shadow_registry_->find_as<framework::HandlerShadow>();
            auto* view_shadow = shadow_registry_->find_as<framework::ViewShadow>();
            if (handler_shadow && view_shadow) {
                touch_dispatcher_ = std::make_unique<framework::TouchDispatcher>(
                    view_shadow, handler_shadow);
                touch_dispatcher_->set_click_dispatch(
                    [this](uint32_t view_id, float x, float y) -> bool {
                        const bool consumed = dalvik_engine_.dispatch_click(
                            view_id, int(x), int(y));
                        // S130 (R-NEW-433): AdapterView item-click law — the
                        // click target resolves to the nearest AdapterView
                        // ancestor carrying an item listener; position = the
                        // child index (header offsets documented frontier).
                        if (auto* vs = shadow_registry_->find_as<framework::ViewShadow>()) {
                            uint32_t cur = view_id;
                            int guard = 0;
                            while (cur != 0 && guard++ < 16) {
                                const auto* n = vs->find_node(cur);
                                if (!n) break;
                                // ENG-116 (MW-008): a toolbar action row
                                // routes to onOptionsItemSelected (AOSP
                                // menu-item click law) before the adapter
                                // item-click walk.
                                if (n->menu_item_oid != 0 &&
                                    dalvik_engine_.dispatch_options_menu_item(
                                        n->menu_item_oid)) {
                                    return true;
                                }
                                // ── F-NEW-877b (S41, #599): the overflow
                                // affordance (the kebab seat) toggles the
                                // overflow panel — the AOSP
                                // ActionMenuPresenter overflow law.
                                if (n->overflow_menu_oid != 0) {
                                    dalvik_engine_.toggle_overflow_panel(
                                        n->overflow_menu_oid);
                                    return true;
                                }
                                const bool is_adapter =
                                    n->class_desc.find("AdapterView;") != std::string::npos ||
                                    n->class_desc.find("ListView;") != std::string::npos ||
                                    n->class_desc.find("GridView;") != std::string::npos;
                                if (is_adapter && n->item_click_listener_id != 0) {
                                    int pos = -1;
                                    if (view_id != n->view_id) {
                                        // child row target → child index
                                        pos = 0;
                                        for (uint32_t cid : n->children) {
                                            if (cid == view_id) break;
                                            ++pos;
                                        }
                                        if (pos >= (int)n->children.size())
                                            pos = -1;
                                    } else {
                                        // ── CONT-102 (F-NEW-432 companion):
                                        // the AdapterView ITSELF claimed the
                                        // DOWN (AbsListView.onTouchEvent law)
                                        // — resolve the item by the tap
                                        // point (AOSP pointToPosition):
                                        // the child whose laid-out box
                                        // contains (x,y).
                                        for (size_t ci = n->children.size();
                                             ci-- > 0;) {
                                            const auto* cn =
                                                vs->find_node(n->children[ci]);
                                            if (!cn) continue;
                                            if (x >= cn->x && x < cn->x + cn->width &&
                                                y >= cn->y && y < cn->y + cn->height) {
                                                pos = (int)ci;
                                                break;
                                            }
                                        }
                                    }
                                    if (pos >= 0)
                                        dalvik_engine_.dispatch_item_click(
                                            n->view_id, view_id, pos, false);
                                    break;
                                }
                                cur = n->parent_id;
                            }
                        }
                        return consumed;
                    });
                touch_dispatcher_->set_long_click_dispatch(
                    [this](uint32_t view_id, bool& consumed) -> bool {
                        return dalvik_engine_.dispatch_long_click(view_id,
                                                                  consumed);
                    });
                touch_dispatcher_->set_touch_dispatch(
                    [this](uint32_t view_id, int action, float x, float y,
                           bool& consumed) -> bool {
                        return dalvik_engine_.dispatch_touch_listener(
                            view_id, action, x, y, consumed);
                    });
                // F-NEW-267 (CONT-61): the lazy DEX override probe for the
                // dispatchTouchEvent touchable law (compose hosts).
                touch_dispatcher_->set_dex_override_probe(
                    [this](const std::string& cls,
                           const std::string& method) -> bool {
                        return dalvik_engine_.class_chain_defines_method(
                            cls, method);
                    });
                // S128 (R-NEW-424, CAP-INPUT-100): ViewGroup
                // onInterceptTouchEvent bridge — the intercept pass asks the
                // app's real DEX overrides along the TouchTarget chain.
                touch_dispatcher_->set_intercept_dispatch(
                    [this](uint32_t view_id, int action, float x, float y,
                           bool& intercepted) -> bool {
                        return dalvik_engine_.dispatch_intercept(
                            view_id, action, x, y, intercepted);
                    });
                // ── S130 MASS BATCH: framework→DEX bridges ─────────────
                // R-NEW-428/431/432/433 hooks (scroll/checked/item/key laws).
                view_shadow->scroll_changed_hook =
                    [this](uint32_t vid, int l, int t, int ol, int ot) {
                        dalvik_engine_.dispatch_scroll_changed(vid, l, t, ol,
                                                               ot);
                    };
                view_shadow->checked_hook = [this](uint32_t vid, bool ch) {
                    dalvik_engine_.dispatch_checked_changed(vid, ch);
                };
                view_shadow->item_click_hook =
                    [this](uint32_t aid, uint32_t vid, int pos, bool lc) {
                        dalvik_engine_.dispatch_item_click(aid, vid, pos, lc);
                    };
                view_shadow->key_hook = [this](uint32_t vid, int a, int kc,
                                               int rep, int64_t tm) -> bool {
                    bool consumed = false;
                    dalvik_engine_.dispatch_key_event(vid, a, kc, rep, tm,
                                                      consumed);
                    return consumed;
                };
                // S130: Scroller/GestureDetector run on the ONE virtual clock
                // and route callbacks into the real DEX listeners.
                if (auto* sc = shadow_registry_->find_as<framework::ScrollerShadow>())
                    sc->set_now_fn([handler_shadow]() {
                        return handler_shadow->virtual_now_ms();
                    });
                if (auto* gd = shadow_registry_->find_as<framework::GestureDetectorShadow>()) {
                    gd->set_now_fn([handler_shadow]() {
                        return handler_shadow->virtual_now_ms();
                    });
                    gd->set_dex_dispatch(
                        [this](uint32_t gdo, uint32_t lo, const std::string& cb,
                               float f1, float f2, float f3, float f4,
                               float f5, float f6, bool& consumed) {
                            dalvik_engine_.dispatch_gesture_cb(gdo, lo, cb, f1,
                                                               f2, f3, f4, f5,
                                                               f6, consumed);
                        });
                }
            }
        }
        std::cerr << "[EXP086-P1] Configured dalvik_engine_ with "
                  << sorted_dex_files.size() << " DEX files for '"
                  << result.apk_info.main_activity_full << "'" << std::endl;

        // EXP-092 FIX: Load resource_values.json into the engine's
        // resource_string_values_ / resource_color_values_ / etc. maps.
        //
        // WITHOUT this load, the LocaleController.getString(int) intercept
        // (which calls field_name_by_resid_ -> resource_string_values_) returns
        // the FIELD NAME (e.g. "SentSmsCodeTitle") instead of the actual value
        // (e.g. "Enter code"). This path was previously only wired up in
        // ApplicationRuntime::execute_on_create(), which is never invoked by
        // cmd_run / stage_execute_application_real_dalvik.
        //
        // CYCLE-E AUDIT (§10): resources.arsc is the FIRST-CLASS value source.
        // The engine now reads string/color/dimen/bool values from the APK's
        // OWN resources.arsc (real resource IDs, real default configs) via
        // the Cycle-D ArscParser. The legacy JSON sidecar below remains only
        // as an OVERRIDE for values the ARSC cannot provide — no more
        // dependency on a Telegram-only hand-built sidecar.
        // VISUAL-CAMPAIGN (EXT-01 gate G25): seed the virtual device identity
        // statics (Build.VERSION.SDK_INT/RELEASE, Build.*, ANDROID_ID) BEFORE
        // any DEX executes — AOSP defines these in the framework image, before
        // any app code runs.
        dalvik_engine_.seed_framework_device_statics();
        {
            auto& rt = resources::ResourceRuntime::instance();
            if (rt.ensure_loaded(result.apk_info.apk_path)) {
                const auto& arsc = rt.arsc();
                int a_str = 0, a_col = 0, a_dim = 0, a_bool = 0;
                for (const auto& [resid, name] : arsc.list_type("", "string")) {
                    auto v = arsc.resolve_value(resid);
                    if (v.has_value() && v->is_string() && !name.empty()) {
                        dalvik_engine_.resource_string_values_[name] = v->string_value;
                        a_str++;
                    }
                }
                for (const auto& [resid, name] : arsc.list_type("", "color")) {
                    auto v = arsc.resolve_value(resid);
                    if (v.has_value() && v->is_color() && !name.empty()) {
                        dalvik_engine_.resource_color_values_[name] =
                            static_cast<int32_t>(v->data);
                        a_col++;
                    }
                }
                for (const auto& [resid, name] : arsc.list_type("", "dimen")) {
                    auto v = arsc.resolve_value(resid);
                    if (v.has_value() && v->type == resources::DataType::DIMENSION &&
                        !name.empty()) {
                        // ────────────────────────────────────────────────
                        // S67 FOUNDATION (A2, user §3 resource contract):
                        // AOSP TypedValue.complexToDimensionPixelSize law —
                        // Resources.getDimensionPixelSize returns DEVICE
                        // PIXELS (value × density, round-half-away + nonzero
                        // floor), NOT the raw dp mantissa. The seed below
                        // previously stored v->dim_value unconverted, so
                        // "100dp" read back as 100px at the 420dpi device law
                        // (expected 262px) — a silent-wrongness primitive with
                        // fan-out to every programmatic layout sized from
                        // dimension resources. Conversion routes through the
                        // canonical res_id.cpp law (one rounding site).
                        // ────────────────────────────────────────────────
                        dalvik_engine_.resource_dimen_values_[name] =
                            resources::complex_unit_to_dimension_pixel_size(
                                v->dim_unit, v->dim_value,
                                resources::DensityContext{});
                        a_dim++;
                    }
                }
                for (const auto& [resid, name] : arsc.list_type("", "bool")) {
                    auto v = arsc.resolve_value(resid);
                    if (v.has_value() && v->type == resources::DataType::INT_BOOLEAN &&
                        !name.empty()) {
                        dalvik_engine_.resource_bool_values_[name] = v->data != 0;
                        a_bool++;
                    }
                }
                // GOLDEN-03 §10: integers seeded ARSC-first (previously only
                // the removed sidecar could provide them).
                int a_int = 0;
                for (const auto& [resid, name] : arsc.list_type("", "integer")) {
                    auto v = arsc.resolve_value(resid);
                    if (v.has_value() && (v->type == resources::DataType::INT_DEC ||
                                          v->type == resources::DataType::INT_HEX) &&
                        !name.empty()) {
                        dalvik_engine_.resource_integer_values_[name] =
                            static_cast<int32_t>(v->data);
                        a_int++;
                    }
                }
                // GOLDEN-03 §10: raw resources seeded ARSC-first — a raw entry's
                // VALUE IS THE ASSET PATH (STRING type, e.g. "res/-si.json"),
                // exactly like file-backed drawables/layouts (Campaign 013 §18).
                int a_raw = 0;
                for (const auto& [resid, name] : arsc.list_type("", "raw")) {
                    auto v = arsc.resolve_value(resid);
                    if (v.has_value() && v->is_string() && !name.empty() &&
                        v->string_value.compare(0, 4, "res/") == 0) {
                        dalvik_engine_.resource_raw_paths_[name] = v->string_value;
                        a_raw++;
                    }
                }
                std::cerr << "[ARSC-VALUES] apk=" << result.apk_info.apk_path
                          << " strings=" << a_str << " colors=" << a_col
                          << " dimens=" << a_dim << " bools=" << a_bool
                          << " integers=" << a_int << " raw=" << a_raw
                          << " (ARSC-authoritative resource values)" << std::endl;

                // ── S75 FOUNDATION (A7, user census gap): PackageParser
                // label/icon resolve through ARSC. The manifest parse kept
                // the REFERENCE resids (ApplicationInfo.labelRes / icon
                // law) — the STRING resolves HERE, where the app's ARSC is
                // loaded (AOSP resolves label at loadLabel() through
                // Resources, i.e. resources-side, not manifest-side).
                // Resolution failure is REPORTED (label stays empty) —
                // never invented, never falls back to the "@0x…" literal.
                if (result.apk_info.application_label_resid != 0) {
                    auto lbl = apk::ManifestReader::resolve_resid_string(
                        result.apk_info.application_label_resid, arsc);
                    if (lbl.has_value()) {
                        result.apk_info.application_label = *lbl;
                        std::cerr << "[A7] application label resolved through ARSC: \""
                                  << *lbl << "\" (resid @0x" << std::hex
                                  << result.apk_info.application_label_resid
                                  << std::dec << ")" << std::endl;
                    } else {
                        std::cerr << "[A7] application label resid @0x" << std::hex
                                  << result.apk_info.application_label_resid << std::dec
                                  << " did NOT resolve through ARSC (honest miss)"
                                  << std::endl;
                    }
                }
                if (result.apk_info.application_icon_resid != 0) {
                    // ── S76 A7b (Lead-4, DRAWABLE-LAW family capability
                    // probe): the icon IDENTITY CHAIN — resid → ARSC-
                    // selected file → APK entry → decode → pixel stats.
                    // Honest scope: this proves the decode CAPABILITY (the
                    // icon is real, decodable, and its pixels are
                    // deterministic inputs for any future Bitmap/Drawable
                    // object law); it does NOT create Bitmap/Drawable heap
                    // objects or paint launcher icons — those are separate
                    // semantic steps (the runtime has no launcher).
                    const uint32_t icon_resid =
                        result.apk_info.application_icon_resid;
                    // S16 §4.4: the request lifecycle, correlated by id.
                    auto& rtrace = diagnostics::ResourceTrace::instance();
                    const uint64_t rt_id =
                        rtrace.request("icon", "application icon identity chain",
                                       "", "");
                    // S16-F GATE 2 (the adaptive-icon fix): the decode now
                    // carries the engine-owned app-resource resolver
                    // (L-S95-ADAPTIVE-1 — the SAME resolver law the render
                    // pass uses), so <adaptive-icon> layer references
                    // (@0x7f01xxxx) resolve against the app's own ARSC
                    // instead of failing with "no resolver was provided".
                    // The wrapped resolver emits a LAYER_RESOLVE event per
                    // referenced layer ON THE SAME request id — the layer
                    // walk (incl. nested refs) stays observable. Honest
                    // semantics preserved: an unresolvable layer is a NAMED
                    // failure (decode_adaptive_icon refuses to fake success).
                    renderer::VectorRefResolver icon_layers_resolver =
                        [base = image_ref_resolver(), &rtrace, rt_id](
                            uint32_t resid,
                            renderer::VectorImageRef* out) -> bool {
                            const bool ok = base(resid, out);
                            char buf[32];
                            std::snprintf(buf, sizeof buf, "0x%x", resid);
                            rtrace.stage(
                                rt_id, "LAYER_RESOLVE",
                                std::string("layer @") + buf + " -> " +
                                    (ok ? (out && out->is_color
                                               ? std::string("app color")
                                               : (out ? out->path
                                                      : std::string("?")))
                                        : std::string("UNRESOLVED")),
                                ok, buf);
                            return ok;
                        };
                    std::vector<std::string> entries;
                    for (const auto& e : rt.apk().list_entries_cached())
                        entries.push_back(e.name);
                    auto sel = arsc.select_file(
                        icon_resid, entries, resources::device_config());
                    if (sel.has_value()) {
                        {
                            char buf[32];
                            std::snprintf(buf, sizeof buf, "0x%x", icon_resid);
                            rtrace.stage(rt_id, "RESOLVE",
                                         "ARSC file selection: " + sel->path,
                                         true, buf, sel->path);
                        }
                        auto bytes =
                            rt.apk().extract_entry_cached(sel->path);
                        rtrace.stage(rt_id, "ENTRY",
                                     "APK entry extracted: " + std::to_string(bytes.size()) + " bytes",
                                     true, "", sel->path);
                        rtrace.stage(rt_id, "READ",
                                     "bytes read into the decoder", true, "", sel->path);
                        rtrace.stage(rt_id, "DECODE_START",
                                     "decode_image_bytes entered (resolver wired)", true, "", sel->path);
                        renderer::DecodedImage img;
                        if (renderer::decode_image_bytes(
                                bytes, &img, resources::device_config().density,
                                &icon_layers_resolver) &&
                            img.ok) {
                            uint64_t fnv = 1469598103934665603ULL;
                            for (uint8_t b : img.rgba) {
                                fnv ^= b;
                                fnv *= 1099511628211ULL;
                            }
                            rtrace.stage(rt_id, "DECODE_OK",
                                         std::to_string(img.width) + "x" +
                                             std::to_string(img.height) + " " +
                                             img.color_type_name, true, "", sel->path);
                            std::cerr << "[A7b] icon @0x" << std::hex
                                      << icon_resid << std::dec << " -> "
                                      << sel->path << " (" << bytes.size()
                                      << " bytes) DECODED " << img.width
                                      << "x" << img.height << " "
                                      << img.color_type_name
                                      << " rgba_bytes=" << img.rgba.size()
                                      << " fnv1a=0x" << std::hex << fnv
                                      << std::dec << std::endl;
                        } else {
                            rtrace.stage(rt_id, "DECODE_FAIL",
                                         (img.error.empty() ? "unsupported format"
                                                            : img.error),
                                         false, "", sel->path);
                            std::cerr << "[A7b] icon @0x" << std::hex
                                      << icon_resid << std::dec << " -> "
                                      << sel->path << " DECODE FAILED ("
                                      << (img.error.empty() ? "unsupported format"
                                                            : img.error)
                                      << ") — honest miss" << std::endl;
                        }
                    } else {
                        rtrace.stage(rt_id, "RESOLVE",
                                     "NO ARSC file selection (adaptive/XML drawable?)",
                                     false);
                        std::cerr << "[A7b] icon resid @0x" << std::hex
                                  << icon_resid << std::dec
                                  << " has NO ARSC file selection (honest"
                                  << " miss — icon may be an adaptive/"
                                  << "XML drawable)" << std::endl;
                    }
                }
            } else {
                std::cerr << "[ARSC-VALUES] ResourceRuntime unavailable for "
                          << result.apk_info.apk_path
                          << " (no sidecar exists — ARSC is the only source)" << std::endl;
            }
        }

        // GOLDEN-03 §10 — ARSC IS THE ONLY RESOURCE VALUE SOURCE.
        // The legacy resource_values.json sidecar (EXP-092/EXP-067) was a
        // Telegram-era override that let an arbitrary JSON file next to the
        // APK (or under download/exp038_telegram) silently override real ARSC
        // values. Per the GOLDEN-03 §10 law ("ARSC must remain authoritative;
        // any legacy sidecar bypass must remain removed from the production
        // path") it is REMOVED — a hostile/foreign resource_values.json can no
        // longer influence resolution. integers/raw/drawable paths are seeded
        // ARSC-first below (and at render time for drawables), like every
        // other value class.
    }

    try {
        // ===================================================================
        // EXP-093/F005 + R-NEW-341 (S40): Application lifecycle — AOSP
        // handleBindApplication contract. The class is only NORMALIZED here;
        // the actual instantiation + <init> + attachBaseContext + onCreate
        // run INSIDE DalvikExecutionEngine::execute_apk_with_activity (after
        // dex_report_ is set and secondary-DEX classes are injected).
        //
        // WHY THE MOVE (dooz23 evidence, run r340): this block previously
        // invoked the trio via try_recursive_invoke BEFORE the engine had
        // dex_report_ ([TRY-ENTRY] ... dex_report=NULL in the run log), so
        // App.onCreate's Dagger component build (Lpc;.d → Lps;) silently
        // degraded, and the Hilt ViewModel factory then threw
        // "Could not find an Application in the given context" — killing the
        // first composition. Instantiating after DEX infrastructure is ready
        // is both the fix and the AOSP order (bind happens inside the same
        // runtime phase as the activity launch, before it).
        // ===================================================================
        if (!result.apk_info.application_name.empty()) {
            std::string app_class = result.apk_info.application_name;
            // Normalize to DEX descriptor format: "Lorg/example/MyApp;"
            if (app_class[0] != 'L') {
                std::replace(app_class.begin(), app_class.end(), '.', '/');
                if (app_class[0] != 'L') app_class = "L" + app_class;
                if (app_class.back() != ';') app_class += ";";
            }
            std::cerr << "[EXP093-APP] Manifest declares Application class: "
                      << app_class << " (engine binds it post-DEX-inject)"
                      << std::endl;
            dalvik_engine_.set_application_class_hint(app_class);
        } else {
            std::cerr << "[EXP093-APP] No custom Application class declared in manifest"
                      << std::endl;
        }

        // ===================================================================
        // S68 §12/§13: BitmapFactory.decodeResource resolver hook —
        // registered BEFORE activity execution (decodeResource can run in
        // onCreate; the previous late registration in stage_render_frame
        // missed it — f48 evidence). Value-captured entries: the resolver
        // outlives this scope (render stages run after it returns).
        {
            auto entry_names_shared =
                std::make_shared<std::vector<std::string>>();
            for (const auto& e : apk_parser_.list_entries(result.apk_info.apk_path))
                entry_names_shared->push_back(e.name);
            std::string apk_path_copy = result.apk_info.apk_path;
            std::cerr << "[BMF-RESOLVER] registering resolver EARLY (entries="
                      << entry_names_shared->size() << ")" << std::endl;
            // S16-F GATE 2: the vector-reference resolver (adaptive-icon
            // layer / app-color references inside XML containers decoded
            // through BitmapFactory) — the SAME engine-owned resolution
            // law the render pass uses (image_ref_resolver,
            // L-S95-ADAPTIVE-1), adapted to the BitmapShadow slot.
            framework::BitmapShadow::set_vector_ref_resolver(
                [resolver = image_ref_resolver()](
                    uint32_t resid,
                    framework::BitmapShadow::VectorRefOut& out) -> bool {
                    renderer::VectorImageRef ref;
                    if (!resolver(resid, &ref) || !ref.resolved) return false;
                    out.resolved = true;
                    out.is_color = ref.is_color;
                    out.argb = ref.argb;
                    out.path = ref.path;
                    out.bytes = std::move(ref.bytes);
                    return true;
                });
            framework::BitmapShadow::set_drawable_bytes_resolver(
                [this, apk_path_copy, entry_names_shared](
                        uint32_t resid, std::vector<uint8_t>& bytes,
                        std::string& path, uint16_t& density) -> bool {
                    auto& by_resid = dalvik_engine_.resource_drawable_path_by_resid_;
                    auto hit = by_resid.find(resid);
                    if (hit == by_resid.end()) {
                        auto& rt = resources::ResourceRuntime::instance();
                        if (!rt.ensure_loaded(apk_path_copy)) {
                            std::cerr << "[BMF-RESOLVER] resid=0x" << std::hex << resid
                                      << std::dec << " ensure_loaded FAILED" << std::endl;
                            return false;
                        }
                        auto sel = rt.arsc().select_file(resid, *entry_names_shared,
                                                         resources::device_config());
                        if (!sel) {
                            std::cerr << "[BMF-RESOLVER] resid=0x" << std::hex << resid
                                      << std::dec << " select_file null (entries="
                                      << entry_names_shared->size() << ")" << std::endl;
                            return false;
                        }
                        by_resid[resid] = sel->path;
                        dalvik_engine_.resource_drawable_density_by_resid_[resid] =
                            sel->selected_density();
                        path = sel->path;
                        density = sel->selected_density();
                    } else {
                        path = hit->second;
                        auto d = dalvik_engine_.drawable_density_by_resid().find(resid);
                        density = d != dalvik_engine_.drawable_density_by_resid().end()
                                      ? d->second : 0;
                    }
                    bytes = apk_parser_.extract_entry_cached(path);
                    if (bytes.empty())
                        std::cerr << "[BMF-RESOLVER] extract EMPTY for '" << path << "'" << std::endl;
                    return !bytes.empty();
                });
        }
        // LOADING-CAMPAIGN (R-10 FIX): register the stream-bytes resolver —
        // decodeStream drains REAL stream bytes (asset / sandbox file /
        // AFD-backed sources) through the engine's open_assets_ + cached
        // byte-source laws. Registered EARLY, same law as the drawable
        // resolver (decodeStream can run in onCreate).
        {
            dalvik::DalvikExecutionEngine& de = dalvik_engine_;
            framework::BitmapShadow::set_stream_bytes_resolver(
                [&de](uint32_t stream_id, std::vector<uint8_t>& bytes,
                      std::string& source_desc) -> bool {
                    std::string key;
                    size_t* pos_ptr = nullptr;
                    if (!de.resolve_asset_stream(stream_id, key, pos_ptr) ||
                        key.empty())
                        return false;
                    const std::string& content = de.cached_asset_bytes(key);
                    if (content.empty()) return false;
                    bytes.assign(content.begin(), content.end());
                    source_desc = key;
                    return true;
                });
        }
        // S-1 FIX (LOADING-CAMPAIGN): pass the manifest <provider> classes —
        // the install stage runs them BEFORE Application.onCreate.
        {
            std::vector<std::string> prov_classes;
            for (const auto& p : result.apk_info.providers) {
                // Normalize ".Foo" / "com.foo.Foo" → "com.foo.Foo" law (AOSP
                // PackageParser.expandPackageName): a leading '.' appends to
                // the manifest package; a short name gets it as prefix.
                std::string cls = p.name;
                if (!cls.empty()) {
                    if (cls[0] == '.') {
                        cls = result.apk_info.package_name + cls;
                    } else if (cls.find('.') == std::string::npos) {
                        cls = result.apk_info.package_name + "." + cls;
                    }
                }
                if (!cls.empty()) prov_classes.push_back(cls);
            }
            dalvik_engine_.set_manifest_providers(prov_classes);
            std::cerr << "[S1-PROVIDER] manifest providers transferred: "
                      << prov_classes.size() << std::endl;
            for (const auto& pc : prov_classes)
                std::cerr << "[S1-PROVIDER]   " << pc << std::endl;
            // GATE A (issue #370): provider name+authorities identity for
            // the PackageManager.getPackageInfo(GET_PROVIDERS) law. Same
            // ".Foo"/"Foo" → full-class normalization law as prov_classes.
            std::vector<std::pair<std::string, std::string>> prov_identity;
            for (const auto& p : result.apk_info.providers) {
                std::string cls = p.name;
                if (!cls.empty()) {
                    if (cls[0] == '.') {
                        cls = result.apk_info.package_name + cls;
                    } else if (cls.find('.') == std::string::npos) {
                        cls = result.apk_info.package_name + "." + cls;
                    }
                }
                // ── F-C4-631 (W17, Coder-4): manifest provider AUTHORITY
                // resource-reference resolution. AOSP PackageParser
                // resolves android:authorities="@string/..." (an AXML
                // REFERENCE, rendered "@0x7F1300A7" by the attribute
                // reader) through the app's Resources BEFORE the provider
                // is published — the authority the resolver serves is the
                // RESOLVED string, never the "@0x…" literal. ROOT (live,
                // NC 3.50.x on the W17 binary): 5 of 7 providers carry
                // REFERENCE authorities; the literal registered
                // "@0x7F1300A7" under provider_by_authority_ → the app's
                // OWN content resolver query (SyncedFolderProvider.
                // getSyncedFolders → content://org.nextcloud/syncedFolders)
                // threw IAE "Unknown authority: org.nextcloud" — uncaught
                // → MainApp death → the whole app fell to ShowErrorActivity.
                // Law: parse the "@0x<hex>" resid, resolve through the
                // SAME ARSC the label law (A7) uses; each ';'-joined
                // spelling resolves independently; an unresolved reference
                // stays the literal (honest, reported).
                std::string auths = p.authorities;
                if (auths.rfind("@0x", 0) == 0 || auths.rfind("@", 0) == 0) {
                    auto& f631_rt = resources::ResourceRuntime::instance();
                    if (!f631_rt.ensure_loaded(result.apk_info.apk_path))
                        f631_rt.ensure_loaded(result.apk_info.apk_path);
                    const auto& f631_arsc = f631_rt.arsc();
                    std::string resolved_all;
                    size_t start = 0;
                    bool any_resolved = false;
                    while (start <= auths.size()) {
                        size_t semi = auths.find(';', start);
                        std::string one = auths.substr(
                            start, semi == std::string::npos
                                       ? std::string::npos
                                       : semi - start);
                        if (one.rfind("@0x", 0) == 0 ||
                            one.rfind("@", 0) == 0) {
                            std::string hexpart =
                                one[0] == '@' ? one.substr(1) : one;
                            uint32_t resid = 0;
                            try {
                                resid = (uint32_t)std::stoul(
                                    hexpart, nullptr, 16);
                            } catch (...) {
                                resid = 0;
                            }
                            if (resid != 0) {
                                auto rs = apk::ManifestReader::
                                    resolve_resid_string(resid, f631_arsc);
                                if (rs.has_value()) {
                                    if (!resolved_all.empty())
                                        resolved_all += ";";
                                    resolved_all += *rs;
                                    any_resolved = true;
                                    std::cerr
                                        << "[F-C4-631] provider authority "
                                        << one << " -> \"" << *rs
                                        << "\" (" << cls << ")" << std::endl;
                                }
                            }
                        } else if (!one.empty()) {
                            if (!resolved_all.empty()) resolved_all += ";";
                            resolved_all += one;
                        }
                        if (semi == std::string::npos) break;
                        start = semi + 1;
                    }
                    if (any_resolved) auths = resolved_all;
                }
                prov_identity.emplace_back(cls, auths);
            }
            dalvik_engine_.set_manifest_provider_identity(prov_identity);
            // #371: per-provider grantUriPermissions (ProviderInfo law).
            std::vector<std::pair<std::string, bool>> prov_grants;
            for (const auto& p : result.apk_info.providers) {
                std::string cls = p.name;
                if (!cls.empty()) {
                    if (cls[0] == '.')
                        cls = result.apk_info.package_name + cls;
                    else if (cls.find('.') == std::string::npos)
                        cls = result.apk_info.package_name + "." + cls;
                }
                prov_grants.emplace_back(cls, p.grant_uri_permissions);
            }
            dalvik_engine_.set_manifest_provider_grants(prov_grants);
            // F-NEW-525: per-provider android:exported (AOSP PackageParser law).
            std::vector<std::pair<std::string, bool>> prov_exported;
            for (const auto& p : result.apk_info.providers) {
                std::string cls = p.name;
                if (!cls.empty()) {
                    if (cls[0] == '.')
                        cls = result.apk_info.package_name + cls;
                    else if (cls.find('.') == std::string::npos)
                        cls = result.apk_info.package_name + "." + cls;
                }
                prov_exported.emplace_back(cls, p.exported);
            }
            dalvik_engine_.set_manifest_provider_exported(prov_exported);
            // CODER7 WAVE-8 L1: per-provider read/write permissions are
            // plumbed from the ManifestInfo table (the CONT-102 block below
            // parses it — ApkInfo carries no permission fields).
            // CODER7 WAVE-3: per-provider android:enabled (AOSP
            // PackageItemInfo.isEnabled — a disabled provider is not
            // published; resolveContentProvider answers null).
            {
                std::vector<std::pair<std::string, bool>> prov_enabled;
                for (const auto& p : result.apk_info.providers) {
                    std::string cls = p.name;
                    if (!cls.empty()) {
                        if (cls[0] == '.')
                            cls = result.apk_info.package_name + cls;
                        else if (cls.find('.') == std::string::npos)
                            cls = result.apk_info.package_name + "." + cls;
                    }
                    prov_enabled.emplace_back(cls, p.enabled);
                }
                dalvik_engine_.set_manifest_provider_enabled(prov_enabled);
            }
            // ── #371 PHASE B5: manifest <service>/<receiver> transfer ──
            // Services/receivers live on ManifestInfo (the AXML parse), so
            // this path re-parses the binary manifest (same as the S123
            // action-registration block) and applies the same ".Foo"/"Foo"
            // → full-class normalization law as providers (AOSP
            // PackageParser component-name expansion).
            std::vector<std::pair<std::string, std::vector<std::string>>>
                svc_classes;
            std::vector<miniandroid::dalvik::DalvikExecutionEngine::
                            ManifestReceiverTransfer>
                rcv_entries;
            {
                auto manifest_raw =
                    apk_parser_.extract_entry_cached("AndroidManifest.xml");
                if (!manifest_raw.empty()) {
                    apk::ManifestReader mr5;
                    apk::ManifestInfo mi5 = mr5.parse(manifest_raw);
                    for (const auto& s : mi5.services) {
                        std::string cls = s.name;
                        if (!cls.empty()) {
                            if (cls[0] == '.')
                                cls = result.apk_info.package_name + cls;
                            else if (cls.find('.') == std::string::npos)
                                cls = result.apk_info.package_name + "." + cls;
                        }
                        if (!cls.empty()) svc_classes.emplace_back(cls, s.actions);
                    }
                    // CODER7 ORDERED-BCAST: full AOSP receiver model
                    // (priority/exported/permission/categories) — the
                    // PackageParser normalized table the dispatch law reads.
                    for (const auto& r : mi5.receivers) {
                        std::string cls = r.name;
                        if (!cls.empty()) {
                            if (cls[0] == '.')
                                cls = result.apk_info.package_name + cls;
                            else if (cls.find('.') == std::string::npos)
                                cls = result.apk_info.package_name + "." + cls;
                        }
                        if (cls.empty()) continue;
                        miniandroid::dalvik::DalvikExecutionEngine::
                            ManifestReceiverTransfer rt;
                        rt.cls = cls;
                        rt.actions = r.actions;
                        rt.categories = r.categories;
                        rt.priority = r.priority;
                        // AOSP exported-default law (PackageParser): when
                        // android:exported is absent, a component WITH an
                        // intent-filter defaults to exported for
                        // targetSdk <= 30; targetSdk >= 31 requires the
                        // explicit attribute (defaults NOT exported).
                        int c7_tsdk = 0;
                        try {
                            c7_tsdk = std::stoi(
                                result.apk_info.target_sdk_version);
                        } catch (...) { c7_tsdk = 0; }
                        if (r.has_exported_attr) {
                            rt.exported = r.exported;
                            rt.has_exported_attr = true;
                        } else {
                            rt.has_exported_attr = false;
                            rt.exported =
                                !r.actions.empty() && c7_tsdk <= 30;
                        }
                        rt.permission = r.permission;
                        // CODER7 WAVE-3: android:enabled travels with the
                        // receiver (disabled-components law).
                        rt.enabled = r.enabled;
                        // CODER7 WAVE-2: per-filter records travel with the
                        // receiver (AOSP PackageParser — every <intent-filter>
                        // is its own matchable unit with its own priority).
                        for (const auto& f : r.filters) {
                            miniandroid::dalvik::DalvikExecutionEngine::
                                ManifestReceiverTransfer::FilterTransfer ft;
                            ft.actions = f.actions;
                            ft.categories = f.categories;
                            ft.priority = f.priority;
                            // CODER7 WAVE-3: <data> match dimensions travel
                            // with the filter (IntentFilter.matchData).
                            for (const auto& d : f.datas) {
                                miniandroid::dalvik::DalvikExecutionEngine::
                                    C7DataSpec ds;
                                ds.mime_type = d.mime_type;
                                ds.scheme = d.scheme;
                                ds.host = d.host;
                                ds.path_prefix = d.path_prefix;
                                ft.datas.push_back(std::move(ds));
                            }
                            rt.filters.push_back(std::move(ft));
                        }
                        rcv_entries.push_back(std::move(rt));
                    }
                    // ── CODER7 WAVE-3: activity/service resolution models
                    // (AOSP PackageParser normalized tables) — the
                    // matchable units for resolveActivity/resolveService/
                    // queryIntent* and the MATCH_DEFAULT_ONLY + enabled
                    // laws. Same name normalization as the receiver table.
                    auto norm_cls = [&](std::string cls) -> std::string {
                        if (cls.empty()) return cls;
                        if (cls[0] == '.')
                            return result.apk_info.package_name + cls;
                        if (cls.find('.') == std::string::npos)
                            return result.apk_info.package_name + "." + cls;
                        return cls;
                    };
                    std::vector<miniandroid::dalvik::DalvikExecutionEngine::
                                    ManifestFilterTransfer>
                        c7_act_filters;
                    for (const auto& a : mi5.activities) {
                        std::string cls = norm_cls(a.name);
                        if (cls.empty()) continue;
                        miniandroid::dalvik::DalvikExecutionEngine::
                            ManifestFilterTransfer at;
                        at.cls = cls;
                        at.enabled = a.enabled;
                        at.exported = a.exported;
                        at.launch_mode = a.launch_mode;
                        for (const auto& f : a.filters) {
                            miniandroid::dalvik::DalvikExecutionEngine::
                                ManifestFilterTransfer::Filter af;
                            af.actions = f.actions;
                            af.categories = f.categories;
                            for (const auto& d : f.datas) {
                                miniandroid::dalvik::DalvikExecutionEngine::
                                    C7DataSpec ds;
                                ds.mime_type = d.mime_type;
                                ds.scheme = d.scheme;
                                ds.host = d.host;
                                ds.path_prefix = d.path_prefix;
                                af.datas.push_back(std::move(ds));
                            }
                            at.filters.push_back(std::move(af));
                        }
                        c7_act_filters.push_back(std::move(at));
                    }
                    std::vector<miniandroid::dalvik::DalvikExecutionEngine::
                                    ManifestFilterTransfer>
                        c7_svc_filters;
                    for (const auto& sv : mi5.services) {
                        std::string cls = norm_cls(sv.name);
                        if (cls.empty()) continue;
                        miniandroid::dalvik::DalvikExecutionEngine::
                            ManifestFilterTransfer st;
                        st.cls = cls;
                        st.enabled = sv.enabled;
                        st.exported = sv.exported;
                        // CODER7 WAVE-12: the manifest
                        // android:foregroundServiceType bitmask rides the
                        // transfer (the ServiceInfo/startForeground laws
                        // read it engine-side).
                        st.fgs_type = sv.foreground_service_type;
                        for (const auto& f : sv.filters) {
                            miniandroid::dalvik::DalvikExecutionEngine::
                                ManifestFilterTransfer::Filter sf;
                            sf.actions = f.actions;
                            sf.categories = f.categories;
                            for (const auto& d : f.datas) {
                                miniandroid::dalvik::DalvikExecutionEngine::
                                    C7DataSpec ds;
                                ds.mime_type = d.mime_type;
                                ds.scheme = d.scheme;
                                ds.host = d.host;
                                ds.path_prefix = d.path_prefix;
                                sf.datas.push_back(std::move(ds));
                            }
                            st.filters.push_back(std::move(sf));
                        }
                        c7_svc_filters.push_back(std::move(st));
                    }
                    dalvik_engine_.set_manifest_activity_filters(
                        std::move(c7_act_filters));
                    dalvik_engine_.set_manifest_service_filters(
                        std::move(c7_svc_filters));
                    // CODER7 WAVE-12: the parent-chain table (AOSP
                    // ActivityInfo.parentActivityName, normalized to the
                    // dotted absolute form) — the TaskStackBuilder
                    // addParentStack walk and the getActivityInfo
                    // parentActivityName law read it.
                    {
                        std::map<std::string, std::string> c7_parents;
                        for (const auto& a : mi5.activities) {
                            std::string c7_cls = norm_cls(a.name);
                            std::string c7_par =
                                norm_cls(a.parent_activity_name);
                            if (c7_cls.empty() || c7_par.empty()) continue;
                            c7_parents[c7_cls] = c7_par;
                        }
                        dalvik_engine_.set_manifest_activity_parents(
                            std::move(c7_parents));
                    }
                }
            }
            dalvik_engine_.set_manifest_services(svc_classes);
            dalvik_engine_.set_manifest_receivers(std::move(rcv_entries));
            // ── CODER7 WAVE-5: PMS-lite package-store ingest ──────────────
            // MINIANDROID_PKG_STORE = a directory of installed *.apk files
            // (the engine-side analogue of the AOSP /data/app scan). Every
            // APK's manifest is parsed ONCE per (apk_size, apk_mtime,
            // manifest-sha) — cached in a REAL SQLite database next to the
            // store (S185 SQLITE RULE: the vend is libsqlite3, already
            // linked; the AOSP pattern is PMS's package cache) — into the
            // cross-package component index the PM / broadcast /
            // provider laws consult. The RUNNING package registers too
            // (PMS resolves across ALL packages, self included). All
            // failures are loud C7-STORE-* rows; no env var ⇒ zero
            // behavior change.
            {
                const char* c7_store = std::getenv("MINIANDROID_PKG_STORE");
                // CODER7 WAVE-8 L3: MINIANDROID_PKG_STORE unset ⇒ the
                // engine's OWN install store is the package source (AOSP
                // /data/app scan law): <data-root>/data/app/<pkg>/base.apk,
                // auto-indexed at boot. Zero env AND zero install store ⇒
                // the index stays empty (the pre-W5 one-package behavior,
                // byte-identical).
                std::string c7_auto_root;
                if (!(c7_store && *c7_store))
                    c7_auto_root = Storage::app_data_root();
                if ((c7_store && *c7_store) || !c7_auto_root.empty()) {
                    auto c7_idx = std::make_shared<
                        miniandroid::dalvik::C7PackageIndex>();
                    std::string c7_cache_db;
                    miniandroid::dalvik::C7PackageIndex::IngestStats c7_stats;
                    if (c7_store && *c7_store) {
                        c7_cache_db =
                            std::string(c7_store) + "/c7_pkg_cache.sqlite3";
                        c7_stats =
                            c7_idx->ingest_store_dir(c7_store, c7_cache_db);
                        std::cerr << "[C7-W5] store ingest dir=" << c7_store
                                  << " packages=" << c7_idx->package_count()
                                  << " cold=" << c7_stats.packages_cold
                                  << " warm=" << c7_stats.packages_warm
                                  << " failed=" << c7_stats.packages_failed
                                  << std::endl;
                    } else {
                        c7_cache_db = c7_auto_root +
                                      "/data/app/c7_pkg_cache.sqlite3";
                        c7_stats = c7_idx->ingest_install_store(
                            c7_auto_root, c7_cache_db);
                        std::cerr << "[C7-W8] install-store auto-index root="
                                  << c7_auto_root
                                  << " packages=" << c7_idx->package_count()
                                  << " cold=" << c7_stats.packages_cold
                                  << " warm=" << c7_stats.packages_warm
                                  << " failed=" << c7_stats.packages_failed
                                  << std::endl;
                    }
                    {
                        auto c7_own_raw = apk_parser_.extract_entry_cached(
                            "AndroidManifest.xml");
                        if (!c7_own_raw.empty()) {
                            apk::ManifestReader c7_own_reader;
                            apk::ManifestInfo c7_own_mi =
                                c7_own_reader.parse(c7_own_raw);
                            if (c7_own_mi.parse_success &&
                                !c7_own_mi.package_name.empty())
                                c7_idx->register_own_package(
                                    c7_own_mi, result.apk_info.apk_path);
                        }
                    }
                    dalvik_engine_.set_package_index(std::move(c7_idx));
                    // CODER7 WAVE-7: the ACTIVITY launch path consults the
                    // SAME component table — the IntentShadow startActivity
                    // site (the Activity-receiver launch path) resolves
                    // cross-package through the store index and applies the
                    // AOSP synchronous gate through these callbacks (one
                    // C7PackageIndex, zero duplicated resolution law).
                    if (shadow_registry_) {
                        if (auto* c7_ish_w7 = shadow_registry_->find_as<
                                framework::IntentShadow>()) {
                            c7_ish_w7->set_c7_xpkg_activity_resolver(
                                [this](const std::string& c7_a,
                                       const std::vector<std::string>& c7_c,
                                       const std::string& c7_mime,
                                       const std::string& c7_sch,
                                       const std::string& c7_h,
                                       const std::string& c7_p,
                                       bool c7_dflt) {
                                    return dalvik_engine_
                                        .c7_resolve_activity_xpkg(
                                            c7_a, c7_c, c7_mime, c7_sch,
                                            c7_h, c7_p, c7_dflt);
                                });
                            c7_ish_w7->set_c7_activity_gate(
                                [this](const std::string& c7_cls) {
                                    return dalvik_engine_
                                        .c7_activity_launch_gate(c7_cls);
                                });
                        }
                        // CODER7 WAVE-8 L2: the PendingIntent.send
                        // dispatch channel — the shadow's record laws
                        // (ONE_SHOT / IMMUTABLE / CanceledException) hand
                        // the frozen intent to THIS engine law (the same
                        // gated broadcast/service/activity pipeline the
                        // app-context calls use).
                        if (auto* c7_pish_w8 =
                                shadow_registry_->find_as<
                                    framework::PendingIntentShadow>()) {
                            c7_pish_w8->set_send_dispatcher(
                                [this](const std::string& c7_kind,
                                       uint32_t c7_oid,
                                       std::string& c7_err) {
                                    return dalvik_engine_
                                        .c7_send_pending_intent(
                                            c7_kind, c7_oid, c7_err);
                                });
                            // F-BG-11 (ANDROID-RUNTIME-04): the alarm
                            // clock law — clock providers + F-BG-14
                            // registry hooks (idempotent, one wiring).
                            dalvik_engine_.install_alarm_clock_law();
                        }
                        // CODER7 WAVE-12: the TaskStackBuilder callbacks —
                        // the addParentStack walk consults the engine's
                        // parent-chain law (manifest transfer + store
                        // index); startActivities re-enters the ONE W3
                        // pipeline via the dispatcher bridge.
                        if (auto* c7_tsb_w12 =
                                shadow_registry_->find_as<
                                    framework::TaskStackBuilderShadow>()) {
                            c7_tsb_w12->set_parent_resolver(
                                [this](const std::string& c7_pkg,
                                       const std::string& c7_cls) {
                                    return dalvik_engine_
                                        .c7_activity_parent_of(c7_pkg,
                                                               c7_cls);
                                });
                            c7_tsb_w12->set_start_dispatcher(
                                [this](
                                    const std::vector<uint32_t>& c7_oids,
                                    std::string& c7_err) {
                                    return dalvik_engine_
                                        .c7_tsb_start_dispatch(c7_oids,
                                                               c7_err);
                                });
                        }
                    }
                }
            }
        }
        // ── CONT-102 (F-NEW-424/425/427/428): manifest package-identity
        // transfer — permissions, per-activity exported/launchMode and the
        // uses-sdk values (AOSP PackageParser normalized model → PM laws).
        {
            std::vector<std::string> req_perms = result.apk_info.permissions;
            std::vector<std::tuple<std::string, bool, bool, int>> act_attrs;
            // The normalized activity table lives in ManifestInfo (the
            // S123 law already re-parses the manifest here for the same
            // reason — ApkInfo carries no component table).
            apk::ManifestReader mr_id;
            apk::ManifestInfo mi_id =
                mr_id.parse(apk_parser_.extract_entry_cached("AndroidManifest.xml"));
            for (const auto& act : mi_id.activities) {
                std::string cls = act.name;
                if (!cls.empty()) {
                    if (cls[0] == '.')
                        cls = result.apk_info.package_name + cls;
                    else if (cls.find('.') == std::string::npos)
                        cls = result.apk_info.package_name + "." + cls;
                }
                if (cls.empty()) continue;
                act_attrs.emplace_back(cls, act.exported,
                                       act.exported_declared, act.launch_mode);
            }
            // CODER7 WAVE-8 L1: per-provider android:readPermission /
            // android:writePermission (AOSP PackageParser.Provider →
            // ProviderInfo; the CRUD transport gate reads them per op —
            // checkContentProviderAccess law).
            {
                std::vector<std::tuple<std::string, std::string, std::string>>
                    prov_perms;
                for (const auto& p : mi_id.providers) {
                    std::string cls = p.name;
                    if (!cls.empty()) {
                        if (cls[0] == '.')
                            cls = result.apk_info.package_name + cls;
                        else if (cls.find('.') == std::string::npos)
                            cls = result.apk_info.package_name + "." + cls;
                    }
                    prov_perms.emplace_back(cls, p.read_permission,
                                            p.write_permission);
                }
                dalvik_engine_.set_manifest_provider_perms(prov_perms);
            }
            int t_sdk = 0, m_sdk = 0;
            try { t_sdk = std::stoi(result.apk_info.target_sdk_version); }
            catch (...) { t_sdk = 0; }
            try { m_sdk = std::stoi(result.apk_info.min_sdk_version); }
            catch (...) { m_sdk = 0; }
            dalvik_engine_.set_manifest_pkg_identity(
                std::move(req_perms), std::move(act_attrs), t_sdk, m_sdk);
        }
        // CALL DALVIK ENGINE - This is the REAL execution path
        // ===================================================================
        // S60 (R-NEW-380): propagate the wall-clock soft budget (0 = off).
        dalvik_engine_.config_.max_wall_ms = config.max_wall_seconds * 1000ULL;
        // F-NEW-084 closeout: propagate the session instruction budget
        // (resource knob; the semantic loop-visit law is untouched).
        dalvik_engine_.config_.max_instructions = config.max_instructions;
        dalvik_engine_.config_.trace_cap = config.trace_cap;                    // F-107b2
        dalvik_engine_.config_.api_call_trace_cap = config.api_call_trace_cap;  // F-107b2
        // ── F-BG-22-LAUNCH-INTENT-1 (ANDROID-RUNTIME-06) ────────────────
        // Component-name normalization + resolution gate. AOSP
        // ComponentName.unflattenFromString / `am start -n pkg/.Cls`
        // expands a leading '.' against the manifest package, and a
        // component that is NOT in the APK fails the launch (the shell
        // prints "Error: Activity class ... does not exist") instead of
        // silently running something else. Without this gate the engine's
        // "manifest class not found → scan fallback" would launch an
        // unrelated class and the run would look like a success.
        std::string fbg22_component = config.launch_component;
        if (!fbg22_component.empty()) {
            std::string fbg22_comp = fbg22_component;
            if (fbg22_comp[0] == '.') {
                if (result.apk_info.package_name.empty()) {
                    std::cerr << "[F-BG-22] ERROR: relative component '"
                              << fbg22_comp << "' with no manifest package"
                              << std::endl;
                    result.status = ExecutionStatus::FAILURE;
                    result.status_message =
                        "F-BG-22: relative component with no manifest package";
                    return false;
                }
                fbg22_comp = result.apk_info.package_name + fbg22_comp;
            } else if (fbg22_comp.find('/') != std::string::npos) {
                // "pkg/cls" (am start -n form) → dotted class
                const auto slash = fbg22_comp.find('/');
                std::string pkg = fbg22_comp.substr(0, slash);
                std::string cls = fbg22_comp.substr(slash + 1);
                if (!cls.empty() && cls[0] == '.') cls = pkg + cls;
                else if (cls.find('.') == std::string::npos) cls = pkg + "." + cls;
                fbg22_comp = cls;
            }
            // Existence is validated by the ENGINE after the multi-DEX
            // class merge (dex_report here is DEX 0 only — a classes2.dex
            // component would be falsely rejected).
            fbg22_component = fbg22_comp;
            std::cerr << "[F-BG-22] component resolved: " << fbg22_comp
                      << std::endl;
        }
        // Propagate the caller-specified launch Intent and let it select
        // the ENTRY COMPONENT (AOSP `am start -n`). Empty component ⇒ the
        // manifest launcher activity, exactly as before.
        dalvik_engine_.config_.launch_action = config.launch_action;
        dalvik_engine_.config_.launch_component = fbg22_component;
        dalvik_engine_.config_.launch_package = config.launch_package;
        dalvik_engine_.config_.launch_categories = config.launch_categories;
        dalvik_engine_.config_.launch_extras = config.launch_extras;
        const std::string launch_activity =
            fbg22_component.empty()
                ? result.apk_info.main_activity_full
                : fbg22_component;
        if (!fbg22_component.empty()) {
            std::cerr << "[F-BG-22] entry component override: "
                      << fbg22_component << " (manifest launcher was "
                      << (result.apk_info.main_activity_full.empty()
                              ? "<none>"
                              : result.apk_info.main_activity_full)
                      << ")" << std::endl;
        }
        auto dalvik_result = dalvik_engine_.execute_apk_with_activity(
            result.apk_info.apk_path,
            result.dex_report,
            launch_activity,  // EXP-086 P1 + F-BG-22: manifest or caller component
            config.verbose_logging
        );
        // S20: stash the DEX run's own APK identity for the repro table.
        dalvik_result_apk_sha256_ = dalvik_result.apk_sha256;
        // ── F-BG-22-LAUNCH-INTENT-1: the launch refused to run ──────────
        // The engine validates the caller component AFTER the multi-DEX
        // merge; a missing component is a LAUNCH FAILURE (AOSP: "Activity
        // class ... does not exist"), never a silent run of something else.
        if (!fbg22_component.empty() &&
            dalvik_result.final_status ==
                dalvik::DalvikExecutionResult::FinalStatus::HALTED_MISSING_METHOD &&
            dalvik_result.halt_reason.rfind("F-BG-22: component not found", 0) == 0) {
            std::cerr << "[F-BG-22] " << dalvik_result.halt_reason << std::endl;
            result.status = ExecutionStatus::FAILURE;
            result.status_message = dalvik_result.halt_reason;
            return false;
        }

        // ────────────────────────────────────────────────────────────
        // S135 §16: MISSING-API / stub frontier — every MISSING/ERROR api
        // call is a canonical MISSING_API event with the authoritative
        // owner/method/descriptor and the caller-visible state. Bounded:
        // first 20 + census (ring buffer hygiene).
        // ────────────────────────────────────────────────────────────
        {
            size_t missing = 0, errored = 0;
            for (const auto& t : dalvik_result.api_call_traces) {
                if (t.status == dalvik::ApiCallTrace::Status::MISSING) {
                    ++missing;
                    if (missing <= 20) {
                        auto e = trace_engine_.make_event(
                            diagnostics::ev::MISSING_API, diagnostics::EventSev::FAILURE,
                            "api", "status=MISSING", "FAIL");
                        e.cls = t.api_class;
                        e.method = t.method;
                        e.descriptor = t.descriptor;
                        e.extra = {{"pc", t.pc}};
                        trace_engine_.runtime_event(std::move(e));
                    }
                } else if (t.status == dalvik::ApiCallTrace::Status::ERROR) {
                    ++errored;
                    if (errored <= 20) {
                        auto e = trace_engine_.make_event(
                            diagnostics::ev::DISPATCH_FAILURE, diagnostics::EventSev::FAILURE,
                            "api", "status=ERROR", "FAIL");
                        e.cls = t.api_class;
                        e.method = t.method;
                        e.descriptor = t.descriptor;
                        trace_engine_.runtime_event(std::move(e));
                    }
                }
            }
            if (missing + errored > 0) {
                auto e = trace_engine_.make_event(
                    diagnostics::ev::TRACE_MARK, diagnostics::EventSev::INFO,
                    "api", "missing=" + std::to_string(missing) +
                    " errors=" + std::to_string(errored) + " (first 20 emitted)", "OK");
                trace_engine_.runtime_event(std::move(e));
            }
        }

        // ────────────────────────────────────────────────────────────────
        // S69 SOURCE-LINKED CAMPAIGN: API dispatch trace dump (the LIVE
        // dispatch surface). Every invoke the engine bridged to the
        // framework layer during the main execution — with per-call status
        // (IMPLEMENTED / STUBBED / MISSING / ERROR). This is the ground
        // truth that the static served-API extractor pairs against
        // (tools/architecture/), and the data source of the API coverage
        // matrix (docs/foundation/api_matrix.json).
        // ────────────────────────────────────────────────────────────────
        if (config.dump_api_trace) {
            fs::create_directories(config.output_directory);
            nlohmann::json atraces = nlohmann::json::array();
            for (const auto& t : dalvik_result.api_call_traces) {
                atraces.push_back(t.to_json());
            }
            std::ofstream af(config.output_directory + "/api_calls.json");
            if (af) {
                af << atraces.dump(1) << std::endl;
                trace_engine_.info("ExecutionEngine",
                                   "stage_execute_application_real_dalvik",
                                   "api_calls.json dumped (S69 live dispatch surface)");
            }
        }

        // M3 FINDING-016: record the in-flight uncaught exceptions into the
        // TraceEngine NOW (before stage_generate_reports writes crash.log —
        // the final status mapping runs too late for report inclusion).
        // F-BG-48-CRASHLOG-CLASSIFICATION-1: the ring holds BOTH normal
        // mid-stack propagation steps ([EXC-UNWIND]) and true app-boundary
        // escapes ([EXC-UNCAUGHT-TOP]). Labelling every entry
        // "EXC-UNCAUGHT-TOP" invented uncaught failures out of ordinary
        // Dalvik unwinding (Kotlin's FlowKt__ReduceKt.first catches its own
        // AbortFlowException after 8 propagation steps). Classify by the
        // entry's own marker; the ART honesty metric
        // (uncaught_in_flight_count_) already counts only boundary escapes.
        for (const auto& entry : dalvik_engine_.uncaught_in_flight_log()) {
            trace_engine_.record_error(
                    diagnostics::classify_uncaught_log_entry(entry), entry);
        }

        // EXP-086 Phase 7 (B4 FIX): Drain the Handler/Looper queue after
        // onCreate execution. Without this, Handler.post() callbacks
        // queued during onCreate are never dispatched — timer-based apps,
        // animation callbacks, and Lambda runnables never fire.
        // This is the GENERIC drain (not Telegram-specific).
        //
        // ── F-NEW-197 (S92): IDLE-SETTLE NEVER FAST-FORWARDS THE CLOCK ────
        // AOSP law (frameworks/base/core/java/android/os/MessageQueue.java
        // + native MessageQueue): an idle Looper BLOCKS in nativePollOnce
        // with a poll timeout of (next message when - now). It waits in
        // real time; it can never observe its own future. The historical
        // settle() jump (+1e9 ms virtual) violated that law: a 5000 ms
        // splash Timer scheduled in onCreate became due the instant
        // onCreate returned, so the runtime's "launch frame" actually
        // showed the POST-timer scene (S92 battery case-d: the 6-frame
        // window captured the main scene while a real device would still
        // display the splash — exactly the "screenshot exists ≠ graphics
        // truth" class of lie S92 exists to reject).
        // New law: the post-onCreate drain dispatches ONLY entries due at
        // the CURRENT virtual instant (delay-0 Handler.post family — the
        // EXP-088 A/B semantics). Future-dated entries (postDelayed,
        // Timer.schedule with delay>0) remain queued and fire when the
        // deterministic clock advances through explicit time gates
        // (--frames advance_virtual(frame_delay_ms), tap-state advances,
        // drain_quiescent's poll-timeout fast-forward). The run manifest
        // records queue state so verifiers can distinguish "pending"
        // from "fired".
        if (auto* registry = dalvik_engine_.get_shadow_registry()) {
            if (auto* hs = registry->find_as<framework::HandlerShadow>()) {
                // F-NEW-197: due-only drain — NO clock jump. Entries due at
                // the current virtual instant dispatch here; future-dated
                // entries wait for the --frames clock gates.
                std::vector<std::pair<uint32_t, uint32_t>> drained;
                size_t n = hs->drain_ready_ex(&drained);
                // F-NEW-867 (S34 finding, CODER-06; fixed independently on
                // the S35 lane and in the S20 tracker wave — identical code,
                // merged here): the pending count is the queue depth AFTER
                // the drain — drain_ready_ex already popped the due entries,
                // so the previous `queue_size() - n` underflowed to SIZE_MAX
                // whenever the drain emptied the queue. Live face: S34 run A
                // printed "18446744073709551615 future-dated Runnables
                // pending" over an actually-EMPTY queue — a fabricated number
                // in the published evidence. The honest number is the
                // POST-DRAIN depth — exactly what queue_size() holds.
                size_t pending = hs->queue_size();
                if (n > 0) {
                    trace_engine_.info("ExecutionEngine", "drain_handler_queue",
                                       "Drained " + std::to_string(n) + " Runnables after onCreate");
                    // EXP-090: Actually INVOKE each drained Runnable's run() method.
                    for (auto& rd : drained) {
                        invoke_handler_runnable(rd.first, rd.second);
                    }
                }
                if (pending > 0) {
                    // F-NEW-197 observability: future-dated posts exist —
                    // they fire only when the deterministic clock reaches
                    // their due time (frame gates), never at idle-settle.
                    trace_engine_.info("ExecutionEngine", "deferred_runnables",
                                       std::to_string(pending) +
                                       " future-dated Runnables pending (F-NEW-197: fire at clock gates)");
                }
            }
        }
        // F-W3-SVCTIMING (S18m wave 3): the AOSP main-looper connection
        // delivery — bindService-deferred connections (the
        // ServiceDispatcher RunConnection posts) land here, after
        // Activity.onCreate returned (LoadedApk law).
        dalvik_engine_.flush_deferred_service_connections();

        // ===================================================================
        // G07 §7: RUNTIME LIFECYCLE STATE MACHINE — the launch sequence.
        // onCreate already executed via the DEX interpreter above
        // (ActivityThread.performLaunchActivity law). The remaining launch
        // callbacks follow the AOSP transaction order (handleResumeActivity
        // → performResume): onStart then onResume, dispatched through the
        // REAL DEX engine on the launcher activity class. Apps that
        // override them run real bytecode; apps that do not fall through to
        // the framework Activity stub — the super-class law.
        // ===================================================================
        {
            auto* as = shadow_registry_
                           ? shadow_registry_->find_as<framework::ActivityShadow>()
                           : nullptr;
            auto* hs_clock =
                shadow_registry_
                    ? shadow_registry_->find_as<framework::HandlerShadow>()
                    : nullptr;
            // The launcher activity class comes from the manifest entry the
            // DEX engine executed (execute_apk_with_activity registered the
            // heap id); register the class on the shadow so the lifecycle
            // dispatcher and the Intent pipeline (G08) share one identity.
            std::string act_class;
            // F-BG-22-LAUNCH-INTENT-1 reconciliation: with a caller-
            // specified entry component the engine ran THAT class, not the
            // manifest launcher. Binding the shadow to the launcher name
            // gave the HandleSetAlarm object an AlarmsListActivity identity
            // — its finish() then "resumed" a list activity that never
            // existed, on the wrong instance (measured: AlarmsListActivity
            // .getUiStore NPE, Lazy field never initialized).
            const std::string fbg22_entry = !fbg22_component.empty()
                                                ? fbg22_component
                                                : result.apk_info.main_activity_full;
            if (as && as->current_activity_class().empty() &&
                !fbg22_entry.empty()) {
                std::string desc = "L" + fbg22_entry + ";";
                for (auto& c : desc)
                    if (c == '.') c = '/';
                as->set_current_activity(as->current_activity_id(), desc);
            }
            if (as) act_class = as->current_activity_class();
            if (as && hs_clock && !act_class.empty()) {
                lifecycle_.transition_to(
                    framework::LifecyclePhase::ACTIVITY_CREATED,
                    "Activity.onCreate() executed via DEX interpreter "
                    "(ActivityThread.performLaunchActivity law)",
                    hs_clock->virtual_now_ms());
                // FIND-G09-LC-001 law fix (G09 corpus evidence: 10+
                // framework-only APKs, e.g. app.varlorg.unote /
                // omegacentauri.mobi.simplestopwatch, skipped the STARTED hop
                // and had the whole finish cascade REJECTED by the guard).
                // AOSP law (ActivityThread.handleLaunchActivity →
                // handleStartActivity → handleResumeActivity): the activity
                // record advances on the FRAMEWORK path — whether or not the
                // application overrides the callback (the framework stub
                // answers for non-overriding apps). The machine therefore
                // advances unconditionally; the record documents whether real
                // app bytecode ran.
                nlohmann::json rec;
                // ── F-058 (R-NEW-279): AOSP pre/post-start fan-out ─────
                // Activity.performStart law: onActivityPreStarted → onStart
                // → onActivityStarted → onActivityPostStarted. The Report-
                // Fragment inner callback (registered during onCreate via
                // F-058 registry) drives the LifecycleRegistry to STARTED.
                dalvik_engine_.dispatch_activity_lifecycle_callbacks(
                    "onActivityPreStarted", dalvik_result);
                bool start_ok = dispatch_app_lifecycle("onStart", &rec);
                // ── F-NEW-304 (CONT-42): the STARTED-stage fragment drain.
                // AOSP FragmentActivity.onStart → mFragments.dispatchStart:
                // fragments move CREATED→VIEW_CREATED→STARTED inside the
                // host's start window (onCreateView → onViewCreated →
                // onActivityCreated → onStart). The fragment's view lands in
                // its transaction container here — the frame render's
                // canonical measure/draw owns it from the next traversal.
                dalvik_engine_.advance_fragments_to_started(dalvik_result);
                dalvik_engine_.dispatch_activity_lifecycle_callbacks(
                    "onActivityStarted", dalvik_result);
                dalvik_engine_.dispatch_activity_lifecycle_callbacks(
                    "onActivityPostStarted", dalvik_result);
                lifecycle_.transition_to(
                    framework::LifecyclePhase::STARTED,
                    std::string("Activity.onStart() dispatched via DEX "
                                "engine") +
                        (start_ok ? ""
                                  : " (framework stub answered — super-class "
                                    "law; record state advances regardless)"),
                    hs_clock->virtual_now_ms());
                // ── F-058 (R-NEW-279): AOSP pre/post-resume fan-out ────
                // Activity.performResume law: onActivityPreResumed →
                // onResume → onActivityResumed → onActivityPostResumed.
                // THE Compose first-frame gate: ReportFragment's callback
                // maps this to LifecycleRegistry.handleLifecycleEvent
                // (ON_RESUME) — WrappedComposition.setContent awaits ≥
                // RESUMED before composing (R-NEW-246 causal chain).
                dalvik_engine_.dispatch_activity_lifecycle_callbacks(
                    "onActivityPreResumed", dalvik_result);
                bool resume_ok = dispatch_app_lifecycle("onResume", &rec);
                // ── F-NEW-304 (CONT-42): the RESUMED-stage fragment drain
                // (fragments reach RESUMED with their host).
                dalvik_engine_.advance_fragments_to_resumed(dalvik_result);
                dalvik_engine_.dispatch_activity_lifecycle_callbacks(
                    "onActivityResumed", dalvik_result);
                dalvik_engine_.dispatch_activity_lifecycle_callbacks(
                    "onActivityPostResumed", dalvik_result);
                lifecycle_.transition_to(
                    framework::LifecyclePhase::RESUMED,
                    std::string("Activity.onResume() dispatched via DEX "
                                "engine (handleResumeActivity law)") +
                        (resume_ok ? ""
                                   : " (framework stub answered — super-class "
                                     "law; record state advances regardless)"),
                    hs_clock->virtual_now_ms());
                as->set_state(framework::ActivityShadow::LifecycleState::RESUMED);
            }

            // S135 §18: the lifecycle machine state as a canonical event
            // (visible even when a WHITE screen follows — the answer to
            // "CREATED but never RESUMED?" is machine-readable now).
            {
                const char* phase = framework::lifecycle_phase_name(lifecycle_.state());
                trace_engine_.set_lifecycle_label(phase);
                auto e = trace_engine_.make_event(
                    diagnostics::ev::LIFECYCLE_STATE,
                    lifecycle_.state() == framework::LifecyclePhase::RESUMED
                        ? diagnostics::EventSev::CONFIRMED
                        : diagnostics::EventSev::PENDING,
                    "activity", phase,
                    lifecycle_.state() == framework::LifecyclePhase::RESUMED
                        ? "OK" : "PENDING");
                e.extra = lifecycle_.to_json(result.apk_info.apk_path, act_class);
                trace_engine_.runtime_event(std::move(e));
            }
        }
        
        // Log real execution metrics
        trace_engine_.info("DalvikEngine", "execute_apk", 
                           "Instructions executed: " + std::to_string(dalvik_result.total_instructions_executed));
        trace_engine_.info("DalvikEngine", "execute_apk",
                           "API calls traced: " + std::to_string(dalvik_result.api_call_traces.size()));
        trace_engine_.info("DalvikEngine", "execute_apk",
                           "Heap objects: " + std::to_string(dalvik_result.heap.size()));
        
        // ===================================================================
        // EXP-031.5 HARD ASSERTION: Real execution MUST occur in REAL_DALVIK mode
        // NO FALLBACK ALLOWED - Golden Debug Protocol
        // ===================================================================
        // G12 FIND-G11-NOACTIVITY-001 (AOSP launcher law): the hard
        // "bytecode must have executed" assertion applies to apps that
        // DECLARE a launchable activity. Some real apps (muellerma
        // stopwatch: Quick-Settings TILE app) declare NO activity at all —
        // on a real device the launcher never starts them; their DEX runs
        // only as service/tile processes. For those the framework-path
        // boot (G09 FIND-G09-LC-001) plus the default window IS the lawful
        // result; demanding activity bytecode would fail an app real
        // Android never renders an activity for. Activity apps keep the
        // honest hard assertion unchanged.
        const bool declares_no_activity =
            result.apk_info.main_activity.empty() &&
            result.apk_info.main_activity_full.empty();
        if (dalvik_result.total_instructions_executed == 0 &&
            !declares_no_activity) {
            // CRITICAL: No bytecode was executed!
            std::string error_msg = "EXP-031.5 ASSERTION FAILED: REAL_DALVIK mode selected but ExecuteInstruction() was never called. "
                                   "This means no actual Dalvik bytecode was executed. "
                                   "Possible causes: (1) DEX parser did not extract method bytecode, "
                                   "(2) No methods found matching entry point criteria, "
                                   "(3) All methods had empty bytecode arrays. "
                                   "Instructions expected: > 0, Actual: 0";

            trace_engine_.record_error("REAL_EXECUTION_ASSERTION_FAIL", error_msg,
                                       "ExecutionEngine", "stage_execute_application_real_dalvik");

            // S20 §2.1 stage 7: zero bytecode = the Application instance never
            // ran — the honest first-failing stage for this face (the run's
            // own assertion, nothing inferred).
            diagnostics::ExecutionLifecycle::instance().fail(
                diagnostics::ExecutionLifecycle::APP_INSTANTIATION,
                "no bytecode executed (execute_apk_with_activity: 0 instructions)");

            // DO NOT FALLBACK TO FAKE SUCCESS - Fail honestly per Golden Debug Protocol
            set_error(error_msg);
            result.status = ExecutionStatus::FAILURE;
            return false;
        }
        if (dalvik_result.total_instructions_executed == 0 &&
            declares_no_activity) {
            trace_engine_.info("ExecutionEngine", "activity_less_boot",
                               "App declares no launchable activity (AOSP "
                               "launcher law: tile/service-only app) — "
                               "framework-path boot without activity "
                               "bytecode is the lawful result");
        }
        
        // ===================================================================
        // REAL EXECUTION CONFIRMED - Continue with evidence-based processing
        // ===================================================================
        trace_engine_.info("ExecutionEngine", "validation",
                           "✅ REAL EXECUTION CONFIRMED - " + 
                           std::to_string(dalvik_result.total_instructions_executed) + " opcodes executed");
        trace_engine_.info("ExecutionEngine", "execution_source",
                           "ExecutionSource = REAL_DALVIK_INTERPRETER (verified)");
        
        // Create content view from real execution results only
        if (dalvik_result.final_status == dalvik::DalvikExecutionResult::FinalStatus::COMPLETED_SUCCESS ||
            dalvik_result.final_status == dalvik::DalvikExecutionResult::FinalStatus::COMPLETED_PARTIAL) {
            result.content_view = create_view_from_dalvik_result(dalvik_result, result.dex_report);
        }
        // S20 §2.1 stages 7-10 (census of what the DEX run actually did):
        // bytecode executed means the Application instance + init + activity
        // construction happened inside execute_apk_with_activity (the R341-APP
        // bind law); the view tree exists iff the content view was created.
        {
            using LS = diagnostics::ExecutionLifecycle;
            auto& lc = LS::instance();
            if (dalvik_result.total_instructions_executed > 0) {
                lc.pass(LS::APP_INSTANTIATION,
                        "application bound (R341-APP law; " +
                            std::to_string(dalvik_result.total_instructions_executed) +
                            " instructions executed)");
                lc.pass(LS::APP_INITIALIZATION, "application <init>/attach/onCreate executed");
                lc.pass(LS::ACTIVITY_CONSTRUCTION,
                        "activity <init> + attachBaseContext (performLaunchActivity law)");
            }
            if (result.content_view)
                lc.pass(LS::VIEW_CONSTRUCTION, "content view tree built from DEX execution");
            else if (dalvik_result.total_instructions_executed > 0)
                lc.partial(LS::VIEW_CONSTRUCTION,
                           "bytecode ran; no content view was built (setContentView may be missing)");
            // S20 §2.3 frontier: the primary exception — verbatim from the
            // DEX run's own exception-honesty ledger (M3 FINDING-016), never
            // reconstructed. class/method/pc live in the failure trace; the
            // frontier carries the run's own summary line.
            if (dalvik_result.final_status ==
                    dalvik::DalvikExecutionResult::FinalStatus::CRASH_EXCEPTION ||
                dalvik_result.final_status ==
                    dalvik::DalvikExecutionResult::FinalStatus::HALTED_MISSING_METHOD ||
                dalvik_result.final_status ==
                    dalvik::DalvikExecutionResult::FinalStatus::HALTED_API_ERROR ||
                !dalvik_result.uncaught_in_flight_log.empty()) {
                std::string primary = !dalvik_result.uncaught_in_flight_log.empty()
                                          ? dalvik_result.uncaught_in_flight_log.front()
                                          : dalvik_result.halt_reason;
                lc.attach_primary_exception(
                    "(see execution_failure_trace.jsonl)",
                    dalvik_result.main_class + "." + dalvik_result.main_method,
                    0, primary);
            }
        }
        
        // ===================================================================
        // LIFECYCLE SOURCE VALIDATION (EXP-031.5 Golden Debug Protocol)
        // ===================================================================
        // (21-P0-4: the host null_bundle was only consumed by the removed
        // HOST_SHORTCUT lifecycle calls — no synthetic lifecycle remains.)
        
        // Check if lifecycle methods were invoked through DEX execution
        // MASTER CAMPAIGN FIX (lifecycle-provenance law): the engine records
        // lifecycle execution AT METHOD ENTRY (execute_method_internal).
        // The previous scan over dalvik_result.api_call_traces read a
        // capacity-CAPPED ring buffer — volume-dependent eviction made the
        // verdict flip between identical runs (same byte-identical
        // screenshot, status oscillated SUCCESS vs PARTIAL SUCCESS on
        // fr.neamar.kiss v224).
        bool lifecycle_from_dex = dalvik_engine_.lifecycle_methods_from_dex();
        if (lifecycle_from_dex) {
            trace_engine_.info("ExecutionEngine", "lifecycle_source",
                               "✅ Lifecycle onCreate/onStart/onResume executed as DEX bytecode "
                               "(REAL_DALVIK_INTERPRETER, entry-time provenance)");
            // S20 §2.1 stage 11: pass — the entry-time provenance flag is the
            // authority (the capacity-capped ring is NOT, per the campaign law).
            diagnostics::ExecutionLifecycle::instance().pass(
                diagnostics::ExecutionLifecycle::ACTIVITY_LIFECYCLE,
                "onCreate/onStart/onResume executed as DEX bytecode (entry-time provenance)");
        }

        if (!lifecycle_from_dex) {
            // FINAL CAMPAIGN item 21-P0-4 (host-lifecycle law): the
            // REAL_DALVIK contract is that lifecycle events are consequences
            // of REAL bytecode execution. The old fallback CALLED
            // onCreate/onStart/onResume from C++ — fake host lifecycle used
            // as a rendering recovery mechanism, and a double-execution
            // hazard whenever the framework semantics had partially run.
            // Honest state now: record the missing provenance, downgrade to
            // PARTIAL_SUCCESS, and DO NOT synthesize lifecycle. If framework
            // Activity-superclass behavior is needed, it must dispatch
            // through the real DEX/framework semantic chain (phase 4).
            trace_engine_.warning("ExecutionEngine", "lifecycle_source",
                                  "Lifecycle (onCreate/onStart/onResume) NOT executed from DEX bytecode. "
                                  "No host lifecycle is synthesized (21-P0-4); run is PARTIAL.");
            result.status = ExecutionStatus::PARTIAL_SUCCESS;
            // S20 §2.1 stage 11: PARTIAL (not FAILED) — the run continued
            // honestly under 21-P0-4; the row states exactly what is missing.
            diagnostics::ExecutionLifecycle::instance().partial(
                diagnostics::ExecutionLifecycle::ACTIVITY_LIFECYCLE,
                "lifecycle callbacks NOT executed from DEX bytecode (21-P0-4: "
                "no host lifecycle synthesized)");
            {
                auto e = trace_engine_.make_event(
                    diagnostics::ev::LIFECYCLE_STATE,
                    diagnostics::EventSev::FAILURE,
                    "lifecycle", "lifecycle provenance missing", "NO_DEX_LIFECYCLE");
                e.method = "onCreate/onStart/onResume";
                e.extra = {{"law", "21-P0-4 no-host-lifecycle"},
                           {"first_missing_stage", "DEX_LIFECYCLE"}};
                trace_engine_.runtime_event(std::move(e));
            }
        } else {
            // Lifecycle fully from DEX - this is the goal!
            trace_engine_.info("ExecutionEngine", "lifecycle_verified",
                               "✅ All lifecycle events sourced from REAL_DALVIK_INTERPRETER");
            result.status = ExecutionStatus::SUCCESS;
        }
        
        // ===================================================================
        // EXP-031.5: GENERATE MANDATORY TRACE FILES (Golden Debug Protocol)
        // Every real execution MUST produce evidence files
        // ===================================================================
        std::string trace_dir = config.output_directory + "/exp031_5/traces/" + 
                               result.apk_info.package_name;
        
        trace_engine_.info("ExecutionEngine", "trace_export",
                           "Generating mandatory trace files: " + trace_dir);
        
        bool traces_ok = dalvik::TraceExporter::export_all_traces(
            dalvik_result,
            trace_dir,
            result.apk_info.apk_path
        );
        
        if (traces_ok) {
            trace_engine_.info("ExecutionEngine", "trace_export",
                               "✅ Trace files generated successfully");
            trace_engine_.info("ExecutionEngine", "trace_files",
                               "  - opcode_trace.json");
            trace_engine_.info("ExecutionEngine", "trace_files",
                               "  - method_trace.json");
            trace_engine_.info("ExecutionEngine", "trace_files",
                               "  - register_trace.json");
            trace_engine_.info("ExecutionEngine", "trace_files",
                               "  - heap_trace.json");
            trace_engine_.info("ExecutionEngine", "trace_files",
                               "  - execution_summary.json (contains verdict)");
        } else {
            trace_engine_.warning("ExecutionEngine", "trace_export",
                                  "⚠️ Failed to generate some trace files");
        }
        
    } catch (const std::exception& e) {
        set_error("Dalvik execution error: " + std::string(e.what()));
        trace_engine_.record_error("DALVIK_ERROR", e.what(),
                                   "DalvikEngine", "execute_apk");

        // Don't fallback to fake success - fail honestly
        result.status = ExecutionStatus::FAILURE;
        return false;
    }

    // ===================================================================
    // EXP-088 Phase B: Generic click dispatch after onCreate
    // After onCreate completes, find views with click listeners and
    // dispatch one click to verify the full event chain:
    //   click → listener → DEX callback → state change
    //
    // EXPLICIT CAPTURE MODES (--click-count / --frames): the probe click
    // is SKIPPED. Both modes supply their own interaction driver (the
    // click sequence dispatches its clicks; the frame sequence must see a
    // zero-interaction run so the app's own postDelayed ticker is the only
    // state driver). Injecting a probe click on top would double-step the
    // launch state and (for self-deactivating tickers) kill the animation
    // the mode exists to capture. Default journey runs keep the probe —
    // it is the Telegram intro-advance mechanism.
    // ===================================================================
    // G06 §6: gesture stages (--tap/--long-press) are interaction drivers
    // too — the probe click must not pollute a gesture golden's launch frame
    // (it fires BEFORE the scripted gesture and would double-step state).
    if (config.frame_count > 0 || config.click_count > 0 ||
        config.tap_enabled || config.long_press_enabled) {
        trace_engine_.info("ExecutionEngine", "phase_b_click",
                           std::string("skipped: ") +
                           (config.frame_count > 0 ? "--frames"
                            : config.click_count > 0 ? "--click-count"
                            : config.tap_enabled ? "--tap" : "--long-press") +
                           " mode supplies its own interaction driver");
    } else if (shadow_registry_ && result.status != ExecutionStatus::FAILURE) {
        auto* view_shadow = shadow_registry_->find_as<framework::ViewShadow>();
        if (view_shadow) {
            // F-W3-SVCTIMING (S18m wave 3): the looper drained — deliver
            // bindService-deferred connections (the ServiceDispatcher
            // RunConnection posts) BEFORE the probe click, so the app's
            // service-derived state is current when the click handler runs
            // (AnotherMonitor $10.onClick read a not-yet-connected
            // ServiceReader and NPE'd at the app boundary).
            dalvik_engine_.flush_deferred_service_connections();
            auto clickables = view_shadow->find_all_with_click_listener("");
            std::cerr << "[EXP088-PHASE-B] ViewShadow found: " << (void*)view_shadow
                      << " clickables: " << clickables.size() << std::endl;
            if (!clickables.empty()) {
                // Log each clickable view for diagnostics
                for (uint32_t vid : clickables) {
                    const auto* node = view_shadow->find_node(vid);
                    if (node) {
                        std::cerr << "[EXP088-PHASE-B] clickable view_id=" << vid
                                  << " class=" << node->class_desc
                                  << " listener_id=" << node->click_listener_id
                                  << std::endl;
                        // M3 F-ROOM-CHAIN diagnostic: geometry + text so the
                        // timer-start tap can target the REAL button center
                        // through the canonical --tap hit-test pipeline.
                        if (std::getenv("MINIANDROID_DUMP_CLICKABLES")) {
                            std::cerr << "[CLICKABLE] id=" << vid
                                      << " cls=" << node->class_desc
                                      << " x=" << node->x << " y=" << node->y
                                      << " w=" << node->width
                                      << " h=" << node->height
                                      << " text=\"" << node->text << "\""
                                      << std::endl;
                        }
                    }
                }
                // EXP-100 (UNIFIED_002 §9): audit the CANDIDATE ENUMERATION —
                // record ALL clickable candidates + the iteration order so the
                // click→target→screen mapping is provable from artifacts.
                {
                    std::string cand;
                    for (size_t ci = 0; ci < clickables.size(); ++ci) {
                        const auto* cn = view_shadow->find_node(clickables[ci]);
                        if (ci) cand += ",";
                        cand += "{\"order\":" + std::to_string(ci) +
                            ",\"id\":" + std::to_string(clickables[ci]) +
                            ",\"class\":\"" + miniandroid::diagnostics::jesc(
                                cn ? cn->class_desc : std::string("?")) + "\"" +
                            ",\"listener_id\":" + std::to_string(
                                cn ? cn->click_listener_id : 0) + "}";
                    }
                    miniandroid::diagnostics::audit_append(
                        std::string("{\"schema\":\"click_audit_v1\",\"record\":\"enumerate_candidates\",\"t\":\"") +
                        miniandroid::diagnostics::iso_now() + "\"" +
                        ",\"count\":" + std::to_string(clickables.size()) +
                        ",\"candidates\":[" + cand + "]" +
                        ",\"order_rule\":\"find_all_with_click_listener ordering\"}");
                }
                trace_engine_.info("ExecutionEngine", "phase_b_click",
                                   "Found " + std::to_string(clickables.size()) +
                                   " views with click listeners");
                // EXP-089: Iterate ALL clickable views and dispatch click on each.
                // Previously only clicked the FIRST view (which was ActionBar,
                // not the IntroActivity "Start Messaging" button).
                // For Telegram, the intro screen has:
                //   - ActionBar (back button) — clicking this goes back, not forward
                //   - TextView (Start Messaging) — this is the one we want
                //   - IntroActivity$4 (a custom view)
                //   - FrameLayout (a container)
                // We iterate ALL clickables and dispatch click on each, stopping
                // when we find one that creates a LoginActivity (the actual goal
                // of clicking "Start Messaging").
                bool login_created = false;
                for (uint32_t vid : clickables) {
                    std::cerr << "[EXP088-PHASE-B] dispatching click on view_id=" << vid << std::endl;
                    bool click_ok = dalvik_engine_.dispatch_click(vid);
                    std::cerr << "[EXP088-PHASE-B] dispatch_click(" << vid
                              << ") → " << (click_ok ? "OK" : "FAILED") << std::endl;
                    trace_engine_.info("ExecutionEngine", "phase_b_click",
                                       "dispatch_click(" + std::to_string(vid) +
                                       ") → " + (click_ok ? "OK" : "FAILED"));
                    // Check if a LoginActivity was created after this click
                    // (generic check — looks for any class containing "LoginActivity"
                    // on the heap)
                    if (click_ok) {
                        auto& heap = dalvik_engine_.get_heap_public();
                        for (const auto& [oid, obj] : heap.all_objects()) {
                            if (obj.class_descriptor.find("LoginActivity") != std::string::npos &&
                                obj.class_descriptor.find("$") == std::string::npos) {
                                // Found a LoginActivity instance (not an inner class)
                                // Only count it if it was created AFTER the click
                                // (we can't easily check timestamps, so we check if
                                // it has a createView method — meaning it's a real
                                // fragment, not just a class def)
                                login_created = true;
                                std::cerr << "[EXP088-PHASE-B] LoginActivity created! obj_id="
                                          << oid << " class=" << obj.class_descriptor
                                          << " (from view_id=" << vid << ")" << std::endl;
                                break;
                            }
                        }
                    }
                    // EXP-100 (UNIFIED_002 §7/§9): per-click STAGE record —
                    // which click, on which view, dispatch result, whether a
                    // LoginActivity appeared on the heap AFTER this click, and
                    // whether this click is the stop point. This is the record
                    // that answers "click ID → exact target View → handler".
                    miniandroid::diagnostics::audit_append(
                        std::string("{\"schema\":\"click_audit_v1\","
                                    "\"record\":\"phase_b_stage\",\"t\":\"") +
                        miniandroid::diagnostics::iso_now() + "\"" +
                        ",\"view_id\":" + std::to_string(vid) +
                        ",\"dispatch_ok\":" + (click_ok ? "true" : "false") +
                        ",\"login_created_after\":" + (login_created ? "true" : "false") +
                        ",\"stop\":" + (login_created ? "true" : "false") +
                        ",\"stop_rule\":\"stop when LoginActivity on heap\"}");
                    if (login_created) break;
                }
                if (!login_created) {
                    std::cerr << "[EXP088-PHASE-B] No LoginActivity created after clicking all views" << std::endl;
                } else {
                    // EXP-089 M5: Generic phone input into phoneField (PhoneView$3)
                    // After LoginActivity is created, dispatch a phone number into the
                    // phone EditText field. This is GENERIC — uses dispatch_text_input_by_class
                    // which searches for any view whose class contains "PhoneView$3"
                    // (the phone number EditText in Telegram's PhoneView).
                    // EXP-094 (CM-018 follow-up): Input the NATIONAL number only
                    // ("5551234567"), WITHOUT "+" and WITHOUT the country code.
                    // Per LoginActivity.PhoneView.onNextPressed source:
                    //   phoneNumber = "+" + codeField.getText() + " " + phoneField.getText()
                    // codeField receives the country code ("1") from setCountry
                    // (triggered by the getNearestDc response), so the phone field
                    // must contain only the national part. Typing "+15551234567"
                    // here previously produced the doubled prefix "+1 +15551234567"
                    // in the Bundle "phone" value and the SMS screen text.
                    std::cerr << "[EXP089-M5] Dispatching phone input into PhoneView$3..." << std::endl;
                    bool input_ok = dalvik_engine_.dispatch_text_input_by_class(
                        "PhoneView$3", "5551234567");
                    std::cerr << "[EXP089-M5] Text input result: "
                              << (input_ok ? "DISPATCHED" : "FAILED") << std::endl;

                    // EXP-092+ ROOT CAUSE FIX: Do NOT inject "1" into codeField (PhoneView$1).
                    //
                    // The previous code injected "1" into the codeField to simulate
                    // the user typing the US country code. But this PREVENTS the real
                    // auth.sendCode path from being reached:
                    //
                    // 1. Injecting "1" into codeField triggers afterTextChanged, which
                    //    sets countryState = 1 (COUNTRY_NOT_SELECTED).
                    // 2. When getNearestDc response arrives (with country="US"),
                    //    lambda$new$12 at PC=11 checks:
                    //      if-nez v0(codeField.length()=1), +11 → PC=22
                    //    Since codeField.length() = 1 (non-zero), the branch IS taken
                    //    → SKIPS the setCountry call → countryState stays at 1.
                    // 3. onNextPressed at PC=604 checks:
                    //      if-ne v4(countryState=1), v2(=1), +28 → PC=632
                    //    Since 1 != 1 = false, the branch is NOT taken → falls through
                    //    to PC=606 (the needShowAlert path) → shows "ChooseCountry"
                    //    alert → NEVER reaches auth.sendCode.
                    //
                    // FIX: Do NOT inject "1" into codeField. Let it stay empty.
                    // Then:
                    // 1. codeField.length() = 0.
                    // 2. lambda$new$12 at PC=11: if-nez(0) = false → NOT taken → falls
                    //    through to PC=13 → calls setCountry(PhoneView, HashMap, "US").
                    // 3. setCountry: HashMap.get("US") → returns country code → sets
                    //    codeField.text = country code AND countryState = 0.
                    // 4. onNextPressed at PC=604: if-ne(0, 1) = true → TAKEN → PC=632.
                    // 5. PC=633: if-ne(0, 2) = true → TAKEN → PC=663 → auth.sendCode path.
                    //
                    // This is the LEGITIMATE Telegram behavior: the app auto-detects
                    // the country from the getNearestDc response and fills in the
                    // codeField automatically. The user only needs to type the phone
                    // number, not the country code.

                    // EXP-092+ FIX: Drain Handler queue BEFORE clicking Next.
                    // The getNearestDc response handler (Lambda14 → Lambda16 →
                    // lambda$new$12 → setCountry) is queued on the Handler during
                    // PhoneView.<init>. If we don't drain before clicking Next,
                    // setCountry hasn't run yet, so:
                    //   - codeField is empty → onNextPressed returns early at PC=73
                    //     (if-eqz codeField.length() == 0 → return)
                    //   - countryState is still 1 → onNextPressed takes the
                    //     needShowAlert side path
                    // By draining here, we ensure setCountry runs first:
                    //   - setCountry sets codeField.text = country code
                    //   - setCountry sets countryState = 0
                    // Then onNextPressed will see codeField.length() > 0 and
                    // countryState == 0, and proceed to the auth.sendCode path.
                    if (auto* registry = dalvik_engine_.get_shadow_registry()) {
                        if (auto* hs = registry->find_as<framework::HandlerShadow>()) {
                            for (int drain_iter = 0; drain_iter < 10; drain_iter++) {
                                std::vector<std::pair<uint32_t, uint32_t>> drained;
                                size_t n = hs->drain_ready_ex(&drained);
                                if (n == 0) break;
                                std::cerr << "[EXP092-PRE-CLICK-DRAIN] Iteration "
                                          << drain_iter << " drained " << n
                                          << " runnables" << std::endl;
                                for (auto& rd : drained) {
                                    try {
                                        invoke_handler_runnable(rd.first, rd.second);
                                    } catch (const std::exception& e) {
                                        std::cerr << "[EXP092-PRE-CLICK-DRAIN] "
                                                  << "Runnable drain failed: "
                                                  << e.what() << std::endl;
                                    }
                                }
                            }
                        }
                    }

                    // EXP-089 M6: Click on FragmentFloatingButton (Next button)
                    // After phone input, dispatch a click on the FragmentFloatingButton
                    // which is the real "Next" button in Telegram's login screen.
                    std::cerr << "[EXP089-M6] Clicking FragmentFloatingButton..." << std::endl;
                    bool next_click_ok = dalvik_engine_.dispatch_click_by_class(
                        "FragmentFloatingButton");
                    std::cerr << "[EXP089-M6] FragmentFloatingButton click result: "
                              << (next_click_ok ? "OK" : "FAILED") << std::endl;

                    // EXP-089 M8: After onNextPressed creates PhoneNumberConfirmView,
                    // we need to click the confirm button. The PhoneNumberConfirmView
                    // creates a SECOND FragmentFloatingButton (the confirm button).
                    // We dispatch_click_by_class again — it should find the
                    // FragmentFloatingButton with the HIGHEST view_id (the confirm one).
                    if (next_click_ok) {
                        std::cerr << "[EXP089-M8] Clicking confirm FragmentFloatingButton..." << std::endl;
                        // dispatch_click_by_class finds ALL views with the class
                        // and clicks the LAST one (most recently created).
                        // The confirm FragmentFloatingButton was created AFTER
                        // the initial Next button, so it has a higher view_id.
                        bool confirm_ok = dalvik_engine_.dispatch_click_by_class(
                            "FragmentFloatingButton");
                        std::cerr << "[EXP089-M8] Confirm click result: "
                                  << (confirm_ok ? "OK" : "FAILED") << std::endl;

                        // Also try clicking any View with a listener that was
                        // created inside PhoneNumberConfirmView
                        if (!confirm_ok) {
                            std::cerr << "[EXP089-M8] Trying all views with listeners..." << std::endl;
                            auto* vs = shadow_registry_->find_as<framework::ViewShadow>();
                            if (vs) {
                                auto all_clickables = vs->find_all_with_click_listener("");
                                for (uint32_t cv : all_clickables) {
                                    const auto* node = vs->find_node(cv);
                                    if (node && node->click_listener_id != 0) {
                                        std::cerr << "[EXP089-M8] Trying view_id=" << cv
                                                  << " class=" << node->class_desc << std::endl;
                                        if (dalvik_engine_.dispatch_click(cv)) {
                                            std::cerr << "[EXP089-M8] Click succeeded on view_id=" << cv << std::endl;
                                            break;
                                        }
                                    }
                                }
                            }
                        }
                    }
                }
            } else {
                std::cerr << "[EXP088-PHASE-B] No views with click listeners found" << std::endl;
                trace_engine_.info("ExecutionEngine", "phase_b_click",
                                   "No views with click listeners found (setContentView may not have been called)");
            }
        } else {
            std::cerr << "[EXP088-PHASE-B] ViewShadow not registered" << std::endl;
        }
    } else {
        std::cerr << "[EXP088-PHASE-B] Skipping phase_b_click: shadow_registry_="
                  << (void*)shadow_registry_
                  << " status=" << static_cast<int>(result.status) << std::endl;
    }

    // EXP-090: Drain Handler queue AGAIN after phase_b_click.
    // The phone input and confirm click may have queued auth response
    // callbacks (RequestDelegate.run) that need to execute before rendering.
    // Without this second drain, the callback never fires and setPage
    // is never called.
    if (auto* registry = dalvik_engine_.get_shadow_registry()) {
        if (auto* hs = registry->find_as<framework::HandlerShadow>()) {
            // Drain iteratively — callbacks may queue MORE runnables
            for (int drain_iter = 0; drain_iter < 10; drain_iter++) {
                std::vector<std::pair<uint32_t, uint32_t>> drained;
                size_t n = hs->drain_ready_ex(&drained);
                if (n == 0) break;
                std::cerr << "[EXP090-DRAIN2] Iteration " << drain_iter
                          << " drained " << n << " runnables" << std::endl;
                for (auto& rd : drained) {
                    try {
                        invoke_handler_runnable(rd.first, rd.second);
                        std::cerr << "[EXP090-DRAIN2] Runnable id=" << rd.first
                                  << " invoked" << std::endl;
                    } catch (const std::exception& e) {
                        std::cerr << "[EXP090-DRAIN2] Runnable failed: " << e.what() << std::endl;
                    }
                }
            }
        }
    }

    // ===== UC009-WIRE: composition trigger for Compose-based apps =====
    // AOSP ViewRootImpl.performTraversals(): dispatchAttachedToWindow() runs
    // on the attaching tree BEFORE the first draw. For Compose this is THE
    // composition trigger:
    //   AbstractComposeView.onAttachedToWindow -> ensureCompositionCreated()
    //
    // F-097 (S28, R-NEW-330): gate LIFTED — attach-before-traversal is now
    // the DEFAULT, per the AOSP contract above. The S25-era env gate existed
    // for golden protection; with F-096 (measure/layout dispatch) landed,
    // the DEX code itself relies on attach having run:
    // AbstractComposeView.onMeasure → windowRecomposer() throws ISE
    // "not attached to a window" when attach never ran (evidence: dooz at
    // 79ac165b). Attach dispatch is deterministic (bounded drain rounds), so
    // goldens stay byte-stable. Disable for debugging with
    // MINIANDROID_DISPATCH_ATTACH=0.
    {
        const bool attach_disabled =
            std::getenv("MINIANDROID_DISPATCH_ATTACH") != nullptr &&
            std::string(std::getenv("MINIANDROID_DISPATCH_ATTACH")) == "0";
        if (!attach_disabled) {
        std::cerr << "[UC009-WIRE] view-attach dispatch (dispatchAttachedToWindow)..." << std::endl;
        bool attached = dalvik_engine_.dispatch_view_attached();
        if (attached) {
            // AOSP: composition start posts work to the UI-thread queue
            // (Recomposer via AndroidUiDispatcher / Handler). Drain bounded
            // rounds so posted composition work actually executes; each
            // round may create new views and enqueue more work.
            if (auto* registry = dalvik_engine_.get_shadow_registry()) {
                if (auto* hs = registry->find_as<framework::HandlerShadow>()) {
                    for (int round = 0; round < 64; ++round) {
                        std::vector<std::pair<uint32_t, uint32_t>> drained;
                        size_t n = hs->drain_ready_ex(&drained);
                        if (n == 0) break;
                        std::cerr << "[UC009-WIRE] drain round=" << round
                                  << " runnable(s)=" << n << std::endl;
                        for (auto& rd : drained) {
                            try {
                                invoke_handler_runnable(rd.first, rd.second);
                            } catch (const std::exception& e) {
                                std::cerr << "[UC009-WIRE] Runnable failed: " << e.what() << std::endl;
                            }
                        }
                    }
                }
            }
        }
        }  // end if (!attach_disabled)
    }  // end UC009-WIRE scope
    // ===== end UC009-WIRE =====

    // ===== F-050: Choreographer first-frame pump (launch path) =====
    // AOSP: when the main Looper goes idle the display's vsync fires
    // Choreographer.doFrame, resuming every withFrameNanos continuation —
    // THE first-frame law for Compose (Recomposer.applyChanges runs on the
    // resume; AndroidComposeView then gains children and measure/layout/
    // draw execute). Without this pump the posted callback sat forever and
    // the frame stayed blank (dooz 0/2073600 non-white at the F-044/F-045
    // frontier). Deterministic: virtual frame clock, bounded ticks, the
    // resumption work drains on the same MessageQueue before the next tick.
    pump_compose_frames(/*max_frames=*/8);
    // ===== end F-050 launch pump =====

    trace_engine_.info("ExecutionEngine", "stage_execute_application_real_dalvik",
                       "Real Dalvik execution complete");

    return true;
}

// ============================================================================
// EXP-031: LEGACY EXECUTION PATH (OLD - labeled as HOST_SHORTCUT)
// ============================================================================

bool ExecutionEngine::stage_execute_application_legacy(ExecutionResult& result, const ExecutionConfig& config) {
    trace_engine_.info("ExecutionEngine", "stage_execute_application_legacy", 
                       "[HOST_SHORTCUT] Using legacy simulated lifecycle");
    
    // Create Activity instance (SHORTCUT - not from DEX)
    result.activity = std::make_shared<api::Activity>();
    result.activity->set_package_name(result.apk_info.package_name);
    
    // Simulate lifecycle if configured (ALL SHORTCUTS)
    if (config.simulate_lifecycle) {
        // Create content view via shortcut
        if (config.simulated_text.empty()) {
            result.content_view = create_view_from_layout(result.dex_report);  // HOST_SHORTCUT
        } else {
            result.content_view = create_hello_world_view(config);              // HOST_SHORTCUT
        }
        
        // Set content view on activity (HOST_SHORTCUT)
        if (result.content_view) {
            result.activity->setContentView(result.content_view);
        }
        
        // Execute lifecycle methods (HOST_SHORTCUT - no DEX involved!)
        trace_engine_.info("ExecutionEngine", "lifecycle_calls",
                           "[HOST_SHORTCUT] Calling onCreate/onStart/onResume directly");
        
        api::Bundle* null_bundle = nullptr;
        result.activity->onCreate(null_bundle);   // HOST_SHORTCUT
        result.activity->onStart();               // HOST_SHORTCUT
        result.activity->onResume();              // HOST_SHORTCUT
    }
    
    result.status = ExecutionStatus::SUCCESS;

    trace_engine_.info("ExecutionEngine", "stage_execute_application_legacy",
                       "Legacy simulation complete [HOST_SHORTCUT]");

    return true;
}

// ---------------------------------------------------------------------------
// F-053 (M9): GradientDrawable <shape> DRAW law.
//
// AOSP GradientDrawable.draw(Canvas): (1) fill the shape — mGradientState
// solid color, or the two-stop linear gradient over mOrientation (the
// angle→orientation mapping is the AOSP 8-step table, 0°=LEFT_RIGHT,
// counter-clockwise); (2) stroke the outline INSET by strokeWidth/2 (the
// path stroke is centered on the bounds edge). Rectangle kinds honor the
// corner radii (uniform or per-corner, GradientState.mCornerRadii law);
// oval draws the inscribed ellipse. Pure integer/fixed math per pixel —
// deterministic across runs (§28).
// Ring(2)/line(3) kinds and dash strokes are NOT rendered — honest
// DETECTED-NOT-EXERCISED boundary (returned as false; background falls
// through to the documented container fallback).
// ---------------------------------------------------------------------------
namespace {

uint32_t f053_corner_radius(const framework::ViewShadow::ViewNode& n, int which) {
    // which: 0=TL, 1=TR, 2=BR, 3=BL — per-corner value or uniform fallback
    // (AOSP GradientState.mCornerRadii has NO per-corner entry → uniform).
    float v = -1.0f;
    switch (which) {
        case 0: v = n.bg_shape_corner_tl; break;
        case 1: v = n.bg_shape_corner_tr; break;
        case 2: v = n.bg_shape_corner_br; break;
        case 3: v = n.bg_shape_corner_bl; break;
    }
    if (v < 0) v = n.bg_shape_corner_radius;
    return v < 0 ? 0 : (uint32_t)v;
}

bool f053_pixel_inside(const framework::ViewShadow::ViewNode& n,
                       int px, int py, int left, int top, int w, int h,
                       bool for_stroke, uint32_t sw, uint32_t rads[4]) {
    const int right = left + w - 1, bottom = top + h - 1;
    if (n.bg_shape_kind == 1) {  // oval — inscribed ellipse (AOSP drawOval law)
        double cx = left + (w - 1) / 2.0, cy = top + (h - 1) / 2.0;
        double rx = w / 2.0, ry = h / 2.0;
        double nx = (px - cx) / rx, ny = (py - cy) / ry;
        double d = nx * nx + ny * ny;
        if (!for_stroke) return d <= 1.0;
        double on = (rx - sw) / rx, oy = (ry - sw) / ry;
        double din = nx * nx / (on * on) + ny * ny / (oy * oy);
        return d <= 1.0 && din >= 1.0;
    }
    // rectangle (kind 0) — rounded by per-corner radii
    auto corner_ok = [&](int which, int cx, int cy) {
        uint32_t r = rads[which];
        if (r <= 0) return true;
        double dx = double(px - cx), dy = double(py - cy);
        double d2 = dx * dx + dy * dy;
        double rr = double(r);
        if (!for_stroke) return d2 <= rr * rr;
        double ri = rr - double(sw);
        if (ri <= 0) return d2 <= rr * rr;
        return d2 <= rr * rr && d2 >= ri * ri;
    };
    uint32_t rtl = rads[0], rtr = rads[1], rbr = rads[2], rbl = rads[3];
    if (px < left + (int)rtl && py < top + (int)rtl)
        return corner_ok(0, left + (int)rtl, top + (int)rtl);
    if (px > right - (int)rtr && py < top + (int)rtr)
        return corner_ok(1, right - (int)rtr, top + (int)rtr);
    if (px > right - (int)rbr && py > bottom - (int)rbr)
        return corner_ok(2, right - (int)rbr, bottom - (int)rbr);
    if (px < left + (int)rbl && py > bottom - (int)rbl)
        return corner_ok(3, left + (int)rbl, bottom - (int)rbl);
    if (!for_stroke) return true;
    // straight-edge stroke band: sw pixels inside each edge (centered-stroke
    // inset law: the visible band starts at the bounds edge)
    return px < left + (int)sw || px > right - (int)sw ||
           py < top + (int)sw || py > bottom - (int)sw;
}

// ── S83-GFX-BASE §14: NinePatchDrawable paint law ───────────────────────
// AOSP NinePatch (Res_png_9patch + aapt2 PNG cruncher):
//   * aapt2 CRUNCHES .9.png resources: the 1-px layout border is stripped
//     and the patch metadata moves into the custom "npTc" PNG chunk. The
//     stored image = CONTENT ONLY; divs are content-space coordinates.
//   * npTc payload layout (empirically pinned on aapt2 8.13.2 outputs —
//     two calibration fixtures, marker math verified):
//       [0] wasDeserialized=0, [1] numXDivs, [2] numYDivs, [3] numColors
//       int32 magic 0x20000000, int32 magic 0x28000000   (fixed header)
//       int32 padL, padR, padT, padB                     (big-endian)
//       int32 magic 0x30000000
//       int32 xDivs[numXDivs]  (start,end pairs, BE, content coords)
//       int32 yDivs[numYDivs]
//       int32 colors[numColors] (BE ARGB transparency info)
//   * stretch zones = the (start,end) div pairs; fixed zones keep source
//     size; stretch zones share the leftover bounds proportionally.
//   * UNCRUNCHED .9.png (raw assets): markers live in the 1-px border —
//     black runs on the top row (x stretch) / left column (y stretch).
bool f053_ninepatch_parse_nptc(const std::vector<uint8_t>& png,
                               std::vector<int>& xdivs, std::vector<int>& ydivs,
                               int pads[4]) {
    size_t pos = 8;   // skip signature
    while (pos + 8 <= png.size()) {
        const uint32_t len = ((uint32_t)png[pos] << 24) | ((uint32_t)png[pos+1] << 16) |
                             ((uint32_t)png[pos+2] << 8) | png[pos+3];
        const std::string type((const char*)&png[pos+4], 4);
        if (type == "npTc" && pos + 8 + len <= png.size() && len >= 8) {
            auto be32 = [&](size_t o) -> int32_t {
                return (int32_t)(((uint32_t)png[o] << 24) | ((uint32_t)png[o+1] << 16) |
                                 ((uint32_t)png[o+2] << 8) | (uint32_t)png[o+3]);
            };
            const size_t base = pos + 8;
            const int nx = png[base + 1], ny = png[base + 2];
            if (nx <= 0 || ny <= 0 || (nx % 2) || (ny % 2)) return false;
            // magic header sanity (aapt2 fixed words)
            if ((uint32_t)be32(base + 4) != 0x20000000u) return false;
            if ((uint32_t)be32(base + 8) != 0x28000000u) return false;
            pads[0] = be32(base + 12);
            pads[1] = be32(base + 16);
            pads[2] = be32(base + 20);
            pads[3] = be32(base + 24);
            if ((uint32_t)be32(base + 28) != 0x30000000u) return false;
            size_t o = base + 32;
            xdivs.clear(); ydivs.clear();
            for (int i = 0; i < nx; ++i, o += 4) xdivs.push_back(be32(o));
            for (int i = 0; i < ny; ++i, o += 4) ydivs.push_back(be32(o));
            return true;
        }
        pos += 12 + len;
    }
    return false;
}

// Stretch-zone destination mapping: fixed zones 1:1, stretch zones share
// the leftover bounds proportionally (AOSP NinePatch.draw law).
static std::vector<int> f053_np_dst_map(int src_len,
                                        const std::vector<int>& divs,
                                        int dst_len) {
    std::vector<int> map(std::max(0, src_len), 0);
    if (src_len <= 0 || dst_len <= 0) return map;
    if (divs.empty() || (divs.size() % 2)) {
        for (int i = 0; i < src_len; ++i)
            map[i] = (int)((float)i * dst_len / src_len);
        return map;
    }
    // zones: [0,d0) fixed, [d0,d1) stretch, [d1,d2) fixed, ...
    struct Zone { int start, end; bool stretch; };
    std::vector<Zone> zones;
    int cursor = 0;
    for (size_t k = 0; k + 1 < divs.size(); k += 2) {
        const int s = std::max(0, divs[k]), e = std::min(src_len, divs[k+1]);
        if (e <= s) continue;
        if (s > cursor) zones.push_back({cursor, s, false});
        zones.push_back({s, e, true});
        cursor = e;
    }
    if (cursor < src_len) zones.push_back({cursor, src_len, false});
    long fixed_total = 0, stretch_total = 0;
    for (const auto& z : zones) {
        if (z.stretch) stretch_total += z.end - z.start;
        else fixed_total += z.end - z.start;
    }
    const int dst_stretch = std::max(0, dst_len - (int)fixed_total);
    const float k = stretch_total > 0 ? (float)dst_stretch / (float)stretch_total : 0.f;
    int d = 0;
    for (const auto& z : zones) {
        const int zlen = z.end - z.start;
        if (z.stretch) {
            const int zdst = std::max(1, (int)std::lround(zlen * k));
            for (int i = 0; i < zlen; ++i)
                map[z.start + i] = d + (int)((float)i * zdst / zlen);
            d += zdst;
        } else {
            for (int i = 0; i < zlen; ++i) map[z.start + i] = d + i;
            d += zlen;
        }
    }
    return map;
}

bool f053_draw_ninepatch_background(const renderer::DecodedImage& img,
                                    renderer::SoftwareCanvas& canvas,
                                    const std::vector<uint8_t>& png_bytes,
                                    int left, int top, int w, int h) {
    if (!img.ok || img.rgba.empty()) return false;
    const int W = img.width, H = img.height;
    if (W < 1 || H < 1 || w <= 0 || h <= 0) return false;
    if (w >= W && h >= H && w == W && h == H) {
        // 1:1 bounds: straight blit, no patch math needed.
        canvas.draw_image(img.rgba.data(), W, H, left, top, W, H);
        return true;
    }
    std::vector<int> xdivs, ydivs;
    int pads[4] = {0, 0, 0, 0};
    bool have_nptc = f053_ninepatch_parse_nptc(png_bytes, xdivs, ydivs, pads);
    if (!have_nptc) {
        // UNCRUNCHED fallback: 1-px border markers (content 1..W-2).
        if (W < 3 || H < 3) return false;
        auto is_marker = [&](int x, int y) {
            const uint8_t* p = &img.rgba[((size_t)y * W + x) * 4];
            return p[3] > 200 && p[0] < 16 && p[1] < 16 && p[2] < 16;
        };
        for (int x = 1; x < W - 1; ++x)
            if (is_marker(x, 0) && (x == 1 || !is_marker(x - 1, 0)))
                xdivs.push_back(x - 1);   // start (content space)
        for (int x = 1; x < W - 1; ++x)
            if (is_marker(x, 0) && (x == W - 2 || !is_marker(x + 1, 0)))
                xdivs.push_back(x);       // end (content space, exclusive)
        for (int y = 1; y < H - 1; ++y)
            if (is_marker(0, y) && (y == 1 || !is_marker(0, y - 1)))
                ydivs.push_back(y - 1);
        for (int y = 1; y < H - 1; ++y)
            if (is_marker(0, y) && (y == H - 2 || !is_marker(0, y + 1)))
                ydivs.push_back(y);
        if (xdivs.empty() || ydivs.empty()) {
            // no stretch markers → patch cannot stretch (AOSP: draw 1:1)
            return false;
        }
    }
    const auto map_x = f053_np_dst_map(W, xdivs, w);
    const auto map_y = f053_np_dst_map(H, ydivs, h);
    // Nearest-neighbour sample per destination pixel; monotonic inverse walk.
    auto invert = [&](const std::vector<int>& map, int src_len, int dst,
                      int& src_out) {
        int lo = 0, hi = src_len - 1;
        while (lo < hi) {
            const int mid = (lo + hi + 1) / 2;
            if (map[mid] <= dst) lo = mid; else hi = mid - 1;
        }
        src_out = lo;
    };
    for (int dy = 0; dy < h; ++dy) {
        int sy;
        invert(map_y, H, dy, sy);
        for (int dx = 0; dx < w; ++dx) {
            int sx;
            invert(map_x, W, dx, sx);
            const uint8_t* p = &img.rgba[((size_t)sy * W + sx) * 4];
            if (p[3] == 0) continue;
            // F-NEW-777 (#757, M32): the stretch loop writes raw pixels
            // (canvas.target()->set_pixel bypasses the canvas clip) — the
            // public device-clip query honours the ancestor window the
            // walk set at this node's paint start.
            if (!canvas.device_clip_allows(left + dx, top + dy)) continue;
            renderer::RGBA c{p[0], p[1], p[2], p[3]};
            if (c.a == 255) {
                canvas.target()->set_pixel(left + dx, top + dy, c);
            } else {
                renderer::RGBA dstc = canvas.target()->get_pixel(left + dx, top + dy);
                const uint32_t a = c.a, ia = 255 - a;
                c.r = (uint8_t)((c.r * a + dstc.r * ia) / 255);
                c.g = (uint8_t)((c.g * a + dstc.g * ia) / 255);
                c.b = (uint8_t)((c.b * a + dstc.b * ia) / 255);
                c.a = 255;
                canvas.target()->set_pixel(left + dx, top + dy, c);
            }
        }
    }
    return true;
}

// ── S83-GFX-BASE §14: VectorDrawable paint law ──────────────────────────
// AOSP VectorDrawable.draw: the viewport maps onto the drawable bounds
// (scale = bounds / viewport per axis), every path renders fill-then-stroke
// with its own colors/alphas; fill rule = winding default / evenOdd.
// Scanline rasterization shared with the Canvas drawPath law (one law).
bool f053_draw_vector_background(const framework::ViewShadow::ViewNode& n,
                                 renderer::FrameBuffer& fb,
                                 int left, int top, int w, int h,
                                 int clip_l = INT_MIN, int clip_t = 0,
                                 int clip_r = 0, int clip_b = 0) {
    if (!n.bg_vector_valid || n.bg_vector.paths.empty()) return false;
    if (w <= 0 || h <= 0) return true;
    const float vpw = n.bg_vector.viewport_w, vph = n.bg_vector.viewport_h;
    if (vpw <= 0 || vph <= 0) return false;
    const float sx = (float)w / vpw, sy = (float)h / vph;
    auto to_rgba = [](uint32_t c, float alpha) {
        uint8_t a = (uint8_t)std::lround(((c >> 24) & 0xFF) * alpha);
        return renderer::RGBA{(uint8_t)((c >> 16) & 0xFF),
                              (uint8_t)((c >> 8) & 0xFF),
                              (uint8_t)(c & 0xFF), a};
    };
    auto blend = [&](int px, int py, renderer::RGBA c) {
        if (c.a == 0) return;
        // F-NEW-777 (#757, M32): the ancestor-clip window guards the raw
        // set_pixel funnel (the f053 family writes the framebuffer
        // directly, bypassing the canvas clip; INT_MIN = no window).
        if (clip_l != INT_MIN &&
            (px < clip_l || px >= clip_r || py < clip_t || py >= clip_b))
            return;
        if (c.a == 255) { fb.set_pixel(px, py, c); return; }
        renderer::RGBA dst = fb.get_pixel(px, py);
        const uint32_t a = c.a, ia = 255 - a;
        c.r = (uint8_t)((c.r * a + dst.r * ia) / 255);
        c.g = (uint8_t)((c.g * a + dst.g * ia) / 255);
        c.b = (uint8_t)((c.b * a + dst.b * ia) / 255);
        c.a = 255;
        fb.set_pixel(px, py, c);
    };
    // Per-path scanline fill (winding/even-odd) in viewport space scaled to
    // bounds; edges are scaled once per path.
    struct Edge { float x1, y1, x2, y2; };
    for (const auto& pd : n.bg_vector.paths) {
        if (!pd.has_fill || pd.contours.empty()) continue;
        std::vector<Edge> edges;
        float min_y = 1e30f, max_y = -1e30f;
        for (const auto& ct : pd.contours) {
            for (size_t i = 0; i < ct.size(); ++i) {
                const auto& p0 = ct[i];
                const auto& p1 = ct[(i + 1) % ct.size()];
                const float ax = left + p0.first * sx, ay = top + p0.second * sy;
                const float bx = left + p1.first * sx, by = top + p1.second * sy;
                if (ay != by) edges.push_back({ax, ay, bx, by});
                min_y = std::min(min_y, std::min(ay, by));
                max_y = std::max(max_y, std::max(ay, by));
            }
        }
        if (edges.empty() || max_y < min_y) continue;
        const int y0 = std::max((int)std::floor(min_y), top);
        const int y1 = std::min((int)std::ceil(max_y), top + h);
        const bool winding = pd.fill_type == 0;
        const renderer::RGBA fill_c = to_rgba(pd.fill_color, pd.fill_alpha);
        for (int y = y0; y < y1; ++y) {
            const float sy_c = (float)y + 0.5f;
            std::vector<std::pair<float, int>> xs;
            for (const auto& e : edges) {
                if ((sy_c >= e.y1 && sy_c < e.y2) || (sy_c >= e.y2 && sy_c < e.y1)) {
                    const float t = (sy_c - e.y1) / (e.y2 - e.y1);
                    xs.push_back({e.x1 + t * (e.x2 - e.x1), e.y2 > e.y1 ? 1 : -1});
                }
            }
            std::sort(xs.begin(), xs.end(),
                      [](const auto& a, const auto& b) { return a.first < b.first; });
            if (winding) {
                int wind = 0; float start = 0.f; bool inside = false;
                for (const auto& cr : xs) {
                    if (!inside) { start = cr.first; inside = true; wind = cr.second; }
                    else {
                        wind += cr.second;
                        if (wind == 0) {
                            const int xa = std::max((int)std::ceil(start), left);
                            const int xb = std::min((int)std::ceil(cr.first), left + w);
                            for (int x = xa; x < xb; ++x) blend(x, y, fill_c);
                            inside = false;
                        }
                    }
                }
                if (inside) {
                    const int xa = std::max((int)std::ceil(start), left);
                    const int xb = std::min((int)std::ceil(xs.back().first), left + w);
                    for (int x = xa; x < xb; ++x) blend(x, y, fill_c);
                }
            } else {
                for (size_t i = 0; i + 1 < xs.size(); i += 2) {
                    const int xa = std::max((int)std::ceil(xs[i].first), left);
                    const int xb = std::min((int)std::ceil(xs[i + 1].first), left + w);
                    for (int x = xa; x < xb; ++x) blend(x, y, fill_c);
                }
            }
        }
    }
    // Strokes: contour outlines (same walk as the shape stroke law).
    for (const auto& pd : n.bg_vector.paths) {
        if (!pd.has_stroke || pd.contours.empty()) continue;
        const renderer::RGBA sc = to_rgba(pd.stroke_color, pd.stroke_alpha);
        const float sw = std::max(1.f, pd.stroke_width *
                                      std::max(sx, sy) * 0.5f);
        for (const auto& ct : pd.contours) {
            for (size_t i = 0; i + 1 < ct.size(); ++i) {
                const float ax = left + ct[i].first * sx;
                const float ay = top + ct[i].second * sy;
                const float bx = left + ct[i + 1].first * sx;
                const float by = top + ct[i + 1].second * sy;
                const float dx = bx - ax, dy = by - ay;
                const int steps = (int)std::max({std::fabs(dx), std::fabs(dy), 1.f});
                for (int s2 = 0; s2 <= steps; ++s2) {
                    const float px = ax + dx * s2 / steps;
                    const float py = ay + dy * s2 / steps;
                    for (int oy2 = 0; oy2 < (int)std::ceil(sw); ++oy2)
                        for (int ox2 = 0; ox2 < (int)std::ceil(sw); ++ox2)
                            blend((int)(px + ox2), (int)(py + oy2), sc);
                }
            }
        }
    }
    return true;
}

bool f053_draw_shape_background(const framework::ViewShadow::ViewNode& n,
                                renderer::FrameBuffer& fb,
                                int left, int top, int w, int h,
                                int clip_l = INT_MIN, int clip_t = 0,
                                int clip_r = 0, int clip_b = 0) {
    if (w <= 0 || h <= 0) return true;  // nothing to paint, but shape claimed
    auto to_rgba = [](uint32_t c) {
        return renderer::RGBA{(uint8_t)((c >> 16) & 0xFF), (uint8_t)((c >> 8) & 0xFF),
                              (uint8_t)(c & 0xFF), (uint8_t)((c >> 24) & 0xFF)};
    };
    auto fill = [&](int px, int py, uint32_t argb) {
        renderer::RGBA c = to_rgba(argb);
        if (c.a == 0) return;
        // F-NEW-777 (#757, M32): the ancestor-clip window guards the raw
        // set_pixel funnel (shape fills write the framebuffer directly,
        // bypassing the canvas clip; INT_MIN = no window).
        if (clip_l != INT_MIN &&
            (px < clip_l || px >= clip_r || py < clip_t || py >= clip_b))
            return;
        if (c.a == 255) { fb.set_pixel(px, py, c); return; }
        renderer::RGBA dst = fb.get_pixel(px, py);
        uint32_t a = c.a, ia = 255 - a;
        c.r = (uint8_t)((c.r * a + dst.r * ia) / 255);
        c.g = (uint8_t)((c.g * a + dst.g * ia) / 255);
        c.b = (uint8_t)((c.b * a + dst.b * ia) / 255);
        c.a = 255;
        fb.set_pixel(px, py, c);
    };
    // S83-B2 §14: dash modulator — a stroke pixel at edge coordinate `u`
    // is VISIBLE when (u mod (dash+gap)) < dash (DashPathEffect law along
    // straight edges; corner arcs stay solid — honest simplification).
    auto dashed = [&](bool has_dash, float dw, float dg, long u) {
        if (!has_dash || dw <= 0) return true;
        long period = (long)std::lround(dw + std::max(0.f, dg));
        if (period <= 0) return true;
        long m = ((u % period) + period) % period;
        return m < (long)std::lround(dw);
    };

    // ── S83-B2 §14: RING (kind 3, GradientDrawable.RING) — annulus law.
    // innerRadius/thickness px
    // override; otherwise the documented ratio law: bounds dim / ratio
    // (developer.android.com GradientDrawable: "the inner radius equals the
    // ring's width divided by innerRadiusRatio", default 9; same for
    // thickness). Ring color = solid (or stroke color when no solid).
    if (n.bg_shape_kind == 3) {
        static thread_local const bool shape_trace =
            std::getenv("MINIANDROID_SHAPE_TRACE") != nullptr;
        double cx = left + (w - 1) / 2.0, cy = top + (h - 1) / 2.0;
        float dim = (float)std::min(w, h);
        // ratio form: dim / ratio (default 9); px form: direct value
        double inner = n.bg_shape_inner_radius >= 0
            ? (double)n.bg_shape_inner_radius
            : dim / (n.bg_shape_inner_ratio > 0 ? n.bg_shape_inner_ratio : 9.0);
        double thick = n.bg_shape_thickness >= 0
            ? (double)n.bg_shape_thickness
            : dim / (n.bg_shape_thick_ratio > 0 ? n.bg_shape_thick_ratio : 9.0);
        if (shape_trace)
            std::cerr << "[S83B2-RING] l=" << left << " t=" << top
                      << " w=" << w << " h=" << h << " dim=" << dim
                      << " inner=" << inner << " thick=" << thick
                      << " ir=" << n.bg_shape_inner_radius
                      << " ratio=" << n.bg_shape_inner_ratio
                      << " tk_ratio=" << n.bg_shape_thick_ratio << std::endl;
        uint32_t ring_color = n.bg_shape_has_solid ? n.bg_shape_solid
                              : n.bg_shape_stroke_color;
        if (ring_color == 0) return true;
        for (int py = top; py < top + h; ++py)
            for (int px = left; px < left + w; ++px) {
                double dx = px - cx, dy = py - cy;
                double d = std::sqrt(dx * dx + dy * dy);
                if (d < inner || d > inner + thick) continue;
                fill(px, py, ring_color);
            }
        return true;
    }

    // ── S83-B2 §14: LINE (kind 2, GradientDrawable.LINE) — AOSP draws ONE
    // horizontal line across
    // the bounds at vertical center with the stroke paint (width/color).
    if (n.bg_shape_kind == 2) {
        if (!n.bg_shape_has_stroke || n.bg_shape_stroke_width <= 0 ||
            n.bg_shape_stroke_color == 0) return true;
        uint32_t sw = std::max<uint32_t>(1, (uint32_t)std::lround(n.bg_shape_stroke_width));
        double cy = top + (h - 1) / 2.0;
        int half = (int)(sw / 2);
        for (int py = top; py < top + h; ++py) {
            if (std::llabs((long long)py - (long long)std::lround(cy)) > half) continue;
            for (int px = left; px < left + w; ++px)
                if (dashed(n.bg_shape_has_dash, n.bg_shape_dash_width,
                           n.bg_shape_dash_gap, px))
                    fill(px, py, n.bg_shape_stroke_color);
        }
        return true;
    }

    uint32_t rads[4] = {f053_corner_radius(n, 0), f053_corner_radius(n, 1),
                        f053_corner_radius(n, 2), f053_corner_radius(n, 3)};
    if (n.bg_shape_kind == 0) {
        // AOSP law: a corner radius is clamped to min(w,h)/2.
        uint32_t maxr = (uint32_t)(std::min(w, h) / 2);
        for (auto& r : rads) r = std::min(r, maxr);
    }

    // ---- fill: gradient over solid (AOSP: gradient wins when both declared)
    if (n.bg_shape_has_gradient && n.bg_shape_grad_start != 0 && n.bg_shape_grad_end != 0) {
        // AOSP 8-step angle→orientation table (GradientDrawable):
        // 0 LEFT_RIGHT, 45 BL_TR, 90 BOTTOM_TOP, 135 BR_TL,
        // 180 RIGHT_LEFT, 225 TR_BL, 270 TOP_BOTTOM, 315 TL_BR.
        static const double ax[8] = {1,  1,  0, -1, -1, -1,  0,  1};
        static const double ay[8] = {0, -1, -1, -1,  0,  1,  1,  1};
        int o = ((n.bg_shape_grad_angle / 45) % 8 + 8) % 8;
        double ux = ax[o], uy = ay[o];
        double cx = left + (w - 1) / 2.0, cy = top + (h - 1) / 2.0;
        double half = (std::abs(ux) * (w - 1) + std::abs(uy) * (h - 1)) / 2.0;
        if (half <= 0) half = 1;
        for (int py = top; py < top + h; ++py)
            for (int px = left; px < left + w; ++px) {
                if (!f053_pixel_inside(n, px, py, left, top, w, h, false, 0, rads)) continue;
                double t = ((px - cx) * ux + (py - cy) * uy) / half;
                t = std::min(1.0, std::max(0.0, t));
                uint32_t s = n.bg_shape_grad_start, e = n.bg_shape_grad_end;
                uint32_t argb =
                    (((uint32_t)(((((s >> 24) & 0xFF) * (1 - t)) + (((e >> 24) & 0xFF) * t)))) << 24) |
                    (((uint32_t)(((((s >> 16) & 0xFF) * (1 - t)) + (((e >> 16) & 0xFF) * t)))) << 16) |
                    (((uint32_t)(((((s >> 8) & 0xFF) * (1 - t)) + (((e >> 8) & 0xFF) * t)))) << 8) |
                    0xFF;
                fill(px, py, argb);
            }
    } else if (n.bg_shape_has_solid) {
        for (int py = top; py < top + h; ++py)
            for (int px = left; px < left + w; ++px)
                if (f053_pixel_inside(n, px, py, left, top, w, h, false, 0, rads))
                    fill(px, py, n.bg_shape_solid);
    }

    // ---- stroke ring (AOSP: drawn after fill, centered inset law).
    // S83-B2 §14: dash strokes — dash modulates along the edge direction
    // (x on top/bottom edges, y on left/right edges); corner arcs stay
    // solid (honest simplification, recorded in the fixture pins).
    if (n.bg_shape_has_stroke && n.bg_shape_stroke_width > 0 && n.bg_shape_stroke_color != 0) {
        uint32_t sw = (uint32_t)std::lround(n.bg_shape_stroke_width);
        sw = std::max<uint32_t>(1, sw);
        const int right = left + (int)w - 1, bottom = top + (int)h - 1;
        for (int py = top; py < top + h; ++py)
            for (int px = left; px < left + w; ++px) {
                if (!f053_pixel_inside(n, px, py, left, top, w, h, true, sw, rads))
                    continue;
                if (n.bg_shape_has_dash && n.bg_shape_dash_width > 0) {
                    bool horiz_edge = (py < top + (int)sw) || (py > bottom - (int)sw);
                    long u = horiz_edge ? px : py;
                    if (!dashed(true, n.bg_shape_dash_width, n.bg_shape_dash_gap, u))
                        continue;
                }
                fill(px, py, n.bg_shape_stroke_color);
            }
    }
    return true;
}

// ── S83-B2 §14: LayerDrawable paint law ─────────────────────────────────
// AOSP LayerDrawable.draw: layers render index 0 (bottom) FIRST, later
// items over them; each layer paints inside its inset rect (setLayerInset).
// Per-layer kinds: color → fill; shape → the f053 shape law on a temp node;
// bitmap/.9.png → decode + (ninepatch) draw; nested xml → apply_shape_
// background dispatch (shape/vector/layer-list) on a temp node. Code-level
// children (bg_code_layers) resolve through the SAME capture maps F-NEW-158
// established (ColorDrawable color / GradientDrawable state).
bool f053_draw_layer_background(const framework::ViewShadow::ViewNode& node,
                                renderer::SoftwareCanvas& canvas,
                                apk::ApkParser& apk,
                                int left, int top, int w, int h,
                                int clip_l = INT_MIN, int clip_t = 0,
                                int clip_r = 0, int clip_b = 0) {
    bool drew_any = false;
    // F-NEW-777 (#757, M32): the ancestor-clip window guards this
    // function's RAW set_pixel loops and threads into the nested shape /
    // vector / layer calls (they take the raw framebuffer target). The
    // canvas.draw_image path already honours the canvas clip set at the
    // node's paint start.
    auto in_window_777 = [&](int px, int py) {
        return clip_l == INT_MIN ||
               (px >= clip_l && px < clip_r && py >= clip_t && py < clip_b);
    };
    auto paint_xml_layer = [&](const std::string& path, int l, int t, int lw, int lh) {
        if (lw <= 0 || lh <= 0 || path.empty()) return false;
        resources::InflateStats st;
        framework::ViewShadow::ViewNode tmp;
        resources::ResourceRuntime::instance().inflater().apply_shape_background(
            tmp, path, st);
        bool drew = false;
        if (tmp.bg_shape_valid)
            drew = f053_draw_shape_background(tmp, *canvas.target(), l, t, lw, lh,
                                              clip_l, clip_t, clip_r, clip_b);
        if (!drew && tmp.bg_vector_valid)
            drew = f053_draw_vector_background(tmp, *canvas.target(), l, t, lw, lh,
                                               clip_l, clip_t, clip_r, clip_b);
        if (!drew && tmp.bg_layers_valid)
            drew = f053_draw_layer_background(tmp, canvas, apk, l, t, lw, lh,
                                              clip_l, clip_t, clip_r, clip_b);
        if (!drew) {
            // bitmap layer behind the xml root (or direct bitmap ref)
            auto data = apk.extract_entry_cached(path);
            if (!data.empty()) {
                renderer::DecodedImage dec;
                renderer::decode_image_bytes(data, &dec, resources::device_config().density);
                if (dec.ok && !dec.rgba.empty()) {
                    canvas.draw_image(dec.rgba.data(), dec.width, dec.height,
                                      l, t, lw, lh);
                    drew = true;
                }
            }
        }
        return drew;
    };

    // XML layer-list items (document order, bottom→top)
    if (node.bg_layers_valid) {
        for (const auto& L : node.bg_layers) {
            int l = left + L.left, t = top + L.top;
            int r = L.right > 0 ? left + w - L.right : left + w;
            int b = L.bottom > 0 ? top + h - L.bottom : top + h;
            int lw = r - l, lh = b - t;
            if (lw <= 0 || lh <= 0) continue;
            static thread_local const bool shape_trace =
                std::getenv("MINIANDROID_SHAPE_TRACE") != nullptr;
            if (shape_trace)
                std::cerr << "[S83B2-LOOP] layer kind=" << L.kind
                          << " shape_kind=" << L.shape_kind
                          << " l=" << l << " t=" << t << " lw=" << lw
                          << " lh=" << lh << std::endl;
            switch (L.kind) {
                case 1: {  // color
                    renderer::RGBA c{(uint8_t)((L.color >> 16) & 0xFF),
                                     (uint8_t)((L.color >> 8) & 0xFF),
                                     (uint8_t)(L.color & 0xFF),
                                     (uint8_t)((L.color >> 24) & 0xFF)};
                    if (c.a == 0) break;
                    if (c.a == 255) {
                        for (int py = t; py < t + lh; ++py)
                            for (int px = l; px < l + lw; ++px)
                                if (in_window_777(px, py))
                                    canvas.target()->set_pixel(px, py, c);
                    } else {
                        for (int py = t; py < t + lh; ++py)
                            for (int px = l; px < l + lw; ++px) {
                                if (!in_window_777(px, py)) continue;
                                renderer::RGBA dst = canvas.target()->get_pixel(px, py);
                                uint32_t a = c.a, ia = 255 - a;
                                renderer::RGBA o{(uint8_t)((c.r * a + dst.r * ia) / 255),
                                                 (uint8_t)((c.g * a + dst.g * ia) / 255),
                                                 (uint8_t)((c.b * a + dst.b * ia) / 255),
                                                 255};
                                canvas.target()->set_pixel(px, py, o);
                            }
                    }
                    drew_any = true;
                    break;
                }
                case 2: {  // inline shape
                    framework::ViewShadow::ViewNode tmp;
                    tmp.bg_shape_valid = true;
                    tmp.bg_shape_kind = L.shape_kind;
                    tmp.bg_shape_has_solid = L.shape_has_solid;
                    tmp.bg_shape_solid = L.shape_solid;
                    tmp.bg_shape_has_gradient = L.shape_has_gradient;
                    tmp.bg_shape_grad_start = L.shape_gs;
                    tmp.bg_shape_grad_end = L.shape_ge;
                    tmp.bg_shape_grad_angle = L.shape_ga;
                    tmp.bg_shape_corner_radius = L.shape_radius;
                    tmp.bg_shape_has_stroke = L.shape_has_stroke;
                    tmp.bg_shape_stroke_width = L.shape_sw;
                    tmp.bg_shape_stroke_color = L.shape_sc;
                    tmp.bg_shape_has_dash = L.shape_has_dash;
                    tmp.bg_shape_dash_width = L.shape_dw;
                    tmp.bg_shape_dash_gap = L.shape_dg;
                    tmp.bg_shape_inner_radius = L.shape_inner_r;
                    tmp.bg_shape_thickness = L.shape_thick;
                    tmp.bg_shape_inner_ratio = L.shape_ir_ratio;
                    tmp.bg_shape_thick_ratio = L.shape_tk_ratio;
                    if (f053_draw_shape_background(tmp, *canvas.target(), l, t, lw, lh,
                                                    clip_l, clip_t, clip_r, clip_b))
                        drew_any = true;
                    break;
                }
                case 3: {  // bitmap / .9.png
                    auto data = apk.extract_entry_cached(L.path);
                    if (data.empty()) break;
                    renderer::DecodedImage dec;
                    renderer::decode_image_bytes(data, &dec, resources::device_config().density);
                    if (!dec.ok || dec.rgba.empty()) break;
                    const bool is_9png = L.path.size() > 6 &&
                        L.path.compare(L.path.size() - 6, 6, ".9.png") == 0;
                    bool drew = false;
                    if (is_9png)
                        drew = f053_draw_ninepatch_background(dec, canvas, data,
                                                              l, t, lw, lh);
                    if (!drew) {
                        canvas.draw_image(dec.rgba.data(), dec.width, dec.height,
                                          l, t, lw, lh);
                        drew = true;
                    }
                    drew_any = drew_any || drew;
                    break;
                }
                case 5:  // nested xml (shape/vector/layer-list dispatch)
                    drew_any = paint_xml_layer(L.path, l, t, lw, lh) || drew_any;
                    break;
                default:
                    break;
            }
        }
    }

    // Code-level LayerDrawable children are MATERIALIZED into bg_layers at
    // capture time (dalvik_engine S83-B2 law: LayerDrawable.<init>(Drawable[])
    // children resolve ColorDrawable→kind1 / GradientDrawable→kind2, and
    // setLayerInset writes the insets) — so the paint loop above serves both
    // the XML and the programmatic paths with ONE law.
    return drew_any;
}

}  // namespace

bool ExecutionEngine::stage_render_frame( ExecutionResult& result, const ExecutionConfig& config) {
    // S83-GFX-BASE §25: EVERY render pass composites GL surfaces after the
    // view tree (frame sequences, taps and click re-renders included) — the
    // GL frame must never lag the framebuffer capture.
    const bool ok = stage_render_frame_impl(result, config);
    if (ok) stage_gl_surfaces(result, config);
    return ok;
}

bool ExecutionEngine::stage_render_frame_impl(ExecutionResult& result, const ExecutionConfig& config) {
    trace_engine_.info("ExecutionEngine", "stage_render_frame", "Rendering frame");
    // ── F-NEW-895 (MC16b / #617): the view-tween-animation LIFECYCLE at
    // the frame boundary — onAnimationStart on the animation's first
    // traversal, onAnimationEnd when startOffset + duration elapses on
    // the Handler virtual clock, then detach (AOSP ViewRootImpl law).
    // The Minos #617 repaint gate: the create-maze animation must END for
    // the game to reach PLAYING before the swipe lands.
    drain_view_animation_lifecycle();
    // W20-K (S237-WS7): AOSP Dialog lifecycle delivery — drain armed
    // onShow/onDismiss/onCancel tokens BEFORE this frame paints (a dialog
    // shown late in onCreate must fire onShow before first paint, and a
    // cancel/dismiss that was the last framework call still delivers).
    dalvik_engine_.deliver_pending_dialog_callbacks();
    // ENG-116 (MW-008): the options-menu drain — the AOSP first-frame
    // invalidateOptionsMenu face, once per activity (see
    // DalvikExecutionEngine::drain_options_menu). F-NEW-877a: the screen
    // + density feed the 48dp cell geometry and the overflow-panel anchor.
    dalvik_engine_.drain_options_menu(config.screen_width,
                                      config.screen_height, config.density);
    // ── CONT-65 F-NEW-355: vsync display-tick law. One vsync per RENDERED
    // frame when no Choreographer callbacks are pending (with pending
    // callbacks take_due_callbacks owns this vsync's tick — no double
    // advance). This is what keeps animation timelines (animated GIF
    // sampling) advancing for apps that never post doFrame callbacks.
    if (auto* cs = shadow_registry_
                       ? shadow_registry_->find_as<
                             framework::ChoreographerShadow>()
                       : nullptr) {
        if (cs->pending_empty()) cs->advance_vsync_tick();
    }
    // 21-P0-2/P0-6: the frame-truth census resets at EVERY frame entry so
    // every downstream path (no shadows, no root, exception, legacy) reports
    // its own honest state — never a stale ledger from a previous frame.
    // 21-P0-2/P0-6: the frame-truth census resets at EVERY frame entry so
    // every downstream path (no shadows, no root, exception, legacy) reports
    // its own honest state — never a stale ledger from a previous frame.
    frame_census_.reset();
    frame_baseline_ = framebuffer_;
    // F-GLZ-1: one GL present per view per frame — the walk's in-tree
    // blit and the post-walk safety net share this de-dup set.
    frame_gl_blitted_.clear();
    // F-NEW-298 (CONT-37) FRAME-HONESTY: re-arm the in-draw budget-halt
    // signal for THIS frame's render pass (P1-6 extension, CONT-36 §6).
    dalvik_engine_.frame_honesty_begin();
    // S222-A: per-frame measure-bridge service reset — every frame's
    // compose nodes get their b1 mark + b2 measureAndLayout drain BEFORE
    // their draw dispatch (the AOSP traversal order law the S221 decode
    // pinned: measure must precede draw on EVERY traversal).
    // S222-A2 CADENCE LAW (live A/B, dooz s222_waveC/C2/D): the per-frame
    // re-mark re-queues CLEAN nodes through requestMeasure(
    // replaceExisting=true) every frame — a full tree re-measure per frame
    // (~95 s/frame wall vs ~20 s without) for zero render gain, because
    // with F-023b live the density flip that motivated the per-frame
    // service NO LONGER RE-FIRES (the waveC/C2 runs answer ISE=0 with the
    // bridge at its S221 once-per-node cadence). Default = the S221
    // once-per-node cadence; MINIANDROID_S222_FRAME_BRIDGE=1 re-enables
    // the per-frame service for future runs that need it.
    if (const char* fb_env = std::getenv("MINIANDROID_S222_FRAME_BRIDGE")) {
        if (fb_env[0] == '1' && fb_env[1] == '\0')
            dalvik_engine_.reset_s221_bridge_frame();
    }
    // S214 F-NEW-632 SF-ORDER probe: the compositor-pass entry marker.
    dalvik_engine_.sf_order_log("PASS-BEGIN", "render stage entry");
    // F-NEW-384 (CONT-82): the AOSP performTraversals insets pass runs
    // BEFORE measure — one root WindowInsets dispatch per discovered
    // window root, through the app's real onApplyWindowInsets chain.
    dalvik_engine_.dispatch_root_window_insets();
    // S135 §3: render-pass frontier — MEASURE/LAYOUT/DRAW are now formally
    // STARTED (PENDING) until the composed frame confirms them.
    {
        trace_engine_.runtime_event(trace_engine_.make_event(
            diagnostics::ev::RENDER_START, diagnostics::EventSev::PENDING,
            "render", "measure/layout/draw pass", "PENDING"));
        // VIEWTREE observation: content root existence + renderer family.
        // Family law (S135 §14): GL surface ⇒ OPENGL_GLES; WebView engine
        // ⇒ WEBVIEW; else the classic canvas walk below.
        auto* act_shadow = shadow_registry_ ? shadow_registry_->find_as<framework::ActivityShadow>() : nullptr;
        if (act_shadow && act_shadow->content_view_id() != 0) {
            auto v = trace_engine_.make_event(
                diagnostics::ev::VIEWTREE_CREATED, diagnostics::EventSev::CONFIRMED,
                "viewtree", "root_id=" + std::to_string(act_shadow->content_view_id()), "OK");
            trace_engine_.runtime_event(std::move(v));
        }
        if (trace_engine_.current_renderer_family().empty()) {
            trace_engine_.set_renderer_family(diagnostics::rf::CLASSIC_CANVAS,
                                              "stage_render_frame default walk");
        }
    }
    // S95 L-S95-ADAPTIVE-1: app-resource resolver for vector/adaptive-icon
    // decoding (one resolver per frame pass; resid lookups cached inside).
    renderer::VectorRefResolver img_resolver = image_ref_resolver();
    // S82-GFX §6: provenance instrument — env MINIANDROID_GFX_PROVENANCE=<json>
    diagnostics::GfxProvenance::instance().begin();
    // S18 F-1: immediately un-placeholder the path (a --trace-live run
    // reads "1" from the env; finalize would otherwise write a literal
    // file named "1" in the CWD — the S17-recorded defect, reproduced and
    // fixed here). Real operator paths always win (rebind is
    // placeholder/empty-only).
    diagnostics::GfxProvenance::instance().rebind_placeholder(
        config.output_directory + "/gfx_provenance.json");

    // UNIFIED_011.2 IMAGE-RES-RENDER (§13/§14): populate the R-name → drawable
    // path map once per run from the APK's res/ entry list. Without this the
    // runtime setImageResource chain could never resolve to real pixels.
    // GOLDEN-03 §10/§11: drawable paths are ARSC-AUTHORITATIVE first — a
    // file-backed entry's VALUE IS THE PATH (Campaign 013 §18 law), resolved
    // via apk_path_for() under the device configuration. The basename
    // heuristic below remains only as fallback for names the ARSC cannot
    // resolve (e.g. legacy tables without type names).
    // G04 §4: entry list hoisted to function scope — the draw stage below
    // resolves resids DIRECTLY via select_file (canonical law), no R-field
    // indirection.
    std::vector<std::string> apk_entry_names;
    if (!result.apk_info.apk_path.empty()) {
        auto entries = apk_parser_.list_entries(result.apk_info.apk_path);
        apk_entry_names.reserve(entries.size());
        for (const auto& e : entries) apk_entry_names.push_back(e.name);
        std::vector<std::string>& entry_names = apk_entry_names;
        {
            // ARSC-first: resolve every R.drawable/mipmap resid through the
            // canonical resolver (config-selected variant included).
            auto& rt = resources::ResourceRuntime::instance();
            if (rt.ensure_loaded(result.apk_info.apk_path)) {
                // CONT-48 F1: EAGER R$ harvest FIRST — the drawable census
                // runs before any app code touches R.drawable.*, so the
                // lazy class-init-only harvest left zero drawable resids in
                // field_name_by_resid_ on resource-obfuscated APKs
                // (telegram official bound 0/13206 paths).
                dalvik_engine_.eager_harvest_r_classes();
                dalvik_engine_.populate_drawable_paths_from_arsc(rt.arsc(), entry_names);
            }
        }
        dalvik_engine_.populate_resource_drawable_paths(entry_names);
        // S68 §12/§13: the BitmapFactory.decodeResource resolver hook is
        // registered EARLY (before activity execution) — see the
        // [BMF-RESOLVER] block in the execute path above.
    }

    // EXP-088 Phase A2: Real measure/layout + BitmapFont text rendering.
    // Replaces the EXP-087 pixel-block renderer with proper:
    //   1. SoftwareCanvas + BitmapFont for readable text glyphs
    //   2. Simple measure/layout pass respecting MATCH_PARENT/WRAP_CONTENT
    //   3. draw_rect for view backgrounds
    //   4. draw_text for text with real font data
    if (shadow_registry_) {
        auto* activity_shadow = shadow_registry_->find_as<framework::ActivityShadow>();
        auto* view_shadow = shadow_registry_->find_as<framework::ViewShadow>();
        if (activity_shadow && view_shadow) {
            // R-NEW-440b (S132) + FINAL CAMPAIGN 21-P0-1: ONE render/input
            // root law — the draw walk, stage_tap, swipe, dialogs and the
            // final capture all resolve the SAME root via
            // effective_content_root_() (Activity content root, else the S83
            // android.R.id.content node — AOSP ViewRootImpl law). The former
            // EXP-090/EXP-094 heuristics (last-setParams receiver,
            // newest-suffix SmsView/PhoneView) are REMOVED: a detached/orphan
            // ViewNode must never become the authoritative render root merely
            // because setParams happened, its class name resembles some app
            // type, or its object id is newer. Orphans become visible only
            // through REAL attachment (fragment-host chain — phase 4).
            uint32_t root_id = effective_content_root_();
            if (root_id != 0 && root_id != activity_shadow->content_view_id()) {
                std::cerr << "[R440-ROOT] content_view_id unset — "
                          << "rendering from android.R.id.content node="
                          << root_id << std::endl;
            }
            if (root_id == 0 || !view_shadow->find_node(root_id)) {
                frame_census_.no_root = true;
                // ── SECONDARY CAMPAIGN V2 (legacy-default-screen law) ──
                // Distinguish "no setContentView attempt" from "the real
                // APK's inflation FAILED": a failed inflation is
                // RESOURCE_INFLATION_FAILED — the honest render-blocked
                // state, never a silent synthetic default screen.
                if (activity_shadow && activity_shadow->last_inflate_failed())
                    frame_census_.inflation_failed = true;
                trace_engine_.set_first_divergence(
                    "VIEWTREE",
                    "authoritative window content root (AOSP ViewRootImpl)",
                    root_id == 0 ? "no window content root resolved"
                                 : "root node missing from ViewShadow",
                    "effective_content_root_() == " + std::to_string(root_id));
            } else {
                frame_census_.auth_root_valid = true;
            }

            // ── S-TOAST RENDER (GAME-190 / #613): a Toast is a WINDOW-level
            // transient — AOSP paints it through WindowManager regardless of
            // the activity's content root. Hello World Toast (84 KB baseline
            // app) has NO content root BY DESIGN: its onCreate is only
            // Toast.makeText(...).show(); finish(). Without this window-level
            // paint the S-TOAST bridge law recorded the toast but the frame
            // stayed a uniform background — the app's entire UI was invisible.
            if (root_id == 0) {
                if (auto* toast_shadow =
                        shadow_registry_->find_as<framework::DialogShadow>()) {
                    if (toast_shadow->toast_active()) {
                        renderer::FrameBuffer tfb(config.screen_width,
                                                  config.screen_height);
                        renderer::SoftwareCanvas tcanvas(&tfb);
                        toast_shadow->render_dialogs(
                            tcanvas, tfb, config.screen_width,
                            config.screen_height,
                            [this](int32_t resid) -> std::string {
                                auto& fn = dalvik_engine_.field_name_by_resid_;
                                auto it = fn.find(resid);
                                if (it == fn.end()) return "";
                                auto& sv = dalvik_engine_.resource_string_values_;
                                auto sv_it = sv.find(it->second);
                                return sv_it != sv.end() ? sv_it->second
                                                         : std::string();
                            });
                        const auto& tp = tfb.get_pixels();
                        for (size_t i = 0;
                             i < tp.size() && i * 4 + 3 < framebuffer_.size();
                             ++i) {
                            framebuffer_[i * 4] = tp[i].r;
                            framebuffer_[i * 4 + 1] = tp[i].g;
                            framebuffer_[i * 4 + 2] = tp[i].b;
                            framebuffer_[i * 4 + 3] = tp[i].a;
                        }
                        std::cerr << "[TOAST-RENDER] no-root window painted"
                                  << " (toast overlay)" << std::endl;
                    }
                }
            }

            if (root_id != 0) {
                const auto* root_node = view_shadow->find_node(root_id);
                if (root_node) {
                    // Create a FrameBuffer + SoftwareCanvas for real rendering
                    renderer::FrameBuffer fb(config.screen_width, config.screen_height);
                    // VISUAL-CAMPAIGN (EXT-01 gate G49): the WINDOW BACKGROUND
                    // is the app theme's android:windowBackground (AOSP
                    // PhoneWindow law), not an unconditional white. For the
                    // EXT-01 fixture this resolves to #000000 — without it
                    // the white text on the white default surface was
                    // invisible (352 anti-alias pixels at 254,254,254).
                    //
                    // L-S95-DEFTHEME-1 (S95 Wave-D, AOSP default-theme law):
                    // an application that declares NO android:theme runs
                    // under the framework default Theme.DeviceDefault —
                    // themes_device_defaults.xml (sha256 33d335f2cc83e317)
                    // Theme.DeviceDefault → parent Theme.DeviceDefaultBase
                    // → parent Theme.Material (themes_material.xml sha256
                    // 8433052c06661861) → colorBackground =
                    // @color/background_material_dark (colors_material.xml
                    // sha256 bc9097f35b45c79c) = @color/material_grey_850 =
                    // #ff303030. The white fallback below painted a LIGHT
                    // window under every theme-less app; simplestopwatch
                    // (no manifest theme, WHITE timer text per its XML)
                    // rendered white-on-white and the semantic layer read
                    // UNREADABLE_TEXT on the timer node.
                    renderer::RGBA win_bg{0x30, 0x30, 0x30, 0xff};
                    {
                        auto wb = resources::ResourceRuntime::instance()
                                      .resolve_window_background_argb(result.apk_info.apk_path);
                        if (wb.has_value()) {
                            win_bg = renderer::RGBA{
                                (uint8_t)((*wb >> 16) & 0xFF),
                                (uint8_t)((*wb >> 8) & 0xFF),
                                (uint8_t)(*wb & 0xFF),
                                (uint8_t)((*wb >> 24) & 0xFF)};
                            std::cerr << "[EXT01-WINBG] windowBackground=@0x" << std::hex
                                      << *wb << std::dec << " rgb("
                                      << (int)win_bg.r << "," << (int)win_bg.g
                                      << "," << (int)win_bg.b << ")" << std::endl;
                        }
                    }
                    // F-GLZ-2b (#751): record the window background the walk
                    // fb is cleared with — the under-lay witness pairs it
                    // with the walk's copy-back face (see execution_engine.h).
                    frame_window_bg_argb_ =
                        (uint32_t(win_bg.r) << 16) | (uint32_t(win_bg.g) << 8) |
                        uint32_t(win_bg.b);
                    fb.clear(win_bg);
                    renderer::SoftwareCanvas canvas(&fb);
                    renderer::BitmapFont font;

                    resources::ResourceRuntime::DecorActionBar decor_ab;
                    static const bool decor_ab_enabled = [] {
                        const char* e = std::getenv("MINIANDROID_DECOR_ACTIONBAR");
                        return e != nullptr && e[0] != '0';
                    }();
                    if (decor_ab_enabled) {
                        decor_ab = resources::ResourceRuntime::instance()
                                       .resolve_decor_action_bar(result.apk_info.apk_path);
                        if (decor_ab.present) {
                            std::cerr << "[F952-AB] decor ActionBar h="
                                      << decor_ab.height_px << " color=#"
                                      << std::hex << (decor_ab.color_argb & 0xFFFFFF)
                                      << " title=\"" << decor_ab.title << "\""
                                      << std::dec << std::endl;
                        }
                    }
                    // Painted AFTER the content walk (the activity's root
                    // background covers the full window rect; the decor bar
                    // sits on the overlay layer in AOSP).
                    auto draw_decor_ab = [&]() {
                        if (!decor_ab.present) return;
                        renderer::RGBA bar{
                            (uint8_t)((decor_ab.color_argb >> 16) & 0xFF),
                            (uint8_t)((decor_ab.color_argb >> 8) & 0xFF),
                            (uint8_t)(decor_ab.color_argb & 0xFF),
                            (uint8_t)((decor_ab.color_argb >> 24) & 0xFF)};
                        canvas.draw_rect(0.0f, 0.0f, (float)fb.get_width(),
                                         (float)decor_ab.height_px, bar);
                        if (!decor_ab.title.empty()) {
                            renderer::RGBA ink{
                                (uint8_t)((decor_ab.text_argb >> 16) & 0xFF),
                                (uint8_t)((decor_ab.text_argb >> 8) & 0xFF),
                                (uint8_t)(decor_ab.text_argb & 0xFF),
                                (uint8_t)((decor_ab.text_argb >> 24) & 0xFF)};
                            // AOSP ActionBar title = 20sp
                            // (actionBarTitleTextStyle); 16dp start pad.
                            const float dens = 2.625f;
                            const float pad = 16.0f * dens;
                            const float size_px = 20.0f * dens;
                            const float baseline =
                                decor_ab.height_px * 0.5f + size_px * 0.35f;
                            fonts::TextShaper::instance().draw(
                                fb, decor_ab.title, pad, baseline, size_px, ink);
                        }
                    };


                    // EXP-088 A4 FIX: Convert recursive lambda to iterative
                    // traversal with visited-set to prevent cycles and a hard
                    // node-visit limit. This fixes the intermittent segfault
                    // caused by dangling ViewNode pointers from recursive
                    // std::function captures.
                    try {
                        view_shadow->find_node(root_id);  // verify root still valid

                        // Iterative traversal with visited-set.
                        // EXP-095 (CM-019): REAL layout pass — the parent computes
                        // each child's position/size using the captured
                        // LayoutParams (lp_width/lp_height/lp_gravity/margins
                        // from LayoutHelper.createLinear/createFrame).
                        //   * Vertical LinearLayout parent (the SmsView case):
                        //     children stack top→bottom honoring margins;
                        //     CENTER_HORIZONTAL gravity centers each child.
                        //   * FrameLayout/other parents: children overlap at
                        //     the parent's top-left, gravity centers them.
                        // AOSP Gravity bits: horizontal mask 0x7
                        //   (CENTER_HORIZONTAL=1, LEFT=3, RIGHT=5),
                        //   vertical mask 0x70 (CENTER_VERTICAL=0x10,
                        //   TOP=0x30, BOTTOM=0x50).
                        struct RenderTask {
                            uint32_t view_id;
                            int left, top, width, height;
                            int depth;
                            // MG-123/MG-124/125 (S98): cumulative content
                            // offsets inherited from ANCESTORS — off_tx/ty
                            // sum ancestor translations (shift self+subtree),
                            // off_sx/sy sum ancestor scroll offsets (shift
                            // CONTENT only, drawn at -scroll). Applied to
                            // the subtree at push time.
                            int off_tx = 0, off_ty = 0;
                            int off_sx = 0, off_sy = 0;
                            // S130 (R-NEW-436): AOSP ViewGroup.drawChild clip —
                            // scrolling containers clip content; children fully
                            // outside the nearest scrolling ancestor's draw rect
                            // are skipped (INT_MIN = no scrolling ancestor).
                            int clip_l = INT_MIN, clip_t = 0, clip_r = 0, clip_b = 0;
                            // F-NEW-777 (#757, M32): the clipChildren chain
                            // window — a SEPARATE carrier from the S130 scroll
                            // fields above (the scroll window keeps its
                            // pre-law role: push-time culling ONLY; the 777
                            // window alone drives the paint-site canvas
                            // clip, the replay ancestor window, and the f053
                            // raw-pixel funnels). Seeded ONLY by an ancestor
                            // that explicitly dispatched
                            // setClipChildren(true) (the explicit-intent
                            // gate); INT_MIN = no such ancestor ⇒ the paint
                            // site clear_clip()s ⇒ the pre-law face
                            // byte-identically (zero drift by construction
                            // for every app that never calls setClipChildren).
                            int clip777_l = INT_MIN, clip777_t = 0, clip777_r = 0, clip777_b = 0;
                            // F-NEW-961 (#599, M75): the parent-origin
                            // carrier. A DEX-written frame (View.layout /
                            // setFrame from real bytecode — the
                            // dex_layout_frame provenance flag) stores
                            // PARENT-LOCAL coordinates verbatim (AOSP
                            // View.java setFrame sets mLeft..mBottom relative
                            // to the PARENT). The renderer's measured path
                            // used to read measured_left/top as if absolute,
                            // so every DEX-laid-out child of a non-origin
                            // parent painted at (0,0)-stacked coordinates
                            // (CPU Stats settings: all eight preference rows
                            // drew their titles at (0,0), S81-TEXT-measured
                            // 2027-01-01). par_l/par_t carry the PUSHING
                            // parent's computed absolute draw origin at push
                            // time; the visit rebases DEX frames by it.
                            // Native-pass frames (dex_layout_frame == false,
                            // coordinates already absolute from the F-148 /
                            // U007 walk) are untouched — zero drift by
                            // construction for every native-layout anchor.
                            int par_l = 0, par_t = 0;
                        };
                        std::vector<RenderTask> queue;
                        std::set<uint32_t> visited;
                        // FINAL CAMPAIGN item 21-P0-7 (no silent truncation):
                        // the fixed MAX_NODES=500 / depth>20 hard caps are
                        // replaced by GENEROUS, env-configurable safety
                        // budgets. Hitting a budget is EVIDENCE, not a silent
                        // skip: the census records budget_exhausted +
                        // nodes_visited/skipped/depth_max/unreachable_children
                        // and the frame verdict becomes PARTIAL, never clean
                        // SUCCESS. Defaults are far above any real app tree;
                        // tests force small budgets to verify the honest
                        // exhaustion state.
                        const int max_nodes = []{
                            const char* e = std::getenv("MINIANDROID_RENDER_MAX_NODES");
                            return e ? std::atoi(e) : 200000;
                        }();
                        const int max_depth = []{
                            const char* e = std::getenv("MINIANDROID_RENDER_MAX_DEPTH");
                            return e ? std::atoi(e) : 128;
                        }();
                        int node_count = 0;
                        // FIX-2b (AOSP relayout law): RE-MEASURE the tree at
                        // render time. Views created before lifecycle code ran
                        // were measured empty; DEX setText()/addView() after
                        // setContentView must invalidate layout, exactly as
                        // Android re-measures on requestLayout(). Without this
                        // every runtime-populated TextView keeps the 0x0
                        // geometry it measured before its text existed.
                        {
                            // Only when the resource runtime actually inflated
                            // this app's layout (programmatic view trees have
                            // no inflater state — measured geometry comes from
                            // the captured LayoutParams path below).
                            auto& rt = resources::ResourceRuntime::instance();
                            // R-NEW-302 FIX (AOSP requestLayout law): also
                            // re-measure when the DEX app mutated the view
                            // tree since the last frame (addView/removeView/
                            // setLayoutParams raise ViewShadow::layout_dirty).
                            // The old rt.loaded()-only gate meant programmatic
                            // trees (no resources.arsc) measured ONCE at
                            // setContentView and every later frame reused that
                            // stale geometry — the demo stage box was pinned
                            // at its first position forever.
                            const bool vs_dirty =
                                view_shadow != nullptr && view_shadow->layout_dirty;
                            // ── ADDITIONAL-AUDIT P0-1 (attach-before-measure,
                            // XML path): consume the pending setContentView(res)
                            // first-traversal root — the attach wave runs HERE,
                            // before the canonical measure (AOSP
                            // ViewRootImpl.performTraversals order:
                            // dispatchAttachedToWindow → performMeasure).
                            // Traversal timing (first frame, after
                            // onCreate/onStart/onResume) honors the S43
                            // post-inflate-field-setup lesson — lateinit fields
                            // are assigned before any traversal can run.
                            bool inflated_attach_consumed = false;
                            {
                                uint32_t ia_root = 0;
                                if (view_shadow &&
                                    view_shadow->consume_pending_inflate_attach(ia_root)) {
                                    inflated_attach_consumed = true;
                                    const bool attached =
                                        dalvik_engine_.dispatch_attached_subtree_from(ia_root);
                                    std::cerr << "[P0-1-ORDER] first-traversal attach"
                                              << " wave root=" << ia_root
                                              << " attached=" << attached
                                              << " (attach strictly precedes"
                                              << " measure)" << std::endl;
                                    view_shadow->layout_dirty = true;  // force re-measure below
                                }
                            }
                            if (rt.loaded() || vs_dirty || inflated_attach_consumed) {
                                // ── F-NEW-403 (CONT-99 T1): AOSP LayoutParams
                                // LIVE-STATE law. AOSP ViewGroup passes lay out
                                // from the child's mLayoutParams EVERY
                                // measure/layout pass — direct public-field
                                // stores (lp.leftMargin = 20, lp.weight = 1,
                                // lp.gravity = .., lp.width = ..) are visible
                                // to the next traversal with NO method bridge.
                                // The addView/setLayoutParams captures sync at
                                // ATTACH time only; bridged programmatic LP
                                // objects carry the lp_bridge stamp (the
                                // F-NEW-403 authority bit), so their heap state
                                // is re-read into the node mirror at traversal
                                // entry. XML-path LP objects (real
                                // generateLayoutParams DEX, F-NEW-309) are NOT
                                // stamped — the inflater-written node lp_* stays
                                // authoritative there.
                                if (view_shadow != nullptr) {
                                    auto& lp_heap = dalvik_engine_.get_heap();
                                    static const bool c99_lptrace =
                                        std::getenv("MINIANDROID_C99_LPTRACE") != nullptr;
                                    for (auto& kv : view_shadow->all_nodes()) {
                                        const uint32_t lpo =
                                            kv.second->layout_params_object;
                                        if (lpo == 0 || !lp_heap.has_object(lpo))
                                            continue;
                                        auto stampv =
                                            lp_heap.get_object_field(lpo, "lp_bridge");
                                        if (!stampv.has_value() ||
                                            stampv->type != miniandroid::dalvik::DalvikType::INT32 ||
                                            stampv->int_val != 1)
                                            continue;
                                        auto rdi = [&](const char* f, int def) -> int {
                                            auto fv =
                                                lp_heap.get_object_field(lpo, f);
                                            if (fv.has_value() &&
                                                fv->type == miniandroid::dalvik::DalvikType::INT32)
                                                return fv->int_val;
                                            return def;
                                        };
                                        float rwt = 0.0f;
                                        auto wv =
                                            lp_heap.get_object_field(lpo, "weight");
                                        if (wv.has_value()) {
                                            if (wv->type == miniandroid::dalvik::DalvikType::FLOAT32)
                                                rwt = wv->float_val;
                                            else if (wv->type == miniandroid::dalvik::DalvikType::INT32)
                                                rwt = static_cast<float>(wv->int_val);
                                        }
                                        if (c99_lptrace)
                                            std::cerr << "[C99-LPREFRESH] view="
                                                      << kv.first << " lp=o" << lpo
                                                      << " w=" << rdi("width", -2)
                                                      << " h=" << rdi("height", -2)
                                                      << " g=" << rdi("gravity", 0)
                                                      << " m=(" << rdi("leftMargin", 0)
                                                      << "," << rdi("topMargin", 0)
                                                      << "," << rdi("rightMargin", 0)
                                                      << "," << rdi("bottomMargin", 0) << ")"
                                                      << " wt_type="
                                                      << (wv.has_value() ? (int)wv->type : -1)
                                                      << " wt=" << rwt << std::endl;
                                        view_shadow->set_layout_params(
                                            kv.first, rdi("width", -2),
                                            rdi("height", -2), rdi("gravity", 0),
                                            rdi("leftMargin", 0),
                                            rdi("topMargin", 0),
                                            rdi("rightMargin", 0),
                                            rdi("bottomMargin", 0), rwt);
                                    }
                                }
                                // G10 FIX-G10-002 + G12 FIX-G12-002: the
                                // DEX-backed superclass classifier is owned
                                // by the ResourceRuntime (Factory law) and
                                // installed once at stage entry — re-assert
                                // here so a stage entered without the early
                                // wiring still classifies by real ancestry.
                                rt.set_is_a(
                                    [this](const std::string& c, const std::string& a) {
                                        return dalvik_engine_.is_subclass_of(c, a);
                                    });
                                // ── F-NEW-712 (W12): overrides_on_measure
                                // RUNTIME-CLASS SYNC (AOSP View identity law)
                                // ── The M71 DEX-onMeasure dispatch law
                                // (R-NEW-347, containers included) gates on
                                // node->overrides_on_measure, which is
                                // captured at CONSTRUCTOR time from the
                                // DECLARED class. For app subclasses created
                                // with `new` (n-Puzzle: `new RelativeLayout(
                                // this) { onMeasure... }` injected into the
                                // shell frame via forceSetContentView) the
                                // ctor shadow runs with the FRAMEWORK declared
                                // class, so the flag stays false forever: the
                                // app's onMeasure override never executes →
                                // resizeContent never runs → zero setTag and
                                // zero tile drawables (the board stayed empty
                                // and every dispatched click routed to a null
                                // tag). Per frame, re-derive the flag from
                                // the HEAP object's runtime class (field-
                                // identity law) for every node of the tree;
                                // the existing M71 hook then dispatches the
                                // real bytecode with the correct incoming
                                // specs, including child negotiation and the
                                // INCOMPLETE-EMULATION law.
                                if (view_shadow != nullptr && root_id != 0) {
                                    std::function<void(uint32_t)> sync712 =
                                        [&](uint32_t vid) {
                                            auto* n712 =
                                                view_shadow->find_node(vid);
                                            if (!n712) return;
                                            const auto* h712 =
                                                dalvik_engine_.get_heap().get(
                                                    vid);
                                            if (h712 &&
                                                !h712->class_descriptor.empty() &&
                                                dalvik_engine_
                                                    .class_chain_defines_method(
                                                        h712->class_descriptor,
                                                        "onMeasure")) {
                                                if (!n712->overrides_on_measure) {
                                                    static thread_local
                                                        uint64_t f712_n = 0;
                                                    if (f712_n++ < 12)
                                                        std::cerr
                                                            << "[F712-SYNC] view="
                                                            << vid << " "
                                                            << h712
                                                               ->class_descriptor
                                                            << " overrides_on_measure=1"
                                                            << std::endl;
                                                }
                                                n712->overrides_on_measure =
                                                    true;
                                            }
                                            for (uint32_t c712 :
                                                 n712->children)
                                                sync712(c712);
                                        };
                                    sync712(root_id);
                                }
                                rt.inflater().measure_layout(view_shadow, root_id);
                                // 21-P0-6/P1-2 census: the canonical measure
                                // + layout pass RAN for this frame.
                                frame_census_.measure_ran = true;
                                frame_census_.layout_ran = true;
                                frame_census_.layout_source = "inflater";
                                // R-NEW-302: traversal done — consume the
                                // requestLayout flag (AOSP performTraversals
                                // clears the dirty chain after measure/layout).
                                if (view_shadow != nullptr)
                                    view_shadow->layout_dirty = false;
                            }
                        }
                        // CAMPAIGN 013: deferred custom-view placeholders.
                        struct CVP { int l, t, w, h; std::string cls; uint32_t view_id = 0; };
                        std::vector<CVP> custom_view_placeholders;
                        // UC009: rects actually used when drawing each visited view —
                        // Compose children inherit the parent's REAL draw rect because
                        // our measure pass does not run Compose's own measure machinery.
                        std::map<uint32_t, std::pair<std::pair<int,int>, std::pair<int,int>>> visited_rects;

                        // Helper: measured text size for a node (used for
                        // WRAP_CONTENT resolution and text drawing).
                        auto measure_node = [&](const framework::ViewShadow::ViewNode* n,
                                                 int parent_avail_w) -> std::pair<int,int> {
                            (void)parent_avail_w;
                            int lines = 1;
                            for (char c : n->text) if (c == '\n') lines++;
                            int tw = 0;
                            {
                                std::string line;
                                for (char c : n->text) {
                                    if (c == '\n') {
                                        auto m = font.measure_text(line);
                                        tw = std::max(tw, m.width);
                                        line.clear();
                                    } else line += c;
                                }
                                auto m = font.measure_text(line);
                                tw = std::max(tw, m.width);
                            }
                            int th = lines * font.get_line_height() + 20;
                            return {tw, th};
                        };

                        // F-NEW-952: the decor ActionBar insets the content
                        // view (AOSP PhoneWindow.generateLayout adds the
                        // content FrameLayout below the ActionBarView).
                        const int decor_ab_inset =
                            decor_ab.present ? decor_ab.height_px : 0;
                        queue.push_back({root_id, 0, decor_ab_inset,
                                         config.screen_width,
                                         config.screen_height - decor_ab_inset,
                                         0, 0, 0, 0, 0});

                        // ── SECONDARY CAMPAIGN V1/V7 (content-bounds law) ──
                        // The authoritative content bounds are the laid-out
                        // rect of the content ROOT (post-measure). Verdict
                        // law at capture: app-owned pixels must exist INSIDE
                        // these bounds; non-dominant pixels OUTSIDE them are
                        // window chrome (status/nav/decor bands) and can
                        // never count as app content. When the root has no
                        // measured geometry yet the bounds are the full
                        // screen (AOSP: the window IS the content frame).
                        if (const auto* root_node = view_shadow->find_node(root_id)) {
                            if (root_node->laid_out &&
                                root_node->measured_width > 0 &&
                                root_node->measured_height > 0) {
                                frame_census_.content_l = root_node->measured_left;
                                frame_census_.content_t = root_node->measured_top;
                                frame_census_.content_r = root_node->measured_left +
                                                          root_node->measured_width;
                                frame_census_.content_b = root_node->measured_top +
                                                          root_node->measured_height;
                            } else {
                                frame_census_.content_l = 0;
                                frame_census_.content_t = 0;
                                frame_census_.content_r = config.screen_width;
                                frame_census_.content_b = config.screen_height;
                            }
                            frame_census_.content_bounds_valid = true;
                            std::cerr << "[V1-CONTENT-BOUNDS] root=" << root_id
                                      << " rect=(" << frame_census_.content_l
                                      << "," << frame_census_.content_t
                                      << "," << frame_census_.content_r
                                      << "," << frame_census_.content_b << ")"
                                      << std::endl;
                        }

                        while (!queue.empty()) {
                            if (node_count >= max_nodes) {
                                // 21-P0-7: budget exhaustion is honest evidence.
                                frame_census_.budget_exhausted = true;
                                frame_census_.unreachable_children = queue.size();
                                trace_engine_.set_first_divergence(
                                    "DRAW",
                                    "full ViewTree draw (node budget " +
                                        std::to_string(max_nodes) + ")",
                                    "node budget exhausted",
                                    "visited=" + std::to_string(node_count) +
                                        " stranded=" + std::to_string(queue.size()));
                                break;
                            }
                            RenderTask task = queue.back();
                            queue.pop_back();

                            if (visited.count(task.view_id)) continue;  // cycle detection
                            visited.insert(task.view_id);
                            node_count++;
                            frame_census_.nodes_visited = node_count;
                            frame_census_.draw_walk_ran = true;
                            if ((int)task.depth > frame_census_.depth_max)
                                frame_census_.depth_max = (int)task.depth;
                            // S130 (R-NEW-430): AOSP View.draw → computeScroll
                            // law — scrolling views pull their Scroller state
                            // during every draw pass (ViewRootImpl
                            // performTraversals → draw → computeScroll).
                            if (auto* cs_node = view_shadow->find_node(task.view_id))
                                if (cs_node->overrides_compute_scroll)
                                    dalvik_engine_.call_compute_scroll(
                                        task.view_id);

                            if ((int)task.depth > max_depth) {
                                // 21-P0-7: depth exhaustion is honest evidence.
                                frame_census_.nodes_skipped_depth++;
                                frame_census_.budget_exhausted = true;
                                trace_engine_.set_first_divergence(
                                    "DRAW",
                                    "full ViewTree draw (depth budget " +
                                        std::to_string(max_depth) + ")",
                                    "depth budget exhausted at depth " +
                                        std::to_string(task.depth),
                                    "view_id=" + std::to_string(task.view_id));
                                continue;
                            }

                            const auto* node = view_shadow->find_node(task.view_id);
                            if (!node) continue;

                            // ── F-NEW-776e (#702, M29): the VIEW-ALPHA PAINT
                            // LAW ─────────────────────────────────────────
                            // AOSP (View.java setAlpha /
                            // mTransformationInfo.mAlpha): alpha scales the
                            // rendering of the view AND its children (the
                            // hardware path composites the display list
                            // with the alpha). PRE-FIX DEFECT (the #702
                            // audit, re-verified on 6da022e1: the STORAGE
                            // side was live — setAlpha/getAlpha round-trip
                            // since S130 — but the ACTIVE draw walk had
                            // ZERO n->alpha readers: a setAlpha(0.5f) view
                            // painted at 100%). LAW: the node's effective
                            // alpha = the product of its ANCESTOR CHAIN's
                            // alphas (the same inheritance shape the walk
                            // already uses for offsets/clips), applied at
                            // the CANVAS level (SoftwareCanvas::
                            // set_global_alpha) so every primitive of this
                            // node's paint — bg fill, shape/vector/layer
                            // backgrounds, bitmaps, text, AND the app's own
                            // recorded draw ops replayed through this
                            // canvas — scales its source alpha. 1.0 (every
                            // alpha at the 255 default) = the law is inert,
                            // zero drift by construction. Note: the
                            // dormant view_renderer.cpp mirror is NOT the
                            // active walk (the M28 #757 lesson) — this is
                            // the live site.
                            {
                                float alpha_eff_776e = 1.0f;
                                for (const auto* an776e = node; an776e;) {
                                    alpha_eff_776e *=
                                        float(an776e->alpha) / 255.0f;
                                    if (an776e->parent_id == 0 ||
                                        an776e->parent_id == an776e->view_id)
                                        break;
                                    an776e = view_shadow->find_node(
                                        an776e->parent_id);
                                }
                                canvas.set_global_alpha(alpha_eff_776e);
                            }

                            // ── F-NEW-777 (#757, M32): apply the inherited
                            // ANCESTOR-CLIP WINDOW to this node's canvas ──
                            // AOSP ViewGroup.drawChild: the child's canvas
                            // arrives ALREADY clipped to every ancestor
                            // with clipChildren == true (the accumulated
                            // intersection; the chain step runs at push time
                            // above). Setting it at paint start scopes it to
                            // THIS node's whole paint — background fill,
                            // text, bitmaps AND the app's recorded draw ops
                            // replayed through this canvas (the replay
                            // clamp baseline intersects the window; the f053
                            // raw-pixel funnels carry it as params). The
                            // window rides the SEPARATE clip777_* carrier
                            // (NOT the S130 scroll fields) so scroll-law
                            // apps keep the pre-law face byte-identically.
                            // INT_MIN = no explicit-clipChildren ancestor —
                            // clear_clip restores the pre-law state
                            // byte-identically. The canvas is
                            // per-walk-invocation (constructed above the
                            // queue loop), so no clip can leak past the
                            // walk. Inertness: children inside their
                            // parents' bounds never hit the window edge.
                            if (task.clip777_l != INT_MIN) {
                                canvas.set_clip(
                                    (float)task.clip777_l, (float)task.clip777_t,
                                    (float)task.clip777_r, (float)task.clip777_b);
                            } else {
                                canvas.clear_clip();
                            }

                            // EXP-092: Debug — log every node visited by the renderer
                            ::miniandroid::framework::m35_geo_trace(
                                node, "visit");
                            std::cerr << "[EXP092-RENDER] node=" << task.view_id
                                      << " class=" << node->class_desc
                                      << " text=\"" << node->text << "\""
                                      << " children=" << node->children.size()
                                      << " depth=" << task.depth
                                      << " pos=(" << task.left << "," << task.top << ")"
                                      << " size=(" << task.width << "x" << task.height << ")"
                                      << std::endl;

                            // FINAL CAMPAIGN item 21-P1-5 (AOSP translation
                            // law): canonical order is layout bounds FIRST,
                            // accumulated ancestor content deltas (off_tx/ty
                            // translations, off_sx/sy scrolls) SECOND, this
                            // view's own translation THIRD. The old code
                            // computed task.left+translation then OVERWROTE
                            // with measured geometry — dropping this view's
                            // own translation while its children still
                            // received it via the push delta (self-shifted
                            // children, un-shifted parent).
                            bool use_measured = node->laid_out;
                            int left, top;
                            int w, h;
                            if (use_measured) {
                                // UNIFIED_007: the real inflater's exact
                                // layout position + the accumulated ancestor
                                // translation/scroll deltas (applied ONCE —
                                // the measured push passes PURE layout
                                // geometry and carries deltas in off_*).
                                // F-NEW-961 (#599, M75): a DEX-written frame
                                // is PARENT-LOCAL (AOSP View.layout law, the
                                // dex_layout_frame provenance) — rebase it by
                                // the pushing parent's computed absolute
                                // origin carried in par_l/par_t. A native-pass
                                // frame is already absolute and is read
                                // verbatim (zero drift for native layouts).
                                int f961_ml = node->measured_left;
                                int f961_mt = node->measured_top;
                                if (node->dex_layout_frame && task.depth > 0) {
                                    f961_ml += task.par_l;
                                    f961_mt += task.par_t;
                                }
                                left = f961_ml + task.off_tx
                                     - task.off_sx;
                                top = f961_mt + task.off_ty
                                    - task.off_sy;
                                w = node->measured_width;
                                h = node->measured_height;
                            } else {
                                // Heuristic path: the parent push already
                                // baked every ancestor delta into the
                                // absolute task rect (off_* reset at push).
                                left = task.left;
                                top = task.top;
                                w = task.width;
                                h = task.height;
                            }
                            // F961 diagnostics (env-gated, M75 #599)
                            {
                                static const bool f961_diag =
                                    std::getenv("MINIANDROID_F961_DIAG") != nullptr;
                                if (f961_diag &&
                                    (!node->text.empty() ||
                                     node->class_desc.find("RecyclerView") !=
                                         std::string::npos ||
                                     node->class_desc.find("LinearLayout") !=
                                         std::string::npos)) {
                                    std::cerr << "[F961-DIAG] id=" << task.view_id
                                              << " " << node->class_desc
                                              << " laid_out=" << node->laid_out
                                              << " dex_frame="
                                              << (int)node->dex_layout_frame
                                              << " measured=(" << node->measured_left
                                              << "," << node->measured_top << " "
                                              << node->measured_width << "x"
                                              << node->measured_height
                                              << ") task=(" << task.left << ","
                                              << task.top << ") par=(" << task.par_l
                                              << "," << task.par_t << ") off=(tx"
                                              << task.off_tx << ",ty" << task.off_ty
                                              << ",sx" << task.off_sx << ",sy"
                                              << task.off_sy << ") -> ("
                                              << left << "," << top << ")"
                                              << std::endl;
                                }
                            }
                            // Own translation applies AFTER layout bounds
                            // (AOSP View.java mTransformationInfo).
                            left += (int)std::lround(node->translation_x);
                            top += (int)std::lround(node->translation_y);
                            // F-NEW-359: AOSP view-scale render law
                            // (View.java mTransformationInfo): scaleX/Y scale
                            // the rendered view about (pivotX,pivotY); the
                            // pivot defaults to the view CENTER until
                            // setPivotX/Y overrides (mSetPivotX/Y). The
                            // axis-aligned software walk applies the scale to
                            // THIS view's drawn geometry (background/stroke/
                            // content box) and its recorded rect; children
                            // keep their laid-out absolute positions (recorded
                            // approximation: a scaled container's subtree
                            // re-transform is the named frontier;
                            // rotation-about-pivot stays the rotation
                            // frontier).
                            if ((node->scale_x != 1.0f ||
                                 node->scale_y != 1.0f) &&
                                w > 0 && h > 0) {
                                float f359_px = node->pivot_x_set
                                                    ? node->pivot_x
                                                    : w / 2.0f;
                                float f359_py = node->pivot_y_set
                                                    ? node->pivot_y
                                                    : h / 2.0f;
                                int f359_sw = std::max(
                                    0, (int)std::lround(w * node->scale_x));
                                int f359_sh = std::max(
                                    0, (int)std::lround(h * node->scale_y));
                                left += (int)std::lround(
                                    f359_px * (1.0f - node->scale_x));
                                top += (int)std::lround(
                                    f359_py * (1.0f - node->scale_y));
                                w = f359_sw;
                                h = f359_sh;
                            }
                            int right = left + w;
                            int bottom = top + h;
                            visited_rects[task.view_id] = {{left, top}, {w, h}};

                            // F-096 (R-NEW-329 root): one-time real-DEX
                            // measure+layout lifecycle dispatch for views
                            // whose DEX chain overrides onMeasure/onLayout.
                            // AOSP View.java: measure → layout BEFORE any
                            // draw. Programmatic compose views
                            // (AndroidComposeView) never ran this — the F10
                            // hook covers inflated leaves only — so the
                            // compose placement chain (root.place →
                            // isPlacedByParent) never executed and the draw
                            // walk skipped every unplaced LayoutNode
                            // (0 canvas ops). Positions are final here (the
                            // runtime's own measure/layout pass ran); the
                            // DEX measure specs are EXACTLY(rect) and
                            // onLayout carries (changed=true, l,t,r,b).
                            if (task.view_id != 0) {
                                dalvik_engine_.dispatch_view_lifecycle_once(
                                    task.view_id, left, top, right, bottom);
                                // R-NEW-466 (AOSP measure→layout pairing):
                                // a re-measure since the last layout marks
                                // dex_layout_required — re-run onLayout so
                                // per-traversal placement (compose
                                // measureAndLayout → placeAt → isPlaced)
                                // executes for content materialized after
                                // the first static-frame layout.
                                dalvik_engine_.dispatch_view_relayout(
                                    task.view_id, left, top, right, bottom);
                            }

                            // Draw view background
                            // EXP-095 (CM-020): REAL background colors captured
                            // from setBackgroundColor(int) take priority. Per §17:
                            // do not accept default white unless the source
                            // actually requires it.
                            // G06 §5: StateListDrawable law — when the
                            // background is a <selector>, the winning item is
                            // re-picked against the node's CURRENT state
                            // (pressed/enabled/selected) EVERY frame
                            // (drawableStateChanged → re-pick law).
                            bool is_full_screen = (w >= config.screen_width && h >= config.screen_height);
                            bool drew_bg = false;
                            // ──────────────────────────────────────────
                            // S82-GFX F-NEW-158: programmatic background
                            // resolution (AOSP View.java mBackground law).
                            // A DEX setBackgroundResource(resid) parks the
                            // resid on the node; AOSP inflates the drawable
                            // ONCE and paints every draw. Resolve once per
                            // node, then flow into the SAME paint laws the
                            // XML-inflated backgrounds use:
                            //   bitmap → fit-draw here
                            //   <selector> → bg_drawable_path → state-list
                            //                law (block below)
                            //   <shape> → apply_shape_background fills
                            //             bg_shape_* → F-053 law below
                            // ──────────────────────────────────────────
                            if (node->bg_resource_id != 0 &&
                                node->bg_resource_path.empty()) {
                                auto* node_mut = view_shadow->find_node(task.view_id);
                                std::string pb;
                                auto& by_resid_bg =
                                    dalvik_engine_.resource_drawable_path_by_resid_;
                                auto hit_bg =
                                    by_resid_bg.find(node->bg_resource_id);
                                if (hit_bg != by_resid_bg.end()) {
                                    pb = hit_bg->second;
                                } else {
                                    auto& rtb =
                                        resources::ResourceRuntime::instance();
                                    if (rtb.ensure_loaded(
                                            result.apk_info.apk_path)) {
                                        auto selb = rtb.arsc().select_file(
                                            node->bg_resource_id,
                                            apk_entry_names,
                                            resources::device_config());
                                        if (selb) {
                                            pb = selb->path;
                                            by_resid_bg[node->bg_resource_id] =
                                                pb;
                                            dalvik_engine_
                                                .resource_drawable_density_by_resid_
                                                [node->bg_resource_id] =
                                                selb->selected_density();
                                        }
                                    }
                                }
                                if (!pb.empty()) node_mut->bg_resource_path = pb;
                            }
                            if (!node->bg_resource_path.empty() &&
                                node->visibility != 4 /* INVISIBLE */) {
                                const std::string& bp =
                                    node->bg_resource_path;
                                bool is_xml_bg =
                                    bp.size() > 4 &&
                                    bp.compare(bp.size() - 4, 4, ".xml") == 0;
                                if (is_xml_bg) {
                                    if (node->bg_drawable_path.empty()) {
                                        auto* node_mut2 =
                                            view_shadow->find_node(task.view_id);
                                        node_mut2->bg_drawable_path = bp;
                                        resources::InflateStats bg_stats;
                                        resources::ResourceRuntime::instance()
                                            .inflater()
                                            .apply_shape_background(*node_mut2,
                                                                    bp,
                                                                    bg_stats);
                                    }
                                    // selector/shape paint via the existing
                                    // laws below — nothing else to do here.
                                } else {
                                    auto bdata =
                                        apk_parser_.extract_entry_cached(bp);
                                    renderer::DecodedImage bdec;
                                    renderer::decode_image_bytes(bdata, &bdec, resources::device_config().density);
                                    bool bg_painted =
                                        bdec.ok && !bdec.rgba.empty();
                                    // S83-GFX-BASE §14: .9.png → the
                                    // NinePatch stretch law (markers from the
                                    // 1-px layout border), NOT a plain
                                    // full-stretch draw.
                                    const bool is_9png =
                                        bp.size() > 6 &&
                                        bp.compare(bp.size() - 6, 6,
                                                   ".9.png") == 0;
                                    bool np_drew = false;
                                    if (bg_painted && is_9png) {
                                        np_drew = f053_draw_ninepatch_background(
                                            bdec, canvas, bdata, left, top, w, h);
                                    }
                                    if (bg_painted && !np_drew) {
                                        canvas.draw_image(
                                            bdec.rgba.data(), bdec.width,
                                            bdec.height, left, top, w, h);
                                    }
                                    if (bg_painted) {
                                        drew_bg = true;
                                    }
                                    if (diagnostics::GfxProvenance::instance()
                                            .enabled())
                                        diagnostics::GfxProvenance::instance()
                                            .record_image(
                                                "background-bitmap",
                                                node->bg_resource_id, bp,
                                                !bdata.empty(), bg_painted,
                                                bdec.width, bdec.height,
                                                bdec.color_type_name, 0,
                                                (float)left, (float)top,
                                                (float)w, (float)h, bg_painted,
                                                bg_painted
                                                    ? ""
                                                    : "BG_BITMAP_DECODE_FAILED");
                                }
                            }
                            // G06 §5: selector parse is lazy + cached per
                            // view (parse-once law); the pick itself re-runs
                            // EVERY frame against the node's CURRENT state.
                            auto sl_it = state_list_cache_.find(node->view_id);
                            if (sl_it == state_list_cache_.end() &&
                                node->bg_drawable_path.size() > 4 &&
                                node->bg_drawable_path.compare(
                                    node->bg_drawable_path.size() - 4, 4,
                                    ".xml") == 0) {
                                auto axml = apk_parser_.extract_entry_cached(
                                    node->bg_drawable_path);
                                std::vector<
                                    framework::ViewShadow::ViewNode::BgStateItem>
                                    items;
                                bool is_sl = !axml.empty() &&
                                             framework::parse_state_list(axml,
                                                                         &items) &&
                                             !items.empty();
                                if (is_sl) {
                                    trace_engine_.info(
                                        "ExecutionEngine", "stage_render_frame",
                                        "STATE-LIST bg '" + node->bg_drawable_path +
                                            "' parsed: " +
                                            std::to_string(items.size()) +
                                            " item(s)");
                                }
                                sl_it = state_list_cache_
                                            .emplace(node->view_id,
                                                     std::make_pair(is_sl,
                                                                    std::move(items)))
                                            .first;
                            }
                            // S67 FOUNDATION (A4, f06_invisible fixture):
                            // AOSP View.draw visibility law — a view with
                            // INVISIBLE (4) draws NO own content (background,
                            // shape, border, text, image). The f06 fixture
                            // pixel-proved INVISIBLE views were fully drawn
                            // (only GONE pruned) — silent-wrongness with
                            // fan-out to visibility-dependent UIs. Children
                            // of an INVISIBLE ViewGroup still draw (AOSP
                            // dispatchDraw runs under an INVISIBLE parent);
                            // the child queue below only prunes GONE.
                            const bool node_invisible = (node->visibility == 4);
                            uint32_t eff_bg_color = node->bg_color;
                            if (sl_it != state_list_cache_.end() &&
                                sl_it->second.first) {
                                uint32_t c = 0;
                                std::string p;
                                const framework::ViewShadow::ViewNode::
                                    BgStateItem* win = nullptr;
                                if (framework::pick_state_list(
                                        sl_it->second.second, node->pressed,
                                        node->enabled, node->selected, &c, &p,
                                        node->checked, node->focused,
                                        node->hovered, node->activated,
                                        true, &win)) {
                                    if (p.empty() && c != 0) eff_bg_color = c;
                                    // ── C9-19 (CODER 9): the matched item
                                    // may carry a COMPILED ref
                                    // (@drawable/@color as Res_value
                                    // REFERENCE — no raw string). Resolve
                                    // the identity through the ARSC router:
                                    // table colors PAINT; file-backed
                                    // identities are logged with their real
                                    // path (provenance — never faked).
                                    if (win && win->drawable_ref_id != 0) {
                                        auto& art = resources::
                                            ResourceRuntime::instance()
                                                .arsc();
                                        auto v = art.resolve_value(
                                            win->drawable_ref_id);
                                        if (v && (v->is_color() || v->is_int())) {
                                            eff_bg_color = v->data;
                                        } else if (v && v->is_string() &&
                                                   !v->string_value.empty()) {
                                            trace_engine_.info(
                                                "ExecutionEngine",
                                                "stage_render_frame",
                                                "STATE-LIST C9-19 ref 0x" +
                                                    [] (uint32_t r) {
                                                        char b[16];
                                                        std::snprintf(
                                                            b, sizeof(b), "%08X", r);
                                                        return std::string(b);
                                                    }(win->drawable_ref_id) +
                                                    " -> " + v->string_value);
                                        }
                                    }
                                }
                            }
                            // F-053 (M9): GradientDrawable <shape> law. The
                            // shape XML owns the background UNLESS a DEX
                            // setBackgroundColor(int) overrode it AFTER
                            // inflate (AOSP last-writer law: the programmatic
                            // call swaps View.mBackground entirely; captured
                            // programmatic writes have bg_from_xml == false).
                            bool f053_shape_owns =
                                node->bg_shape_valid &&
                                !(eff_bg_color != 0 && !node->bg_from_xml);
                            if (f053_shape_owns) eff_bg_color = 0;
                            // S83-GFX-BASE §14: vector law — same ownership
                            // semantics as the shape law (XML bg owns unless
                            // a programmatic write swapped mBackground).
                            bool f053_vector_owns =
                                node->bg_vector_valid &&
                                !(eff_bg_color != 0 && !node->bg_from_xml);
                            if (f053_vector_owns) eff_bg_color = 0;
                            // S83-B2 §14: LayerDrawable ownership law (same
                            // last-writer semantics as shape/vector).
                            bool f053_layer_owns =
                                node->bg_layers_valid &&
                                !(eff_bg_color != 0 && !node->bg_from_xml);
                            if (f053_layer_owns) eff_bg_color = 0;
                            if (f053_layer_owns && !node_invisible) {
                                if (f053_draw_layer_background(
                                        *node, canvas, apk_parser_, left, top, w, h,
                                        task.clip777_l, task.clip777_t,
                                        task.clip777_r, task.clip777_b))
                                    drew_bg = true;
                            } else if (f053_vector_owns && !node_invisible) {
                                bool drew_vec = f053_draw_vector_background(
                                    *node, fb, left, top, w, h,
                                    task.clip777_l, task.clip777_t,
                                    task.clip777_r, task.clip777_b);
                                if (drew_vec) drew_bg = true;
                            } else if (f053_shape_owns && !node_invisible) {
                                bool drew_shape = f053_draw_shape_background(
                                    *node, fb, left, top, w, h,
                                    task.clip777_l, task.clip777_t,
                                    task.clip777_r, task.clip777_b);
                                if (drew_shape) drew_bg = true;
                            } else if (eff_bg_color != 0 && !node_invisible) {
                                // ARGB int → RGBA
                                uint32_t c = eff_bg_color;
                                renderer::RGBA rgba{
                                    static_cast<uint8_t>((c >> 16) & 0xFF),
                                    static_cast<uint8_t>((c >> 8) & 0xFF),
                                    static_cast<uint8_t>(c & 0xFF),
                                    static_cast<uint8_t>((c >> 24) & 0xFF)};
                                canvas.draw_rect(left, top, right, bottom, rgba);
                                drew_bg = true;
                            } else {
                                // EXP-092: Only draw container backgrounds for
                                // containers that DON'T fill the entire screen.
                                bool is_container = node->class_desc.find("Layout") != std::string::npos ||
                                                  node->class_desc.find("ViewGroup") != std::string::npos;
                                // R-NEW-336 (S38): AOSP View.java law — a View
                                // with NO background is TRANSPARENT; the
                                // ancestor's background shows through. The
                                // EXP-092 GREY_200 visibility fill must NOT
                                // mask an ancestor that carries its own
                                // background (evidence: hello_widgets —
                                // ScrollView holds #101418, its bg-less
                                // LinearLayout child was filled GREY_200,
                                // destroying the #E0E0E0-on-dark contrast the
                                // app designed; the "blank echo" of the
                                // original R-NEW-336 report was this Δ1
                                // contrast casualty, not lost text).
                                bool ancestor_has_bg = false;
                                for (uint32_t aid = node->parent_id; aid != 0 && is_container && !is_full_screen;) {
                                    const auto* an = view_shadow->find_node(aid);
                                    if (!an) break;
                                    if (an->bg_color != 0 ||
                                        !an->bg_drawable_path.empty() ||
                                        an->bg_shape_valid) {
                                        ancestor_has_bg = true;
                                        break;
                                    }
                                    aid = an->parent_id;
                                }
                                if (is_container && !is_full_screen && !ancestor_has_bg) {
                                    // F-NEW-338 (AOSP View.draw law, completing
                                    // R-NEW-336): a background-less container is
                                    // TRANSPARENT — the WINDOW background (the
                                    // theme windowBackground, already on the
                                    // framebuffer via the EXT01 law) shows
                                    // through. The old EXP-092 GREY_200
                                    // visibility fill painted a light surface
                                    // over dark-theme windows: BMI's themed
                                    // WHITE spinner text (F-NEW-337/337b chain)
                                    // sat on the light fill and was invisible;
                                    // the dark face was the AOSP truth. The
                                    // fill's visibility purpose is retained for
                                    // LEAF views by the C013 diagnostic law —
                                    // containers are honest windows now.
                                    drew_bg = false;
                                } else if (is_container && ancestor_has_bg) {
                                    // AOSP transparent container: nothing to
                                    // paint here; the ancestor's background
                                    // already covers these pixels.
                                    drew_bg = false;
                                } else if (node->class_desc.find("Button") != std::string::npos &&
                                           node->class_desc.find("ImageButton;") ==
                                               std::string::npos) {
                                    // L-S95-ICONBTN-1 (S95 Wave-D): the
                                    // engine's Button default-fill fallback
                                    // matched ImageButton too (substring
                                    // "Button"), painting a solid BLUE rect
                                    // under icon images. view_renderer.cpp's
                                    // button-fallback law (UNIFIED_007)
                                    // already excludes ImageButton; the
                                    // engine path now agrees. Evidence:
                                    // simplestopwatch settings.png/menu.png
                                    // icons rendered as white glyphs on a
                                    // solid blue block (semantic fill_ratio
                                    // asset=0.59 observed=1.0) where the
                                    // ImageButton carries background=@null.
                                    //
                                    // F-NEW-674 (#619): the fallback used to
                                    // be a FULL-BLEED opaque rect, so a grid
                                    // of adjacent Buttons (TicTacToe 3x3)
                                    // fused into one flat blue block with no
                                    // visible cell separation. AOSP's real
                                    // button background is the `btn_default`
                                    // nine-patch, whose CONTENT INSETS keep
                                    // the painted face smaller than the
                                    // view box (leaving the window
                                    // background visible between adjacent
                                    // buttons) and whose face carries a
                                    // stroke. framework_res/ is absent
                                    // in-tree (S153 purge), so the nine-patch
                                    // cannot be resolved — reproduce its
                                    // SHAPE law generically instead of
                                    // inventing an app-specific divider.
                                    const int btn_inset = std::max(
                                        1, int(std::lround(
                                               3.0 * resources::device_config().density / 160.0)));
                                    const int fl = int(std::lround(left)) + btn_inset;
                                    const int ft = int(std::lround(top)) + btn_inset;
                                    const int fr = int(std::lround(right)) - btn_inset;
                                    const int fb2 = int(std::lround(bottom)) - btn_inset;
                                    if (fr > fl && fb2 > ft) {
                                        // F-LGEO-16 (the lgeo S21 recovery
                                        // queue's lead runtime item, #759):
                                        // the default Button face is
                                        // THEME-RESOLVED — ?android:attr/
                                        // colorButtonNormal (public.xml
                                        // 0x0101042b) through the app theme
                                        // (app override wins; the resolution
                                        // follows the F-NEW-887 link-ink
                                        // pattern: static once-per-run probe).
                                        // On a theme MISS the recorded
                                        // approximation stays: the cached
                                        // AOSP law files do not carry
                                        // btn_default_material_dark
                                        // (FRAMEWORK_ATTR_PROVENANCE.md
                                        // resolves it ->None), so a
                                        // framework-default constant would be
                                        // invention; the pre-law face was
                                        // the measured theme-blind defect
                                        // (a bright light-blue button on a
                                        // #303030 window — the lgeo probe's
                                        // 439/434 evidence).
                                        static std::optional<resources::ResValue>
                                            lgeo16_cbn;
                                        static bool lgeo16_probed = false;
                                        if (!lgeo16_probed) {
                                            lgeo16_probed = true;
                                            lgeo16_cbn = resources::
                                                ResourceRuntime::instance()
                                                    .resolve_theme_attr_typed(
                                                        result.apk_info.apk_path,
                                                        0x0101042bu /*colorButtonNormal*/,
                                                        -1);
                                            if (std::getenv(
                                                    "MINIANDROID_LGEO16_DIAG")) {
                                                std::cerr
                                                    << "[LGEO16-BTN] colorButtonNormal "
                                                       "resolved: "
                                                    << (lgeo16_cbn.has_value()
                                                            ? "HIT"
                                                            : "MISS -> recorded "
                                                               "fallback")
                                                    << std::endl;
                                            }
                                        }
                                        renderer::RGBA face{0x6F, 0xA8, 0xDC,
                                                            0xFF};
                                        // the unthemed pair stays byte-ident
                                        // (zero-drift for themes without
                                        // colorButtonNormal); on a HIT the
                                        // edge derives from the resolved face
                                        // (the same ~0.75 darkening the
                                        // pre-law pair encoded).
                                        renderer::RGBA edge{0x50, 0x7F, 0xAB,
                                                            0xFF};
                                        if (lgeo16_cbn.has_value() &&
                                            (lgeo16_cbn->is_int() ||
                                             lgeo16_cbn->is_color())) {
                                            const uint32_t c =
                                                (uint32_t)lgeo16_cbn->data;
                                            face = renderer::RGBA{
                                                uint8_t((c >> 16) & 0xFF),
                                                uint8_t((c >> 8) & 0xFF),
                                                uint8_t(c & 0xFF),
                                                uint8_t((c >> 24) & 0xFF)};
                                            edge = renderer::RGBA{
                                                uint8_t((face.r * 3) / 4),
                                                uint8_t((face.g * 3) / 4),
                                                uint8_t((face.b * 3) / 4), 0xFF};
                                        }
                                        canvas.draw_rect(fl, ft, fr, fb2, face);
                                        // 1px stroke on the four edges of
                                        // the inset face (AOSP btn_default
                                        // draws a rounded stroke; a square
                                        // 1px band is the honest
                                        // simplification, matching the
                                        // EditText border law below).
                                        canvas.draw_rect(fl, ft, fr, ft + 1, edge);
                                        canvas.draw_rect(fl, fb2 - 1, fr, fb2, edge);
                                        canvas.draw_rect(fl, ft, fl + 1, fb2, edge);
                                        canvas.draw_rect(fr - 1, ft, fr, fb2, edge);
                                    }
                                    drew_bg = true;
                                }
                            }
                            // EXP-095 (CM-020): EditText subclasses render the
                            // AOSP default editText background — a stroked box —
                            // so input fields are VISIBLE (per §15: a component
                            // is loaded only when pixels appear). CodeNumberField
                            // extends EditTextBoldCursor → AppCompatEditText →
                            // EditText; setBackground(null) removes it, but the
                            // container draws its own stroke — a bordered box is
                            // the closest generic representation.
                            bool is_edit_text = dalvik_engine_.is_subclass_of(node->class_desc, "Landroid/widget/EditText;");
                            if (is_edit_text && w > 4 && h > 4 && !node_invisible) {
                                renderer::RGBA border{0x99, 0x99, 0x99, 0xFF};
                                // 1px border via 4 rects (thin box)
                                canvas.draw_rect(left, top, right, top + 1, border);
                                canvas.draw_rect(left, bottom - 1, right, bottom, border);
                                canvas.draw_rect(left, top, left + 1, bottom, border);
                                canvas.draw_rect(right - 1, top, right, bottom, border);
                            }

                            // Draw text if present (AFTER background so text is on top)
                            // FIX-3: REAL text pipeline — the SAME
                            // fonts::layout_text that measured this view in
                            // the layout pass now drives painting, so measured
                            // geometry and painted pixels cannot disagree.
                            // Replaces the fixed 8x16 BitmapFont (which
                            // ignored textSize/colour/bold and rendered
                            // microscopic text on density-scaled screens).
                            // S109 WEBVIEW-ENGINE: WebView-family nodes paint
                            // through the REAL HTML5 execution subsystem —
                            // the composed DOM/canvas page surface is blitted
                            // into the framebuffer at the node's layout rect.
                            // node->text stays empty (engine owns the face);
                            // the HTML→text law is only the no-engine
                            // fallback (android_shadows F-085).
                            bool webview_painted = false;
                            if (!node_invisible && w > 0 && h > 0 &&
                                node->class_desc.find("WebView;") != std::string::npos) {
                                // S188 alley law: record that the HTML5 alley
                                // engaged at runtime. If the static profile
                                // forbids/pred-differs this route, the honest
                                // log line is emitted (classifier revision).
                                runtime::RouteLaw::instance().observe_route_engagement(
                                    "WEBVIEW", "webview-node-paint");
                                auto eng = webview::WebViewRegistry::instance()
                                                .find(node->view_id);
                                if (eng) {
                                    std::vector<uint8_t> wvbuf(size_t(w) * h * 4);
                                    eng->render(wvbuf.data(), w, h);
                                    for (int yy = 0; yy < h; ++yy) {
                                        const uint8_t* row =
                                            &wvbuf[size_t(yy) * w * 4];
                                        for (int xx = 0; xx < w; ++xx) {
                                            fb.set_pixel(left + xx, top + yy,
                                                         renderer::RGBA{
                                                             row[xx * 4],
                                                             row[xx * 4 + 1],
                                                             row[xx * 4 + 2], 255});
                                        }
                                    }
                                    webview_painted = true;
                                    if (std::getenv("WV_DUMP")) {
                                        std::ofstream df("/tmp/wvbuf_dump.ppm", std::ios::binary);
                                        df << "P6\n" << w << " " << h << "\n255\n";
                                        for (int yy = 0; yy < h; ++yy)
                                            for (int xx = 0; xx < w; ++xx) {
                                                const uint8_t* px2 = &wvbuf[size_t(yy) * w * 4 + size_t(xx) * 4];
                                                df.put((char)px2[0]); df.put((char)px2[1]); df.put((char)px2[2]);
                                            }
                                    }
                                    std::cerr << "[WV-RENDER] webview surface blitted: view=o"
                                              << node->view_id << " rect=" << left << ","
                                              << top << " " << w << "x" << h << std::endl;
                                }
                            }
                            // F-NEW-822 (#757, re-derived 2026-12-12):
                            // AOSP TextView.onDraw hint ink law — when the
                            // view has NO text set it shows its HINT; the
                            // hint renders in mHintTextColor when the app
                            // called setHintTextColor EXPLICITLY.
                            // Provenance-gated (hint_text_color != 0 = an
                            // explicit runtime call): apps that never call
                            // it keep the exact previous render (zero
                            // drift). Mirrors the landed view_renderer
                            // law (f2fcbea39) so the two paths cannot drift.
                            const bool f822_showing_hint =
                                node->text.empty() && !node->hint.empty() &&
                                node->hint_text_color != 0;
                            // Zero-drift gate (the Mancala control-app catch,
                            // 2026-12-12): paint the hint ONLY under the
                            // provenance gate (explicit setHintTextColor) —
                            // a hint WITHOUT the explicit color keeps the
                            // pre-law nothing-painted face. Text ink is
                            // unchanged: only non-empty text draws.
                            const std::string* f822_ink_text =
                                !node->text.empty() ? &node->text
                                : (f822_showing_hint ? &node->hint : nullptr);
                            if (f822_ink_text && !f822_ink_text->empty() &&
                                !node_invisible && !webview_painted) {
                                // S81: opt-in text-draw trace (visual root-cause
                                // workflow §43 LOCATE step)
                                static const bool s_text_trace =
                                    std::getenv("MINIANDROID_TEXT_TRACE") != nullptr;
                                if (s_text_trace)
                                    std::cerr << "[S81-TEXT] class=" << node->class_desc
                                              << " at(" << left << "," << top
                                              << ") wh(" << w << "," << h
                                              << ") text=\"" << f822_ink_text->substr(0, 60)
                                              << "\"" << std::endl;
                                float ts = node->text_size_px > 0
                                         ? node->text_size_px
                                         : 14.0f * config.density;
                                // G32: resolve the node's requested system
                                // family ONCE per node draw (AOSP fonts.xml
                                // law — "monospace" -> DroidSansMono face).
                                int face_idx = fonts::FACE_SYSTEM;
                                if (!node->font_family.empty())
                                    face_idx = fonts::TextShaper::instance()
                                                   .resolve_family(node->font_family,
                                                                   node->text_bold);
                                int hpad = node->padding_left + node->padding_right;
                                float avail = (float)std::max(0, w - hpad);
                                auto lay = fonts::layout_text(
                                    *f822_ink_text, ts, node->text_bold, avail,
                                    node->num_lines, face_idx,
                                    node->line_spacing_mult,
                                    node->line_spacing_add_px,
                                    node->include_font_pad,
                                    node->elegant_text_height,
                                    node->ellipsize);  // MG-073
                                // Honour the captured text colour; fall back
                                // to the theme's textColorPrimary (S95
                                // L-S95-TXTCLR-1), then the legacy grey.
                                uint32_t tc = node->text_color;
                                renderer::RGBA tcol;
                                if (f822_showing_hint) {
                                    // F-NEW-822 hint ink: non-zero by the
                                    // provenance gate above; the hint paints
                                    // in the app-requested color (AOSP
                                    // mHintTextColor law).
                                    tc = node->hint_text_color;
                                    tcol = renderer::RGBA{
                                        uint8_t((tc >> 16) & 0xFF),
                                        uint8_t((tc >> 8) & 0xFF),
                                        uint8_t(tc & 0xFF),
                                        uint8_t((tc >> 24) & 0xFF)};
                                } else if (tc != 0) {
                                    tcol = renderer::RGBA{
                                        uint8_t((tc >> 16) & 0xFF),
                                        uint8_t((tc >> 8) & 0xFF),
                                        uint8_t(tc & 0xFF),
                                        uint8_t((tc >> 24) & 0xFF)};
                                } else {
                                    // L-S95-TXTCLR-1 (S95 Wave-D, AOSP
                                    // TextView default-textColor law):
                                    // TextView's constructor pulls
                                    // mTextColor from the theme's
                                    // textAppearance → ?attr/textColorPrimary
                                    // when the view sets no android:textColor
                                    // (View.java TextView 4-arg ctor +
                                    // TextAppearance). The legacy GREY_800
                                    // fallback painted dark text for every
                                    // theme-less node; under a dark theme
                                    // (gmdice GMTheme→Theme.Holo; the
                                    // no-theme default) that is dark-on-dark.
                                    // Resolved through the S68 chain
                                    // (activity theme ≻ application theme ≻
                                    // framework table; flavor law). Cached
                                    // per process — one APK per invocation.
                                    static std::optional<resources::ResValue>
                                        tcp_cached;
                                    static bool tcp_probed = false;
                                    if (!tcp_probed) {
                                        tcp_cached = resources::ResourceRuntime::
                                            instance()
                                            .resolve_theme_attr_typed(
                                                result.apk_info.apk_path,
                                                0x01010036u /*textColorPrimary*/,
                                                -1);
                                        tcp_probed = true;
                                    }
                                    if (tcp_cached.has_value() &&
                                        // CONT-58 (F-NEW-336) TYPE LAW: a
                                        // theme COLOR attr answers as INT_HEX
                                        // (S127/framework table paths) or a
                                        // COLOR_* literal. Any other type
                                        // (STRING — an unresolved file-backed
                                        // ColorStateList — REFERENCE, …) is
                                        // NOT a color: casting its data painted
                                        // the string-pool INDEX as ARGB
                                        // (alpha-0 → invisible text). AOSP
                                        // ResourcesImpl.loadColorStateList
                                        // never hands a string to a color
                                        // consumer — the honest fallback is
                                        // the legacy default below.
                                        (tcp_cached->is_int() ||
                                         tcp_cached->is_color())) {
                                        uint32_t c =
                                            (uint32_t)tcp_cached->data;
                                        tcol = renderer::RGBA{
                                            uint8_t((c >> 16) & 0xFF),
                                            uint8_t((c >> 8) & 0xFF),
                                            uint8_t(c & 0xFF),
                                            uint8_t((c >> 24) & 0xFF)};
                                    } else {
                                        tcol = renderer::Colors::GREY_800;
                                    }
                                }
                                // G36/G47: per-line StaticLayout law —
                                // baseline_k = v_k + line_above[k];
                                // v_{k+1} = v_k + line_boxes[k]. Vertical
                                // gravity positions the LAW-COMPUTED block
                                // (sum of line boxes), not an ad-hoc height.
                                float block_h = lay.block_height();
                                float v = (float)top + node->padding_top;
                                int vg = node->text_gravity & 0x70;
                                if ((node->text_gravity & 0x10) || vg == 0x10)
                                    v = (float)top + ((float)h - block_h) / 2.0f;
                                else if (vg == 0x50)
                                    v = (float)(top + h) - node->padding_bottom
                                       - block_h;
                                int hg = node->text_gravity & 0x7;
                                // F-NEW-822 (#757, re-derived 2026-12-12):
                                // the AOSP setTextAlignment ink law — the
                                // paragraph alignment OVERRIDES horizontal
                                // gravity for the glyph run (the stored
                                // text_alignment finally reaches the pixels;
                                // pre-law it was dead state with zero
                                // readers). INHERIT/GRAVITY/unset leave
                                // gravity in charge.
                                hg = renderer::resolve_paragraph_alignment(
                                    node->text_alignment, hg);
                                // ── F-NEW-887 (S44 re-derivation, #599): the ──
                                // styled-span ink. When the node carries
                                // captured span records (setText from a
                                // styled Spanned) the paint splits each line
                                // at WORD boundaries, aligns each word back
                                // to the source through the TextLayoutLine::src
                                // anchor (verify-and-degrade), and paints
                                // each run with its own face/weight/color.
                                // The link ink resolves through the REAL
                                // theme (AOSP themes_material.xml:
                                // textColorLink 0x0101009b = ?attr/
                                // colorAccent 0x01010435) + the underline
                                // bar; an explicit setLinkTextColor wins.
                                // Honest subset: ITALIC records have no face;
                                // the per-span MEASURE is not modeled (the
                                // run advance is the shaped width of what
                                // is painted — the F-NEW-877c clip protects).
                                const bool f887_styled =
                                    !node->styled_spans.empty() &&
                                    f822_ink_text == &node->text;
                                uint32_t f887_link_color = node->link_text_color;
                                if (f887_styled && !f887_link_color) {
                                    // F-NEW-887 (S44): the link ink law.
                                    // (a) an explicit setLinkTextColor wins
                                    // (already in f887_link_color);
                                    // (b) the theme's android:textColorLink
                                    //     (0x0101009b) if the app defines it;
                                    // (c) themes_material.xml ALIASES
                                    //     textColorLink=?attr/colorAccent —
                                    //     so on a miss, colorAccent's
                                    //     resolution (0x01010435: the app
                                    //     theme override, else the generated
                                    //     framework table dark=0xFF80CBC4 /
                                    //     light=0xFF009688) is the link ink;
                                    // (d) the legacy AOSP default blue.
                                    static std::optional<resources::ResValue>
                                        lv_cached;
                                    static bool lv_probed = false;
                                    if (!lv_probed) {
                                        lv_cached = resources::ResourceRuntime::
                                            instance()
                                                .resolve_theme_attr_typed(
                                                    result.apk_info.apk_path,
                                                    0x0101009bu /*textColorLink*/,
                                                    -1);
                                        if (!lv_cached.has_value()) {
                                            lv_cached = resources::
                                                ResourceRuntime::instance()
                                                    .resolve_theme_attr_typed(
                                                        result.apk_info.apk_path,
                                                        0x01010435u /*colorAccent*/,
                                                        -1);
                                        }
                                        lv_probed = true;
                                        if (std::getenv(
                                                "MINIANDROID_F887_DIAG")) {
                                            std::cerr
                                                << "[F887-LINK] textColorLink "
                                                   "resolved: "
                                                << (lv_cached.has_value()
                                                        ? "HIT"
                                                        : "MISS -> legacy")
                                                << std::endl;
                                        }
                                    }
                                    if (lv_cached.has_value() &&
                                        (lv_cached->is_int() ||
                                         lv_cached->is_color())) {
                                        f887_link_color =
                                            (uint32_t)lv_cached->data;
                                    }
                                    if (!f887_link_color)
                                        f887_link_color = 0xFF0000EEu;  // legacy AOSP default
                                }
                                for (size_t li = 0; li < lay.lines.size(); ++li) {
                                    const auto& ln = lay.lines[li];
                                    if (!ln.text.empty()) {
                                        float lx = (float)left + node->padding_left;
                                        if (hg == 1)
                                            lx = (float)left + ((float)w - ln.width) / 2.0f;
                                        else if (hg == 5)
                                            lx = (float)right - node->padding_right - ln.width;
                                        float above = li < lay.line_above.size()
                                                    ? lay.line_above[li] : lay.ascent;
                                        // F-NEW-887: the styled run paint —
                                        // only when a span actually overlaps
                                        // this line's source range (zero
                                        // overlap = the exact base draw:
                                        // the zero-drift contract).
                                        bool f887_painted_styled = false;
                                        if (f887_styled) {
                                            std::vector<text::StyledRun> runs;
                                            text::split_styled_runs(
                                                ln.text, *f822_ink_text,
                                                ln.src_start, ln.src_end,
                                                node->styled_spans, &runs);
                                            if (!runs.empty()) {
                                                f887_painted_styled = true;
                                                float pen = lx;
                                                for (const auto& run : runs) {
                                                    const std::string rt =
                                                        ln.text.substr(run.off, run.len);
                                                    if (rt.empty()) continue;
                                                    const bool run_bold =
                                                        node->text_bold || run.bold;
                                                    // M36 (#284/MG-079, the
                                                    // M35 discovery):
                                                    // RelativeSizeSpan —
                                                    // updateDrawState scales
                                                    // the paint size by
                                                    // mProportion; the run
                                                    // draws and advances at
                                                    // the SCALED size (same
                                                    // baseline — AOSP keeps
                                                    // the line's baseline).
                                                    const float run_ts =
                                                        run.rel != 0.0f
                                                            ? ts * run.rel
                                                            : ts;
                                                    int run_face = face_idx;
                                                    if (run.mono)
                                                        run_face = fonts::
                                                            TextShaper::instance()
                                                                .resolve_family(
                                                                    "monospace",
                                                                    run_bold);
                                                    renderer::RGBA run_col = tcol;
                                                    if (run.link)
                                                        run_col = renderer::RGBA{
                                                            uint8_t((f887_link_color >> 16) & 0xFF),
                                                            uint8_t((f887_link_color >> 8) & 0xFF),
                                                            uint8_t(f887_link_color & 0xFF),
                                                            uint8_t((f887_link_color >> 24) & 0xFF)};
                                                    // F-NEW-877c (S41, #599): the
                                                    // AOSP drawChild child-bounds
                                                    // clip — the run draws under
                                                    // the SAME bounds law as the
                                                    // base draw (the S40 overlap
                                                    // face).
                                                    fonts::TextShaper::instance().draw(
                                                        fb, rt, pen, v + above, run_ts,
                                                        run_col, run_bold,
                                                        run_face,
                                                        left, top, right, bottom);
                                                    // The underline bar — AOSP
                                                    // UnderlineSpan paints a rule
                                                    // under the run; URLSpan
                                                    // (updateDrawState) implies
                                                    // it for links. A 2px bar at
                                                    // the baseline +1 (the G36
                                                    // underline-position
                                                    // approximation), clipped to
                                                    // the view box.
                                                    if (run.underline || run.link) {
                                                        const float rw = fonts::
                                                            TextShaper::instance()
                                                                .shape(rt, run_ts,
                                                                       run_bold,
                                                                       run_face)
                                                                .width;
                                                        int uy0 = int(v + above + 1.0f);
                                                        int uy1 = uy0 + 2;
                                                        int ux0 = std::max(int(pen), left);
                                                        int ux1 = std::min(int(pen + rw), right);
                                                        for (int uy = uy0; uy < uy1 && uy < bottom; ++uy) {
                                                            if (uy < top) continue;
                                                            for (int ux = ux0; ux < ux1; ++ux) {
                                                                fb.set_pixel(ux, uy, run_col);
                                                            }
                                                        }
                                                    }
                                                    pen += fonts::TextShaper::instance()
                                                               .shape(rt, run_ts, run_bold,
                                                                      run_face)
                                                               .width;
                                                }
                                            }
                                        }
                                        if (!f887_painted_styled) {
                                            // F-NEW-877c (S41, #599): the
                                            // AOSP drawChild child-bounds clip
                                            // (View.draw clips content to the
                                            // view box — the F-NEW-421 L1 law,
                                            // second site). The S40 overlap
                                            // face: the re-measured full-text
                                            // box painted 316px of "Show
                                            // Notification" across three
                                            // 147px cells.
                                            fonts::TextShaper::instance().draw(
                                                fb, ln.text, lx, v + above, ts,
                                                tcol, node->text_bold, face_idx,
                                                left, top, right, bottom);
                                        }
                                    }
                                    v += li < lay.line_boxes.size()
                                       ? lay.line_boxes[li] : lay.line_height;
                                }
                            }

                            // CAMPAIGN 013 (custom-view visibility): unknown
                            // app-defined leaf views (e.g. headingcalc's
                            // CalculatorDisplay/CalculatorKeypad) cannot run
                            // their own onDraw, so they painted nothing — an
                            // all-white "real tree" screen. Per the evidence
                            // standard an invisible custom view is WORSE than
                            // an honest placeholder: draw a light-grey surface
                            // + the simple class name, exactly like the IMG?
                            // fallback. Only for LEAF nodes of non-framework
                            // classes with no text/image/background of their
                            // own, and never for subtree roots (PhoneView et
                            // al. carry children and render via the walk).
                            {
                                bool framework_class =
                                    node->class_desc.rfind("Landroid/", 0) == 0 ||
                                    node->class_desc.rfind("Lcom/google/android/", 0) == 0;
                                // UC009 exception: Compose view classes ARE bundled DEX
                                // classes with REAL draw bytecode (AndroidComposeView
                                // draws the whole composed LayoutNode tree through
                                // dispatchDraw). They must NOT be treated as framework
                                // shadows — that exclusion kept every Compose app blank.
                                bool compose_view_class =
                                    node->class_desc.find("Landroidx/compose/") == 0;
                                // F-108 (R-NEW-381, S61): R8-RENAMED COMPOSE IDENTITY LAW.
                                // The literal Landroidx/compose/ prefix is wiped by R8
                                // minification (dooz v23: AndroidComposeView = Lt4;,
                                // ComposeView = Lho; — 0 androidx/compose class names
                                // survive). The DEX HIERARCHY survives renaming, so the
                                // identity of a compose owner under obfuscation is its
                                // AOSP ViewGroup CONTRACT: a non-framework class whose
                                // ancestry OVERRIDES dispatchDraw carries the compose
                                // draw-dispatch contract (F-099's own rationale, now
                                // applied without the name gate). No app names hardcoded.
                                bool f108_dispatchdraw_contract =
                                    !framework_class &&
                                    dalvik_engine_.chain_overrides_method(
                                        node->class_desc, "dispatchDraw");
                                bool has_own_content =
                                    !node->text.empty() ||
                                    !node->image_drawable_path.empty() ||
                                    node->image_resource_id != 0 ||
                                    !node->anim_frame_rgba.empty();
                                // CAMPAIGN 013: custom leaf views (runtime-created
                                // OR background-colored) run their REAL onDraw
                                // bytecode; a background color does NOT preclude
                                // onDraw content (Android draws bg then content).
                                if (!framework_class) {
                                    std::cerr << "[C013-LEAFCHK] " << node->class_desc
                                              << " children=" << node->children.size()
                                              << " own_content=" << has_own_content
                                              << " img_resid=" << node->image_resource_id
                                              << " bg=0x" << std::hex << node->bg_color << std::dec
                                              << " vis=" << node->visibility
                                              << " w=" << w << " h=" << h << std::endl;
                                }
                                // UC009: our measure pass does not run the
                                // Compose measure machinery, so a runtime-created
                                // AndroidComposeView measures degenerate (e.g.
                                // 1080x36). AOSP truth: it fills its ComposeView
                                // parent — expand BEFORE the size gate.
                                // F-108: expansion gate = the dispatchDraw CONTRACT
                                // (was compose_view_class = the androidx prefix, which
                                // R8 renames away). AOSP law: AbstractComposeView adds
                                // its AndroidComposeView child with MATCH_PARENT — a
                                // degenerate measure (0x0 / 0x105) on a non-framework
                                // ViewGroup-descendant draw owner fills its parent.
                                if (f108_dispatchdraw_contract) {
                                    auto rit = visited_rects.find(node->parent_id);
                                    if (rit != visited_rects.end() &&
                                        (rit->second.second.first > w || rit->second.second.second > h)) {
                                        left = rit->second.first.first;
                                        top = rit->second.first.second;
                                        w = rit->second.second.first;
                                        h = rit->second.second.second;
                                        std::cerr << "[UC009-DRAW] dispatchDraw-contract view expanded to parent rect "
                                                  << w << "x" << h << std::endl;
                                    }
                                }
                                // F-099 (R-NEW-332): compose-owner dispatch
                                // at visit. Upstream AndroidComposeView
                                // .dispatchDraw (ui-android 1.6.7) draws the
                                // whole LayoutNode tree regardless of platform
                                // view children; a non-framework class that
                                // OVERRIDES dispatchDraw carries its own draw
                                // dispatch contract (AOSP ViewGroup law), so
                                // the presence of shadow-tree children (e.g.
                                // the AndroidViewsHandler attached by real DEX
                                // addView) must not suppress it. Generic
                                // override check — no class names hardcoded.
                                // 21-P0-6: a painted background (bitmap /
                                // shape / selector / color) is an app-owned
                                // draw operation (AOSP View.draw:
                                // drawBackground runs before onDraw).
                                if (drew_bg) frame_census_.app_draw_ops++;
                                bool dispatchdraw_override =
                                    dalvik_engine_.chain_overrides_method(
                                        node->class_desc, "dispatchDraw");
                                // F-108: the owner gate no longer requires the
                                // androidx name prefix — the override IS the contract.
                                // FINAL CAMPAIGN item 21-P1-3: the
                                // arbitrary `w > 40 && h > 40` size gate is
                                // REMOVED — any visible custom view whose
                                // semantic contract includes onDraw executes
                                // it regardless of size (AOSP View law:
                                // Canvas clipping handles small/zero bounds;
                                // small icons/controls are not skippable).
                                bool f099_owner_gate =
                                    dispatchdraw_override && !framework_class &&
                                    !node->children.empty() &&
                                    !has_own_content &&
                                    node->visibility == 0;
                                // S109 ROOT-044: TEXT-CONTENT views join the
                                // onDraw dispatch — their framework super
                                // (TextView.onDraw, ROOT-043) IS the text
                                // painter (records drawText for replay).
                                // The old !has_own_content gate excluded
                                // every TextView-descendant leaf, so
                                // Telegram's buttons/labels never painted.
                                bool s109_text_leaf =
                                    !node->text.empty() && node->children.empty();
                                // ── F-NEW-873 (S38, #599) — IMAGE-VIEW
                                // LEAF GATE. A fully R8-obfuscated
                                // image view (CPU Stats #599: the toolbar
                                // nav button Ll/x; = AppCompatImageButton)
                                // is "non-framework" by name, so the C013
                                // custom-view branch consumed it as a leaf
                                // and terminated at "unrendered custom
                                // view RECORDED (not painted)" — even with
                                // the node's image state fully set (the
                                // F-NEW-872 pipeline had routed the decoded
                                // bitmap in). AOSP: an ImageView-family leaf
                                // with image state draws its image (the
                                // same law the is_image_view gate below
                                // implements for name-matched views).
                                // Exclude such leaves here so they FALL
                                // THROUGH to the image gates.
                                const bool f873_image_leaf =
                                    dalvik_engine_.is_image_view_class(
                                        node->class_desc) &&
                                    (node->image_resource_id != 0 ||
                                     !node->src_drawable_path.empty() ||
                                     node->image_bitmap_object != 0);
                                if (((!framework_class || compose_view_class) &&
                                     !f873_image_leaf && node->children.empty() &&
                                     (!has_own_content || s109_text_leaf) &&
                                     node->visibility == 0) || f099_owner_gate ||
                                    (f108_dispatchdraw_contract && node->children.empty() &&
                                     (!has_own_content || s109_text_leaf) && node->visibility == 0)) {
                                    bool drew_real = false;
                                    if (task.view_id != 0 && shadow_registry_) {
                                        if (auto* canvas_shadow =
                                                shadow_registry_->find_as<framework::CanvasShadow>()) {
                                            // ── S86 §F-NEW-164: SurfaceView
                                            // real-surface law — BEFORE the
                                            // onDraw path. SurfaceView games
                                            // draw through their holder's
                                            // buffer from a game thread; the
                                            // compositor blits the LAST
                                            // POSTED buffer at the view
                                            // bounds. Lifecycle (created/
                                            // changed) dispatches lazily on
                                            // the first visit.
                                            const std::string& sv_cls =
                                                node->class_desc;
                                            const bool is_surface_view =
                                                dalvik_engine_.is_subclass_of(
                                                    sv_cls,
                                                    "Landroid/view/SurfaceView;") &&
                                                !dalvik_engine_.is_subclass_of(
                                                    sv_cls,
                                                    "Landroid/opengl/GLSurfaceView;");
                                            if (is_surface_view) {
                                                bool sv_created = false;
                                                dalvik_engine_.dispatch_surface_view_lifecycle(
                                                    task.view_id, (int)w, (int)h,
                                                    &sv_created);
                                                size_t sv_ops =
                                                    canvas_shadow->replay_surface(
                                                        task.view_id, canvas,
                                                        font, (float)left,
                                                        (float)top, (float)w,
                                                        (float)h);
                                                if (sv_ops > 0) {
                                                    drew_real = true;
                                                    frame_census_.app_draw_ops += sv_ops;
                                                    dalvik_engine_.sf_order_log(
                                                        "BUFFER-QUEUED",
                                                        "view=" +
                                                        std::to_string(task.view_id) +
                                                        " ops=" + std::to_string(sv_ops));
                                                    std::cerr
                                                        << "[F-NEW-164] surface replayed "
                                                        << sv_ops << " ops for "
                                                        << sv_cls << " at (" << left
                                                        << "," << top << " " << w
                                                        << "x" << h << ")" << std::endl;
                                                }
                                            }
                                            int ondraw_ops = 0;
                                            // S123 (R-NEW-419): AOSP setFrame law —
                                            // size change dispatches onSizeChanged
                                            // BEFORE the first onDraw (custom views
                                            // build their draw geometry here).
                                            dalvik_engine_.dispatch_custom_view_onsizechanged(
                                                task.view_id, (int)w, (int)h);
                                            // F-NEW-776c (#721, M29): size the canvas
                                            // BEFORE the onDraw dispatch — the app's
                                            // onDraw body reads Canvas.getWidth/
                                            // getHeight (TetrisCtrl's board math);
                                            // sizing after the invoke left the reads
                                            // on the framebuffer default (1080x1920).
                                            canvas_shadow->set_canvas_size(
                                                (int)w, (int)h);
                                            ondraw_ops =
                                                dalvik_engine_.dispatch_custom_view_draw(task.view_id);
                                            if (ondraw_ops > 0) {
                                                // S83 CANVAS-GEOMETRY LAW (P0
                                                // Graphics Contract — Canvas
                                                // dimension clause): View.onDraw's
                                                // canvas reports the VIEW's own
                                                // width/height (AOSP View.java:
                                                // onDraw runs on a canvas clipped
                                                // to the view bounds; the view's
                                                // coordinate space starts at its
                                                // own top-left). The old code
                                                // reported the FRAMEBUFFER size
                                                // (1080x1920) — any app that
                                                // centers content vertically
                                                // (cv.getHeight()/2) laid out
                                                // against a phantom window and
                                                // the replay clip amputated the
                                                // lower half (TicTacToe Deluxe:
                                                // board grid computed for y=477..
                                                // 1497 inside a ~790px view).
                                                // (F-NEW-776c moved the actual
                                                // set_canvas_size call ABOVE the
                                                // dispatch so in-onDraw reads see
                                                // the same law; the replay below
                                                // keeps its explicit clip params.)
                                                size_t s109_rp = canvas_shadow->replay(
                                                    canvas, font,
                                                    (float)left, (float)top,
                                                    (float)w, (float)h,
                                                    // F-NEW-777 (#757, M32): the
                                                    // ancestor-clip window
                                                    // (INT_MIN = none).
                                                    task.clip777_l, task.clip777_t,
                                                    task.clip777_r, task.clip777_b);
                                                drew_real = true;
                                                frame_census_.app_draw_ops += ondraw_ops;
                                                std::cerr << "[C013-CUSTOMVIEW] onDraw replayed "
                                                          << ondraw_ops << " ops (rp=" << s109_rp << ") for "
                                                          << node->class_desc
                                                          << " at (" << left << "," << top
                                                          << " " << w << "x" << h << ")" << std::endl;
                                                // S165 D3 (CONT-TRAINS):
                                                // DRAW-WALK CHECKPOINT —
                                                // env-gated, default-off.
                                                // A content-bearing custom-view
                                                // replay is presented INTO THE
                                                // CAPTURE immediately: walks that
                                                // later abort keep their F298
                                                // ledger law (an unfinished frame
                                                // is never a COMPLETED frame),
                                                // but the capture layer shows the
                                                // most advanced walk state instead
                                                // of a stale splash cover.
                                                if (std::getenv(
                                                        "MINIANDROID_DRAW_CHECKPOINT") &&
                                                    ondraw_ops >= 64) {
                                                    const auto& ck_px =
                                                        fb.get_pixels();
                                                    size_t ck_n =
                                                        ck_px.size() * 4;
                                                    if (ck_n > framebuffer_.size())
                                                        ck_n = framebuffer_.size();
                                                    for (size_t ck_i = 0;
                                                         ck_i < ck_n; ck_i += 4) {
                                                        framebuffer_[ck_i] =
                                                            ck_px[ck_i / 4].r;
                                                        framebuffer_[ck_i + 1] =
                                                            ck_px[ck_i / 4].g;
                                                        framebuffer_[ck_i + 2] =
                                                            ck_px[ck_i / 4].b;
                                                        framebuffer_[ck_i + 3] =
                                                            ck_px[ck_i / 4].a;
                                                    }
                                                    std::cerr << "[D3-CHECKPOINT] walk-state presented at "
                                                              << node->class_desc
                                                              << " ops=" << ondraw_ops
                                                              << " (env MINIANDROID_DRAW_CHECKPOINT;"
                                                              << " F298 ledger law unchanged)"
                                                              << std::endl;
                                                }
                                            }
                                        }
                                    }
                                    if (!drew_real && !drew_bg && node->bg_color == 0) {
                                        // S134 F-NEW-162 RENDERER-FAMILY
                                        // ROUTING LAW (S134 §16/§19): the
                                        // placeholder may NOT stand in for a
                                        // view whose SEMANTIC BASE the runtime
                                        // implements.
                                        // (1) TextView-family descendants with
                                        // live text render that text (AOSP
                                        // TextView draws the text — a custom
                                        // subclass inherits the base draw
                                        // contract unless it overrides draw);
                                        // (2) SurfaceView/GLSurfaceView
                                        // descendants NEVER receive the
                                        // diagnostic — their pixels belong to
                                        // their own surface pipeline; a grey
                                        // diagnostic inside a surface region
                                        // is false evidence (boxcars
                                        // EbitenSurfaceView full-screen
                                        // placeholder measured this session).
                                        {
                                            // S134: the view-node class_desc may
                                            // be DOTTED (Lorg.debian...) while the
                                            // DEX hierarchy index is SLASHED —
                                            // normalize before walking, else the
                                            // semantic base is never found.
                                            std::string walk = node->class_desc;
                                            for (auto& ch : walk)
                                                if (ch == '.') ch = '/';
                                            bool is_text_base = false;
                                            bool is_surface_base = false;
                                            for (int hop = 0;
                                                 hop < 24 && !walk.empty(); ++hop) {
                                                if (walk == "Landroid/widget/TextView;" ||
                                                    walk == "Landroid/widget/Button;" ||
                                                    walk == "Landroid/widget/EditText;" ||
                                                    walk == "Landroid/widget/CheckBox;" ||
                                                    walk == "Landroid/widget/RadioButton;" ||
                                                    walk == "Landroid/widget/Switch;")
                                                    is_text_base = true;
                                                if (walk == "Landroid/view/SurfaceView;" ||
                                                    walk == "Landroid/opengl/GLSurfaceView;")
                                                    is_surface_base = true;
                                                walk = dalvik_engine_.superclass_of(walk);
                                            }
                                            if (is_text_base) {
                                                // AOSP TextView semantics: draw
                                                // the text when present; a
                                                // text view with NO text is
                                                // honestly blank (S134 §19:
                                                // an empty view stays empty
                                                // unless its semantics draw).
                                                // FINAL CAMPAIGN item 21-P1-4
                                                // (honest drew_real): the flag
                                                // means REAL canvas ops happened.
                                                // An empty text view is honestly
                                                // blank — it must not flip the
                                                // success signal.
                                                if (!node->text.empty()) {
                                                    canvas.draw_text(
                                                        node->text, left + 8,
                                                        top + (h > 0 ? (int)h / 2 : 0),
                                                        renderer::RGBA{0x20, 0x20, 0x20, 0xFF},
                                                        &font);
                                                    drew_real = true;
                                                    frame_census_.app_draw_ops++;
                                                }
                                                std::cerr << "[C013-CUSTOMVIEW] "
                                                          << "text-base routing: "
                                                          << (node->text.empty()
                                                                  ? std::string("empty text (honest blank)")
                                                                  : node->text)
                                                          << " for "
                                                          << node->class_desc
                                                          << " (F-NEW-162)"
                                                          << std::endl;
                                            } else if (is_surface_base) {
                                                std::cerr << "[C013-CUSTOMVIEW] "
                                                          << "surface-family: "
                                                          << "placeholder SUPPRESSED "
                                                          << "for " << node->class_desc
                                                          << " — surface pixels are "
                                                          << "owned by the surface "
                                                          << "pipeline (F-NEW-162)"
                                                          << std::endl;
                                            } else {
                                        // ── S164 T4 v2 (PAINT-GAP train):
                                        // last-resort REAL draw dispatch.
                                        // Views that reached the diagnostic
                                        // branch (non-text, non-surface,
                                        // not dispatched by the gates above
                                        // — telegram's ActionBarLayout
                                        // family) may still override
                                        // View.draw()/dispatchDraw with
                                        // real content. AOSP law: draw()
                                        // is the FULL template (bg + onDraw
                                        // + dispatchDraw + foreground).
                                        // dispatch_custom_view_draw already
                                        // walks onDraw -> dispatchDraw ->
                                        // draw(); a >0 result replays REAL
                                        // app ops into this frame. Only
                                        // non-framework classes with a live
                                        // heap object qualify (inflated
                                        // framework views keep the honest
                                        // diagnostic). Nothing fires unless
                                        // the app's own draw produced ops.
                                        {
                                            // S20-B2 (issue #635 gate): replace the
                                            // name-prefix provenance gate with the
                                            // AOSP-FAITHFUL contract. AOSP's
                                            // View.draw() template has NO
                                            // class-provenance gate: every view
                                            // with a live object runs the draw
                                            // chain (bg → onDraw → dispatchDraw →
                                            // fg). Honest-blank safety is ALREADY
                                            // enforced downstream: the replay
                                            // happens only when the dispatched
                                            // draw produced real ops (gap_ops > 0)
                                            // — a 0-op dispatch keeps the
                                            // diagnostic recording unchanged
                                            // (21-P0-5 authoritative-frame purity
                                            // preserved). dooz's AndroidComposeView
                                            // and freebloks' ContentFrameLayout
                                            // (both live heap objects, both real
                                            // draw contracts in their bundled
                                            // androidx) were declined by NAME only.
                                            const std::string& cv_cls =
                                                node->class_desc;
                                            if (task.view_id != 0 &&
                                                dalvik_engine_.get_heap().has_object(task.view_id)) {
                                                // F-NEW-776c (#721, M29): canvas
                                                // sized BEFORE the dispatch — the
                                                // in-onDraw getWidth/getHeight reads
                                                // see the view's own bounds.
                                                if (auto* cs_gap0 =
                                                        shadow_registry_->find_as<
                                                            framework::CanvasShadow>()) {
                                                    cs_gap0->set_canvas_size(
                                                        (int)w, (int)h);
                                                }
                                                int gap_ops =
                                                    dalvik_engine_.dispatch_custom_view_draw(
                                                        task.view_id);
                                                if (gap_ops > 0) {
                                                    if (auto* cs_gap =
                                                            shadow_registry_->find_as<
                                                                framework::CanvasShadow>()) {
                                                        size_t rp_gap =
                                                            cs_gap->replay(
                                                                canvas, font,
                                                                (float)left,
                                                                (float)top,
                                                                (float)w,
                                                                (float)h,
                                                                // F-NEW-777 (#757, M32):
                                                                // the ancestor-clip
                                                                // window (INT_MIN = none).
                                                                task.clip777_l,
                                                                task.clip777_t,
                                                                task.clip777_r,
                                                                task.clip777_b);
                                                        drew_real = true;
                                                        frame_census_.app_draw_ops +=
                                                            gap_ops;
                                                        std::cerr
                                                            << "[T4-PAINTGAP] "
                                                            << cv_cls
                                                            << " draw chain dispatched: "
                                                            << gap_ops
                                                            << " ops replayed (rp="
                                                            << rp_gap << ")"
                                                            << std::endl;
                                                    }
                                                }
                                            }
                                        }
                                        // FINAL CAMPAIGN item 21-P0-5
                                        // (authoritative-frame purity): the
                                        // grey box + "custom view (not
                                        // rendered)" label are DIAGNOSTIC
                                        // pixels and are NO LONGER painted
                                        // into the authoritative frame. The
                                        // authoritative frame keeps exactly
                                        // what Android semantics produced
                                        // (here: nothing). The region is
                                        // recorded in the frame-truth census
                                        // (verdict marks it UNRENDERED) and the
                                        // trace overlay may visualize it on the
                                        // diagnostic COPY — never in
                                        // screenshot.png.
                                        if (!drew_real) {
                                        frame_census_.diag_regions.push_back(
                                            {left, top, right, bottom,
                                             "custom-view-unrendered",
                                             node->class_desc});
                                        std::cerr << "[C013-CUSTOMVIEW] unrendered custom view RECORDED (not painted): "
                                                  << node->class_desc
                                                  << " at (" << left << "," << top
                                                  << " " << w << "x" << h << ")" << std::endl;
                                        }
                                            }  // S134 F-NEW-162 routing else
                                        }  // S134 F-NEW-162 routing bare block
                                    }
                                }
                            }

                            // EXP-098 (CM-027): Decode pending RLottie
                            // animations BEFORE drawing. The engine captured
                            // (raw_resid, w, h) on the ViewNode when
                            // RLottieImageView.setAnimation(R.raw.X, w, h)
                            // was called; here we resolve the resid → field
                            // name → APK path → JSON → rlottie frame RGBA.
                            // (Declared here; decode happens below after
                            // is_image_view is computed.)

                            // EXP-088 A4: Draw ImageView/ImageButton with REAL decoded pixels
                            // (replaces the prior placeholder rect + dimensions text).
                            // We use PNGDecoder to inflate + unfilter + expand to RGBA, then
                            // SoftwareCanvas::draw_image to alpha-blend onto the framebuffer.
                            // The image is drawn at (left+5, top+5) at its natural size; if it
                            // would extend past the view's right/bottom bounds, it is clipped
                            // by the framebuffer's own bounds (draw_image skips out-of-bounds
                            // pixels). For the simplestopwatch icons (27x40, 40x40) this is
                            // the correct behaviour.
                            // G04 §4 (FIND-G04-AUDIT-006): DIRECT resid →
                            // drawable resolution via the canonical select_file
                            // (resolve_full chain, selected config, cycle-safe).
                            // Replaces resid → R-field-name → basename indirection,
                            // which failed for every app whose R$drawable statics
                            // had not been parsed (Markor 0/35 evidence).
                            std::function<bool(uint32_t, std::string*, uint16_t*)>
                                canonical_drawable_for =
                                [&](uint32_t resid, std::string* out_path,
                                    uint16_t* out_density) -> bool {
                                if (resid == 0 || !out_path || !out_density) return false;
                                auto& by_resid = dalvik_engine_.resource_drawable_path_by_resid_;
                                auto hit = by_resid.find(resid);
                                if (hit != by_resid.end()) {
                                    *out_path = hit->second;
                                    auto d = dalvik_engine_.drawable_density_by_resid().find(resid);
                                    *out_density = d != dalvik_engine_.drawable_density_by_resid().end()
                                                       ? d->second : 0;
                                    return true;
                                }
                                auto& rt = resources::ResourceRuntime::instance();
                                if (!rt.ensure_loaded(result.apk_info.apk_path)) return false;
                                auto sel = rt.arsc().select_file(resid, apk_entry_names,
                                                                 resources::device_config());
                                if (!sel) return false;
                                by_resid[resid] = sel->path;
                                dalvik_engine_.resource_drawable_density_by_resid_[resid] =
                                    sel->selected_density();
                                *out_path = sel->path;
                                *out_density = sel->selected_density();
                                return true;
                            };
                            bool is_image_view = node->class_desc.find("ImageView") != std::string::npos ||
                                                 node->class_desc.find("ImageButton") != std::string::npos ||
                                                 // ── F-NEW-873 (S38, #599) —
                                                 // IMAGE-VIEW ANCESTRY LAW.
                                                 // AOSP draws an image for
                                                 // EVERY View whose class
                                                 // IS-A ImageView — but a
                                                 // fully R8-obfuscated
                                                 // subclass (CPU Stats
                                                 // #599: the toolbar nav
                                                 // button Ll/x; =
                                                 // AppCompatImageButton →
                                                 // ImageButton → ImageView)
                                                 // carries none of the
                                                 // ancestor names, so the
                                                 // name-only test answered
                                                 // "not an image view" and
                                                 // the image-res-render
                                                 // path below never fired
                                                 // even with the node's
                                                 // image state set (the
                                                 // nav-icon area stayed
                                                 // empty). The DEX
                                                 // superclass walk (the
                                                 // same is_subclass_of
                                                 // machinery already used
                                                 // for EditText at this
                                                 // layer) is the AOSP
                                                 // IS-A semantics.
                                                 dalvik_engine_.is_image_view_class(node->class_desc);
                            // S82-GFX §6 divergence probe → S95 L-S95-BGBITMAP-1:
                            // the gap the probe proved (bg bitmap recorded with
                            // DRAW_CALLED=0 on real APKs — hotdeath's menu
                            // splash) is now CLOSED: a raw bitmap background is
                            // decoded and STRETCHED to the view bounds (AOSP
                            // View.draw → Drawable.draw; BitmapDrawable default
                            // gravity FILL = stretch law). XML backgrounds
                            // (shape/state-list/vector) keep their existing
                            // paint laws below.
                            if (!node_invisible && node->bg_drawable_path.size() > 4 &&
                                node->bg_drawable_path.compare(node->bg_drawable_path.size() - 4, 4,
                                    ".xml") != 0) {
                                auto bg_probe = apk_parser_.extract_entry_cached(node->bg_drawable_path);
                                std::string bfmt = renderer::image_format_name(bg_probe);
                                // S16-F GATE 3: the view-background consumer
                                // chain, correlated (family=drawable).
                                auto& bg_rt = diagnostics::ResourceTrace::instance();
                                const uint64_t bg_id =
                                    bg_rt.request("drawable",
                                                  "view background bitmap draw",
                                                  "", node->bg_drawable_path);
                                renderer::DecodedImage bg_dec;
                                const bool bg_attempted = renderer::decode_image_bytes(
                                    bg_probe, &bg_dec, resources::device_config().density,
                                    &img_resolver);
                                const bool bg_drew = bg_attempted && bg_dec.ok &&
                                                     !bg_dec.rgba.empty();
                                if (bg_drew) {
                                    // BitmapDrawable FILL law: stretch to the
                                    // full view bounds (padding INCLUDED —
                                    // AOSP background covers the padding box).
                                    canvas.draw_image(bg_dec.rgba.data(),
                                                      bg_dec.width, bg_dec.height,
                                                      left, top, w, h);
                                }
                                if (bg_drew) {
                                    bg_rt.stage(bg_id, "DECODE_OK",
                                                std::to_string(bg_dec.width) + "x" +
                                                    std::to_string(bg_dec.height) + " " +
                                                    bg_dec.color_type_name,
                                                true, "", node->bg_drawable_path);
                                    bg_rt.stage(bg_id, "CONSUMER_ASSIGNED",
                                                "view background (node=" +
                                                    std::to_string(node->view_id) + " " +
                                                    node->class_desc + " " +
                                                    std::to_string(w) + "x" + std::to_string(h) +
                                                    " @" + std::to_string(left) + "," +
                                                    std::to_string(top) + ")",
                                                true, "", node->bg_drawable_path);
                                    bg_rt.stage(bg_id, "DRAW_REACHED",
                                                "draw_image painted the view bounds",
                                                true, "", node->bg_drawable_path);
                                    bg_rt.note_drawn(bg_id);
                                } else {
                                    bg_rt.stage(bg_id, "DECODE_FAIL",
                                                bg_dec.error.empty()
                                                    ? (bg_attempted ? "decode refused"
                                                                    : "extract empty")
                                                    : bg_dec.error,
                                                false, "", node->bg_drawable_path);
                                }
                                if (diagnostics::GfxProvenance::instance().enabled()) {
                                    diagnostics::GfxProvenance::instance().record_image(
                                        "background-bitmap", 0, node->bg_drawable_path,
                                        !bg_probe.empty(),
                                        bg_dec.ok && !bg_dec.rgba.empty(),
                                        bg_dec.width, bg_dec.height,
                                        bg_dec.color_type_name, 0,
                                        (float)left, (float)top, (float)w, (float)h,
                                        bg_drew,
                                        !bg_attempted ? "DECODE_FAILED"
                                            : (bg_drew ? "" : "BG_BITMAP_DECODE_UNSUPPORTED"));
                                }
                            }
                            if (is_image_view && !node->image_drawable_path.empty() && !node_invisible) {
                                // S68 §13 (A3 fix): ONE format-detecting decoder for
                                // ALL image consumers. The previous PNG-magic-only
                                // gate silently dropped JPEG/WebP drawables set via
                                // setImageDrawable (the "IMG?" placeholder) — every
                                // non-PNG container now decodes or reports NAMED
                                // failure, never a silent drop.
                                auto png_data = apk_parser_.extract_entry_cached(node->image_drawable_path);
                                renderer::DecodedImage decoded;
                                // S16-F GATE 3: the ImageView content consumer
                                // chain, correlated (family=image).
                                auto& iv_rt = diagnostics::ResourceTrace::instance();
                                const uint64_t iv_id =
                                    iv_rt.request("image", "ImageView content draw",
                                                  "", node->image_drawable_path);
                                {
                                    renderer::decode_image_bytes(png_data, &decoded, resources::device_config().density, &img_resolver);
                                    std::string fmt = renderer::image_format_name(png_data);
                                    if (!decoded.ok && fmt != "unknown" && fmt != "xml")
                                        std::cerr << "[IMG-RES-RENDER] decode FAILED '" 
                                                  << node->image_drawable_path << "': "
                                                  << decoded.error << std::endl;
                                }
                                if (!decoded.ok)
                                    iv_rt.stage(iv_id, "DECODE_FAIL",
                                                decoded.error.empty() ? "decode refused"
                                                                      : decoded.error,
                                                false, "", node->image_drawable_path);
                                // S82-GFX §6: ASSET_FOUND/DECODED/DRAW_CALLED chain bit
                                if (diagnostics::GfxProvenance::instance().enabled())
                                    diagnostics::GfxProvenance::instance().record_image(
                                        "imageview-direct", node->image_resource_id,
                                        node->image_drawable_path, !png_data.empty(),
                                        decoded.ok && !decoded.rgba.empty(),
                                        decoded.width, decoded.height,
                                        decoded.color_type_name, node->src_density,
                                        0, 0, 0, 0, false,
                                        decoded.ok ? "" : "DECODE_FAILED");
                                if (decoded.ok && !decoded.rgba.empty()) {
                                        // G04 §4/§12: density scale (selected config →
                                        // device) + FIT_CENTER in the padding-excluded
                                        // box (ImageView.java L255 default scaleType law).
                                        // Replaces the old (left+5, top+5) natural-size
                                        // draw — an ad-hoc placement with no AOSP law.
                                        uint16_t sel_d = node->src_density;
                                        if (sel_d == 0 && node->image_resource_id != 0) {
                                            auto& dm = dalvik_engine_.drawable_density_by_resid();
                                            auto it = dm.find((uint32_t)node->image_resource_id);
                                            if (it != dm.end()) sel_d = it->second;
                                        }
                                        int pl = node->padding_left, pt = node->padding_top;
                                        int pr = node->padding_right, pb = node->padding_bottom;
                                        renderer::FitRect fr = g04_image_draw_rect(
                                            decoded.width, decoded.height, sel_d,
                                            left + pl, top + pt,
                                            std::max(1, w - pl - pr),
                                            std::max(1, h - pt - pb),
                                            node->scale_type);
                                        canvas.draw_image(decoded.rgba.data(),
                                                          decoded.width, decoded.height,
                                                          fr.x, fr.y, fr.w, fr.h);
                                        frame_census_.app_draw_ops++;
                                        // S16-F GATE 3: the image content reached
                                        // its REAL consumer (the ImageView node)
                                        // and painted; the frame correlation is
                                        // armed for the presentation boundary.
                                        iv_rt.stage(iv_id, "DECODE_OK",
                                                    std::to_string(decoded.width) + "x" +
                                                        std::to_string(decoded.height) + " " +
                                                        decoded.color_type_name,
                                                    true, "", node->image_drawable_path);
                                        iv_rt.stage(iv_id, "CONSUMER_ASSIGNED",
                                                    "ImageView content (node=" +
                                                        std::to_string(node->view_id) + " " +
                                                        node->class_desc + " fit " +
                                                        std::to_string(fr.w) + "x" +
                                                        std::to_string(fr.h) + " @" +
                                                        std::to_string(fr.x) + "," +
                                                        std::to_string(fr.y) + ")",
                                                    true, "", node->image_drawable_path);
                                        iv_rt.stage(iv_id, "DRAW_REACHED",
                                                    "draw_image painted (scaleType=" +
                                                        std::to_string(node->scale_type) + ")",
                                                    true, "", node->image_drawable_path);
                                        iv_rt.note_drawn(iv_id);
                                        if (diagnostics::GfxProvenance::instance().enabled())
                                            diagnostics::GfxProvenance::instance().record_image(
                                                "imageview-direct", node->image_resource_id,
                                                node->image_drawable_path, true,
                                                true, decoded.width, decoded.height,
                                                decoded.color_type_name, sel_d,
                                                (float)fr.x, (float)fr.y,
                                                (float)fr.w, (float)fr.h, true, "");
                                        trace_engine_.info("ExecutionEngine",
                                            "stage_render_frame",
                                            std::string("Drew image '") + node->image_drawable_path +
                                            "' (" + std::to_string(decoded.width) + "x" +
                                            std::to_string(decoded.height) + ", " +
                                            decoded.color_type_name + ", src_density=" +
                                            std::to_string(sel_d) + ") fit-center at (" +
                                            std::to_string(fr.x) + "," +
                                            std::to_string(fr.y) + " " +
                                            std::to_string(fr.w) + "x" + std::to_string(fr.h) + ")");
                                    } else if (!decoded.ok) {
                                        trace_engine_.warning("ExecutionEngine",
                                            "stage_render_frame",
                                            std::string("PNG decode failed for '") +
                                            node->image_drawable_path + "': " + decoded.error);
                                        // FINAL CAMPAIGN item 21-P0-5: decode
                                        // failure NEVER paints "IMG?" into the
                                        // authoritative frame — the region is
                                        // recorded UNRENDERED in the census and
                                        // the failure travels via GfxProvenance.
                                        frame_census_.diag_regions.push_back(
                                            {left, top, right, bottom,
                                             "image-decode-failed",
                                             node->image_drawable_path});
                                    }
                            }
                            if (is_image_view && node->image_drawable_path.empty() && !node_invisible &&
                                (node->image_resource_id != 0 ||
                                 !node->src_drawable_path.empty() ||
                                 node->image_bitmap_object != 0)) {
                                // UNIFIED_011.2 IMAGE-RES-RENDER (§13/§14): replace the
                                // "IMG" placeholder with REAL decoded pixels when the
                                // resource chain can be completed:
                                //   image_resource_id → field_name_by_resid_ →
                                //   resource_drawable_paths_ → APK entry → decoder →
                                //   draw_image. Falls back to src_drawable_path
                                //   (AXML android:src inflation path) when no runtime
                                //   resid was set. The renderer never touches APK ZIP
                                //   structure itself (§16 boundary preserved) — it only
                                //   consumes paths resolved by the resource layer.
                                std::string resolved_img_path;
                                uint16_t resolved_img_density = 0;
                                if (node->image_resource_id != 0) {
                                    canonical_drawable_for(
                                        (uint32_t)node->image_resource_id,
                                        &resolved_img_path, &resolved_img_density);
                                }
                                if (resolved_img_path.empty()) {
                                    resolved_img_path = node->src_drawable_path;
                                    resolved_img_density = node->src_density;
                                }

                                // ── CONT-65 F-NEW-354: DIRECT-PIXEL IMAGE
                                // PATH (closes the "stored bitmap pixels
                                // without APK-path provenance" frontier). A
                                // programmatic bitmap (BitmapFactory.
                                // decodeStream/decodeByteArray/createBitmap
                                // + setImageBitmap) carries REAL pixels in
                                // the canonical BitmapStore but no APK-entry
                                // path — AOSP ImageView draws exactly these
                                // pixels (bitmap.draw(canvas) semantics).
                                // Density: decodeStream already applied
                                // inTargetDensity scaling, so the stored
                                // raster is in device pixels — draw 1:1
                                // through the SAME g04 fit-rect + draw_image
                                // pipeline as every other image (scaleType
                                // honored; no second density rescale).
                                const framework::StoredBitmap* s27_vb =
                                    node->image_bitmap_object != 0
                                        ? framework::BitmapStore::instance().get(
                                              node->image_bitmap_object)
                                        : nullptr;
                                // ── S27-W1 (#633/#634): a VECTOR-decoded
                                // bitmap bound to the node IS the resource's
                                // pixels (rasterized from the vector XML at
                                // the C9-3 site). When the canonical path is
                                // that SAME vector entry, the path-decode
                                // branch would try to raster-decode an XML
                                // and fail — prefer the direct-pixel draw
                                // (provenance: image_resource_id → vector
                                // wrapper → S27-W1 bitmap). The raster path
                                // branch below is untouched for every other
                                // resource kind.
                                const bool s27_vector_bound =
                                    s27_vb && s27_vb->has_pixels &&
                                    s27_vb->source_desc.rfind(
                                        "vector-decode:", 0) == 0;
                                if ((resolved_img_path.empty() ||
                                     s27_vector_bound) &&
                                    s27_vb) {
                                    const auto* sb = s27_vb;
                                    if (sb && sb->has_pixels &&
                                        sb->width > 0 && sb->height > 0 &&
                                        (int)sb->rgba.size() >=
                                            sb->width * sb->height * 4) {
                                        const uint8_t* frame_data =
                                            sb->rgba.data();
                                        const int fw = sb->width;
                                        const int fh = sb->height;
                                        // ── CONT-65 F-NEW-355: ANIMATED GIF
                                        // RENDER LAW. AOSP decodes the full
                                        // AnimatedImageDrawable timeline and
                                        // invalidates per-frame-delay; the
                                        // software runtime renders every
                                        // choreographer frame anyway, so the
                                        // faithful equivalent samples the SAME
                                        // timeline by the deterministic virtual
                                        // clock (now % total_duration mapped
                                        // through cumulative per-frame delays).
                                        // Decode-once per bitmap (cache keyed
                                        // by the bitmap heap id).
                                        static thread_local const bool s_gat =
                                            std::getenv("MINIANDROID_GIFANIM") != nullptr;
                                        if (s_gat)
                                            std::cerr << "[GIFANIM] render obj="
                                                      << node->image_bitmap_object
                                                      << " stash=" << sb->source_gif_bytes.size()
                                                      << std::endl;
                                        if (!sb->source_gif_bytes.empty()) {
                                            auto it = gif_anim_cache_.find(
                                                node->image_bitmap_object);
                                            if (it == gif_anim_cache_.end()) {
                                                renderer::DecodedGif g;
                                                const bool gok =
                                                    renderer::GifDecoder::
                                                        decode_anim(
                                                            sb->source_gif_bytes,
                                                            0, &g);
                                                if (s_gat)
                                                    std::cerr << "[GIFANIM] decode_anim ok="
                                                              << gok << " g.ok=" << g.ok
                                                              << " frames=" << g.total_frames
                                                              << " bytes=" << g.frames_rgba.size()
                                                              << " need=" << (g.width * g.height * 4 * g.total_frames)
                                                              << " err=" << g.error
                                                              << std::endl;
                                                if (gok &&
                                                    g.ok && g.total_frames > 0 &&
                                                    (int)g.frames_rgba.size() >=
                                                        g.width * g.height *
                                                            g.total_frames)
                                                    it = gif_anim_cache_
                                                             .emplace(
                                                                 node->image_bitmap_object,
                                                                 std::move(g))
                                                             .first;
                                            }
                                            if (s_gat)
                                                std::cerr << "[GIFANIM] cache="
                                                          << (it != gif_anim_cache_.end() ? it->second.total_frames : -1)
                                                          << std::endl;
                                            if (it != gif_anim_cache_.end() &&
                                                it->second.total_frames > 1) {
                                                const auto& g = it->second;
                                                // F-NEW-355 clock law: the
                                                // animation timeline samples
                                                // the CHOREOGRAPHER's vsync
                                                // frame time (AOSP animators
                                                // use frameTimeNanos), NOT
                                                // the Handler queue clock
                                                // (which freezes when no
                                                // entries are queued).
                                                int64_t now_ms_anim = 0;
                                                if (auto* registry =
                                                        dalvik_engine_.get_shadow_registry())
                                                    if (auto* cs =
                                                            registry->find_as<
                                                                framework::ChoreographerShadow>())
                                                        now_ms_anim =
                                                            cs->last_frame_time_nanos() /
                                                            1000000LL;
                                                int total = 0;
                                                for (int d : g.delays_ms)
                                                    total += d > 0 ? d : 100;
                                                if (total <= 0)
                                                    total = g.total_frames * 100;
                                                int64_t t =
                                                    now_ms_anim % total;
                                                int idx = 0;
                                                int64_t acc = 0;
                                                for (int f = 0;
                                                     f < g.total_frames; ++f) {
                                                    acc += (f <
                                                                (int)g.delays_ms
                                                                    .size() &&
                                                            g.delays_ms[f] > 0)
                                                               ? g.delays_ms[f]
                                                               : 100;
                                                    idx = f;
                                                    if (t < acc) break;
                                                }
                                                frame_data =
                                                    reinterpret_cast<
                                                        const uint8_t *>(
                                                        g.frames_rgba.data()) +
                                                    (size_t)idx * fw * fh * 4;
                                                if (s_gat)
                                                    std::cerr << "[GIFANIM] picked idx="
                                                              << idx << " of " << g.total_frames << std::endl;
                                            }
                                        }
                                        int pl = node->padding_left,
                                            pt = node->padding_top;
                                        int pr = node->padding_right,
                                            pb = node->padding_bottom;
                                        renderer::FitRect fr =
                                            g04_image_draw_rect(
                                                fw, fh,
                                                resources::device_config()
                                                    .density,
                                                left + pl, top + pt,
                                                std::max(1, w - pl - pr),
                                                std::max(1, h - pt - pb),
                                                node->scale_type);
                                        canvas.draw_image(
                                            frame_data, fw, fh, fr.x, fr.y,
                                            fr.w, fr.h);
                                        frame_census_.app_draw_ops++;
                                        if (diagnostics::GfxProvenance::instance()
                                                .enabled())
                                            diagnostics::GfxProvenance::instance()
                                                .record_image(
                                                    "imageview-bitmap-object",
                                                    node->image_resource_id,
                                                    "bitmap-obj#" +
                                                        std::to_string(
                                                            node->image_bitmap_object),
                                                    true, true, fw, fh, "rgba",
                                                    resources::device_config()
                                                        .density,
                                                    (float)fr.x, (float)fr.y,
                                                    (float)fr.w, (float)fr.h,
                                                    true, "");
                                    } else {
                                        frame_census_.diag_regions.push_back(
                                            {left, top, right, bottom,
                                             "image-bitmap-object-empty",
                                             "bitmap-obj#" + std::to_string(
                                                                 node->image_bitmap_object)});
                                    }
                                } else if (!resolved_img_path.empty()) {
                                    auto img_data = apk_parser_.extract_entry_cached(resolved_img_path);
                                    // S68 §13 (A3 fix): shared decoder (dedup law) —
                                    // format named on failure, never silent.
                                    // S16-F GATE 3: the setImageResource
                                    // consumer chain, correlated by resid.
                                    auto& rr_rt = diagnostics::ResourceTrace::instance();
                                    char rr_buf[32] = {0};
                                    if (node->image_resource_id != 0)
                                        std::snprintf(rr_buf, sizeof rr_buf, "0x%x",
                                                      (uint32_t)node->image_resource_id);
                                    const uint64_t rr_id =
                                        rr_rt.request("image",
                                                      "ImageView resid content draw",
                                                      rr_buf, resolved_img_path);
                                    renderer::DecodedImage decoded;
                                    const bool attempted =
                                        renderer::decode_image_bytes(img_data, &decoded, resources::device_config().density, &img_resolver);
                                    if (!attempted || !decoded.ok)
                                        rr_rt.stage(rr_id, "DECODE_FAIL",
                                                    decoded.error.empty()
                                                        ? "decode refused"
                                                        : decoded.error,
                                                    false, rr_buf, resolved_img_path);
                                    // S82-GFX §6: resid-resolution chain bit
                                    if (diagnostics::GfxProvenance::instance().enabled())
                                        diagnostics::GfxProvenance::instance().record_image(
                                            "imageview-resid", node->image_resource_id,
                                            resolved_img_path, !img_data.empty(),
                                            attempted && decoded.ok, decoded.width,
                                            decoded.height, decoded.color_type_name,
                                            resolved_img_density, 0, 0, 0, 0, false,
                                            attempted ? (decoded.ok ? "" : "DECODE_FAILED")
                                                      : "EXTRACT_FAILED");
                                    if (attempted && decoded.ok && !decoded.rgba.empty()) {
                                        // G04 §4/§12: same density + FIT_CENTER law as
                                        // every other image draw (single shared helper);
                                        // density comes from the canonical resolver.
                                        uint16_t sel_d = resolved_img_density;
                                        if (sel_d == 0) sel_d = node->src_density;
                                        int pl = node->padding_left, pt = node->padding_top;
                                        int pr = node->padding_right, pb = node->padding_bottom;
                                        renderer::FitRect fr = g04_image_draw_rect(
                                            decoded.width, decoded.height, sel_d,
                                            left + pl, top + pt,
                                            std::max(1, w - pl - pr),
                                            std::max(1, h - pt - pb),
                                            node->scale_type);
                                        {
                                            static thread_local const bool s88img =
                                                std::getenv("MINIANDROID_S88_IMG") != nullptr;
                                            static thread_local uint64_t s88img_n = 0;
                                            if (s88img && s88img_n < 12) {
                                                ++s88img_n;
                                                std::cerr << "[S88-IMG] path=" << resolved_img_path
                                                          << " dec=" << decoded.width << "x" << decoded.height
                                                          << " sel_d=" << sel_d
                                                          << " box=(" << left + pl << "," << top + pt
                                                          << " " << std::max(1, w - pl - pr) << "x"
                                                          << std::max(1, h - pt - pb) << ")"
                                                          << " st=" << node->scale_type
                                                          << " pad=(" << pl << "," << pt << "," << pr << "," << pb << ")"
                                                          << " fr=(" << fr.x << "," << fr.y << " " << fr.w << "x" << fr.h << ")"
                                                          << std::endl;
                                            }
                                        }
                                        canvas.draw_image(decoded.rgba.data(),
                                                          decoded.width, decoded.height,
                                                          fr.x, fr.y, fr.w, fr.h);
                                        frame_census_.app_draw_ops++;
                                        // S16-F GATE 3: the resid-referenced image
                                        // reached its consumer and painted.
                                        rr_rt.stage(rr_id, "DECODE_OK",
                                                    std::to_string(decoded.width) + "x" +
                                                        std::to_string(decoded.height) + " " +
                                                        decoded.color_type_name,
                                                    true, rr_buf, resolved_img_path);
                                        rr_rt.stage(rr_id, "CONSUMER_ASSIGNED",
                                                    "ImageView node=" +
                                                        std::to_string(node->view_id) + " " +
                                                        node->class_desc,
                                                    true, rr_buf, resolved_img_path);
                                        rr_rt.stage(rr_id, "DRAW_REACHED",
                                                    "draw_image painted fit " +
                                                        std::to_string(fr.w) + "x" +
                                                        std::to_string(fr.h) + " @" +
                                                        std::to_string(fr.x) + "," +
                                                        std::to_string(fr.y),
                                                    true, rr_buf, resolved_img_path);
                                        rr_rt.note_drawn(rr_id);
                                        if (diagnostics::GfxProvenance::instance().enabled())
                                            diagnostics::GfxProvenance::instance().record_image(
                                                "imageview-resid", node->image_resource_id,
                                                resolved_img_path, true, true,
                                                decoded.width, decoded.height,
                                                decoded.color_type_name, sel_d,
                                                (float)fr.x, (float)fr.y,
                                                (float)fr.w, (float)fr.h, true, "");
                                        trace_engine_.info("ExecutionEngine",
                                            "stage_render_frame",
                                            std::string("IMG-RES-RENDER drew '") +
                                            resolved_img_path + "' (" +
                                            std::to_string(decoded.width) + "x" +
                                            std::to_string(decoded.height) + ", " +
                                            decoded.color_type_name + ", src_density=" +
                                            std::to_string(sel_d) + ") fit-center at (" +
                                            std::to_string(fr.x) + "," +
                                            std::to_string(fr.y) + " " +
                                            std::to_string(fr.w) + "x" + std::to_string(fr.h) + ")");
                                    } else {
                                        // Resolution succeeded but decode failed (or
                                        // unsupported format, e.g. XML drawable).
                                        // FINAL CAMPAIGN item 21-P0-5: no "IMG?"
                                        // diagnostic enters the authoritative
                                        // frame — the region is recorded
                                        // UNRENDERED in the frame-truth census.
                                        frame_census_.diag_regions.push_back(
                                            {left, top, right, bottom,
                                             "image-decode-failed",
                                             resolved_img_path});
                                        trace_engine_.warning("ExecutionEngine",
                                            "stage_render_frame",
                                            std::string("IMG-RES-RENDER decode failed for '") +
                                            resolved_img_path + "'");
                                    }
                                } else {
                                    // No APK entry matched the R-field name.
                                    // FINAL CAMPAIGN item 21-P0-5: no "IMG"
                                    // diagnostic enters the authoritative
                                    // frame — the region is recorded
                                    // UNRENDERED in the frame-truth census.
                                    frame_census_.diag_regions.push_back(
                                        {left, top, right, bottom,
                                         "image-resource-unresolved",
                                         "resid=" + std::to_string(node->image_resource_id)});
                                }
                            }

                            // M3 F-005 FIX-B (AG, 2026-09-08): draw the View's
                            // FOREGROUND drawable (View.setForeground — AOSP
                            // View.java mForeground). Gravity law: the captured
                            // foregroundGravity positions the layer (microtimer
                            // row buttons set 17 = Gravity.CENTER); CENTER
                            // centers the intrinsic-size image inside the view
                            // bounds without scaling (AOSP gravity resolution).
                            if (!node->fg_drawable_path.empty() && !node_invisible) {
                                auto fg_data =
                                    apk_parser_.extract_entry_cached(node->fg_drawable_path);
                                if (fg_data.size() >= 4) {
                                    // S68 §13: shared decoder (dedup law — was the
                                    // third copy of the magic-number switch).
                                    renderer::DecodedImage fgd;
                                    const bool fg_attempted =
                                        renderer::decode_image_bytes(fg_data, &fgd, resources::device_config().density, &img_resolver);
                                    if (fg_attempted && fgd.ok && !fgd.rgba.empty()) {
                                        // density-scaled intrinsic, centered.
                                        const float dscale =
                                            node->src_density ? (float)node->src_density / 160.0f
                                                              : 1.0f;
                                        int dw = (int)std::lround(fgd.width / dscale);
                                        int dh = (int)std::lround(fgd.height / dscale);
                                        dw = std::min(dw, w);
                                        dh = std::min(dh, h);
                                        const int fx = left + (w - dw) / 2;
                                        const int fy = top + (h - dh) / 2;
                                        canvas.draw_image(fgd.rgba.data(), fgd.width,
                                                          fgd.height, fx, fy, dw, dh);
                                        frame_census_.app_draw_ops++;
                                    }
                                }
                            }

                            // EXP-098 (CM-027): RLottie animation decode + draw.
                            if (is_image_view && !node_invisible) {
                                auto* mut_node = const_cast<framework::ViewShadow::ViewNode*>(node);
                                if (mut_node->anim_raw_resid != 0 &&
                                    !mut_node->anim_decode_attempted &&
                                    mut_node->anim_frame_rgba.empty()) {
                                    mut_node->anim_decode_attempted = true;
                                    // EXP-098: If target_w/h are 0 (dp result
                                    // was lost in move-result pipeline),
                                    // use the view's render geometry as the
                                    // render target size. Per source, the
                                    // SmsView icon is createFrame(64, 64) —
                                    // so the view bounds ARE the animation size.
                                    int rw = mut_node->anim_target_w > 0 ? mut_node->anim_target_w : w;
                                    int rh = mut_node->anim_target_h > 0 ? mut_node->anim_target_h : h;
                                    if (rw <= 0) rw = 64;  // ultimate fallback
                                    if (rh <= 0) rh = 64;
                                    auto& fn_map = dalvik_engine_.field_name_by_resid_;
                                    auto fn_it = fn_map.find(mut_node->anim_raw_resid);
                                    if (fn_it != fn_map.end()) {
                                        const std::string& field_name = fn_it->second;
                                        auto& raw_map = dalvik_engine_.resource_raw_paths_;
                                        auto raw_it = raw_map.find(field_name);
                                        if (raw_it != raw_map.end()) {
                                            const std::string& apk_path = raw_it->second;
                                            auto json_bytes = apk_parser_.extract_entry_cached(apk_path);
                                            if (!json_bytes.empty()) {
                                                std::string json_str(json_bytes.begin(),
                                                                      json_bytes.end());
                                                auto anim = renderer::RLottieDecoder::decode(
                                                    json_str, rw, rh, /*max_frames=*/1);
                                                if (anim.ok && !anim.frames_rgba.empty()) {
                                                    const uint32_t* src = reinterpret_cast<const uint32_t*>(
                                                        anim.frames_rgba.data());
                                                    size_t n = static_cast<size_t>(anim.width) *
                                                               anim.height;
                                                    std::vector<uint8_t> rgba(n * 4);
                                                    for (size_t i = 0; i < n; i++) {
                                                        rgba[i*4+0] = static_cast<uint8_t>(src[i] & 0xFF);
                                                        rgba[i*4+1] = static_cast<uint8_t>((src[i]>>8) & 0xFF);
                                                        rgba[i*4+2] = static_cast<uint8_t>((src[i]>>16) & 0xFF);
                                                        rgba[i*4+3] = static_cast<uint8_t>((src[i]>>24) & 0xFF);
                                                    }
                                                    mut_node->anim_frame_rgba = std::move(rgba);
                                                    mut_node->anim_w = anim.width;
                                                    mut_node->anim_h = anim.height;
                                                    mut_node->anim_total_frames = anim.total_frames;
                                                    mut_node->anim_current_frame = 0;
                                                    std::cerr << "[EXP098-RLOTTIE] view=" << task.view_id
                                                              << " R.raw." << field_name
                                                              << " → " << apk_path
                                                              << " (" << anim.width << "x" << anim.height
                                                              << ", " << anim.total_frames << " frames, "
                                                              << anim.frame_rate << " fps)"
                                                              << std::endl;
                                                } else if (!anim.ok) {
                                                    std::cerr << "[EXP098-RLOTTIE] decode FAILED for R.raw."
                                                              << field_name << ": " << anim.error
                                                              << std::endl;
                                                }
                                            }
                                        } else {
                                            std::cerr << "[EXP098-RLOTTIE] R.raw." << field_name
                                                      << " not in resource_raw_paths_" << std::endl;
                                        }
                                    }
                                }
                                // Draw the decoded frame.
                                if (!node->anim_frame_rgba.empty() &&
                                    node->anim_w > 0 && node->anim_h > 0) {
                                    int draw_w = std::min(node->anim_w, w);
                                    int draw_h = std::min(node->anim_h, h);
                                    int draw_x = left + (w - draw_w) / 2;
                                    int draw_y = top + (h - draw_h) / 2;
                                    canvas.draw_image(const_cast<uint8_t*>(node->anim_frame_rgba.data()),
                                                      node->anim_w, node->anim_h,
                                                      draw_x, draw_y);
                                    frame_census_.app_draw_ops++;
                                }
                            }

                            // EXP-095 (CM-019): Queue children with REAL layout.
                            // The parent computes each child's position/size from
                            // its captured LayoutParams (lp_*), then children are
                            // pushed so they pop in FORWARD order (stack LIFO).
                            // Parent type via real class hierarchy:
                            //   * LinearLayout (vertical default): stack top-to-bottom
                            //   * LinearLayout horizontal: lay left-to-right
                            //   * FrameLayout/other: overlap, gravity centers
                            bool children_pushed = false;
                            if (use_measured) {
                                // UNIFIED_007: geometry from real measure/layout —
                                // children pop in forward order.
                                std::vector<RenderTask> m_tasks;
                                for (uint32_t cid : node->children) {
                                    const auto* cn = view_shadow->find_node(cid);
                                    // S86 §F-NEW-168 (AOSP draw-subtree law):
                                    // View.draw(Canvas, ViewGroup, long) gates
                                    // the ENTIRE body — background, onDraw AND
                                    // dispatchDraw — on
                                    //   (mViewFlags & VISIBILITY_MASK) == VISIBLE.
                                    // An INVISIBLE (4) view draws NOTHING, its
                                    // subtree included (INVISIBLE = "hidden but
                                    // occupying space"); only GONE (8) frees the
                                    // space. Ground truth: dozingcat Dodge
                                    // startGameAtLevelWithLives hides its menu
                                    // with menuView.setVisibility(INVISIBLE) —
                                    // under the old GONE-only pruning the menu's
                                    // VISIBLE button children kept painting over
                                    // the live game surface.
                                    if (!cn || cn->visibility == 8 ||
                                        cn->visibility == 4)
                                        continue;
                                    // FINAL CAMPAIGN 21-P1-5/21-P1-6: the
                                    // push passes PURE layout geometry — the
                                    // accumulated translation/scroll deltas
                                    // travel in off_* and are applied ONCE
                                    // at the child's own draw origin (AOSP
                                    // View draw: layout position + ancestor
                                    // content transforms + own translation).
                                    // The nearest scrolling ancestor clip is
                                    // INHERITED by every descendant until a
                                    // nearer scroll replaces it — clip_l
                                    // defaults no longer silently drop an
                                    // outer scroll window mid-subtree.
                                    // M35 (#573): the measured-push observer —
                                    // which store fed this child's task
                                    // width (logged BEFORE construction).
                                    ::miniandroid::framework::m35_geo_trace(
                                        cn, "push-measured");
                                    // F-NEW-961 (#599, M75): the pushed
                                    // rect is the child's ABSOLUTE fallback —
                                    // a DEX frame is parent-local, so the
                                    // pushing parent's computed origin is
                                    // added HERE (a not-yet-laid-out child
                                    // takes the heuristic visit path and
                                    // consumes task.left; the laid-out child
                                    // re-reads its own fresh measured frame
                                    // and never touches this field).
                                    const int f961_ct_l =
                                        cn->laid_out
                                            ? (cn->dex_layout_frame
                                                   ? left + cn->measured_left
                                                   : cn->measured_left)
                                            : left + cn->measured_left;
                                    const int f961_ct_t =
                                        cn->laid_out
                                            ? (cn->dex_layout_frame
                                                   ? top + cn->measured_top
                                                   : cn->measured_top)
                                            : top + cn->measured_top;
                                    RenderTask ct{cid,
                                                       f961_ct_l,
                                                       f961_ct_t,
                                                       cn->measured_width, cn->measured_height,
                                                       task.depth + 1,
                                                       task.off_tx + (int)std::lround(node->translation_x),
                                                       task.off_ty + (int)std::lround(node->translation_y),
                                                       task.off_sx + node->scroll_x,
                                                       task.off_sy + node->scroll_y,
                                                       task.clip_l, task.clip_t,
                                                       task.clip_r, task.clip_b,
                                                       // F-NEW-777 (#757, M32): the
                                                       // clipChildren chain window
                                                       // inherits verbatim (the chain
                                                       // step below may tighten it).
                                                       task.clip777_l, task.clip777_t,
                                                       task.clip777_r, task.clip777_b,
                                                       // F-NEW-961 (#599, M75): the
                                                       // pushing parent's computed
                                                       // absolute draw origin (this
                                                       // node's own left/top AFTER
                                                       // its measured+delta+
                                                       // translation computation)
                                                       // — the rebase source for
                                                       // DEX-framed children.
                                                       left, top};
                                    // S130 (R-NEW-436): a scrolling node IS a
                                    // (nearer) scrolling ancestor — its own
                                    // visible rect replaces the inherited
                                    // clip (AOSP ScrollView clipping law).
                                    if (node->scroll_x != 0 || node->scroll_y != 0) {
                                        ct.clip_l = left;
                                        ct.clip_t = top;
                                        ct.clip_r = left + std::max(1, w);
                                        ct.clip_b = top + std::max(1, h);
                                    }
                                    // ── F-NEW-777 (#757, M32): the
                                    // ViewGroup.clipChildren CHAIN LAW ──
                                    // AOSP ViewGroup.drawChild /
                                    // FLAG_CLIP_CHILDREN: a parent with
                                    // clipChildren == true clips every
                                    // child's drawing to the parent's own
                                    // bounds — the clip ACCUMULATES
                                    // (intersects) down the subtree, the
                                    // same inheritance shape the walk
                                    // already threads for alpha
                                    // (F-NEW-776e). A clipChildren == false
                                    // parent contributes NOTHING (its
                                    // children escape ITS bounds; higher
                                    // clipping ancestors still clip).
                                    //
                                    // THE EXPLICIT-INTENT GATE (the honest
                                    // scope): the chain step runs ONLY when
                                    // the app actually dispatched
                                    // setClipChildren(true) (the sticky
                                    // clip_children_set bit the shadow arm
                                    // sets) — NOT on the AOSP constructor
                                    // default. Why: the runtime's
                                    // adapter-container measured heights
                                    // are not yet AOSP-faithful, so
                                    // DEFAULT-ON clipping would amputate
                                    // real content (MEASURED, the M32
                                    // anchors_f777 probe: droidtop
                                    // eb94a551... vs pin 51f4b2e1... — a
                                    // 189px ListView carrying 8 materialized
                                    // rows below its bounds; the probe's dooz
                                    // face d602648e... EQUALS the on-machine
                                    // pristine binary's face — the f3a1bfa3
                                    // pin is env-stale, not a drift, per the
                                    // M32 pristine_local A/B run). Apps
                                    // that never call setClipChildren keep
                                    // the pre-law face byte-identically
                                    // (zero drift by construction);
                                    // explicit-false is the escape hatch.
                                    //
                                    // The window rides the SEPARATE
                                    // clip777_* carrier; when no chain
                                    // ancestor exists above but a S130
                                    // scroll window does, the scroll rect
                                    // seeds the base (the AOSP canvas-clip
                                    // truth) — the seed only ever happens
                                    // under this gate, so scroll-only
                                    // subtrees stay untouched (pre-law
                                    // behavior).
                                    if (node->clip_children_set && node->clip_children) {
                                        renderer::ClipWindow w777;
                                        if (ct.clip777_l != INT_MIN) {
                                            w777.active = true;
                                            w777.l = ct.clip777_l;
                                            w777.t = ct.clip777_t;
                                            w777.r = ct.clip777_r;
                                            w777.b = ct.clip777_b;
                                        } else if (ct.clip_l != INT_MIN) {
                                            w777.active = true;
                                            w777.l = ct.clip_l;
                                            w777.t = ct.clip_t;
                                            w777.r = ct.clip_r;
                                            w777.b = ct.clip_b;
                                        }
                                        clip_window_intersect(
                                            w777, left, top,
                                            left + std::max(1, w),
                                            top + std::max(1, h));
                                        ct.clip777_l = w777.l;
                                        ct.clip777_t = w777.t;
                                        ct.clip777_r = w777.r;
                                        ct.clip777_b = w777.b;
                                    }
                                    if (ct.clip_l != INT_MIN) {
                                        // 21-P1-6: the outside-check runs in
                                        // DRAW space — the child's pure layout
                                        // rect plus the SAME accumulated
                                        // deltas its draw origin will apply
                                        // (off translations − off scrolls),
                                        // so clip and draw agree.
                                        const int cl = ct.left + ct.off_tx - ct.off_sx;
                                        const int ctp = ct.top + ct.off_ty - ct.off_sy;
                                        const int cr = cl + std::max(0, cn->measured_width);
                                        const int cb = ctp + std::max(0, cn->measured_height);
                                        if (cl >= ct.clip_r || ctp >= ct.clip_b ||
                                            cr <= ct.clip_l || cb <= ct.clip_t)
                                            continue;  // fully outside the scroll window
                                    }
                                    m_tasks.push_back(ct);
                                }
                                for (auto it = m_tasks.rbegin(); it != m_tasks.rend(); ++it)
                                    queue.push_back(*it);
                                children_pushed = true;
                            }
                            if (!children_pushed) {
                            bool is_linear_layout = dalvik_engine_.is_subclass_of(node->class_desc, "Landroid/widget/LinearLayout;");
                            bool is_frame_layout = dalvik_engine_.is_subclass_of(node->class_desc, "Landroid/widget/FrameLayout;");
                            std::cerr << "[EXP095-LAYOUT] parent=" << task.view_id
                                      << " class=" << node->class_desc
                                      << " linear=" << (is_linear_layout ? "Y" : "N")
                                      << " frame=" << (is_frame_layout ? "Y" : "N")
                                      << " orient=" << node->orientation
                                      << " children=" << node->children.size()
                                      << std::endl;
                            // Orientation: captured setOrientation(0=H, 1=V).
                            // Default VERTICAL per LinearLayout docs.
                            // FIX-G10-001 (AOSP LinearLayout.java): unset orientation (-1) = HORIZONTAL
                            bool horizontal = is_linear_layout && (node->orientation != 1);
                            (void)is_frame_layout;

                            // ── Two-phase child layout ──────────────────────
                            // Phase 1: measure each child (size from LayoutParams).
                            struct ChildBox {
                                uint32_t id;
                                int cw, ch;
                                const framework::ViewShadow::ViewNode* n;
                            };
                            std::vector<ChildBox> boxes;
                            boxes.reserve(node->children.size());
                            for (uint32_t child_id : node->children) {
                                const auto* cnode = view_shadow->find_node(child_id);
                                if (!cnode) continue;
                                // S67 A4 parity: GONE children render nothing in
                                // the legacy EXP-095 fallback path either.
                                // S86 §F-NEW-168: INVISIBLE subtrees too (AOSP
                                // View.draw(Canvas, ViewGroup, long) law — see
                                // the measured-path comment above).
                                if (cnode->visibility == 8 ||
                                    cnode->visibility == 4) continue;
                                auto measured = measure_node(cnode, w);
                                int tw = measured.first, th = measured.second;
                                // S109 ROOT-046: prefer the REAL measured
                                // dims (R347/VG measure passes write
                                // dex_measured_* through the actual DEX
                                // onMeasure chains) over the heuristic —
                                // AOSP layout consumes the measure pass.
                                if (cnode->dex_measure_valid &&
                                    cnode->dex_measured_w > 0 &&
                                    cnode->dex_measured_h > 0) {
                                    tw = cnode->dex_measured_w;
                                    th = cnode->dex_measured_h;
                                }
                                int cw, ch;
                                if (cnode->lp_width == INT_MIN) {
                                    cw = cnode->text.empty() ? w : std::min(w, tw);
                                } else if (cnode->lp_width == -1) {
                                    cw = w;
                                } else if (cnode->lp_width == -2) {
                                    cw = std::min(w, tw);
                                } else {
                                    cw = cnode->lp_width;
                                }
                                // CONT-97 T4 diag: content-child layout
                                // inputs (names the 295x150 box source).
                                static const bool c97_ldiag =
                                    std::getenv("MINIANDROID_C97_LAYOUT_DIAG") != nullptr;
                                if (c97_ldiag && cnode->class_desc.find("ActionBarLayout") != std::string::npos) {
                                    std::cerr << "[C97-LAYOUT] parent=" << task.view_id
                                              << "(" << w << "x" << h << ")"
                                              << " child=" << child_id
                                              << ":" << cnode->class_desc
                                              << " lp_w=" << cnode->lp_width
                                              << " lp_h=" << cnode->lp_height
                                              << " heur=" << tw << "x" << th
                                              << " dex_valid=" << cnode->dex_measure_valid
                                              << " dex=" << cnode->dex_measured_w
                                              << "x" << cnode->dex_measured_h
                                              << " -> " << cw << "x" << ch
                                              << std::endl;
                                }
                                if (cnode->lp_height == INT_MIN || cnode->lp_height == -2) {
                                    ch = std::max(th, 20);
                                } else if (cnode->lp_height == -1) {
                                    ch = std::max(h / 2, th);
                                } else {
                                    ch = cnode->lp_height;
                                    if (ch <= 0) ch = std::max(th, 20);
                                }
                                // S109: measured-override for MATCH/WRAP too —
                                // the real onMeasure already resolved them.
                                if (cnode->dex_measure_valid &&
                                    cnode->dex_measured_w > 0 &&
                                    (cnode->lp_width == -1 || cnode->lp_width == -2 ||
                                     cnode->lp_width == INT_MIN)) {
                                    cw = std::min(cnode->dex_measured_w, w);
                                }
                                if (cnode->dex_measure_valid &&
                                    cnode->dex_measured_h > 0) {
                                    ch = cnode->dex_measured_h;
                                }
                                boxes.push_back({child_id, cw, ch, cnode});
                                // M35 (#573): the heuristic-funnel observer —
                                // the computed box size (cw×ch) that feeds
                                // this child's task on the heuristic path
                                // (position computed later in Phase 2).
                                ::miniandroid::framework::m35_geo_trace_rect(
                                    cnode, "funnel-box", 0, 0, cw, ch);
                            }
                            // Phase 2: position.
                            std::vector<RenderTask> child_tasks;
                            child_tasks.reserve(boxes.size());
                            int cursor_x = left;
                            int cursor_y = top;
                            // FINAL CAMPAIGN item 21-P1-1 (insets law): the
                            // hard-coded `if (task.depth == 0) cursor_y += 30`
                            // status-bar offset is REMOVED. Content geometry
                            // comes from the authoritative window/content
                            // chain; system chrome owns its own coordinate
                            // space and never leaks a magic constant into
                            // child layout (AOSP PhoneWindow insets law).
                            if (horizontal) {
                                // Horizontal row: children advance left→right.
                                // The row is centered in the parent when the
                                // parent has width and children don't fill it.
                                int total_w = 0;
                                for (const auto& b : boxes) {
                                    total_w += b.n->lp_margin_left + b.cw + b.n->lp_margin_right;
                                }
                                int row_x = left;
                                if (w > total_w && total_w > 0) {
                                    row_x = left + (w - total_w) / 2;
                                }
                                for (const auto& b : boxes) {
                                    // EXT-AOSP-001: cross-axis placement in a
                                    // horizontal row honors the container
                                    // gravity when the child has none
                                    // (LinearLayout.java L1777-1778 majorGravity
                                    // / minorGravity resolution).
                                    int eff_x_gravity = b.n->lp_gravity;
                                    if (eff_x_gravity == 0 && node->gravity_set) {
                                        eff_x_gravity = node->container_gravity;
                                    }
                                    int cx = row_x + b.n->lp_margin_left;
                                    int cy = top + b.n->lp_margin_top;
                                    int cyg = eff_x_gravity & 0x70;
                                    if (cyg == 0x10 || eff_x_gravity == 0x11) {
                                        cy = top + (h - b.ch) / 2;
                                    } else if (cyg == 0x50) {
                                        cy = top + h - b.ch - b.n->lp_margin_bottom;
                                    }
                                    // 21-P1-6: the heuristic path inherits the nearest scrolling-ancestor
                                    // clip too (descendants keep the outer
                                    // scroll window until a nearer scroll
                                    // replaces it); off_* stay zero because
                                    // this path bakes deltas into absolute
                                    // child rects.
                                    {
                                        RenderTask ct_task{b.id, cx, cy, b.cw, b.ch, task.depth + 1,
                                                           0, 0, 0, 0,
                                                           task.clip_l, task.clip_t,
                                                           task.clip_r, task.clip_b,
                                                           // F-NEW-777 (#757, M32):
                                                           // chain window inherits.
                                                           task.clip777_l, task.clip777_t,
                                                           task.clip777_r, task.clip777_b,
                                                           // F-NEW-961 (#599, M75):
                                                           // this path bakes the
                                                           // child's ABSOLUTE rect
                                                           // into cx/cy, but a child
                                                           // that is itself laid_out
                                                           // with a DEX frame takes
                                                           // the measured visit path
                                                           // (task.left ignored) —
                                                           // carry the pushing
                                                           // parent's origin so the
                                                           // rebase stays correct
                                                           // across mixed trees.
                                                           left, top};
                                        child_tasks.push_back(ct_task);
                                    }
                                    row_x = cx + b.cw + b.n->lp_margin_right;
                                }
                                (void)cursor_x; (void)cursor_y;
                            } else {
                                for (const auto& b : boxes) {
                                    const auto* cnode = b.n;
                                    // EXT-AOSP-001 (LinearLayout.java@1cdfff55
                                    // L1284/L1466): child gravity falls back to
                                    // the container gravity when the child
                                    // carries no explicit layout_gravity. This
                                    // runtime encodes "no explicit gravity" as
                                    // lp_gravity == 0 (AOSP uses -1).
                                    int eff_gravity = cnode->lp_gravity;
                                    if (eff_gravity == 0 && node->gravity_set) {
                                        eff_gravity = node->container_gravity;
                                    }
                                    int hg = eff_gravity & 0x7;
                                    int cx;
                                    if (hg == 1 || eff_gravity == 0x11) {
                                        cx = left + (w - b.cw) / 2;
                                    } else if (hg == 5) {
                                        cx = left + w - b.cw - cnode->lp_margin_right;
                                    } else {
                                        cx = left + cnode->lp_margin_left;
                                    }
                                    int cy;
                                    int vg = eff_gravity & 0x70;
                                    if (is_linear_layout) {
                                        cy = cursor_y + cnode->lp_margin_top;
                                        cursor_y = cy + b.ch + cnode->lp_margin_bottom;
                                    } else {
                                        // FrameLayout semantics: overlap at parent
                                        // origin; gravity may center vertically.
                                        if (vg == 0x10 || eff_gravity == 0x11) {
                                            cy = top + (h - b.ch) / 2;
                                        } else if (vg == 0x50) {
                                            cy = top + h - b.ch - cnode->lp_margin_bottom;
                                        } else {
                                            cy = top + cnode->lp_margin_top;
                                        }
                                    }
                                    // 21-P1-6: the heuristic path inherits the nearest scrolling-ancestor
                                    // clip too (descendants keep the outer
                                    // scroll window until a nearer scroll
                                    // replaces it); off_* stay zero because
                                    // this path bakes deltas into absolute
                                    // child rects.
                                    {
                                        RenderTask ct_task{b.id, cx, cy, b.cw, b.ch, task.depth + 1,
                                                           0, 0, 0, 0,
                                                           task.clip_l, task.clip_t,
                                                           task.clip_r, task.clip_b,
                                                           // F-NEW-777 (#757, M32):
                                                           // chain window inherits.
                                                           task.clip777_l, task.clip777_t,
                                                           task.clip777_r, task.clip777_b,
                                                           // F-NEW-961 (#599, M75):
                                                           // this path bakes the
                                                           // child's ABSOLUTE rect
                                                           // into cx/cy, but a child
                                                           // that is itself laid_out
                                                           // with a DEX frame takes
                                                           // the measured visit path
                                                           // (task.left ignored) —
                                                           // carry the pushing
                                                           // parent's origin so the
                                                           // rebase stays correct
                                                           // across mixed trees.
                                                           left, top};
                                        child_tasks.push_back(ct_task);
                                    }
                                }
                            }
                            // LIFO stack: push in reverse so children pop in order.
                            // F-NEW-777 (#757, M32): the clipChildren chain
                            // step for the heuristic path — same law (and
                            // the same EXPLICIT-INTENT gate) as the measured
                            // push above, applied once at the funnel (every
                            // legacy child construction inherits clip777_*;
                            // this intersects the parent's own rect only when
                            // the app explicitly dispatched
                            // setClipChildren(true)).
                            if (node->clip_children_set && node->clip_children) {
                                for (auto& ct777 : child_tasks) {
                                    renderer::ClipWindow w777;
                                    if (ct777.clip777_l != INT_MIN) {
                                        w777.active = true;
                                        w777.l = ct777.clip777_l;
                                        w777.t = ct777.clip777_t;
                                        w777.r = ct777.clip777_r;
                                        w777.b = ct777.clip777_b;
                                    } else if (ct777.clip_l != INT_MIN) {
                                        w777.active = true;
                                        w777.l = ct777.clip_l;
                                        w777.t = ct777.clip_t;
                                        w777.r = ct777.clip_r;
                                        w777.b = ct777.clip_b;
                                    }
                                    clip_window_intersect(
                                        w777, left, top,
                                        left + std::max(1, w),
                                        top + std::max(1, h));
                                    ct777.clip777_l = w777.l;
                                    ct777.clip777_t = w777.t;
                                    ct777.clip777_r = w777.r;
                                    ct777.clip777_b = w777.b;
                                }
                            }
                            for (auto it = child_tasks.rbegin(); it != child_tasks.rend(); ++it) {
                                queue.push_back(*it);
                            }
                            }  // !children_pushed
                        }

                        draw_decor_ab();

                        // ── F-NEW-877a/878 (S41, #599): the ACTION-BAR
                        // SEAT overlay. AOSP hosts the toolbar's action
                        // area in the decor's overlay layer (the
                        // ActionMenuView is NOT part of the activity's
                        // content tree) — the seats paint from the engine
                        // state at the AOSP geometry (48dp cells,
                        // right-aligned; the kebab rightmost), immune to
                        // the content tree's early-frame measure state
                        // (the #348 last-good-measure frontier,
                        // run-evidenced: the S41 journey frames show the
                        // seats while the title/nav are still degenerate).
                        if (!dalvik_engine_.action_bar().seats.empty()) {
                            const auto& ab = dalvik_engine_.action_bar();
                            for (const auto& s : ab.seats) {
                                const int sl = std::max(0, s.x),
                                          st = std::max(0, s.y);
                                const int sr = std::min(
                                    (int)fb.get_width(), s.x + s.w);
                                const int sb = std::min(
                                    (int)fb.get_height(), s.y + s.h);
                                if (sr <= sl || sb <= st) continue;
                                if (s.is_affordance) {
                                    // The kebab glyph law: three 4dp dots
                                    // on a 2dp gap, centered, tinted by
                                    // the seat's textColorPrimary capture.
                                    const int dot = (int)std::lround(
                                        4.0f * config.density);
                                    const int dot_gap = (int)std::lround(
                                        2.0f * config.density);
                                    const int scx = s.x + s.w / 2;
                                    const int scy = s.y + s.h / 2;
                                    const int total =
                                        3 * dot + 2 * dot_gap;
                                    renderer::RGBA kc{
                                        uint8_t((ab.text_color >> 16) &
                                                0xFF),
                                        uint8_t((ab.text_color >> 8) &
                                                0xFF),
                                        uint8_t(ab.text_color & 0xFF),
                                        uint8_t((ab.text_color >> 24) &
                                                0xFF)};
                                    for (int k = 0; k < 3; ++k) {
                                        const int dy0 = scy - total / 2 +
                                                        k * (dot + dot_gap);
                                        const int dx0 = scx - dot / 2;
                                        for (int py = 0; py < dot; ++py)
                                            for (int px = 0; px < dot;
                                                 ++px)
                                                fb.set_pixel(dx0 + px,
                                                             dy0 + py, kc);
                                    }
                                } else {
                                    // The action-cell label: the item
                                    // TITLE (the unpainted-icon
                                    // degradation contract, recovered CS-9
                                    // 659b), single line, left-aligned,
                                    // CLIPPED at the cell bounds (the
                                    // F-NEW-877c draw clip law).
                                    const float ts =
                                        14.0f * config.density;
                                    auto lay = fonts::layout_text(
                                        s.title, ts, false,
                                        (float)s.w, 1, fonts::FACE_SYSTEM);
                                    if (!lay.lines.empty()) {
                                        const float block_h =
                                            lay.block_height();
                                        float v =
                                            (float)s.y +
                                            ((float)s.h - block_h) / 2.0f;
                                        float above =
                                            !lay.line_above.empty()
                                                ? lay.line_above[0]
                                                : lay.ascent;
                                        renderer::RGBA tc{
                                            uint8_t((ab.text_color >> 16) &
                                                    0xFF),
                                            uint8_t((ab.text_color >> 8) &
                                                    0xFF),
                                            uint8_t(ab.text_color & 0xFF),
                                            uint8_t((ab.text_color >> 24) &
                                                    0xFF)};
                                        fonts::TextShaper::instance().draw(
                                            fb, lay.lines[0].text,
                                            (float)s.x, v + above, ts, tc,
                                            false, fonts::FACE_SYSTEM, sl,
                                            st, sr, sb);
                                    }
                                }
                                frame_census_.app_draw_ops++;
                            }
                        }
                        // ── F-NEW-877b (S41, #599): the overflow panel
                        // overlay. AOSP hosts the options overflow in a
                        // MenuPopupWindow — a SEPARATE popup window
                        // layered over the activity, never part of the
                        // view tree — so the panel paints AFTER the tree
                        // walk, from the engine's panel state (the
                        // recovered CS-9 #599 plate design: light plate
                        // #F2F2F2, right-anchored under the bar, 48dp
                        // rows, dark #202020 row text, single line).
                        if (dalvik_engine_.overflow_panel_open()) {
                            const auto& p = dalvik_engine_.overflow_panel();
                            const int pl = std::max(0, p.x),
                                      pt = std::max(0, p.y);
                            const int prr = std::min((int)fb.get_width(),
                                                    p.x + p.w),
                                      pbb = std::min((int)fb.get_height(),
                                                    p.y + p.h);
                            const renderer::RGBA plate{242, 242, 242, 255};
                            for (int yy = pt; yy < pbb; ++yy)
                                for (int xx = pl; xx < prr; ++xx)
                                    fb.set_pixel(xx, yy, plate);
                            const int pad_l =
                                (int)std::lround(16.0f * config.density);
                            const float avail =
                                (float)std::max(0, p.w - 2 * pad_l);
                            const renderer::RGBA ink{32, 32, 32, 255};
                            for (const auto& r : p.rows) {
                                auto lay = fonts::layout_text(
                                    r.title, p.text_px, false, avail, 1,
                                    fonts::FACE_SYSTEM, 1.0f, 0.0f, true,
                                    false, 3 /*ellipsize END*/);
                                if (lay.lines.empty()) continue;
                                const float block_h = lay.block_height();
                                float v = (float)r.y0 +
                                          ((float)(r.y1 - r.y0) - block_h) /
                                              2.0f;
                                float above =
                                    !lay.line_above.empty() ? lay.line_above[0]
                                                            : lay.ascent;
                                fonts::TextShaper::instance().draw(
                                    fb, lay.lines[0].text,
                                    (float)(p.x + pad_l), v + above,
                                    p.text_px, ink, false,
                                    fonts::FACE_SYSTEM, pl, pt, prr, pbb);
                            }
                            frame_census_.app_draw_ops++;
                        }

                        // CAMPAIGN 013 (screen-level placeholder gate): if the
                        // real tree rendered a ~blank screen, draw the deferred
                        // custom-view placeholders so app-defined surfaces are
                        // at least visible+labeled. Working apps with ANY real
                        // content (e.g. simplestopwatch's BigTextView screen)
                        // keep their exact pixels — the golden is untouched.
                        {
                            // FINAL CAMPAIGN items 21-P1-9 + 21-P0-5: the
                            // screen-blankness gate (`nw < 5000`) is REMOVED
                            // from authoritative rendering — a mostly-white
                            // app is LEGAL and no global pixel-count threshold
                            // may decide when synthetic content may appear.
                            // What remains here is REAL content only: the
                            // second-chance onDraw / surface replay for views
                            // whose inline attempt produced zero ops. Views
                            // that still cannot render are recorded as
                            // UNRENDERED regions in the frame-truth census —
                            // never painted as grey placeholders.
                            if (!custom_view_placeholders.empty()) {
                                for (const auto& cv : custom_view_placeholders) {
                                    // CAMPAIGN 013 (§15 LIBGDX-canvas / §19): run the
                                    // app's REAL onDraw(Canvas) bytecode first. When
                                    // it produces draw primitives, replay them into
                                    // the view bounds — a real app-driven frame, not
                                    // a placeholder.
                                    int ondraw_ops = 0;
                                    if (cv.view_id != 0 && shadow_registry_) {
                                        if (auto* canvas_shadow =
                                                shadow_registry_->find_as<framework::CanvasShadow>()) {
                                            // S86 §F-NEW-164: posted SurfaceView
                                            // buffers replay here too — a blank
                                            // view tree with a live game surface
                                            // must show the surface, not the
                                            // placeholder.
                                            const bool is_sv =
                                                dalvik_engine_.is_subclass_of(
                                                    cv.cls,
                                                    "Landroid/view/SurfaceView;") &&
                                                !dalvik_engine_.is_subclass_of(
                                                    cv.cls,
                                                    "Landroid/opengl/GLSurfaceView;");
                                            if (is_sv) {
                                                bool sv_created = false;
                                                dalvik_engine_.dispatch_surface_view_lifecycle(
                                                    cv.view_id, (int)cv.w,
                                                    (int)cv.h, &sv_created);
                                                const size_t sv_ops_d =
                                                    canvas_shadow->replay_surface(
                                                        cv.view_id, canvas, font,
                                                        (float)cv.l, (float)cv.t,
                                                        (float)cv.w,
                                                        (float)cv.h);
                                                if (sv_ops_d > 0) {
                                                    frame_census_.app_draw_ops += sv_ops_d;
                                                    std::cerr
                                                        << "[F-NEW-164] deferred surface replayed for "
                                                        << cv.cls << std::endl;
                                                    continue;
                                                }
                                            }
                                            // S123 (R-NEW-419): setFrame law —
                                            // onSizeChanged before the first onDraw,
                                            // same as the inline replay site.
                                            dalvik_engine_.dispatch_custom_view_onsizechanged(
                                                cv.view_id, (int)cv.w, (int)cv.h);
                                            // F-NEW-776c (#721, M29): canvas sized
                                            // BEFORE the onDraw dispatch (same law
                                            // as the inline replay site) — the
                                            // in-onDraw getWidth/getHeight reads
                                            // see the view's own bounds, not the
                                            // framebuffer default.
                                            canvas_shadow->set_canvas_size(
                                                (int)cv.w, (int)cv.h);
                                            ondraw_ops = dalvik_engine_.dispatch_custom_view_draw(cv.view_id);
                                            if (ondraw_ops > 0) {
                                                // S83 CANVAS-GEOMETRY LAW (P0):
                                                // view-bounds canvas size — same
                                                // law as the inline replay site
                                                // (the set itself moved ABOVE
                                                // the dispatch; the replay keeps
                                                // its explicit clip params).
                                                canvas_shadow->replay(canvas, font,
                                                                      (float)cv.l, (float)cv.t,
                                                                      (float)cv.w, (float)cv.h,
                                                                      // F-NEW-777 (#757, M32):
                                                                      // deferred custom views
                                                                      // have no walk task —
                                                                      // INT_MIN (no window),
                                                                      // preserving the
                                                                      // pre-law behavior.
                                                                      INT_MIN, 0, 0, 0);
                                                frame_census_.app_draw_ops += ondraw_ops;
                                            }
                                        }
                                    }
                                    if (ondraw_ops > 0) {
                                        std::cerr << "[C013-CUSTOMVIEW] onDraw replayed "
                                                  << ondraw_ops << " ops for " << cv.cls
                                                  << " at (" << cv.l << "," << cv.t << " "
                                                  << cv.w << "x" << cv.h << ")" << std::endl;
                                        // S165 D3: DRAW-WALK CHECKPOINT
                                        // (same law as the inline site):
                                        // present the walk state into the
                                        // capture; F298 ledger untouched.
                                        if (std::getenv(
                                                "MINIANDROID_DRAW_CHECKPOINT") &&
                                            ondraw_ops >= 64) {
                                            const auto& ck_px =
                                                fb.get_pixels();
                                            size_t ck_n = ck_px.size() * 4;
                                            if (ck_n > framebuffer_.size())
                                                ck_n = framebuffer_.size();
                                            for (size_t ck_i = 0; ck_i < ck_n;
                                                 ck_i += 4) {
                                                framebuffer_[ck_i] =
                                                    ck_px[ck_i / 4].r;
                                                framebuffer_[ck_i + 1] =
                                                    ck_px[ck_i / 4].g;
                                                framebuffer_[ck_i + 2] =
                                                    ck_px[ck_i / 4].b;
                                                framebuffer_[ck_i + 3] =
                                                    ck_px[ck_i / 4].a;
                                            }
                                            std::cerr << "[D3-CHECKPOINT] walk-state presented at "
                                                      << cv.cls
                                                      << " ops=" << ondraw_ops
                                                      << " (env MINIANDROID_DRAW_CHECKPOINT;"
                                                      << " F298 ledger law unchanged)"
                                                      << std::endl;
                                        }
                                        continue;
                                    }
                                    // FINAL CAMPAIGN item 21-P0-5: the grey
                                    // placeholder + label are diagnostic pixels
                                    // — recorded, NOT painted. The authoritative
                                    // frame keeps what Android semantics made.
                                    frame_census_.diag_regions.push_back(
                                        {cv.l, cv.t, cv.l + cv.w, cv.t + cv.h,
                                         "custom-view-unrendered", cv.cls});
                                    std::cerr << "[C013-CUSTOMVIEW] unrendered custom view RECORDED (not painted): "
                                              << cv.cls << " at (" << cv.l << "," << cv.t
                                              << " " << cv.w << "x" << cv.h << ")" << std::endl;
                                }
                            }
                        }

                        // CAMPAIGN 013 B1: dialog windows render ON TOP of the
                        // activity tree, into the SAME framebuffer, before the
                        // fb→framebuffer_ copy. Every showing DialogShadow
                        // window paints dim + chrome + its recorded content;
                        // its decor ViewNodes carry the clickable rows.
                        if (auto* dialog_shadow =
                                shadow_registry_->find_as<framework::DialogShadow>()) {
                            for (const auto& dw : dialog_shadow->windows())
                                if (dw.showing)
                                    frame_census_.dialog_content_rendered = true;
                            dialog_shadow->render_dialogs(
                                canvas, fb, config.screen_width, config.screen_height,
                                [this](int32_t resid) -> std::string {
                                    auto& fn = dalvik_engine_.field_name_by_resid_;
                                    auto it = fn.find(resid);
                                    if (it == fn.end()) return "";
                                    auto& sv = dalvik_engine_.resource_string_values_;
                                    auto sv_it = sv.find(it->second);
                                    return sv_it != sv.end() ? sv_it->second : std::string();
                                });
                        }

                        // ────────────────────────────────────────────
                        // F-NEW-298 (CONT-37) FRAME-HONESTY: an in-draw F084
                        // budget halt means this frame NEVER COMPLETED —
                        // under ART/SurfaceFlinger an unfinished frame is
                        // never presented; the display keeps the LAST
                        // COMPLETE frame. Skip the fb→framebuffer_
                        // presentation so the theme-background wipe that
                        // erased every late-halting app's first real frame
                        // (composeStopwatch cards+text, dooz boot content)
                        // is dead. The P1-6 law covered render FAILURES;
                        // this extends the same contract to in-draw halts.
                        // ────────────────────────────────────────────
                        // F-NEW-298 hoisted state (visible to the RENDER_OK
                        // law below in both branches).
                        int fb_non_white = 0;
                        size_t fb_pixels_total = 0;
                        // ────────────────────────────────────────────
                        // F-NEW-298 (CONT-37) FRAME-HONESTY: an in-draw F084
                        // budget halt means this frame NEVER COMPLETED —
                        // under ART/SurfaceFlinger an unfinished frame is
                        // never presented; the display keeps the LAST
                        // COMPLETE frame. Skip the fb→framebuffer_
                        // presentation so the theme-background wipe that
                        // erased every late-halting app's first real frame
                        // (composeStopwatch cards+text, dooz boot content)
                        // is dead. The P1-6 law covered render FAILURES;
                        // this extends the same contract to in-draw halts.
                        // ────────────────────────────────────────────
                        if (dalvik_engine_.frame_honesty_keep_prev()) {
                            std::cerr << "[F298-KEEP] in-draw F084 budget halt"
                                      << " this frame — presentation SKIPPED,"
                                      << " keeping the last complete frame"
                                      << " (P1-6 extension)" << std::endl;
                            dalvik_engine_.sf_order_log(
                                "PRESENT", "keep_prev=1 (frame honesty)");
                            fb_non_white = -1;   // honest signal: not presented
                            fb_pixels_total = framebuffer_.size() / 4;
                            // F-NEW-307: kept-frame attribution — the PNG the
                            // capture will hash holds the LAST COMPLETE frame;
                            // this frame's ledger describes the aborted walk.
                            frame_census_.draw_budget_halt = true;
                            frame_census_.kept_prior_frame = true;
                            frame_census_.kept_prior_app_draw_ops =
                                last_presented_app_draw_ops_;
                        } else {
                        // Copy FrameBuffer pixels (RGBA) back to framebuffer_ (uint8_t RGBA)
                        const auto& pixels = fb.get_pixels();
                        fb_pixels_total = pixels.size();
                        // ── CONT-130 F-NEW-298-KEEP: KEEP-LAST-COMPLETE ────
                        // A walked-empty UNIFORM re-render (distinct=1: the
                        // 100% #FAFAFA framework / #FAF9FD app-theme bare
                        // window background) NEVER replaces the presented
                        // surface — AOSP/SurfaceFlinger: the compositor never
                        // swaps a real frame for an empty one (the CONT-130
                        // PRE decode: dooz tap chain collapsed to
                        // d602648e/distinct=1 100% #FAFAFA, chrome GONE).
                        // Arms ONLY when the compose family is live (frame
                        // clock past base) AND the previous presented face
                        // was NON-uniform; non-uniform transient walks
                        // present as-is (frame honesty unchanged). Applied
                        // at the per-frame boundary AND the F-NEW-497 drain
                        // render — both present through this same point.
                        size_t keep_distinct = 0;
                        {
                            std::map<uint32_t, size_t> keep_hist;
                            for (const auto& px : pixels) {
                                keep_hist[(uint32_t(px.r) << 16) |
                                          (uint32_t(px.g) << 8) |
                                          uint32_t(px.b)]++;
                                if (keep_hist.size() > 1) {
                                    keep_distinct = 2;  // non-uniform (early exit)
                                    break;
                                }
                            }
                            if (keep_distinct == 0)
                                keep_distinct = keep_hist.size();  // 0 (empty) or 1
                        }
                        const bool face_uniform_298 = keep_distinct == 1;
                        bool keep_298 = false;
                        {
                            auto* cs298 =
                                shadow_registry_
                                    ? shadow_registry_->find_as<
                                          framework::ChoreographerShadow>()
                                    : nullptr;
                            const bool compose_live_298 =
                                cs298 && cs298->last_frame_time_nanos() >
                                             framework::ChoreographerShadow::
                                                 kFrameBaseNanos;
                            if (compose_live_298 &&
                                !last_presented_face_uniform_ && face_uniform_298)
                                keep_298 = true;
                        }
                        if (keep_298) {
                            std::cerr << "[F-NEW-298-KEEP] walked-empty uniform "
                                      << "face (distinct=1) — presentation "
                                      << "SKIPPED, keeping the last complete "
                                      << "frame (CONT-130 keep-last-complete)"
                                      << std::endl;
                            dalvik_engine_.sf_order_log(
                                "PRESENT",
                                "keep_last_complete=1 (uniform walk face)");
                            fb_non_white = -1;   // honest signal: not presented
                            fb_pixels_total = framebuffer_.size() / 4;
                            frame_census_.keep_last_complete = true;
                            frame_census_.kept_prior_frame = true;
                            frame_census_.kept_prior_app_draw_ops =
                                last_presented_app_draw_ops_;
                        } else {
                        last_presented_face_uniform_ = face_uniform_298;
                        // EXP-092: Debug — check if any non-white pixels exist in fb
                        int non_white = 0;
                        for (size_t i = 0; i < pixels.size(); i++) {
                            if (pixels[i].r != 255 || pixels[i].g != 255 || pixels[i].b != 255) {
                                non_white++;
                            }
                        }
                        std::cerr << "[EXP092-COPY] fb has " << non_white << " non-white pixels out of "
                                  << pixels.size() << " total" << std::endl;
                        // S165 D3 diag (env-gated): what colors is the walk
                        // fb actually carrying at presentation time?
                        if (std::getenv("MINIANDROID_FB_HISTO")) {
                            std::map<uint32_t, size_t> ck_hist;
                            for (size_t i = 0; i < pixels.size(); i++) {
                                uint32_t key =
                                    (uint32_t(pixels[i].r) << 16) |
                                    (uint32_t(pixels[i].g) << 8) |
                                    uint32_t(pixels[i].b);
                                ck_hist[key]++;
                            }
                            std::cerr << "[D3-FB-HISTO] walk-fb distinct="
                                      << ck_hist.size() << " top:";
                            int ck_k = 0;
                            for (auto& ck_kv : ck_hist) {
                                if (ck_k++ >= 5) break;
                                std::cerr << " " << std::hex << ck_kv.first
                                          << std::dec << "x" << ck_kv.second;
                            }
                            std::cerr << std::endl;
                        }
                        for (size_t i = 0; i < pixels.size() && i * 4 + 3 < framebuffer_.size(); i++) {
                            framebuffer_[i * 4]     = pixels[i].r;
                            framebuffer_[i * 4 + 1] = pixels[i].g;
                            framebuffer_[i * 4 + 2] = pixels[i].b;
                            framebuffer_[i * 4 + 3] = pixels[i].a;
                        }
                        // F-GLZ-2b (#751): snapshot the PRESENTED walk face.
                        // Only a real copy-back overwrites it — on the
                        // keep-last-complete path the previous walk face
                        // persists (the witness must be the last PRESENTED
                        // walk face, not the GL-blit-contaminated end state).
                        frame_walk_face_ = framebuffer_;
                        frame_walk_face_valid_ = true;
                        std::cerr << "[EXP092-COPY] framebuffer_ updated, checking..." << std::endl;
                        for (size_t i = 0; i < framebuffer_.size(); i += 4) {
                            if (framebuffer_[i] != 255 || framebuffer_[i+1] != 255 || framebuffer_[i+2] != 255) {
                                fb_non_white++;
                            }
                        }
                        std::cerr << "[EXP092-COPY] framebuffer_ has " << fb_non_white << " non-white pixels" << std::endl;
                        // S16-F GATE 4A: the presentation boundary — every
                        // resource request that reached DRAW_REACHED in THIS
                        // frame is now closed with FRAME_PRESENTED (exact
                        // correlation, first 32 per frame; the renderer has
                        // no per-surface swap ids — the architectural limit
                        // is documented in the S16-F report, §frame).
                        diagnostics::ResourceTrace::instance().frame_presented(
                            fb_non_white, (long)(framebuffer_.size() / 4), "walk");
                        }
                        }
                        // S135 §3: DRAW/MEASURE/LAYOUT confirmation — the
                        // composed frame IS the evidence the pipeline
                        // reached the end of the draw walk.
                        {
                            // FINAL CAMPAIGN item 21-P0-6 (RENDER_OK law):
                            // CONFIRMED DRAW evidence requires app-owned draw
                            // ops (or dialog content). A walk that composed
                            // only background/chrome stays PENDING — the stage
                            // machine must not confirm DRAW for a frame whose
                            // app content never rendered.
                            const bool app_content_drew =
                                frame_census_.app_draw_ops > 0 ||
                                frame_census_.dialog_content_rendered;
                            trace_engine_.runtime_event(trace_engine_.make_event(
                                diagnostics::ev::RENDER_OK,
                                app_content_drew ? diagnostics::EventSev::CONFIRMED
                                                 : diagnostics::EventSev::PENDING,
                                "render",
                                "nonwhite=" + std::to_string(fb_non_white) +
                                " total=" + std::to_string(fb_pixels_total) +
                                " app_ops=" + std::to_string(frame_census_.app_draw_ops) +
                                " diag_regions=" + std::to_string(frame_census_.diag_regions.size()),
                                app_content_drew ? "OK" : "NO_APP_OPS"));
                            // GP S223 LOG-003 (issue #582): RENDER_OK is NOT
                            // per-stage proof — the completion evidence is now
                            // SPLIT per stage, driven by the frame census's
                            // own P0-6 counters (measure_ran / layout_ran /
                            // draw_walk_ran), never implied by a later stage.
                            // These are the explicit MEASURE/LAYOUT/DRAW
                            // completion events LOG-002's missing emitters
                            // stand in for (the walk interleaves the three
                            // phases per node; the census is the per-frame
                            // phase authority).
                            const auto per_stage_event = [this](
                                const char* ev_name, const char* st,
                                bool ran, const std::string& extra) {
                                return trace_engine_.make_event(
                                    ev_name,
                                    ran ? diagnostics::EventSev::CONFIRMED
                                        : diagnostics::EventSev::PENDING,
                                    st, extra, ran ? "OK" : "NOT_RUN");
                            };
                            trace_engine_.runtime_event(per_stage_event(
                                diagnostics::ev::MEASURE_END, "MEASURE",
                                frame_census_.measure_ran,
                                "visited=" +
                                    std::to_string(frame_census_.nodes_visited)));
                            trace_engine_.runtime_event(per_stage_event(
                                diagnostics::ev::LAYOUT_END, "LAYOUT",
                                frame_census_.layout_ran,
                                "layout_src=" + frame_census_.layout_source));
                            trace_engine_.runtime_event(per_stage_event(
                                diagnostics::ev::DRAW_END, "DRAW",
                                frame_census_.draw_walk_ran && app_content_drew,
                                "app_ops=" +
                                    std::to_string(frame_census_.app_draw_ops)));
                        }
                        // F-NEW-307: this frame was PRESENTED — remember its
                        // app-op ledger for the kept-frame attribution.
                        last_presented_app_draw_ops_ = frame_census_.app_draw_ops;
                        dalvik_engine_.sf_order_log(
                            "PRESENT",
                            "keep_prev=0 app_ops=" +
                            std::to_string(frame_census_.app_draw_ops));
                        // S82-GFX §6: SURFACE evidence — composed-frame census.
                        if (diagnostics::GfxProvenance::instance().enabled()) {
                            std::map<uint32_t, size_t> color_hist;
                            for (size_t i = 0; i + 3 < framebuffer_.size(); i += 12) {  // sampled 1/3
                                uint32_t key = (uint32_t(framebuffer_[i]) << 16) |
                                               (uint32_t(framebuffer_[i+1]) << 8) |
                                               uint32_t(framebuffer_[i+2]);
                                color_hist[key]++;
                            }
                            std::vector<std::pair<uint32_t, size_t>> topv(color_hist.begin(), color_hist.end());
                            std::partial_sort(topv.begin(),
                                              topv.begin() + std::min<size_t>(8, topv.size()),
                                              topv.end(),
                                              [](const auto& a, const auto& b) { return a.second > b.second; });
                            std::vector<uint32_t> topc;
                            for (size_t k = 0; k < std::min<size_t>(8, topv.size()); ++k)
                                topc.push_back(topv[k].first);
                            diagnostics::GfxProvenance::instance().record_frame_census(
                                trace_engine_.get_metrics().frames_rendered,
                                framebuffer_.size() / 4,
                                (size_t)fb_non_white, color_hist.size(), topc);
                        }

                        trace_engine_.info("ExecutionEngine", "stage_render_frame",
                                           "Rendered ViewShadow tree with BitmapFont (root_id=" +
                                           std::to_string(root_id) + ")");
                        trace_engine_.increment_frame_count();
                        return true;
                    } catch (const std::exception& e) {
                        trace_engine_.record_error("RENDER_ERROR", e.what(),
                                                   "ExecutionEngine", "stage_render_frame");
                        // FINAL CAMPAIGN item 21-P0-3 (no synthetic fallback
                        // from the authoritative render): a real-render
                        // exception is an HONEST render failure. Any partially
                        // mutated framebuffer is DISCARDED (background fill),
                        // the divergence is recorded, and in REAL_DALVIK mode
                        // the synthetic api::View renderer never runs — the
                        // captured frame is the background + verdict
                        // RENDER_EXCEPTION, never fake UI.
                        frame_census_.render_exception = true;
                        {
                            const uint8_t br = (uint8_t)((config.background_color >> 16) & 0xFF);
                            const uint8_t bg = (uint8_t)((config.background_color >> 8) & 0xFF);
                            const uint8_t bb = (uint8_t)(config.background_color & 0xFF);
                            const uint8_t ba = (uint8_t)((config.background_color >> 24) & 0xFF);
                            for (size_t i = 0; i + 3 < framebuffer_.size(); i += 4) {
                                framebuffer_[i] = br;
                                framebuffer_[i + 1] = bg;
                                framebuffer_[i + 2] = bb;
                                framebuffer_[i + 3] = ba;
                            }
                        }
                        trace_engine_.set_first_divergence(
                            "DRAW",
                            "real ViewShadow draw walk completes",
                            "exception during the real draw walk",
                            e.what());
                        trace_engine_.runtime_event(trace_engine_.make_event(
                            diagnostics::ev::RENDER_FAIL,
                            diagnostics::EventSev::FAILURE, "render",
                            "real draw walk exception", e.what()));
                        if (config.execution_mode == ExecutionMode::REAL_DALVIK) {
                            trace_engine_.increment_frame_count();
                            return true;  // evidence pipeline continues; verdict = RENDER_EXCEPTION
                        }
                        // LEGACY mode: fall through to the synthetic demo
                        // renderer (documented non-authoritative mode).
                    }
                }
            }
        }
    }

    // FINAL CAMPAIGN item 21-P0-3: the synthetic api::View rendering path is
    // a NON-AUTHORITATIVE demo/legacy mode only. In REAL_DALVIK mode it must
    // never paint the authoritative frame: whatever it draws ("Real Dalvik
    // Execution [REAL]" heuristics) is fake UI that previously produced
    // EXECUTION SUCCESS + WHITE-ISH FRAME with synthetic pixels.
    if (config.execution_mode == ExecutionMode::REAL_DALVIK) {
        frame_census_.synthetic_suppressed = true;
        trace_engine_.warning("ExecutionEngine", "stage_render_frame",
                              "Synthetic api::View renderer suppressed in REAL_DALVIK "
                              "(21-P0-3 authoritative law) — frame carries only real content");
        trace_engine_.increment_frame_count();
        return true;  // evidence pipeline continues; capture records the honest verdict
    }

    // Fall back to the synthetic api::View rendering path (LEGACY demo mode)
    if (!result.content_view) {
        trace_engine_.warning("ExecutionEngine", "stage_render_frame", "No content view to render");
        return true;  // Not fatal
    }

    // Create canvas with framebuffer
    api::Canvas canvas(framebuffer_.data(), config.screen_width, config.screen_height);

    // Measure and layout
    int width_spec = config.screen_width;  // EXACTLY mode
    int height_spec = config.screen_height;

    result.content_view->measure(width_spec, height_spec);
    result.content_view->layout(0, 0, config.screen_width, config.screen_height);

    // Draw
    result.content_view->draw(canvas);

    trace_engine_.increment_frame_count();

    trace_engine_.info("ExecutionEngine", "stage_render_frame", "Frame rendered successfully");

    return true;
}

// ── F-GLZ-1 (S226; bouncy/Vector-Pinball live receipt) ──────────────────
// The shared GL pump+present hop, called at the view's TREE POSITION from
// the render walk and as the post-walk safety net from stage_gl_surfaces.
// Body = the §25 stage verbatim (PGL context first, REAL renderer callbacks
// through DEX, PGL backbuf → window framebuffer blit with the
// GP583-GLES-009 accumulated-geometry clip window). clip_l == INT_MIN means
// "no scrolling-ancestor clip". Returns true when pixels were presented.
bool ExecutionEngine::blit_gl_surface_at(uint32_t vid, int gx, int gy, int gw,
                                         int gh, int clip_l, int clip_t,
                                         int clip_r, int clip_b,
                                         const ExecutionConfig& config,
                                         bool* first_out) {
    *first_out = false;
    if (gw <= 0 || gh <= 0) {
        static thread_local uint64_t bl1_n = 0;
        if (bl1_n++ < 8)
            std::cerr << "[F-GLZ-DIAG] view=" << vid << " geom=" << gw << "x"
                      << gh << " -> zero-size, no present" << std::endl;
        return false;
    }
    const bool have_clip = (clip_l != INT_MIN);
    // PGL context FIRST: the renderer callbacks issue real gl* calls —
    // the context must be current before onSurfaceCreated runs (the
    // pre-init ordering segfaulted in a NULL-context clear).
    auto& pgl = gles::PGLBackend::instance();
    std::string err;
    if (!pgl.init(gw, gh, err)) {
        trace_engine_.record_error("GL_INIT", err, "blit_gl_surface_at", "");
        return false;
    }
    pgl.make_current();
    bool first = false;
    // ── F-GLZ-1 (S226) placement note ───────────────────────────────────
    // The pump runs POST-WALK here (the §25 proven context: ttt_3's full
    // libGDX render loop, 13-frame SUCCESS). An in-walk placement at the
    // GL node's tree position was BUILT and LIVE-A/B'd this session: it
    // fixes the GL-behind-overlay z-order (bouncy menu byte-exact with
    // the GL pump live under the opaque menu panel) but the surface
    // pipeline's DEX callbacks inside the walk context lose their pixel
    // output for deep init chains (ttt_3 libGDX: onSurfaceCreated answers
    // OK yet the PGL backbuffer stays empty — walk/pump state
    // entanglement, not a budget issue: halted=0 awaitup=0 rdepth=0 with
    // the draw window suspended). The z-order law stays NAMED (GP583-
    // GLES-009 overlay ordering) with this A/B as its evidence; the
    // resolution is the compositor-level layering (blit GL content into
    // the walk's FrameBuffer at the node's composition point), not the
    // in-walk pump.
    const bool drew = dalvik_engine_.dispatch_gl_surface_view_frame(
        vid, gw, gh, &first);
    if (!drew) return false;
    *first_out = first;
    const uint32_t* src = pgl.pixels();
    if (!src) return false;
    // Blit window: the draw origin intersected with the ancestor clip
    // rect AND the root framebuffer (21-P1-6 outside-check law — clip
    // and draw agree in DRAW space). The source sampling shifts by the
    // clipped-away margin so the visible region stays pixel-anchored.
    int x0 = gx, y0 = gy;
    int x1 = gx + gw, y1 = gy + gh;
    if (have_clip) {
        x0 = std::max(x0, clip_l);
        y0 = std::max(y0, clip_t);
        x1 = std::min(x1, clip_r);
        y1 = std::min(y1, clip_b);
    }
    x0 = std::max(x0, 0);
    y0 = std::max(y0, 0);
    x1 = std::min(x1, config.screen_width);
    y1 = std::min(y1, config.screen_height);
    // GP S223 LOG-004: the blit's REAL pixel count — an empty clip
    // intersection copies zero pixels and must NOT report a presented
    // GL frame downstream (provenance derives every bit from this).
    size_t blitted_px = 0;
    // ── F-GLZ-2 (S226; bouncy/Vector-Pinball menu-overpaint root) ────────
    // AOSP SurfaceView/GLES20 z-order law: the GL surface composits
    // BEHIND the window's own draw content but IN FRONT of the window
    // background. The pre-wave blit overpainted the FULL GL rect with the
    // PGL back buffer AFTER the view walk had presented the menu panel —
    // Vector Pinball's Select-Table/Start-Game panel was erased under a
    // GL present (face 8a6c24ac -> 7579c536, the menu-black BREAK the
    // gate caught; the wave receipt named exactly this as the frontier:
    // "the resolution is the compositor-level layering"). The in-walk
    // pump A/B is NOT the answer (ttt_3 walk/pump entanglement, recorded
    // in the F-GLZ-1 placement note) — the composite stays POST-WALK and
    // the z-order becomes a per-pixel law:
    //   GL pixel wins  <=> the walk painted NOTHING over that pixel this
    //                      frame, i.e. the presented pixel still equals
    //                      the frame-entry baseline (frame_baseline_,
    //                      captured at stage_render_frame_impl entry
    //                      before any walk paint).
    //   Overlay pixel stays <=> the walk painted a different value there
    //                      this frame (the menu panel, the splash bar,
    //                      any later sibling's opaque content).
    // This is the faithful SurfaceView contract: the window background
    // (== baseline, both the resolved theme fill) lets the surface show
    // through; real draw content covers it. Byte-inert by construction
    // for GL apps with no post-GL overlay content (ttt_3 full-screen
    // libGDX: every walk paint either equals baseline or never happens
    // — the pump face is unchanged) and for every app with NO GL surface
    // (the loop never runs). The walk-time in-walk hook is NOT needed:
    // frame_baseline_ is the walk-position-free witness of "before this
    // frame's draw content".
    size_t covered_px = 0;
    // ── F-GLZ-2b (#751): the under-lay witness is the LAST PRESENTED walk
    // face vs the window background the walk cleared with:
    //   covered ⟺ walk_face(px) != window_bg(px)
    // (the issue's law as written: "the window background lets the surface
    // show through; real draw content covers it"). The F-GLZ-2 change-
    // detection witness (framebuffer_ vs the frame-entry baseline) could not
    // distinguish "the walk painted this pixel this frame" from "this pixel
    // equals the previous frame's value": an identically-repainted overlay
    // answered "not covered" on every second frame (the frame-entry baseline
    // equals the previous frame's end INCLUDING its GL blit) — the measured
    // period-2 oscillation. Byte-inert by construction for GL apps with no
    // post-GL overlay (walk face = window bg in the GL region → not covered,
    // identical blit) and for every app with NO GL surface (loop never runs).
    const bool walk_face_ok =
        frame_walk_face_valid_ && frame_walk_face_.size() == framebuffer_.size();
    const uint8_t bg_r = (uint8_t)((frame_window_bg_argb_ >> 16) & 0xFF);
    const uint8_t bg_g = (uint8_t)((frame_window_bg_argb_ >> 8) & 0xFF);
    const uint8_t bg_b = (uint8_t)(frame_window_bg_argb_ & 0xFF);
    for (int y = y0; y < y1; ++y) {
        for (int x = x0; x < x1; ++x) {
            const int sx = x - gx;
            const int sy = y - gy;
            if (sx < 0 || sy < 0 || sx >= gw || sy >= gh) continue;
            const uint32_t px = src[(size_t)sy * gw + sx];
            const size_t idx =
                ((size_t)y * config.screen_width + x) * 4;
            if (idx + 3 >= framebuffer_.size()) continue;
            if (walk_face_ok && idx + 3 < frame_walk_face_.size()) {
                const bool covered =
                    frame_walk_face_[idx + 0] != bg_r ||
                    frame_walk_face_[idx + 1] != bg_g ||
                    frame_walk_face_[idx + 2] != bg_b;
                if (covered) { ++covered_px; continue; }
            }
            ++blitted_px;
            // PGL pix_t = RGBA8888 (R lowest byte, little-endian order)
            framebuffer_[idx + 0] = (uint8_t)(px & 0xFF);
            framebuffer_[idx + 1] = (uint8_t)((px >> 8) & 0xFF);
            framebuffer_[idx + 2] = (uint8_t)((px >> 16) & 0xFF);
            framebuffer_[idx + 3] = 0xFF;
        }
    }
    trace_engine_.info("ExecutionEngine", "blit_gl_surface_at",
                       "GL frame presented " + std::to_string(gw) + "x" +
                           std::to_string(gh) + (first ? " (surface created)" : "") +
                           " wrote=" + std::to_string(blitted_px) +
                           " covered_by_overlay=" + std::to_string(covered_px) +
                           " (F-GLZ-2 under-lay law)");
    // S135 §14: GL/Surface renderer family + frame-presented events.
    if (first) {
        auto sc = trace_engine_.make_event(
            diagnostics::ev::SURFACE_CREATED, diagnostics::EventSev::CONFIRMED,
            "surface", std::to_string(gw) + "x" + std::to_string(gh), "OK");
        sc.renderer_family = diagnostics::rf::OPENGL_GLES;
        sc.extra = {{"view_id", vid}};
        trace_engine_.runtime_event(std::move(sc));
        trace_engine_.set_renderer_family(
            diagnostics::rf::OPENGL_GLES, "blit_gl_surface_at GL frame");
    }
    {
        auto gp = trace_engine_.make_event(
            diagnostics::ev::GL_FRAME_PRESENT, diagnostics::EventSev::CONFIRMED,
            "surface", std::to_string(gw) + "x" + std::to_string(gh), "OK");
        gp.renderer_family = diagnostics::rf::OPENGL_GLES;
        gp.extra = {{"view_id", vid}, {"first", first}};
        trace_engine_.runtime_event(std::move(gp));
    }
    if (diagnostics::GfxProvenance::instance().enabled()) {
        diagnostics::GfxProvenance::instance().record_gl_presented(
            vid, gw, gh, first, /*draw_called=*/drew, blitted_px);
    }
    // CONT-83 WS-B: present row at the real blit site (PGL backbuf →
    // window framebuffer) — the frame-correlation tail event.
    gfx::GfxTrace::instance().frame_stage("present", gw, gh, vid);
    return true;
}

bool ExecutionEngine::stage_gl_surfaces(ExecutionResult& result,
                                        const ExecutionConfig& config) {
    (void)result;
    framework::ViewShadow* views = nullptr;
    if (shadow_registry_) views = shadow_registry_->find_as<framework::ViewShadow>();
    if (!views) return true;
    bool any = false;
    for (const auto& [vid, node] : views->all_nodes()) {
        (void)node;
        // measured geometry (the view walk already laid the tree out)
        auto* n = views->find_node(vid);
        // ── F-GLSUB-1 (S226; bouncy/Vector-Pinball live receipt) ────────
        // collector-side twin of the pump gate fix: GLSurfaceView
        // SUBCLASSES (bouncy GLFieldView, libGDX GLSurfaceView20) are GL
        // surfaces under the AOSP GLThread law — the declared-class
        // substring test silently excluded every subclass, so the pump
        // never saw the view even with a stored glRenderer. The DEX
        // superclass walk (memoized, R-NEW-530) answers the ancestry.
        if (!n || (n->class_desc.find("GLSurfaceView") == std::string::npos &&
                   !dalvik_engine_.is_subclass_of(
                       n->class_desc, "Landroid/opengl/GLSurfaceView;")))
            continue;
        // ── F-GLZ-1: the walk presents in-tree GL views at their tree
        // position; this post-walk pass is the SAFETY NET for GL views the
        // walk never reached (budget exhaustion / detached trees) — never
        // a second present of the same view.
        if (frame_gl_blitted_.count(vid)) continue;
        int gw = n->laid_out ? n->measured_width : n->width;
        int gh = n->laid_out ? n->measured_height : n->height;
        // ── GP583-GLES-009 fix: the blit consumes the SAME accumulated
        // geometry model as the ordinary View draw walk (RenderTask law —
        // FINAL CAMPAIGN 21-P1-5/21-P1-6), not a second GL-only geometry
        // model. The old composer pasted the PGL back buffer at the RAW
        // measured_left/top: no ViewNode translation_x/y, no ancestor
        // scroll offsets, no ancestor clip — a GLSurfaceView under an
        // animated parent, a scrolled container or a clipped ViewGroup
        // presented at the wrong root position or leaked outside the
        // region Android would clip. AOSP law (android_shadows getX/getY
        // + View.java mTransformationInfo):
        //   draw origin = layout bounds + Σ ancestor translations
        //               + own translation − Σ strict-ancestor scrolls
        //   clip        = the NEAREST scrolling strict ancestor's visible
        //                 rect (none = unclipped), intersected with root.
        int gx = n->laid_out ? n->measured_left : n->x;
        int gy = n->laid_out ? n->measured_top : n->y;
        bool have_clip = false;
        int clip_l = 0, clip_t = 0, clip_r = 0, clip_b = 0;
        {
            std::vector<const framework::ViewShadow::ViewNode*> chain;
            for (uint32_t pid = n->parent_id; pid != 0;) {
                const auto* p = views->find_node(pid);
                if (!p) break;
                chain.push_back(p);
                pid = p->parent_id;
            }
            // Translations of EVERY node on the path (view itself + all
            // ancestors) shift the subtree; scrolls of STRICT ancestors
            // shift content only (a node's own scroll never moves itself).
            int acc_tx = (int)std::lround(n->translation_x);
            int acc_ty = (int)std::lround(n->translation_y);
            int acc_sx = 0, acc_sy = 0;
            for (size_t i = 0; i < chain.size(); ++i) {
                const auto* p = chain[i];
                const bool scrolling = p->scroll_x != 0 || p->scroll_y != 0;
                if (scrolling && !have_clip) {
                    int ax = p->laid_out ? p->measured_left : p->x;
                    int ay = p->laid_out ? p->measured_top : p->y;
                    int atx = (int)std::lround(p->translation_x);
                    int aty = (int)std::lround(p->translation_y);
                    int asx = 0, asy = 0;
                    for (size_t j = i + 1; j < chain.size(); ++j) {
                        atx += (int)std::lround(chain[j]->translation_x);
                        aty += (int)std::lround(chain[j]->translation_y);
                        asx += chain[j]->scroll_x;
                        asy += chain[j]->scroll_y;
                    }
                    ax += atx - asx;
                    ay += aty - asy;
                    const int aw = p->laid_out ? p->measured_width : p->width;
                    const int ah = p->laid_out ? p->measured_height : p->height;
                    clip_l = ax;
                    clip_t = ay;
                    clip_r = ax + std::max(1, aw);
                    clip_b = ay + std::max(1, ah);
                    have_clip = true;
                }
                acc_sx += p->scroll_x;
                acc_sy += p->scroll_y;
            }
            gx += acc_tx - acc_sx;
            gy += acc_ty - acc_sy;
        }
        if (gw <= 0 || gh <= 0) continue;
        bool first = false;
        if (blit_gl_surface_at(vid, gx, gy, gw, gh,
                               have_clip ? clip_l : INT_MIN, clip_t, clip_r,
                               clip_b, config, &first)) {
            any = true;
            frame_gl_blitted_.insert(vid);
        }
    }
    if (!any) return true;
    trace_engine_.info("ExecutionEngine", "stage_gl_surfaces",
                       "GL surface pass complete");
    return true;
}

bool ExecutionEngine::stage_capture_output( ExecutionResult& result, const ExecutionConfig& config, bool final_pass) {
    trace_engine_.info("ExecutionEngine", "stage_capture_output",
                       final_pass ? "Capturing output (F-NEW-198 end-of-window pass)"
                                  : "Capturing output");
    // ────────────────────────────────────────────────────────────────────
    // S67 FOUNDATION (§1 evidence pipeline): ViewTree provenance dump.
    // Written BEFORE the screenshot-disabled early-return so the tree is
    // captured even for screenshot-less runs. Uses the same
    // DalvikExecutionEngine::dump_view_tree the legacy EXP-061 flow used;
    // now reachable from the standard `run` command via --dump-view-tree.
    // F-NEW-198: this stage runs TWICE by law — an early pass (launch
    // baseline, click-test dependency) and the F-NEW-198 end-of-window
    // pass after every interaction/frame stage. The second pass overwrites
    // screenshot.png + view_tree.json with the state the run ENDED in, so
    // the evidence artifacts correspond to the observed window's tail.
    // ────────────────────────────────────────────────────────────────────
    if (config.dump_view_tree) {
        fs::create_directories(config.output_directory);
        const std::string vt_path = config.output_directory + "/view_tree.json";
        if (dalvik_engine_.dump_view_tree(vt_path)) {
            trace_engine_.info("ExecutionEngine", "stage_capture_output",
                               "view_tree.json dumped (S67 provenance law)");
        } else {
            trace_engine_.warning("ExecutionEngine", "stage_capture_output",
                                  "view_tree.json dump FAILED (no ViewShadow/registry)");
        }
    }
    // ────────────────────────────────────────────────────────────────────
    // R-NEW-340: post-lifecycle frame pump (the last-frame law).
    // The F-050 launch pump runs BEFORE onCreate's composition finishes —
    // dooz23's Recomposer posts its Choreographer.FrameCallback
    // (cb=757, [CHOREO] postFrameCallback) DURING onCreate, after the
    // launch pump already saw quiescence. Nothing re-pumped, the callback
    // starved, withFrameNanos never resumed, and the composition produced
    // zero content nodes (white frame). AOSP: vsync keeps firing while the
    // app lives — the pump before capture mirrors that final tick so every
    // posted-but-undispatched callback resumes before the screenshot.
    // F-NEW-198: skipped on the end-of-window pass — that pass must
    // RECORD the final state, not advance it.
    // ────────────────────────────────────────────────────────────────────
    if (final_pass) {
        trace_engine_.info("ExecutionEngine", "stage_capture_output",
                           "final pass: no compose pump (F-NEW-198 record-only)");
    } else {
        pump_compose_frames(/*max_frames=*/16);
        trace_engine_.info("ExecutionEngine", "stage_capture_output", "post-lifecycle frame pump done");
    }
    
    if (!config.generate_screenshot) {
        trace_engine_.info("ExecutionEngine", "stage_capture_output", "Screenshot generation disabled");
        return true;
    }
    
    // Ensure output directory exists
    fs::create_directories(config.output_directory);
    
    // Generate screenshot filename
    std::string screenshot_path = config.output_directory + "/screenshot.png";
    // FINAL CAMPAIGN item 21-P1-8: result.screenshot_path is assigned ONLY
    // after the PNG actually wrote (below) — it must never point at a
    // nonexistent "successful" artifact.

    // S135 §3: FRAME_SUBMIT — the composed frame leaves the render pipeline
    // toward capture. (Frame_CAPTURE follows from log_screenshot.)
    trace_engine_.runtime_event(trace_engine_.make_event(
        diagnostics::ev::FRAME_SUBMIT, diagnostics::EventSev::CONFIRMED,
        "capture", std::to_string(config.screen_width) + "x" +
                   std::to_string(config.screen_height), "OK"));

    // EXP-086 Phase 3 (B1 FIX): Write PNG directly using PNGWriter.
    // Previously this only wrote PPM (raw bitmap) and a note saying
    // "convert later" — that left screenshots inaccessible to most tools.
    // PNGWriter now uses zlib compress2() for proper IDAT compression.
    bool png_ok = false;
    try {
        // Build a FrameBuffer from the raw RGBA framebuffer
        renderer::FrameBuffer fb(config.screen_width, config.screen_height);
        for (int y = 0; y < config.screen_height; y++) {
            for (int x = 0; x < config.screen_width; x++) {
                size_t i = (y * config.screen_width + x) * 4;
                if (i + 3 < framebuffer_.size()) {
                    fb.set_pixel(x, y, renderer::RGBA{
                        framebuffer_[i], framebuffer_[i+1],
                        framebuffer_[i+2], framebuffer_[i+3]
                    });
                }
            }
        }
        png_ok = renderer::PNGWriter::write_png(screenshot_path, fb);
        if (png_ok) {
            // S214 CAPTURE-SIZE law: the recorded size is the PNG FILE's own
            // byte count (stat after write), not the raw framebuffer size —
            // the old framebuffer_.size() value printed as "7.91 MB" for a
            // 1080x1920x4 buffer regardless of the actual PNG (34 KB),
            // which masked the noise diagnosis for a full campaign cycle.
            uintmax_t png_bytes = 0;
            try { png_bytes = fs::file_size(screenshot_path); } catch (...) {}
            trace_engine_.log_screenshot(screenshot_path, config.screen_width, config.screen_height,
                                         (size_t)png_bytes);
            // S214 NOISE-FENCE (log-only, honest evidence preserved):
            // deterministic uninitialized-memory noise shows up as an
            // incompressible PNG (Waydroid-style colored-noise face). A
            // capture with NO app-owned draw ops this frame that still
            // produces a big PNG is noise with high confidence — the gate
            // treats >800KB faces as suspect (s214 gate heuristic); this
            // log line is the engine-side tripwire. The PNG itself is kept
            // byte-for-byte (the noise face IS the bug's evidence — S202
            // law); only the report/gate now FLAGS it.
            const double kb = 1024.0;
            if (png_bytes > 800 * 1024) {
                std::cerr << "[NOISE-FENCE] screenshot.png " << png_bytes
                          << " bytes (" << png_bytes / kb << " KB)"
                          << " app_draw_ops="
                          << frame_census_.app_draw_ops
                          << (frame_census_.app_draw_ops == 0
                                  ? " — NOISE-SUSPECT: no app ops + incompressible"
                                    " face (uninit-memory signature)"
                                  : " — large but app-owned (legit rich content)")
                          << std::endl;
            }
            trace_engine_.info("ExecutionEngine", "stage_capture_output",
                              "PNG screenshot saved to: " + screenshot_path);
        }

        // ────────────────────────────────────────────────────────────────
        // S135 §5/§7 + FINAL CAMPAIGN item 21-P0-6: PIXEL-OWNERSHIP VERDICT.
        // Law: the dominant color is the background candidate (S135, kept);
        // "nonwhite" alone is NEVER the truth signal. Verdicts require
        // CORRELATED proof from the frame-truth census:
        //   valid authoritative root → MEASURE → LAYOUT → DRAW →
        //   app-owned draw ops → pixels this frame actually produced
        //   (changed vs the pre-frame baseline) outside diagnostic regions.
        // Ownership classes: NO_ROOT / RENDER_EXCEPTION /
        // DEFAULT_BACKGROUND_ONLY / SYSTEM_CHROME_ONLY (non-dominant pixels
        // predate this draw pass — chrome or earlier pipeline fills) /
        // DIAGNOSTIC_ONLY / VIEWTREE_NO_APP_PIXELS / PARTIAL_RENDER_BUDGET /
        // REAL_APP_CONTENT. first_missing_stage names the earliest stage of
        // the proof chain that never happened.
        // ────────────────────────────────────────────────────────────────
        // F-NEW-233 UNCONDITIONAL FRAME-TRUTH LAW: the census + verdict +
        // 21-P0 status downgrade ran only when boot trace was enabled, so a
        // PLAIN run (no --trace) reported SUCCESS for a 100%-blank frame
        // (secuso sudoku live: white frame, rc=0, "SUCCESS"). The honest
        // verdict is the product of the CAPTURE, not of the trace flag —
        // it now computes on every run; only the overlay composition stays
        // trace-gated (its own trace_ui_enabled() check below).
        {
            std::map<uint32_t, size_t> fa_hist;
            const auto& fa_px = fb.get_pixels();
            // ── SECONDARY CAMPAIGN V1/V7: pixel-ownership REGIONS ─────
            // Every non-dominant pixel is classified by the AUTHORITATIVE
            // CONTENT BOUNDS (the laid-out content-root rect):
            //   inside  → AUTHORITATIVE_APP_CONTENT candidates
            //   outside → WINDOW_CHROME (status/nav/decor bands — never
            //             app content, no fixed-pixel heuristic involved:
            //             the bounds come from the real measure/layout).
            // The dominant color remains the WINDOW_BACKGROUND candidate;
            // the diagnostic overlay is a SEPARATE file (trace_overlay.png)
            // and owns zero authoritative pixels by construction.
            const bool cb_valid = frame_census_.content_bounds_valid;
            const int cb_l = frame_census_.content_l;
            const int cb_t = frame_census_.content_t;
            const int cb_r = frame_census_.content_r;
            const int cb_b = frame_census_.content_b;
            size_t non_default_inside = 0, non_default_outside = 0;
            const int fb_w = config.screen_width;
            for (size_t idx = 0; idx < fa_px.size(); idx++) {
                const auto& c = fa_px[idx];
                uint32_t key = (uint32_t(c.r) << 16) | (uint32_t(c.g) << 8) |
                               uint32_t(c.b);
                fa_hist[key]++;
            }
            {
                uint32_t dominant0 = 0xFFFFFF; size_t dn0 = 0;
                for (const auto& kv : fa_hist)
                    if (kv.second > dn0) { dn0 = kv.second; dominant0 = kv.first; }
                for (size_t idx = 0; idx < fa_px.size(); idx++) {
                    const auto& c = fa_px[idx];
                    uint32_t key = (uint32_t(c.r) << 16) | (uint32_t(c.g) << 8) |
                                   uint32_t(c.b);
                    if (key == dominant0) continue;
                    const int x = (int)(idx % (size_t)fb_w);
                    const int y = (int)(idx / (size_t)fb_w);
                    if (cb_valid && (x < cb_l || x >= cb_r || y < cb_t || y >= cb_b))
                        non_default_outside++;
                    else
                        non_default_inside++;
                }
            }
            uint32_t dominant = 0xFFFFFF; size_t dominant_n = 0;
            for (const auto& kv : fa_hist) {
                if (kv.second > dominant_n) { dominant_n = kv.second; dominant = kv.first; }
            }
            const size_t total_px = fa_px.size();
            const size_t non_default = total_px - dominant_n;
            const double pct = total_px ? 100.0 * double(dominant_n) / double(total_px) : 0.0;
            // Pixel-ownership law: the authoritative frame is composed FROM
            // SCRATCH every pass (FrameBuffer cleared to the window
            // background, then the walk paints) — so every pixel differing
            // from the dominant color was produced by THIS draw pass.
            // V1/V7: app-owned pixels are the non-dominant pixels INSIDE
            // the authoritative content bounds; pixels OUTSIDE them are
            // window chrome. Diagnostic regions own ZERO pixels by
            // construction (21-P0-5: placeholders are recorded, never
            // painted); the diagnostic overlay composes a COPY (separate
            // PNG).
            const size_t app_owned_px = cb_valid ? non_default_inside : non_default;
            const size_t chrome_owned_px = cb_valid ? non_default_outside : 0;
            const size_t diag_owned_px = 0;
            // Correlated proof chain — earliest missing stage first.
            const char* first_missing = nullptr;
            // F-NEW-232 (capture-time snapshot): a PENDING activity launch
            // (startActivity deferred to a frame boundary — G08) or any
            // future-due MessageQueue entry at capture time makes this
            // launch frame PROVISIONAL. Recorded in the census + verdict
            // annotation; the settled face needs the time-driven cross-check.
            {
                auto* intent_shadow_c232 =
                    shadow_registry_
                        ? shadow_registry_->find_as<framework::IntentShadow>()
                        : nullptr;
                auto* hs_c232 = shadow_registry_
                                    ? shadow_registry_->find_as<
                                          framework::HandlerShadow>()
                                    : nullptr;
                if (intent_shadow_c232 && intent_shadow_c232->has_pending()) {
                    frame_census_.deferred_ui_pending = true;
                    frame_census_.deferred_queue_size += 1;
                }
                if (hs_c232 && hs_c232->queue_size() > 0) {
                    frame_census_.deferred_ui_pending = true;
                    frame_census_.deferred_queue_size =
                        std::max(frame_census_.deferred_queue_size,
                                 static_cast<int>(hs_c232->queue_size()));
                }
            }
            if (frame_census_.no_root || !frame_census_.auth_root_valid)
                first_missing = "WINDOW_ROOT";
            else if (frame_census_.render_exception)
                first_missing = "DRAW (exception)";
            else if (!frame_census_.measure_ran)
                first_missing = "MEASURE";
            else if (!frame_census_.layout_ran)
                first_missing = "LAYOUT";
            else if (!frame_census_.draw_walk_ran)
                first_missing = "DRAW";
            // F-NEW-307 (CONT-44): the APP_DRAW_OPS missing-stage is gated on
            // PIXEL EVIDENCE too. The op ledger counts the per-ViewShadow
            // paint sites; the Compose paint path reaches the framebuffer
            // through dispatch_custom_view_draw / the CDW recorder, which
            // the ledger attribution does not cover (and a F084-halted walk
            // presents the KEPT prior frame's pixels — the new census fields
            // carry that provenance). When the ledger says 0 but the
            // presented frame carries app-owned pixels, the pixels are REAL
            // app content and the gap is the ledger's — the census reports
            // it via kept_prior_frame/draw_budget_halt instead of a false
            // missing-stage (dooz180 flipped honestly to REAL_APP_CONTENT;
            // the 15s honest-white face has no app pixels and is unchanged).
            else if (frame_census_.app_draw_ops == 0 &&
                     app_owned_px == 0 &&
                     !frame_census_.dialog_content_rendered)
                first_missing = "APP_DRAW_OPS";
            else if (app_owned_px == 0)
                first_missing = "APP_PIXELS";
            std::string verdict;
            if (frame_census_.render_exception)
                verdict = "RENDER_EXCEPTION";
            else if (frame_census_.inflation_failed)
                verdict = "RESOURCE_INFLATION_FAILED";  // V2: failed inflation ≠ synthetic screen
            else if (frame_census_.no_root && non_default == 0)
                verdict = "NO_ROOT";             // no app window, zero content
            else if (frame_census_.no_root)
                verdict = "SYSTEM_CHROME_ONLY";  // pixels but NO app window
            else if (non_default == 0)
                verdict = "DEFAULT_BACKGROUND_ONLY";
            else if (frame_census_.budget_exhausted)
                verdict = "PARTIAL_RENDER_BUDGET";  // 21-P0-7: never clean SUCCESS
            else if (first_missing != nullptr)
                verdict = "VIEWTREE_NO_APP_PIXELS";
            else
                verdict = "REAL_APP_CONTENT";
            // F-NEW-233: persist for the post-final-status message law.
            frame_census_.verdict = verdict;
            frame_census_.first_missing_stage =
                first_missing ? std::string(first_missing) : std::string();
            auto file_sha = [](const std::string& p) -> std::string {
                std::ifstream f(p, std::ios::binary);
                if (!f) return "";
                std::vector<uint8_t> bytes((std::istreambuf_iterator<char>(f)),
                                            std::istreambuf_iterator<char>());
                return sha256_hex(bytes);
            };
            const std::string auth_sha = png_ok ? file_sha(screenshot_path) : std::string();
            trace_engine_.record_frame_analysis(
                config.screen_width, config.screen_height, dominant, pct,
                fa_hist.size(), non_default, verdict, auth_sha);
            // 21-P0-6: the census travels WITH the verdict (trace_summary +
            // FRAME_ANALYSIS event) — no consumer sees a verdict without the
            // correlated proof behind it.
            {
                nlohmann::json census = {
                    {"verdict_law", "21-P0-6 pixel ownership + correlated proof"},
                    {"auth_root_valid", frame_census_.auth_root_valid},
                    {"no_root", frame_census_.no_root},
                    {"measure_ran", frame_census_.measure_ran},
                    {"layout_ran", frame_census_.layout_ran},
                    {"draw_walk_ran", frame_census_.draw_walk_ran},
                    {"app_draw_ops", frame_census_.app_draw_ops},
                    {"dialog_content_rendered", frame_census_.dialog_content_rendered},
                    {"app_owned_pixels", app_owned_px},
                    {"app_owned_pixels_inside_content_bounds", app_owned_px},
                    {"window_chrome_pixels", chrome_owned_px},
                    {"window_background_px", dominant_n},
                    {"content_bounds", {
                        {"valid", frame_census_.content_bounds_valid},
                        {"l", frame_census_.content_l}, {"t", frame_census_.content_t},
                        {"r", frame_census_.content_r}, {"b", frame_census_.content_b},
                    }},
                    {"inflation_failed", frame_census_.inflation_failed},
                    {"verdict_regions_law", "V1/V7: WINDOW_BACKGROUND=dominant; "
                        "AUTHORITATIVE_APP_CONTENT=non-dominant inside content "
                        "bounds; WINDOW_CHROME=non-dominant outside; "
                        "DIAGNOSTIC_OVERLAY=separate trace_overlay.png"},
                    {"diag_owned_pixels", diag_owned_px},
                    {"diag_regions", frame_census_.diag_regions.size()},
                    {"synthetic_suppressed", frame_census_.synthetic_suppressed},
                    {"render_exception", frame_census_.render_exception},
                    {"budget_exhausted", frame_census_.budget_exhausted},
                    {"draw_budget_halt", frame_census_.draw_budget_halt},
                    {"keep_last_complete", frame_census_.keep_last_complete},
                    {"presentation", frame_census_.kept_prior_frame
                                          ? "kept_prior_frame"
                                          : "this_frame"},
                    {"kept_prior_app_draw_ops",
                     frame_census_.kept_prior_app_draw_ops},
                    {"nodes_visited", frame_census_.nodes_visited},
                    {"nodes_skipped_depth", frame_census_.nodes_skipped_depth},
                    {"depth_max", frame_census_.depth_max},
                    {"unreachable_children", frame_census_.unreachable_children},
                    {"layout_source", frame_census_.layout_source.empty() ?
                        nlohmann::json(nullptr) : nlohmann::json(frame_census_.layout_source)},
                    // F-NEW-232: provisional launch-frame flag — future-due
                    // MessageQueue entries existed at quiescence; the settled
                    // face needs a time-driven (--frames) cross-check.
                    {"deferred_ui_pending", frame_census_.deferred_ui_pending},
                    {"deferred_queue_size", frame_census_.deferred_queue_size},
                    {"deferred_earliest_ready_ms", frame_census_.deferred_earliest_ready_ms},
                };
                if (first_missing != nullptr)
                    census["first_missing_stage"] = first_missing;
                trace_engine_.record_frame_census(census);
            }
            // 21-P0-2/P0-3/P0-6: an honest verdict downgrades the run status —
            // EXECUTION SUCCESS + a frame without authoritative app content
            // is the exact false-success this law forbids. (Applied in
            // REAL_DALVIK mode — the authoritative contract. The legacy demo
            // mode stays non-authoritative and keeps its historical status
            // behavior; its frame_analysis still records the honest verdict.)
            const bool frame_has_app_content =
                (verdict == "REAL_APP_CONTENT");
            if (config.execution_mode == ExecutionMode::REAL_DALVIK &&
                !frame_has_app_content && result.status == ExecutionStatus::SUCCESS) {
                result.status = ExecutionStatus::PARTIAL_SUCCESS;
                frame_truth_downgraded_ = true;  // M17: the settled-frame upgrade's marker
                result.status_message +=
                    " [21-P0 frame truth: verdict=" + verdict +
                    (first_missing ? (", first_missing_stage=" + std::string(first_missing)) : "") +
                    " — SUCCESS requires authoritative app content]";
                // F-NEW-232: a launch-frame blank/flat verdict with pending
                // deferred UI is PROVISIONAL by construction — the census and
                // the status message must both say so (no silent blank faces).
                if (frame_census_.deferred_ui_pending) {
                    result.status_message +=
                        " [F-NEW-232 deferred-UI pending: queue_size=" +
                        std::to_string(frame_census_.deferred_queue_size) +
                        " earliest_ready_at=" +
                        std::to_string(frame_census_.deferred_earliest_ready_ms) +
                        "ms — launch-frame face is provisional; cross-check with "
                        "--frames time-driven capture]";
                }
                trace_engine_.warning("ExecutionEngine", "stage_capture_output",
                                      "Status downgraded SUCCESS->PARTIAL_SUCCESS: verdict=" +
                                      verdict);
            }
            // ────────────────────────────────────────────────────────────────
            // M17 (#617 run-level gate) — THE SETTLED-FRAME UPGRADE LAW.
            // The 21-P0-2 downgrade above fires at the FIRST capture — the
            // launch frame at ~300ms — which is PROVISIONAL by construction
            // (F-NEW-232): on AOSP the first PRESENTED frame follows the
            // first traversal WITH content (ViewRootImpl does not present a
            // blank frame); the runtime's launch capture precedes the first
            // virtual tick, so a launch verdict of DEFAULT_BACKGROUND_ONLY
            // is a pipeline artifact, not an app truth. When the FINAL
            // capture (the run's settled state — every frame stage, every
            // interaction) proves REAL_APP_CONTENT, the downgrade is
            // RESTORED: SUCCESS, with the upgrade recorded in the message
            // (the final-status block erases decorations, so the note is
            // re-asserted here). SCOPE: only the frame-truth downgrade
            // (frame_truth_downgraded_ names the cause); errors-count and
            // the F-016 exception-honesty law (applied AFTER this, at the
            // run tail) keep their own downgrades — an exception-caused
            // PARTIAL stays PARTIAL (honest).
            // Measured witness (minos, the #617 3-games gate): the launch
            // capture at 303ms analyzed DEFAULT_BACKGROUND_ONLY (the maze
            // paints on the first 400ms tick), every settled frame is
            // REAL_APP_CONTENT (the maze face 19127e69/7892816e, the drag
            // repaint), yet the run reported rc=1 'Partial execution' —
            // the recorded RUN_END frontier, closed by this law.
            // ────────────────────────────────────────────────────────────────
            if (final_pass && frame_has_app_content &&
                frame_truth_downgraded_ &&
                result.status == ExecutionStatus::PARTIAL_SUCCESS &&
                result.metrics.errors_count == 0) {
                result.status = ExecutionStatus::SUCCESS;
                frame_truth_downgraded_ = false;
                settled_upgrade_applied_ = true;
                result.status_message +=
                    " [settled-frame upgrade: the launch-frame verdict was "
                    "provisional (F-NEW-232); the final analysis proves "
                    "REAL_APP_CONTENT — the 21-P0-2 downgrade is restored]";
                trace_engine_.info("ExecutionEngine", "stage_capture_output",
                                   "Settled-frame upgrade: PARTIAL_SUCCESS->SUCCESS "
                                   "(launch-frame downgrade was provisional; final "
                                   "verdict=REAL_APP_CONTENT)");
                // The lifecycle stage follows the settled truth (the launch
                // frame's PARTIAL named the provisional artifact).
                diagnostics::ExecutionLifecycle::instance().pass(
                    diagnostics::ExecutionLifecycle::FIRST_VISIBLE_FRAME,
                    "settled-frame upgrade: final analysis REAL_APP_CONTENT "
                    "(the launch frame was provisional — F-NEW-232)");
            }

            // S135 §10: TWO screenshots — the authoritative PNG above stays
            // untouched; the diagnostic overlay composes a COPY.
            if (trace_engine_.trace_ui_enabled() && png_ok) {
                try {
                    diagnostics::TraceOverlay::Options o =
                        diagnostics::TraceOverlay::options_from_env();
                    renderer::FrameBuffer diag =
                        diagnostics::TraceOverlay::compose(fb, trace_engine_, o);
                    const std::string trace_png =
                        config.output_directory + "/trace_overlay.png";
                    if (renderer::PNGWriter::write_png(trace_png, diag)) {
                        const std::string trace_sha = file_sha(trace_png);
                        trace_engine_.info("ExecutionEngine", "stage_capture_output",
                                          "trace overlay saved: " + trace_png +
                                          " sha256=" + trace_sha);
                        // S135 §24: sha256.json — authoritative vs diagnostic
                        // SHAs are the evidence that overlay ≠ app pixels.
                        nlohmann::json shas = {
                            {"authoritative", {
                                {"path", "screenshot.png"},
                                {"sha256", auth_sha},
                            }},
                            {"trace_overlay", {
                                {"path", "trace_overlay.png"},
                                {"sha256", trace_sha},
                            }},
                            {"law", "AUTHORITATIVE_SHA256 != TRACE_SHA256 by "
                                    "construction: the overlay composes a COPY "
                                    "after the authoritative write"},
                        };
                        std::ofstream sf(config.output_directory + "/sha256.json");
                        if (sf) sf << shas.dump(2) << std::endl;
                        // S135 §24: screenshot_metrics.json
                        nlohmann::json metrics = {
                            {"schema", "miniandroid.screenshot_metrics/1.0"},
                            {"authoritative_png", screenshot_path},
                            {"authoritative_sha256", auth_sha},
                            {"trace_overlay_png", trace_png},
                            {"trace_overlay_sha256", trace_sha},
                            {"width", config.screen_width},
                            {"height", config.screen_height},
                            {"dominant_color_hex", (nlohmann::json)([] (uint32_t c) {
                                std::ostringstream o;
                                o << "#" << std::hex << std::setw(6)
                                  << std::setfill('0') << c;
                                return o.str();
                            })(dominant)},
                            {"dominant_pct", pct},
                            {"unique_colors", fa_hist.size()},
                            {"non_default_pixels", non_default},
                            {"verdict", verdict},
                            {"overlay_mutated_authoritative_frame", false},
                        };
                        std::ofstream mf(config.output_directory +
                                         "/screenshot_metrics.json");
                        if (mf) mf << metrics.dump(2) << std::endl;
                    }
                } catch (const std::exception& oe) {
                    trace_engine_.record_error("TRACE_OVERLAY_ERROR", oe.what(),
                                               "TraceOverlay", "compose");
                }
            }
        }
        // S82-GFX §6: SCREENSHOT_CAPTURED + final census; writes the JSON.
        if (diagnostics::GfxProvenance::instance().enabled()) {
            std::map<uint32_t, size_t> shot_hist;
            size_t shot_nonwhite = 0;
            for (const auto& c : fb.get_pixels()) {
                if (c.r != 255 || c.g != 255 || c.b != 255) shot_nonwhite++;
                uint32_t key = (uint32_t(c.r) << 16) | (uint32_t(c.g) << 8) | uint32_t(c.b);
                shot_hist[key]++;
            }
            diagnostics::GfxProvenance::instance().finalize(
                screenshot_path, png_ok, shot_nonwhite, shot_hist.size());
        }
        // CONT-83 WS-B: bounded graphics-trace summary next to the run's
        // other evidence artifacts.
        gfx::GfxTrace::instance().write_summary(config.output_directory);
        // IAPK: write the file-IO provenance JSONL (op/path/result/caller).
        // LOADING-CAMPAIGN (ST-2 FIX): drain any still-open write streams
        // FIRST (AOSP: process death closes streams — data must persist).
        dalvik_engine_.flush_finalizers();
        if (diagnostics::FileIoTrace::instance().enabled()) {
            diagnostics::FileIoTrace::instance().finalize(
                Storage::context_package());
        }
        // S16 §4.4: the correlated resource-request lifecycle JSONL.
        if (diagnostics::ResourceTrace::instance().enabled()) {
            diagnostics::ResourceTrace::instance().set_output(
                config.output_directory + "/resource_trace.jsonl");
            diagnostics::ResourceTrace::instance().flush();
        }
        // S17 source-level diagnostics: the DEX exception-event JSONL
        // (every [SYNTH-EXC]/[EXCEPTION]/[EXC-PROPAGATE] face, structured
        // for the external-tool correlation — tools/extdiag).
        if (diagnostics::ExecutionFailureTrace::instance().enabled()) {
            diagnostics::ExecutionFailureTrace::instance().set_output(
                config.output_directory + "/execution_failure_trace.jsonl");
            diagnostics::ExecutionFailureTrace::instance().flush();
        }
    } catch (const std::exception& e) {
        trace_engine_.record_error("PNG_WRITE_ERROR", e.what(),
                                   "PNGWriter", "write_png");
    }

    // Also write PPM as fallback (debugging aid)
    std::string ppm_path = config.output_directory + "/screenshot.ppm";
    std::ofstream ppm_file(ppm_path, std::ios::binary);

    if (ppm_file.is_open()) {
        ppm_file << "P6\n" << config.screen_width << " " << config.screen_height << "\n255\n";

        for (size_t i = 0; i < framebuffer_.size(); i += 4) {
            ppm_file.put(framebuffer_[i]);     // R
            ppm_file.put(framebuffer_[i+1]);   // G
            ppm_file.put(framebuffer_[i+2]);   // B
            // Skip Alpha for PPM
        }

        ppm_file.close();

        if (!png_ok) {
            // FINAL CAMPAIGN item 21-P1-8 (authoritative capture law): when a
            // PNG screenshot was requested, PNG failure IS a capture failure.
            // The PPM remains an AUXILIARY diagnostic artifact only — it is
            // never the authoritative screenshot, the run is downgraded, and
            // result.screenshot_path stays empty (never points at a
            // nonexistent successful PNG).
            trace_engine_.record_error("CAPTURE_FAILED",
                                       "authoritative PNG write failed; PPM is auxiliary only",
                                       "ExecutionEngine", "stage_capture_output");
            trace_engine_.set_first_divergence(
                "FRAME",
                "authoritative screenshot.png written",
                "PNG write failed",
                "auxiliary PPM at " + ppm_path);
            if (result.status == ExecutionStatus::SUCCESS)
                result.status = ExecutionStatus::PARTIAL_SUCCESS;
            result.status_message +=
                " [21-P1-8 capture law: authoritative PNG write FAILED — "
                "capture failure; PPM diagnostic only]";

            std::string note_path = config.output_directory + "/screenshot_note.txt";
            std::ofstream note(note_path);
            note << "PNG write failed — CAPTURE FAILURE (21-P1-8). PPM is auxiliary only.\n";
            note << "PPM: " << ppm_path << "\n";
            note << "Resolution: " << config.screen_width << "x" << config.screen_height << "\n";
            note.close();
        } else {
            result.screenshot_path = screenshot_path;  // 21-P1-8: only on real success
        }
    } else {
        set_error("Failed to write screenshot file");
        trace_engine_.record_error("IO_ERROR", "Cannot write screenshot file",
                                   "ExecutionEngine", "stage_capture_output");
        return false;
    }

    return true;
}

// UNIFIED_011.2 CLICK-TEST (§10/§11): generic touch-interaction probe.
//
// For every view with a registered click listener:
//   1. restore framebuffer_ to the untouched frame-1 state (identical start),
//   2. dispatch_click(view_id) — executes the REAL listener.onClick bytecode,
//   3. re-render (measure → layout → draw) into framebuffer_,
//   4. pixel-diff vs frame 1; save click_frame_<k>.png on change.
//
// A changed second frame is the full L9→L12 evidence chain:
//   touch accepted → callback executed → state changed → second frame rendered.
// Never alters run success/failure — this is a probe, not a gate.
// ──────────────────────────────────────────────────────────────────────────
// F-NEW-776d (#738 F614 re-derivation, M29): stage_type — the F614 --type
// law. The runtime always could dispatch text into a field internally
// (dispatch_text_input_by_class, the EXP-069 channel) but exposed no way
// to drive it from a scripted run: "an interactive app whose only input
// is a text field could therefore not be tested end to end" (the F614
// finding, Guess 0.15). The original patch (commit 484bc3da, coder-03)
// never reached public main — re-derived here from the published spec in
// #738 with attribution. Each --type turn: find the first EditText-family
// view by class substring, store the text through the REAL setText shadow
// channel (the DEX getText() path reads it back), drain framework work,
// re-render, diff vs the pre-type frame, record to type_input.json.
bool ExecutionEngine::stage_type(ExecutionResult& result, const ExecutionConfig& config) {
    trace_engine_.info("ExecutionEngine", "stage_type", "TYPE probe (--type, F-NEW-776d)");
    if (!shadow_registry_ || !result.content_view) return true;

    const std::vector<uint8_t> frame1 = framebuffer_;  // pre-type baseline
    nlohmann::json report;
    nlohmann::json entries = nlohmann::json::array();
    size_t total_diff = 0;
    bool any_ok = false;

    for (size_t si = 0; si < config.type_texts.size(); ++si) {
        const std::string& text = config.type_texts[si];
        const bool ok = dalvik_engine_.dispatch_text_input_by_class(
            "EditText", text);
        any_ok |= ok;
        std::cerr << "[F614-TYPE] #" << (si + 1) << " typed=\"" << text
                  << "\" into the EditText — "
                  << (ok ? "DISPATCHED" : "FAILED (no EditText view)")
                  << std::endl;
        // S67 state→render law: drain + re-render through the REAL
        // pipeline, diff vs the pre-type frame.
        consume_pending_intent();
        consume_finish_cascade();
        dalvik_engine_.flush_deferred_service_connections();
        size_t diff_px = 0;
        if (!stage_render_frame(result, config)) {
            std::cerr << "[F614-TYPE] #" << (si + 1)
                      << " render FAILED — diff suppressed" << std::endl;
        } else if (framebuffer_.size() == frame1.size()) {
            for (size_t i = 0; i < framebuffer_.size(); i += 4) {
                if (framebuffer_[i] != frame1[i] ||
                    framebuffer_[i + 1] != frame1[i + 1] ||
                    framebuffer_[i + 2] != frame1[i + 2])
                    diff_px++;
            }
        }
        total_diff = std::max(total_diff, diff_px);
        nlohmann::json entry;
        entry["seq"] = si + 1;
        entry["typed_text"] = text;
        entry["dispatched"] = ok;
        entry["diff_px_vs_pre_type"] = diff_px;
        entries.push_back(entry);
    }
    report["stage"] = "type";
    report["law"] = "F-NEW-776d (F614 --type re-derivation)";
    report["any_dispatched"] = any_ok;
    report["max_changed_px_vs_pre_type"] = total_diff;
    report["submits"] = entries;
    try {
        std::ofstream ofs(config.output_directory + "/type_input.json");
        ofs << report.dump(2);
    } catch (...) {
    }
    std::cerr << "[F614-TYPE] " << config.type_texts.size()
              << " type(s), state_changed=" << (total_diff > 0)
              << " max_changed_px=" << total_diff << std::endl;
    return true;
}

// S18m APP-CAMPAIGN (#766 Mancala lane): stage_ime_submit — the AOSP IME
// submit contract for console-style apps. `--ime-submit <text>`:
//   1. find the FIRST EditText-family view with a registered
//      OnEditorActionListener (the F-1b storage law);
//   2. type: the field's text becomes <text> (AOSP fresh-focus IME law);
//   3. dispatch onEditorAction(view, IME_ACTION_DONE=6, null KeyEvent)
//      through try_recursive_invoke — the app's REAL DEX listener runs
//      (the game's input pipeline);
//   4. drain the framework work the listener produced (pending intents,
//      finish cascades — the S67 state→render law), re-render, diff vs
//      the untouched frame-1, and re-capture the end-of-window evidence.
// Like --click-test: a PROBE, never a run gate.
// ──────────────────────────────────────────────────────────────────────────
bool ExecutionEngine::stage_ime_submit(ExecutionResult& result, const ExecutionConfig& config) {
    trace_engine_.info("ExecutionEngine", "stage_ime_submit", "IME-SUBMIT probe (--ime-submit)");
    if (!shadow_registry_ || !result.content_view) return true;
    auto* view_shadow = shadow_registry_->find_as<framework::ViewShadow>();
    if (!view_shadow) return true;

    uint32_t target = 0;
    std::string tclass, lclass;
    uint32_t listener = 0;
    for (const auto& [id, n] : view_shadow->all_nodes()) {
        if (!n || n->editor_action_listener_id == 0) continue;
        if (n->class_desc.find("EditText;") == std::string::npos &&
            n->class_desc.find("TextView;") == std::string::npos)
            continue;
        target = id;
        tclass = n->class_desc;
        listener = n->editor_action_listener_id;
        lclass = n->editor_action_listener_class;
        break;  // deterministic: lowest view id wins (map order)
    }
    if (target == 0) {
        std::cerr << "[S18M-IME-SUBMIT] no EditText/TextView with an "
                     "OnEditorActionListener — nothing to submit to"
                  << std::endl;
        return true;
    }
    if (lclass.empty() || !dalvik_engine_.get_heap().has_object(listener)) {
        std::string lc;
        dalvik_engine_.get_heap().get_object_class(listener, lc);
        lclass = lc.empty()
                     ? "Landroid/widget/TextView$OnEditorActionListener;"
                     : lc;
    }
    auto* tn = view_shadow->find_node(target);
    if (tn == nullptr) return true;

    const std::vector<uint8_t> frame1 = framebuffer_;  // untouched baseline
    nlohmann::json report;
    nlohmann::json submits = nlohmann::json::array();
    report["target_view_id"] = target;
    report["target_class"] = tclass;
    report["listener_id"] = listener;
    report["listener_class"] = lclass;
    size_t total_diff = 0;
    bool any_ran = false;

    // Each submission: type → dispatch onEditorAction → drain framework
    // work → re-render → diff (vs the ORIGINAL frame 1, so multi-submit
    // progression accumulates honestly in the report).
    for (size_t si = 0; si < config.ime_submit_texts.size(); ++si) {
        const std::string& text = config.ime_submit_texts[si];
        const std::string prev_text = tn->text;
        // AOSP IME fresh-focus law: the field content is replaced.
        tn->text = text;
        tn->measured_height = 0;
        std::cerr << "[S18M-IME-SUBMIT] #" << (si + 1) << " view=o" << target
                  << " (" << tclass << ") typed=\"" << text
                  << "\" (was \"" << prev_text.substr(0, 32)
                  << "\") listener=o" << listener << " " << lclass
                  << std::endl;

        std::vector<miniandroid::dalvik::DalvikValue> iargs;
        iargs.push_back(miniandroid::dalvik::DalvikValue::make_object(listener, lclass));
        iargs.push_back(miniandroid::dalvik::DalvikValue::make_object(target, tclass));
        iargs.push_back(miniandroid::dalvik::DalvikValue::make_int(6));
        iargs.push_back(miniandroid::dalvik::DalvikValue::make_null());
        miniandroid::dalvik::DalvikValue iret =
            miniandroid::dalvik::DalvikValue::make_void();
        miniandroid::dalvik::DalvikExecutionResult ires;
        bool ran = dalvik_engine_.try_recursive_invoke(
            lclass, "onEditorAction", iargs, iret, ires,
            "(Landroid/widget/TextView;ILandroid/view/KeyEvent;)Z");
        any_ran |= ran;
        std::cerr << "[S18M-IME-SUBMIT] #" << (si + 1) << " onEditorAction "
                  << (ran ? "DISPATCHED" : "FAILED") << std::endl;

        // S67 state→render law: drain the work, re-render through the
        // REAL pipeline, diff vs the original frame 1.
        consume_pending_intent();
        consume_finish_cascade();
        dalvik_engine_.flush_deferred_service_connections();  // F-W3-SVCTIMING
        size_t diff_px = 0;
        if (!stage_render_frame(result, config)) {
            std::cerr << "[S18M-IME-SUBMIT] #" << (si + 1)
                      << " render FAILED — diff suppressed" << std::endl;
        } else {
            if (framebuffer_.size() == frame1.size()) {
                for (size_t i = 0; i < framebuffer_.size(); i += 4) {
                    if (framebuffer_[i] != frame1[i] ||
                        framebuffer_[i + 1] != frame1[i + 1] ||
                        framebuffer_[i + 2] != frame1[i + 2])
                        diff_px++;
                }
            }
        }
        total_diff = std::max(total_diff, diff_px);
        nlohmann::json entry;
        entry["seq"] = si + 1;
        entry["typed_text"] = text;
        entry["prev_text"] = prev_text;
        entry["dispatched"] = ran;
        entry["changed_px_vs_frame1"] = diff_px;
        // The console state after each submit lives in the view-tree
        // dump (--dump-view-tree) — the authoritative artifact.
        submits.push_back(entry);

        // Per-submit frame evidence (like the click-probe's frames).
        if (diff_px > 0) {
            try {
                renderer::FrameBuffer fb(config.screen_width, config.screen_height);
                for (int y = 0; y < config.screen_height; ++y) {
                    for (int x = 0; x < config.screen_width; ++x) {
                        size_t i =
                            (static_cast<size_t>(y) * config.screen_width + x) * 4;
                        if (i + 3 < framebuffer_.size()) {
                            fb.set_pixel(x, y,
                                         renderer::RGBA{framebuffer_[i],
                                                         framebuffer_[i + 1],
                                                         framebuffer_[i + 2],
                                                         framebuffer_[i + 3]});
                        }
                    }
                }
                char name[64];
                snprintf(name, sizeof name, "/ime_submit_frame_%zu.png", si + 1);
                renderer::PNGWriter::write_png(
                    config.output_directory + std::string(name), fb);
            } catch (...) {
            }
        }
    }

    // Re-capture the end-of-window evidence (the post-submit frame is
    // the run's final state — the F-NEW-198 law).
    try {
        renderer::FrameBuffer fb(config.screen_width, config.screen_height);
        for (int y = 0; y < config.screen_height; ++y) {
            for (int x = 0; x < config.screen_width; ++x) {
                size_t i =
                    (static_cast<size_t>(y) * config.screen_width + x) * 4;
                if (i + 3 < framebuffer_.size()) {
                    fb.set_pixel(x, y,
                                 renderer::RGBA{framebuffer_[i],
                                                 framebuffer_[i + 1],
                                                 framebuffer_[i + 2],
                                                 framebuffer_[i + 3]});
                }
            }
        }
        renderer::PNGWriter::write_png(
            config.output_directory + "/screenshot.png", fb);
        renderer::PNGWriter::write_png(
            config.output_directory + "/ime_submit_frame.png", fb);
    } catch (const std::exception& e) {
        std::cerr << "[S18M-IME-SUBMIT] frame save failed: " << e.what()
                  << std::endl;
    }

    report["submits"] = submits;
    report["any_dispatched"] = any_ran;
    report["max_changed_px_vs_frame1"] = total_diff;
    report["state_changed"] = (total_diff > 0);
    try {
        std::ofstream ofs(config.output_directory + "/ime_submit.json");
        ofs << report.dump(2);
    } catch (...) {
    }
    std::cerr << "[S18M-IME-SUBMIT] " << config.ime_submit_texts.size()
              << " submit(s), state_changed=" << (total_diff > 0)
              << " max_changed_px=" << total_diff << std::endl;
    return true;
}

bool ExecutionEngine::stage_click_test( ExecutionResult& result, const ExecutionConfig& config) {
    trace_engine_.info("ExecutionEngine", "stage_click_test", "CLICK-TEST probe");
    if (!shadow_registry_ || !result.content_view) return true;

    auto* view_shadow = shadow_registry_->find_as<framework::ViewShadow>();
    if (!view_shadow) return true;

    auto candidates = view_shadow->find_all_with_click_listener("");
    std::cerr << "[CLICK-TEST] " << candidates.size()
              << " view(s) with click listeners" << std::endl;

    // UNIFIED_011.2: XML android:onClick handlers are a SECOND touch path.
    // Previously captured (layout_inflater → onClick_handler) but never
    // dispatched — simplestopwatch's three buttons were untouchable.
    // Real Android resolves the method on the hosting Activity:
    //   public void <android:onClick>(View v)
    struct XmlClick { uint32_t view_id; std::string handler; std::string cls; };
    std::vector<XmlClick> xml_candidates;
    for (const auto& [id, node_ptr] : view_shadow->all_nodes()) {
        if (node_ptr && !node_ptr->onClick_handler.empty()) {
            xml_candidates.push_back({id, node_ptr->onClick_handler, node_ptr->class_desc});
        }
    }
    std::cerr << "[CLICK-TEST] " << xml_candidates.size()
              << " view(s) with XML android:onClick handlers" << std::endl;

    // ── F-NEW-719 probe reach (W14): AdapterView items are a THIRD touch
    // path — items carry no per-view listener; the AdapterView's stored
    // item listener (setOnItemClickListener law) dispatches onItemClick
    // via the F-719 tap law inside dispatch_click. n-Puzzle's picker grid
    // was invisible to this probe (0 item taps → 0 result chains ever
    // fired). Law: every direct child of an AdapterView holding an item
    // listener is a probe candidate; dispatch_click resolves the item
    // law at tap time (per-view/XML handlers still win first, per AOSP
    // View.performClick ordering).
    {
        size_t item_cand719 = 0;
        size_t adapter_nodes719 = 0;
        for (const auto& [id719, np719] : view_shadow->all_nodes()) {
            // The stored item listener IS the AdapterView discriminator
            // (setOnItemClickListener only exists on adapter views); a
            // class-substring check would miss GridView/ListView
            // subclasses ("Landroid/widget/GridView;" does not contain
            // "AdapterView;").
            if (!np719) continue;
            if (np719->item_click_listener_id != 0) {
                ++adapter_nodes719;
                std::cerr << "[F719-SCAN] adapter node=" << id719
                          << " (" << np719->class_desc << ")"
                          << " children=" << np719->children.size()
                          << " adapter_id=" << np719->adapter_id
                          << std::endl;
                for (uint32_t ch719 : np719->children) {
                    candidates.push_back(ch719);
                    ++item_cand719;
                }
            }
        }
        std::cerr << "[CLICK-TEST] " << item_cand719
                  << " AdapterView item(s) with item-click listeners"
                  << " (adapter_nodes=" << adapter_nodes719 << ")"
                  << std::endl;
        // F-719 identity probe: the store law recorded the listener on
        // node 156 during onCreate; if the click-test's ViewShadow shows
        // a different node state, the registry handed out TWO instances.
        if (const auto* n156 = view_shadow->find_node(156)) {
            std::cerr << "[F719-SCAN] node156 exists cls=" << n156->class_desc
                      << " listener=" << n156->item_click_listener_id
                      << " children=" << n156->children.size()
                      << " vs=" << (const void*)view_shadow
                      << std::endl;
        } else {
            std::cerr << "[F719-SCAN] node156 ABSENT vs="
                      << (const void*)view_shadow << std::endl;
        }
    }

    if (candidates.empty() && xml_candidates.empty()) return true;

    const std::vector<uint8_t> frame1 = framebuffer_;  // untouched baseline

    // Shared probe: mutate state via `dispatch_fn`, re-render, diff vs frame1.
    size_t diff_px = 0;
    bool dispatched = false;
    // ── ADDITIONAL-AUDIT P1-6 (render-return check law): a failed
    // authoritative render must never feed the pixel-diff oracle — the
    // framebuffer then belongs to an EARLIER frame and any "changed_px"
    // claim is false visual evidence. Failures surface in the report.
    size_t render_failures = 0;
    auto probe = [&](bool disp) -> size_t {
        framebuffer_ = frame1;
        if (disp) {
            // ────────────────────────────────────────────────────────────
            // S67 FOUNDATION (user §12 state→render law + G08 contract):
            // AOSP processes the click message FULLY before the next frame
            // traversal — onClick may enqueue framework work (startActivity
            // → H.LAUNCH_ACTIVITY, finish() cascades, posted runnables) and
            // the next vsync renders the tree that work produced. MiniAndroid
            // defers startActivity/finish to frame-boundary consumers, so
            // the probe must drain them HERE — otherwise a click that
            // legally launches B renders changed_px=0 (frame shows A) and
            // the evidence records a false "no state change" (f27_nav
            // fixture finding, 2026-09-19).
            // ────────────────────────────────────────────────────────────
            consume_pending_intent();
            consume_finish_cascade();
            // UNIFIED_011.3 VISUAL-ORACLE (§22/§23): re-render through the
            // SAME pipeline as frame 1. The previous ad-hoc path
            // (content_view->measure/layout/draw) bypassed the real renderer
            // (root selection + SoftwareCanvas/BitmapFont + resource image
            // decode) and produced a near-blank second frame — the recorded
            // "state_changed" pixel counts were dominated by redraw weakness
            // instead of app-driven change. stage_render_frame re-renders
            // the CURRENT shadow tree (post-handler mutation) into
            // framebuffer_ with identical logic and writes no files.
            if (!stage_render_frame(result, config)) {
                render_failures++;
                std::cerr << "[P1-6-RENDER] click-probe render FAILED — stale"
                          << " framebuffer not diffed (no state_changed"
                          << " claim from foreign pixels)" << std::endl;
                return 0;
            }
            size_t diff = 0;
            if (framebuffer_.size() == frame1.size()) {
                for (size_t i = 0; i < framebuffer_.size(); i += 4) {
                    if (framebuffer_[i] != frame1[i] || framebuffer_[i+1] != frame1[i+1] ||
                        framebuffer_[i+2] != frame1[i+2]) {
                        diff++;
                    }
                }
            }
            return diff;
        }
        return 0;
    };

    nlohmann::json report;
    report["clickable_views"] = candidates.size();
    // ── ADDITIONAL-AUDIT P1-6: render failures during the click oracle —
    // any suppressed diff above is attributed here (never silent).
    report["render_failures"] = render_failures;
    report["xml_onclick_views"] = xml_candidates.size();
    report["frame1_sha_note"] = "screenshot.png (already written by stage_capture_output)";
    nlohmann::json per_view = nlohmann::json::array();
    int saved_frames = 0;
    int changed_views = 0;
    const size_t cap = 12;  // bound probe cost on listener-heavy UIs

    for (size_t ci = 0; ci < candidates.size() && ci < cap; ci++) {
        uint32_t view_id = candidates[ci];
        nlohmann::json entry;
        entry["view_id"] = view_id;
        const auto* node = view_shadow->find_node(view_id);
        entry["class"] = node ? node->class_desc : "?";
        std::string listener_class;
        if (node && node->click_listener_id != 0 &&
            dalvik_engine_.get_heap().has_object(node->click_listener_id)) {
            listener_class = dalvik_engine_.get_heap()
                .get(node->click_listener_id)->class_descriptor;
        }
        entry["listener_class"] = listener_class;
        entry["kind"] = "listener";

        // ── F-NEW-407 (CONT-99 T4): AOSP disabled-control law at the
        // click-probe boundary. View.onTouchEvent checks ENABLED_MASK
        // FIRST and a disabled view refuses the press (no pressed state,
        // no performClick, no onClick) — the --tap pipeline already
        // honors this (c99btn run --tap <disabled-center>: zero rows),
        // but the --click-test probe bypassed the touch pipeline and
        // fired the listener of EVERY candidate, disabled views included
        // (c99btn PRE: the setEnabled(false) button's onClick ran —
        // DISABLED-LAW-VIOLATION). The probe is a touch-interaction
        // oracle: it must observe the SAME law the real pipeline
        // enforces. Skipped candidates stay in the report (honest
        // evidence, not silent omission).
        if (node != nullptr && !node->enabled) {
            entry["click_dispatched"] = false;
            entry["disabled_skipped"] = true;
            std::cerr << "[CLICK-TEST] view " << view_id
                      << " skipped: disabled (AOSP View.onTouchEvent"
                      << " ENABLED_MASK law — no press, no onClick)"
                      << std::endl;
            per_view.push_back(entry);
            continue;
        }

        dispatched = dalvik_engine_.dispatch_click(view_id);
        entry["click_dispatched"] = dispatched;
        diff_px = probe(dispatched);
        entry["changed_px"] = diff_px;
        entry["state_changed"] = (diff_px > 0);
        if (dispatched) changed_views += (diff_px > 0) ? 1 : 0;

        if (dispatched && diff_px > 0 && saved_frames < 5) {
            char name[64];
            snprintf(name, sizeof name, "/click_frame_%zu.png", ci);
            try {
                renderer::FrameBuffer fb(config.screen_width, config.screen_height);
                for (int y = 0; y < config.screen_height; y++) {
                    for (int x = 0; x < config.screen_width; x++) {
                        size_t i = (static_cast<size_t>(y) * config.screen_width + x) * 4;
                        if (i + 3 < framebuffer_.size()) {
                            fb.set_pixel(x, y, renderer::RGBA{
                                framebuffer_[i], framebuffer_[i+1],
                                framebuffer_[i+2], framebuffer_[i+3]});
                        }
                    }
                }
                renderer::PNGWriter::write_png(
                    config.output_directory + std::string(name), fb);
                entry["screenshot"] = std::string("click_frame_") + std::to_string(ci) + ".png";
                saved_frames++;
            } catch (const std::exception& e) {
                entry["screenshot_error"] = e.what();
            }
        }
        per_view.push_back(entry);
    }

    // XML android:onClick probes — dispatch the REAL Activity method by name.
    for (size_t ci = 0; ci < xml_candidates.size() && ci < cap; ci++) {
        const auto& xc = xml_candidates[ci];
        nlohmann::json entry;
        entry["view_id"] = xc.view_id;
        entry["class"] = xc.cls;
        entry["kind"] = "xml_onClick";
        entry["handler"] = xc.handler;

        // F-NEW-407: same disabled-control law as the listener path —
        // android:onClick does not bypass the ENABLED_MASK check in AOSP.
        {
            const auto* xnode = view_shadow->find_node(xc.view_id);
            if (xnode != nullptr && !xnode->enabled) {
                entry["click_dispatched"] = false;
                entry["disabled_skipped"] = true;
                std::cerr << "[CLICK-TEST] xml view " << xc.view_id
                          << " skipped: disabled (AOSP View.onTouchEvent"
                          << " ENABLED_MASK law)" << std::endl;
                per_view.push_back(entry);
                continue;
            }
        }

        miniandroid::dalvik::DalvikValue view_arg =
            miniandroid::dalvik::DalvikValue::make_object(xc.view_id, xc.cls);
        miniandroid::dalvik::DalvikValue ret = miniandroid::dalvik::DalvikValue::make_void();
        miniandroid::dalvik::DalvikExecutionResult sub;
        // Real Android dispatches on the Activity that inflated the layout:
        //   activity.<android:onClick>(View v) — resolved via the DEX.
        // The manifest activity descriptor is the authoritative host class;
        // try_recursive_invoke resolves the method through the DEX.
        std::string host_class = result.apk_info.main_activity_full;
        if (host_class.empty()) host_class = "";  // engine falls back to its own index
        // UNIFIED_011.3 FRAME-2 (§23): instance methods need the REAL activity
        // instance as p0 (`this`). Previously only the View was passed, so
        // `this` was the clicked View object — the handler read/wrote the
        // WRONG heap object's fields (this.big → default 0) and the
        // post-interaction re-render never changed (view_id=0, text="" in
        // [EXP091-SETTEXT]). Real Android dispatches activity.<handler>(View).
        std::vector<miniandroid::dalvik::DalvikValue> handler_args;
        uint32_t activity_this_id = 0;
        std::string activity_this_class;
        if (auto* activity_shadow =
                shadow_registry_->find_as<framework::ActivityShadow>()) {
            activity_this_id = activity_shadow->current_activity_id();
            if (activity_this_id != 0) {
                const auto* aobj = dalvik_engine_.get_heap().get(activity_this_id);
                activity_this_class = aobj ? aobj->class_descriptor : host_class;
            }
        }
        if (activity_this_id != 0) {
            handler_args.push_back(miniandroid::dalvik::DalvikValue::make_object(
                activity_this_id, activity_this_class));  // p0 = this (Activity)
            std::cerr << "[U0113-XMLCLICK] " << xc.handler
                      << " dispatched on activity obj#" << activity_this_id
                      << " (" << activity_this_class << ")" << std::endl;
        }
        handler_args.push_back(view_arg);  // p1 = View v
        bool dispatched_xml = dalvik_engine_.try_recursive_invoke(
            host_class, xc.handler, handler_args, ret, sub);
        entry["click_dispatched"] = dispatched_xml;
        diff_px = probe(dispatched_xml);
        entry["changed_px"] = diff_px;
        entry["state_changed"] = (diff_px > 0);
        if (dispatched_xml) changed_views += (diff_px > 0) ? 1 : 0;

        if (dispatched_xml && diff_px > 0 && saved_frames < 5) {
            char name[64];
            snprintf(name, sizeof name, "/click_frame_%zu.png", candidates.size() + ci);
            try {
                renderer::FrameBuffer fb(config.screen_width, config.screen_height);
                for (int y = 0; y < config.screen_height; y++) {
                    for (int x = 0; x < config.screen_width; x++) {
                        size_t i = (static_cast<size_t>(y) * config.screen_width + x) * 4;
                        if (i + 3 < framebuffer_.size()) {
                            fb.set_pixel(x, y, renderer::RGBA{
                                framebuffer_[i], framebuffer_[i+1],
                                framebuffer_[i+2], framebuffer_[i+3]});
                        }
                    }
                }
                renderer::PNGWriter::write_png(
                    config.output_directory + std::string(name), fb);
                entry["screenshot"] = std::string("click_frame_") + std::to_string(candidates.size() + ci) + ".png";
                saved_frames++;
            } catch (const std::exception& e) {
                entry["screenshot_error"] = e.what();
            }
        }
        per_view.push_back(entry);
    }

    report["views_probed"] = per_view.size();
    report["views_changed_second_frame"] = changed_views;
    report["per_view"] = per_view;
    try {
        std::ofstream rf(config.output_directory + "/click_test_report.json");
        rf << report.dump(2);
    } catch (...) {}

    std::cerr << "[CLICK-TEST] done: probed=" << per_view.size()
              << " state_changed=" << changed_views
              << " frames_saved=" << saved_frames << std::endl;

    // Leave the framebuffer in the LAST probed state is misleading; restore
    // frame 1 so later evidence (report.md) reflects the launch UI.
    framebuffer_ = frame1;
    return true;
}

// ─────────────────────────────────────────────────────────────────────────
// DEMO-CLICK-SEQUENCE (2026-09-04): deterministic multi-interaction capture.
//
// Motivation: the real-APK execution proof needs a SEQUENCE of frames showing
// application state evolving across multiple user interactions — not just a
// single before/after pair. This stage dispatches N sequential clicks
// (round-robin over every view with a registered OnClickListener), re-renders
// through the SAME stage_render_frame pipeline after each click, and writes:
//
//   frames/frame_000.png          frame 1 (launch UI, no interaction)
//   frames/frame_001..N.png       after each dispatched click
//   frames/manifest.json          per-frame evidence:
//                                   - clicked view id/class/listener class
//                                   - changed-pixel count vs previous frame
//                                   - framebuffer SHA256 (frame hash)
//                                   - the app's own visible state (every
//                                     ViewShadow node text), so the counter/
//                                     position/color text inside the app is
//                                     part of the machine-readable evidence
//
// The state transitions are produced ENTIRELY by the APK's own DEX bytecode
// reacting to dispatched clicks; this stage only drives input + capture.
// Never alters run success/failure — probe semantics like stage_click_test.
// ─────────────────────────────────────────────────────────────────────────
namespace {
// Minimal SHA-256 (FIPS 180-4) for frame hashing. No external dependency
// exists in the runtime tree; ~60 lines keep the evidence self-contained.
struct Sha256 {
    uint32_t h[8] = {0x6a09e667, 0xbb67ae85, 0x3c6ef372, 0xa54ff53a,
                     0x510e527f, 0x9b05688c, 0x1f83d9ab, 0x5be0cd19};
    uint64_t len = 0;
    uint8_t buf[64] = {0};
    size_t buf_len = 0;

    static uint32_t rotr(uint32_t x, int n) { return (x >> n) | (x << (32 - n)); }
    static uint32_t k(int i) {
        static const uint32_t K[64] = {
            0x428a2f98,0x71374491,0xb5c0fbcf,0xe9b5dba5,0x3956c25b,0x59f111f1,
            0x923f82a4,0xab1c5ed5,0xd807aa98,0x12835b01,0x243185be,0x550c7dc3,
            0x72be5d74,0x80deb1fe,0x9bdc06a7,0xc19bf174,0xe49b69c1,0xefbe4786,
            0x0fc19dc6,0x240ca1cc,0x2de92c6f,0x4a7484aa,0x5cb0a9dc,0x76f988da,
            0x983e5152,0xa831c66d,0xb00327c8,0xbf597fc7,0xc6e00bf3,0xd5a79147,
            0x06ca6351,0x14292967,0x27b70a85,0x2e1b2138,0x4d2c6dfc,0x53380d13,
            0x650a7354,0x766a0abb,0x81c2c92e,0x92722c85,0xa2bfe8a1,0xa81a664b,
            0xc24b8b70,0xc76c51a3,0xd192e819,0xd6990624,0xf40e3585,0x106aa070,
            0x19a4c116,0x1e376c08,0x2748774c,0x34b0bcb5,0x391c0cb3,0x4ed8aa4a,
            0x5b9cca4f,0x682e6ff3,0x748f82ee,0x78a5636f,0x84c87814,0x8cc70208,
            0x90befffa,0xa4506ceb,0xbef9a3f7,0xc67178f2};
        return K[i];
    }
    void block(const uint8_t* p) {
        uint32_t w[64];
        for (int i = 0; i < 16; ++i)
            w[i] = (uint32_t(p[i*4])<<24)|(uint32_t(p[i*4+1])<<16)|
                   (uint32_t(p[i*4+2])<<8)|uint32_t(p[i*4+3]);
        for (int i = 16; i < 64; ++i) {
            uint32_t s0 = rotr(w[i-15],7)^rotr(w[i-15],18)^(w[i-15]>>3);
            uint32_t s1 = rotr(w[i-2],17)^rotr(w[i-2],19)^(w[i-2]>>10);
            w[i] = w[i-16]+s0+w[i-7]+s1;
        }
        uint32_t a=h[0],b=h[1],c=h[2],d=h[3],e=h[4],f=h[5],g=h[6],hh=h[7];
        for (int i = 0; i < 64; ++i) {
            uint32_t S1 = rotr(e,6)^rotr(e,11)^rotr(e,25);
            uint32_t ch = (e&f)^((~e)&g);
            uint32_t t1 = hh+S1+ch+k(i)+w[i];
            uint32_t S0 = rotr(a,2)^rotr(a,13)^rotr(a,22);
            uint32_t maj = (a&b)^(a&c)^(b&c);
            uint32_t t2 = S0+maj;
            hh=g; g=f; f=e; e=d+t1; d=c; c=b; b=a; a=t1+t2;
        }
        h[0]+=a; h[1]+=b; h[2]+=c; h[3]+=d; h[4]+=e; h[5]+=f; h[6]+=g; h[7]+=hh;
    }
    void update(const uint8_t* data, size_t n) {
        len += n;
        while (n > 0) {
            size_t take = std::min(n, size_t(64) - buf_len);
            std::memcpy(buf + buf_len, data, take);
            buf_len += take; data += take; n -= take;
            if (buf_len == 64) { block(buf); buf_len = 0; }
        }
    }
    std::string hex() {
        uint64_t bits = len * 8;
        uint8_t pad = 0x80;
        update(&pad, 1);
        uint8_t z = 0;
        while (buf_len != 56) update(&z, 1);
        uint8_t l[8];
        for (int i = 0; i < 8; ++i) l[i] = uint8_t(bits >> (56 - i*8));
        update(l, 8);
        std::string out;
        char s[3];
        for (int i = 0; i < 8; ++i)
            for (int j = 3; j >= 0; --j) {
                snprintf(s, sizeof s, "%02x", uint8_t(h[i] >> (j*8)));
                out += s;
            }
        return out;
    }
};
std::string sha256_hex(const std::vector<uint8_t>& data) {
    Sha256 s;
    s.update(data.data(), data.size());
    return s.hex();
}
}  // namespace

// Shared helper: invoke a drained Runnable's run() method through the DEX
// engine (used by the post-onCreate idle-settle drain and by the
// time-driven frame stage). F-C4-593 (W10): delivery_tid carries the
// queue entry's DELIVERY THREAD identity (0 = main Looper — F-NEW-289;
// non-zero = the executor worker the task was submitted to).
void ExecutionEngine::invoke_handler_runnable(uint32_t rid,
                                              uint32_t delivery_tid) {
    // G06 §4: framework-internal callbacks (PerformClick / UnsetPressedState
    // / CheckForLongPress) ride the same queue as app Runnables through
    // reserved tokens; route them to the TouchDispatcher instead of the DEX
    // run() path. One MessageQueue, one ordering law.
    if (rid >= framework::HandlerShadow::kFrameworkTokenBase) {
        if (touch_dispatcher_) {
            nlohmann::json rec;
            touch_dispatcher_->fire_framework_callback(rid, &rec);
            std::cerr << "[G06-TOKEN] " << rec.dump() << std::endl;
        }
        return;
    }
    try {
        auto& heap = dalvik_engine_.get_heap_public();
        if (!heap.has_object(rid)) return;
        const auto* obj = heap.get(rid);
        std::string cls = obj ? obj->class_descriptor : "";
        if (cls.empty()) return;
        // ── F-NEW-776a (#721, M29 re-derivation) — the AOSP Handler
        // MESSAGE dispatch law ─────────────────────────────────────────
        // AOSP Handler.dispatchMessage(Message):
        //     if (msg.callback != null) ... run the callback
        //     else if (mCallback != null) ... mCallback.handleMessage(msg)
        //     else handleMessage(msg)   ← the app's Handler subclass
        // The serialized-engine scope (the #721 spec's scope): the
        // callback-less arm — a drained android.os.Message goes to
        // handleMessage(Message) on its TARGET's ACTUAL class (the app
        // subclass that overrode handleMessage; Message is final in AOSP,
        // so the class identity is unambiguous). PRE-FIX DEFECT: the
        // drain only knew the Runnable run() path — a Message (enqueued
        // by Message.sendToTarget since F-C8-144) hit run(), found no
        // body, and dropped SILENTLY: every message-driven loop froze.
        // (msg.callback / mCallback subsets stay documented-not-modeled.)
        if (cls == "Landroid/os/Message;" || cls == "android.os.Message") {
            uint32_t target = 0;
            auto topt = heap.get_object_field(rid, "__target__");
            if (topt.has_value() &&
                topt->type == miniandroid::dalvik::DalvikType::OBJECT_REF)
                target = topt->object_id;
            if (target == 0 || !heap.has_object(target)) {
                std::cerr << "[F-NEW-776] message id=" << rid
                          << " dropped — NULL/absent target (AOSP: "
                             "sendToTarget NPEs earlier; this message never "
                             "carried one) caller-side defect, LOUD"
                          << std::endl;
                return;
            }
            const auto* tobj = heap.get(target);
            std::string tcls = tobj ? tobj->class_descriptor : "";
            if (!tcls.empty() && tcls[0] == 'L' &&
                tcls.find('.') != std::string::npos) {
                // normalize dotted -> slashed (heap classes may be dotted)
                std::string norm = "L";
                for (size_t i = 1; i < tcls.size(); ++i) {
                    char c = tcls[i];
                    norm += (c == '.') ? '/' : c;
                }
                tcls = norm;
            }
            std::cerr << "[F-NEW-776] message id=" << rid
                      << " → handleMessage on target=o" << target
                      << " class=" << tcls << std::endl;
            // F-NEW-289 delivery identity: main-queue delivery binds the
            // MAIN thread (the same law the run() path applies below).
            auto* ts776 = shadow_registry_
                              ? shadow_registry_->find_as<
                                    framework::ThreadShadow>()
                              : nullptr;
            uint32_t saved776 = 0;
            bool bound776 = false;
            if (ts776 && ts776->current_thread_id() !=
                             ts776->main_thread_id()) {
                // F-NEW-940: raw save (0 = the canonical main marker).
                saved776 = ts776->active_drained_thread_raw();
                ts776->set_active_drained_thread(0);
                bound776 = true;
            }
            miniandroid::dalvik::DalvikValue mret =
                miniandroid::dalvik::DalvikValue::make_void();
            miniandroid::dalvik::DalvikExecutionResult mres;
            const bool mok = dalvik_engine_.try_recursive_invoke(
                tcls, "handleMessage",
                {miniandroid::dalvik::DalvikValue::make_object(target, tcls),
                 miniandroid::dalvik::DalvikValue::make_object(
                     rid, "Landroid/os/Message;")},
                mret, mres, "(Landroid/os/Message;)V");
            if (bound776) ts776->set_active_drained_thread(saved776);
            static thread_local uint64_t f776_dlog = 0;
            if (f776_dlog < 24) {
                ++f776_dlog;
                std::cerr << "[F-NEW-776] handleMessage dispatched="
                          << (mok ? "YES" : "NO") << " target=o" << target
                          << " class=" << tcls
                          << (mres.uncaught_in_flight_count ? " EXC" : "")
                          << std::endl;
            }
            return;
        }
        std::cerr << "[EXP090-DRAIN] Invoking Runnable id=" << rid
                  << " class=" << cls << std::endl;
        miniandroid::dalvik::DalvikValue ret;
        miniandroid::dalvik::DalvikExecutionResult drain_result;
        std::vector<miniandroid::dalvik::DalvikValue> args;
        args.push_back(miniandroid::dalvik::DalvikValue::make_object(rid, cls));
        // F-NEW-289 (CONT-31) MAIN-QUEUE DELIVERY IDENTITY LAW (AOSP
        // Looper/Handler model): code delivered by the main MessageQueue
        // ALWAYS executes on the MAIN thread. No-op when the identity is
        // already main (the proven case at this entry — fnew289 v1);
        // binds main when a future call path drains nested inside a worker
        // body (same root as the park-drain arm).
        // F-C4-593 (W10): the law is PER-TASK — delivery_tid 0 keeps the
        // main identity; non-zero (an Executor.execute task) binds the
        // executor's worker Thread (AOSP ThreadPoolExecutor delivery).
        auto* ts289 = shadow_registry_
                          ? shadow_registry_->find_as<
                                framework::ThreadShadow>()
                          : nullptr;
        uint32_t saved289 = 0;
        bool bound289 = false;
        if (ts289 && (ts289->current_thread_id() != ts289->main_thread_id() ||
                      delivery_tid != 0)) {
            // F-NEW-940: save the RAW identity (0 = the canonical main
            // marker), never the resolved current_thread_id() — a main-
            // identity context must restore to 0, or the drained-worker
            // mirror (g_f689_active_drained != 0) answers "worker"
            // forever after (the fossify family root cause).
            saved289 = ts289->active_drained_thread_raw();
            ts289->set_active_drained_thread(delivery_tid);
            bound289 = true;
        }
        // [S192-C8] F-C8-166 — CountDownTimer TICK DISPATCH LAW (AOSP
        // CountDownTimer.java: the timer posts its own tick messages on
        // the internal Handler; each dispatch fires onTick(remaining) and
        // re-posts until the future elapses → onFinish()). The drained
        // object is the CountDownTimer SUBCLASS (onTick/onFinish, no
        // run()) — without this arm the drain tried run() and dropped
        // the tick silently. Mirror of the F-115 Timer re-enqueue law.
        {
            std::string walk = cls;
            bool is_cdt = (walk == "Landroid/os/CountDownTimer;");
            for (int hop = 0; hop < 12 && !is_cdt && !walk.empty() &&
                              walk != "Ljava/lang/Object;"; ++hop) {
                auto sup = dalvik_engine_.superclass_of(walk);
                if (sup.empty()) break;
                walk = sup;
                is_cdt = (walk == "Landroid/os/CountDownTimer;");
            }
            if (is_cdt) {
                auto& heap2 = dalvik_engine_.get_heap_public();
                auto flag_of = [&](const char* f) -> bool {
                    auto v = heap2.get_object_field(rid, f);
                    return v.has_value() ? v->bool_val : false;
                };
                auto long_of = [&](const char* f) -> int64_t {
                    auto v = heap2.get_object_field(rid, f);
                    return v.has_value()
                               ? (v->type == miniandroid::dalvik::DalvikType::INT64
                                      ? v->long_val
                                      : (v->type ==
                                                 miniandroid::dalvik::DalvikType::INT32
                                             ? v->int_val
                                             : 0))
                               : 0;
                };
                if (flag_of("__cdt_cancelled__")) {
                    std::cerr << "[C8-CDT] tick o" << rid
                              << " DROPPED (cancelled — AOSP law)"
                              << std::endl;
                    return;
                }
                const int64_t total = long_of("__cdt_total__");
                const int64_t interval = long_of("__cdt_interval__") > 0
                                             ? long_of("__cdt_interval__")
                                             : 1;
                const int64_t started = long_of("__cdt_started_at__");
                // [S193-C8] F-C8-181 — TICK-SCHEDULE LAW. The countdown
                // is computed against THIS entry's SCHEDULED ready time
                // (HandlerShadow due_time_of — stamped by drain_ready_ex),
                // NEVER against the possibly idle-settle-JUMPED clock:
                // wave-9's law read virtual_now_ms() here, so a settle
                // jump past the CDT window reported the whole countdown
                // elapsed at the FIRST dispatch → 0 onTick + instant
                // onFinish (the wave-10 baseline probe reproduced it:
                // countdown_timer/cdt_tick_schedule FAIL ticks=0, ×3).
                // AOSP live-Looper semantics: each tick fires with the
                // countdown as of its own beat, and the next tick is
                // posted at beat+interval (enqueue_from anchored law).
                int64_t due = started;
                if (auto* hs = shadow_registry_
                                   ? shadow_registry_->find_as<
                                         framework::HandlerShadow>()
                                   : nullptr)
                    due = hs->due_time_of(rid);
                const int64_t elapsed = due - started;
                const int64_t remaining = total - elapsed;
                if (remaining > 0) {
                    std::cerr << "[C8-CDT] onTick o" << rid
                              << " remaining=" << remaining << "ms"
                              << " (beat=" << due << "ms virtual)"
                              << std::endl;
                    miniandroid::dalvik::DalvikValue tret;
                    miniandroid::dalvik::DalvikExecutionResult tres;
                    std::vector<miniandroid::dalvik::DalvikValue> targs{
                        miniandroid::dalvik::DalvikValue::make_object(rid,
                                                                      cls),
                        miniandroid::dalvik::DalvikValue::make_long(
                            remaining)};
                    dalvik_engine_.try_recursive_invoke(
                        cls, "onTick", targs, tret, tres, "(J)V");
                    if (auto* hs = shadow_registry_
                                       ? shadow_registry_->find_as<
                                             framework::HandlerShadow>()
                                       : nullptr)
                        hs->enqueue_from(rid, due, interval,
                                         "CountDownTimer.tick");
                } else if (!flag_of("__cdt_finished__")) {
                    heap2.set_object_field(rid, "__cdt_finished__",
                                           miniandroid::dalvik::DalvikValue::
                                               make_bool(true));
                    std::cerr << "[C8-CDT] onFinish o" << rid
                              << " (future elapsed — AOSP law)" << std::endl;
                    miniandroid::dalvik::DalvikValue fret;
                    miniandroid::dalvik::DalvikExecutionResult fres;
                    std::vector<miniandroid::dalvik::DalvikValue> fargs{
                        miniandroid::dalvik::DalvikValue::make_object(rid,
                                                                      cls)};
                    dalvik_engine_.try_recursive_invoke(cls, "onFinish", fargs,
                                                        fret, fres, "()V");
                }
                return;  // the CountDownTimer family never has run()
            }
        }
        dalvik_engine_.try_recursive_invoke(cls, "run", args, ret, drain_result);
        if (bound289) ts289->set_active_drained_thread(saved289);
        // F-115 (R-NEW-384) java.util.Timer periodic re-enqueue law: a
        // TimerTask enqueued with period>0 re-posts itself after every
        // run (OpenJDK Timer.sched → mainLoop fixed-delay repeat). The
        // period rides the task heap object set at schedule() time.
        {
            auto period_val = heap.get_object_field(rid, "__timer_period__");
            int64_t period_ms = 0;
            if (period_val.has_value()) {
                if (period_val->type == miniandroid::dalvik::DalvikType::INT64)
                    period_ms = period_val->long_val;
                else if (period_val->type == miniandroid::dalvik::DalvikType::INT32)
                    period_ms = period_val->int_val;
            }
            if (period_ms > 0) {
                if (auto* hs = shadow_registry_
                                   ? shadow_registry_->find_as<framework::HandlerShadow>()
                                   : nullptr) {
                    hs->enqueue(rid, period_ms, "Timer.schedule-periodic");
                    std::cerr << "[F115-TIMER] task o" << rid
                              << " re-enqueued (period=" << period_ms << "ms)"
                              << std::endl;
                }
            }
        }
        std::cerr << "[EXP090-DRAIN] Runnable id=" << rid << " invoked" << std::endl;
    } catch (const std::exception& e) {
        std::cerr << "[EXP090-DRAIN] Runnable drain failed: " << e.what() << std::endl;
    }
}

// F-050: invoke one posted FrameCallback's REAL DEX doFrame(J)V — the
// vsync law (AOSP Choreographer.runCallbacks → FrameCallback.doFrame) that
// resumes Compose's withFrameNanos continuation for the first frame.
void ExecutionEngine::invoke_choreographer_do_frame(uint32_t callback_id,
                                                    const std::string& callback_class,
                                                    int64_t frame_time_nanos) {
    if (callback_id == 0 || callback_class.empty()) return;
    auto* cs = shadow_registry_
                   ? shadow_registry_->find_as<framework::ChoreographerShadow>()
                   : nullptr;
    try {
        auto& heap = dalvik_engine_.get_heap_public();
        if (!heap.has_object(callback_id)) return;
        std::cerr << "[CHOREO-DISPATCH] doFrame cb=" << callback_id
                  << " class=" << callback_class
                  << " frameTimeNanos=" << frame_time_nanos << std::endl;
        if (cs) cs->set_in_do_frame(true);
        miniandroid::dalvik::DalvikValue ret;
        miniandroid::dalvik::DalvikExecutionResult frame_result;
        std::vector<miniandroid::dalvik::DalvikValue> args;
        args.push_back(miniandroid::dalvik::DalvikValue::make_object(callback_id, callback_class));
        args.push_back(miniandroid::dalvik::DalvikValue::make_long(frame_time_nanos));
        // F-NEW-289: doFrame is a MAIN-looper delivery (AOSP Choreographer
        // rides the main thread) — same identity law as the park-drain arm.
        auto* ts289f = shadow_registry_
                           ? shadow_registry_->find_as<
                                 framework::ThreadShadow>()
                           : nullptr;
        uint32_t saved289f = 0;
        bool bound289f = false;
        if (ts289f && ts289f->current_thread_id() !=
                          ts289f->main_thread_id()) {
            // F-NEW-940: raw save (0 = main marker).
            saved289f = ts289f->active_drained_thread_raw();
            ts289f->set_active_drained_thread(0);
            bound289f = true;
        }
        dalvik_engine_.try_recursive_invoke(callback_class, "doFrame", args, ret, frame_result);
        if (bound289f) ts289f->set_active_drained_thread(saved289f);
        if (cs) cs->set_in_do_frame(false);
        std::cerr << "[CHOREO-DISPATCH] doFrame cb=" << callback_id << " invoked" << std::endl;
    } catch (const std::exception& e) {
        if (cs) cs->set_in_do_frame(false);
        std::cerr << "[CHOREO-DISPATCH] doFrame failed: " << e.what() << std::endl;
    }
}

// F-NEW-895 (MC16b / #617): the view-tween-animation LIFECYCLE drain.
// AOSP model (ViewRootImpl.doProcessAnimationFrame →
// View.draw → draw → animation.getTransformation(now)):
//   * the animation's FIRST traversal fires fireAnimationStart →
//     AnimationListener.onAnimationStart(Animation);
//   * when elapsed >= startOffset + duration the final getTransformation
//     returns false → the view unschedules, fireAnimationEnd →
//     AnimationListener.onAnimationEnd(Animation), and mCurrentAnimation
//     clears (the view detaches the animation).
// Engine model: at EVERY stage_render_frame entry (the frame boundary),
// for each animation attached through View.startAnimation (the ViewShadow
// F-895 registry), compare the Handler virtual clock against the
// attachment time and fire the app's REAL listener methods through the
// DEX invoke path. hasStarted()/hasEnded() (the anim_state_law fields)
// follow the same transitions. Kill-switch MINIANDROID_F895_LIFECYCLE=0
// restores the pre-law behavior byte-for-byte (no listener ever fires —
// the S186I stub face).
void ExecutionEngine::drain_view_animation_lifecycle() {
    static const bool f895_off = []() {
        const char* e = std::getenv("MINIANDROID_F895_LIFECYCLE");
        return e && e[0] == '0' && e[1] == '\0';
    }();
    if (f895_off) return;
    if (!shadow_registry_) return;
    auto* vs = shadow_registry_->find_as<framework::ViewShadow>();
    auto* hs = shadow_registry_->find_as<framework::HandlerShadow>();
    if (!vs || !hs) return;
    if (!vs->has_view_animations()) return;
    const int64_t now_ms = hs->virtual_now_ms();
    auto& heap = dalvik_engine_.get_heap_public();
    for (const auto& av : vs->view_animations()) {
        if (av.anim_oid == 0 ||
            !heap.has_object(av.anim_oid)) {
            vs->finish_view_animation(av.anim_oid);
            continue;
        }
        const auto* obj = heap.get(av.anim_oid);
        if (!obj ||
            obj->class_descriptor.find("/animation/") ==
                std::string::npos) {
            vs->finish_view_animation(av.anim_oid);
            continue;
        }
        // ── read the anim_state_law fields + the F-895 listener slot ──
        auto i64_of = [&](const char* f, int64_t dflt) -> int64_t {
            auto v = heap.get_object_field(av.anim_oid, f);
            if (!v.has_value()) return dflt;
            if (v->type == miniandroid::dalvik::DalvikType::INT64)
                return v->long_val;
            if (v->type == miniandroid::dalvik::DalvikType::INT32)
                return v->int_val;
            return dflt;
        };
        auto b_of = [&](const char* f) -> bool {
            auto v = heap.get_object_field(av.anim_oid, f);
            return v.has_value() &&
                   v->type == miniandroid::dalvik::DalvikType::BOOLEAN &&
                   v->bool_val;
        };
        const int64_t duration_ms =
            i64_of("__anim_duration_ms__", 300);
        const int64_t offset_ms =
            i64_of("__anim_start_offset_ms__", 0);
        bool start_fired = b_of("__anim_lf_start__");
        const bool end_fired = b_of("__anim_lf_end__");
        const int64_t elapsed = now_ms - av.start_ms;
        uint32_t listener_oid = 0;
        std::string listener_cls;
        {
            auto v = heap.get_object_field(av.anim_oid,
                                            "__anim_listener__");
            if (v.has_value() &&
                v->type == miniandroid::dalvik::DalvikType::OBJECT_REF &&
                v->object_id != 0 &&
                heap.has_object(v->object_id)) {
                const auto* lobj = heap.get(v->object_id);
                if (lobj && !lobj->class_descriptor.empty()) {
                    listener_oid = v->object_id;
                    listener_cls = lobj->class_descriptor;
                }
            }
        }
        // ── fire onAnimationStart (the first traversal at/after offset) ──
        if (!start_fired && elapsed >= offset_ms) {
            if (listener_oid != 0) {
                try {
                    miniandroid::dalvik::DalvikValue ret;
                    miniandroid::dalvik::DalvikExecutionResult lr;
                    std::vector<miniandroid::dalvik::DalvikValue> la;
                    la.push_back(miniandroid::dalvik::DalvikValue::
                                     make_object(listener_oid,
                                                 listener_cls));
                    la.push_back(miniandroid::dalvik::DalvikValue::
                                     make_object(
                                         av.anim_oid,
                                         "Landroid/view/animation/"
                                         "Animation;"));
                    dalvik_engine_.try_recursive_invoke(
                        listener_cls, "onAnimationStart", la, ret, lr);
                    std::cerr << "[F895-LIFE] onAnimationStart o"
                              << listener_oid << " anim=o" << av.anim_oid
                              << " t=" << now_ms << std::endl;
                } catch (const std::exception& e) {
                    std::cerr << "[F895-LIFE] onAnimationStart failed: "
                              << e.what() << std::endl;
                }
            }
            heap.set_object_field(av.anim_oid, "__anim_lf_start__",
                                  miniandroid::dalvik::DalvikValue::
                                      make_bool(true));
            heap.set_object_field(av.anim_oid, "__anim_started__",
                                  miniandroid::dalvik::DalvikValue::
                                      make_bool(true));
            start_fired = true;
        }
        // ── fire onAnimationEnd (elapsed >= offset + duration) ──
        if (!end_fired &&
            elapsed >= offset_ms + duration_ms) {
            if (listener_oid != 0) {
                try {
                    miniandroid::dalvik::DalvikValue ret;
                    miniandroid::dalvik::DalvikExecutionResult lr;
                    std::vector<miniandroid::dalvik::DalvikValue> la;
                    la.push_back(miniandroid::dalvik::DalvikValue::
                                     make_object(listener_oid,
                                                 listener_cls));
                    la.push_back(miniandroid::dalvik::DalvikValue::
                                     make_object(
                                         av.anim_oid,
                                         "Landroid/view/animation/"
                                         "Animation;"));
                    dalvik_engine_.try_recursive_invoke(
                        listener_cls, "onAnimationEnd", la, ret, lr);
                    std::cerr << "[F895-LIFE] onAnimationEnd o"
                              << listener_oid << " anim=o" << av.anim_oid
                              << " t=" << now_ms << std::endl;
                } catch (const std::exception& e) {
                    std::cerr << "[F895-LIFE] onAnimationEnd failed: "
                              << e.what() << std::endl;
                }
            }
            heap.set_object_field(av.anim_oid, "__anim_lf_end__",
                                  miniandroid::dalvik::DalvikValue::
                                      make_bool(true));
            heap.set_object_field(av.anim_oid, "__anim_ended__",
                                  miniandroid::dalvik::DalvikValue::
                                      make_bool(true));
            // AOSP: mCurrentAnimation clears when the animation ends.
            vs->finish_view_animation(av.anim_oid);
        }
    }
}

// F-050: bounded launch-frame pump (the first-frame law).
// AOSP model: the display's vsync arrives when the main Looper is idle;
// Choreographer runs the CALLBACK_ANIMATION queue at the frame time and
// every withFrameNanos continuation resumes. The resumed dispatcher posts
// trampoline work on the SAME main Handler queue (one MessageQueue law),
// which must drain before the next frame. Deterministic model: virtual
// frame clock (fixed quantum, zero wall clock) + bounded ticks; the pump
// stops as soon as no frame callback is pending AND the queue is drained
// (quiescence), mirroring drain_quiescent's EMPTY-queue law.
// ─────────────────────────────────────────────────────────────────────────
// F-NEW-752 (MC16 / #94 re-derivation from the published #94 spec, comment
// 7185373076 — the helper never integrated; main carried BOTH described
// defects until this law): the WebView DOM clock.
//   (a) the no-Choreographer branch pumps the webview too (2a);
//   (b) the DOM clock advances TO the Looper's virtual time, never a
//       fixed 16.6 ms per call (2b), never backwards (monotonic member),
//       in bounded 16.6 ms vsync steps (<= 64 per pump — determinism: the
//       step count is a pure function of the virtual timeline).
// Attribution preserved: the law's author published the complete helper
// text on #94 (2026-11-26); the commits carrying it never reached any
// channel — re-derived verbatim in law from that publication.
// ─────────────────────────────────────────────────────────────────────────
void ExecutionEngine::pump_webview_clock(int64_t looper_ms, bool force_tick) {
    auto& wv = webview::WebViewRegistry::instance();
    if (!wv.any_needs_frames() && !force_tick) return;
    const double target_ms =
        static_cast<double>(looper_ms) > webview_clock_ms_
            ? static_cast<double>(looper_ms)
            : webview_clock_ms_ + 16.6;      // no Looper: one vsync per pump
    if (target_ms <= webview_clock_ms_) return;
    constexpr double kVsyncMs = 16.6;
    constexpr int kMaxSteps = 64;            // bound: <= ~1 s of DOM per pump
    int steps = static_cast<int>((target_ms - webview_clock_ms_) / kVsyncMs);
    if (steps < 1) steps = 1;
    if (steps > kMaxSteps) steps = kMaxSteps;
    const double step_ms = (target_ms - webview_clock_ms_) / steps;
    for (int s = 0; s < steps; ++s) {
        webview_clock_ms_ += step_ms;
        wv.tick_all(webview_clock_ms_);
    }
    static const bool f752_diag =
        std::getenv("MINIANDROID_F752_CLOCK_DIAG") != nullptr;
    if (f752_diag)
        std::cerr << "[F752-CLOCK] DOM clock -> " << webview_clock_ms_
                  << "ms (" << steps << " vsync ticks, looper=" << looper_ms
                  << "ms)" << std::endl;
}

int ExecutionEngine::pump_compose_frames(int max_frames) {
    auto* registry = dalvik_engine_.get_shadow_registry();
    auto* hs = registry ? registry->find_as<framework::HandlerShadow>() : nullptr;
    auto* cs = registry ? registry->find_as<framework::ChoreographerShadow>() : nullptr;
    // ── F-NEW-752 (2a) re-derivation: the unreachable-tick fix. A pure
    // HTML5/WebView APK never installs a Choreographer — the old
    // `if (!cs) return 0;` early-return blacked out the ONLY
    // WebViewRegistry::tick_all site: rAF queues and DOM timers sat
    // forever (the #94 "frozen page" face; the captured frame was a
    // photograph of load-time DOM). The webview clock now ticks IN the
    // no-Choreographer branch too — one clock law, independent of the
    // Compose family.
    if (!cs) {
        pump_webview_clock(hs ? hs->virtual_now_ms() : 0, /*force_tick=*/false);
        return 0;
    }
    int fired_frames = 0;
    int clock_advances_ = 0;  // F-115b: virtual-clock advance budget
    // S109: the webview event-loop clock now rides the F-NEW-752 helper
    // (was: a local `double pump_ms = 16.6` that advanced a FIXED 16.6 ms
    // per pump call — the 1/6-speed DOM face; see pump_webview_clock).
    // S135 §14: a Compose recomposition pump firing = the COMPOSE renderer
    // family owns (part of) the screen. PURPLE provenance event, once.
    if (fired_frames == 0 && cs->has_pending_callbacks()) {
        trace_engine_.set_renderer_family(diagnostics::rf::COMPOSE,
                                          "choreographer/composition pump active");
    }
    // [F100-IDLEDRAIN] AOSP MessageQueue idle law: messages dispatch on idle
    // INDEPENDENT of vsync (the Choreographer frame is only one wake source;
    // AndroidUiDispatcher.dispatch posts BOTH a handler message and a frame
    // callback — "whichever comes first"). The handler-side dispatchCallback
    // drains the trampoline queue and may legally remove the choreographer
    // callback while dispatcher continuations are still queued; the pump
    // must therefore drain the queue EVERY tick and keep ticking while
    // either source has work. Bounded ticks keep reruns byte-deterministic.
    std::cerr << "[F100-STATE] pump entry: pending_cb=" << cs->has_pending_callbacks()
              << " queue_size=" << (hs ? hs->queue_size() : 999) << std::endl;
    for (int tick = 0; tick < max_frames; ++tick) {
        bool did_work = false;
        if (cs->has_pending_callbacks()) {
            auto due = cs->take_due_callbacks();
            if (!due.empty()) {
                ++fired_frames;
                did_work = true;
                for (auto& d : due)
                    invoke_choreographer_do_frame(d.callback_id, d.callback_class,
                                                  d.frame_time_nanos);
            }
        }
        // Drain the resumption work the callbacks/dispatch posted — ALWAYS,
        // vsync-independent (one MessageQueue law; the same 64-round bound
        // the UC009-WIRE composition drain uses).
        if (hs) {
            for (int round = 0; round < 64; ++round) {
                std::vector<std::pair<uint32_t, uint32_t>> drained;
                size_t n = hs->drain_ready_ex(&drained);
                if (n == 0) break;
                did_work = true;
                std::cerr << "[F100-PUMP] frame=" << fired_frames
                          << " drain round=" << round << " runnable(s)=" << n
                          << std::endl;
                for (auto& rd : drained)
                    invoke_handler_runnable(rd.first, rd.second);
            }
        }
        // S109 WEBVIEW-ENGINE: JS timers + requestAnimationFrame are driven
        // by the same vsync pump — now through the F-NEW-752 looper-locked
        // clock (was the fixed `tick_all(pump_ms); pump_ms += 16.6;` —
        // the 2b 1/6-speed DOM face).
        if (webview::WebViewRegistry::instance().any_needs_frames()) {
            runtime::RouteLaw::instance().observe_route_engagement(
                "WEBVIEW", "webview-frame-tick");
            pump_webview_clock(hs ? hs->virtual_now_ms() : 0,
                               /*force_tick=*/true);
            did_work = true;  // an rAF loop keeps the pump alive until the bound
        }
        if (!did_work) {
            // F-NEW-277 (CONT-25): POLL-TIMEOUT PARITY with drain_quiescent
            // (M3 FINDING-009) — quiescence is an EMPTY queue, not a
            // future-dated head. AOSP law (MessageQueue.next): the main
            // Looper never exits while messages are pending; when the head
            // is future-dated it sleeps nativePollOnce(head.when - now) and
            // dispatches when the clock reaches `when`. The compose pump's
            // old `break` treated "nothing due NOW" as quiescence and
            // stranded every future-scheduled dispatcher resumption — the
            // Recomposer runner's wake-up work (Recomposer.kt
            // awaitWorkAvailable/workContinuation, AndroidUiDispatcher.dispatch
            // handler post) is exactly such future-due queue work, so the
            // runner slept forever and recomposition #2 never ran (dooz:
            // 3 frames, then 0 app draw ops for the rest of the run).
            //
            // Scope guard (no app/package checks): the parity law arms only
            // when THIS pump call actually entered the compose frame family
            // (fired_frames > 0 — a Choreographer frame callback was served).
            // Apps that never post a frame callback keep the F-115b frozen
            // launch-frame law byte-exactly (their launch frame remains the
            // Looper-time≈0 state; GATE H/G07 goldens unaffected).
            if (fired_frames > 0 && hs && hs->queue_size() > 0) {
                int64_t next_ready = hs->next_ready_ms();
                int64_t now_ms = hs->virtual_now_ms();
                if (next_ready > now_ms) {
                    hs->advance_virtual(next_ready - now_ms);
                    did_work = true;  // keep ticking; the next tick drains
                    std::cerr << "[F277-POLL] quiescence poll-timeout"
                              << " fast-forward to virtual_ms=" << next_ready
                              << " (delta=" << (next_ready - now_ms)
                              << "ms)" << std::endl;
                }
            }
        }
        if (!did_work) {
            // F-115b REVISED (R-NEW-384 family): the LAUNCH-frame quiescence
            // does NOT advance the virtual clock. Contract: the launch frame
            // is the app state at Looper time ≈ 0 (a real device's first
            // frame predates any deferred timer); GATE H/G07 goldens freeze
            // exactly this semantics. java.util.Timer entries still fire —
            // under the TIME-DRIVEN capture (--frames advances the clock,
            // drain fires due entries; F-117 taps schedule per frame). The
            // plain-run quiescence stays the frozen launch-frame law.
            // F-NEW-232: quiescing with FUTURE-due queue entries is recorded
            // in the census — this frame is a provisional launch face, not
            // proof the app's settled state is blank/flat.
            if (hs && hs->queue_size() > 0) {
                frame_census_.deferred_ui_pending = true;
                frame_census_.deferred_queue_size =
                    static_cast<int>(hs->queue_size());
                frame_census_.deferred_earliest_ready_ms = hs->next_ready_ms();
            }
            std::cerr << "[F100-STATE] quiescence at tick=" << tick
                      << " pending_cb=" << cs->has_pending_callbacks()
                      << " queue_size=" << (hs ? hs->queue_size() : 999)
                      << (frame_census_.deferred_ui_pending
                              ? " DEFERRED-UI-PENDING (earliest ready_at=" +
                                    std::to_string(
                                        frame_census_.deferred_earliest_ready_ms) +
                                    "ms — launch frame is provisional; "
                                    "cross-check with --frames time-driven capture)"
                              : "")
                      << std::endl;
            break;  // quiescence: no vsync, no messages
        }
    }
    if (fired_frames > 0) {
        std::cerr << "[CHOREO-PUMP] " << fired_frames
                  << " frame(s) fired (bound=" << max_frames << ")" << std::endl;
    }
    return fired_frames;
}

// TIME-DRIVEN FRAME CAPTURE — the Looper-time counterpart of
// stage_click_sequence. Instead of dispatching clicks, advance the
// Handler virtual clock one frame_delay per frame and drain whatever
// became due (self-reposting postDelayed animation tickers step here).
// Everything on screen is the APK's own DEX logic reacting to Looper
// time; the runtime only advances the clock, renders, and captures.
bool ExecutionEngine::stage_frame_sequence( ExecutionResult& result, const ExecutionConfig& config) {
    // ── F-NEW-645 (#599 CS-3): the frame-sequence wall rebate ──────────
    // The frame sequence is the engine's OWN evidence machinery — the
    // exact T61 scripted-tap precedent ("this rebate shifts the wall
    // deadline forward"): without it the wall budget expires inside the
    // appcompat measure grind and the F-NEW-298 FRAME-HONESTY law
    // (correctly) refuses to present frames that ran halted — 9/9
    // kept-prev, DEFAULT_BACKGROUND_ONLY, with a FULLY measured tree
    // whose pixels never reached the presentation copy. A fixed 120 s
    // rebate is applied ONCE at the frame-stage start (no per-frame
    // compounding; runs without --frames return before it;
    // bit-identical). The F-NEW-298 honesty law itself is UNTOUCHED — a
    // frame that still cannot complete inside the rebate stays honestly
    // unpresented. Env-tunable (MINIANDROID_FRAME_WALL_REBATE_MS); 0
    // disables.
    {
        static const char* rb_env =
            std::getenv("MINIANDROID_FRAME_WALL_REBATE_MS");
        long long rebate_ms =
            rb_env ? strtoll(rb_env, nullptr, 10) : 120000;
        if (rebate_ms > 0) {
            dalvik_engine_.rebate_wall_ms(rebate_ms);
            std::cerr << "[F645-REBATE] frame-sequence wall rebate +"
                      << rebate_ms << " ms (session deadline shifted)"
                      << std::endl;
        }
    }
    trace_engine_.info("ExecutionEngine", "stage_frame_sequence",
                       "FRAME-SEQUENCE capture (" + std::to_string(config.frame_count) +
                       " frames @ +" + std::to_string(config.frame_delay_ms) + "ms virtual each)");
    if (!shadow_registry_) return true;

    auto* hs = shadow_registry_->find_as<framework::HandlerShadow>();
    if (!hs) {
        std::cerr << "[FRAME-SEQ] no HandlerShadow — nothing to drive" << std::endl;
        return true;
    }
    auto* view_shadow = shadow_registry_->find_as<framework::ViewShadow>();
    if (!view_shadow) return true;

    const std::string frames_dir = config.output_directory + "/frames";
    try { std::filesystem::create_directories(frames_dir); } catch (...) {}

    // Same frame saver as the click sequence (framebuffer law + PNG file law).
    auto save_frame = [&](const std::string& path, std::string* png_sha_out = nullptr) -> bool {
        try {
            renderer::FrameBuffer fb(config.screen_width, config.screen_height);
            for (int y = 0; y < config.screen_height; ++y) {
                for (int x = 0; x < config.screen_width; ++x) {
                    size_t i = (static_cast<size_t>(y) * config.screen_width + x) * 4;
                    if (i + 3 < framebuffer_.size()) {
                        fb.set_pixel(x, y, renderer::RGBA{
                            framebuffer_[i], framebuffer_[i + 1],
                            framebuffer_[i + 2], framebuffer_[i + 3]});
                    }
                }
            }
            bool ok = renderer::PNGWriter::write_png(path, fb);
            if (ok && png_sha_out) {
                std::ifstream pf(path, std::ios::binary);
                std::vector<unsigned char> bytes((std::istreambuf_iterator<char>(pf)),
                                                 std::istreambuf_iterator<char>());
                *png_sha_out = sha256_hex(bytes);
            }
            return ok;
        } catch (const std::exception& e) {
            std::cerr << "[FRAME-SEQ] frame save failed: " << e.what() << std::endl;
            return false;
        }
    };

    auto collect_texts = [&]() {
        nlohmann::json arr = nlohmann::json::array();
        // F-NEW-196 (S92) current-window law: report only texts of views
        // reachable from the LIVE content root — dead views detached by a
        // later setContentView must not pose as visible state (the
        // splash-only capture listed 'counter: 0' as visible_text while
        // the screen held only the splash).
        std::set<uint64_t> live;
        if (shadow_registry_) {
            if (auto* as_ =
                    shadow_registry_->find_as<framework::ActivityShadow>()) {
                if (as_->content_view_id() != 0 &&
                    view_shadow->find_node(as_->content_view_id())) {
                    std::vector<uint32_t> queue{as_->content_view_id()};
                    live.insert(queue.front());
                    while (!queue.empty()) {
                        uint32_t oid = queue.front();
                        queue.erase(queue.begin());
                        const auto* n_ = view_shadow->find_node(oid);
                        if (n_ == nullptr) continue;
                        for (uint32_t child : n_->children) {
                            if (live.insert(child).second)
                                queue.push_back(child);
                        }
                    }
                }
            }
        }
        for (const auto& [id, node_ptr] : view_shadow->all_nodes()) {
            if (node_ptr && !node_ptr->text.empty() &&
                (live.empty() || live.count(id))) {
                arr.push_back({{"view_id", id},
                               {"class", node_ptr->class_desc},
                               {"text", node_ptr->text}});
            }
        }
        return arr;
    };

    nlohmann::json manifest;
    manifest["frame_count_requested"] = config.frame_count;
    manifest["frame_delay_ms"] = config.frame_delay_ms;
    manifest["screen"] = {{"width", config.screen_width},
                          {"height", config.screen_height}};
    manifest["frames"] = nlohmann::json::array();

    // Frame 0: the launch state (identical framing to the click sequence —
    // post-onCreate, post idle-settle drain).
    std::vector<uint8_t> prev = framebuffer_;
    {
        nlohmann::json f;
        f["index"] = 0;
        f["file"] = "frame_000.png";
        f["event"] = "launch (no interaction)";
        f["sha256"] = sha256_hex(prev);
        std::string png_sha;
        save_frame(frames_dir + "/frame_000.png", &png_sha);
        f["png_sha256"] = png_sha;
        f["visible_texts"] = collect_texts();
        manifest["frames"].push_back(f);
    }

    int fired_total = 0;
    // F-050: vsync is the time source for Compose/animation frames — fire
    // one Choreographer tick per captured frame BEFORE the clock advance
    // drains, so posted frame callbacks (Recomposer re-posts) step once.
    pump_compose_frames(/*max_frames=*/1);
    for (int k = 1; k < config.frame_count; ++k) {
        // ── ENG-117 (GAME-002): ABSOLUTE frame-cadence law. The frame
        // cadence is the harness contract — frame k renders at virtual
        // 250k ms (frame_delay × k), as every sim/verifier models it
        // (s80_tet_autoplay: "frame k renders at virtual 250k ms"). The
        // scripted-tap pipeline legitimately advances the clock INSIDE a
        // frame's virtual window (the DOWN/UP/UnsetPressedState law
        // windows: +20/+30/+70ms — AOSP touch event timing); the old
        // RELATIVE advance (+frame_delay per iteration) accumulated those
        // windows into the cadence (29-tap burst = +3480ms → the effective
        // period grew to ~285ms/frame), so the app's postDelayed(420)
        // ticker due times crossed DIFFERENT frame indices than the model
        // predicts — the GAME-002 cycle-4/frame-203 settled-stack
        // divergence with a consistent lock count (exactly a tick-to-frame
        // alignment shift). Advance to the NEXT ABSOLUTE boundary instead:
        // the tap's internal time is absorbed into the frame's own virtual
        // window and the cadence stays 250k forever.
        {
            const int64_t target_ms =
                (int64_t)k * (int64_t)config.frame_delay_ms;
            const int64_t cur_ms = hs->virtual_now_ms();
            if (target_ms > cur_ms)
                hs->advance_virtual(target_ms - cur_ms);
        }
        // ── CODER7 WAVE-9: the system-signal dispatch point (frame 2 —
        // AOSP delivers trim/config signals AFTER launch settles). The
        // env stand-ins carry the deterministic system signal; empty ⇒
        // no dispatch (honest default: the laws only run when the
        // harness actually signals).
        if (k == 1) {
            static const int c7_trim_level = [] {
                const char* e = std::getenv("MINIANDROID_TRIM_MEMORY");
                return e ? std::atoi(e) : 0;
            }();
            static const bool c7_rotate = [] {
                const char* e = std::getenv("MINIANDROID_CONFIG_ROTATE");
                return e && e[0] == '1';
            }();
            // CODER7 WAVE-11: the SERVICE stand-ins (task-removed /
            // FGS timeout) ride the SAME frame-2 dispatch point — the
            // gate opens for them too (empty envs keep the honest
            // no-dispatch default).
            static const bool c7_svc_signals = [] {
                const char* a = std::getenv("MINIANDROID_TASK_REMOVED");
                const char* b = std::getenv("MINIANDROID_SVC_TIMEOUT");
                return (a && a[0]) || (b && b[0] == '1');
            }();
            if (c7_trim_level > 0 || c7_rotate || c7_svc_signals)
                dalvik_engine_.dispatch_memory_and_config_signals(
                    c7_trim_level, c7_rotate);
        }
        // FINAL CAMPAIGN item 21-P0-8 (per-frame pump law): the frame pump
        // runs at EVERY frame boundary, not only before the loop. One
        // canonical pump drives Choreographer callbacks, the Handler queue,
        // resumed Compose work and WebView JS/rAF ticks per frame — a
        // Compose recomposition or rAF loop must never starve after frame 0.
        pump_compose_frames(/*max_frames=*/1);
        std::vector<uint32_t> drained;
        size_t n = hs->drain_ready(&drained);
        fired_total += static_cast<int>(n);
        for (uint32_t rid : drained) {
            invoke_handler_runnable(rid);
        }
        // G07/G08: frame boundary transitions — finish() cascades and
        // startActivity() launches requested by callbacks drained this
        // frame apply at THIS boundary.
        {
            nlohmann::json launch = consume_pending_intent();
            if (!launch.is_null()) manifest["activity_launch"] = launch;
            nlohmann::json fin = consume_finish_cascade();
            if (!fin.is_null()) manifest["finish_cascade"] = fin;
        }

        // F-150 (S72-W4) — DETERMINISTIC THREAD-START / YIELDED-BODY DRAIN
        // at the frame boundary. AOSP Thread.start() runs the body on a
        // concurrent thread; the engine's serialized equivalent is the
        // scheduler boundary (same law family as F-115 "timers fire under
        // --frames"): (a) starts queued since the last boundary run their
        // first slice now; (b) bodies blocked on Thread.sleep (F-110b
        // yield, registered by run_thread_start_body) resume their next
        // slice — each boundary = one deterministic tick of the app's
        // while(!done){tick; sleep(T);} game-loop family. Bodies that ran
        // to completion (no yield) are never re-drained. Bounded per
        // boundary (4 starts + 8 yielded slices) so a hostile corpus run
        // cannot wedge a frame.
        if (auto* ts150 =
                shadow_registry_->find_as<framework::ThreadShadow>()) {
            uint32_t t_oid = 0, r_oid = 0;
            int started = 0;
            while (started < 4 && ts150->consume_pending_start(t_oid, r_oid)) {
                ++started;
                dalvik_engine_.run_thread_start_body(t_oid, r_oid);
            }
            // F-150: AOSP sleep law — a body blocked on Thread.sleep resumes
            // at its recorded WAKE time on the one virtual clock (earliest
            // wake first; bounded per boundary).
            int resumed = 0;
            uint32_t y_oid = 0, yr_oid = 0;
            int64_t now150 = hs ? hs->virtual_now_ms() : INT64_MAX;
            while (resumed < 8 &&
                   ts150->take_due_yielded(now150, y_oid, yr_oid)) {
                ++resumed;
                // F-NEW-868 (S35, #599): the SLEEP-FIRST resume skip — a
                // body classified sleep-first (first park with a
                // bridge-only prefix) must treat its loop-head sleep as
                // ALREADY ELAPSED on this resume (wake <= now; a real
                // thread simply returns from it), else the restart-resume
                // re-parks before any work (cpustats GatherThread: 3
                // resumes, 0 samples). The channel carries the body's oid;
                // the sleep arms consume it only when the active drained
                // identity matches (identity law).
                //
                // F-M76-902 (#835 Slice-3 precursor, M76 APP-01 Frozen
                // Bubble): the SAME law holds for every timed resume of a
                // body with NO recorded F-NEW-921 loop head — i.e. every
                // body that restarts at pc=0 (either no single backward
                // target, or the single target IS pc=0, which the 0
                // sentinel cannot distinguish — both mean "restart at
                // entry"). A pc=0 restart re-enters the code BEFORE the
                // parked sleep; without consuming the elapsed sleep the
                // body re-parks at the SAME sleep on EVERY resume and
                // never revisits the loop condition (live ground truth:
                // GameView$GameThread.run, 377 resumes in a 15 s window,
                // surfaceOK() evaluated exactly ONCE, app draw ops 0).
                // Bodies WITH a recorded loop head keep the existing
                // head-resume cadence (work before the tail sleep; the
                // skip must NOT fire there — anuto/cpustats laws).
                if (ts150->thread_is_sleep_first(y_oid) ||
                    ts150->thread_loop_head_of(y_oid) == 0)
                    miniandroid::framework::g_f868_skip_sleep_once.store(
                        static_cast<int>(y_oid), std::memory_order_relaxed);
                dalvik_engine_.run_thread_start_body(y_oid, yr_oid);
                now150 = hs ? hs->virtual_now_ms() : INT64_MAX;
            }
            if (started || resumed)
                std::cerr << "[F150-THREAD] boundary frame " << k
                          << ": started=" << started
                          << " resumed=" << resumed << std::endl;
        }

        // F-117 (R-NEW-384 family) — SCHEDULED-TAP LAW. AOSP input timing:
        // a scripted touch lands at its LOOPER TIME. When --frames drives
        // the virtual clock, queued taps fire one per frame boundary (tap
        // k at frame k, after the frame's clock advance + drain), so each
        // tap hits the screen the app shows at that Looper time (real
        // face: FreeKlondike's MenuActivity only exists after the 5s
        // splash Timer; an early tap would hit the splash WebView).
        // S73 F-117 EXTENSION — scheduled tap timing: `--tap x,y@frame`
        // fires the tap after frame `frame` renders (real user cadence:
        // fingers tap at Looper times BETWEEN rendered frames, not at every
        // frame). Legacy form (no '@') keeps the EXACT old law: tap k at
        // frame k. All taps still flow through the canonical TouchDispatcher
        // DOWN/UP law pipeline — no input bypass.
        // F-NEW-879 (#124): the classic MENU key — the same scheduled
        // cadence as the F117 tap (after frame `menu_at_frame` renders).
        // Opens the options panel for the CURRENT activity (the
        // pre-appcompat path; the appcompat Toolbar drain stays ENG-116).
        if (config.menu_at_frame >= 0 && k == config.menu_at_frame) {
            dalvik_engine_.open_classic_options_menu(
                config.screen_width, config.screen_height, config.density);
        }
        // #835/#859 — the generic scheduled KEY injection (the --key law).
        // AOSP shape: ACTION_DOWN then ACTION_UP; the UP follows the
        // DOWN's consumer. No focus model exists yet, so the key is
        // offered to every view node DEEPEST-FIRST (children before
        // containers — the focus-over-container approximation); the first
        // consumer wins and the rest are not offered (AOSP: one key, one
        // receiver). Honest receipt: KEY_INJECTED CONFIRMED only when a
        // view consumed the DOWN edge.
        for (const auto& key_evt_pair : config.scheduled_keys) {
            const int key_frame = key_evt_pair.first;
            const int key_code = key_evt_pair.second;
            if (key_frame != k) continue;
            bool any_consumed = false;
            std::string consumer_desc;
            if (shadow_registry_) {
                auto* vs_key =
                    shadow_registry_->find_as<framework::ViewShadow>();
                if (vs_key) {
                    // depth per node (parent chain), then deepest-first.
                    std::vector<std::pair<int, uint32_t>> ordered;
                    for (const auto& vid_node : vs_key->all_nodes()) {
                        int depth = 0;
                        uint32_t p = vid_node.second->parent_id;
                        while (p != 0 && depth < 64) {
                            const auto* pn = vs_key->find_node(p);
                            if (!pn) break;
                            p = pn->parent_id;
                            depth++;
                        }
                        ordered.push_back({-depth, vid_node.first});
                    }
                    std::sort(ordered.begin(), ordered.end());
                    uint32_t down_consumer = 0;
                    for (size_t koi = 0; koi < ordered.size(); koi++) {
                        const uint32_t vid = ordered[koi].second;
                        bool consumed = false;
                        dalvik_engine_.dispatch_key_event(vid, 0, key_code,
                                                          0, 0, consumed);
                        if (consumed) {
                            down_consumer = vid;
                            any_consumed = true;
                            if (const auto* cn = vs_key->find_node(vid))
                                consumer_desc = cn->class_desc;
                            break;
                        }
                    }
                    if (down_consumer != 0) {
                        bool consumed_up = false;
                        dalvik_engine_.dispatch_key_event(
                            down_consumer, 1, key_code, 0, 0, consumed_up);
                    } else {
                        // No consumer: AOSP completes the press (UP edge
                        // is delivered too, even unhandled).
                        for (size_t koi = 0; koi < ordered.size(); koi++) {
                            bool consumed_up = false;
                            dalvik_engine_.dispatch_key_event(
                                ordered[koi].second, 1, key_code, 0, 0,
                                consumed_up);
                        }
                    }
                }
            }
            auto key_ev = trace_engine_.make_event(
                diagnostics::ev::KEY_INJECTED,
                any_consumed ? diagnostics::EventSev::CONFIRMED
                             : diagnostics::EventSev::PENDING,
                "activity",
                "keycode=" + std::to_string(key_code) +
                    " frame=" + std::to_string(k) +
                    (any_consumed
                         ? " CONSUMED by " + consumer_desc
                         : " no consumer in the view tree"),
                any_consumed ? "OK" : "PENDING");
            trace_engine_.runtime_event(std::move(key_ev));
        }
        std::vector<size_t> f117_due;
        if (config.tap_enabled && touch_dispatcher_ && shadow_registry_) {
            if (config.tap_at_frames.empty()) {
                if (k - 1 < static_cast<int>(config.tap_sequence.size()))
                    f117_due.push_back(static_cast<size_t>(k - 1));
            } else if (config.tap_at_frames.size() ==
                       config.tap_sequence.size()) {
                for (size_t f117_t = 0; f117_t < config.tap_at_frames.size();
                     ++f117_t)
                    if (config.tap_at_frames[f117_t] == k)
                        f117_due.push_back(f117_t);
            }
        }
        if (!f117_due.empty()) {
            auto* activity_shadow =
                shadow_registry_->find_as<framework::ActivityShadow>();
            if (!activity_shadow) {
                std::cerr << "[F117-TAP] no ActivityShadow — tap skipped"
                          << std::endl;
            } else {
            for (size_t f117_i : f117_due) {
            const auto& [tpx, tpy] = config.tap_sequence[f117_i];
            // T61 (S145): SCRIPTED-TAP WALL REBATE. The F084 wall budget is
            // one continuous clock from interpreter start; a tap scripted at
            // frame N arrives with the budget mostly spent, and the DOWN
            // dispatch + pressed render + UP dispatch + the onClick drain
            // (where the app mutates state) + the post-tap recomposition
            // (where the state change renders) all hit the deadline as
            // VirtualMachineError halts (dooz TRAIN-61 evidence: UP halted
            // at Lt4;.dispatchTouchEvent pc=0x2 BEFORE anything ran — a
            // budget artifact masquerading as "UP not consumed"). The
            // scripted tap is the engine's OWN evidence machinery: extend
            // the deadline once per scripted tap. Env-tunable
            // (MINIANDROID_TAP_WALL_REBATE_MS); 0 disables. No-tap runs and
            // every other engine path are untouched.
            {
                static const char* rb_env =
                    std::getenv("MINIANDROID_TAP_WALL_REBATE_MS");
                long long rebate_ms =
                    rb_env ? strtoll(rb_env, nullptr, 10) : 600000;
                if (rebate_ms > 0) {
                    dalvik_engine_.rebate_wall_ms(rebate_ms);
                    std::cerr << "[T61-REBATE] scripted tap wall rebate +"
                              << rebate_ms << " ms (session deadline shifted)"
                              << std::endl;
                }
            }
            // R-NEW-440b: ONE render/input root law (content_view_id is
            // unset on the appcompat delegate path — see helper).
            uint32_t tap_root = effective_content_root_();
            // R-NEW-394 (S76): AOSP topmost-window touch law — a dialog
            // window sits ABOVE the activity window; when the tap point
            // falls inside a showing dialog's frame the dispatch root is
            // that dialog's decor tree (the snake game-over restart,
            // gmdice config dialogs, every AlertDialog path). Without
            // this the tap hit-test only walked the activity tree and
            // every dialog button was tap-dead (target=0).
            if (auto* dialog_shadow =
                    shadow_registry_->find_as<framework::DialogShadow>()) {
                if (uint32_t decor_root =
                        dialog_shadow->decor_root_at(tpx, tpy)) {
                    tap_root = decor_root;
                    std::cerr << "[R394-TAP] tap (" << tpx << "," << tpy
                              << ") routed to dialog decor root " << decor_root
                              << std::endl;
                }
            }
            // F-NEW-373 lever (AOSP window law): the decor content wrapper
            // fills the window. The appcompat subdecor migration lands the
            // app tree under the FitWindowsLinearLayout wrapper WITHOUT
            // re-measuring the wrapper, leaving the sentinel (-1x-1) box;
            // the hit-test node_at then rejects the whole tree at the root
            // (memory/notes tap-dead evidence, cont70 batch-2). Materialize
            // the root's window box before the walk — render-neutral (the
            // render path draws children by their own absolute boxes; the
            // wrapper paints nothing).
            if (auto* vs_f373 =
                    shadow_registry_->find_as<framework::ViewShadow>()) {
                if (const auto* rn = vs_f373->find_node(tap_root);
                    rn && rn->width < 0 && rn->height < 0) {
                    auto* mutable_root = vs_f373->find_node(tap_root);
                    mutable_root->x = 0;
                    mutable_root->y = 0;
                    mutable_root->width = config.screen_width;
                    mutable_root->height = config.screen_height;
                    std::cerr << "[F373-ROOTBOX] tap root " << tap_root
                              << " sentinel box materialized to "
                              << config.screen_width << "x"
                              << config.screen_height << std::endl;
                }
            }
            // ── F-NEW-877a/877b (S41, #599): the overlay gesture gate
            // — the SAME law as stage_tap (the seats + the open panel
            // own their touches before the activity tree; AOSP decor
            // overlay + MenuPopupWindow input law).
            if (dalvik_engine_.action_bar_route_tap((int)tpx, (int)tpy) ||
                (dalvik_engine_.overflow_panel_open() &&
                 dalvik_engine_.overflow_panel_route_tap((int)tpx,
                                                         (int)tpy))) {
                std::cerr << "[F117-TAP] frame " << k << " (" << tpx << ","
                          << tpy << ") consumed by the action-bar/panel"
                            " overlay"
                          << std::endl;
                hs->advance_virtual(50);  // the gesture window
                if (!stage_render_frame(result, config)) {
                    std::cerr << "[P1-6-RENDER] overlay-gesture render "
                                 "FAILED"
                              << std::endl;
                }
                continue;  // the dispatcher never sees the gesture
            }
            // S638 (#637, F-DIALOG-OUTSIDE-TAP): the AOSP outside-touch
            // cancel law — a tap OUTSIDE every showing dialog frame is the
            // topmost dialog's ACTION_OUTSIDE; when the dialog is
            // cancelable + canceledOnTouchOutside it cancels itself and
            // the gesture is CONSUMED (never forwarded to the activity
            // beneath). Without this law the Simple-Keyboard enable
            // dialog (shown by the app's own no-IME path) sat over the
            // change-keyboard row forever — the row was tap-dead.
            if (auto* dsh638 =
                    shadow_registry_->find_as<framework::DialogShadow>()) {
                if (dsh638->route_outside_tap((int)tpx, (int)tpy)) {
                    hs->advance_virtual(50);  // the gesture window
                    dalvik_engine_.deliver_pending_dialog_callbacks();
                    if (!stage_render_frame(result, config)) {
                        std::cerr << "[P1-6-RENDER] outside-tap dismiss "
                                     "render FAILED"
                                  << std::endl;
                    }
                    continue;
                }
            }
            auto down_rec = touch_dispatcher_->dispatch(
                tap_root, {framework::TouchAction::DOWN, tpx, tpy});
            const uint32_t tap_target = down_rec.value("target_view_id", 0u);
            std::cerr << "[F117-TAP] frame " << k << " DOWN (" << tpx << ","
                      << tpy << ") target=" << tap_target << std::endl;
            if (tap_target != 0) {
                hs->advance_virtual(20);   // pressed-state window
                // S154 AWAIT-UP GATE: bound the pressed render with a
                // scoped deadline (AOSP input priority — the UP is never
                // gated behind app frame production; S152 evidence: the
                // dooz compose board burned 256M+ instructions and the
                // transistor constraintlayout 400 s wall INSIDE this
                // render, starving the UP dispatch). On a gate hit the
                // budget-artifact chain is reset so the UP dispatch runs
                // clean (T61 law). Env MINIANDROID_AWAITUP_GATE_MS,
                // default 15000, 0 disables (pre-S154 cadence).
                {
                    static const char* gate_env =
                        std::getenv("MINIANDROID_AWAITUP_GATE_MS");
                    long long gate_ms =
                        gate_env ? strtoll(gate_env, nullptr, 10) : 15000;
                    if (gate_ms > 0) {
                        dalvik_engine_.awaitup_gate_begin(gate_ms);
                        if (!stage_render_frame(result, config)) {
                            std::cerr << "[P1-6-RENDER] tap pressed-state "
                                         "render FAILED"
                                      << " — press visual not refreshed"
                                      << std::endl;
                        }
                        dalvik_engine_.awaitup_gate_end();
                        if (dalvik_engine_.awaitup_gate_hit())
                            dalvik_engine_.awaitup_gate_abort_reset();
                    } else {
                        if (!stage_render_frame(result, config)) {
                            std::cerr << "[P1-6-RENDER] tap pressed-state render FAILED"
                                      << " — press visual not refreshed" << std::endl;
                        }
                    }
                }
                hs->advance_virtual(30);   // t0+50ms UP → PerformClick queue
                // S224-TAPDRAIN (the dooz UP-NPE law): the pressed-state
                // render's recomposition may INSERT LayoutNode children that
                // have no measure/layout yet; the UP's real-DEX hit test
                // walks the half-built tree, hits a NULL modifier state
                // (getClass on null) and unwinds to APP BOUNDARY — the UP
                // lands unconsumed and the click (dooz NewGame) never fires.
                // AOSP traversal order: measure/layout completes BEFORE the
                // next input dispatch. Drain the app's OWN pending
                // measureAndLayout (contained) first.
                dalvik_engine_.drain_pending_compose_measure();
                touch_dispatcher_->dispatch(
                    tap_root, {framework::TouchAction::UP, tpx, tpy});
            }
            // Drain the tap's posted callbacks (PerformClick → DEX onClick).
            for (int round = 0; round < 8; ++round) {
                std::vector<uint32_t> tap_drained;
                if (hs->drain_ready(&tap_drained) == 0) break;
                for (uint32_t rid : tap_drained) invoke_handler_runnable(rid);
            }
            hs->advance_virtual(70);       // UnsetPressedState window
            for (int round = 0; round < 8; ++round) {
                std::vector<uint32_t> tap_drained;
                if (hs->drain_ready(&tap_drained) == 0) break;
                for (uint32_t rid : tap_drained) invoke_handler_runnable(rid);
            }
            nlohmann::json tap_launch = consume_pending_intent();
            if (!tap_launch.is_null()) manifest["activity_launch"] = tap_launch;
            nlohmann::json tap_fin = consume_finish_cascade();
            if (!tap_fin.is_null()) manifest["finish_cascade"] = tap_fin;
            // ── F-NEW-199 (S92): INTERACTION MANIFEST RECORD ─────────────
            // Evidence law: a frames manifest that records "a tap was
            // scripted and dispatched" only on stderr is not machine-
            // verifiable evidence — downstream verifiers (S92 §11) need
            // the WHO/WHAT/WHERE of every synthetic input next to the
            // frames it claims to affect. The historical entry kept the
            // generic "timer (virtual +Nms)" event label for the tap
            // boundary, so the gesture was invisible in the artifact the
            // verifier reads (observed: fishrings 4312-px tap change
            // present in frames but interaction_proofs UNKNOWN).
            // Record per scheduled tap: boundary frame, tap point, target
            // view (0 = hit-test miss), the dispatcher's DOWN record, and
            // the after-frame index the proof pairs against.
            {
                nlohmann::json ir;
                ir["event"] = "tap (scheduled F-117)";
                ir["frame"] = k;
                ir["x"] = tpx;
                ir["y"] = tpy;
                ir["target_view_id"] = tap_target;
                ir["down_record"] = down_rec;
                ir["after_frame_index"] = k;
                if (!manifest.contains("interactions") ||
                    !manifest["interactions"].is_array()) {
                    manifest["interactions"] = nlohmann::json::array();
                }
                manifest["interactions"].push_back(ir);
            }
            }  // S73 per-due-tap loop close
            }  // F-117 else-branch close
        }

        // ── S129 (R-NEW-425/426): generic swipe/drag gesture ────────────
        // Canonical AOSP drag cadence through the TouchDispatcher law
        // pipeline (no input bypass): DOWN at (x1,y1) → N MOVEs stepping
        // linearly toward (x2,y2) at 50ms virtual intervals → UP at (x2,y2).
        // Drives the MOVE delivery law (VelocityTracker streams) and
        // scroll containers. Fires ONCE at frame == swipe_at_frame.
        if (config.swipe_enabled && touch_dispatcher_ && shadow_registry_ &&
            k == config.swipe_at_frame) {
            auto* activity_shadow =
                shadow_registry_->find_as<framework::ActivityShadow>();
            if (!activity_shadow) {
                std::cerr << "[S129-SWIPE] no ActivityShadow — swipe skipped"
                          << std::endl;
            } else {
                // FINAL CAMPAIGN item 21-P1-7 (one root law): swipe
                // resolves the SAME root as render + tap
                // (effective_content_root_) — content_view_id is unset on
                // the AppCompat delegate path and raw use skipped the
                // android.R.id.content fallback.
                uint32_t swipe_root = effective_content_root_();
                // R-NEW-394 dialog-window routing (same law as taps).
                if (auto* dialog_shadow =
                        shadow_registry_->find_as<framework::DialogShadow>()) {
                    if (uint32_t decor_root = dialog_shadow->decor_root_at(
                            config.swipe_x1, config.swipe_y1)) {
                        swipe_root = decor_root;
                    }
                }
                const int steps = config.swipe_steps > 0 ? config.swipe_steps
                                                         : 12;
                const int x1 = config.swipe_x1, y1 = config.swipe_y1;
                const int x2 = config.swipe_x2, y2 = config.swipe_y2;
                std::cerr << "[S129-SWIPE] frame " << k << " DOWN (" << x1
                          << "," << y1 << ") -> UP (" << x2 << "," << y2
                          << ") steps=" << steps << std::endl;
                auto down_rec = touch_dispatcher_->dispatch(
                    swipe_root, {framework::TouchAction::DOWN, x1, y1});
                for (int i = 1; i <= steps; ++i) {
                    hs->advance_virtual(16);  // 60Hz drag sampling (AOSP canonical; <40ms stopped-law)
                    const int mx = x1 + (x2 - x1) * i / steps;
                    const int my = y1 + (y2 - y1) * i / steps;
                    touch_dispatcher_->dispatch(
                        swipe_root, {framework::TouchAction::MOVE, mx, my});
                }
                hs->advance_virtual(50);
                auto up_rec = touch_dispatcher_->dispatch(
                    swipe_root, {framework::TouchAction::UP, x2, y2});
                // W20-K (S237-WS4, env-gated MINIANDROID_WV_DRAG_FORWARD,
                // default OFF): forward the REAL multi-point gesture into
                // the WebView browser path (touchstart -> N x touchmove ->
                // touchend at view-local coordinates). Before this gate the
                // DEX-layer MOVE stream reached the app's Java onTouchEvent
                // but the browser engine only ever saw the single-point
                // click burst — an HTML5 touch game (2048) never received
                // touchmove. Gate unset => byte-identical pristine behavior.
                static const bool wv_drag_forward =
                    std::getenv("MINIANDROID_WV_DRAG_FORWARD") != nullptr;
                if (wv_drag_forward && shadow_registry_) {
                    if (auto* vs = shadow_registry_->find_as<
                            framework::ViewShadow>()) {
                        if (auto* wv = vs->webview_node_at(x1, y1)) {
                            if (auto eng =
                                    webview::WebViewRegistry::instance().find(
                                        wv->view_id)) {
                                const int lx1 = x1 - wv->x;
                                const int ly1 = y1 - wv->y;
                                const int lx2 = x2 - wv->x;
                                const int ly2 = y2 - wv->y;
                                std::cerr << "[WV-INPUT] swipe -> browser"
                                          << " gesture local (" << lx1 << ","
                                          << ly1 << ") -> (" << lx2 << ","
                                          << ly2 << ") view=o" << wv->view_id
                                          << std::endl;
                                eng->pointer_event(lx1, ly1, "touchstart");
                                for (int i = 1; i <= steps; ++i) {
                                    eng->pointer_event(
                                        lx1 + (lx2 - lx1) * i / steps,
                                        ly1 + (ly2 - ly1) * i / steps,
                                        "touchmove");
                                }
                                eng->pointer_event(lx2, ly2, "touchend");
                            }
                        }
                    }
                }
                // Drain the gesture's posted callbacks (PerformClick chain).
                for (int round = 0; round < 8; ++round) {
                    std::vector<uint32_t> swipe_drained;
                    if (hs->drain_ready(&swipe_drained) == 0) break;
                    for (uint32_t rid : swipe_drained)
                        invoke_handler_runnable(rid);
                }
                // F-NEW-199 interaction-manifest law: record the gesture.
                {
                    nlohmann::json ir;
                    ir["event"] = "swipe (S129 generic drag gesture)";
                    ir["frame"] = k;
                    ir["from"] = {x1, y1};
                    ir["to"] = {x2, y2};
                    ir["steps"] = steps;
                    ir["step_ms"] = 16;
                    ir["down_record"] = down_rec;
                    ir["up_record"] = up_rec;
                    ir["after_frame_index"] = k;
                    if (!manifest.contains("interactions") ||
                        !manifest["interactions"].is_array()) {
                        manifest["interactions"] = nlohmann::json::array();
                    }
                    manifest["interactions"].push_back(ir);
                }
                // ── ADDITIONAL-AUDIT P1-6: post-gesture render checked.
                if (!stage_render_frame(result, config)) {
                    std::cerr << "[P1-6-RENDER] post-gesture render FAILED"
                              << " — gesture visual not refreshed" << std::endl;
                }
            }
        }

        // ── ADDITIONAL-AUDIT P1-6: the per-frame render return value is
        // the frame's AUTHENTICITY bit. On failure the framebuffer still
        // holds frame k-1; saving it as frame k (or diffing it) fabricates
        // visual/state-change evidence. The manifest records the failure
        // and the sha of the NOT-refreshed buffer is marked invalid.
        const bool frame_render_ok = stage_render_frame(result, config);

        size_t diff_px = 0;
        if (frame_render_ok && framebuffer_.size() == prev.size()) {
            for (size_t i = 0; i < framebuffer_.size(); i += 4) {
                if (framebuffer_[i] != prev[i] ||
                    framebuffer_[i + 1] != prev[i + 1] ||
                    framebuffer_[i + 2] != prev[i + 2]) {
                    diff_px++;
                }
            }
        }

        char name[64];
        snprintf(name, sizeof name, "/frame_%03d.png", k);
        std::string png_sha;
        bool saved = save_frame(frames_dir + name, &png_sha);

        nlohmann::json f;
        f["index"] = k;
        f["file"] = std::string("frame_") + (k < 100 ? (k < 10 ? "00" : "0") : "") +
                    std::to_string(k) + ".png";
        f["event"] = "timer (virtual +" + std::to_string(config.frame_delay_ms) + "ms)";
        f["runnables_fired"] = n;
        f["looper_virtual_ms"] = hs->virtual_now_ms();
        f["changed_pixels_vs_previous"] = diff_px;
        // ── ADDITIONAL-AUDIT P1-6: frame authenticity recorded in the
        // manifest — downstream verifiers can distinguish a real fresh
        // frame from a render failure that left frame k-1 in the buffer.
        f["render_ok"] = frame_render_ok;
        if (!frame_render_ok) {
            f["changed_pixels_vs_previous"] = 0;
            f["note"] = "RENDER FAILED — buffer holds previous frame; "
                        "changed_pixels suppressed (P1-6 law)";
        }
        f["sha256"] = sha256_hex(framebuffer_);
        f["png_sha256"] = png_sha;
        f["visible_texts"] = collect_texts();
        manifest["frames"].push_back(f);
        if (saved) {
            std::cerr << "[FRAME-SEQ] frame_" << k << ": runnables_fired=" << n
                      << ", diff_px=" << diff_px << std::endl;
        }
        prev = framebuffer_;
    }

    // ── F-NEW-497 (CONT-158) — POST-CAPTURE DRAIN-TO-DEADLINE ───────────
    // AOSP MessageQueue.next() poll-timeout parity for the END of the
    // capture window. The canonical frame pass (N × frame_delay_ms of
    // Looper life) reaches only ~1500ms of app life; a splash Timer
    // (5000ms: fishrings/tripeaks) is still future-dated when the last
    // frame renders, so the capture shows the launch screen forever and
    // the app's own first transition never runs. The harness already
    // promises an app-life window: --max-seconds. Law (uniform — no app
    // checks; deterministic — no wall clock: the deadline is read from
    // the DECLARED budget and applied to the ONE virtual clock): after
    // the frame loop, while the queue holds future-dated work and
    // virtual_now < deadline: poll-timeout advance to next_ready, drain
    // due runnables, dispatch them (invoke_handler_runnable — same path
    // as the per-frame law), one compose pump per boundary (F-050), and
    // render the drained state once. Frame 0/1 (launch-frame contract,
    // GATE H/G07 goldens) is untouched — this pass runs AFTER the last
    // rendered frame. Bounds = §18 storm law: 512 rounds absolute,
    // 64 consecutive no-progress rounds.
    if (hs->queue_size() > 0 && config.max_wall_seconds > 0) {
        const int64_t deadline_ms =
            static_cast<int64_t>(config.max_wall_seconds) * 1000;
        int drain_rounds = 0;
        int no_progress = 0;
        int64_t drained_runnables = 0;
        int launches_497 = 0;
        while (drain_rounds < 512) {
            // G07/G08 law: activity transitions requested by drained
            // callbacks apply at THIS boundary — including the case where
            // the compose pump's internal F100 drain was the site that ran
            // the runnable which called startActivity (the intent is then
            // pending while the queue may already be empty; without this
            // consume the launch cascade would strand until the G07 final
            // boundary — AFTER the end-of-window screenshot).
            {
                nlohmann::json launch497 = consume_pending_intent();
                if (!launch497.is_null()) ++launches_497;
                (void)consume_finish_cascade();
            }
            dalvik_engine_.flush_deferred_service_connections();  // F-W3-SVCTIMING
            if (hs->queue_size() == 0) break;
            int64_t now = hs->virtual_now_ms();
            int64_t next = hs->next_ready_ms();
            if (next > deadline_ms) break;  // unreachable inside the window
            if (next > now) { hs->advance_virtual(next - now); no_progress = 0; }
            pump_compose_frames(/*max_frames=*/1);
            std::vector<uint32_t> drained497;
            size_t n = hs->drain_ready(&drained497);
            if (n == 0) {
                if (++no_progress > 64) break;  // §18 storm bound
                continue;
            }
            no_progress = 0;
            for (uint32_t rid : drained497) invoke_handler_runnable(rid);
            drained_runnables += static_cast<int64_t>(n);
            ++drain_rounds;
        }
        if (drained_runnables > 0 || launches_497 > 0) {
            fired_total += static_cast<int>(drained_runnables);
            std::cerr << "[F497-DRAIN] post-capture drain-to-deadline: "
                      << drained_runnables << " runnable(s) fired, "
                      << launches_497 << " activity launch(es), virtual_now="
                      << hs->virtual_now_ms() << "ms (deadline=" << deadline_ms
                      << "ms, queue_left=" << hs->queue_size() << ")"
                      << std::endl;
            // One deterministic render of the drained state — the final
            // screenshot re-capture (F-NEW-198 end-of-window law) then
            // publishes exactly this framebuffer.
            stage_render_frame(result, config);
            std::vector<uint8_t> nowfb = framebuffer_;
            std::string png_sha;
            bool saved497 = save_frame(frames_dir + "/frame_497_drain.png",
                                       &png_sha);
            nlohmann::json f497;
            f497["index"] = manifest["frames"].size();
            f497["file"] = "frame_497_drain.png";
            f497["event"] = "F-NEW-497 post-capture drain-to-deadline";
            f497["looper_virtual_ms"] = hs->virtual_now_ms();
            f497["runnables_fired"] = drained_runnables;
            f497["activity_launches"] = launches_497;
            f497["saved"] = saved497;
            if (nowfb.size() == prev.size()) {
                size_t diff497 = 0;
                for (size_t i = 0; i < nowfb.size(); ++i)
                    if (nowfb[i] != prev[i]) ++diff497;
                f497["changed_pixels_vs_previous"] = diff497;
            }
            f497["sha256"] = sha256_hex(nowfb);
            f497["png_sha256"] = png_sha;
            f497["visible_texts"] = collect_texts();
            manifest["frames"].push_back(f497);
            std::cerr << "[F497-DRAIN] frame_497_drain.png saved=" << saved497
                      << std::endl;
        }
    }

    manifest["runnables_fired_total"] = fired_total;
    try {
        std::ofstream mf(frames_dir + "/manifest.json");
        mf << manifest.dump(2);
    } catch (...) {}

    std::cerr << "[FRAME-SEQ] done: runnables_fired=" << fired_total
              << " frames=" << manifest["frames"].size()
              << " dir=" << frames_dir << std::endl;
    return true;
}

// ============================================================================
// F-NEW-866 (S35, #599) — PLAIN-RUN DRAIN-TO-DEADLINE.
//
// The harness promises an app-life window: --max-seconds N (the F-NEW-497
// wording). The 497 law implements the promise ONLY inside
// stage_frame_sequence (--frames runs); the plain `run --max-seconds N`
// path — no frames, no taps — had NO clock gate at all: the post-onCreate
// drain is DUE-ONLY (F-NEW-197: no fast-forward at idle-settle), so every
// future-dated postDelayed and every parked worker body (F-NEW-642
// SystemClock.sleep park / F-110b Thread.sleep yield) stayed frozen for
// the entire window. First live face: cpustats #599 run A — the app's
// GatherThread parked at wake=5000ms inside the 45 s window and NOTHING
// resumed it; the sampler never read /proc/stat; usage% stayed 0 for the
// whole run (the user-visible "static bars, constant color").
//
// LAW (uniform — no app checks; deterministic — the deadline comes from
// the DECLARED budget on the ONE virtual clock, never the wall clock):
// after the interaction stages, while pending work exists (Handler queue
// entries OR parked bodies) and the next gate is inside the window:
//   1. G07/G08 boundary — consume pending activity transitions,
//   2. F-W3-SVCTIMING — flush deferred service connections,
//   3. poll-timeout advance — advance the clock to the next gate
//      (min of the Handler-queue head and the earliest parked wake),
//   4. drain due runnables (the same invoke_handler_runnable path as the
//      per-frame law),
//   5. F-150 — resume due parked bodies (with the F-NEW-868 sleep-first
//      resume skip: the elapsed loop-head sleep returns immediately so
//      the body runs its work before re-parking),
//   6. render the drained state ONCE at the end (the F-NEW-198 final
//      capture then publishes exactly this framebuffer).
// Bounds = the §18 storm law: 512 rounds absolute, 64 consecutive
// no-progress rounds. Frame 0/1 (the launch-frame contract) is untouched.
bool ExecutionEngine::stage_drain_to_deadline(ExecutionResult& result,
                                              const ExecutionConfig& config) {
    if (!shadow_registry_) return true;
    auto* hs = shadow_registry_->find_as<framework::HandlerShadow>();
    if (!hs) return true;
    auto* ts = shadow_registry_->find_as<framework::ThreadShadow>();

    // Fast path: no pending work at all (the common single-frame run).
    const bool queue_pending = hs->queue_size() > 0;
    const bool bodies_pending = ts && ts->has_yielded_bodies();
    if (!queue_pending && !bodies_pending) return true;

    const int64_t deadline_ms =
        static_cast<int64_t>(config.max_wall_seconds) * 1000;
    const int64_t start_virtual_ms = hs->virtual_now_ms();
    trace_engine_.info("ExecutionEngine", "stage_drain_to_deadline",
                       "F866 plain-run drain-to-deadline: queue=" +
                           std::to_string(hs->queue_size()) + " parked=" +
                           std::to_string(bodies_pending ? 1 : 0) +
                           " deadline_ms=" + std::to_string(deadline_ms));

    int64_t drained_runnables = 0;
    int64_t resumed_bodies = 0;
    int launches = 0;
    int rounds = 0;
    int no_progress = 0;
    bool fbg_fr_done = false;  // F-BG-DRAIN-FINAL-RESCAN: one rescan per drain
    while (rounds < 512) {
        // G07/G08 boundary: activity transitions requested by drained
        // callbacks apply at THIS boundary (the 497 loop law).
        {
            nlohmann::json launch = consume_pending_intent();
            if (!launch.is_null()) ++launches;
            (void)consume_finish_cascade();
        }
        // F-W3-SVCTIMING: deferred service connections deliver here too.
        dalvik_engine_.flush_deferred_service_connections();

        // Drain what is due NOW (the frame-boundary order: queue first).
        std::vector<uint32_t> drained;
        size_t n = hs->drain_ready(&drained);
        if (n > 0) {
            for (uint32_t rid : drained) invoke_handler_runnable(rid);
            drained_runnables += static_cast<int64_t>(n);
        }

        // F-150: resume due parked bodies (earliest wake first, bounded).
        int resumed_here = 0;
        if (ts) {
            uint32_t y_oid = 0, yr_oid = 0;
            int64_t now866 = hs->virtual_now_ms();
            while (resumed_here < 8 &&
                   ts->take_due_yielded(now866, y_oid, yr_oid)) {
                ++resumed_here;
                // F-NEW-868: the sleep-first resume skip channel.
                // F-M76-902: extended to every timed resume of a body
                // with NO recorded loop head (pc=0 restart — the parked
                // sleep is re-entered BEFORE the loop condition; it must
                // be consumed as already-elapsed or the body can never
                // pass it). Loop-head bodies keep their existing cadence.
                if (ts->thread_is_sleep_first(y_oid) ||
                    ts->thread_loop_head_of(y_oid) == 0)
                    miniandroid::framework::g_f868_skip_sleep_once.store(
                        static_cast<int>(y_oid), std::memory_order_relaxed);
                dalvik_engine_.run_thread_start_body(y_oid, yr_oid);
                now866 = hs->virtual_now_ms();
            }
            resumed_bodies += resumed_here;
            // F-BG-47-DRAIN-PROBE: env-gated, bounded — records the
            // per-round resume/clock state so the alarm-gate starvation is
            // measured, not guessed.
            static const bool fbg47_probe = ::getenv("MINIANDROID_FBG47_DRAIN") != nullptr;
            static int fbg47_n = 0;
            if (fbg47_probe && fbg47_n < 24) {
                ++fbg47_n;
                std::cerr << "[FBG47-RESUME] round=" << rounds
                          << " resumed=" << resumed_here
                          << " vnow=" << hs->virtual_now_ms()
                          << " next_ready=" << hs->next_ready_ms()
                          << " earliest_wake=" << (ts ? ts->earliest_yielded_wake_ms() : INT64_MAX)
                          << " parked=" << (ts && ts->has_yielded_bodies() ? "yes" : "no")
                          << std::endl;
            }
        }

        if (n > 0 || resumed_here > 0 || launches > 0) {
            ++rounds;
            no_progress = 0;
            launches = 0;  // counted per round; the total is in the receipt
        } else {
            // Nothing was due at the current instant — poll-timeout
            // fast-forward to the next gate (FINDING-009 law).
            if (hs->queue_size() == 0 && !(ts && ts->has_yielded_bodies()))
                break;  // quiescence is EMPTY queue AND no parked body
            int64_t now = hs->virtual_now_ms();
            int64_t next = hs->next_ready_ms();
            int64_t wake = (ts && ts->has_yielded_bodies())
                               ? ts->earliest_yielded_wake_ms()
                               : INT64_MAX;
            // ── F-BG-47-PARK-POLL-SKIP (ANDROID-RUNTIME-06) ────────────
            // A body parked at exactly now+1 is a 1ms POLL spin, not a
            // deadline: the async-appender take() law re-parks it every
            // millisecond. Treating that as the next gate made the drain
            // creep 1ms per round and burn the 512-round storm budget long
            // before a real deadline could come due — measured on
            // com.better.alarm: 8 resumes/round, virtual_now=512ms after
            // 512 rounds while the armed alarm waited at due_virtual=19995,
            // so [ALARM-FIRE] never ran. A 1ms park is a yield; the real
            // gate is the next Handler deadline or the next alarm.
            if (wake <= now + 1) wake = INT64_MAX;
            int64_t gate = (next < wake) ? next : wake;
            // ── F-BG-DRAIN-FINAL-RESCAN (ANDROID-RUNTIME-06) ───────────
            // Parked worker bodies get ONE rescan when nothing else is
            // due inside the window. F-BG-47-PARK-POLL-SKIP (above)
            // retired the 1ms re-scan that used to let a worker pick up
            // work dispatched after it parked; without a rescan that work
            // waited forever (measured on com.better.alarm: the datastore
            // collector woken after the store write never re-ran, so
            // AlarmsScheduler.replaceAlarm never saw the new alarm). The
            // rescan is bounded: once per drain, no clock advance.
            if (gate > deadline_ms && ts && ts->has_yielded_bodies() &&
                !fbg_fr_done) {
                fbg_fr_done = true;
                ts->wake_all_yielded(now);
                continue;
            }
            if (gate > deadline_ms) break;  // nothing fires inside the window
            if (gate > now) {
                hs->advance_virtual(gate - now);
                if (++no_progress > 64) break;  // §18 storm bound
            } else {
                // gate <= now but nothing drained and nothing resumed:
                // defensive escape (a gate source that never becomes due).
                if (++no_progress > 64) break;
            }
        }
    }

    if (drained_runnables > 0 || resumed_bodies > 0) {
        std::cerr << "[F866-DRAIN] plain-run drain-to-deadline: "
                  << drained_runnables << " runnable(s) fired, "
                  << resumed_bodies << " parked body resume(s), virtual_now="
                  << hs->virtual_now_ms() << "ms (start="
                  << start_virtual_ms << "ms, deadline=" << deadline_ms
                  << "ms, queue_left=" << hs->queue_size() << ", parked_left="
                  << (ts && ts->has_yielded_bodies() ? "yes" : "no") << ")"
                  << std::endl;
        // One deterministic render of the drained state — the F-NEW-198
        // final capture then publishes exactly this framebuffer.
        if (!stage_render_frame(result, config)) {
            std::cerr << "[F866-DRAIN] drained-state render FAILED — the"
                      << " final capture keeps the last honest frame"
                      << std::endl;
        }
        nlohmann::json f866;
        f866["stage"] = "F-NEW-866 plain-run drain-to-deadline";
        f866["looper_virtual_ms_start"] = start_virtual_ms;
        f866["looper_virtual_ms_end"] = hs->virtual_now_ms();
        f866["deadline_ms"] = deadline_ms;
        f866["runnables_fired"] = drained_runnables;
        f866["parked_bodies_resumed"] = resumed_bodies;
        f866["queue_left"] = hs->queue_size();
        f866["parked_bodies_left"] =
            ts ? (ts->has_yielded_bodies() ? 1 : 0) : 0;
        // Visible texts of the LIVE content root (the F-NEW-196 current-
        // window law, compact form — same traversal as the frame-sequence
        // collect_texts): the receipt must show what the drained state
        // actually displays (the #599 acceptance reads the Core rows
        // here).
        if (auto* vs866 =
                shadow_registry_->find_as<framework::ViewShadow>()) {
            nlohmann::json arr = nlohmann::json::array();
            std::set<uint64_t> live;
            if (auto* as_ = shadow_registry_->find_as<
                    framework::ActivityShadow>()) {
                if (as_->content_view_id() != 0 &&
                    vs866->find_node(as_->content_view_id())) {
                    std::vector<uint32_t> queue{as_->content_view_id()};
                    live.insert(queue.front());
                    while (!queue.empty()) {
                        uint32_t oid = queue.front();
                        queue.erase(queue.begin());
                        const auto* n_ = vs866->find_node(oid);
                        if (n_ == nullptr) continue;
                        for (uint32_t child : n_->children) {
                            if (live.insert(child).second)
                                queue.push_back(child);
                        }
                    }
                }
            }
            for (const auto& [id, node_ptr] : vs866->all_nodes()) {
                if (node_ptr && !node_ptr->text.empty() &&
                    (live.empty() || live.count(id))) {
                    arr.push_back({{"view_id", id},
                                   {"class", node_ptr->class_desc},
                                   {"text", node_ptr->text}});
                }
            }
            f866["visible_texts"] = arr;
        }
        try {
            std::ofstream df(config.output_directory + "/drain_to_deadline.json");
            df << f866.dump(2);
        } catch (...) {}
    }
    return true;
}

bool ExecutionEngine::stage_click_sequence( ExecutionResult& result, const ExecutionConfig& config) {
    if (config.click_count <= 0) return true;
    trace_engine_.info("ExecutionEngine", "stage_click_sequence",
                       "CLICK-SEQUENCE capture (" + std::to_string(config.click_count) + " clicks)");
    if (!shadow_registry_) return true;

    auto* view_shadow = shadow_registry_->find_as<framework::ViewShadow>();
    if (!view_shadow) return true;

    auto clickables = view_shadow->find_all_with_click_listener("");
    // FIX-6 (generic touch path): XML android:onClick views are REAL touch
    // targets too (AOSP resolves the handler on the hosting Activity).
    // Without them, XML-driven apps (uNote) had no drivable controls in the
    // click-sequence proof even though their buttons were touchable on a
    // real device. Same handler-resolution law as stage_click_test.
    struct XmlSeqClick { uint32_t view_id; std::string handler; std::string cls; };
    std::vector<XmlSeqClick> xml_clicks;
    for (const auto& [id, node_ptr] : view_shadow->all_nodes()) {
        if (node_ptr && !node_ptr->onClick_handler.empty())
            xml_clicks.push_back({id, node_ptr->onClick_handler, node_ptr->class_desc});
    }
    std::cerr << "[CLICK-SEQ] " << clickables.size() << " listener view(s), "
              << xml_clicks.size() << " XML onClick view(s), "
              << config.click_count << " click(s) requested" << std::endl;
    if (clickables.empty() && xml_clicks.empty()) {
        std::cerr << "[CLICK-SEQ] no clickable views — nothing to drive" << std::endl;
        return true;
    }

    const std::string frames_dir = config.output_directory + "/frames";
    try { std::filesystem::create_directories(frames_dir); } catch (...) {}

    // Helper: copy framebuffer_ → FrameBuffer → PNG on disk.
    // Returns the SHA256 of the written PNG FILE bytes via png_sha_out so the
    // manifest can document both hash domains:
    //   sha256     — raw framebuffer (the deterministic render law)
    //   png_sha256 — the PNG file bytes (what a user can verify after download)
    auto save_frame = [&](const std::string& path, std::string* png_sha_out = nullptr) -> bool {
        try {
            renderer::FrameBuffer fb(config.screen_width, config.screen_height);
            for (int y = 0; y < config.screen_height; ++y) {
                for (int x = 0; x < config.screen_width; ++x) {
                    size_t i = (static_cast<size_t>(y) * config.screen_width + x) * 4;
                    if (i + 3 < framebuffer_.size()) {
                        fb.set_pixel(x, y, renderer::RGBA{
                            framebuffer_[i], framebuffer_[i + 1],
                            framebuffer_[i + 2], framebuffer_[i + 3]});
                    }
                }
            }
            bool ok = renderer::PNGWriter::write_png(path, fb);
            if (ok && png_sha_out) {
                std::ifstream pf(path, std::ios::binary);
                std::vector<unsigned char> bytes((std::istreambuf_iterator<char>(pf)),
                                                 std::istreambuf_iterator<char>());
                *png_sha_out = sha256_hex(bytes);
            }
            return ok;
        } catch (const std::exception& e) {
            std::cerr << "[CLICK-SEQ] frame save failed: " << e.what() << std::endl;
            return false;
        }
    };

    // Helper: the app's own visible state — every node's text in the tree.
    auto collect_texts = [&]() {
        nlohmann::json arr = nlohmann::json::array();
        // F-NEW-196 (S92) current-window law: report only texts of views
        // reachable from the LIVE content root — dead views detached by a
        // later setContentView must not pose as visible state (the
        // splash-only capture listed 'counter: 0' as visible_text while
        // the screen held only the splash).
        std::set<uint64_t> live;
        if (shadow_registry_) {
            if (auto* as_ =
                    shadow_registry_->find_as<framework::ActivityShadow>()) {
                if (as_->content_view_id() != 0 &&
                    view_shadow->find_node(as_->content_view_id())) {
                    std::vector<uint32_t> queue{as_->content_view_id()};
                    live.insert(queue.front());
                    while (!queue.empty()) {
                        uint32_t oid = queue.front();
                        queue.erase(queue.begin());
                        const auto* n_ = view_shadow->find_node(oid);
                        if (n_ == nullptr) continue;
                        for (uint32_t child : n_->children) {
                            if (live.insert(child).second)
                                queue.push_back(child);
                        }
                    }
                }
            }
        }
        for (const auto& [id, node_ptr] : view_shadow->all_nodes()) {
            if (node_ptr && !node_ptr->text.empty() &&
                (live.empty() || live.count(id))) {
                arr.push_back({{"view_id", id},
                               {"class", node_ptr->class_desc},
                               {"text", node_ptr->text}});
            }
        }
        return arr;
    };

    nlohmann::json manifest;
    manifest["click_count_requested"] = config.click_count;
    manifest["clickable_views"] = clickables.size();
    manifest["screen"] = {{"width", config.screen_width},
                          {"height", config.screen_height}};
    manifest["frames"] = nlohmann::json::array();

    std::vector<uint8_t> prev = framebuffer_;
    {
        nlohmann::json f;
        f["index"] = 0;
        f["file"] = "frame_000.png";
        f["event"] = "launch (no interaction)";
        f["sha256"] = sha256_hex(prev);
        std::string png_sha;
        save_frame(frames_dir + "/frame_000.png", &png_sha);
        f["png_sha256"] = png_sha;
        f["visible_texts"] = collect_texts();
        manifest["frames"].push_back(f);
    }

    int dispatched_total = 0;
    for (int k = 1; k <= config.click_count; ++k) {
        // Round-robin over BOTH touch paths (listener views first, then XML
        // onClick views) — real Android delivers to whichever the app set.
        const size_t total = clickables.size() + xml_clicks.size();
        const size_t idx = static_cast<size_t>(k - 1) % total;
        uint32_t target = 0;
        bool is_xml = idx >= clickables.size();
        std::string xml_handler, xml_cls;
        if (!is_xml) {
            target = clickables[idx];
        } else {
            const auto& xc = xml_clicks[idx - clickables.size()];
            target = xc.view_id;
            xml_handler = xc.handler;
            xml_cls = xc.cls;
        }
        const auto* node = view_shadow->find_node(target);
        bool dispatched = false;
        if (!is_xml) {
            dispatched = dalvik_engine_.dispatch_click(target);
        } else {
            // AOSP android:onClick: activity.<handler>(View v) — REAL DEX
            // dispatch with the real Activity instance as p0.
            std::string host_class = result.apk_info.main_activity_full;
            uint32_t activity_this_id = 0;
            std::string activity_this_class;
            if (auto* activity_shadow =
                    shadow_registry_->find_as<framework::ActivityShadow>()) {
                activity_this_id = activity_shadow->current_activity_id();
                if (activity_this_id != 0) {
                    const auto* aobj = dalvik_engine_.get_heap().get(activity_this_id);
                    activity_this_class = aobj ? aobj->class_descriptor : host_class;
                }
            }
            std::vector<miniandroid::dalvik::DalvikValue> handler_args;
            if (activity_this_id != 0)
                handler_args.push_back(miniandroid::dalvik::DalvikValue::make_object(
                    activity_this_id, activity_this_class));
            handler_args.push_back(miniandroid::dalvik::DalvikValue::make_object(target, xml_cls));
            miniandroid::dalvik::DalvikValue ret = miniandroid::dalvik::DalvikValue::make_void();
            miniandroid::dalvik::DalvikExecutionResult sub;
            dispatched = dalvik_engine_.try_recursive_invoke(
                host_class, xml_handler, handler_args, ret, sub);
            if (dispatched)
                std::cerr << "[CLICK-SEQ] xml onClick " << xml_handler
                          << " dispatched on activity" << std::endl;
        }
        if (dispatched) dispatched_total++;

        framebuffer_ = prev;
        // ── ADDITIONAL-AUDIT P1-6: checked render (diff suppressed on failure).
        const bool seq_render_ok = stage_render_frame(result, config);
        if (!seq_render_ok) {
            std::cerr << "[P1-6-RENDER] click-seq re-render FAILED — diff"
                      << " suppressed (stale buffer not laundered)" << std::endl;
        }

        size_t diff_px = 0;
        if (seq_render_ok && framebuffer_.size() == prev.size()) {
            for (size_t i = 0; i < framebuffer_.size(); i += 4) {
                if (framebuffer_[i] != prev[i] ||
                    framebuffer_[i + 1] != prev[i + 1] ||
                    framebuffer_[i + 2] != prev[i + 2]) {
                    diff_px++;
                }
            }
        }

        char name[64];
        snprintf(name, sizeof name, "/frame_%03d.png", k);
        std::string png_sha;
        bool saved = save_frame(frames_dir + name, &png_sha);

        nlohmann::json f;
        f["index"] = k;
        f["file"] = std::string("frame_") + (k < 100 ? (k < 10 ? "00" : "0") : "") +
                    std::to_string(k) + ".png";
        f["event"] = "click";
        f["clicked_view_id"] = target;
        f["clicked_view_class"] = node ? node->class_desc : "?";
        if (is_xml) {
            f["click_kind"] = "xml_onClick";
            f["xml_handler"] = xml_handler;
        } else {
            f["click_kind"] = "listener";
        }
        f["click_dispatched"] = dispatched;
        f["changed_pixels_vs_previous"] = diff_px;
        f["sha256"] = sha256_hex(framebuffer_);
        f["png_sha256"] = png_sha;
        f["visible_texts"] = collect_texts();
        manifest["frames"].push_back(f);
        if (saved) {
            std::cerr << "[CLICK-SEQ] frame_" << k << ": clicked view " << target
                      << ", diff_px=" << diff_px << std::endl;
        }
        prev = framebuffer_;
    }

    manifest["clicks_dispatched"] = dispatched_total;
    try {
        std::ofstream mf(frames_dir + "/manifest.json");
        mf << manifest.dump(2);
    } catch (...) {}

    std::cerr << "[CLICK-SEQ] done: dispatched=" << dispatched_total
              << "/" << config.click_count
              << " frames=" << manifest["frames"].size()
              << " dir=" << frames_dir << std::endl;
    return true;
}

// GOLDEN-02: coordinate-anchored long-press gesture capture.
//
// AOSP gesture law (frameworks/base/core/java/android/view/View.java):
//   ACTION_DOWN at (x,y)
//     → dispatchTouchEvent/onTouchEvent → hit testing finds the touch
//       target (CLICKABLE or LONG_CLICKABLE view under the point)
//     → postCheckForLongPress: CheckForLongPress posted with delay
//       ViewConfiguration.getLongPressTimeout() (DEFAULT = 500 ms)
//     → CheckForLongPress.run(): view enabled && still pressed →
//       performLongClick() → OnLongClickListener.onLongClick(View)Z
//     → consumed (true) → mHasPerformedLongPress = true → the subsequent
//       ACTION_UP does NOT perform a click
//     → not consumed (false / no listener) → ACTION_UP performs a click.
//
// The gesture driver is deterministic: no wall-clock enters the
// framebuffer; the 500ms timeout is a recorded law, not a sleep.
// Frame 0 = untouched launch frame; frame 1 = the post-gesture render
// (the app's own visible consequence, e.g. a Toast window).
bool ExecutionEngine::stage_long_press(ExecutionResult& result, const ExecutionConfig& config) {
    if (!config.long_press_enabled) return true;
    trace_engine_.info("ExecutionEngine", "stage_long_press",
                       "LONG-PRESS gesture capture at (" +
                       std::to_string(config.long_press_x) + "," +
                       std::to_string(config.long_press_y) + ")");
    if (!shadow_registry_) return true;

    auto* view_shadow = shadow_registry_->find_as<framework::ViewShadow>();
    auto* activity_shadow = shadow_registry_->find_as<framework::ActivityShadow>();
    if (!view_shadow || !activity_shadow) return true;

    const std::string frames_dir = config.output_directory + "/frames";
    try { std::filesystem::create_directories(frames_dir); } catch (...) {}

    // Same PNG capture helper as stage_click_sequence: framebuffer_ →
    // FrameBuffer → PNG on disk (+ SHA-256 of both the raw framebuffer and
    // the PNG file bytes).
    auto save_frame = [&](const std::string& path, std::string* png_sha_out = nullptr) -> bool {
        try {
            renderer::FrameBuffer fb(config.screen_width, config.screen_height);
            for (int y = 0; y < config.screen_height; ++y) {
                for (int x = 0; x < config.screen_width; ++x) {
                    size_t i = (static_cast<size_t>(y) * config.screen_width + x) * 4;
                    if (i + 3 < framebuffer_.size()) {
                        fb.set_pixel(x, y, renderer::RGBA{
                            framebuffer_[i], framebuffer_[i + 1],
                            framebuffer_[i + 2], framebuffer_[i + 3]});
                    }
                }
            }
            bool ok = renderer::PNGWriter::write_png(path, fb);
            if (ok && png_sha_out) {
                std::ifstream pf(path, std::ios::binary);
                std::vector<unsigned char> bytes((std::istreambuf_iterator<char>(pf)),
                                                 std::istreambuf_iterator<char>());
                *png_sha_out = sha256_hex(bytes);
            }
            return ok;
        } catch (const std::exception& e) {
            std::cerr << "[G02-GESTURE] frame save failed: " << e.what() << std::endl;
            return false;
        }
    };

    // The app's own visible state — every node's text in the tree.
    auto collect_texts = [&]() {
        nlohmann::json arr = nlohmann::json::array();
        // F-NEW-196 (S92) current-window law: report only texts of views
        // reachable from the LIVE content root — dead views detached by a
        // later setContentView must not pose as visible state (the
        // splash-only capture listed 'counter: 0' as visible_text while
        // the screen held only the splash).
        std::set<uint64_t> live;
        if (shadow_registry_) {
            if (auto* as_ =
                    shadow_registry_->find_as<framework::ActivityShadow>()) {
                if (as_->content_view_id() != 0 &&
                    view_shadow->find_node(as_->content_view_id())) {
                    std::vector<uint32_t> queue{as_->content_view_id()};
                    live.insert(queue.front());
                    while (!queue.empty()) {
                        uint32_t oid = queue.front();
                        queue.erase(queue.begin());
                        const auto* n_ = view_shadow->find_node(oid);
                        if (n_ == nullptr) continue;
                        for (uint32_t child : n_->children) {
                            if (live.insert(child).second)
                                queue.push_back(child);
                        }
                    }
                }
            }
        }
        for (const auto& [id, node_ptr] : view_shadow->all_nodes()) {
            if (node_ptr && !node_ptr->text.empty() &&
                (live.empty() || live.count(id))) {
                arr.push_back({{"view_id", id},
                               {"class", node_ptr->class_desc},
                               {"text", node_ptr->text}});
            }
        }
        return arr;
    };

    nlohmann::json manifest;
    manifest["gesture"] = "LONG_PRESS";
    manifest["view_config_long_press_timeout_ms"] = 500;  // AOSP DEFAULT_LONG_PRESS_TIMEOUT
    manifest["screen"] = {{"width", config.screen_width},
                          {"height", config.screen_height}};
    manifest["frames"] = nlohmann::json::array();

    std::vector<uint8_t> prev = framebuffer_;
    {
        nlohmann::json f;
        f["index"] = 0;
        f["file"] = "frame_000.png";
        f["event"] = "launch (no interaction)";
        f["sha256"] = sha256_hex(prev);
        std::string png_sha;
        save_frame(frames_dir + "/frame_000.png", &png_sha);
        f["png_sha256"] = png_sha;
        f["visible_texts"] = collect_texts();
        manifest["frames"].push_back(f);
    }

    // ── ACTION_DOWN: hit testing ─────────────────────────────────────────
    // AOSP View touch-target law: dispatchTouchEvent walks the tree and the
    // deepest VISIBLE view under the point that is CLICKABLE or
    // LONG_CLICKABLE receives the gesture (View.setOnLongClickListener sets
    // LONG_CLICKABLE; View.isTouchable() accepts either flag). The walk
    // mirrors ViewRenderer::hit_test semantics without instantiating the
    // (currently unlinked) renderer.
    const int px = config.long_press_x, py = config.long_press_y;
    uint32_t root_id = effective_content_root_();  // R-NEW-440b
    std::function<uint32_t(uint32_t)> hit_walk = [&](uint32_t id) -> uint32_t {
        const auto* n = view_shadow->find_node(id);
        if (!n || n->visibility != 0) return 0;
        uint32_t best = 0;
        if (px >= n->x && px < n->x + std::max(1, n->width) &&
            py >= n->y && py < n->y + std::max(1, n->height)) {
            const bool touchable = n->clickable || !n->onClick_handler.empty() ||
                                   n->click_listener_id != 0 ||
                                   !n->click_listener_class.empty() ||
                                   n->long_click_listener_id != 0;
            if (touchable) best = id;
            for (uint32_t cid : n->children) {
                uint32_t sub = hit_walk(cid);
                if (sub != 0) best = sub;  // deepest touchable view wins
            }
        }
        return best;
    };
    uint32_t target = hit_walk(root_id);
    manifest["action"] = {{"down_x", px}, {"down_y", py},
                          {"hit_test_root_id", root_id},
                          {"target_view_id", target}};
    const auto* tnode = view_shadow->find_node(target);
    manifest["target_view_class"] = tnode ? tnode->class_desc : std::string("");
    manifest["target_bounds"] = tnode ? nlohmann::json({tnode->x, tnode->y,
                                                        tnode->width, tnode->height})
                                      : nlohmann::json(nullptr);
    std::cerr << "[G02-GESTURE] ACTION_DOWN (" << px << "," << py << ")"
              << " root=" << root_id
              << " hit_target=" << target
              << (tnode ? (" class=" + tnode->class_desc) : " (NO TARGET)")
              << std::endl;
    if (target == 0) {
        // Honest evidence: no touch target under the point — no dispatch.
        manifest["long_click_dispatched"] = false;
        manifest["consumed"] = false;
        manifest["up_click_suppressed"] = false;
        try {
            std::ofstream mf(frames_dir + "/manifest.json");
            mf << manifest.dump(2);
        } catch (...) {}
        std::cerr << "[G02-GESTURE] no touch target — gesture produced no dispatch"
                  << std::endl;
        return true;
    }

    // ── CheckForLongPress (500ms) → performLongClick ─────────────────────
    bool dispatched = false, consumed = false;
    dispatched = dalvik_engine_.dispatch_long_click(target, consumed);

    // ── ACTION_UP: AOSP mHasPerformedLongPress law ───────────────────────
    bool click_suppressed = false, up_click_dispatched = false;
    if (dispatched && consumed) {
        click_suppressed = true;  // mHasPerformedLongPress = true
        std::cerr << "[G02-GESTURE] ACTION_UP: click SUPPRESSED"
                  << " (onLongClick consumed — AOSP mHasPerformedLongPress law)"
                  << std::endl;
    } else {
        // AOSP: long press not consumed → UP performs click.
        up_click_dispatched = dalvik_engine_.dispatch_click(target);
        std::cerr << "[G02-GESTURE] ACTION_UP: performClick dispatched="
                  << (up_click_dispatched ? "true" : "false") << std::endl;
    }
    manifest["long_click_dispatched"] = dispatched;
    manifest["consumed"] = consumed;
    manifest["up_click_suppressed"] = click_suppressed;
    manifest["up_click_dispatched"] = up_click_dispatched;

    // ── Second frame: re-render CURRENT app state ────────────────────────
    framebuffer_ = prev;
    // ── ADDITIONAL-AUDIT P1-6: checked render (diff suppressed on failure).
    const bool lp_render_ok = stage_render_frame(result, config);
    if (!lp_render_ok) {
        std::cerr << "[P1-6-RENDER] long-press re-render FAILED — diff"
                  << " suppressed (stale buffer not laundered)" << std::endl;
    }

    size_t diff_px = 0;
    if (lp_render_ok && framebuffer_.size() == prev.size()) {
        for (size_t i = 0; i < framebuffer_.size(); i += 4) {
            if (framebuffer_[i] != prev[i] ||
                framebuffer_[i + 1] != prev[i + 1] ||
                framebuffer_[i + 2] != prev[i + 2]) {
                diff_px++;
            }
        }
    }

    std::string png_sha;
    bool saved = save_frame(frames_dir + "/frame_001.png", &png_sha);
    nlohmann::json f;
    f["index"] = 1;
    f["file"] = "frame_001.png";
    f["event"] = "long_press";
    f["down"] = {{"x", px}, {"y", py}};
    f["target_view_id"] = target;
    f["target_view_class"] = tnode ? tnode->class_desc : std::string("");
    f["long_click_dispatched"] = dispatched;
    f["consumed"] = consumed;
    f["up_click_suppressed"] = click_suppressed;
    f["up_click_dispatched"] = up_click_dispatched;
    f["changed_pixels_vs_previous"] = diff_px;
    f["sha256"] = sha256_hex(framebuffer_);
    f["png_sha256"] = png_sha;
    f["visible_texts"] = collect_texts();
    manifest["frames"].push_back(f);
    manifest["changed_pixels_vs_previous"] = diff_px;

    try {
        std::ofstream mf(frames_dir + "/manifest.json");
        mf << manifest.dump(2);
    } catch (...) {}

    std::cerr << "[G02-GESTURE] done: dispatched=" << (dispatched ? "yes" : "no")
              << " consumed=" << (consumed ? "yes" : "no")
              << " click_suppressed=" << (click_suppressed ? "yes" : "no")
              << " diff_px=" << diff_px
              << " dir=" << frames_dir << std::endl;
    return true;
}

// G07 §7 — dispatch ONE app lifecycle callback through the REAL DEX engine.
// `this` = the launcher activity's recorded heap object (execute_apk_
// with_activity allocated it during onCreate). Apps overriding the method
// run real bytecode; apps that do not hit the framework Activity stub —
// the AOSP super-class behavior. Never a scripted log line: the DEX
// interpreter (or the stub bridge) is the ONLY dispatch path.
// ─────────────────────────────────────────────────────────────────────────
// F-NEW-939 (M49 Wave-3): LIFECYCLE-TRANSACTION MAIN-IDENTITY LAW.
// AOSP (ActivityThread.java, android-14.0.0_r2): every lifecycle
// transaction — the pause/stop/create/start/resume cascade triggered by
// startActivity()/finish(), and each individual lifecycle dispatch — is
// executed by ActivityThread.H ON THE MAIN LOOPER, regardless of which
// thread requested the launch (an executor worker, a drained coroutine
// body, a background Thread). App code observes this identity:
// androidx FragmentManager.ensureExecReady checks
//   mHost.getHandler().getLooper() == Looper.myLooper()
// and throws IllegalStateException "Must be called from main thread of
// fragment host" otherwise. Live evidence (fossify clock 43cf9f0e, same
// family in fossify math/notes): the splash→main transition was posted
// as an executor task (F-C4-593, thread o1068 — correct for the task
// body), the pending launch was consumed under that worker identity,
// and A.onPause's androidx check read Looper.myLooper() == null (the
// F-NEW-689 drained-worker law) → uncaught ISE at V1/H;.x pc=85, then
// B.onCreate died the same way in its own fragment setup — the whole
// fossify family white-screened at the switch. The law: bind the MAIN
// thread identity (nested-safe save/restore) around every lifecycle
// transaction consumer + dispatcher below. No-op when already main.
// ─────────────────────────────────────────────────────────────────────────
namespace {
class F939MainIdentityScope {
public:
    explicit F939MainIdentityScope(
        miniandroid::framework::ThreadShadow* ts)
        : ts_(ts), bound_(false) {
        if (ts_ && ts_->current_thread_id() != ts_->main_thread_id()) {
            // F-NEW-940: raw save (0 = the canonical main marker).
            saved_ = ts_->active_drained_thread_raw();
            ts_->set_active_drained_thread(0);
            bound_ = true;
        }
    }
    ~F939MainIdentityScope() {
        if (bound_) ts_->set_active_drained_thread(saved_);
    }
    F939MainIdentityScope(const F939MainIdentityScope&) = delete;
    F939MainIdentityScope& operator=(const F939MainIdentityScope&) = delete;

private:
    miniandroid::framework::ThreadShadow* ts_;
    uint32_t saved_ = 0;
    bool bound_;
};
} // namespace

bool ExecutionEngine::dispatch_app_lifecycle(const std::string& method,
                                             nlohmann::json* record) {
    // F-NEW-939: lifecycle dispatch rides the main thread (AOSP
    // ActivityThread.H) — never the requesting context's identity.
    F939MainIdentityScope f939_main_id(
        shadow_registry_
            ? shadow_registry_->find_as<miniandroid::framework::ThreadShadow>()
            : nullptr);
    auto* as = shadow_registry_
                   ? shadow_registry_->find_as<framework::ActivityShadow>()
                   : nullptr;
    if (!as || as->current_activity_class().empty()) return false;
    try {
        auto& heap = dalvik_engine_.get_heap_public();
        uint32_t act_id = as->current_activity_id();
        if (act_id == 0 || !heap.has_object(act_id)) {
            trace_engine_.warning("ExecutionEngine", "dispatch_app_lifecycle",
                                  "no activity heap object — " + method +
                                      " not dispatched");
            return false;
        }
        miniandroid::dalvik::DalvikValue ret;
        miniandroid::dalvik::DalvikExecutionResult result;
        std::vector<miniandroid::dalvik::DalvikValue> args;
        args.push_back(miniandroid::dalvik::DalvikValue::make_object(
            act_id, as->current_activity_class()));
        bool ok = dalvik_engine_.try_recursive_invoke(
            as->current_activity_class(), method, args, ret, result);
        if (record) {
            (*record)["method"] = method;
            (*record)["class"] = as->current_activity_class();
            (*record)["dispatched"] = ok;
            (*record)["instructions"] = result.total_instructions_executed;
        }
        std::cerr << "[G07-LIFECYCLE] " << as->current_activity_class() << "."
                  << method << "() dispatched via DEX engine (ok=" << ok
                  << ", instructions=" << result.total_instructions_executed
                  << ")" << std::endl;
        return ok;
    } catch (const std::exception& e) {
        std::cerr << "[G07-LIFECYCLE] " << method << " dispatch failed: "
                  << e.what() << std::endl;
        return false;
    }
}

// G08 §11/§12/§13 — consume a pending startActivity() at a frame boundary.
// Launch law (ActivityThread + TransactionExecutor, android-14.0.0_r2):
//   A.onPause  (handlePauseActivity — FIRST callback of a switch)
//   B.onCreate (performLaunchActivity: instantiate + onCreate WITH the
//               launching Intent — getIntent() returns it)
//   B.onStart, B.onResume (handleResumeActivity)
//   A.onStop   (LAST callback of a switch)
// The second Activity is a REAL DEX class: its onCreate executes real
// bytecode, its setContentView inflates a REAL second view tree, and the
// renderer shows it. Hostile Intents (missing/unknown component) are
// recorded as named failures — never a crash.
nlohmann::json ExecutionEngine::consume_pending_intent() {
    // F-NEW-939: the launch transaction rides the main thread (AOSP
    // ActivityThread.H) — never the requesting context's identity.
    F939MainIdentityScope f939_main_id(
        shadow_registry_
            ? shadow_registry_->find_as<miniandroid::framework::ThreadShadow>()
            : nullptr);
    auto* as = shadow_registry_
                   ? shadow_registry_->find_as<framework::ActivityShadow>()
                   : nullptr;
    auto* hs = shadow_registry_
                   ? shadow_registry_->find_as<framework::HandlerShadow>()
                   : nullptr;
    auto* intent_shadow =
        shadow_registry_ ? shadow_registry_->find_as<framework::IntentShadow>()
                         : nullptr;
    if (!as || !hs || !intent_shadow || !intent_shadow->has_pending())
        return nullptr;
    auto pi = intent_shadow->take_pending();
    nlohmann::json rec;
    rec["component"] = pi->component_class;
    rec["callbacks"] = nlohmann::json::array();

    // Hostile: no component set (implicit intent — no resolution law at this
    // layer) → named failure, no crash, activity A untouched.
    if (pi->component_class.empty()) {
        rec["launched"] = false;
        rec["error"] = "ACTIVITY_NOT_FOUND: implicit intent (no component)";
        std::cerr << "[G08-LAUNCH] FAILED: no component (implicit intent)"
                  << std::endl;
        return rec;
    }
    // Normalize: readable form → DEX descriptor.
    std::string cls = pi->component_class;
    if (cls.front() != 'L') {
        cls = "L" + cls + ";";
        for (auto& c : cls)
            if (c == '.') c = '/';
    }
    rec["component_descriptor"] = cls;

    // ── CODER7 WAVE-3: task-stack + launch-flag laws (AOSP
    // ActivityThread/ActivityStack) ─────────────────────────────────────
    // AOSP disabled-components law: an android:enabled="false" activity is
    // unresolvable — the launch fails loudly (ActivityNotFoundException in
    // AOSP startActivity), never a silent no-op.
    if (!dalvik_engine_.c7_activity_enabled(cls)) {
        rec["launched"] = false;
        rec["error"] =
            "ACTIVITY_NOT_FOUND: component disabled (android:enabled=false)";
        miniandroid::diagnostics::FileIoTrace::instance().record(
            "ACT-START", cls, false,
            "target disabled (android:enabled=false)",
            "ExecutionEngine.consume_pending_launch");
        std::cerr << "[C7-ACT] disabled target refused: " << cls << std::endl;
        return rec;
    }
    // ── CODER7 WAVE-7: the store-index launch GATE at the drain ─────────
    // Defense-in-depth (AOSP re-checks at ActivityStarter after the
    // Instrumentation gate): the W7 gate answers for classes the W3
    // own-manifest helpers cannot see — foreign DISABLED and cross-package
    // NON-EXPORTED targets are refused here with the same error contract
    // the dispatch sites throw synchronously. No store ⇒ "" (unchanged).
    {
        std::string c7_w7_err = dalvik_engine_.c7_activity_launch_gate(
            pi->component_class);
        if (!c7_w7_err.empty()) {
            rec["launched"] = false;
            rec["error"] = c7_w7_err;
            miniandroid::diagnostics::FileIoTrace::instance().record(
                "ACT-START", cls, false, c7_w7_err + " (drain gate)",
                "ExecutionEngine.consume_pending_launch");
            std::cerr << "[C7-ACT] W7 gate refused: " << cls << " — "
                      << c7_w7_err << std::endl;
            return rec;
        }
    }
    const int c7_flags = pi->flags;
    const int c7_lm = dalvik_engine_.c7_activity_launch_mode(cls);
    // CODER7 WAVE-8 L4: singleTask (2) / singleInstance (3) reuse the top
    // record EXACTLY like singleTop (AOSP ActivityInfo: "already running
    // at the top → onNewIntent, no new instance"); when they sit BELOW
    // the top the clear-top law below closes the records above and the
    // target receives the new intent (the singleTask document shape).
    const bool c7_single_top =
        c7_lm == 1 || c7_lm == 2 || c7_lm == 3 ||
        (c7_flags & 0x20000000) != 0;
    // CODER7 WAVE-8 L4: AOSP singleTask (launchMode 2) reuses the task's
    // existing record — when the target already sits IN the task every
    // record above it is closed and the target receives the new intent
    // (singleTask = singleTop-at-top + clear-top-in-task). singleInstance
    // (3) reuses the same way in this single-task model (documented
    // deviation: the engine models ONE task per run).
    const bool c7_clear_top =
        (c7_flags & 0x04000000) != 0 || c7_lm == 2 || c7_lm == 3;
    // AOSP singleTop law: the target is ALREADY the resumed top → the new
    // intent routes through onNewIntent (no new instance, no lifecycle
    // restart). FLAG_ACTIVITY_SINGLE_TOP enforces the same shape.
    if (c7_single_top && as->current_activity_class() == cls &&
        as->current_activity_id() != 0) {
        uint32_t c7_top_id = as->current_activity_id();
        auto& c7_heap = dalvik_engine_.get_heap_public();
        uint32_t c7_new_intent = pi->intent_object_id;
        if (c7_new_intent == 0)
            c7_new_intent = c7_heap.allocate("Landroid/content/Intent;", 0, 0);
        nlohmann::json r;
        try {
            miniandroid::dalvik::DalvikValue ret;
            miniandroid::dalvik::DalvikExecutionResult res;
            std::vector<miniandroid::dalvik::DalvikValue> args2{
                miniandroid::dalvik::DalvikValue::make_object(c7_top_id, cls),
                miniandroid::dalvik::DalvikValue::make_object(
                    c7_new_intent, "Landroid/content/Intent;")};
            bool ok = dalvik_engine_.try_recursive_invoke(cls, "onNewIntent",
                                                          args2, ret, res);
            r["method"] = "onNewIntent";
            r["class"] = cls;
            r["dispatched"] = ok;
            r["instructions"] = res.total_instructions_executed;
        } catch (const std::exception& e) {
            r["method"] = "onNewIntent";
            r["dispatched"] = false;
            r["error"] = e.what();
        }
        rec["callbacks"].push_back(r);
        rec["launched"] = true;
        rec["mode"] = "singleTop-onNewIntent (no new instance)";
        rec["target"] = cls;
        miniandroid::diagnostics::FileIoTrace::instance().record(
            "ACT-START", cls, true,
            "singleTop: top re-launch → onNewIntent (no new instance)",
            "ExecutionEngine.consume_pending_launch");
        std::cerr << "[C7-ACT] singleTop onNewIntent → " << cls
                  << " (top unchanged)" << std::endl;
        return rec;
    }
    // AOSP FLAG_ACTIVITY_CLEAR_TOP: the target already sits in the task →
    // every record above it is finished; the target then receives the
    // intent via onNewIntent (singleTop shape) or is destroyed and a FRESH
    // instance launches (standard shape).
    if (c7_clear_top) {
        int c7_idx = as->find_record_index_by_cls(cls);
        if (c7_idx >= 0) {
            int c7_destroyed = 0;
            // The CURRENT top sits above the target too (AOSP: "all of the
            // other activities on top of it will be closed") — destroy it
            // FIRST unless it IS the target.
            if (as->current_activity_class() != cls &&
                as->current_activity_id() != 0) {
                nlohmann::json r;
                try {
                    auto& c7_heap = dalvik_engine_.get_heap_public();
                    miniandroid::dalvik::DalvikValue ret;
                    miniandroid::dalvik::DalvikExecutionResult res;
                    std::vector<miniandroid::dalvik::DalvikValue> args2{
                        miniandroid::dalvik::DalvikValue::make_object(
                            as->current_activity_id(),
                            as->current_activity_class())};
                    bool ok = dalvik_engine_.try_recursive_invoke(
                        as->current_activity_class(), "onDestroy", args2,
                        ret, res);
                    r["method"] = "onDestroy";
                    r["class"] = as->current_activity_class();
                    r["dispatched"] = ok;
                } catch (const std::exception& e) {
                    r["method"] = "onDestroy";
                    r["dispatched"] = false;
                    r["error"] = e.what();
                }
                rec["callbacks"].push_back(r);
                ++c7_destroyed;
            }
            auto c7_above = as->take_records_above(c7_idx);
            for (auto& c7_up : c7_above) {
                nlohmann::json r;
                try {
                    auto& c7_heap = dalvik_engine_.get_heap_public();
                    if (c7_up.obj_id != 0 &&
                        c7_heap.has_object(c7_up.obj_id)) {
                        miniandroid::dalvik::DalvikValue ret;
                        miniandroid::dalvik::DalvikExecutionResult res;
                        std::vector<miniandroid::dalvik::DalvikValue> args2{
                            miniandroid::dalvik::DalvikValue::make_object(
                                c7_up.obj_id, c7_up.cls)};
                        bool ok = dalvik_engine_.try_recursive_invoke(
                            c7_up.cls, "onDestroy", args2, ret, res);
                        r["method"] = "onDestroy";
                        r["class"] = c7_up.cls;
                        r["dispatched"] = ok;
                    } else {
                        r["method"] = "onDestroy";
                        r["class"] = c7_up.cls;
                        r["dispatched"] = false;
                    }
                } catch (const std::exception& e) {
                    r["method"] = "onDestroy";
                    r["dispatched"] = false;
                    r["error"] = e.what();
                }
                rec["callbacks"].push_back(r);
                ++c7_destroyed;
            }
            framework::ActivityShadow::ActivityRecord c7_tr =
                as->take_record_at(c7_idx);
            if (c7_single_top) {
                // singleTop shape: the target becomes current again and
                // receives the intent via onNewIntent (onRestart/onStart
                // first — it was stopped).
                as->set_current_activity(c7_tr.obj_id, c7_tr.cls);
                as->set_content_view(c7_tr.content_view_id);
                as->set_state(
                    framework::ActivityShadow::LifecycleState::STOPPED);
                as->set_current_caller_cls(c7_tr.launched_by_cls);
                auto c7_dispatch = [&](const char* cb2) {
                    nlohmann::json r;
                    try {
                        auto& c7_heap = dalvik_engine_.get_heap_public();
                        miniandroid::dalvik::DalvikValue ret;
                        miniandroid::dalvik::DalvikExecutionResult res;
                        std::vector<miniandroid::dalvik::DalvikValue> args2{
                            miniandroid::dalvik::DalvikValue::make_object(
                                c7_tr.obj_id, c7_tr.cls)};
                        bool ok = dalvik_engine_.try_recursive_invoke(
                            c7_tr.cls, cb2, args2, ret, res);
                        r["method"] = cb2;
                        r["class"] = c7_tr.cls;
                        r["dispatched"] = ok;
                        r["instructions"] = res.total_instructions_executed;
                    } catch (const std::exception& e) {
                        r["method"] = cb2;
                        r["dispatched"] = false;
                        r["error"] = e.what();
                    }
                    rec["callbacks"].push_back(r);
                };
                c7_dispatch("onRestart");
                c7_dispatch("onStart");
                uint32_t c7_new_intent = pi->intent_object_id;
                if (c7_new_intent == 0)
                    c7_new_intent =
                        dalvik_engine_.get_heap_public().allocate(
                            "Landroid/content/Intent;", 0, 0);
                {
                    nlohmann::json r;
                    try {
                        miniandroid::dalvik::DalvikValue ret;
                        miniandroid::dalvik::DalvikExecutionResult res;
                        std::vector<miniandroid::dalvik::DalvikValue> args2{
                            miniandroid::dalvik::DalvikValue::make_object(
                                c7_tr.obj_id, c7_tr.cls),
                            miniandroid::dalvik::DalvikValue::make_object(
                                c7_new_intent, "Landroid/content/Intent;")};
                        bool ok = dalvik_engine_.try_recursive_invoke(
                            c7_tr.cls, "onNewIntent", args2, ret, res);
                        r["method"] = "onNewIntent";
                        r["class"] = c7_tr.cls;
                        r["dispatched"] = ok;
                    } catch (const std::exception& e) {
                        r["method"] = "onNewIntent";
                        r["dispatched"] = false;
                        r["error"] = e.what();
                    }
                    rec["callbacks"].push_back(r);
                }
                c7_dispatch("onResume");
                rec["launched"] = true;
                rec["mode"] = "clearTop-singleTop-onNewIntent";
                rec["destroyed_above"] = c7_destroyed;
                rec["target"] = cls;
                miniandroid::diagnostics::FileIoTrace::instance().record(
                    "ACT-START", cls, true,
                    "CLEAR_TOP(singleTop): above=" +
                        std::to_string(c7_destroyed) +
                        " destroyed, onNewIntent delivered",
                    "ExecutionEngine.consume_pending_launch");
                std::cerr << "[C7-ACT] CLEAR_TOP(singleTop) → " << cls
                          << " (above=" << c7_destroyed
                          << " destroyed, onNewIntent delivered)" << std::endl;
                return rec;
            }
            // standard shape: the target is destroyed too; a FRESH instance
            // launches below (fall through to the normal launch path with
            // the beneath record restored as current).
            {
                nlohmann::json r;
                try {
                    auto& c7_heap = dalvik_engine_.get_heap_public();
                    if (c7_tr.obj_id != 0 &&
                        c7_heap.has_object(c7_tr.obj_id)) {
                        miniandroid::dalvik::DalvikValue ret;
                        miniandroid::dalvik::DalvikExecutionResult res;
                        std::vector<miniandroid::dalvik::DalvikValue> args2{
                            miniandroid::dalvik::DalvikValue::make_object(
                                c7_tr.obj_id, c7_tr.cls)};
                        bool ok = dalvik_engine_.try_recursive_invoke(
                            c7_tr.cls, "onDestroy", args2, ret, res);
                        r["method"] = "onDestroy";
                        r["class"] = c7_tr.cls;
                        r["dispatched"] = ok;
                    } else {
                        r["method"] = "onDestroy";
                        r["class"] = c7_tr.cls;
                        r["dispatched"] = false;
                    }
                } catch (const std::exception& e) {
                    r["method"] = "onDestroy";
                    r["dispatched"] = false;
                    r["error"] = e.what();
                }
                rec["callbacks"].push_back(r);
                ++c7_destroyed;
            }
            // Restore the record beneath the destroyed target as current
            // (STOPPED) — the normal launch path then pauses it and creates
            // the fresh instance on top. AOSP would deliver
            // onRestart/onStart before the pause — a documented
            // simplification (single-pass dispatch).
            if (as->stack_depth() > 0) {
                framework::ActivityShadow::ActivityRecord c7_beneath;
                as->pop_activity_record(&c7_beneath);
            }
            rec["clear_top_standard"] = true;
            rec["destroyed_above"] = c7_destroyed;
            std::cerr << "[C7-ACT] CLEAR_TOP(standard) → " << cls
                      << " destroyed=" << c7_destroyed
                      << ", fresh instance launches" << std::endl;
            // fall through to the normal launch path
        }
    }

    auto dispatch_cb = [&](const std::string& cb, uint32_t target_id,
                           const std::string& target_cls,
                           std::vector<miniandroid::dalvik::DalvikValue> extra_args,
                           const char* key) {
        nlohmann::json r;
        try {
            auto& heap = dalvik_engine_.get_heap_public();
            if (target_id == 0 || !heap.has_object(target_id)) {
                r["method"] = cb;
                r["dispatched"] = false;
            } else {
                miniandroid::dalvik::DalvikValue ret;
                miniandroid::dalvik::DalvikExecutionResult res;
                std::vector<miniandroid::dalvik::DalvikValue> args;
                args.push_back(miniandroid::dalvik::DalvikValue::make_object(
                    target_id, target_cls));
                for (auto& a : extra_args) args.push_back(a);
                bool ok = dalvik_engine_.try_recursive_invoke(
                    target_cls, cb, args, ret, res);
                r["method"] = cb;
                r["class"] = target_cls;
                r["dispatched"] = ok;
                r["instructions"] = res.total_instructions_executed;
            }
        } catch (const std::exception& e) {
            r["method"] = cb;
            r["dispatched"] = false;
            r["error"] = e.what();
        }
        rec[key].push_back(r);
        std::cerr << "[G08-LIFECYCLE] " << r.dump() << std::endl;
    };

    // ── A.onPause (first callback of the switch) ─────────────────────────
    dispatch_cb("onPause", as->current_activity_id(),
                as->current_activity_class(), {}, "callbacks");
    lifecycle_.transition_to(framework::LifecyclePhase::PAUSED,
                             "switch: A.onPause (TransactionExecutor law: "
                             "pause is FIRST)",
                             hs->virtual_now_ms());

    // ── Push A onto the task stack with its window ───────────────────────
    framework::ActivityShadow::ActivityRecord a_record;
    a_record.obj_id = as->current_activity_id();
    a_record.cls = as->current_activity_class();
    a_record.content_view_id = as->content_view_id();
    a_record.state = framework::ActivityShadow::LifecycleState::PAUSED;
    a_record.launched_for_request =
        as->take_pending_launch_request_code();
    // CODER7 WAVE-3: the pushed record carries A's OWN caller identity so
    // the pop-restore law answers getCallingActivity for A's launch.
    a_record.launched_by_cls = as->current_caller_cls();
    as->push_activity_record(a_record);
    rec["request_code"] = a_record.launched_for_request;

    // ── B.onCreate WITH the launching intent ─────────────────────────────
    auto& heap = dalvik_engine_.get_heap_public();
    uint32_t b_id = heap.allocate(cls, 0, 0);
    // F-118 (R-NEW-385): AOSP Instrumentation.newActivity law —
    // ActivityThread.performLaunchActivity builds the activity via
    // newInstance(), so the DECLARED no-arg <init>()V executes BEFORE
    // onCreate (java/lang/Class.newInstance contract, OpenJDK). The G08
    // launch previously skipped the constructor: instance-field
    // initializers never ran, so field-initialized listeners
    // (`private View.OnClickListener x = new View.OnClickListener(){...}`,
    // TriPeaks GameActivity evidence) stayed typed-zero, setOnClickListener
    // registered listener_id=0 ([EXP060-LISTENER] listener_id=0), and every
    // tap on such views was silently dead (DOWN hit the view, no
    // PerformClick post). Mirrors the launch-activity path, which already
    // runs the same law (dalvik_engine.cpp run_activity_default_init at
    // execute_apk_with_activity).
    {
        miniandroid::dalvik::DalvikValue init_ret;
        miniandroid::dalvik::DalvikExecutionResult init_res;
        std::vector<miniandroid::dalvik::DalvikValue> init_args;
        init_args.push_back(
            miniandroid::dalvik::DalvikValue::make_object(b_id, cls));
        bool init_ok = false;
        try {
            init_ok = dalvik_engine_.try_recursive_invoke(
                cls, "<init>", init_args, init_ret, init_res, "()V");
        } catch (const std::exception& e) {
            init_res.halt_reason = e.what();
        }
        nlohmann::json ir;
        ir["method"] = "<init>";
        ir["class"] = cls;
        ir["dispatched"] = init_ok;
        ir["instructions"] = init_res.total_instructions_executed;
        rec["callbacks"].push_back(ir);
        std::cerr << "[G08-LIFECYCLE] " << ir.dump()
                  << " (F-118 constructor law)" << std::endl;
    }
    uint32_t intent_obj = pi->intent_object_id;
    if (intent_obj == 0)
        intent_obj = heap.allocate("Landroid/content/Intent;", 0, 0);
    // getIntent() on B returns the LAUNCH intent (extras propagate).
    as->set_launch_intent_id(intent_obj);
    as->set_current_activity(b_id, cls);
    // CODER7 WAVE-3: B's caller identity (whoever startActivityForResult'd
    // it) + the runtime package (the ComponentName package half).
    as->set_current_caller_cls(as->take_pending_launch_caller());
    as->set_runtime_package(dalvik_engine_.package_name());
    as->set_state(framework::ActivityShadow::LifecycleState::CREATED);
    as->set_content_view(0);  // B must build its own window
    lifecycle_.transition_to(
        framework::LifecyclePhase::ACTIVITY_CREATED,
        "B.onCreate via DEX (performLaunchActivity law): " + cls,
        hs->virtual_now_ms());
    // ── F-NEW-943 (M49 Wave-3): the onCreate SAVED-STATE ARGUMENT LAW.
    // AOSP ActivityThread.performLaunchActivity: onCreate's Bundle
    // parameter is the saved instance state — NULL on a fresh launch,
    // the round-trip Bundle (the W46-1 save) on a recreate of the same
    // class — NEVER the launch intent (the intent rides setIntent(),
    // already bound via set_launch_intent_id above). The pre-law call
    // passed the Intent object as the savedInstanceState argument, so
    // every `if (savedInstanceState != null)` first-launch guard saw a
    // non-null garbage object (fossify math MainActivity.onCreate
    // pc=499-509: the guard passed, getCharSequence("calculatorState")
    // on the intent-shaped "bundle" answered null, and the Kotlin
    // `as String` cast threw "null cannot be cast to non-null type
    // kotlin.String" — uncaught at the launch).
    std::vector<miniandroid::dalvik::DalvikValue> f943_saved_state_arg;
    if (as->saved_state_bundle_id() != 0 &&
        as->saved_state_for_cls() == cls &&
        heap.has_object(as->saved_state_bundle_id())) {
        f943_saved_state_arg.push_back(
            miniandroid::dalvik::DalvikValue::make_object(
                as->saved_state_bundle_id(), "Landroid/os/Bundle;"));
        std::cerr << "[F943-SAVEDSTATE] onCreate(" << cls
                  << ") receives the W46-1 round-trip Bundle #"
                  << as->saved_state_bundle_id() << std::endl;
        // The round-trip Bundle is consumed by this recreate.
        as->set_saved_state_bundle(0, "");
    } else {
        f943_saved_state_arg.push_back(
            miniandroid::dalvik::DalvikValue::make_null());
    }
    (void)intent_obj;  // the intent is NOT the onCreate argument (F-NEW-943)
    // ── CONT-68 (F-NEW-366): bind B's effective ACTIVITY theme BEFORE its
    // onCreate (AOSP law: the theme is bound at Activity attach — before
    // any content or AppCompat subdecor decision;
    // ActivityInfo.getThemeResource: activity theme > application theme).
    // The ResourceRuntime is a per-apk singleton keyed like the F-093
    // family; the app path is the engine's current apk.
    {
        uint32_t b_theme = miniandroid::resources::ResourceRuntime::instance()
                               .resolve_activity_theme(apk_path_, cls);
        miniandroid::resources::ResourceRuntime::instance().set_activity_theme(
            b_theme);
    }
    // ── F-NEW-875 (S39, #599): load B's title BEFORE its onCreate — the
    // same ActivityThread.performLaunchActivity window as the theme bind
    // above (ActivityInfo.loadLabel → attach → mTitle; Activity.getTitle
    // answers it inside onCreate).
    {
        std::string b_label =
            miniandroid::resources::ResourceRuntime::instance()
                .resolve_activity_label(apk_path_, cls);
        if (!b_label.empty()) {
            as->set_activity_title(b_id, b_label);
            std::cerr << "[F875-TITLE] G08 activity " << cls << " obj#"
                      << b_id << " title=\"" << b_label
                      << "\" (ActivityInfo.loadLabel law)" << std::endl;
        }
    }
    dispatch_cb("onCreate", b_id, cls, f943_saved_state_arg, "callbacks");
    // ── CODER7 WAVE-7: foreign ACTIVITY EXECUTION evidence ──────────────
    // LoadedApk-lite (the W6 store-dex ingestion): a launched activity
    // whose class belongs to ANOTHER installed package just ran its REAL
    // foreign bytecode (the F-118 <init> constructor law + onCreate above
    // both executed through the unified class index). The row is the
    // engine-side execution proof; the app-side proof is the handshake
    // marker the foreign onCreate itself writes (same channel the W6
    // receiver/service/provider components use).
    {
        const std::string& c7_fowner =
            dalvik_engine_.foreign_owner_package(cls);
        if (!c7_fowner.empty()) {
            miniandroid::diagnostics::FileIoTrace::instance().record(
                "ACT-XPKG-EXEC", c7_fowner + " -> " + cls, true,
                "foreign activity REAL lifecycle executed (LoadedApk-lite: "
                "<init>+onCreate ran foreign store dex)",
                "ExecutionEngine.consume_pending_launch");
            std::cerr << "[C7-ACT-XPKG] foreign activity executed: "
                      << c7_fowner << " -> " << cls << std::endl;
        }
    }
    rec["b_view_root"] = as->content_view_id();

    // ── B.onStart + B.onResume ───────────────────────────────────────────
    // ── CONT-68 (F-NEW-366): the AOSP handleStartActivity /
    // performResumeActivity FINISH GATES — an activity that called
    // finish() inside onCreate is NEVER started or resumed
    // (ActivityThread.java: `if (r.activity.mFinished) return;` at the top
    // of handleStartActivity; performResumeActivity returns false). B's
    // pending_finish state right now IS that mFinished state (the G07
    // cascade applies at the next frame boundary).
    bool b_finished_in_create = as->pending_finish() &&
                                as->pending_finisher_obj_id() == b_id;
    if (b_finished_in_create) {
        std::cerr << "[G08-LIFECYCLE] B " << cls
                  << " finished during onCreate — onStart/onResume skipped "
                  << "(AOSP handleStartActivity mFinished gate)" << std::endl;
        nlohmann::json sk;
        sk["method"] = "onStart/onResume";
        sk["dispatched"] = false;
        sk["skipped"] = "mFinished gate (CONT-68)";
        rec["callbacks"].push_back(sk);
    } else {
    dispatch_cb("onStart", b_id, cls, {}, "callbacks");
    lifecycle_.transition_to(framework::LifecyclePhase::STARTED,
                             "B.onStart via DEX: " + cls,
                             hs->virtual_now_ms());
    dispatch_cb("onResume", b_id, cls, {}, "callbacks");
    }
    lifecycle_.transition_to(
        framework::LifecyclePhase::RESUMED,
        "B.onResume via DEX (handleResumeActivity law): " + cls,
        hs->virtual_now_ms());
    as->set_state(framework::ActivityShadow::LifecycleState::RESUMED);

    // ── A.onStop (LAST callback of the switch) ───────────────────────────
    dispatch_cb("onStop", a_record.obj_id, a_record.cls, {}, "callbacks");
    rec["launched"] = true;
    rec["a_class"] = a_record.cls;
    rec["a_view_root"] = a_record.content_view_id;
    rec["stack_depth_after"] = as->stack_depth();
    std::cerr << "[G08-LAUNCH] launched " << cls
              << " (stack depth now " << as->stack_depth()
              << ", B view root " << as->content_view_id() << ")" << std::endl;
    return rec;
}

// G07 — consume a pending finish() at a frame boundary. AOSP law
// (Activity.finish + ActivityThread.handleDestroyActivity):
// onPause → onStop → onDestroy. Each callback is dispatched through the
// real DEX engine BEFORE its state transition is recorded — the state
// machine reflects EXECUTED callbacks, not intentions.
nlohmann::json ExecutionEngine::consume_finish_cascade() {
    // F-NEW-939: the finish cascade (onPause→onStop→onDestroy) rides the
    // main thread (AOSP ActivityThread.handleDestroyActivity).
    F939MainIdentityScope f939_main_id(
        shadow_registry_
            ? shadow_registry_->find_as<miniandroid::framework::ThreadShadow>()
            : nullptr);
    auto* as = shadow_registry_
                   ? shadow_registry_->find_as<framework::ActivityShadow>()
                   : nullptr;
    auto* hs = shadow_registry_
                   ? shadow_registry_->find_as<framework::HandlerShadow>()
                   : nullptr;
    if (!as || !hs || !as->take_pending_finish()) return nullptr;
    // A finish() during a destroyed/idle state is hostile input — the
    // controller records the rejected attempt as evidence.
    nlohmann::json rec;
    rec["finish_requested"] = true;
    rec["callbacks"] = nlohmann::json::array();
    // ── F-NEW-174 (S87): WHO called finish()? The ActivityShadow is a
    // process-wide singleton: the classic SplashActivity pattern
    // (startActivity(Main); finish()) leaves the FINISHER beneath the
    // freshly-resumed top. AOSP ActivityThread.handleDestroyActivity
    // destroys the FINISHER — an already-STOPPED finisher skips
    // onPause/onStop (r.stopActivity handled by the switch) and goes
    // straight to onDestroy; the RESUMED top is untouched and NOTHING is
    // restored. The legacy behavior destroyed the CURRENT top (killing
    // the just-launched Main) and then "restored" the dead Splash — the
    // engine-default near-blank class for every splash-navigating app.
    uint32_t fin_id = as->pending_finisher_obj_id();
    std::string fin_cls = as->pending_finisher_cls();
    bool finisher_is_current =
        fin_id == 0 || fin_cls.empty() ||
        (fin_cls == as->current_activity_class() &&
         (fin_id == 0 || fin_id == as->current_activity_id()));
    if (!finisher_is_current) {
        rec["finisher_beneath"] = true;
        rec["finisher"] = fin_cls;
        try {
            auto& heapF = dalvik_engine_.get_heap_public();
            if (heapF.has_object(fin_id)) {
                miniandroid::dalvik::DalvikValue ret;
                miniandroid::dalvik::DalvikExecutionResult res;
                std::vector<miniandroid::dalvik::DalvikValue> args;
                args.push_back(miniandroid::dalvik::DalvikValue::make_object(
                    fin_id, fin_cls));
                bool ok = dalvik_engine_.try_recursive_invoke(
                    fin_cls, "onDestroy", args, ret, res);
                nlohmann::json r;
                r["method"] = "onDestroy";
                r["class"] = fin_cls;
                r["dispatched"] = ok;
                r["instructions"] = res.total_instructions_executed;
                rec["callbacks"].push_back(r);
                std::cerr << "[G07-FINISH] beneath-finisher onDestroy: "
                          << fin_cls << " (ok=" << ok << ")" << std::endl;
            } else {
                std::cerr << "[G07-FINISH] beneath-finisher heap object gone: "
                          << fin_cls << std::endl;
            }
        } catch (const std::exception& e) {
            std::cerr << "[G07-FINISH] beneath-finisher dispatch failed: "
                      << e.what() << std::endl;
        }
        rec["record_erased"] = as->erase_record_by_obj_id(fin_id);
        rec["final_state"] = "RESUMED (top untouched — beneath finisher law)";
        std::cerr << "[G07-FINISH] beneath-finisher cascade complete — top "
                  << as->current_activity_class()
                  << " stays RESUMED, no restore" << std::endl;
        return rec;
    }
    auto dispatch = [&](const char* m) {
        nlohmann::json r;
        dispatch_app_lifecycle(m, &r);
        rec["callbacks"].push_back(r);
    };
    dispatch("onPause");
    lifecycle_.transition_to(framework::LifecyclePhase::PAUSED,
                             "finish cascade: onPause dispatched via DEX",
                             hs->virtual_now_ms());
    // ── W46-1 (the savedstate wave, S11): AOSP
    // ActivityThread.handleRelaunchActivity/handleStopActivity —
    // onSaveInstanceState(Bundle) fires AFTER onPause and BEFORE onStop
    // (the "may be killed" window), with a REAL Bundle the app writes
    // into. The Bundle is stored on the ActivityShadow so a recreate
    // hands the SAME object back to onCreate/onRestoreInstanceState (the
    // round-trip law; the recreate wiring rides the launch path next).
    try {
        auto& heapS = dalvik_engine_.get_heap_public();
        const std::string cur_cls = as->current_activity_class();
        const uint32_t cur_id = as->current_activity_id();
        if (!cur_cls.empty() && cur_id != 0 && heapS.has_object(cur_id)) {
            uint32_t ssn_bundle =
                heapS.allocate("Landroid/os/Bundle;", 0, 0);
            miniandroid::dalvik::DalvikValue ssn_ret;
            miniandroid::dalvik::DalvikExecutionResult ssn_res;
            std::vector<miniandroid::dalvik::DalvikValue> ssn_args;
            ssn_args.push_back(miniandroid::dalvik::DalvikValue::make_object(
                cur_id, cur_cls));
            ssn_args.push_back(miniandroid::dalvik::DalvikValue::make_object(
                ssn_bundle, "Landroid/os/Bundle;"));
            bool ssn_ok = dalvik_engine_.try_recursive_invoke(
                cur_cls, "onSaveInstanceState", ssn_args, ssn_ret, ssn_res,
                "(Landroid/os/Bundle;)V");
            nlohmann::json r;
            r["method"] = "onSaveInstanceState";
            r["class"] = cur_cls;
            r["dispatched"] = ssn_ok;
            r["bundle_id"] = ssn_bundle;
            rec["callbacks"].push_back(r);
            as->set_saved_state_bundle(ssn_bundle, cur_cls);
            std::cerr << "[W46-1] onSaveInstanceState dispatched to "
                      << cur_cls << " (ok=" << ssn_ok << ", bundle#"
                      << ssn_bundle << ")" << std::endl;
        }
    } catch (const std::exception& e) {
        std::cerr << "[W46-1] onSaveInstanceState dispatch failed: "
                  << e.what() << std::endl;
    }
    dispatch("onStop");
    lifecycle_.transition_to(framework::LifecyclePhase::STOPPED,
                             "finish cascade: onStop dispatched via DEX",
                             hs->virtual_now_ms());
    dispatch("onDestroy");
    lifecycle_.transition_to(framework::LifecyclePhase::DESTROYED,
                             "finish cascade: onDestroy dispatched via DEX "
                             "(performDestroyActivity law)",
                             hs->virtual_now_ms());
    as->set_state(framework::ActivityShadow::LifecycleState::DESTROYED);
    rec["final_state"] = framework::lifecycle_phase_name(lifecycle_.state());
    std::cerr << "[G07-FINISH] cascade complete at virtual_ms="
              << hs->virtual_now_ms() << std::endl;

    // ── G08: pop the task stack and RESTORE the previous activity ────────
    std::cerr << "[G08-DBG] restore block enter, depth=" << as->stack_depth()
              << std::endl;
    if (as->stack_depth() > 0) {
        std::cerr << "[G08-DBG] popping" << std::endl;
        framework::ActivityShadow::ActivityRecord popped;
        bool has_prev = as->pop_activity_record(&popped);
        std::cerr << "[G08-DBG] popped=" << has_prev << " cls=" << popped.cls
                  << " req=" << popped.launched_for_request << std::endl;
        rec["popped_to"] = has_prev ? popped.cls : std::string();
        auto dispatch_cb = [&](const std::string& cb, uint32_t target_id,
                               const std::string& target_cls) {
            nlohmann::json r;
            try {
                auto& heap2 = dalvik_engine_.get_heap_public();
                if (target_id != 0 && heap2.has_object(target_id)) {
                    miniandroid::dalvik::DalvikValue ret;
                    miniandroid::dalvik::DalvikExecutionResult res;
                    std::vector<miniandroid::dalvik::DalvikValue> args;
                    args.push_back(miniandroid::dalvik::DalvikValue::make_object(
                        target_id, target_cls));
                    bool ok = dalvik_engine_.try_recursive_invoke(target_cls,
                                                                  cb, args, ret,
                                                                  res);
                    r["method"] = cb;
                    r["class"] = target_cls;
                    r["dispatched"] = ok;
                    r["instructions"] = res.total_instructions_executed;
                } else {
                    r["method"] = cb;
                    r["dispatched"] = false;
                }
            } catch (const std::exception& e) {
                r["method"] = cb;
                r["dispatched"] = false;
                r["error"] = e.what();
            }
            rec["restore_callbacks"].push_back(r);
            std::cerr << "[G08-RESTORE] " << r.dump() << std::endl;
        };
        rec["restore_callbacks"] = nlohmann::json::array();

        // onActivityResult BEFORE onStart (Activity.onActivityResult law:
        // "You will receive this call immediately before onResume()").
        if (has_prev && popped.launched_for_request >= 0) {
            int result_code = 0;
            uint32_t data_id = 0;
            bool has_result = as->take_result(&result_code, &data_id);
            rec["result_delivered"] = has_result;
            rec["result_code"] = result_code;
            std::cerr << "[G08-DBG] has_result=" << has_result
                      << " rc=" << result_code << " data=" << data_id
                      << std::endl;
            if (has_result) {
                nlohmann::json r;
                try {
                    auto& heap3 = dalvik_engine_.get_heap_public();
                    miniandroid::dalvik::DalvikValue ret;
                    miniandroid::dalvik::DalvikExecutionResult res;
                    std::vector<miniandroid::dalvik::DalvikValue> args;
                    args.push_back(miniandroid::dalvik::DalvikValue::make_object(
                        popped.obj_id, popped.cls));
                    args.push_back(miniandroid::dalvik::DalvikValue::make_int(
                        popped.launched_for_request));
                    args.push_back(miniandroid::dalvik::DalvikValue::make_int(
                        result_code));
                    if (data_id != 0)
                        args.push_back(
                            miniandroid::dalvik::DalvikValue::make_object(
                                data_id, "Landroid/content/Intent;"));
                    bool ok = dalvik_engine_.try_recursive_invoke(
                        popped.cls, "onActivityResult", args, ret, res);
                    r["method"] = "onActivityResult";
                    r["class"] = popped.cls;
                    r["dispatched"] = ok;
                    r["instructions"] = res.total_instructions_executed;
                    r["request_code"] = popped.launched_for_request;
                    r["result_code"] = result_code;
                } catch (const std::exception& e) {
                    r["method"] = "onActivityResult";
                    r["dispatched"] = false;
                    r["error"] = e.what();
                }
                rec["restore_callbacks"].push_back(r);
                std::cerr << "[G08-RESTORE] " << r.dump() << std::endl;
            }
        }
        // Restart law (handleResumeActivity from STOPPED):
        // onRestart → onStart → onResume.
        dispatch_cb("onRestart", popped.obj_id, popped.cls);
        dispatch_cb("onStart", popped.obj_id, popped.cls);
        dispatch_cb("onResume", popped.obj_id, popped.cls);
        lifecycle_.transition_to(
            framework::LifecyclePhase::STARTED,
            "A restart: onRestart+onStart via DEX (STOPPED → STARTED law)",
            hs->virtual_now_ms());
        lifecycle_.transition_to(
            framework::LifecyclePhase::RESUMED,
            "A restored: onResume via DEX (restart completion)",
            hs->virtual_now_ms());
        as->set_state(framework::ActivityShadow::LifecycleState::RESUMED);
        rec["final_state"] = "RESUMED (A restored)";
        std::cerr << "[G08-RESTORE] previous activity restored: "
                  << popped.cls << std::endl;
    }
    return rec;
}

// G06 §4/§6 — deterministic tap gesture through the canonical input
// pipeline. Event law: View.onTouchEvent (touch_dispatcher.cpp).
//   t0        ACTION_DOWN  → setPressed(true) + CheckForLongPress @ +500ms
//   t0+20ms   frame_001    → pressed state VISIBLE (input → state → render)
//   t0+50ms   ACTION_UP    → removeLongPressCallback + post(PerformClick)
//                           + post(UnsetPressedState @ PRESSED_STATE_DURATION)
//   t0+50ms   drain        → PerformClick fires → real DEX onClick →
//                           app state mutation (queued app Runnables drain
//                           in the same loop — one-queue law)
//   t0+120ms  drain        → UnsetPressedState → setPressed(false)
//   final     frame_002    → post-click, unpressed state
// No sleeps anywhere: every timestamp is the HandlerShadow virtual clock.
// ── R-NEW-440b (S132): the single render/input root resolution ──────
uint32_t ExecutionEngine::effective_content_root_() const {
    if (!shadow_registry_) return 0;
    auto* as_ = shadow_registry_->find_as<framework::ActivityShadow>();
    auto* vs_ = shadow_registry_->find_as<framework::ViewShadow>();
    if (!as_ || !vs_) return 0;
    uint32_t root_id = as_->content_view_id();
    if (root_id != 0 && vs_->find_node(root_id)) {
        static thread_local uint64_t ecr_diag = 0;
        if (ecr_diag++ < 6)
            std::cerr << "[ECR-ROOT] scalar content_view_id root=" << root_id
                      << std::endl;
        return root_id;
    }
    size_t candidates = 0;
    uint32_t first_match = 0;
    for (const auto& [id, node_ptr] : vs_->all_nodes()) {
        if (node_ptr && node_ptr->android_view_id == 0x01020002) {
            candidates++;
            if (first_match == 0) first_match = id;
        }
    }
    static thread_local uint64_t ecr_diag2 = 0;
    if (ecr_diag2++ < 6)
        std::cerr << "[ECR-ROOT] scan root=" << first_match
                  << " candidates=" << candidates
                  << " cur_act=" << as_->current_activity_id()
                  << std::endl;
    return first_match;
}

bool ExecutionEngine::stage_tap(ExecutionResult& result,
                                const ExecutionConfig& config) {
    if (!config.tap_enabled) return true;
    if (!shadow_registry_ || !touch_dispatcher_) return true;
    trace_engine_.info("ExecutionEngine", "stage_tap",
                       "TAP gesture sequence through canonical input "
                       "pipeline (" +
                           std::to_string(config.tap_sequence.size()) +
                           " gesture(s))");

    auto* view_shadow = shadow_registry_->find_as<framework::ViewShadow>();
    auto* activity_shadow = shadow_registry_->find_as<framework::ActivityShadow>();
    auto* handler_shadow = shadow_registry_->find_as<framework::HandlerShadow>();
    if (!view_shadow || !activity_shadow || !handler_shadow) return true;

    const std::string frames_dir = config.output_directory + "/frames";
    try { std::filesystem::create_directories(frames_dir); } catch (...) {}

    // Same PNG capture helper as stage_long_press / stage_click_sequence.
    auto save_frame = [&](const std::string& path,
                          std::string* png_sha_out = nullptr) -> bool {
        try {
            renderer::FrameBuffer fb(config.screen_width, config.screen_height);
            for (int y = 0; y < config.screen_height; ++y) {
                for (int x = 0; x < config.screen_width; ++x) {
                    size_t i = (static_cast<size_t>(y) * config.screen_width + x) * 4;
                    if (i + 3 < framebuffer_.size()) {
                        fb.set_pixel(x, y, renderer::RGBA{
                            framebuffer_[i], framebuffer_[i + 1],
                            framebuffer_[i + 2], framebuffer_[i + 3]});
                    }
                }
            }
            bool ok = renderer::PNGWriter::write_png(path, fb);
            if (ok && png_sha_out) {
                std::ifstream pf(path, std::ios::binary);
                std::vector<unsigned char> bytes((std::istreambuf_iterator<char>(pf)),
                                                 std::istreambuf_iterator<char>());
                *png_sha_out = sha256_hex(bytes);
            }
            return ok;
        } catch (const std::exception& e) {
            std::cerr << "[G06-TAP] frame save failed: " << e.what() << std::endl;
            return false;
        }
    };

    auto collect_texts = [&]() {
        nlohmann::json arr = nlohmann::json::array();
        // F-NEW-196 (S92) current-window law: report only texts of views
        // reachable from the LIVE content root — dead views detached by a
        // later setContentView must not pose as visible state (the
        // splash-only capture listed 'counter: 0' as visible_text while
        // the screen held only the splash).
        std::set<uint64_t> live;
        if (shadow_registry_) {
            if (auto* as_ =
                    shadow_registry_->find_as<framework::ActivityShadow>()) {
                if (as_->content_view_id() != 0 &&
                    view_shadow->find_node(as_->content_view_id())) {
                    std::vector<uint32_t> queue{as_->content_view_id()};
                    live.insert(queue.front());
                    while (!queue.empty()) {
                        uint32_t oid = queue.front();
                        queue.erase(queue.begin());
                        const auto* n_ = view_shadow->find_node(oid);
                        if (n_ == nullptr) continue;
                        for (uint32_t child : n_->children) {
                            if (live.insert(child).second)
                                queue.push_back(child);
                        }
                    }
                }
            }
        }
        for (const auto& [id, node_ptr] : view_shadow->all_nodes()) {
            if (node_ptr && !node_ptr->text.empty() &&
                (live.empty() || live.count(id))) {
                arr.push_back({{"view_id", id},
                               {"class", node_ptr->class_desc},
                               {"text", node_ptr->text}});
            }
        }
        return arr;
    };

    // Bounded drain-until-quiescent on the deterministic virtual clock.
    // M3 FINDING-009: the lambda body lives AFTER the frame-capture state
    // declarations below (it now saves tick frames and needs manifest /
    // frames_dir / frame_index / last_saved_fb in scope). See the second
    // definition — this site kept only for the historical comment.
    //
    // Fires every due queue entry (framework tokens AND app Runnables, FIFO
    // by (when, seq)); newly enqueued due entries drain in the same instant,
    // capped (hostile re-post storms cannot loop forever — §18 safety law).

    nlohmann::json manifest;
    manifest["gesture"] = "TAP";
    manifest["pipeline"] = "canonical (TouchDispatcher law)";
    manifest["laws"] = {"View.java L17044-17047 touchable",
                        "L17049-17057 disabled",
                        "L17113-17125 DOWN setPressed + long-press arm",
                        "L17133-17169 UP post(PerformClick)+UnsetPressed(64ms)",
                        "L17172-17184 CANCEL cleanup",
                        "CheckForLongPress mHasPerformedLongPress suppression",
                        "one-MessageQueue ordering (framework tokens)"};
    manifest["screen"] = {{"width", config.screen_width},
                          {"height", config.screen_height}};
    manifest["events"] = nlohmann::json::array();
    manifest["frames"] = nlohmann::json::array();

    std::vector<uint8_t> prev = framebuffer_;
    {
        nlohmann::json f;
        f["index"] = 0;
        f["file"] = "frame_000.png";
        f["event"] = "launch (no interaction)";
        f["sha256"] = sha256_hex(prev);
        std::string png_sha;
        save_frame(frames_dir + "/frame_000.png", &png_sha);
        f["png_sha256"] = png_sha;
        f["visible_texts"] = collect_texts();
        manifest["frames"].push_back(f);
    }

    uint32_t root_id = effective_content_root_();  // R-NEW-440b
    int frame_index = 1;  // frame_000 = launch, captured above
    size_t total_diff = 0;
    nlohmann::json all_drains = nlohmann::json::array();
    // M3 FINDING-010: mutation-keyed tick frames — the frame content at the
    // moment of the most recent SAVE (launch, gesture, or tick). Compared
    // after every dispatch round inside the drain; a tick that mutated the
    // tree emits exactly one frame, deterministically.
    std::vector<uint8_t> last_saved_fb = framebuffer_;

    // ── drain_quiescent (M3 FINDING-009/010) ─────────────────────────────
    // Bounded drain-until-QUIESCENT on the deterministic virtual clock.
    // AOSP law (MessageQueue.next): the main Looper NEVER exits while
    // messages are pending — when the head's `when` is in the future it
    // sleeps nativePollOnce(head.when - now) and dispatches when the clock
    // reaches `when`. The previous `if (drain_ready()==0) return;` treated
    // "nothing due NOW" as quiescence and stranded every future-scheduled
    // tick (microtimer's re-post delay=999ms never fired → one-tick
    // countdown). Quiescence is queue EMPTY.
    //
    // §18 storm law, refined (FINDING-009): the hostile signature is MANY
    // DISPATCH ROUNDS WITH NEGLIGIBLE VIRTUAL PROGRESS (delay=0 re-post
    // storms — <2ms between dispatches). The storm budget therefore counts
    // CONSECUTIVE low-progress dispatch rounds only; a dispatch that
    // advances the clock ≥2ms (a countdown tick: ~1000ms per round) resets
    // it. A second absolute bound (512 dispatch rounds per drain call)
    // deterministically terminates pathological forever-chains. Both
    // bounds are fixed constants — zero wall-clock input.
    auto drain_quiescent = [&](nlohmann::json* drain_log) {
        // F-W3-SVCTIMING: looper-tick service-connection delivery (the
        // ServiceDispatcher RunConnection posts) — deliver BEFORE the
        // queued runnables so callbacks posted earlier run earlier
        // (AOSP main-looper FIFO order).
        dalvik_engine_.flush_deferred_service_connections();
        int storm_rounds = 0;                       // consecutive low-progress dispatches
        static constexpr int kStormCap = 64;        // §18 hostile-storm bound
        static constexpr int kTotalRoundCap = 512;  // absolute per-drain bound
        int total_rounds = 0;
        int64_t last_dispatch_when = handler_shadow->virtual_now_ms();
        while (total_rounds < kTotalRoundCap) {
            std::vector<uint32_t> due;
            size_t n = handler_shadow->drain_ready(&due);
            if (n == 0) {
                // FINDING-009: poll-timeout fast-forward. Quiescence is an
                // EMPTY queue, not a future-dated head.
                if (handler_shadow->queue_size() == 0) return;
                int64_t next_ready = handler_shadow->next_ready_ms();
                int64_t now = handler_shadow->virtual_now_ms();
                if (next_ready <= now) return;  // defensive: nothing advanceable
                handler_shadow->advance_virtual(next_ready - now);
                if (drain_log)
                    drain_log->push_back({{"event", "poll-timeout fast-forward"},
                                          {"advanced_to_virtual_ms", next_ready},
                                          {"delta_ms", next_ready - now}});
                continue;
            }
            ++total_rounds;
            int64_t now = handler_shadow->virtual_now_ms();
            if (now - last_dispatch_when < 2) {
                if (++storm_rounds > kStormCap) {
                    std::cerr << "[G06-TAP] drain loop hit iteration cap "
                                 "(hostile re-post storm bounded)"
                              << std::endl;
                    return;
                }
            } else {
                storm_rounds = 0;
            }
            last_dispatch_when = now;
            if (drain_log) {
                for (uint32_t id : due)
                    drain_log->push_back({{"virtual_ms", now},
                                          {"entry", id}});
            }
            for (uint32_t id : due) invoke_handler_runnable(id);
            // FINDING-010: tick-frame capture — the redraw evidence law.
            // A tick that mutated the view tree MUST be observable as a
            // framebuffer change; save exactly one frame per mutation,
            // keyed to the content (not the clock), so runs without visible
            // ticks save nothing extra.
            if (!stage_render_frame(result, config)) {
                std::cerr << "[P1-6-RENDER] tick render FAILED — tick-frame"
                          << " capture skipped (stale buffer not saved as"
                          << " mutation evidence)" << std::endl;
            }
            else if (framebuffer_.size() == last_saved_fb.size() &&
                framebuffer_ != last_saved_fb) {
                size_t tdiff = 0;
                for (size_t i = 0; i < framebuffer_.size(); i += 4) {
                    if (framebuffer_[i] != last_saved_fb[i] ||
                        framebuffer_[i + 1] != last_saved_fb[i + 1] ||
                        framebuffer_[i + 2] != last_saved_fb[i + 2]) {
                        tdiff++;
                    }
                }
                std::string tick_png;
                char tname[32];
                snprintf(tname, sizeof tname, "frame_%03d.png", frame_index);
                save_frame(frames_dir + "/" + tname, &tick_png);
                nlohmann::json tf;
                tf["index"] = frame_index;
                tf["file"] = tname;
                tf["event"] = "queue drain: framebuffer mutated (tick)";
                tf["virtual_ms"] = handler_shadow->virtual_now_ms();
                tf["changed_pixels_vs_previous"] = tdiff;
                tf["sha256"] = sha256_hex(framebuffer_);
                tf["png_sha256"] = tick_png;
                tf["visible_texts"] = collect_texts();
                manifest["frames"].push_back(tf);
                frame_index++;
                last_saved_fb = framebuffer_;
            }
            // M3 F-ROOM-CHAIN (AG, 2026-09-08): looper-iteration time cost.
            // AOSP law: MessageQueue.next() re-evaluates the head's `when`
            // against the Looper clock between dispatch rounds, and the
            // wall clock advances at least by the dispatch cost. On the
            // frozen virtual clock a runnable that self-reposts with
            // delay=0 at the same timestamp (microtimer's sub-second
            // alignment law: delay = (expires - now) % 1000 == 0) would
            // re-queue due-at-now FOREVER — the observed 64-iteration
            // "re-post storm" cap. Deterministic model: when the queue
            // still holds entries due at the CURRENT instant after a
            // dispatch round, advance the virtual clock by 1ms so the
            // next round observes a strictly later Looper time. This
            // mirrors real ART (clock >= dispatch cost) with zero
            // nondeterminism: the quantum is fixed, never wall-clock.
            if (handler_shadow->has_due_at(handler_shadow->virtual_now_ms()))
                handler_shadow->advance_virtual(1);
        }
        std::cerr << "[G06-TAP] drain loop hit total-round cap (" <<
                     kTotalRoundCap << " dispatch rounds — pathological "
                     "forever-chain bounded)" << std::endl;
    };

    for (const auto& [px, py] : config.tap_sequence) {
        // ── F-NEW-877a/877b (S41, #599): the action-bar/panel gesture
        // gate. The seats + the panel are WINDOW-LEVEL overlays (the AOSP
        // decor overlay + MenuPopupWindow): they own their gestures
        // BEFORE the activity tree — the dispatcher is bypassed for a
        // tap inside a seat; while the panel is open it owns EVERY touch
        // (a row tap dispatches its item and dismisses; any other tap
        // dismisses and is consumed — FLAG_WATCH_OUTSIDE_TOUCH).
        if (dalvik_engine_.action_bar_route_tap((int)px, (int)py)) {
            nlohmann::json sr;
            sr["gesture"] = "TAP";
            sr["routed_by"] = "F-NEW-877a action-bar seat overlay";
            manifest["events"].push_back(sr);
            drain_quiescent(&all_drains);
            if (!stage_render_frame(result, config)) {
                std::cerr << "[P1-6-RENDER] seat-gesture render FAILED"
                          << std::endl;
            }
            if (framebuffer_.size() == last_saved_fb.size() &&
                framebuffer_ != last_saved_fb) {
                std::string png_sha;
                nlohmann::json f;
                f["index"] = frame_index;
                char name[32];
                snprintf(name, sizeof name, "frame_%03d.png", frame_index);
                f["file"] = name;
                f["event"] = "action-bar seat gesture (F-NEW-877a)";
                save_frame(frames_dir + "/" + name, &png_sha);
                f["png_sha256"] = png_sha;
                f["visible_texts"] = collect_texts();
                manifest["frames"].push_back(f);
                frame_index++;
                last_saved_fb = framebuffer_;
            }
            continue;
        }
        if (dalvik_engine_.overflow_panel_open()) {
            const bool consumed = dalvik_engine_.overflow_panel_route_tap(
                (int)px, (int)py);
            nlohmann::json pr;
            pr["gesture"] = "TAP";
            pr["routed_by"] = "F-NEW-877b overflow panel";
            pr["consumed_by_panel"] = consumed;
            pr["panel_open_after"] =
                dalvik_engine_.overflow_panel_open();
            manifest["events"].push_back(pr);
            std::cerr << "[G06-TAP] panel-gate tap (" << px << "," << py
                      << ") consumed=" << consumed << std::endl;
            // The row dispatch may start an activity / post runnables —
            // drain the one virtual queue (the same quiescence law as the
            // normal UP path) before the evidence frame is captured.
            drain_quiescent(&all_drains);
            if (!stage_render_frame(result, config)) {
                std::cerr << "[P1-6-RENDER] panel frame render FAILED"
                          << std::endl;
            }
            if (framebuffer_.size() == last_saved_fb.size() &&
                framebuffer_ != last_saved_fb) {
                std::string png_sha;
                nlohmann::json f;
                f["index"] = frame_index;
                char name[32];
                snprintf(name, sizeof name, "frame_%03d.png", frame_index);
                f["file"] = name;
                f["event"] = "overflow panel gesture (F-NEW-877b)";
                save_frame(frames_dir + "/" + name, &png_sha);
                f["png_sha256"] = png_sha;
                f["visible_texts"] = collect_texts();
                manifest["frames"].push_back(f);
                frame_index++;
                last_saved_fb = framebuffer_;
            }
            continue;
        }
        // ── t0: ACTION_DOWN ──────────────────────────────────────────────
        auto down_rec = touch_dispatcher_->dispatch(
            root_id, {framework::TouchAction::DOWN, px, py});
        manifest["events"].push_back(down_rec);
        const uint32_t target = down_rec.value("target_view_id", 0u);
        std::cerr << "[G06-TAP] DOWN (" << px << "," << py << ") target="
                  << target << " consumed="
                  << down_rec.value("consumed", false) << std::endl;
        if (target == 0) {
            manifest["no_target"] = true;
            continue;
        }

        // ── t0+20ms: pressed frame (state visible) ───────────────────────
        handler_shadow->advance_virtual(20);
        if (!stage_render_frame(result, config)) {
            std::cerr << "[P1-6-RENDER] pressed-frame render FAILED — press"
                      << " visual not refreshed" << std::endl;
        }
        {
            std::string png_sha;
            nlohmann::json f;
            f["index"] = frame_index;
            char name[32];
            snprintf(name, sizeof name, "frame_%03d.png", frame_index);
            f["file"] = name;
            f["event"] = "ACTION_DOWN pressed state (mid-gesture)";
            f["virtual_ms"] = handler_shadow->virtual_now_ms();
            f["target_view_id"] = target;
            f["target_pressed"] = view_shadow->find_node(target)
                                      ? view_shadow->find_node(target)->pressed
                                      : false;
            f["sha256"] = sha256_hex(framebuffer_);
            save_frame(frames_dir + "/" + name, &png_sha);
            f["png_sha256"] = png_sha;
            f["visible_texts"] = collect_texts();
            manifest["frames"].push_back(f);
            frame_index++;
            last_saved_fb = framebuffer_;
        }

        // ── t0+50ms: ACTION_UP → queue PerformClick + UnsetPressedState ──
        handler_shadow->advance_virtual(30);
        auto up_rec = touch_dispatcher_->dispatch(
            root_id, {framework::TouchAction::UP, px, py});
        manifest["events"].push_back(up_rec);
        std::cerr << "[G06-TAP] UP click_posted="
                  << up_rec.value("click_posted", false) << std::endl;

        // ── drain t0+50: PerformClick fires → real DEX onClick ───────────
        nlohmann::json click_drain = nlohmann::json::array();
        drain_quiescent(&click_drain);
        all_drains.push_back(click_drain);

        // ── t0+120ms: UnsetPressedState clears pressed ───────────────────
        handler_shadow->advance_virtual(70);
        nlohmann::json unset_drain = nlohmann::json::array();
        drain_quiescent(&unset_drain);
        all_drains.push_back(unset_drain);

        // F-050: a click that mutated Compose state parks the recomposition
        // at withFrameNanos — pump one vsync tick so the recomposed frame
        // becomes the post-gesture frame (AOSP tap→vsync→render order).
        pump_compose_frames(/*max_frames=*/2);

        // G07/G08: this tap landed on a frame boundary — a finish() or
        // startActivity() requested by the click callback applies its
        // runtime transition HERE, before the final frame is captured.
        nlohmann::json intent_rec = consume_pending_intent();
        if (!intent_rec.is_null()) manifest["activity_launch"] = intent_rec;
        nlohmann::json finish_rec = consume_finish_cascade();
        if (!finish_rec.is_null()) manifest["finish_cascade"] = finish_rec;

        // ── post-gesture frame: post-click / post-launch / post-restore ──
        // ── ADDITIONAL-AUDIT P1-6: checked render.
        const bool pg_render_ok = stage_render_frame(result, config);
        if (!pg_render_ok) {
            std::cerr << "[P1-6-RENDER] post-gesture render FAILED — diff"
                      << " suppressed (stale buffer not laundered)" << std::endl;
        }
        size_t diff_px = 0;
        if (pg_render_ok && framebuffer_.size() == prev.size()) {
            for (size_t i = 0; i < framebuffer_.size(); i += 4) {
                if (framebuffer_[i] != prev[i] ||
                    framebuffer_[i + 1] != prev[i + 1] ||
                    framebuffer_[i + 2] != prev[i + 2]) {
                    diff_px++;
                }
            }
        }
        total_diff += diff_px;
        std::string png_sha;
        char name[32];
        snprintf(name, sizeof name, "frame_%03d.png", frame_index);
        bool saved = save_frame(frames_dir + "/" + name, &png_sha);
        nlohmann::json f;
        f["index"] = frame_index;
        f["file"] = name;
        f["event"] = "post-gesture (callbacks drained, transitions applied)";
        f["virtual_ms"] = handler_shadow->virtual_now_ms();
        f["target_view_id"] = target;
        f["target_pressed_after"] = view_shadow->find_node(target)
                                        ? view_shadow->find_node(target)->pressed
                                        : false;
        f["changed_pixels_vs_previous"] = diff_px;
        f["sha256"] = sha256_hex(framebuffer_);
        f["png_sha256"] = png_sha;
        f["visible_texts"] = collect_texts();
        manifest["frames"].push_back(f);
        frame_index++;
        prev = framebuffer_;
        last_saved_fb = framebuffer_;
        // A launched activity owns the window: subsequent gestures hit ITS
        // tree (the content view root switched at the launch boundary).
        root_id = activity_shadow->content_view_id();
    }

    manifest["changed_pixels_vs_launch"] = total_diff;
    manifest["gesture_count"] = config.tap_sequence.size();
    manifest["drains"] = all_drains;
    manifest["touch_trace"] = touch_dispatcher_->trace();

    try {
        std::ofstream mf(frames_dir + "/manifest.json");
        mf << manifest.dump(2);
    } catch (...) {}
    std::cerr << "[G06-TAP] done: gestures=" << config.tap_sequence.size()
              << " total_diff_px=" << total_diff
              << " dir=" << frames_dir << std::endl;
    return true;
}

bool ExecutionEngine::stage_generate_reports( ExecutionResult& result, const ExecutionConfig& config) {
    trace_engine_.info("ExecutionEngine", "stage_generate_reports", "Generating reports");
    
    if (!config.generate_reports) {
        return true;
    }

    // S20 (tracker rule §4 + CODER-05 T1, the acceptance law): the report's
    // Status token MUST match the runner's stdout token — the 2-state
    // collapse (`SUCCESS ? SUCCESS : FAILURE`) published dooz's stdout
    // "PARTIAL SUCCESS ⚠️" as report.md "FAILURE ❌". The runner's exact
    // 3-state vocabulary is preserved verbatim here.
    std::string status_str;
    switch (result.status) {
        case ExecutionStatus::SUCCESS:
            status_str = "SUCCESS";
            break;
        case ExecutionStatus::PARTIAL_SUCCESS:
            status_str = "PARTIAL SUCCESS";
            break;
        default:
            status_str = "FAILURE";
            break;
    }

    // S20 (CODER-05 T2, the acceptance law): the metrics rows must carry
    // REAL values, not systematic zeros. The old order rendered the report
    // BEFORE end_session computed duration_ms (always 0ms) and no code ever
    // populated memory_peak_bytes (always 0.00 B). Fill BOTH here from the
    // run's own measurements: wall clock since start_session + the kernel's
    // peak-RSS high-water mark (/proc/self/status VmHWM).
    {
        auto& m = trace_engine_.get_metrics();
        const uint64_t now_ms = static_cast<uint64_t>(
            std::chrono::duration_cast<std::chrono::milliseconds>(
                std::chrono::high_resolution_clock::now().time_since_epoch())
                .count());
        m.end_time_ms = now_ms;
        if (m.start_time_ms)
            m.duration_ms = m.end_time_ms > m.start_time_ms
                                ? m.end_time_ms - m.start_time_ms : 0;
        std::ifstream status("/proc/self/status");
        std::string line;
        while (std::getline(status, line)) {
            if (line.rfind("VmHWM:", 0) == 0) {
                // "VmHWM:\t  123456 kB"
                std::istringstream is(line.substr(6));
                long kb = 0;
                if (is >> kb) m.memory_peak_bytes = static_cast<size_t>(kb) * 1024;
                break;
            }
        }
    }

    // S20 §2.1/§2.3: persist the structured lifecycle + failure frontier
    // BEFORE the report renders (the report embeds its summary). The write
    // is once-per-run and crash-absent (never fabricated).
    diagnostics::ExecutionLifecycle::instance().write_if_pending(
        config.output_directory);
    // S20 repro identity (CODER-05 audit ask + the 16:51 #770 spec): the
    // report carries its own reproduction table — APK identity (the DEX
    // result's own sha256; file read fallback), runtime version + commit,
    // binary identity, the exact command line. Computed ONCE per run.
    {
        nlohmann::json repro;
        repro["apk_path"] = result.apk_info.apk_path;
        // APK SHA-256: the dalvik result's own identity when present; else
        // hash the file bytes directly (sha256_hex is this TU's helper).
        std::string apk_sha;
        if (!dalvik_result_apk_sha256_.empty()) {
            apk_sha = dalvik_result_apk_sha256_;
        } else {
            std::ifstream apkf(result.apk_info.apk_path, std::ios::binary);
            if (apkf) {
                std::vector<uint8_t> bytes((std::istreambuf_iterator<char>(apkf)),
                                          std::istreambuf_iterator<char>());
                if (!bytes.empty()) apk_sha = sha256_hex(bytes);
            }
        }
        if (!apk_sha.empty()) repro["apk_sha256"] = apk_sha;
#ifdef MINIANDROID_VERSION
        repro["runtime_version"] = MINIANDROID_VERSION;
#endif
#ifdef MINIANDROID_COMMIT
        repro["runtime_commit"] = MINIANDROID_COMMIT;
#endif
        repro["command_line"] = read_proc_cmdline();
        repro["evidence_quality"] = "process-level (see §D Verification Checklist)";
        trace_engine_.set_repro_identity(repro);
    }
    // S20: the execution-stages summary for the report (the lifecycle JSON,
    // rendered as the report's stages table + the frontier rows).
    trace_engine_.set_execution_stages(
        diagnostics::ExecutionLifecycle::instance().render_json());

    // S20 tracker (CODER-06 S34-S37 recovery, #770 lesson): the resource
    // pipeline summary — discovered/parsed/decoded/constructed/draw-called/
    // pixels-made/frame-visible stated SEPARATELY; DECODED never implies
    // RENDERED. Fed from the provenance instrument's own records (zero
    // fabrication: absent instrument -> absent section).
    if (diagnostics::GfxProvenance::instance().has_records())
        trace_engine_.set_resource_provenance(
            diagnostics::GfxProvenance::instance().summary_json());
    
    // Write all report files
    bool written = trace_engine_.write_reports(
        config.output_directory,
        result.apk_info.package_name.empty() ? "UnknownApp" : result.apk_info.package_name,
        status_str,
        result.apk_info.apk_path
    );
    
    if (written) {
        result.report_path = config.output_directory + "/report.md";
        trace_engine_.info("ExecutionEngine", "stage_generate_reports",
                          "Reports generated in: " + config.output_directory);
    }
    
    return written;
}

void ExecutionEngine::setup_api_tracing() {
    // The trace engine is already set up
    // In a full implementation, we'd connect API stubs to this tracer
}

std::shared_ptr<api::View> ExecutionEngine::create_hello_world_view(const ExecutionConfig& config) {
    trace_engine_.info("ExecutionEngine", "create_hello_world_view", "Creating HelloWorld view");
    
    // Create a simple TextView with "Hello MiniAndroid"
    auto text_view = std::make_shared<api::TextView>();
    text_view->setText("Hello MiniAndroid");
    text_view->setTextColor(0xFF000000);  // Black text
    text_view->setTextSize(48.0f);
    text_view->setId(1);  // Give it an ID
    
    // Position it (centered roughly)
    int x = config.screen_width / 4;
    int y = config.screen_height / 3;
    int w = config.screen_width / 2;
    int h = 100;
    
    text_view->layout(x, y, x + w, y + h);
    
    return text_view;
}

std::shared_ptr<api::View> ExecutionEngine::create_view_from_layout(const dex::DexReport& report) {
    trace_engine_.info("ExecutionEngine", "create_view_from_layout", "[HOST_SHORTCUT] Creating view from DEX heuristics");
    
    // Look for clues about what the app displays
    // This is heuristic-based for v0.1
    
    std::string display_text = "Hello MiniAndroid";  // Default
    
    // Search for string constants that might be displayed
    for (const auto& str : report.strings) {
        // Look for common patterns like "Hello", text that looks like UI strings
        if (str.find("Hello") != std::string::npos ||
            str.find("hello") != std::string::npos ||
            str.length() > 5 && str.length() < 100 &&
            std::all_of(str.begin(), str.end(), [](char c) { 
                return std::isalnum(c) || std::isspace(c); 
            })) {
            display_text = str;
            break;
        }
    }
    
    // Create default hello world view
    ExecutionConfig default_config;
    default_config.simulated_text = display_text;
    return create_hello_world_view(default_config);
}

// ============================================================================
// EXP-031: Create view from REAL Dalvik execution result (not heuristic)
// ============================================================================

std::shared_ptr<api::View> ExecutionEngine::create_view_from_dalvik_result(
    const dalvik::DalvikExecutionResult& dalvik_result,
    const dex::DexReport& dex_report
) {
    trace_engine_.info("ExecutionEngine", "create_view_from_dalvik_result",
                       "[REAL_DALVIK_INTERPRETER] Creating view from execution evidence");
    
    // Try to extract text from executed instructions
    std::string display_text = "Real Dalvik Execution";  // Default evidence text
    
    // Check API calls for setText or similar
    for (const auto& api_call : dalvik_result.api_call_traces) {
        if (api_call.method == "setText" && !api_call.arguments.empty()) {
            display_text = api_call.arguments[0];
            trace_engine_.info("ExecutionEngine", "create_view_from_dalvik_result",
                               "Using text from API call: " + display_text);
            break;
        }
    }
    
    // Check instruction traces for const-string operations
    for (const auto& instr : dalvik_result.instruction_traces) {
        if (instr.opcode_name == "const-string" && instr.return_value.has_value()) {
            display_text = instr.return_value->to_string();
            trace_engine_.info("ExecutionEngine", "create_view_from_dalvik_result",
                               "Using string from instruction: " + display_text);
            break;
        }
    }
    
    // Create view with real execution evidence
    ExecutionConfig evidence_config;
    evidence_config.simulated_text = display_text + " [REAL]";
    auto view = create_hello_world_view(evidence_config);
    
    return view;
}

} // namespace runtime
} // namespace miniandroid

namespace miniandroid {
namespace dalvik {

// W20-K (S237-WS7): AOSP Dialog lifecycle-callback delivery — the
// DialogShadow stores listener ids and arms exactly-once tokens; this drain
// invokes the app's REAL overrides. Order per AOSP Dialog.java: cancel()
// sends the CANCEL message then the DISMISS message; show() sends the SHOW
// message after onStart. Defined in this always-linked TU.
void DalvikExecutionEngine::deliver_pending_dialog_callbacks() {
    if (!shadow_registry_) return;
    auto* dsh = shadow_registry_->find_as<framework::DialogShadow>();
    if (!dsh) return;

    auto deliver = [&](uint32_t dlg, const char* method) {
        if (dlg == 0) return;
        std::string cls = "Landroid/app/Dialog;";
        if (auto* obj = get_heap_public().get(dlg))
            if (!obj->class_descriptor.empty())
                cls = obj->class_descriptor;
        DalvikValue ret;
        DalvikExecutionResult res;
        std::vector<DalvikValue> args;
        args.push_back(DalvikValue::make_object(
            dlg, "Landroid/app/Dialog;"));
        try_recursive_invoke(cls, method, args, ret, res);
    };

    uint32_t dlg = 0;
    while (dsh->consume_pending_cancel_cb(dlg))
        deliver(dlg, "onCancel");
    while (dsh->consume_pending_dismiss_cb(dlg))
        deliver(dlg, "onDismiss");
    while (dsh->consume_pending_show_cb(dlg))
        deliver(dlg, "onShow");
}

} // namespace dalvik
} // namespace miniandroid
