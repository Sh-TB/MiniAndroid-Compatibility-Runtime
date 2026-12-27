// IAPK CAMPAIGN — file-IO provenance instrument (header-only).
//
// Records the runtime's file operations with provenance (op / path /
// result / caller / subsystem) so installed-app runs can prove WHERE the
// app's bytes actually go and come from:
//
//   OPEN READ WRITE STAT LIST EXISTS MKDIR CREATE DELETE RENAME
//
// Env-gated: MINIANDROID_FILE_IO=<out.jsonl> enables it. Bounded by law
// (max 4000 events — focused trace, not a firehose; counters always keep
// the totals). Zero cost when unset (one bool check).
//
// Output JSONL, one record per op:
//   {"seq":N,"op":"OPEN","path":"...","result":"SUCCESS"|"FAILURE",
//    "subsystem":"...","caller":"Class.method","package":"..."}
// plus a final summary line {"summary":{op:count,...},"failures":N,...}
#ifndef MINIANDROID_FILE_IO_TRACE_H
#define MINIANDROID_FILE_IO_TRACE_H

#include <cstdlib>
#include <fstream>
#include <map>
#include <mutex>
#include <string>
#include <vector>

namespace miniandroid {
namespace diagnostics {

class FileIoTrace {
public:
    static FileIoTrace& instance() {
        static FileIoTrace inst;
        return inst;
    }

    // Reads MINIANDROID_FILE_IO=<out.jsonl>.
    void begin() {
        const char* p = std::getenv("MINIANDROID_FILE_IO");
        if (p && *p) {
            std::lock_guard<std::mutex> lk(mu_);
            enabled_ = true;
            out_path_ = p;
        }
    }

    // S18 F-1 (the S17-recorded hygiene family): --trace-live sets this
    // path-valued env to the placeholder "1" — finalize then writes to a
    // literal file named "1" in the CWD. Rebind to the run's output
    // directory EARLY; only the placeholder/empty binding is replaced, an
    // operator-supplied real path always wins.
    void rebind_placeholder(const std::string& real_path) {
        std::lock_guard<std::mutex> lk(mu_);
        if (out_path_ == "1" || out_path_.empty()) out_path_ = real_path;
    }

    bool enabled() const {
        return enabled_;
    }

    // One record per traced file operation. Cheap no-op when disabled.
    void record(const std::string& op, const std::string& path, bool ok,
                const std::string& subsystem, const std::string& caller) {
        if (!enabled_) return;
        std::lock_guard<std::mutex> lk(mu_);
        counters_[op]++;
        total_ops_++;
        if (!ok) failures_++;
        if (events_.size() >= kMaxEvents) {
            dropped_++;
            return;
        }
        events_.push_back({seq_++, op, path, ok, subsystem, caller});
    }

    // Write the JSONL trace + summary. Safe to call multiple times.
    // M70 (#599 P0 observability): the first finalize no longer DISABLES
    // the trace. The old one-shot law (`enabled_ = false` after the first
    // write) silently dropped every record made AFTER the early
    // stage_capture_output pass — on a --frames run the whole frame-sequence
    // stage (the GatherThread deliveries: the NOTIFY/CANCEL/store rows of
    // #599's G1 surface) recorded into a disabled trace and never reached
    // file_io_trace.jsonl. New law: finalize flushes the events accumulated
    // since the previous write (first call truncates, later calls append)
    // and stays enabled; the final-pass finalize (after the interaction
    // stages) therefore captures the late rows. Each write appends its own
    // cumulative summary line — a JSONL reader consuming the op rows is
    // unaffected; a summary consumer reads the LAST line.
    void finalize(const std::string& running_package) {
        if (!enabled_) return;
        std::lock_guard<std::mutex> lk(mu_);
        std::ofstream f(out_path_, finalized_once_ ? std::ios::app
                                                   : std::ios::binary);
        if (f) {
            for (const auto& e : events_) {
                f << "{\"seq\":" << e.seq
                  << ",\"op\":\"" << e.op
                  << "\",\"path\":\"" << json_escape(e.path)
                  << "\",\"result\":\"" << (e.ok ? "SUCCESS" : "FAILURE")
                  << "\",\"subsystem\":\"" << json_escape(e.subsystem)
                  << "\",\"caller\":\"" << json_escape(e.caller)
                  << "\",\"package\":\"" << json_escape(running_package)
                  << "\"}\n";
            }
            f << "{\"summary\":{\"total_ops\":" << total_ops_
              << ",\"failures\":" << failures_
              << ",\"events_emitted\":" << events_.size()
              << ",\"events_dropped\":" << dropped_
              << ",\"package\":\"" << json_escape(running_package) << "\"";
            for (const auto& [op, n] : counters_)
                f << ",\"" << op << "\":" << n;
            f << "}}\n";
        }
        finalized_once_ = true;  // M70: stay ENABLED — late rows append
        events_.clear();
    }

    size_t total_ops() const { return total_ops_; }

private:
    bool finalized_once_ = false;  // M70: first finalize truncates, later append
    struct Event {
        uint64_t seq;
        std::string op;
        std::string path;
        bool ok;
        std::string subsystem;
        std::string caller;
    };

    static std::string json_escape(const std::string& s) {
        std::string out;
        for (char c : s) {
            switch (c) {
                case '"': out += "\\\""; break;
                case '\\': out += "\\\\"; break;
                case '\n': out += "\\n"; break;
                case '\r': out += "\\r"; break;
                case '\t': out += "\\t"; break;
                default:
                    if (static_cast<unsigned char>(c) < 0x20) {
                        char b[8]; snprintf(b, sizeof(b), "\\u%04x", c);
                        out += b;
                    } else out += c;
            }
        }
        return out;
    }

    static constexpr size_t kMaxEvents = 4000;

    std::mutex mu_;
    bool enabled_ = false;
    std::string out_path_;
    std::vector<Event> events_;
    std::map<std::string, size_t> counters_;
    uint64_t seq_ = 0;
    uint64_t total_ops_ = 0;
    uint64_t failures_ = 0;
    uint64_t dropped_ = 0;
};

}  // namespace diagnostics
}  // namespace miniandroid

#endif  // MINIANDROID_FILE_IO_TRACE_H
