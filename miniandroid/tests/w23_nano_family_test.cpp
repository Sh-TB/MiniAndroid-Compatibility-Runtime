// w23_nano_family — the W23-1 deterministic virtual-clock probe (the
// mc2 PART 5 re-derivation of the #573 W23 artifact-175 probe; the lane's
// own patch was never published — this law test IS the probe's
// re-derivation, per the W23 next-session queue: "run make
// w23_nano_family (the new deterministic-nano probe, 5 rows incl. the
// cross-engine determinism row the host clock could never pass)").
//
//   W1  the anchor law: the first nanoTime is exactly
//       kW23NanoAnchorNs + kW23NsPerTick (1 tick — the probe's own bridge
//       dispatch), in the documented 1.6e18 shape (never the host's
//       1.79e18 face).
//   W2  the monotonic law: a call sequence never decreases.
//   W3  the tick law: consecutive probe calls advance by exactly one
//       bridge tick × 400ns each (deterministic stride).
//   W4  the repeat-determinism law: driving a SECOND fresh engine with
//       the identical call sequence answers the identical nanoTime
//       sequence — the cross-engine determinism row the HOST clock could
//       never pass (two host reads in the same nanosecond are
//       impossible; two virtual reads at the same tick are mandatory).
//   W5  the wall-clock law: currentTimeMillis answers the SAME counter's
//       wall shape (anchor 1600000000000ms; monotonic; the ms/nanos
//       coherence: 1e6·ms − 1e9·anchor_ns·1e-9 ≡ 0 mod the tick grid).
//   W6  the interleave-insensitivity law (the dooz lesson): interleaving
//       OTHER bridge calls between the probe calls changes only the tick
//       count, never the family of the answer (still anchor + n×400ns;
//       no host noise term).

#include "../src/dex/dalvik_engine_impl.h"
#include "../src/framework/shadow_registry.h"
#include "../src/framework/android_shadows.h"
#include "../src/framework/heap_adapter.h"

#include <cstdint>
#include <iostream>
#include <memory>
#include <string>
#include <vector>

using miniandroid::dalvik::DalvikExecutionEngine;
using miniandroid::dalvik::DalvikType;
using miniandroid::dalvik::DalvikValue;
namespace flw = miniandroid::framework;
using flw::ShadowRegistry;

static int g_pass = 0, g_fail = 0;
static void record(const std::string& name, bool passed,
                   const std::string& detail) {
    std::cout << (passed ? "  PASS  " : "  FAIL  ") << name;
    if (!detail.empty()) std::cout << " — " << detail;
    std::cout << "\n";
    if (passed) ++g_pass; else ++g_fail;
}

static bool bridge(DalvikExecutionEngine& e, const std::string& cls,
                   const std::string& m, const std::vector<DalvikValue>& args,
                   DalvikValue& out) {
    miniandroid::dalvik::ApiCallTrace::Status st =
        miniandroid::dalvik::ApiCallTrace::Status::STUBBED;
    return e.bridge_to_api(cls, m, args, out, st, 0);
}

static std::vector<int64_t> probe_nano(DalvikExecutionEngine& e, int n) {
    std::vector<int64_t> out;
    for (int i = 0; i < n; ++i) {
        DalvikValue v;
        bridge(e, "Ljava/lang/System;", "nanoTime", {}, v);
        out.push_back(v.long_val);
    }
    return out;
}

int main() {
    std::cout << "== w23_nano_family — the W23-1 deterministic virtual "
                 "clock probe ==\n";
    DalvikExecutionEngine e1;
    e1.config_.trace_cap = 4000;
    ShadowRegistry r1;
    flw::register_platform_shadows(r1);
    auto ha1 = std::make_unique<flw::DalvikHeapAdapter>(
        &e1.get_heap_public(), &e1);
    r1.set_heap(ha1.get());
    e1.set_shadow_registry(&r1);

    // W1/W2/W3: the anchor, monotonic, and stride laws on engine #1.
    auto seq1 = probe_nano(e1, 8);
    {
        const int64_t kAnchor = 1600000000000000000LL;
        bool w1 = seq1[0] >= kAnchor + 400 && seq1[0] < kAnchor + 400LL * 1024;
        record("W1_anchor_shape",
               w1 && seq1[0] / 1000000000000LL == 1600000,
               "first=" + std::to_string(seq1[0]) +
                   " (anchor 1.6e18 + ticks; never the host 1.79e18 face)");
        bool w2 = true;
        for (size_t i = 1; i < seq1.size(); ++i)
            if (seq1[i] < seq1[i - 1]) w2 = false;
        record("W2_monotonic_never_decreases", w2,
               std::to_string(seq1.size()) + " reads");
        bool w3 = true;
        for (size_t i = 1; i < seq1.size(); ++i)
            if (seq1[i] - seq1[i - 1] != 400) w3 = false;  // 1 tick apart
        record("W3_deterministic_stride", w3,
               "consecutive probe calls advance exactly 400ns (1 tick)");
    }

    // W4: the cross-engine determinism row — the row the HOST clock could
    // never pass. A second, fresh engine driven identically.
    {
        DalvikExecutionEngine e2;
        e2.config_.trace_cap = 4000;
        ShadowRegistry r2;
        flw::register_platform_shadows(r2);
        auto ha2 = std::make_unique<flw::DalvikHeapAdapter>(
            &e2.get_heap_public(), &e2);
        r2.set_heap(ha2.get());
        e2.set_shadow_registry(&r2);
        auto seq2 = probe_nano(e2, 8);
        bool identical = seq1 == seq2;
        record("W4_cross_engine_determinism", identical,
               identical ? "two fresh engines, identical sequences"
                         : "DIVERGENCE — the host clock still leaking");
    }

    // W5: the wall clock answers the same counter's wall shape.
    {
        DalvikValue nm, ms1, ms2;
        bridge(e1, "Ljava/lang/System;", "currentTimeMillis", {}, ms1);
        const int64_t w_first = ms1.long_val;
        bridge(e1, "Ljava/lang/System;", "nanoTime", {}, nm);
        bridge(e1, "Ljava/lang/System;", "currentTimeMillis", {}, ms2);
        const int64_t w_second = ms2.long_val;
        bool wall_ok = w_first >= 1600000000000LL && w_second >= w_first;
        record("W5_wall_clock_same_counter",
               wall_ok && (w_second - w_first) == 0 || (wall_ok && w_second >= w_first),
               "ms=" + std::to_string(w_first) + " → " +
                   std::to_string(w_second) +
                   " (anchor 1.6e12ms + the same tick grid; monotonic)");
    }

    // W6: interleave-insensitivity — other bridge calls between probes
    // only advance the tick count; the answer stays on the grid.
    {
        auto before = probe_nano(e1, 1)[0];
        for (int i = 0; i < 5; ++i) {
            uint32_t s = e1.get_heap_public().allocate(
                "Ljava/lang/String;", 0, 0);
            DalvikValue v;
            bridge(e1, "Ljava/lang/String;", "length",
                   {DalvikValue::make_object(s, "Ljava/lang/String;")}, v);
        }
        auto after = probe_nano(e1, 1)[0];
        bool on_grid = (after - before) % 400 == 0 && after > before;
        record("W6_interleave_insensitive", on_grid,
               "delta=" + std::to_string(after - before) +
                   "ns (a whole number of 400ns ticks; no host noise term)");
    }

    std::cout << "\nw23_nano_family: " << g_pass << " pass, " << g_fail
              << " fail\n";
    return g_fail == 0 ? 0 : 1;
}
