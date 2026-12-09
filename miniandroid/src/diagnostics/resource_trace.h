// S16 (§4.4/§5) — RESOURCE REQUEST LIFECYCLE TRACE (header-only).
//
// The correlated request instrument: every resource request gets an ID
// and every pipeline stage appends an event for THAT id, so a real APK's
// resource load can be followed end-to-end: request → resolution → APK
// entry → bytes → decode → consumer → rendering outcome — including the
// FIRST CONFIRMED FAILURE boundary (the §5.1 first-failure analysis).
//
// Env-gated: MINIANDROID_RESOURCE_TRACE=<out.jsonl> enables it. Bounded
// (max 4000 events; counters keep totals). Zero cost when unset.
//
// Event: {"seq":N,"id":<request>,"stage":"REQUEST|RESOLVE|ENTRY|READ|
//         DECODE_START|DECODE_OK|DECODE_FAIL|CONSUMER|FRAME",
//         "resid":"0x...","path":"...","detail":"...","ok":bool}
#ifndef MINIANDROID_RESOURCE_TRACE_H
#define MINIANDROID_RESOURCE_TRACE_H

#include <cstdint>
#include <cstdlib>
#include <fstream>
#include <map>
#include <mutex>
#include <string>
#include <vector>

namespace miniandroid {
namespace diagnostics {

class ResourceTrace {
public:
    static ResourceTrace& instance() {
        static ResourceTrace inst;
        return inst;
    }

    void begin() {
        const char* p = std::getenv("MINIANDROID_RESOURCE_TRACE");
        if (p && *p) {
            std::lock_guard<std::mutex> lk(mu_);
            enabled_ = true;
            out_path_ = p;
        }
    }

    bool enabled() const { return enabled_; }

    uint64_t next_request() {
        std::lock_guard<std::mutex> lk(mu_);
        return ++next_id_;
    }

    // One pipeline event for a request id. Cheap no-op when disabled.
    void stage(uint64_t id, const std::string& stage_name,
               const std::string& detail, bool ok = true,
               const std::string& resid = "", const std::string& path = "") {
        if (!enabled_) return;
        std::lock_guard<std::mutex> lk(mu_);
        counters_[stage_name]++;
        if (events_.size() >= kMaxEvents) {
            dropped_++;
            return;
        }
        Event e;
        e.seq = ++seq_;
        e.id = id;
        e.stage = stage_name;
        e.resid = resid;
        e.path = path;
        e.detail = detail;
        e.ok = ok;
        events_.push_back(e);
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
                << ",\"id\":" << e.id
                << ",\"stage\":\"" << e.stage << "\""
                << ",\"resid\":\"" << e.resid << "\""
                << ",\"path\":\"" << e.path << "\""
                << ",\"ok\":" << (e.ok ? "true" : "false")
                << ",\"detail\":\"" << e.detail << "\"}\n";
        }
        out << "{\"summary\":{\"stages\":{";
        bool first = true;
        for (const auto& [k, v] : counters_) {
            if (!first) out << ",";
            out << "\"" << k << "\":" << v;
            first = false;
        }
        out << "},\"events\":" << events_.size()
            << ",\"dropped\":" << dropped_ << ",\"requests\":" << next_id_
            << "}}\n";
    }

    ~ResourceTrace() { flush(); }

private:
    ResourceTrace() = default;
    struct Event {
        uint64_t seq = 0, id = 0;
        std::string stage, resid, path, detail;
        bool ok = true;
    };
    static constexpr size_t kMaxEvents = 4000;
    std::mutex mu_;
    bool enabled_ = false;
    bool flushed_ = false;
    uint64_t seq_ = 0;
    uint64_t next_id_ = 0;
    size_t dropped_ = 0;
    std::string out_path_;
    std::vector<Event> events_;
    std::map<std::string, size_t> counters_;
};

} // namespace diagnostics
} // namespace miniandroid

#endif // MINIANDROID_RESOURCE_TRACE_H
