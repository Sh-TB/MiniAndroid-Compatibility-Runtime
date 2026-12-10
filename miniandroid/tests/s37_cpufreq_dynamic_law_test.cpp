// s37_cpufreq_dynamic_law_test.cpp — F-NEW-871 (S37, #599) law battery for
// the dynamic virtual-cpufreq profile (src/storage/cpufreq_model_law.h):
//   D1  PURITY — the value is a pure function of (core, tick): repeated
//       calls answer identical values.
//   D2  GOVERNOR DOMAIN — every value is a member of the governor table
//       (300000..2000000 kHz), the same table the static model advertises
//       as scaling_available_frequencies.
//   D3  PER-CORE VARIATION — a sampler observing consecutive ticks sees
//       CHANGED samples: for every core the tick sequence is not constant
//       (the run-E root cause was the app's dedupe over an unchanging
//       sample; the profile must move).
//   D4  WHOLE-SAMPLE VARIATION — the full 8-core sample vector changes
//       between consecutive ticks (the app's dedupe compares the WHOLE
//       usage vector + the max freq; a single moving core is enough, but
//       the law is stated on the vector).
//   D5  DETERMINISM ACROSS THE OBSERVED WINDOW — the 10-gather window
//       (the run-E/F cadence: initial + 9 ticks) yields the same value
//       matrix computed twice (replay determinism).
//   D6  ALL CORES LIVE — every core answers values across the window
//       (no core frozen at one frequency).
// Exit 0 iff all laws hold.
#include "../src/storage/cpufreq_model_law.h"

#include <cstdio>
#include <string>
#include <vector>

using miniandroid::storage::cpufreq_model_cur_freq;

static int g_pass = 0, g_fail = 0;
static void check(const char* name, bool ok, const std::string& d = "") {
    if (ok) { ++g_pass; std::printf("PASS %s %s\n", name, d.c_str()); }
    else { ++g_fail; std::printf("FAIL %s %s\n", name, d.c_str()); }
    std::fflush(stdout);
}

static bool in_governor_table(int khz) {
    for (int v : miniandroid::storage::kCpufreqGovernorTable)
        if (v == khz) return true;
    return false;
}

// The observed window: 10 gathers (the run-E cadence — one initial read
// of all 8 cores + 9 sampler ticks × 8 cores).
static std::vector<std::vector<int>> sample_window() {
    std::vector<std::vector<int>> w;  // w[gather][core]
    unsigned long long tick = 0;
    for (int g = 0; g < 10; ++g) {
        std::vector<int> row;
        for (int core = 0; core < 8; ++core)
            row.push_back(cpufreq_model_cur_freq(core, ++tick));
        w.push_back(row);
    }
    return w;
}

int main() {
    std::printf("[s37] F-NEW-871 dynamic virtual-cpufreq profile laws\n");

    // D1: purity
    {
        bool pure = true;
        for (int core = 0; core < 8; ++core)
            for (unsigned long long t = 1; t <= 64; ++t)
                if (cpufreq_model_cur_freq(core, t) !=
                    cpufreq_model_cur_freq(core, t))
                    pure = false;
        check("D1_pure_function", pure);
    }

    // D2: governor domain
    {
        bool domain = true;
        for (int core = 0; core < 8; ++core)
            for (unsigned long long t = 1; t <= 64; ++t)
                if (!in_governor_table(cpufreq_model_cur_freq(core, t)))
                    domain = false;
        check("D2_governor_domain", domain);
    }

    const std::vector<std::vector<int>> w = sample_window();

    // D3: per-core variation across the window
    {
        bool varies = true;
        std::string detail;
        for (int core = 0; core < 8; ++core) {
            int distinct = 0;
            bool seen[8] = {false, false, false, false,
                            false, false, false, false};
            for (const auto& g : w) {
                for (int k = 0; k < 8; ++k)
                    if (g[core] == miniandroid::storage::kCpufreqGovernorTable[k])
                        seen[k] = true;
            }
            for (bool s : seen) distinct += s ? 1 : 0;
            if (distinct < 2) {
                varies = false;
                detail += " core" + std::to_string(core) + " constant";
            }
        }
        check("D3_per_core_variation", varies,
              varies ? "(every core visits >= 2 governor steps in 10 gathers)"
                     : detail);
    }

    // D4: whole-sample variation between consecutive gathers
    {
        int changed = 0;
        for (size_t g = 1; g < w.size(); ++g)
            if (w[g] != w[g - 1]) ++changed;
        check("D4_sample_vector_changes", changed == (int)w.size() - 1,
              "(" + std::to_string(changed) + "/" +
                  std::to_string(w.size() - 1) +
                  " consecutive gather pairs differ)");
    }

    // D5: replay determinism — the same window computed twice is identical
    {
        const std::vector<std::vector<int>> w2 = sample_window();
        check("D5_replay_determinism", w == w2);
    }

    // D6: all cores live — every core answered a value at every gather
    {
        bool live = true;
        for (const auto& g : w)
            for (int core = 0; core < 8; ++core)
                if (!in_governor_table(g[core])) live = false;
        check("D6_all_cores_live", live);
    }

    // Receipt: print the value matrix (the evidence trail — the exact
    // per-gather per-core frequencies a run under the dynamic profile
    // serves).
    std::printf("\ngather  ");
    for (int core = 0; core < 8; ++core)
        std::printf("cpu%-6d", core);
    std::printf("\n");
    for (size_t g = 0; g < w.size(); ++g) {
        std::printf("[%2zu]    ", g);
        for (int core = 0; core < 8; ++core)
            std::printf("%-8d", w[g][core]);
        std::printf("\n");
    }

    std::printf("\n%d passed, %d failed\n", g_pass, g_fail);
    return g_fail == 0 ? 0 : 1;
}
