/*
 * MiniAndroid Runtime v0.1 - Trace Engine Implementation
 * EXP-001: HelloWorld Loader
 */

#include "trace_engine.h"
#include <filesystem>
#include <algorithm>
#include <cstdlib>
#include <unistd.h>
#include <iostream>

namespace miniandroid {
namespace diagnostics {

// Forward declaration for helper function
std::string format_bytes(size_t bytes);

using json = nlohmann::json;
namespace fs = std::filesystem;

TraceEngine::TraceEngine() : session_active_(false) {
}

TraceEngine::~TraceEngine() {
    if (session_active_) {
        end_session();
    }
}

void TraceEngine::start_session(const std::string& session_id) {
    clear();
    
    if (session_id.empty()) {
        session_id_ = generate_session_id();
    } else {
        session_id_ = session_id;
    }
    
    session_active_ = true;
    metrics_.start_time_ms = get_timestamp_ms();
    
    info("TraceEngine", "start_session", "Session started: " + session_id_);
}

void TraceEngine::end_session() {
    if (session_active_) {
        metrics_.end_time_ms = get_timestamp_ms();
        metrics_.duration_ms = metrics_.end_time_ms - metrics_.start_time_ms;
        
        info("TraceEngine", "end_session", "Session ended. Duration: " + 
             std::to_string(metrics_.duration_ms) + "ms");
        
        session_active_ = false;
    }
}

void TraceEngine::trace(const std::string& category, LogLevel level,
                         const std::string& source_class, const std::string& method,
                         const std::string& message,
                         const std::vector<std::string>& args) {
    if (!session_active_) return;
    
    TraceEntry entry;
    entry.timestamp_ms = get_timestamp_ms();
    entry.category = category;
    entry.level = level;
    entry.source_class = source_class;
    entry.source_method = method;
    entry.message = message;
    entry.args = args;
    
    traces_.push_back(entry);
    
    // Update metrics
    if (category == "API") {
        metrics_.api_calls_count++;
    }
    
    switch (level) {
        case LogLevel::WARNING:
            metrics_.warnings_count++;
            break;
        case LogLevel::ERROR:
        case LogLevel::FATAL:
            metrics_.errors_count++;
            break;
        default:
            break;
    }
}

void TraceEngine::debug(const std::string& cls, const std::string& method, const std::string& msg) {
    trace("DEBUG", LogLevel::DEBUG, cls, method, msg);
}

void TraceEngine::info(const std::string& cls, const std::string& method, const std::string& msg) {
    trace("SYSTEM", LogLevel::INFO, cls, method, msg);
}

void TraceEngine::warning(const std::string& cls, const std::string& method, const std::string& msg) {
    trace("SYSTEM", LogLevel::WARNING, cls, method, msg);
}

void TraceEngine::error(const std::string& cls, const std::string& method, const std::string& msg) {
    trace("SYSTEM", LogLevel::ERROR, cls, method, msg);
}

void TraceEngine::fatal(const std::string& cls, const std::string& method, const std::string& msg) {
    trace("SYSTEM", LogLevel::FATAL, cls, method, msg);
}

void TraceEngine::record_error(const std::string& type, const std::string& message,
                                const std::string& context_class,
                                const std::string& context_method,
                                bool is_fatal) {
    ErrorRecord err;
    err.timestamp_ms = get_timestamp_ms();
    err.error_type = type;
    err.error_message = message;
    err.context_class = context_class;
    err.context_method = context_method;
    err.is_fatal = is_fatal;
    
    errors_.push_back(err);
    
    // Also log as trace
    LogLevel level = is_fatal ? LogLevel::FATAL : LogLevel::ERROR;
    trace("ERROR", level, context_class.empty() ? "Unknown" : context_class,
          context_method.empty() ? "Unknown" : context_method,
          "[" + type + "] " + message);

    // S135: every recorded error is ALSO a canonical runtime event — one
    // backbone, zero duplicate wiring. UNIMPLEMENTED* types surface as
    // MISSING_API (S135 §16); everything else as EXCEPTION (§17 VM lane).
    RuntimeEvent e;
    e.event = (type.rfind("UNIMPLEMENTED", 0) == 0) ? ev::MISSING_API
                                                    : ev::EXCEPTION;
    e.component = (e.event == ev::MISSING_API) ? "api" : "vm";
    e.sev = EventSev::FAILURE;
    e.cls = context_class;
    e.method = context_method;
    e.exception = "[" + type + "] " + message;
    e.result = "FAIL";
    e.state = is_fatal ? "fatal" : "nonfatal";
    runtime_event(std::move(e));
}

void TraceEngine::log_screenshot(const std::string& path, int width, int height, size_t size) {
    // F-NEW-869 (S35, #770 finding 1; absorbed by the S20 tracker wave as
    // the CODER-06 S35 dedupe law): stage_capture_output runs twice per
    // run (the initial pass + the F-NEW-198 final re-capture of the SAME
    // file) — the previous unconditional push duplicated the record and
    // the markdown report rendered TWO identical "Output Frame" sections
    // per screenshot. AOSP screencap semantics: one file, one latest
    // capture — UPDATE the record in place (the final pass owns the
    // freshest width/height/size).
    for (auto& ss : screenshots_) {
        if (ss.file_path == path) {
            ss.width = width;
            ss.height = height;
            ss.file_size_bytes = size;
            ss.timestamp_ms = get_timestamp_ms();
            info("TraceEngine", "log_screenshot",
                 "Screenshot re-captured (record updated in place): " + path);
            return;
        }
    }
    ScreenshotRecord ss;
    ss.file_path = path;
    ss.width = width;
    ss.height = height;
    ss.file_size_bytes = size;
    ss.timestamp_ms = get_timestamp_ms();
    
    screenshots_.push_back(ss);
    
    info("TraceEngine", "log_screenshot", 
         "Screenshot captured: " + path + " (" + std::to_string(width) + "x" + 
         std::to_string(height) + ", " + std::to_string(size) + " bytes)");

    // S135: authoritative-frame capture is a canonical FRAME_CAPTURE event.
    RuntimeEvent e = make_event(ev::FRAME_CAPTURE, EventSev::CONFIRMED,
                                "capture",
                                std::to_string(width) + "x" + std::to_string(height),
                                "OK");
    e.extra = {{"path", path}, {"bytes", size}};
    runtime_event(std::move(e));
}

json TraceEngine::generate_api_trace_json() const {
    json root;
    
    root["session_id"] = session_id_;
    root["generated_at"] = format_timestamp(get_timestamp_ms());
    root["total_calls"] = traces_.size();
    
    json calls = json::array();
    for (const auto& trace : traces_) {
        calls.push_back(trace.to_json());
    }
    root["calls"] = calls;
    
    return root;
}

std::string TraceEngine::generate_crash_log() const {
    std::ostringstream oss;
    
    oss << "MiniAndroid Crash/Error Log\n";
    oss << "============================\n\n";
    oss << "Session: " << session_id_ << "\n";
    oss << "Generated: " << format_timestamp(get_timestamp_ms()) << "\n";
    oss << "Total Errors: " << errors_.size() << "\n\n";
    
    if (errors_.empty()) {
        oss << "[No errors recorded]\n";
    } else {
        for (size_t i = 0; i < errors_.size(); i++) {
            const auto& err = errors_[i];
            
            oss << "--- Error #" << (i + 1) << " ---\n";
            oss << "Type: " << err.error_type << "\n";
            oss << "Message: " << err.error_message << "\n";
            oss << "Context: " << err.context_class << "." << err.context_method << "\n";
            oss << "Fatal: " << (err.is_fatal ? "YES" : "NO") << "\n";
            oss << "Timestamp: " << format_timestamp(err.timestamp_ms) << "\n\n";
        }
    }
    
    return oss.str();
}

std::string TraceEngine::generate_markdown_report(const std::string& app_name,
                                                   const std::string& status,
                                                   const std::string& apk_path) const {
    std::ostringstream oss;

    oss << "# MiniAndroid Execution Report\n\n";

    // Header section
    oss << "## Application\n\n";
    oss << "- **APK:** `" << apk_path << "`\n";
    oss << "- **Package:** `" << app_name << "`\n";
    // S20 (CODER-05 T1) + F-NEW-869 (S35, #770 finding 2): the report Status
    // token MUST equal the runner's stdout token — SUCCESS / PARTIAL SUCCESS /
    // FAILURE, never collapsed (the lane's two-state variant would have
    // collapsed PARTIAL SUCCESS into FAILURE — rejected in review). A
    // process-level verdict; the §D checklist below separates app-level
    // claims from it, and the line points the reader there.
    oss << "- **Status:** " << status << " (process-level) — see the §D Verification Checklist below\n";
    oss << "\n";

    // ── S20 Reproducibility table (tracker rule §4) ─────────────────────
    // Two coders must be able to prove they ran the same APK on the same
    // runtime: identity + command, stated by the runtime itself.
    if (!repro_.is_null() && !repro_.empty()) {
        oss << "## Reproducibility\n\n";
        oss << "| Identity | Value |\n";
        oss << "|----------|-------|\n";
        if (repro_.contains("apk_sha256"))
            oss << "| APK SHA-256 | `" << repro_["apk_sha256"].get<std::string>() << "` |\n";
        if (repro_.contains("runtime_version"))
            oss << "| Runtime version | " << repro_["runtime_version"].get<std::string>() << " |\n";
        if (repro_.contains("runtime_commit"))
            oss << "| Runtime commit | `" << repro_["runtime_commit"].get<std::string>() << "` |\n";
        if (repro_.contains("command_line"))
            oss << "| Command line | `" << repro_["command_line"].get<std::string>() << "` |\n";
        if (repro_.contains("evidence_quality"))
            oss << "| Evidence quality | " << repro_["evidence_quality"].get<std::string>() << " |\n";
        oss << "\n";
    }

    // ── S20 Execution stages + failure frontier (§2.1/§2.3) ──────────────
    // The structured 18-stage lifecycle with explicit states; NOT_REACHED
    // rows name their blocker. The frontier carries the last confirmed
    // success / first confirmed failure / next diagnostic action.
    if (!stages_json_str_.empty()) {
        try {
            json stages = json::parse(stages_json_str_);
            if (stages.contains("stages") && stages["stages"].is_array()) {
                oss << "## Execution Stages\n\n";
                oss << "| # | Stage | State | Detail |\n";
                oss << "|---|-------|-------|--------|\n";
                int n = 0;
                for (const auto& s : stages["stages"]) {
                    oss << "| " << ++n << " | `" << s.value("stage", std::string())
                        << "` | " << s.value("state", std::string())
                        << " | " << s.value("detail", std::string()) << " |\n";
                }
                oss << "\n";
            }
            if (stages.contains("failure_frontier") &&
                stages["failure_frontier"].contains("first_confirmed_failure")) {
                const auto& ff = stages["failure_frontier"];
                oss << "### Failure Frontier\n\n";
                if (ff.contains("last_confirmed_success") &&
                    ff["last_confirmed_success"].is_object())
                    oss << "- **Last confirmed success:** `"
                        << ff["last_confirmed_success"].value("stage", std::string())
                        << "`\n";
                else if (ff.contains("last_confirmed_success"))
                    oss << "- **Last confirmed success:** none (no stage passed"
                          " before the failure)\n";
                const auto& fcf = ff["first_confirmed_failure"];
                oss << "- **First confirmed failure:** `"
                    << fcf.value("stage", std::string()) << "` — "
                    << fcf.value("detail", std::string()) << "\n";
                if (fcf.contains("exception_class")) {
                    oss << "  - Exception: `" << fcf.value("exception_class", std::string())
                        << "` at `" << fcf.value("method", std::string()) << "`"
                        << (fcf.value("pc", 0) ? " (pc=" + std::to_string(fcf.value("pc", 0)) + ")" : "")
                        << "\n";
                }
                if (ff.contains("first_missing_expected"))
                    oss << "- **First missing expected stage:** `"
                        << ff["first_missing_expected"].value("stage", std::string())
                        << "` (blocked by `" << ff["first_missing_expected"].value("blocked_by", std::string())
                        << "`)\n";
                if (ff.contains("failure_class"))
                    oss << "- **Failure class:** " << ff.value("failure_class", std::string()) << "\n";
                if (ff.contains("next_diagnostic_action"))
                    oss << "- **Next diagnostic action:** " << ff.value("next_diagnostic_action", std::string()) << "\n";
                oss << "\n";
            }
        } catch (const json::exception&) {
            // honesty law: a malformed stages payload degrades to absence,
            // never a fabricated table
        }
    }

    // ── S20 §D Verification Checklist (CODER-06 S35 + BUILD_AND_RUNTIME_
    //    DIAGNOSTICS §D): process-level SUCCESS never masquerades as
    //    app-level proof. Every row is derived from engine records; each is
    //    stated PROVEN or NOT_PROVEN — no silent gaps. ─────────────────────
    {
        oss << "## §D Verification Checklist\n\n";
        oss << "| Item | Verdict | Basis |\n";
        oss << "|------|---------|-------|\n";
        oss << "| Process started | PROVEN | session `" << session_id_ << "` started (this report exists) |\n";
        const std::string frame_verdict =
            frame_analysis_.is_object()
                ? frame_analysis_.value("verdict", std::string())
                : std::string();
        if (frame_verdict == "REAL_APP_CONTENT")
            oss << "| Reached expected screen | PROVEN | frame analysis: REAL_APP_CONTENT |\n";
        else if (!frame_verdict.empty())
            oss << "| Reached expected screen | NOT_PROVEN | frame analysis: " << frame_verdict << " |\n";
        else
            oss << "| Reached expected screen | NOT_PROVEN | no frame analysis recorded |\n";
        // Interaction: proven only when the lifecycle interaction stage ran.
        bool interaction_ran = false;
        if (!stages_json_str_.empty()) {
            try {
                json st = json::parse(stages_json_str_);
                for (const auto& s : st.value("stages", json::array())) {
                    if (s.value("stage", std::string()) == "INTERACTION" &&
                        s.value("state", std::string()) != "NOT_REACHED" &&
                        s.value("state", std::string()) != "BLOCKED")
                        interaction_ran = true;
                }
            } catch (const json::exception&) {}
        }
        oss << "| Interaction completed | "
            << (interaction_ran ? "PROVEN" : "NOT_PROVEN")
            << " | "
            << (interaction_ran
                    ? "interaction stages ran (see trace.jsonl + frames/manifest.json)"
                    : "no interaction stage requested/ran")
            << " |\n";
        // Expected visual: app-specific intent cannot be auto-proven from
        // process signals — only REAL_APP_CONTENT is honest evidence.
        oss << "| Expected visual produced | "
            << (frame_verdict == "REAL_APP_CONTENT" ? "PROVEN" : "NOT_PROVEN")
            << " | "
            << (frame_verdict == "REAL_APP_CONTENT"
                    ? "frame analysis: real app pixels painted"
                    : "frame analysis did not prove real app content")
            << " |\n";
        oss << "| Exited normally | "
            << (status == "SUCCESS" ? "PROVEN" : "NOT_PROVEN")
            << " | final status token: " << status << " |\n";
        oss << "\n";
    }

    // ── S20 Resource Provenance (CODER-06 S34-S37 recovery, #770 lesson):
    // the resource pipeline stages are stated SEPARATELY — discovered /
    // parsed / decoded / constructed / draw-called / pixels-made /
    // frame-visible. A successful decode NEVER implies a rendered pixel
    // (the S36 lesson: DECODED=True coexisted with an empty frequency
    // card). Rendered from GfxProvenance::summary_json — engine records
    // only, absence degrades to absence.
    if (resource_provenance_.is_object() &&
        resource_provenance_.contains("total_images") &&
        resource_provenance_["total_images"].is_number() &&
        resource_provenance_["total_images"].get<size_t>() > 0) {
        oss << "## Resource Provenance (DECODED is not RENDERED)\n\n";
        oss << "The resource pipeline stages are counted separately — a "
               "successful decode never implies successful rendering:\n\n";
        oss << "| Pipeline stage (chain bit) | Images reaching it |\n";
        oss << "|----------------------------|--------------------|\n";
        const auto& stage_counts =
            resource_provenance_.value("stage_passed_counts",
                                       nlohmann::json::object());
        for (const auto& bit : {"ASSET_FOUND", "RESOURCE_RESOLVED",
                                "RESOURCE_SELECTED", "DECODED",
                                "BITMAP_CREATED", "DRAWABLE_CREATED",
                                "VIEW_RECEIVED", "VIEW_BOUND",
                                "DRAW_CALLED", "CANVAS_MUTATED",
                                "SURFACE_WRITTEN", "COMPOSITED",
                                "SCREENSHOT_CAPTURED"}) {
            if (stage_counts.contains(bit))
                oss << "| " << bit << " | "
                    << stage_counts[bit].get<size_t>() << " |\n";
        }
        oss << "\n";
        const auto& diverged = resource_provenance_.value(
            "first_divergence_counts", nlohmann::json::object());
        if (!diverged.empty()) {
            oss << "**First divergences** (the stage where each "
                   "non-rendered image stopped):\n\n";
            for (auto it = diverged.begin(); it != diverged.end(); ++it)
                oss << "- `" << it.key() << "`: "
                    << it.value().get<size_t>() << " image(s)\n";
            oss << "\n";
        }
        oss << "- **Fully rendered (whole applicable chain passed):** "
            << resource_provenance_.value("fully_rendered", size_t(0))
            << " / " << resource_provenance_["total_images"].get<size_t>()
            << " images\n\n";
    }

    // Metrics — S20 (CODER-06 S35 metric split): the old "APIs Called" row
    // conflated the engine-stage trace counter with app-level dispatch.
    // Both are now labeled; app-level inventory lives in api_calls.json.
    oss << "## Metrics\n\n";
    oss << "| Metric | Value |\n";
    oss << "|--------|-------|\n";
    // F-NEW-869 (S35, #770 finding 3; absorbed by the S20 metric split):
    // the old "| APIs Called |" row counted category=="API" traces — a
    // counter NOTHING in the pipeline increments (always 0) — while the
    // API Trace Summary table below listed hundreds of ENGINE-STAGE
    // records. App-level dispatch and engine-stage tracing are different
    // inventories: label the stage count here and point at api_calls.json
    // (the ExecutionObservatory record) for the authoritative app-level
    // API inventory.
    oss << "| Engine-stage trace records | " << traces_.size() << " |\n";
    oss << "| App-level API calls | see `api_calls.json` (authoritative inventory) |\n";
    oss << "| Frames Rendered | " << metrics_.frames_rendered << " |\n";
    oss << "| Execution Time | " << metrics_.duration_ms << "ms |\n";
    oss << "| Memory Peak | " << format_bytes(metrics_.memory_peak_bytes) << " |\n";
    oss << "| Errors | " << metrics_.errors_count << " |\n";
    oss << "| Warnings | " << metrics_.warnings_count << " |\n";
    oss << "\n";

    // API Call Summary — labeled as ENGINE-STAGE records by class (S20).
    auto class_summary = get_call_summary_by_class();

    oss << "## API Trace Summary (engine-stage records by class)\n\n";
    oss << "| Class | Calls |\n";
    oss << "|-------|-------|\n";

    for (const auto& [cls, count] : class_summary) {
        oss << "| `" << cls << "` | " << count << " |\n";
    }
    oss << "\n";

    // Detailed call breakdown (top methods)
    auto method_summary = get_call_summary_by_method();

    oss << "## Top Method Calls\n\n";
    oss << "| Method | Calls |\n";
    oss << "|--------|-------|\n";

    // Sort by count
    std::vector<std::pair<std::string, size_t>> sorted_methods(
        method_summary.begin(), method_summary.end());
    std::sort(sorted_methods.begin(), sorted_methods.end(),
              [](const auto& a, const auto& b) { return a.second > b.second; });

    int max_show = std::min(static_cast<int>(sorted_methods.size()), 20);
    for (int i = 0; i < max_show; i++) {
        oss << "| `" << sorted_methods[i].first << "` | " << sorted_methods[i].second << " |\n";
    }
    oss << "\n";

    // Errors/Warnings
    if (!errors_.empty()) {
        oss << "## Errors & Issues\n\n";

        for (const auto& err : errors_) {
            oss << "### " << err.error_type << "\n\n";
            oss << "- **Message:** " << err.error_message << "\n";
            oss << "- **Location:** `" << err.context_class << "." << err.context_method << "`\n";
            oss << "- **Fatal:** " << (err.is_fatal ? "Yes" : "No") << "\n\n";
        }
    }

    // Screenshots (deduped by file at log_screenshot — S20/CODER-06 S35)
    if (!screenshots_.empty()) {
        oss << "## Screenshots\n\n";
        for (const auto& ss : screenshots_) {
            oss << "### Output Frame\n\n";
            oss << "- **File:** `" << ss.file_path << "`\n";
            oss << "- **Resolution:** " << ss.width << "x" << ss.height << "\n";
            oss << "- **Size:** " << format_bytes(ss.file_size_bytes) << "\n\n";
            oss << "![Screenshot](" << ss.file_path << ")\n\n";
        }
    }
    // NOTE (integration review): the lane's second §D Verification Checklist
    // block that lived here was DROPPED in the merge — main's S20 tracker
    // wave already carries the reviewed §D checklist earlier in this report
    // (frame-analysis-based verdicts; the lane's trace-heuristic variant
    // would have rendered a duplicate section).

    // Session info
    oss << "## Session Info\n\n";
    oss << "- **Session ID:** `" << session_id_ << "`\n";
    oss << "- **Generated:** " << format_timestamp(get_timestamp_ms()) << "\n";

    return oss.str();
}

bool TraceEngine::write_reports(const std::string& output_dir,
                                 const std::string& app_name,
                                 const std::string& status,
                                 const std::string& apk_path) {
    try {
        // Create output directory if it doesn't exist
        fs::create_directories(output_dir);
        
        // Write api_trace.json
        json api_trace = generate_api_trace_json();
        std::ofstream api_file(output_dir + "/api_trace.json");
        api_file << api_trace.dump(2);
        api_file.close();
        
        // Write crash.log
        std::ofstream crash_file(output_dir + "/crash.log");
        crash_file << generate_crash_log();
        crash_file.close();
        
        // Write report.md
        std::ofstream report_file(output_dir + "/report.md");
        report_file << generate_markdown_report(app_name, status, apk_path);
        report_file.close();
        
        info("TraceEngine", "write_reports", "Reports written to: " + output_dir);
        
        return true;
    } catch (const std::exception& e) {
        error("TraceEngine", "write_reports", std::string("Failed to write reports: ") + e.what());
        return false;
    }
}

void TraceEngine::clear() {
    traces_.clear();
    errors_.clear();
    screenshots_.clear();
    metrics_ = ExecutionMetrics();
    session_id_.clear();
    session_active_ = false;
}

std::map<std::string, size_t> TraceEngine::get_call_summary_by_class() const {
    std::map<std::string, size_t> summary;
    
    for (const auto& trace : traces_) {
        summary[trace.source_class]++;
    }
    
    return summary;
}

std::map<std::string, size_t> TraceEngine::get_call_summary_by_method() const {
    std::map<std::string, size_t> summary;
    
    for (const auto& trace : traces_) {
        std::string full_method = trace.source_class + "." + trace.source_method;
        summary[full_method]++;
    }
    
    return summary;
}

uint64_t TraceEngine::get_timestamp_ms() {
    return static_cast<uint64_t>(
        std::chrono::duration_cast<std::chrono::milliseconds>(
            std::chrono::system_clock::now().time_since_epoch()
        ).count()
    );
}

std::string TraceEngine::generate_session_id() {
    auto now = std::chrono::system_clock::now();
    auto time_t_now = std::chrono::system_clock::to_time_t(now);
    
    std::ostringstream oss;
    oss << "EXP-001-";
    oss << std::put_time(std::gmtime(&time_t_now), "%Y%m%d-%H%M%S");
    oss << "-" << std::setw(4) << std::setfill('0') 
        << (std::chrono::high_resolution_clock::now().time_since_epoch().count() % 10000);
    
    return oss.str();
}

std::string TraceEngine::format_timestamp(uint64_t ts) {
    auto time_point = std::chrono::system_clock::time_point(
        std::chrono::milliseconds(ts)
    );
    auto time_t_val = std::chrono::system_clock::to_time_t(time_point);
    
    std::ostringstream oss;
    oss << std::put_time(std::gmtime(&time_t_val), "%Y-%m-%d %H:%M:%S UTC");
    return oss.str();
}

std::string format_bytes(size_t bytes) {
    const char* suffixes[] = {"B", "KB", "MB", "GB"};
    int suffix_index = 0;
    double size = static_cast<double>(bytes);
    
    while (size >= 1024 && suffix_index < 3) {
        size /= 1024;
        suffix_index++;
    }
    
    std::ostringstream oss;
    oss << std::fixed << std::setprecision(2) << size << " " << suffixes[suffix_index];
    return oss.str();
}

// ═════════════════════════════════════════════════════════════════════════
// S135 — VISUAL RUNTIME BOOT/TRACE LOGGER — backbone implementation
// ONE RUNTIME EVENT BACKBONE, six sinks (see runtime_event.h header doc).
// ═════════════════════════════════════════════════════════════════════════

const char* event_sev_name(EventSev s) {
    switch (s) {
        case EventSev::CONFIRMED:  return "CONFIRMED";
        case EventSev::PENDING:    return "PENDING";
        case EventSev::FAILURE:    return "FAILURE";
        case EventSev::INFO:       return "INFO";
        case EventSev::RENDERER:   return "RENDERER";
        case EventSev::NOT_REACHED:return "NOT_REACHED";
    }
    return "INFO";
}

namespace {

// Event → canonical stage auto-mapping (the boot contract). Returns the
// stage the event advances, or "" when the event is stage-neutral.
const char* stage_for_event(const std::string& e) {
    // BOOT
    if (e == ev::RUN_START) return stage::BOOT;
    // APK
    if (e == ev::APK_LOADED || e == ev::MANIFEST_PARSED) return stage::APK;
    // #835 Slice 1 (finding A): manifest ingress outcomes map to the APK
    // stage — failures and partials advance (and color) the same stage.
    if (e == ev::MANIFEST_FAILED || e == ev::MANIFEST_PARTIAL) return stage::APK;
    if (e == ev::APK_LOAD_FAILURE) return stage::APK;
    // DEX
    if (e == ev::DEX_PARSED) return stage::DEX;
    if (e == ev::DEX_FAILURE) return stage::DEX;
    // #835 Slice 2 (finding B): per-entry DEX inventory events advance the
    // DEX stage (accepted AND skipped — a skipped entry must be visible).
    if (e == ev::DEX_ENTRY_ACCEPTED || e == ev::DEX_ENTRY_SKIPPED ||
        e == ev::NO_DEX_ENTRIES) return stage::DEX;
    // #835 Slice 2 (finding D): CLASSES_DISCOVERED is a DEX-metadata fact —
    // it advances the DEX stage, NOT CLASS-INIT. Runtime class events own
    // CLASS-INIT: CLASS_INITIALIZED (engine receipts) and
    // CLASS_INIT_FAILURE. CLASSES_LOADED stays mapped for historical logs.
    if (e == ev::CLASSES_DISCOVERED || e == ev::NO_CLASS_DEFINITIONS)
        return stage::DEX;
    // CLASS-INIT
    if (e == ev::CLASSES_LOADED) return stage::CLASSINIT;
    if (e == ev::CLASS_INIT_FAILURE) return stage::CLASSINIT;
    if (e == ev::CLASS_INITIALIZED) return stage::CLASSINIT;
    // LIFECYCLE
    if (e == ev::ACTIVITY_RESUME) return stage::LIFECYCLE;
    if (e == ev::LIFECYCLE_STATE) return stage::LIFECYCLE;
    // VIEWTREE
    if (e == ev::VIEWTREE_CREATED) return stage::VIEWTREE;
    // MEASURE / LAYOUT / DRAW
    if (e == ev::MEASURE_START || e == ev::MEASURE_END) return stage::MEASURE;
    if (e == ev::LAYOUT_START || e == ev::LAYOUT_END) return stage::LAYOUT;
    if (e == ev::DRAW_START || e == ev::DRAW_END) return stage::DRAW;
    if (e == ev::RENDER_OK) return stage::DRAW;   // full render pass completed
    if (e == ev::RENDER_FAIL) return stage::DRAW;
    // FRAME
    if (e == ev::FRAME_SUBMIT || e == ev::FRAME_CAPTURE) return stage::FRAME;
    return "";
}

EventSev sev_for_stage_event(const std::string& e, EventSev in) {
    // *_START events mean "started, not yet confirmed" unless the caller
    // says worse. Failure events stay FAILURE.
    if (in == EventSev::FAILURE) return EventSev::FAILURE;
    const bool is_start =
        e == ev::MEASURE_START || e == ev::LAYOUT_START || e == ev::DRAW_START ||
        e == ev::RENDER_START;
    const bool is_end =
        e == ev::MEASURE_END || e == ev::LAYOUT_END || e == ev::DRAW_END ||
        e == ev::RENDER_OK || e == ev::FRAME_CAPTURE || e == ev::APK_LOADED ||
        e == ev::MANIFEST_PARSED || e == ev::DEX_PARSED ||
        e == ev::CLASSES_LOADED || e == ev::ACTIVITY_RESUME ||
        e == ev::VIEWTREE_CREATED ||
        // #835 Slice 2: the new truth events are confirmable stage ends.
        e == ev::CLASSES_DISCOVERED || e == ev::DEX_ENTRY_ACCEPTED ||
        e == ev::CLASS_INITIALIZED;
    if (is_end && in == EventSev::INFO) return EventSev::CONFIRMED;
    if (is_start && in == EventSev::INFO) return EventSev::PENDING;
    return in;
}

} // anonymous namespace

// GP S225-M §2 (#585): process-run-id join law — one shared identity for the
// boot trace (trace.jsonl) and the graphics trace (gfx JSONL rows).
std::mutex TraceEngine::s_run_id_mu_;
std::string TraceEngine::s_process_run_id_;
std::string TraceEngine::process_run_id() {
    std::lock_guard<std::mutex> lk(s_run_id_mu_);
    return s_process_run_id_;
}

void TraceEngine::boot_trace_begin(const std::string& output_dir,
                                   const std::string& apk_path) {
    // Env contract (S135 §22/§26):
    //   MINIANDROID_BOOT_TRACE=1      → machine sinks (JSONL + summary)
    //   MINIANDROID_TRACE_UI=1        → visual overlay sink at capture
    //   MINIANDROID_TRACE_VERBOSE=1   → heavy/verbose terminal events
    //   MINIANDROID_TRACE_BUFFER=N    → ring buffer capacity (default 512)
    auto env_flag = [](const char* k) {
        const char* v = std::getenv(k);
        return v && (v[0] == '1' || v[0] == 't' || v[0] == 'T' ||
                     v[0] == 'y' || v[0] == 'Y');
    };
    boot_trace_enabled_ = env_flag("MINIANDROID_BOOT_TRACE");
    trace_ui_           = env_flag("MINIANDROID_TRACE_UI");
    trace_verbose_      = env_flag("MINIANDROID_TRACE_VERBOSE");
    if (const char* b = std::getenv("MINIANDROID_TRACE_BUFFER")) {
        const long n = std::strtol(b, nullptr, 10);
        if (n >= 16 && n <= 1000000) rt_cap_ = static_cast<size_t>(n);
    }

    // run_id: monotonic, collision-free within the process lifetime.
    static uint64_t s_run_counter = 0;
    ++s_run_counter;
    run_id_ = std::to_string(static_cast<long long>(get_timestamp_ms())) +
              "-" + std::to_string(s_run_counter);
    {
        // GP S225-M §2: publish the join identity (guarded — readers are on
        // any thread via process_run_id()).
        std::lock_guard<std::mutex> lk(s_run_id_mu_);
        s_process_run_id_ = run_id_;
    }
    rt_t0_ms_ = get_timestamp_ms();

    if (boot_trace_enabled_ && !output_dir.empty()) {
        std::error_code ec;
        fs::create_directories(output_dir, ec);
        rt_jsonl_.open(output_dir + "/trace.jsonl", std::ios::out | std::ios::trunc);
    }

    RuntimeEvent e0;
    e0.event = ev::RUN_START;
    e0.component = "boot";
    e0.sev = EventSev::PENDING;
    e0.state = "apk=" + apk_path;
    e0.result = "PENDING";
    e0.extra = {
        {"boot_trace", boot_trace_enabled_},
        {"trace_ui", trace_ui_},
        {"buffer_cap", rt_cap_},
        {"pid", static_cast<int64_t>(::getpid())},
    };
    runtime_event(std::move(e0));
}

RuntimeEvent TraceEngine::make_event(const char* event_name, EventSev sev,
                                     const char* component,
                                     const std::string& state,
                                     const std::string& result) const {
    RuntimeEvent e;
    e.event = event_name ? event_name : ev::TRACE_MARK;
    e.sev = sev;
    e.component = component ? component : "";
    e.state = state;
    e.result = result.empty() ? (sev == EventSev::FAILURE ? "FAIL" : "OK")
                              : result;
    e.run_id = run_id_;
    e.package = package_label_;
    e.activity = activity_label_;
    e.renderer_family = renderer_family_;
    return e;
}

void TraceEngine::runtime_event(RuntimeEvent ev_in) {
    // GP S225-M §2 (#585): synchronized ingestion. Emitters are not confined
    // to the main thread (GL/native/executor workers emit through the same
    // backbone). The lock covers identity assignment, the ring buffer and
    // the JSONL stream atomically — an interleaved write can no longer tear
    // a JSONL line or race seq/rt_total_. The terminal sink below runs with
    // the lock RELEASED (documented ownership rule: no global lock held
    // while writing user-visible output).
    RuntimeEvent ev = std::move(ev_in);
    bool noteworthy = false;
    {
        std::lock_guard<std::mutex> lk(rt_mu_);
        // 1) identity sinks
        ev.seq = ++rt_seq_;
        ev.timestamp_ms = get_timestamp_ms();
        ++rt_total_;
        if (ev.run_id.empty())   ev.run_id = run_id_;
        if (ev.package.empty())  ev.package = package_label_;
        if (ev.activity.empty()) ev.activity = activity_label_;
        if (ev.renderer_family.empty())
            ev.renderer_family = renderer_family_;
        // GP S223 LOG-007 (issue #582): a missing thread is NEVER defaulted to
        // "main" — GL/worker/callback/executor events were misattributed to the
        // main thread and thread-conflict diagnosis read wrong. The honest
        // default is the CALLING thread's identity (std::this_thread::get_id);
        // an explicit "main" tag still comes from the main-path emitters.
        if (ev.thread.empty()) {
            std::ostringstream tid;
            tid << "tid:" << std::this_thread::get_id();
            ev.thread = tid.str();
        }

        // 2) ring buffer sink (exception-safe tail — S135 §11)
        rt_events_.push_back(ev);
        while (rt_events_.size() > rt_cap_) rt_events_.pop_front();

        // 3) JSONL streaming sink
        if (rt_jsonl_.is_open()) {
            rt_jsonl_ << ev.to_json().dump() << "\n";
            rt_jsonl_.flush();
        }

        // 5) stage machine sink — auto-advance the canonical boot contract
        //    (same critical section: stage_states_/details and the divergence
        //    candidate are shared state written from the same emitters).
        const char* st = stage_for_event(ev.event);
        if (st && *st) {
            const EventSev s2 = sev_for_stage_event(ev.event, ev.sev);
            std::string detail = ev.state;
            if (!ev.method.empty())
                detail += (detail.empty() ? "" : " | ") + ev.cls + "." +
                          ev.method;
            mark_stage(st, s2, detail);
        }
        // RENDER_START formally opens the three render sub-stages (S135 §3):
        // measure → layout → draw are PENDING until the composed frame confirms.
        // (No detail here — the confirming event's state becomes the detail.)
        if (ev.event == ev::RENDER_START) {
            mark_stage(stage::MEASURE, EventSev::PENDING, "");
            mark_stage(stage::LAYOUT, EventSev::PENDING, "");
            mark_stage(stage::DRAW, EventSev::PENDING, "");
        }

        // 6) FAILURE events attach as divergence evidence immediately (§12:
        //    recorded as evidence — the FINAL first-divergence verdict is
        //    derived from stage states at finalize; exceptions never masquerade
        //    as the divergence by themselves).
        if (ev.sev == EventSev::FAILURE && first_divergence_.is_null()) {
            // provisional divergence evidence (final verdict computed at
            // finalize from the stage machine; this is the earliest signal)
            first_divergence_candidate_ = {
                {"stage", st && *st ? nlohmann::json(st) : nlohmann::json(nullptr)},
                {"event", ev.event},
                {"seq", ev.seq},
                {"exception", ev.exception},
                {"state", ev.state},
                {"cls", ev.cls},
                {"method", ev.method},
            };
        }

        noteworthy =
            ev.sev == EventSev::FAILURE || ev.sev == EventSev::PENDING;
    }

    // 4) terminal sink (default INFO/WARN/ERROR/FRONTIER; verbose = all) —
    //    LOCK RELEASED (see above). Compact, grep-able, no duplication of
    //    the existing [TAG] prints.
    const bool emit_terminal =
        boot_trace_enabled_ && (trace_verbose_ || noteworthy ||
                                ev.event == ev::FRAME_ANALYSIS);
    if (emit_terminal) {
        std::ostringstream oss;
        oss << "[TRACE] " << ev.seq << " " << ev.event;
        if (!ev.state.empty())    oss << " state=" << ev.state;
        if (!ev.result.empty())   oss << " result=" << ev.result;
        if (!ev.exception.empty()) oss << " exc=" << ev.exception;
        if (!ev.cls.empty())      oss << " cls=" << ev.cls;
        if (!ev.method.empty())   oss << " m=" << ev.method;
        if (!ev.renderer_family.empty())
            oss << " rf=" << ev.renderer_family;
        if (ev.sev == EventSev::FAILURE) oss << " [FRONTIER]";
        std::cerr << oss.str() << std::endl;
    }
}

void TraceEngine::mark_stage(const std::string& stage, EventSev sev,
                             const std::string& detail) {
    // State escalation law: CONFIRMED is sticky except when a later FAILURE
    // legitimately demotes it (a stage can confirm then fail on re-render).
    auto it = stage_states_.find(stage);
    if (it == stage_states_.end()) {
        stage_states_[stage] = sev;
    } else {
        // precedence: FAILURE > CONFIRMED > PENDING
        const EventSev cur = it->second;
        if (sev == EventSev::FAILURE ||
            (sev == EventSev::CONFIRMED && cur == EventSev::PENDING) ||
            cur == EventSev::NOT_REACHED) {
            it->second = sev;
        }
    }
    if (!detail.empty()) stage_details_[stage] = detail;   // last writer wins

    // Walk-through confirmation law (S135 §12): the canonical order IS the
    // AOSP execution contract — a stage that CONFIRMED proves every earlier
    // stage that had STARTED (PENDING) actually completed (their explicit
    // confirmation event just never fired — e.g. BOOT's RUN_START, or the
    // measure/layout legs of one render pass). NOT_REACHED earlier stages
    // are NOT promoted: an unstarted lifecycle is real evidence.
    //
    // GP S223 LOG-001 (issue #582): the render SUB-STAGES — MEASURE, LAYOUT
    // and DRAW — are EXEMPT from the walk-through promotion. FRAME_SUBMIT's
    // confirmation was promoting all three even though NO real completion
    // events existed (a submitted frame says nothing about whether the
    // measure/layout legs honestly ran); a PENDING render sub-stage must
    // stay PENDING until ITS OWN explicit completion event confirms it
    // (the census-backed per-stage emitters at the RENDER_OK site, LOG-003).
    if (sev == EventSev::CONFIRMED && stage != stage::MEASURE &&
        stage != stage::LAYOUT && stage != stage::DRAW) {
        bool seen = false;
        for (const auto& sname : stage::canonical_order()) {
            if (sname == stage) { seen = true; break; }
            if (sname == stage::MEASURE || sname == stage::LAYOUT ||
                sname == stage::DRAW)
                continue;  // render sub-stages need their OWN completion event
            auto pit = stage_states_.find(sname);
            if (pit != stage_states_.end() && pit->second == EventSev::PENDING)
                pit->second = EventSev::CONFIRMED;
        }
        (void)seen;
    }
}

void TraceEngine::record_frame_analysis(int w, int h, uint32_t dominant_color,
                                        double dominant_pct,
                                        size_t unique_colors,
                                        size_t non_default_px,
                                        const std::string& verdict,
                                        const std::string& sha_hex) {
    frame_analysis_ = {
        {"size", std::to_string(w) + "x" + std::to_string(h)},
        {"width", w}, {"height", h},
        {"dominant_color", (nlohmann::json) {
            ("#" + ([](uint32_t c) {
                std::ostringstream o; o << std::hex << std::setw(6)
                << std::setfill('0') << c; return o.str(); })(dominant_color))},
        },
        {"dominant_pct", dominant_pct},
        {"unique_colors", unique_colors},
        {"non_default_pixels", non_default_px},
        {"verdict", verdict},
        {"screenshot_sha256", sha_hex},
    };
    RuntimeEvent e = make_event(ev::FRAME_ANALYSIS, EventSev::INFO, "capture",
                                verdict, "OK");
    e.extra = frame_analysis_;
    runtime_event(std::move(e));
}

// FINAL CAMPAIGN item 21 (P0-6): the frame-truth census travels WITH the
// verdict — trace_summary + FRAME_ANALYSIS event carry the correlated proof
// (or its absence) next to every pixel-verdict, never the verdict alone.
void TraceEngine::record_frame_census(const nlohmann::json& census) {
    if (frame_analysis_.is_null()) frame_analysis_ = nlohmann::json::object();
    if (census.is_object()) {
        for (auto it = census.begin(); it != census.end(); ++it)
            frame_analysis_[it.key()] = it.value();
    }
    RuntimeEvent e = make_event(ev::TRACE_MARK, EventSev::INFO, "capture",
                                frame_analysis_.value("verdict", ""),
                                "CENSUS");
    e.extra = census;
    runtime_event(std::move(e));
}

void TraceEngine::set_renderer_family(const std::string& family,
                                      const std::string& evidence) {
    if (renderer_family_ == family) return;
    renderer_family_ = family;
    RuntimeEvent e = make_event(ev::TRACE_MARK, EventSev::RENDERER,
                                "render", family, "OK");
    e.provenance = evidence.empty() ? "renderer-family" : evidence;
    runtime_event(std::move(e));
}

void TraceEngine::set_first_divergence(const std::string& stage,
                                       const std::string& expected,
                                       const std::string& actual,
                                       const std::string& evidence) {
    if (!first_divergence_.is_null()) return;  // FIRST one wins (§12)
    first_divergence_ = {
        {"stage", stage},
        {"expected", expected},
        {"actual", actual},
        {"evidence", evidence},
        {"seq", rt_seq_},
    };
}

nlohmann::json TraceEngine::boot_trace_finalize(const std::string& output_dir) {
    using s_ev = EventSev;
    // ── FIRST-DIVERGENCE derivation from the canonical stage machine ────
    // Law (S135 §12): FIRST_DIVERGENCE = first stage (canonical order)
    // whose state is not CONFIRMED while the boot walk had already started
    // (some earlier stage CONFIRMED/PENDING/FAILURE). LAST_EXCEPTION is
    // reported separately — never conflated.
    const auto& order = stage::canonical_order();
    nlohmann::json stages = nlohmann::json::array();
    std::string last_success, divergence_stage, next_required;
    // Derivation law (S135 §12, two passes):
    //   Pass 1: a stage whose state is FAILURE is authoritative — the FIRST
    //           failure in canonical order is the divergence point (a later
    //           CONFIRMED stage does not erase the failure: the machine
    //           recorded the walk passing through a broken leg).
    //   Pass 2 (no failure): the first stage that is not CONFIRMED while
    //           earlier stages confirmed = where the walk stopped.
    std::string first_failure_stage;
    for (const auto& sname : order) {
        EventSev st = s_ev::NOT_REACHED;
        auto it = stage_states_.find(sname);
        if (it != stage_states_.end()) st = it->second;
        if (st == s_ev::FAILURE) { first_failure_stage = sname; break; }
    }
    for (const auto& sname : order) {
        EventSev st = s_ev::NOT_REACHED;
        auto it = stage_states_.find(sname);
        if (it != stage_states_.end()) st = it->second;
        stages.push_back({
            {"stage", sname},
            {"state", event_sev_name(st)},
            {"detail", stage_detail(sname)},
        });
        if (!divergence_stage.empty()) continue;
        if (st == s_ev::CONFIRMED) { last_success = sname; continue; }
        if (!first_failure_stage.empty()) {
            // skip ahead: divergence handled below by the failure stage
            continue;
        }
        divergence_stage = sname;   // first non-confirmed = walk stopped here
    }
    if (!first_failure_stage.empty() && divergence_stage.empty())
        divergence_stage = first_failure_stage;
    // next required stage: the one after the divergence (canonical successor)
    if (!divergence_stage.empty()) {
        for (size_t i = 0; i + 1 < order.size(); ++i) {
            if (order[i] == divergence_stage) { next_required = order[i + 1]; break; }
        }
    }

    if (first_divergence_.is_null() && !divergence_stage.empty()) {
        // derive from the stage machine (authoritative §12 path)
        std::string actual = stage_detail(divergence_stage);
        if (actual.empty())
            actual = std::string("stage ") + event_sev_name(
                stage_states_.count(divergence_stage)
                    ? stage_states_[divergence_stage] : s_ev::NOT_REACHED);
        first_divergence_ = {
            {"stage", divergence_stage},
            {"expected", divergence_stage + " confirmed (boot contract)"},
            {"actual", actual.empty() ? "not reached / not confirmed" : actual},
            {"last_successful_stage", last_success},
            {"next_required_stage", next_required},
            {"source", "stage-machine-derivation"},
        };
    } else if (!first_divergence_.is_null()) {
        // caller-provided divergence keeps its fields; enrich the chain
        // fields the caller could not know at emit time.
        if (!first_divergence_.contains("last_successful_stage"))
            first_divergence_["last_successful_stage"] = last_success;
        if (!first_divergence_.contains("next_required_stage"))
            first_divergence_["next_required_stage"] = next_required;
        if (!first_divergence_.contains("source"))
            first_divergence_["source"] = "explicit-evidence";
    }
    // Attach the earliest failure candidate as evidence (distinct from the
    // verdict — FIRST_DIVERGENCE != LAST_EXCEPTION, §12). When no stage
    // divergence exists the candidate travels under its own key and NEVER
    // fabricates a non-null first_divergence object.
    nlohmann::json last_exception = nullptr;
    for (auto it = rt_events_.rbegin(); it != rt_events_.rend(); ++it) {
        if (it->sev == EventSev::FAILURE) {
            last_exception = it->to_json();
            break;
        }
    }
    if (!first_divergence_.is_null() && !first_divergence_candidate_.is_null())
        first_divergence_["first_failure_event"] = first_divergence_candidate_;

    // ── events tail (last 32, §11) ──────────────────────────────────────
    nlohmann::json tail = nlohmann::json::array();
    const size_t kTail = 32;
    const size_t n = rt_events_.size();
    const size_t skip = n > kTail ? n - kTail : 0;
    for (size_t i = skip; i < n; ++i) tail.push_back(rt_events_[i].to_json());

    // severity census
    std::map<std::string, size_t> sev_census;
    for (const auto& e : rt_events_) sev_census[event_sev_name(e.sev)]++;

    const uint64_t dur = get_timestamp_ms() -
                         (rt_t0_ms_ ? rt_t0_ms_ : metrics_.start_time_ms);
    nlohmann::json summary = {
        {"schema", "miniandroid.boot_trace/1.0"},
        {"instrument", "S135 VISUAL RUNTIME BOOT/TRACE LOGGER"},
        {"run_id", run_id_},
        {"session_id", session_id_},
        {"apk_package", package_label_},
        {"activity", activity_label_},
        {"lifecycle", lifecycle_label_},
        {"renderer_family", renderer_family_.empty() ? rf::UNKNOWN
                                                     : renderer_family_},
        {"duration_ms", dur},
        {"events_total", rt_total_},
        {"events_retained", rt_events_.size()},
        {"severity_census", sev_census},
        {"stages", stages},
        {"first_divergence", first_divergence_.is_null()
                             ? nullptr : first_divergence_},
        {"first_failure_event", first_divergence_.is_null() &&
                                !first_divergence_candidate_.is_null()
                                ? first_divergence_candidate_ : nullptr},
        {"last_exception", last_exception},
        {"frame_analysis", frame_analysis_.is_null() ? nullptr
                                                     : frame_analysis_},
        {"last_events", tail},
    };

    if (boot_trace_enabled_ && !output_dir.empty()) {
        std::error_code ec;
        fs::create_directories(output_dir, ec);
        std::ofstream f(output_dir + "/trace_summary.json");
        if (f) { f << summary.dump(2) << std::endl; }
        if (rt_jsonl_.is_open()) {
            rt_jsonl_ << nlohmann::json{
                {"seq", ++rt_seq_}, {"ts_ms", get_timestamp_ms()},
                {"run_id", run_id_}, {"event", ev::RUN_END},
                {"component", "boot"},
                {"sev", summary["first_divergence"].is_null()
                        ? "CONFIRMED" : "FAILURE"},
                {"state", summary["first_divergence"].is_null()
                          ? "run complete" : "diverged"},
            }.dump() << "\n";
            rt_jsonl_.close();
        }
    }
    return summary;
}

} // namespace diagnostics
} // namespace miniandroid
