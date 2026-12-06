// m3_laneb_index_bound_law_test — MASTER MISSION 5 PHASE 2 hostile-input law
// for DalvikExecutionEngine::method_resolve_entry (the LANE-B bound law,
// commit 2f83a71a2 + the buffer-fit hardening).
//
// Contract being pinned: the per-dex method-resolve cache capacity = the
// DEX header's method_ids_size, FURTHER bounded by the table actually
// fitting inside the raw DEX bytes. Every hostile index must answer the
// static "<unknown>" sentinel through the public resolvers — never throw,
// never abort, never grow the cache into the allocation ceiling.
//
// The allocation ceiling is REAL: main() sets RLIMIT_AS to ~1.5 GB before
// any hostile call. The pre-fix defect (per.resize(2^32) ≈ 430 GB) cannot
// hide inside this process — it would throw bad_alloc or abort, both of
// which fail the test. A clean exit alone is NOT the assertion; the
// sentinel + ceiling survival together are.
#include "../src/dex/dalvik_engine_impl.h"
#include "../src/dex/dex_parser.h"

#include <sys/resource.h>

#include <cstdint>
#include <cstring>
#include <iostream>
#include <limits>
#include <stdexcept>
#include <vector>

using miniandroid::dalvik::DalvikExecutionEngine;

static int g_pass = 0, g_fail = 0;
static void record(const std::string& name, bool passed,
                   const std::string& detail = "") {
    std::cout << (passed ? "  PASS  " : "  FAIL  ") << name;
    if (!detail.empty()) std::cout << " — " << detail;
    std::cout << "\n";
    if (passed) ++g_pass; else ++g_fail;
}

// A minimal DEX raw whose header honestly describes a 4-entry method-id
// table stored at offset 1024 (all ids zero — name resolution may return
// an empty string; the LAW under test is boundedness, not names).
static std::vector<uint8_t> make_valid_dex() {
    std::vector<uint8_t> raw(4096, 0);
    miniandroid::dex::DexHeader h;
    std::memset(&h, 0, sizeof(h));
    std::memcpy(h.magic, "dex\n035\0", 8);
    h.method_ids_size = 4;
    h.method_ids_off = 1024;
    std::memcpy(raw.data(), &h, sizeof(h));
    return raw;
}

// A corrupt DEX: the header CLAIMS a 2^31-entry method table that cannot
// fit the 200-byte raw. Pre-hardening, any index < 2^31 resized the cache
// into hundreds of GB.
static std::vector<uint8_t> make_insane_dex() {
    std::vector<uint8_t> raw(200, 0);
    miniandroid::dex::DexHeader h;
    std::memset(&h, 0, sizeof(h));
    std::memcpy(h.magic, "dex\n035\0", 8);
    h.method_ids_size = 0x7FFFFFFFu;
    h.method_ids_off = 64;
    std::memcpy(raw.data(), &h, sizeof(h));
    return raw;
}

static const std::string kSentinel = "<unknown>";

int main() {
    // The allocation ceiling — the hostile calls must survive it.
    rlimit rl;
    rl.rlim_cur = 1500ULL * 1024 * 1024;
    rl.rlim_max = 1500ULL * 1024 * 1024;
    setrlimit(RLIMIT_AS, &rl);

    std::cout << "== m3_laneb_index_bound_law ==\n";

    try {
        // 1: valid first index resolves without exception (no sentinel).
        {
            DalvikExecutionEngine engine;
            std::vector<std::vector<uint8_t>> dexes;
            dexes.push_back(make_valid_dex());
            engine.set_per_dex_raw_data(std::move(dexes));
            const std::string n = engine.resolve_method_name_for_dex(0, 0);
            record("valid_first_index_no_sentinel", n != kSentinel,
                   "name='" + n + "'");
        }
        // 2: valid last index (size-1) — inside the fitted table.
        {
            DalvikExecutionEngine engine;
            std::vector<std::vector<uint8_t>> dexes;
            dexes.push_back(make_valid_dex());
            engine.set_per_dex_raw_data(std::move(dexes));
            const std::string n = engine.resolve_method_name_for_dex(3, 0);
            record("valid_last_index_no_sentinel", n != kSentinel,
                   "name='" + n + "'");
        }
        // 3: idx == table size → sentinel.
        {
            DalvikExecutionEngine engine;
            std::vector<std::vector<uint8_t>> dexes;
            dexes.push_back(make_valid_dex());
            engine.set_per_dex_raw_data(std::move(dexes));
            record("idx_at_size_sentinel",
                   engine.resolve_method_name_for_dex(4, 0) == kSentinel);
        }
        // 4: idx = -1 as uint32 (the LIVE trigger the font chain hit).
        {
            DalvikExecutionEngine engine;
            std::vector<std::vector<uint8_t>> dexes;
            dexes.push_back(make_valid_dex());
            engine.set_per_dex_raw_data(std::move(dexes));
            record("idx_minus_one_sentinel",
                   engine.resolve_method_name_for_dex(0xFFFFFFFFu, 0) ==
                       kSentinel);
        }
        // 5: INT32_MAX.
        {
            DalvikExecutionEngine engine;
            std::vector<std::vector<uint8_t>> dexes;
            dexes.push_back(make_valid_dex());
            engine.set_per_dex_raw_data(std::move(dexes));
            record("idx_int_max_sentinel",
                   engine.resolve_method_name_for_dex(
                       static_cast<uint32_t>(std::numeric_limits<int32_t>::max()),
                       0) == kSentinel);
        }
        // 6: UINT32_MAX.
        {
            DalvikExecutionEngine engine;
            std::vector<std::vector<uint8_t>> dexes;
            dexes.push_back(make_valid_dex());
            engine.set_per_dex_raw_data(std::move(dexes));
            record("idx_uint_max_sentinel",
                   engine.resolve_method_name_for_dex(0xFFFFFFFFu, 0) ==
                       kSentinel);
        }
        // 7: dex_index beyond the loaded set → sentinel (incl. the
        // dex_cap==0 empty case).
        {
            DalvikExecutionEngine engine;
            std::vector<std::vector<uint8_t>> dexes;
            dexes.push_back(make_valid_dex());
            engine.set_per_dex_raw_data(std::move(dexes));
            record("dex_index_out_of_range_sentinel",
                   engine.resolve_method_name_for_dex(0, 7) == kSentinel);
        }
        {
            DalvikExecutionEngine engine;  // no dex loaded at all
            record("empty_dex_sentinel",
                   engine.resolve_method_name_for_dex(0, 0) == kSentinel);
        }
        // 8: corrupt header — insane method_ids_size with a tiny raw →
        // sentinel for an index that PASSES the (insane) claimed size.
        {
            DalvikExecutionEngine engine;
            std::vector<std::vector<uint8_t>> dexes;
            dexes.push_back(make_insane_dex());
            engine.set_per_dex_raw_data(std::move(dexes));
            record("corrupt_header_insane_size_sentinel",
                   engine.resolve_method_name_for_dex(100, 0) == kSentinel);
        }
        // 9: raw smaller than a DexHeader → sentinel.
        {
            DalvikExecutionEngine engine;
            std::vector<std::vector<uint8_t>> dexes;
            dexes.push_back(std::vector<uint8_t>(16, 0));
            engine.set_per_dex_raw_data(std::move(dexes));
            record("truncated_header_sentinel",
                   engine.resolve_method_name_for_dex(0, 0) == kSentinel);
        }
        // 10: repeated + alternating hostile traffic stays sentinel under
        // the ceiling (no growth accumulation, no throw).
        {
            DalvikExecutionEngine engine;
            std::vector<std::vector<uint8_t>> dexes;
            dexes.push_back(make_valid_dex());
            engine.set_per_dex_raw_data(std::move(dexes));
            bool ok = true;
            for (int i = 0; i < 1000; ++i) {
                const uint32_t bad[] = {0xFFFFFFFFu, 4u, 5u, 0x7FFFFFFFu};
                if (engine.resolve_method_name_for_dex(bad[i % 4], 0) !=
                    kSentinel)
                    ok = false;
                (void)engine.resolve_method_name_for_dex(
                    static_cast<uint32_t>(i % 4), 0);  // valid alternation
            }
            record("alternating_hostile_traffic_bounded", ok);
        }
    } catch (const std::exception& e) {
        record("no_exception_under_ceiling", false, e.what());
    } catch (...) {
        record("no_exception_under_ceiling", false, "non-standard throw");
    }

    std::cout << "  summary: " << g_pass << " pass / " << g_fail
              << " fail\n";
    return g_fail == 0 ? 0 : 1;
}
