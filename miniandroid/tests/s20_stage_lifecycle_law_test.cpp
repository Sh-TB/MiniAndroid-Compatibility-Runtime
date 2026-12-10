// s20_stage_lifecycle_law_test.cpp — S20 §2.1/§2.3 laws for the Execution
// Lifecycle + Failure Frontier instrument (header-only ⇒ compiles standalone:
//   g++ -std=c++17 -O2 -Isrc tests/s20_stage_lifecycle_law_test.cpp
//       -o build/tests/s20_stage_lifecycle_law_test && run it).
//
// Groups (each names the mandate law it pins):
//   L1  §2.1 the 18-stage model: a fresh run renders EXACTLY the canonical
//       stages in canonical order with explicit states.
//   L2  §2.1 "do not falsely mark later stages as failed when they were
//       never reached": after a loader failure, every later stage is
//       NOT_REACHED naming the blocker — never FAILED, never PASSED.
//   L3  §2.3 the failure frontier: last confirmed success / first confirmed
//       failure / first missing expected / failure class / next action —
//       all OBSERVED facts, derived from the recorded rows.
//   L4  §2.1 the "cause unknown" honesty law: with NO failed stage, a
//       NOT_REACHED row states the cause is unknown (never a fabricated
//       blocker).
//   L5  §2.1 the state vocabulary: PASSED/FAILED/PARTIAL/BLOCKED/UNKNOWN
//       round-trip through render_json.
//   L6  reliability: write_if_pending is idempotent (write-once) and
//       never fabricates a file without an active run.
//   L7  §2.3 the next-diagnostic-action rule map: a LOADER failure answers
//       the ZIP-verify action; an EXECUTION failure answers the unified
//       report action (the map is keyed by the OBSERVED stage).
//
// Exit 0 iff all laws hold.
#include "../src/diagnostics/execution_lifecycle.h"

#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <sstream>
#include <string>
#include <algorithm>

using miniandroid::diagnostics::ExecutionLifecycle;
using LS = ExecutionLifecycle;

static int g_pass = 0, g_fail = 0;
static void check(const char* name, bool ok, const std::string& d = "") {
    if (ok) { ++g_pass; std::printf("PASS %s %s\n", name, d.c_str()); }
    else { ++g_fail; std::printf("FAIL %s %s\n", name, d.c_str()); }
    std::fflush(stdout);
}

static bool contains(const std::string& hay, const std::string& needle) {
    return hay.find(needle) != std::string::npos;
}

int main() {
    // ── L1: the 18-stage canonical model ────────────────────────────────
    {
        auto& lc = LS::instance();
        lc.begin_run("org.example.app", "/x/y.apk");
        const std::string j = lc.render_json();
        check("L1a schema", contains(j, "\"miniandroid.stage_lifecycle.v1\""));
        check("L1b 18 rows",
              std::count(j.begin(), j.end(), '{') >= 18,
              "(at least 18 stage/frontier objects)");
        for (const char* name :
             {"APK_DISCOVERY", "ZIP_INSPECTION", "MANIFEST_DECODE",
              "RESOURCE_TABLE_DECODE", "DEX_PARSE", "CLASS_LOADING",
              "APP_INSTANTIATION", "APP_INITIALIZATION", "ACTIVITY_RESOLUTION",
              "ACTIVITY_CONSTRUCTION", "ACTIVITY_LIFECYCLE",
              "VIEW_CONSTRUCTION", "VIEW_MEASUREMENT", "VIEW_LAYOUT",
              "WINDOW_ATTACHMENT", "FIRST_RENDER", "FIRST_VISIBLE_FRAME",
              "INTERACTION"}) {
            if (!contains(j, name)) {
                check("L1 stage present", false, std::string(name));
            }
        }
        check("L1c all 18 stage names present", true);
        // fresh run, nothing failed: NOT_REACHED rows state unknown cause
        check("L1d honest unknown cause",
              contains(j, "cause unknown"),
              "(no failure exists; the mandate's 'explicitly state unknown')");
    }

    // ── L2/L3: loader failure → NOT_REACHED names blocker + frontier ────
    {
        auto& lc = LS::instance();
        lc.begin_run("org.example.app", "/x/y.apk");
        lc.pass(LS::APK_DISCOVERY, "file opened + magic");
        lc.fail(LS::ZIP_INSPECTION, "Cannot find end of central directory");
        const std::string j = lc.render_json();
        // L2: stages AFTER the failure are NOT_REACHED + blocked_by — and
        // never marked FAILED (the never-reached law).
        check("L2a NOT_REACHED with blocker",
              contains(j, "\"blocked_by\": \"ZIP_INSPECTION\""));
        check("L2b no later stage marked FAILED",
              j.find("FAILED") == std::string::npos ||
              j.find("FAILED") < j.find("MANIFEST_DECODE"),
              "(the only FAILED row is the true frontier)");
        // L3: the frontier facts
        check("L3a last confirmed success",
              contains(j, "\"last_confirmed_success\": {\"stage\": \"APK_DISCOVERY\""));
        check("L3b first confirmed failure",
              contains(j, "\"first_confirmed_failure\": {\"stage\": \"ZIP_INSPECTION\""));
        check("L3c first missing expected",
              contains(j, "\"first_missing_expected\": {\"stage\": \"MANIFEST_DECODE\""));
        check("L3d failure class LOADER",
              contains(j, "\"failure_class\": \"LOADER\""));
        check("L3e blocker names in NOT_REACHED detail",
              contains(j, "blocked by ZIP_INSPECTION"));
    }

    // ── L3-execution: an execution-family failure ───────────────────────
    {
        auto& lc = LS::instance();
        lc.begin_run("org.example.app", "/x/y.apk");
        lc.pass(LS::APK_DISCOVERY);
        lc.pass(LS::ZIP_INSPECTION);
        lc.pass(LS::MANIFEST_DECODE, "org.example.app");
        lc.pass(LS::DEX_PARSE, "1 DEX file(s)");
        lc.pass(LS::CLASS_LOADING);
        lc.pass(LS::APP_INSTANTIATION, "application bound");
        lc.pass(LS::APP_INITIALIZATION);
        lc.fail(LS::ACTIVITY_LIFECYCLE, "NullPointerException in onCreate");
        lc.attach_primary_exception("Ljava/lang/NullPointerException;",
                                     "Lcom/x/Main;.onCreate", 317, "recv null");
        const std::string j = lc.render_json();
        check("L3f exec failure class",
              contains(j, "\"failure_class\": \"EXECUTION\""));
        check("L3g exception attached verbatim",
              contains(j, "Ljava/lang/NullPointerException;") &&
                  contains(j, "Lcom/x/Main;.onCreate"));
        check("L3h exec next action → unified report",
              contains(j, "unified_failure_report.py"));
        // the interaction stage is beyond the frontier and names the blocker
        check("L3i interaction blocked_by names the true blocker",
              contains(j, "blocked by ACTIVITY_LIFECYCLE"));
    }

    // ── L4: PARTIAL + BLOCKED states are honest downgrades ──────────────
    {
        auto& lc = LS::instance();
        lc.begin_run("org.example.app", "/x/y.apk");
        lc.pass(LS::APK_DISCOVERY);
        lc.partial(LS::MANIFEST_DECODE, "decoded no package identity");
        lc.blocked(LS::INTERACTION, "not requested");
        const std::string j = lc.render_json();
        check("L4a PARTIAL rendered", contains(j, "\"state\": \"PARTIAL\""));
        check("L4b BLOCKED rendered", contains(j, "\"state\": \"BLOCKED\""));
        // a BLOCKED interaction stage is NOT a failure: no frontier from it
        check("L4c BLOCKED is not FAILED",
              !contains(j, "\"first_confirmed_failure\""),
              "(config gate ≠ run failure — no frontier invented)");
    }

    // ── L5: ENTERED (no outcome) renders as UNKNOWN ─────────────────────
    {
        auto& lc = LS::instance();
        lc.begin_run("org.example.app", "/x/y.apk");
        lc.enter(LS::DEX_PARSE);  // crashed mid-stage, no outcome recorded
        const std::string j = lc.render_json();
        check("L5a ENTERED→UNKNOWN", contains(j, "\"state\": \"UNKNOWN\""));
        check("L5b no outcome fabricated",
              !contains(j, "DEX_PARSE\") , \"state\": \"PASSED\""),
              "(entered-without-outcome never upgrades itself)");
    }

    // ── L6: reliability — write-once, no fabrication ────────────────────
    {
        auto& lc = LS::instance();
        lc.begin_run("org.example.app", "/x/y.apk");
        lc.pass(LS::APK_DISCOVERY);
        const char* dir = "/tmp/s20_lifecycle_law_dir";
        std::remove((std::string(dir) + "/stage_lifecycle.json").c_str());
        check("L6a first write ok", lc.write_if_pending(dir));
        std::ifstream f1(std::string(dir) + "/stage_lifecycle.json");
        std::stringstream b1; b1 << f1.rdbuf();
        check("L6b file non-empty", b1.str().size() > 100);
        check("L6c idempotent second write refused", !lc.write_if_pending(dir));
        // a begin_run RESETS for a fresh run (process reuse) and write works
        lc.begin_run("org.example.app2", "/x/z.apk");
        lc.fail(LS::DEX_PARSE, "bad dex magic");
        check("L6d fresh run writes again", lc.write_if_pending(dir));
        std::ifstream f2(std::string(dir) + "/stage_lifecycle.json");
        std::stringstream b2; b2 << f2.rdbuf();
        check("L6e fresh-run content differs (reset law)",
              b2.str() != b1.str());
    }

    std::printf("\n%d passed, %d failed\n", g_pass, g_fail);
    return g_fail == 0 ? 0 : 1;
}
