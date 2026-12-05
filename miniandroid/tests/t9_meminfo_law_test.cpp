// ────────────────────────────────────────────────────────────────────────────
// t9_meminfo_law_test.cpp — F-NEW-814 (S12 recovery, self-implemented).
// Pins the ONE deterministic meminfo authority (src/dex/meminfo_law.h):
//   * tick formula agreement with the original f752 inline copy (the pins
//     that corpus faces depend on must not move)
//   * byte conversions (kB → bytes, ×1024)
//   * threshold identity + lowMemory decision boundary
//   * tick monotonicity (polls evolve exactly like the snapshot law)
// ────────────────────────────────────────────────────────────────────────────
#include "dex/meminfo_law.h"

#include <cstdio>

static int g_pass = 0;
static int g_fail = 0;

#define LAW(cond, num, name)                                           \
    do {                                                               \
        if (cond) { ++g_pass; }                                        \
        else { ++g_fail;                                               \
            std::printf("  LAW %02d FAIL: %s\n", (num), (name)); }     \
    } while (0)

using namespace miniandroid::dalvik;

int main() {
    // ── F-A: f752 formula agreement (t=0 and a wrapped tick) ─────────────
    {
        auto m0 = meminfo_law_values(0);
        LAW(m0.total_kb == 3987120, 1, "MemTotal constant 3987120 kB");
        LAW(m0.avail_kb == 1937432ULL + 418220ULL, 2,
            "t=0 avail = free(1937432) + 418220 (verbatim f752)");
        auto m63 = meminfo_law_values(63);
        LAW(m63.avail_kb ==
            1937432LL - 63LL * 4096LL + 418220LL, 3,
            "t=63 (t%64=63): free subtracts 63 page-steps (verbatim)");
        // NOTE: law subtracts (t%64)*4096 — t=63 subtracts 63*4096.
        auto m64 = meminfo_law_values(64);
        LAW(m64.avail_kb == 1937432ULL + 418220ULL, 4,
            "t=64 wraps: (t%64)=0 → base free again");
        auto m1 = meminfo_law_values(1);
        LAW(m1.avail_kb == 1937432ULL - 4096ULL + 418220ULL, 5,
            "t=1 subtracts exactly one 4096 step");
    }

    // ── F-B: byte conversion ──────────────────────────────────────────────
    {
        auto m0 = meminfo_law_values(0);
        LAW(meminfo_law_bytes(m0.total_kb) ==
            3987120LL * 1024LL, 6, "totalMem bytes = kB × 1024");
        LAW(meminfo_law_bytes(m0.avail_kb) ==
            (1937432LL + 418220LL) * 1024LL, 7,
            "availMem bytes = kB × 1024");
    }

    // ── F-C: threshold + lowMemory boundary ───────────────────────────────
    {
        auto m = meminfo_law_values(0);
        LAW(m.threshold_kb == 96 * 1024, 8,
            "threshold = 96 MB (deterministic device identity)");
        LAW(!meminfo_law_is_low(m), 9,
            "t=0 avail (~2.3 GB) > threshold → not low");
        MemInfoLaw forced;
        forced.avail_kb = 96 * 1024;
        forced.threshold_kb = 96 * 1024;
        LAW(!meminfo_law_is_low(forced), 10,
            "avail == threshold → not low (strict <)");
        forced.avail_kb = 96 * 1024 - 1;
        LAW(meminfo_law_is_low(forced), 11,
            "avail < threshold → low");
    }

    // ── F-D: tick monotonicity (the getMemoryInfo poll contract) ─────────
    {
        auto a = meminfo_law_values(0);
        auto b = meminfo_law_values(1);
        auto c = meminfo_law_values(4096 * 64 + 1);
        LAW(b.avail_kb == a.avail_kb - 4096, 12,
            "consecutive ticks step by one 4096 page");
        LAW(c.avail_kb == b.avail_kb, 13,
            "tick%64 wraps to the same page position");
    }

    std::printf("t9_meminfo_law_test: %d/%d PASS\n", g_pass, g_pass + g_fail);
    return g_fail == 0 ? 0 : 1;
}
