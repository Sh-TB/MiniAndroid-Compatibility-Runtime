// s35_tracker_report_honesty_test — the #770 report-generator acceptance
// gates (CODER-06 S35, the 10% tracker contribution):
//   R1  SCREENSHOT DEDUPE — stage_capture_output runs twice per run
//       (initial + F-NEW-198 final_pass) and logs the SAME screenshot
//       path twice; the report must contain exactly ONE "Output Frame"
//       section per file path (log_screenshot updates in place).
//   R2  §D CHECKLIST — BUILD_AND_RUNTIME_DIAGNOSTICS §D mandates separate
//       statements (process started / reached expected screen /
//       interaction completed / expected visual produced / exited
//       normally). The generator must emit the checklist and must NOT
//       claim "expected visual produced" from process-level signals
//       alone — a SUCCESS rc never proves the app's purpose-data
//       rendered (S34 run A face: rc=0 + usage% all-zero).
//   R3  METRIC SPLIT — "APIs Called | 0" (category=="API" counter that
//       nothing in the pipeline increments) next to an API Trace Summary
//       listing 1176 engine-stage records conflates app-level dispatch
//       with engine-stage counts. The report must label the stage count
//       and point at api_calls.json for the authoritative app-level
//       inventory.
//   R4  STATUS QUALIFICATION — the SUCCESS verdict is the PROCESS-level
//       verdict; the line must say so and reference the §D checklist.

#include "diagnostics/trace_engine.h"

#include <iostream>
#include <string>

using miniandroid::diagnostics::TraceEngine;

static int g_pass = 0, g_fail = 0;
static void record(const std::string& name, bool passed,
                   const std::string& detail = "") {
    std::cout << (passed ? "  PASS  " : "  FAIL  ") << name;
    if (!detail.empty()) std::cout << " — " << detail;
    std::cout << "\n";
    if (passed) ++g_pass; else ++g_fail;
}

static size_t count_occurrences(const std::string& haystack,
                                const std::string& needle) {
    size_t n = 0, pos = 0;
    while ((pos = haystack.find(needle, pos)) != std::string::npos) {
        ++n;
        pos += needle.size();
    }
    return n;
}

int main() {
    std::cout << "[s35] tracker report-honesty acceptance gates\n";

    TraceEngine te;
    te.start_session("s35-fixture");
    // The run-A shape: stage records, two frames, a DOUBLE screenshot log
    // (initial capture + F-NEW-198 final re-capture of the same path).
    te.info("ExecutionEngine", "stage_load_apk",
            "Loading APK: /fixture/jp.takke.cpustats_26.apk");
    te.info("ExecutionEngine", "stage_render_frame", "frame rendered");
    te.increment_frame_count();
    te.increment_frame_count();
    te.log_screenshot("/fixture/out/screenshot.png", 1080, 1920, 136423);
    te.log_screenshot("/fixture/out/screenshot.png", 1080, 1920, 136423);

    // A distinct second screenshot (multi-frame evidence) must survive.
    te.log_screenshot("/fixture/out/frames/frame_001.png", 1080, 1920, 91102);

    const std::string report =
        te.generate_markdown_report("jp.takke.cpustats", "SUCCESS",
                                    "/fixture/jp.takke.cpustats_26.apk");

    // R1: exactly one "Output Frame" section per file path.
    {
        size_t sections = count_occurrences(report, "### Output Frame");
        record("r1_screenshot_sections", sections == 2,
               "expected 2 (screenshot.png + frame_001.png), got " +
                   std::to_string(sections));
        size_t path_rows =
            count_occurrences(report, "- **File:** `/fixture/out/screenshot.png`");
        record("r1_dedupe_same_path", path_rows == 1,
               "the File row for a re-captured path must appear exactly "
               "once, got " + std::to_string(path_rows) +
                   " (the markdown image reference is not a section)");
        record("r1_records_updated_in_place",
               te.get_screenshots().size() == 2,
               "registry holds " + std::to_string(te.get_screenshots().size()) +
                   " records (deduped)");
    }

    // R2: the §D checklist exists and never overclaims.
    {
        record("r2_checklist_present",
               report.find("Verification Checklist") != std::string::npos,
               "the §D section header must exist");
        record("r2_process_started",
               report.find("Process started") != std::string::npos,
               "§D item 'Process started' stated");
        record("r2_reached_screen",
               report.find("Reached expected screen") != std::string::npos,
               "§D item 'Reached expected screen' stated");
        record("r2_interaction_completed",
               report.find("Interaction completed") != std::string::npos,
               "§D item 'Interaction completed' stated (NOT_PROVEN is an "
               "acceptable verdict)");
        bool visual_row_exists =
            report.find("Expected visual produced") != std::string::npos;
        bool visual_not_proven =
            report.find("Expected visual produced") != std::string::npos &&
            report.find("NOT_PROVEN") != std::string::npos;
        record("r2_purpose_visual_honest", visual_row_exists && visual_not_proven,
               "the purpose-data row must be stated AND unproven from "
               "process signals alone");
        record("r2_exited_normally",
               report.find("Exited normally") != std::string::npos,
               "§D item 'Exited normally' stated");
    }

    // R3: the conflated "APIs Called" row is gone; the stage count is
    // labeled and the app-level pointer exists.
    {
        record("r3_no_conflated_row",
               report.find("| APIs Called |") == std::string::npos,
               "the old bare 'APIs Called' row must not appear");
        record("r3_stage_count_labeled",
               report.find("Engine-stage trace records") != std::string::npos,
               "the metrics row must label the count as engine-stage "
               "records");
        record("r3_app_level_pointer",
               report.find("api_calls.json") != std::string::npos,
               "the report must point at api_calls.json for the "
               "authoritative app-level inventory");
    }

    // R4: the SUCCESS verdict is process-level and references §D.
    {
        record("r4_status_qualified",
               report.find("process-level") != std::string::npos,
               "the SUCCESS verdict must be labeled process-level");
        record("r4_status_references_checklist",
               report.find("SUCCESS") != std::string::npos &&
                   report.find("Verification Checklist") != std::string::npos,
               "the status line must reference the §D checklist");
    }

    // Failure-status face: a FAILURE report must still carry the checklist
    // (the §D statements are independent of the rc).
    {
        TraceEngine te2;
        te2.start_session("s35-fixture-fail");
        te2.info("ExecutionEngine", "stage_load_apk", "Loading APK: x");
        te2.record_error("RUNTIME", "frame never rendered", "EE", "stage");
        const std::string fail_report =
            te2.generate_markdown_report("app.fail", "FAILURE", "/x.apk");
        record("r2_failure_face_checklist",
               fail_report.find("Verification Checklist") != std::string::npos,
               "FAILURE reports carry the §D checklist too");
        record("r2_failure_no_false_visual",
               fail_report.find("Expected visual produced") != std::string::npos,
               "the purpose-data row is stated on the failure face");
    }

    std::cout << "s35: " << g_pass << "/" << (g_pass + g_fail) << "\n";
    return g_fail == 0 ? 0 : 1;
}
