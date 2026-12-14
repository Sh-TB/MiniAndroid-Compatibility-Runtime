// S20 (§2.1/§2.3 of the master mandate) — EXECUTION LIFECYCLE + FAILURE
// FRONTIER (header-only instrument).
//
// The structured execution lifecycle: every APK run walks the SAME 18-stage
// model, adapted to this runtime's actual architecture, and every stage
// carries an EXPLICIT state —
//
//     PASSED       the stage completed with evidence
//     FAILED       the stage ran and failed (the run's own error detail)
//     NOT_REACHED  the stage never started — every such row NAMES its
//                  blocker (the earliest FAILED/BLOCKED stage) or states
//                  that the cause is unknown (mandate law: never silently
//                  mark later stages as failed when they were never run)
//     PARTIAL      the stage ran with a partial/honest downgrade (e.g.
//                  lifecycle callbacks partially from DEX)
//     BLOCKED      an environment/config gate prevented the stage
//                  (e.g. interaction stages without --click-test)
//     UNKNOWN      the stage was entered but no outcome was recorded
//                  (a crash inside the stage, or an un-instrumented path)
//
// The stage vocabulary (18 stages; the S135 BOOT→…→FRAME machine refined
// to the loading/execution/render granularity the S20 mandate requires):
//   1  APK_DISCOVERY          file discovery + open + size validation
//   2  ZIP_INSPECTION         EOCD + central-directory parse (the ZIP layer)
//   3  MANIFEST_DECODE        AndroidManifest.xml AXML decode → identity
//   4  RESOURCE_TABLE_DECODE  resources.arsc load (first-use, lazy by law)
//   5  DEX_PARSE              DEX discovery + header/string/type parse
//   6  CLASS_LOADING          class definitions loaded (per-DEX index)
//   7  APP_INSTANTIATION      manifest Application class allocated
//   8  APP_INITIALIZATION     Application <init>/attach/onCreate executed
//   9  ACTIVITY_RESOLUTION    launcher activity resolved from the manifest
//  10  ACTIVITY_CONSTRUCTION  activity instance allocated
//  11  ACTIVITY_LIFECYCLE     onCreate/onStart/onResume callbacks (DEX law)
//  12  VIEW_CONSTRUCTION      content view tree built (setContentView family)
//  13  VIEW_MEASUREMENT       measure pass ran (frame census evidence)
//  14  VIEW_LAYOUT            layout pass ran (frame census evidence)
//  15  WINDOW_ATTACHMENT      root attached to the window/framebuffer face
//  16  FIRST_RENDER           first rendering pass (draw walk)
//  17  FIRST_VISIBLE_FRAME    first frame captured + analyzed (the verdict)
//  18  INTERACTION            post-frame interaction stages (click/tap/IME)
//
// FAILURE FRONTIER (§2.3), derived at finalize from the SAME evidence the
// runtime already recorded — observed facts only, never inferred causes
// dressed as observations:
//   * last_confirmed_success  the last PASSED stage (with its detail)
//   * first_confirmed_failure the first FAILED stage (+ verbatim error)
//   * first_missing_expected  the first NOT_REACHED stage after it
//   * failure_class          LOADER | EXECUTION | RENDER | FRAME | INTERACTION
//   * next_diagnostic_action the rule-based next step (documented map)
//
// Reliability laws (mirroring execution_failure_trace.h):
//   * bounded (a fixed 18-row array — no unbounded growth by construction)
//   * one mutex; begin_run resets for a fresh process run
//   * write_if_pending() is idempotent; a crash before write leaves NO
//     fabricated file (the honest absence), a normal run writes
//     <output_dir>/stage_lifecycle.json
//   * no stage is ever invented: rows appear only for stages the runtime
//     actually entered or that the model declares canonical
#ifndef MINIANDROID_EXECUTION_LIFECYCLE_H
#define MINIANDROID_EXECUTION_LIFECYCLE_H

#include <chrono>
#include <cstdint>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <mutex>
#include <string>
#include <vector>

namespace miniandroid {
namespace diagnostics {

class ExecutionLifecycle {
public:
    // Canonical stage ids (index = canonical order).
    enum Stage : int {
        APK_DISCOVERY = 0,
        ZIP_INSPECTION,
        MANIFEST_DECODE,
        RESOURCE_TABLE_DECODE,
        DEX_PARSE,
        CLASS_LOADING,
        APP_INSTANTIATION,
        APP_INITIALIZATION,
        ACTIVITY_RESOLUTION,
        ACTIVITY_CONSTRUCTION,
        ACTIVITY_LIFECYCLE,
        VIEW_CONSTRUCTION,
        VIEW_MEASUREMENT,
        VIEW_LAYOUT,
        WINDOW_ATTACHMENT,
        FIRST_RENDER,
        FIRST_VISIBLE_FRAME,
        INTERACTION,
        STAGE_COUNT
    };

    enum class State { NOT_REACHED, ENTERED, PASSED, FAILED, PARTIAL, BLOCKED, UNKNOWN };

    static const char* stage_name(Stage s) {
        static const char* kNames[STAGE_COUNT] = {
            "APK_DISCOVERY", "ZIP_INSPECTION", "MANIFEST_DECODE",
            "RESOURCE_TABLE_DECODE", "DEX_PARSE", "CLASS_LOADING",
            "APP_INSTANTIATION", "APP_INITIALIZATION", "ACTIVITY_RESOLUTION",
            "ACTIVITY_CONSTRUCTION", "ACTIVITY_LIFECYCLE", "VIEW_CONSTRUCTION",
            "VIEW_MEASUREMENT", "VIEW_LAYOUT", "WINDOW_ATTACHMENT",
            "FIRST_RENDER", "FIRST_VISIBLE_FRAME", "INTERACTION"};
        return kNames[static_cast<int>(s)];
    }
    static const char* state_name(State st) {
        switch (st) {
            case State::NOT_REACHED: return "NOT_REACHED";
            case State::ENTERED:     return "UNKNOWN";  // entered, no outcome (§2.1 UNKNOWN)
            case State::PASSED:      return "PASSED";
            case State::FAILED:      return "FAILED";
            case State::PARTIAL:     return "PARTIAL";
            case State::BLOCKED:     return "BLOCKED";
            case State::UNKNOWN:     return "UNKNOWN";
        }
        return "UNKNOWN";
    }
    // Failure-class families for the frontier (§2.3 subsystem view).
    static const char* stage_family(Stage s) {
        if (s <= CLASS_LOADING) return "LOADER";
        if (s <= ACTIVITY_LIFECYCLE) return "EXECUTION";
        if (s <= WINDOW_ATTACHMENT) return "RENDER";
        if (s <= FIRST_VISIBLE_FRAME) return "FRAME";
        return "INTERACTION";
    }

    static ExecutionLifecycle& instance() {
        static ExecutionLifecycle inst;
        return inst;
    }

    // ── run lifecycle ────────────────────────────────────────────────────
    void begin_run(const std::string& package, const std::string& apk_path) {
        std::lock_guard<std::mutex> lk(mu_);
        run_active_ = true;
        written_ = false;
        package_ = package;
        apk_path_ = apk_path;
        run_t0_ = now_ms();
        for (auto& r : rows_) { r = Row{}; }
        interaction_requested_ = false;
    }

    bool run_active() const { return run_active_; }

    // M26 (#582 RUNTIME-STRUCT-005/006): per-stage state query. Callers
    // implementing a one-terminal-outcome-per-run law (e.g. ResourceRuntime
    // gating RESOURCE_TABLE_DECODE writes) need to know whether THIS run's
    // row already carries a terminal outcome. begin_run() resets all rows,
    // so "already terminal" is naturally per-run, never process history.
    State state_of(Stage s) const {
        std::lock_guard<std::mutex> lk(mu_);
        return rows_[static_cast<int>(s)].state;
    }

    // Package identity binds as soon as the manifest decodes (load_apk ok).
    void bind_package(const std::string& package) {
        std::lock_guard<std::mutex> lk(mu_);
        if (!run_active_ || !package.empty()) package_ = package;
    }

    // Mark a stage as entered (PENDING outcome). Cheap and idempotent.
    void enter(Stage s) {
        std::lock_guard<std::mutex> lk(mu_);
        if (!run_active_) return;
        Row& r = rows_[static_cast<int>(s)];
        if (r.state == State::NOT_REACHED) { r.state = State::ENTERED; r.entered_ms = now_ms(); }
    }

    void pass(Stage s, const std::string& detail = std::string()) {
        std::lock_guard<std::mutex> lk(mu_);
        if (!run_active_) return;
        Row& r = rows_[static_cast<int>(s)];
        r.state = State::PASSED;
        if (!detail.empty()) r.detail = detail;
        r.settled_ms = now_ms();
    }

    void fail(Stage s, const std::string& detail) {
        std::lock_guard<std::mutex> lk(mu_);
        if (!run_active_) return;
        Row& r = rows_[static_cast<int>(s)];
        r.state = State::FAILED;
        if (!detail.empty()) r.detail = detail;
        r.settled_ms = now_ms();
    }

    // PARTIAL: ran, honestly downgraded (e.g. lifecycle partially from DEX).
    void partial(Stage s, const std::string& detail) {
        std::lock_guard<std::mutex> lk(mu_);
        if (!run_active_) return;
        Row& r = rows_[static_cast<int>(s)];
        r.state = State::PARTIAL;
        if (!detail.empty()) r.detail = detail;
        r.settled_ms = now_ms();
    }

    // BLOCKED: an explicit config/environment gate prevented the stage.
    void blocked(Stage s, const std::string& reason) {
        std::lock_guard<std::mutex> lk(mu_);
        if (!run_active_) return;
        Row& r = rows_[static_cast<int>(s)];
        r.state = State::BLOCKED;
        if (!reason.empty()) r.detail = reason;
        r.settled_ms = now_ms();
    }

    // Config notes (e.g. no interaction stages were requested at all).
    void set_interaction_requested(bool b) {
        std::lock_guard<std::mutex> lk(mu_);
        interaction_requested_ = b;
    }
    void attach_primary_exception(const std::string& exception_class,
                                  const std::string& method, uint32_t pc,
                                  const std::string& message) {
        std::lock_guard<std::mutex> lk(mu_);
        primary_exception_.exception_class = exception_class;
        primary_exception_.method = method;
        primary_exception_.pc = pc;
        primary_exception_.message = message;
        primary_exception_.valid = true;
    }

    // ── frontier + write ────────────────────────────────────────────────
    // Derives NOT_REACHED rows + the failure frontier and writes
    // <out_dir>/stage_lifecycle.json. Idempotent (write-once per run).
    bool write_if_pending(const std::string& out_dir) {
        std::lock_guard<std::mutex> lk(mu_);
        if (!run_active_ || written_ || out_dir.empty()) return false;
        std::error_code ec;
        std::filesystem::create_directories(out_dir, ec);
        if (ec) return false;
        std::ofstream f(std::filesystem::path(out_dir) / "stage_lifecycle.json",
                        std::ios::trunc);
        if (!f) return false;
        f << render_json_locked();
        written_ = true;
        return true;
    }

    // The full JSON (also usable by the report generator). Acquires mu_.
    std::string render_json() {
        std::lock_guard<std::mutex> lk(mu_);
        return render_json_locked();
    }

private:
    ExecutionLifecycle() = default;

    // Requires mu_ held: derive + render (the shared body).
    std::string render_json_locked() {
        derive_locked();
        std::string out = "{\n";
        out += " \"schema\": \"miniandroid.stage_lifecycle.v1\",\n";
        out += " \"package\": \"" + json_escape(package_) + "\",\n";
        out += " \"apk_path\": \"" + json_escape(apk_path_) + "\",\n";
        out += " \"stages\": [\n";
        for (int i = 0; i < STAGE_COUNT; ++i) {
            const Row& r = rows_[i];
            out += "  {\"stage\": \"" + std::string(stage_name(static_cast<Stage>(i))) + "\"";
            out += std::string(", \"state\": \"") + state_name(r.state) + "\"";
            out += ", \"detail\": \"" + json_escape(r.detail) + "\"";
            if (r.entered_ms) out += ", \"entered_ms\": " + std::to_string(r.entered_ms - run_t0_);
            if (r.settled_ms) out += ", \"settled_ms\": " + std::to_string(r.settled_ms - run_t0_);
            if (r.blocker_stage >= 0)
                out += ", \"blocked_by\": \"" + std::string(stage_name(static_cast<Stage>(r.blocker_stage))) + "\"";
            out += "}" + std::string(i + 1 < STAGE_COUNT ? "," : "") + "\n";
        }
        out += " ],\n";
        // frontier
        out += " \"failure_frontier\": {";
        if (frontier_.have) {
            if (frontier_.last_pass >= 0) {
                out += "\n  \"last_confirmed_success\": {\"stage\": \"" +
                       std::string(stage_name(static_cast<Stage>(frontier_.last_pass))) +
                       "\", \"detail\": \"" +
                       json_escape(rows_[frontier_.last_pass].detail) + "\"}";
            } else {
                out += "\n  \"last_confirmed_success\": \"none (no stage passed before the failure)\"";
            }
            out += ",\n  \"first_confirmed_failure\": {\"stage\": \"" +
                   std::string(stage_name(static_cast<Stage>(frontier_.first_fail))) +
                   "\", \"detail\": \"" + json_escape(rows_[frontier_.first_fail].detail) + "\"";
            if (primary_exception_.valid) {
                out += ", \"exception_class\": \"" + json_escape(primary_exception_.exception_class)
                     + "\", \"method\": \"" + json_escape(primary_exception_.method)
                     + "\", \"pc\": " + std::to_string(primary_exception_.pc)
                     + ", \"message\": \"" + json_escape(primary_exception_.message) + "\"";
            }
            out += "}";
            if (frontier_.first_missing >= 0) {
                out += ",\n  \"first_missing_expected\": {\"stage\": \"" +
                       std::string(stage_name(static_cast<Stage>(frontier_.first_missing)))
                       + "\", \"blocked_by\": \"" +
                       std::string(stage_name(static_cast<Stage>(frontier_.first_fail))) + "\"}";
            }
            out += ",\n  \"failure_class\": \"" + std::string(frontier_.klass) + "\"";
            out += ",\n  \"next_diagnostic_action\": \"" +
                   json_escape(frontier_.next_action) + "\"";
            out += "\n }";
        } else {
            out += " \"state\": \"none (no stage failed)\"}";
        }
        out += "\n}\n";
        return out;
    }

    struct Row {
        State state = State::NOT_REACHED;
        std::string detail;
        int blocker_stage = -1;     // set for NOT_REACHED rows (the mandate law)
        uint64_t entered_ms = 0, settled_ms = 0;
    };
    struct PrimaryException {
        std::string exception_class, method, message;
        uint32_t pc = 0;
        bool valid = false;
    };
    struct Frontier {
        bool have = false;
        int last_pass = -1, first_fail = -1, first_missing = -1;
        const char* klass = "";
        std::string next_action;
    };

    static uint64_t now_ms() {
        return std::chrono::duration_cast<std::chrono::milliseconds>(
                   std::chrono::high_resolution_clock::now().time_since_epoch())
            .count();
    }

    // Requires mu_ held. Derives NOT_REACHED blockers + the frontier.
    void derive_locked() {
        // Earliest FAILED stage = the canonical blocker. A BLOCKED stage
        // is a CONFIG GATE, not a run failure — it carries its own reason
        // and never produces a frontier (§2.1 BLOCKED ≠ FAILED law).
        int blocker = -1;
        for (int i = 0; i < STAGE_COUNT; ++i) {
            if (rows_[i].state == State::FAILED) {
                blocker = i;
                break;
            }
        }
        // Every NOT_REACHED row names the blocker (or honestly states
        // unknown cause — e.g. a crash before any stage failed).
        for (int i = 0; i < STAGE_COUNT; ++i) {
            Row& r = rows_[i];
            if (r.state == State::NOT_REACHED) {
                if (blocker >= 0) {
                    r.blocker_stage = blocker;
                    if (r.detail.empty())
                        r.detail = std::string("never started; blocked by ") +
                                   stage_name(static_cast<Stage>(blocker));
                } else if (r.detail.empty()) {
                    r.detail = "never started; cause unknown (no earlier stage failed)";
                }
            }
        }
        // Frontier: last PASSED before the first fail; first fail; first
        // missing expected = the first NOT_REACHED/ENTERED after the fail.
        // last_pass == -1 is legal (nothing succeeded before the failure —
        // e.g. the APK itself never opened); it renders WITHOUT a
        // last_confirmed_success entry (never a fabricated stage).
        frontier_ = Frontier{};
        if (blocker < 0) return;             // nothing failed
        for (int i = 0; i < blocker; ++i)
            if (rows_[i].state == State::PASSED || rows_[i].state == State::PARTIAL)
                frontier_.last_pass = i;
        frontier_.first_fail = blocker;
        for (int i = blocker + 1; i < STAGE_COUNT; ++i) {
            if (rows_[i].state == State::NOT_REACHED || rows_[i].state == State::ENTERED) {
                frontier_.first_missing = i;
                break;
            }
        }
        frontier_.have = true;
        frontier_.klass = stage_family(static_cast<Stage>(blocker));
        frontier_.next_action = next_action_for(static_cast<Stage>(blocker));
    }

    // The documented rule map (§2.3 "next diagnostic action"). Observed
    // stage → the concrete next step; never a guess about the cause.
    static std::string next_action_for(Stage s) {
        switch (s) {
            case APK_DISCOVERY:
            case ZIP_INSPECTION:
                return "verify the APK identity (sha256sum) and that it is a valid"
                       " ZIP: unzip -l <apk>; re-download per docs/corpus/EXTERNAL_APK_PINS.md";
            case MANIFEST_DECODE:
                return "decode the manifest offline: python3 -c \"from androguard."
                       "core.apk import APK; APK('<apk>').get_package()\" (install"
                       " guidance in tools/extdiag/INSTALL_TOOLS.md)";
            case RESOURCE_TABLE_DECODE:
                return "inspect resource_trace.jsonl + run scripts/resource_rca.py;"
                       " a CRC failure names the corrupted entry";
            case DEX_PARSE:
                return "run the hostile-DEX battery (make test-hostile) and dump"
                       " the failing DEX: miniandroid/tools/dump_method.py";
            case CLASS_LOADING:
                return "check the [CLASS_INIT] stderr faces; dump the class with"
                       " miniandroid/tools/dump_method.py --class <descriptor>";
            case APP_INSTANTIATION:
            case APP_INITIALIZATION:
            case ACTIVITY_RESOLUTION:
            case ACTIVITY_CONSTRUCTION:
                return "run the unified report: python3 miniandroid/tools/extdiag/"
                       "unified_failure_report.py --run-dir <dir> --apk <apk>";
            case ACTIVITY_LIFECYCLE:
                return "run python3 miniandroid/tools/extdiag/"
                       "unified_failure_report.py --run-dir <dir> --apk <apk> "
                       "(§1 call-chain + §3 smali window); confirm "
                       "lifecycle_methods_from_dex in trace.jsonl";
            case VIEW_CONSTRUCTION:
                return "inspect view_tree.json + the LIFECYCLE/VIEWTREE rows in"
                       " trace.jsonl; check setContentView dispatch";
            case VIEW_MEASUREMENT:
            case VIEW_LAYOUT:
                return "re-run with --trace-live; inspect the S221 measure-bridge"
                       " rows + frame_census measure_ran/layout_ran";
            case WINDOW_ATTACHMENT:
                return "inspect the WINDOW_ATTACHMENT detail + window root events"
                       " in trace.jsonl";
            case FIRST_RENDER:
                return "inspect frame_analysis verdict + the draw-walk census"
                       " (app_draw_ops); re-run with --trace-live";
            case FIRST_VISIBLE_FRAME:
                return "inspect screenshot.png + frames/manifest.json; check the"
                       " FRAME_ANALYSIS verdict (DEFAULT_BACKGROUND_ONLY vs"
                       " REAL_APP_CONTENT)";
            case INTERACTION:
                return "re-run with --click-test / --tap / --ime-submit and read"
                       " the interaction rows in trace.jsonl";
            default:
                return "inspect trace.jsonl (RUN_START..RUN_END) and"
                       " execution_failure_trace.jsonl";
        }
    }

    static std::string json_escape(const std::string& s) {
        std::string out;
        out.reserve(s.size());
        for (char c : s) {
            switch (c) {
                case '"':  out += "\\\""; break;
                case '\\': out += "\\\\"; break;
                case '\n': out += "\\n"; break;
                case '\r': out += "\\r"; break;
                case '\t': out += "\\t"; break;
                default:
                    if ((unsigned char)c < 0x20) {
                        char buf[8];
                        std::snprintf(buf, sizeof buf, "\\u%04x", c);
                        out += buf;
                    } else {
                        out += c;
                    }
            }
        }
        return out;
    }

    mutable std::mutex mu_;
    bool run_active_ = false;
    bool written_ = false;
    std::string package_, apk_path_;
    uint64_t run_t0_ = 0;
    bool interaction_requested_ = false;
    Row rows_[STAGE_COUNT];
    PrimaryException primary_exception_;
    Frontier frontier_;
};

} // namespace diagnostics
} // namespace miniandroid

#endif // MINIANDROID_EXECUTION_LIFECYCLE_H
