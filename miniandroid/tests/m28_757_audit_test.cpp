// M28 #757 AUDIT TEST — the performClick dead-arm defect.
//
// The M28 nine-gap arm-level re-audit found: the View.performClick engine
// arm (dalvik_engine.cpp, the F-NEW-752g seam) is gated on
// `Landroid/app/View;` — A DESCRIPTOR THAT DOES NOT EXIST in Android (the
// real class is Landroid/view/View;). No invoke can ever carry the typo'd
// name, so the arm is DEAD CODE: an app calling view.performClick() falls
// through to the stub tail — the exact silent no-op #757 was filed for.
// The s263 battery row only asserted the SHADOW layer's not_handled (the
// layering contract) and its comment claimed "the runtime battery
// exercises the engine arm end-to-end" — no such test existed (the
// F-NEW-822 pattern: a coverage claim with no code behind it).
//
// Rows:
//   R1 — performClick on Landroid/view/View; (the real descriptor every
//        app invoke carries) routes through the ENGINE arm: handled +
//        BOOLEAN false with no listener (AOSP: "Returns whether the
//        OnClickListener was invoked"). PRE-FIX: the gate misses → the
//        stub tail → void, NOT the boolean.
//   R2 — the same for a TextView receiver (the common programmatic-click
//        widget): the framework-ancestry subclass route.
//
// The audit's other dispositions (clip_children / save_enabled dead
// state; paint_flags / all_caps / hint / link / alignment consumers) are
// published on #757 with source-line evidence; they need no new rows
// here (s263/s264 already pin the state contracts; the ink consumers are
// view_renderer.cpp:629/:832-845, live-witnessed by the corpus).

#include "../src/dex/dalvik_engine_impl.h"

#include <cstdint>
#include <iostream>
#include <string>
#include <vector>

using miniandroid::dalvik::DalvikExecutionEngine;
using miniandroid::dalvik::DalvikType;
using miniandroid::dalvik::DalvikValue;
using miniandroid::dalvik::ApiCallTrace;

static int g_pass = 0, g_fail = 0;
static void record(const std::string& name, bool passed,
                   const std::string& detail = "") {
    std::cout << (passed ? "  PASS  " : "  FAIL  ") << name;
    if (!detail.empty()) std::cout << " — " << detail;
    std::cout << "\n";
    if (passed) ++g_pass; else ++g_fail;
}

static bool bridge(DalvikExecutionEngine& e, const std::string& cls,
                   const std::string& m, const std::vector<DalvikValue>& args,
                   DalvikValue& out, ApiCallTrace::Status& st) {
    return e.bridge_to_api(cls, m, args, out, st, 0);
}

int main() {
    std::cout << "── M28 #757 audit: the performClick dead-arm law\n";

    // R1 — the real descriptor.
    {
        DalvikExecutionEngine engine;
        auto& heap = engine.get_heap_public();
        const uint32_t view_id = heap.allocate("Landroid/view/View;", 0, 0);
        DalvikValue out;
        ApiCallTrace::Status st = ApiCallTrace::Status::STUBBED;
        const bool claimed = bridge(engine, "Landroid/view/View;",
                                    "performClick",
                                    {DalvikValue::make_object(
                                        view_id, "Landroid/view/View;")},
                                    out, st);
        const bool ok = claimed &&
                        out.type == DalvikType::BOOLEAN &&
                        out.bool_val == false &&
                        st == ApiCallTrace::Status::IMPLEMENTED;
        record("R1 performClick on Landroid/view/View; routes the engine arm",
               ok,
               ok ? "handled=false (no listener), IMPLEMENTED"
                  : "the arm did not claim the call (the dead-gate face)");
    }

    // R2 — the TextView receiver (framework-ancestry subclass route).
    {
        DalvikExecutionEngine engine;
        auto& heap = engine.get_heap_public();
        const uint32_t tv_id = heap.allocate("Landroid/widget/TextView;", 0, 0);
        DalvikValue out;
        ApiCallTrace::Status st = ApiCallTrace::Status::STUBBED;
        const bool claimed = bridge(engine, "Landroid/widget/TextView;",
                                    "performClick",
                                    {DalvikValue::make_object(
                                        tv_id, "Landroid/widget/TextView;")},
                                    out, st);
        const bool ok = claimed &&
                        out.type == DalvikType::BOOLEAN &&
                        out.bool_val == false &&
                        st == ApiCallTrace::Status::IMPLEMENTED;
        record("R2 performClick on Landroid/widget/TextView; (subclass route)",
               ok,
               ok ? "handled=false (no listener), IMPLEMENTED"
                  : "the ancestry gate missed the widget receiver");
    }

    std::cout << (g_fail == 0 ? "ALL PASS" : "HAS FAILURES")
              << " — " << g_pass << " passed, " << g_fail << " failed\n";
    return g_fail == 0 ? 0 : 1;
}
