// s20_report_honesty_law_test.cpp — S20 tracker-rule §4 laws for the
// report generator (TraceEngine::generate_markdown_report), pinning the
// CODER-05 T1/T2 + CODER-06 S35 acceptance criteria on the LIVE class:
//   g++ -std=c++17 -O2 -Isrc -Ithird_party/nlohmann_json/include \
//       tests/s20_report_honesty_law_test.cpp src/diagnostics/trace_engine.cpp \
//       -o build/tests/s20_report_honesty_law_test && run it
//
// Groups:
//   H1  (T1) status vocabulary law: the report Status token equals the
//       runner's token verbatim — "PARTIAL SUCCESS" is NEVER collapsed to
//       FAILURE (the dooz face).
//   H2  (§4) reproducibility table: set_repro_identity renders identity +
//       command; absence degrades to absence (never a fabricated row).
//   H3  (§2.1/§2.3) stages table + failure frontier render from the
//       lifecycle JSON; First confirmed failure / Failure class / Next
//       diagnostic action are present on a failing face.
//   H4  (S35) the §D Verification Checklist is present on SUCCESS and
//       FAILURE faces alike, with PROVEN/NOT_PROVEN verdicts derived from
//       engine records — never from the status token alone.
//   H5  (S35 metric split) "Engine-stage trace records" replaces the
//       conflated "APIs Called"; the app-level inventory points at
//       api_calls.json.
//   H6  (S35 dedupe) the same screenshot file logged twice renders ONE
//       Output Frame section (the F-NEW-198 double-capture face).
//
// Exit 0 iff all laws hold.
#include "../src/diagnostics/trace_engine.h"

#include <cstdio>
#include <cstdlib>
#include <string>

using miniandroid::diagnostics::TraceEngine;

static int g_pass = 0, g_fail = 0;
static void check(const char* name, bool ok, const std::string& d = "") {
    if (ok) { ++g_pass; std::printf("PASS %s %s\n", name, d.c_str()); }
    else { ++g_fail; std::printf("FAIL %s %s\n", name, d.c_str()); }
    std::fflush(stdout);
}
static bool contains(const std::string& hay, const std::string& needle) {
    return hay.find(needle) != std::string::npos;
}

static const char* kStagesJson =
    "{\n \"schema\": \"miniandroid.stage_lifecycle.v1\",\n"
    " \"stages\": [\n"
    "  {\"stage\": \"APK_DISCOVERY\", \"state\": \"PASSED\", \"detail\": \"\"},\n"
    "  {\"stage\": \"ZIP_INSPECTION\", \"state\": \"FAILED\", "
    "\"detail\": \"Cannot find end of central directory\", "
    "\"blocked_by\": \"\"}\n ],\n"
    " \"failure_frontier\": {\n"
    "  \"last_confirmed_success\": {\"stage\": \"APK_DISCOVERY\", \"detail\": \"\"},\n"
    "  \"first_confirmed_failure\": {\"stage\": \"ZIP_INSPECTION\", "
    "\"detail\": \"Cannot find end of central directory\"},\n"
    "  \"first_missing_expected\": {\"stage\": \"MANIFEST_DECODE\", "
    "\"blocked_by\": \"ZIP_INSPECTION\"},\n"
    "  \"failure_class\": \"LOADER\",\n"
    "  \"next_diagnostic_action\": \"verify the APK identity\"\n"
    " }\n}\n";

int main() {
    TraceEngine te;
    te.start_session("s20-law");

    // ── H1: status vocabulary passthrough ───────────────────────────────
    {
        const std::string r = te.generate_markdown_report("a.b.c", "PARTIAL SUCCESS", "/x.apk");
        check("H1a PARTIAL SUCCESS verbatim", contains(r, "**Status:** PARTIAL SUCCESS"));
        check("H1b not collapsed to FAILURE", !contains(r, "**Status:** FAILURE"));
        const std::string ok = te.generate_markdown_report("a.b.c", "SUCCESS", "/x.apk");
        check("H1c SUCCESS verbatim", contains(ok, "**Status:** SUCCESS"));
    }

    // ── H2: reproducibility table ───────────────────────────────────────
    {
        nlohmann::json repro;
        repro["apk_sha256"] = "deadbeefcafe";
        repro["runtime_version"] = "0.0.7.1";
        repro["runtime_commit"] = "9616c809";
        repro["command_line"] = "./build/miniandroid run --package a.b.c";
        te.set_repro_identity(repro);
        const std::string r = te.generate_markdown_report("a.b.c", "FAILURE", "/x.apk");
        check("H2a sha rendered", contains(r, "deadbeefcafe"));
        check("H2b commit rendered", contains(r, "9616c809"));
        check("H2c command rendered", contains(r, "./build/miniandroid run"));
    }

    // ── H3: stages table + frontier ─────────────────────────────────────
    {
        te.set_execution_stages(kStagesJson);
        const std::string r = te.generate_markdown_report("a.b.c", "FAILURE", "/x.apk");
        check("H3a stages table", contains(r, "## Execution Stages"));
        check("H3b stage rows", contains(r, "ZIP_INSPECTION"));
        check("H3c frontier first failure", contains(r, "**First confirmed failure:** `ZIP_INSPECTION`"));
        check("H3d failure class", contains(r, "**Failure class:** LOADER"));
        check("H3e next action", contains(r, "**Next diagnostic action:**"));
        check("H3f last success", contains(r, "**Last confirmed success:** `APK_DISCOVERY`"));
    }

    // ── H4: §D checklist on SUCCESS and FAILURE faces ────────────────────
    {
        const std::string fail = te.generate_markdown_report("a.b.c", "FAILURE", "/x.apk");
        check("H4a checklist present on FAILURE",
              contains(fail, "## §D Verification Checklist"));
        check("H4b PROVEN/NOT_PROVEN vocabulary used",
              contains(fail, "PROVEN") && contains(fail, "NOT_PROVEN"));
        check("H4c no REAL_APP_CONTENT claim without frame evidence",
              !contains(fail, "| Reached expected screen | PROVEN"));
        const std::string ok = te.generate_markdown_report("a.b.c", "SUCCESS", "/x.apk");
        check("H4d checklist present on SUCCESS too",
              contains(ok, "## §D Verification Checklist"));
        // S35 acceptance 2: never unqualified SUCCESS — the checklist follows
        check("H4e status line not the only verdict",
              contains(ok, "PROVEN |") || contains(ok, "NOT_PROVEN |"));
    }

    // ── H5: metric split (no conflated "APIs Called") ────────────────────
    {
        const std::string r = te.generate_markdown_report("a.b.c", "SUCCESS", "/x.apk");
        check("H5a engine-stage records row", contains(r, "Engine-stage trace records"));
        check("H5b app-level pointer", contains(r, "api_calls.json"));
        check("H5c conflated row GONE", !contains(r, "| APIs Called |"));
        check("H5d summary labeled", contains(r, "API Trace Summary (engine-stage records by class)"));
    }

    // ── H6: screenshot dedupe ───────────────────────────────────────────
    {
        TraceEngine te2;
        te2.start_session("s20-law2");
        te2.log_screenshot("/out/screenshot.png", 1080, 1920, 123456);
        te2.log_screenshot("/out/screenshot.png", 1080, 1920, 123456);  // F-NEW-198 re-capture
        te2.log_screenshot("/out/frames/frame_002.png", 1080, 1920, 999);
        const std::string r = te2.generate_markdown_report("a.b.c", "SUCCESS", "/x.apk");
        size_t n_output_frame = 0, pos = 0;
        while ((pos = r.find("### Output Frame", pos)) != std::string::npos) {
            ++n_output_frame; pos += 5;
        }
        check("H6a exactly one section per file",
              n_output_frame == 2,
              "(" + std::to_string(n_output_frame) + " sections for 2 distinct files)");
        // the File row is the section identity — one mention per section
        size_t n_file_row = 0; pos = 0;
        while ((pos = r.find("**File:** `/out/screenshot.png`", pos)) != std::string::npos) {
            ++n_file_row; pos += 5;
        }
        check("H6b duplicate file has ONE File row",
              n_file_row == 1, "(" + std::to_string(n_file_row) + " File rows)");
    }

    // ── H7: resource provenance distinction (CODER-06 S34-S37 recovery,
    //      #770 lesson) — DECODED never implies RENDERED ──────────────────
    {
        // Face 1: three images — one fully rendered, one decoded but never
        // drawn, one found but never decoded. The section must state the
        // stages separately and count the non-rendered images at their
        // first divergence — never at DECODED.
        nlohmann::json prov;
        prov["law"] = "DECODED is not RENDERED";
        prov["total_images"] = 3;
        prov["stage_passed_counts"] = {
            {"ASSET_FOUND", 3}, {"RESOURCE_RESOLVED", 3}, {"DECODED", 2},
            {"BITMAP_CREATED", 2}, {"DRAW_CALLED", 1}, {"CANVAS_MUTATED", 1},
            {"COMPOSITED", 1}};
        prov["first_divergence_counts"] = {{"DECODED", 1}, {"DRAW_CALLED", 1}};
        prov["fully_rendered"] = 1;
        te.set_resource_provenance(prov);
        const std::string r = te.generate_markdown_report("a.b.c", "SUCCESS", "/x.apk");
        check("H7a provenance section present",
              contains(r, "## Resource Provenance"));
        check("H7b the law is stated",
              contains(r, "DECODED is not RENDERED"));
        check("H7c stages stated separately",
              contains(r, "| DECODED | 2 |") && contains(r, "| DRAW_CALLED | 1 |"));
        check("H7d divergences counted at their stage",
              contains(r, "`DECODED`: 1 image(s)") &&
              contains(r, "`DRAW_CALLED`: 1 image(s)"));
        check("H7e fully rendered is a fraction, never the decode count",
              contains(r, "**Fully rendered (whole applicable chain passed):** 1 / 3 images"));
        // Face 2: an absent instrument degrades to absence — no fabricated
        // provenance section.
        TraceEngine te3;
        te3.start_session("s20-law3");
        const std::string none =
            te3.generate_markdown_report("a.b.c", "SUCCESS", "/x.apk");
        check("H7f absent instrument -> absent section",
              !contains(none, "## Resource Provenance"));
    }

    std::printf("\n%d passed, %d failed\n", g_pass, g_fail);
    return g_fail == 0 ? 0 : 1;
}
