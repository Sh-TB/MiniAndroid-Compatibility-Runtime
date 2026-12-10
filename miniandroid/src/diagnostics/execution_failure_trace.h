// S17 (source-level diagnostics) — EXECUTION FAILURE TRACE (header-only).
//
// The source-level failure event capture: every DEX exception event —
// synthesized runtime exceptions (null-receiver NPE, div-by-zero, ...),
// app-thrown exceptions (athrow), and their propagation disposition
// (frame unwind / handler / APP BOUNDARY process-death) — is appended as
// one structured JSONL line carrying the fields the external-tool
// correlation needs:
//     exception class + message, origin tag,
//     failing frame: class descriptor, method, method descriptor, DEX PC,
//     handler outcome (found / addr / catch type),
//     DEX file identity (dex_path from the DexReport),
//     bounded call-stack snapshot (class, method, descriptor, source_file,
//     caller pc per frame).
//
// Design law (the architectural-correction mission): this instrument only
// RECORDS what the runtime already knows at the throw site; it never
// interprets DEX debug info, never maps source lines, and never embeds an
// external analysis engine — line mapping and decompiled-code context are
// the job of the external-tool orchestrator (miniandroid/tools/extdiag),
// exactly as Resource Trace v2 leaves report generation to
// scripts/resource_rca.py.
//
// Reliability laws (mirroring resource_trace.h v2, S16-F Gate 4D):
//   * env-gated: MINIANDROID_EXEC_TRACE=<out.jsonl> (or "1" — run mode
//     binds the real path via set_output) — zero cost when unset.
//   * bounded ring (kMaxEvents = 2000) with a true-total counter: under
//     pressure events are dropped but counted in the summary line.
//   * one mutex serializes appends (cross-thread ordering = seq order).
//   * JSONL strings are properly escaped (quotes/backslashes/control).
//   * flush() is idempotent and crash-tolerant (truncating write of
//     complete lines; the summary line carries events/dropped/kinds).
//   * events are FAILURE-family only (throw + propagate): a NORMAL-mode
//     run without exceptions emits nothing but still flushes a summary.
#ifndef MINIANDROID_EXECUTION_FAILURE_TRACE_H
#define MINIANDROID_EXECUTION_FAILURE_TRACE_H

#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <map>
#include <mutex>
#include <string>
#include <vector>

namespace miniandroid {
namespace diagnostics {

class ExecutionFailureTrace {
public:
    static ExecutionFailureTrace& instance() {
        static ExecutionFailureTrace inst;
        return inst;
    }

    void begin() {
        const char* p = std::getenv("MINIANDROID_EXEC_TRACE");
        if (p && *p) {
            std::lock_guard<std::mutex> lk(mu_);
            enabled_ = true;
            out_path_ = p;
        }
    }

    bool enabled() const { return enabled_; }

    // One frame of the failure call-stack snapshot (built by the engine
    // from its live CallStack — values only, no register payloads).
    struct FrameSnapshot {
        std::string cls;         // Lio/github/xtratter/droidtop/MainActivity;
        std::string method;      // onCreate
        std::string proto;       // (Landroid/os/Bundle;)V
        std::string source_file; // DEX-declared source (may be empty)
        uint32_t caller_pc = 0;  // PC of the invoke in the CALLER frame
    };

    // S18 R2-1: a LOADING-stage failure row in the SAME JSONL schema.
    // kind=LOAD_STAGE_FAIL, origin_tag=the boot stage name (load_apk /
    // parse_dex / ... — the S125 BOOT-ORDER backbone), message=the stage's
    // error detail (carried verbatim from the runtime's set_error),
    // dex_path=the failing DEX entry when the stage is DEX-shaped (empty
    // otherwise — never a fabricated artifact). class/method/pc stay
    // empty/0: no DEX execution exists at a loading failure, and the row
    // says so instead of inventing a Java exception identity.
    void stage_event(const std::string& stage, const std::string& detail,
                     const std::string& dex_artifact = std::string()) {
        if (!enabled_) return;
        std::lock_guard<std::mutex> lk(mu_);
        counters_["LOAD_STAGE_FAIL"]++;
        if (events_.size() >= kMaxEvents) {
            dropped_++;
            return;
        }
        Event e;
        e.seq = ++seq_;
        e.kind = "LOAD_STAGE_FAIL";
        e.origin_tag = stage;
        e.message = detail;
        e.dex_path = dex_artifact;
        events_.push_back(std::move(e));
    }

    // kind: SYNTH_DEFERRED | SYNTH_DIRECT | ATHROW | PROPAGATE
    void event(const std::string& kind,
               const std::string& exception_class,
               const std::string& message,
               const std::string& origin_tag,
               const std::string& cls, const std::string& method,
               const std::string& proto, uint32_t pc,
               bool handler_found, const std::string& handler_desc,
               const std::string& dex_path,
               const std::vector<FrameSnapshot>& stack) {
        if (!enabled_) return;
        std::lock_guard<std::mutex> lk(mu_);
        counters_[kind]++;
        if (events_.size() >= kMaxEvents) {
            dropped_++;
            return;
        }
        Event e;
        e.seq = ++seq_;
        e.kind = kind;
        e.exception_class = exception_class;
        e.message = message;
        e.origin_tag = origin_tag;
        e.cls = cls;
        e.method = method;
        e.proto = proto;
        e.pc = pc;
        e.handler_found = handler_found;
        e.handler_desc = handler_desc;
        e.dex_path = dex_path;
        e.stack = stack;
        events_.push_back(std::move(e));
    }

    // Bind the output to the run's output directory (run-mode finalize).
    void set_output(const std::string& path) {
        std::lock_guard<std::mutex> lk(mu_);
        out_path_ = path;
    }

    // Flush JSONL to the env path (called at exit; safe to call twice).
    void flush() {
        std::lock_guard<std::mutex> lk(mu_);
        if (!enabled_ || flushed_) return;
        flushed_ = true;
        std::ofstream out(out_path_, std::ios::trunc);
        for (const auto& e : events_) {
            out << "{\"seq\":" << e.seq
                << ",\"kind\":\"" << json_escape(e.kind) << "\""
                << ",\"exception_class\":\"" << json_escape(e.exception_class) << "\""
                << ",\"message\":\"" << json_escape(e.message) << "\""
                << ",\"origin_tag\":\"" << json_escape(e.origin_tag) << "\""
                << ",\"class\":\"" << json_escape(e.cls) << "\""
                << ",\"method\":\"" << json_escape(e.method) << "\""
                << ",\"method_descriptor\":\"" << json_escape(e.proto) << "\""
                << ",\"pc\":" << e.pc
                << ",\"handler_found\":" << (e.handler_found ? "true" : "false")
                << ",\"handler_desc\":\"" << json_escape(e.handler_desc) << "\""
                << ",\"dex_path\":\"" << json_escape(e.dex_path) << "\""
                << ",\"call_stack\":[";
            for (size_t i = 0; i < e.stack.size(); ++i) {
                const auto& f = e.stack[i];
                out << (i ? "," : "")
                    << "{\"class\":\"" << json_escape(f.cls) << "\""
                    << ",\"method\":\"" << json_escape(f.method) << "\""
                    << ",\"descriptor\":\"" << json_escape(f.proto) << "\""
                    << ",\"source_file\":\"" << json_escape(f.source_file) << "\""
                    << ",\"caller_pc\":" << f.caller_pc << "}";
            }
            out << "]}\n";
        }
        out << "{\"summary\":{\"kinds\":{";
        bool first = true;
        for (const auto& [k, v] : counters_) {
            if (!first) out << ",";
            out << "\"" << json_escape(k) << "\":" << v;
            first = false;
        }
        out << "},\"events\":" << events_.size()
            << ",\"dropped\":" << dropped_ << "}}\n";
    }

    ~ExecutionFailureTrace() { flush(); }

private:
    ExecutionFailureTrace() = default;
    struct Event {
        uint64_t seq = 0;
        std::string kind, exception_class, message, origin_tag;
        std::string cls, method, proto, handler_desc, dex_path;
        uint32_t pc = 0;
        bool handler_found = false;
        std::vector<FrameSnapshot> stack;
    };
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
    static constexpr size_t kMaxEvents = 2000;
    std::mutex mu_;
    bool enabled_ = false;
    bool flushed_ = false;
    uint64_t seq_ = 0;
    size_t dropped_ = 0;
    std::string out_path_;
    std::vector<Event> events_;
    std::map<std::string, size_t> counters_;
};

} // namespace diagnostics
} // namespace miniandroid

#endif // MINIANDROID_EXECUTION_FAILURE_TRACE_H
