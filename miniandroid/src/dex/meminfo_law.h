// ────────────────────────────────────────────────────────────────────────────
// meminfo_law.h — F-NEW-814 (S12 recovery, self-implemented): the ONE
// deterministic /proc/meminfo authority for the whole runtime.
//
// Single source of truth for BOTH consumers:
//   * the f752 su-script snapshot law (cat /proc/meminfo readLine arm —
//     io_lang) — the values below were extracted VERBATIM from that law so
//     every pinned corpus face stays byte-identical;
//   * the ActivityManager.getMemoryInfo law (app_runtime) — AnotherMonitor's
//     memory panel must read the SAME numbers a `cat /proc/meminfo` would
//     answer inside the replay.
// AOSP ActivityManager.MemoryInfo fields: availMem(J), totalMem(J),
// threshold(J), lowMemory(Z) (+ hidden appMemory classes not modeled).
// Replay determinism: the tick is caller-supplied (asset-path #tick for the
// snapshot law; a monotonic call counter for getMemoryInfo), never
// wall-clock.
// ────────────────────────────────────────────────────────────────────────────
#pragma once
#include <cstdint>

namespace miniandroid {
namespace dalvik {

struct MemInfoLaw {
    int64_t total_kb;      // MemTotal (constant for the device profile)
    int64_t avail_kb;      // MemAvailable (tick-evolving)
    int64_t threshold_kb;  // the low-memory threshold
};

// Tick-parameterized meminfo values — formula verbatim from the f752 law:
//   free  = 1937432 - (t % 64) * 4096
//   avail = free + 418220
//   total = 3987120 (constant)
inline MemInfoLaw meminfo_law_values(unsigned long long t) {
    MemInfoLaw m;
    const unsigned long long free_k =
        1937432ULL - (t % 64ULL) * 4096ULL;
    m.avail_kb = static_cast<int64_t>(free_k + 418220ULL);
    m.total_kb = 3987120;
    // The device-profile low-memory threshold: 96 MB (deterministic
    // constant; AOSP derives it from the AMS low-memory detector, which the
    // replay does not model — an honest fixed device identity).
    m.threshold_kb = 96 * 1024;
    return m;
}

inline int64_t meminfo_law_bytes(int64_t kb) { return kb * 1024; }

inline bool meminfo_law_is_low(const MemInfoLaw& m) {
    return m.avail_kb < m.threshold_kb;
}

}  // namespace dalvik
}  // namespace miniandroid
