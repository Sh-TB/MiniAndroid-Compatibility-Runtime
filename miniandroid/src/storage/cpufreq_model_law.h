// ────────────────────────────────────────────────────────────────────────────
// cpufreq_model_law.h — F-NEW-871 (S37, #599): the DYNAMIC virtual-cpufreq
// profile for the runtime's virtual8 device.
//
// WHY THIS LAW EXISTS (the run-E finding, 2026-12-11): the S35 sampler made
// the GatherThread gather every interval, but the app's own update delivery
// is DEDUPED — UsageUpdateService.a() (disassembly-pinned, pc 0x21a–0x26c)
// computes `changed = (maxFreq != lastMaxFreq) || any(usage[i] != last[i])`
// and SKIPS the whole delivery (notification + listener callbacks) when the
// sample is byte-identical to the previous one. The S18m static profile
// (cur = 1400000 + core*75000, fixed per run) therefore renders exactly ONE
// live update (tick 1: previous == null → changed) and then N-1 silent
// gathers — the user's face: "the numbers never change, one fixed value".
//
// A real device's governor MOVES the per-core current frequency between
// samples; a faithful virtual device must too. This law answers every
// scaling_cur_freq open with a FRESH deterministic per-tick value drawn
// from the profile's own scaling_available_frequencies governor table
// (300000..2000000 kHz, 8 steps — the values the static model already
// advertises), so consecutive gathers observe CHANGED samples and the app's
// own dedupe passes — the delivery fires every interval and the displayed
// per-core usage/percentages genuinely move.
//
// Env gate: MINIANDROID_CPUFREQ_DYNAMIC (any value → on). Composes with
// MINIANDROID_SYSFS_MODEL (the sysfs family must be enabled — the dynamic
// profile is a MODE of the virtual device, not a separate channel). The
// static profile is UNCHANGED and remains the default: every pinned
// baseline, golden and regression signature produced under the static
// model reproduces byte-identically; the dynamic profile is strictly
// opt-in evidence tooling for live-sampler validation.
//
// Replay determinism (the proc_model_law.h doctrine): the tick is a
// monotonic snapshot counter, never wall-clock; the value is a pure
// function of (core, tick) with no hidden RNG state. Same command → same
// tick sequence → same frequency sequence → same rendered frames.
//
// CLEARLY VIRTUALIZED DATA — the deterministic virtual8 device profile,
// never host telemetry; every receipt labels it "modeled".
// ────────────────────────────────────────────────────────────────────────────
#pragma once
#include <atomic>
#include <cstdint>

namespace miniandroid {
namespace storage {

// The governor table — verbatim the static model's
// scaling_available_frequencies (kHz). A real governor picks from this
// table; so does the dynamic profile.
inline const int kCpufreqGovernorTable[8] = {
    300000, 600000, 900000, 1200000, 1400000, 1600000, 1800000, 2000000,
};

// Monotonic snapshot tick — the replay-determinism anchor (each
// materialized scaling_cur_freq advances the tick, exactly like
// proc_model_next_tick).
inline unsigned long long cpufreq_model_next_tick() {
    static std::atomic<unsigned long long> t{0};
    return ++t;
}

// The deterministic per-(core, tick) current frequency (kHz). Pure
// function: xorshift-mixed Fibonacci hashing of the core index and the
// tick, folded onto the governor table. No state, no wall-clock — the
// same (core, tick) always answers the same value, in every run.
inline int cpufreq_model_cur_freq(int core, unsigned long long tick) {
    uint32_t x = 0x9E3779B9u * (uint32_t)(core + 1) ^
                 0x85EBCA6Bu * (uint32_t)(tick & 0xFFFFFFFFu);
    x ^= x >> 13;
    x *= 0x5BD1E995u;
    x ^= x >> 15;
    return kCpufreqGovernorTable[x & 7u];
}

}  // namespace storage
}  // namespace miniandroid
