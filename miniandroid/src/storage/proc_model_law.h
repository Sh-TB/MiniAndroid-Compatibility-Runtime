// ────────────────────────────────────────────────────────────────────────────
// proc_model_law.h — F-W3-PROC (S18m app-campaign wave 3): the ONE
// deterministic /proc FILE-channel authority for the runtime.
//
// Single source of truth for the file-open channel (FileInputStream /
// FileReader / ContentResolver.openInputStream on /proc/stat, /proc/meminfo,
// /proc/loadavg, /proc/uptime) — the file-open counterpart of the f752
// su-script snapshot law (DalvikExecutionEngine::virtual_proc_snapshot,
// dalvik_bridge_domain_io_lang.cpp), which serves the SHELL channel
// (cat / su scripts, DroidTop's ground truth). Both channels must answer
// the SAME device identity: meminfo values are the meminfo_law.h formulas
// (so ActivityManager.getMemoryInfo, `cat /proc/meminfo` and a direct
// FileReader ALL read the same numbers); the /proc/stat base shape
// (b = 4703·mul + t·Δ) and the intr/ctxt tail are verbatim from the f752
// law. Any formula change must update BOTH sites (f752 is golden-frozen).
//
// CLEARLY VIRTUALIZED DATA — this is the deterministic virtual8 device
// profile, never host telemetry; the model is env-gated by
// MINIANDROID_SYSFS_MODEL (the same switch as the sysfs cpufreq family,
// #599 G3) and every artifact labels it "modeled", per the CS contract.
//
// Replay determinism: the tick is a monotonic snapshot counter (the
// meminfo_law.h "monotonic call counter" precedent), never wall-clock.
// Every materialized snapshot advances the tick, so consecutive stream
// opens observe ADVANCING counters (what a real sampler sees on a live
// kernel) while each single stream keeps one stable byte-snapshot (the
// per-open file-instance consistency of procfs).
//
// The virtual8 CPU schedule: per-core busy ticks per clk tick. The
// per-core TOTAL advance is fixed at 8×37 = 296 ticks/tick (the f752
// total-advance law); usage_d splits busy vs idle so the aggregate row
// (the exact field-wise sum of the 8 core rows — the kernel's row-1 law)
// reports a coherent device load. Target usage% per core:
//   62.5 / 75 / 50 / 87.5 / 25 / 37.5 / 12.5 / 75
// (the little cores busier — matching the sysfs cpufreq spread).
// ────────────────────────────────────────────────────────────────────────────
#pragma once
#include <atomic>
#include <cstdint>
#include <cstdio>
#include <string>

namespace miniandroid {
namespace storage {

// Per-core busy ticks per snapshot tick (idle advance = 296 − usage_d).
struct ProcCpuProfile {
    int usage_d;
};
inline const ProcCpuProfile kVirtual8Cpu[8] = {
    {185}, {222}, {148}, {259}, {74}, {111}, {37}, {222},
};

// Monotonic snapshot tick — the replay-determinism anchor.
inline unsigned long long proc_model_next_tick() {
    static std::atomic<unsigned long long> t{0};
    return ++t;
}

// The snapshot body for an exact /proc file path at tick t.
// "" = the path is not part of the model (callers keep the DENIED face).
inline std::string proc_model_file_body(const std::string& path,
                                        unsigned long long t) {
    std::string out;
    char row[256];
    if (path == "/proc/stat") {
        // Per-core rows: user nice system idle iowait irq softirq steal.
        // user_d = 3/4 of the busy advance, system_d the rest (a real
        // kernel's user-dominant split); iowait/irq/softirq/steal stay at
        // their f752 constant offsets (flat counters).
        unsigned long long u_sum = 0, n_sum = 0, s_sum = 0, i_sum = 0,
                           io_sum = 0, irq_sum = 0, sf_sum = 0, st_sum = 0;
        for (int c = 0; c < 8; ++c) {
            const unsigned long long mul = 3 + (unsigned long long)c;
            const unsigned long long usage_d =
                (unsigned long long)kVirtual8Cpu[c].usage_d;
            const unsigned long long user_d = (usage_d * 3) / 4;
            const unsigned long long sys_d = usage_d - user_d;
            const unsigned long long user =
                4703ULL * mul + t * user_d;
            const unsigned long long nice = 4703ULL * mul + 17ULL;
            const unsigned long long sys =
                4703ULL * mul + 91ULL + t * sys_d;
            const unsigned long long idle =
                4703ULL * mul + 733ULL + t * (296ULL - usage_d);
            const unsigned long long iow = 4703ULL * mul + 3ULL;
            const unsigned long long irq = 4703ULL * mul + 1ULL;
            const unsigned long long sf = 4703ULL * mul + 5ULL;
            const unsigned long long st = 4703ULL * mul + 11ULL;
            u_sum += user; n_sum += nice; s_sum += sys; i_sum += idle;
            io_sum += iow; irq_sum += irq; sf_sum += sf; st_sum += st;
            snprintf(row, sizeof(row),
                     "cpu%d %llu %llu %llu %llu %llu %llu %llu %llu\n",
                     c, user, nice, sys, idle, iow, irq, sf, st);
            out += row;
        }
        // Aggregate row FIRST (kernel /proc/stat order), the exact
        // field-wise sum of the 8 core rows.
        snprintf(row, sizeof(row),
                 "cpu %llu %llu %llu %llu %llu %llu %llu %llu\n",
                 u_sum, n_sum, s_sum, i_sum, io_sum, irq_sum, sf_sum,
                 st_sum);
        out = std::string(row) + out;
        // The f752 intr/ctxt/btime tail, verbatim.
        snprintf(row, sizeof(row),
                 "intr 1287491%llu ctxt 924381%llu btime 1765128000 "
                 "processes 4%llu procs_running %llu procs_blocked 0\n",
                 t, t, (t % 9ULL), 1ULL + (t % 3ULL));
        out += row;
        return out;
    }
    if (path == "/proc/meminfo") {
        // The f752/meminfo_law block: free = 1937432 − (t%64)·4096,
        // avail = free + 418220, total = 3987120 (kB).
        const unsigned long long free_k =
            1937432ULL - (t % 64ULL) * 4096ULL;
        out += "MemTotal:        3987120 kB\n";
        out += "MemFree:         " + std::to_string(free_k) + " kB\n";
        out += "MemAvailable:    " +
               std::to_string(free_k + 418220ULL) + " kB\n";
        out += "Buffers:          118340 kB\n";
        out += "Cached:           902164 kB\n";
        out += "SwapTotal:             0 kB\n";
        out += "SwapFree:              0 kB\n";
        return out;
    }
    if (path == "/proc/loadavg") {
        snprintf(row, sizeof(row),
                 "0.%02llu 0.%02llu 0.%02llu 2/518 %llu\n",
                 31ULL + (t % 17ULL), 18ULL + (t % 11ULL),
                 7ULL + (t % 6ULL), 20120ULL + t);
        out += row;
        return out;
    }
    if (path == "/proc/uptime") {
        snprintf(row, sizeof(row), "%llu.%02llu %llu.%02llu\n",
                 86400ULL + t, 12ULL, 86400ULL + t, 34ULL);
        out += row;
        return out;
    }
    return "";
}

}  // namespace storage
}  // namespace miniandroid
