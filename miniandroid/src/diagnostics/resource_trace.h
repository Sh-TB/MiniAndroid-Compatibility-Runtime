// S16 (§4.4/§5) — RESOURCE REQUEST LIFECYCLE TRACE (header-only), v2 (S16-F).
//
// The correlated request instrument: every resource request gets an ID
// and every pipeline stage appends an event for THAT id, so a real APK's
// resource load can be followed end-to-end: request → resolution → APK
// entry → bytes → decode → object → consumer → layout/draw → frame —
// including the FIRST CONFIRMED FAILURE boundary (§5.1) and, since v2,
// the precise CONSUMER semantics (S16-F Gate 3 — an allocated Bitmap is
// OBJECT_CREATED, NOT a consumer; CONSUMER_ASSIGNED fires when a real
// View/Drawable receives the object; DRAW_REACHED when the view paints;
// FRAME_PRESENTED when the composed frame reaches the presentation
// boundary; a decode alone is never reported as "displayed").
//
// STAGE VOCABULARY (S16-F; see scripts/resource_rca.py for the reader):
//   REQUEST, RESOLVE, LAYER_RESOLVE, ENTRY, READ, DECODE_START,
//   DECODE_OK, DECODE_FAIL, OBJECT_CREATED, CONSUMER_ASSIGNED,
//   LAYOUT_REACHED, DRAW_REACHED, FRAME_PRESENTED,
//   FONT_PARSE_OK, FONT_PARSE_FAIL  (font family: FT result)
// Stages NOT emitted for a request are interpreted by the reader with the
// negative-evidence law (§5.3): NOT_REACHED when a later stage of the same
// request was OBSERVED, else NOT_INSTRUMENTED for that family.
//
// Reliability (S16-F Gate 4D):
//   * env-gated: MINIANDROID_RESOURCE_TRACE=<out.jsonl> (or "1" — the run
//     mode binds the real path via set_output) — zero cost when unset.
//   * bounded ring (kMaxEvents = 4000) + a 256-slot FAILURE RESERVE:
//     under pressure, success events are dropped first; failure events
//     stay evidential (counters keep true totals either way).
//   * one mutex serializes appends (cross-thread ordering = seq order).
//   * request ids are monotonic and unique per process (next_request()).
//   * JSONL strings are properly escaped (quotes/backslashes/control).
//   * flush() is idempotent and crash-tolerant (truncating write of
//     complete lines; the summary line carries events/dropped/requests).
#ifndef MINIANDROID_RESOURCE_TRACE_H
#define MINIANDROID_RESOURCE_TRACE_H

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

    // S18 F-1 (the S17-recorded hygiene family): --trace-live sets this
    // path-valued env to the placeholder "1"; an early-failed run never
    // reaches the finalize-stage set_output, so the destructor flush
    // writes a literal file named "1" in the CWD. Rebind EARLY — only the
    // placeholder/empty binding is replaced; an operator-supplied real
    // path (and the finalize rebind) keep their existing semantics.
    void rebind_placeholder(const std::string& real_path) {
        std::lock_guard<std::mutex> lk(mu_);
        if (out_path_ == "1" || out_path_.empty()) out_path_ = real_path;
    }

    bool enabled() const { return enabled_; }

    uint64_t next_request() {
        std::lock_guard<std::mutex> lk(mu_);
        return ++next_id_;
    }

    // Correlated REQUEST event for a fresh request id (family: image,
    // font, drawable, icon — carried for the report generator).
    uint64_t request(const std::string& family, const std::string& detail,
                     const std::string& resid = "",
                     const std::string& path = "") {
        const uint64_t id = next_request();
        stage(id, "REQUEST", detail, true, resid, path, family);
        return id;
    }

    // One pipeline event for a request id. Cheap no-op when disabled.
    void stage(uint64_t id, const std::string& stage_name,
               const std::string& detail, bool ok = true,
               const std::string& resid = "", const std::string& path = "",
               const std::string& family = "") {
        if (!enabled_) return;
        std::lock_guard<std::mutex> lk(mu_);
        counters_[stage_name]++;
        // Failure-reserve law: failure events may always append (up to the
        // absolute cap); success events stop kFailReserve slots early so
        // critical failure evidence survives buffer pressure.
        const size_t cap = ok ? kMaxEvents - kFailReserve : kMaxEvents;
        if (events_.size() >= cap) {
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
        e.family = family;
        events_.push_back(std::move(e));
    }

    // ── S16-F Gate 3/4A: the consumer → frame correlation surface ──────
    // DRAW_REACHED registers the request as drawn-in-the-current-frame;
    // frame_presented() closes the loop at the presentation boundary.
    // If the frame evidence point is never reached, the requests stay
    // open — the reader reports them NOT_REACHED at the FRAME stage.
    void note_drawn(uint64_t id) {
        if (!enabled_) return;
        std::lock_guard<std::mutex> lk(mu_);
        drawn_pending_.push_back(id);
    }

    // Called at the renderer's presentation boundary (the frame copy-back
    // with its non-white pixel count). Emits one FRAME_PRESENTED per
    // drawn-but-unpresented request id (bounded), then clears the set —
    // correlation is exact for the FIRST kFrameCorrelateMax requests.
    void frame_presented(long non_white_pixels, long total_pixels,
                         const std::string& frame_kind = "walk") {
        if (!enabled_) return;
        std::lock_guard<std::mutex> lk(mu_);
        frame_seq_++;
        size_t n = 0;
        for (uint64_t id : drawn_pending_) {
            if (n >= kFrameCorrelateMax) break;
            counters_["FRAME_PRESENTED"]++;
            if (events_.size() < kMaxEvents) {
                Event e;
                e.seq = ++seq_;
                e.id = id;
                e.stage = "FRAME_PRESENTED";
                e.detail = "frame#" + std::to_string(frame_seq_) + " " +
                           frame_kind + " non_white=" +
                           std::to_string(non_white_pixels) + "/" +
                           std::to_string(total_pixels);
                e.ok = true;
                events_.push_back(std::move(e));
            }
            n++;
        }
        if (drawn_pending_.size() > kFrameCorrelateMax)
            frame_uncorrelated_ += drawn_pending_.size() - kFrameCorrelateMax;
        drawn_pending_.clear();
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
                << ",\"stage\":\"" << json_escape(e.stage) << "\""
                << ",\"family\":\"" << json_escape(e.family) << "\""
                << ",\"resid\":\"" << json_escape(e.resid) << "\""
                << ",\"path\":\"" << json_escape(e.path) << "\""
                << ",\"ok\":" << (e.ok ? "true" : "false")
                << ",\"detail\":\"" << json_escape(e.detail) << "\"}\n";
        }
        out << "{\"summary\":{\"stages\":{";
        bool first = true;
        for (const auto& [k, v] : counters_) {
            if (!first) out << ",";
            out << "\"" << json_escape(k) << "\":" << v;
            first = false;
        }
        out << "},\"events\":" << events_.size()
            << ",\"dropped\":" << dropped_
            << ",\"requests\":" << next_id_
            << ",\"frame_seq\":" << frame_seq_
            << ",\"frame_uncorrelated\":" << frame_uncorrelated_
            << "}}\n";
    }

    ~ResourceTrace() { flush(); }

private:
    ResourceTrace() = default;
    struct Event {
        uint64_t seq = 0, id = 0;
        std::string stage, resid, path, detail, family;
        bool ok = true;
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
    static constexpr size_t kMaxEvents = 4000;
    static constexpr size_t kFailReserve = 256;       // failure-evidence reserve
    static constexpr size_t kFrameCorrelateMax = 32;  // per-frame correlation cap
    std::mutex mu_;
    bool enabled_ = false;
    bool flushed_ = false;
    uint64_t seq_ = 0;
    uint64_t next_id_ = 0;
    size_t dropped_ = 0;
    uint64_t frame_seq_ = 0;
    uint64_t frame_uncorrelated_ = 0;
    std::string out_path_;
    std::vector<Event> events_;
    std::vector<uint64_t> drawn_pending_;
    std::map<std::string, size_t> counters_;
};

} // namespace diagnostics
} // namespace miniandroid

#endif // MINIANDROID_RESOURCE_TRACE_H
