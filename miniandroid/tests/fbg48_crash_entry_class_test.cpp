// F-BG-48 (ANDROID-RUNTIME-06) — crash.log entry classification.
//
// The forensic ring mixes two dispositions. Labelling both
// "EXC-UNCAUGHT-TOP" invented uncaught failures from ordinary Dalvik
// unwinding (F-BG-47 read Kotlin's AbortFlowException propagation steps as
// an escape frontier; measured disposition: caught by
// FlowKt__ReduceKt.first after 8 propagation steps).
//
// Laws pinned here:
//   L1 a mid-stack propagation record keeps its own type
//   L2 a true app-boundary escape keeps the ART process-death bucket
//   L3 an unknown shape keeps the historical bucket (no silent recategorisation)
//   L4 prefix look-alikes do not match (exact marker law)
//   L5 classification is pure: identical input → identical answer
//   L6 a boundary escape is NEVER reported as propagation (no over-correction)

#include <diagnostics/crash_entry_class.h>

#include <cstdio>
#include <string>

using miniandroid::diagnostics::classify_uncaught_log_entry;

namespace {
int g_fail = 0, g_pass = 0;
void check(bool ok, const char* what) {
    if (ok) { ++g_pass; return; }
    ++g_fail;
    std::printf("FAIL: %s\n", what);
}
}  // namespace

int main() {
    // L1 — measured real shape (com.better.alarm, F-BG-47/F-BG-48 runs).
    check(std::string(classify_uncaught_log_entry(
              "[EXC-UNWIND] Lkotlinx/coroutines/flow/internal/AbortFlowException;"
              " unwound Lkotlinx/coroutines/flow/StateFlowImpl$collect$1;"
              ".invokeSuspend invoke_pc=0xf depth=82")) == "EXC-UNWIND-PROPAGATE",
          "L1: mid-stack propagation keeps its own type");

    // L2 — a real boundary escape.
    check(std::string(classify_uncaught_log_entry(
              "[EXC-UNCAUGHT-TOP] Ljava/lang/NullPointerException; escaped the"
              " app boundary at Lcom/x/Y;.run invoke_pc=0x12 depth=1"
              " [APP-BOUNDARY]")) == "EXC-UNCAUGHT-TOP",
          "L2: app-boundary escape keeps the process-death bucket");

    // L3 — unknown shapes never silently change category.
    check(std::string(classify_uncaught_log_entry("random diagnostic line")) ==
              "EXC-UNCAUGHT-TOP",
          "L3: unknown shape keeps the historical bucket");
    check(std::string(classify_uncaught_log_entry("")) == "EXC-UNCAUGHT-TOP",
          "L3: empty entry keeps the historical bucket");

    // L4 — exact marker law: look-alikes are not propagation records.
    check(std::string(classify_uncaught_log_entry("[EXC-UNWINDX] foo")) ==
              "EXC-UNCAUGHT-TOP",
          "L4: prefix look-alike is not classified as propagation");
    check(std::string(classify_uncaught_log_entry(" [EXC-UNWIND] leading space")) ==
              "EXC-UNCAUGHT-TOP",
          "L4: marker must start the entry");

    // L5 — purity.
    const std::string e = "[EXC-UNWIND] X unwound Y pc=0x1 depth=3";
    check(std::string(classify_uncaught_log_entry(e)) ==
              std::string(classify_uncaught_log_entry(e)),
          "L5: classification is pure");

    // L6 — over-correction guard: a boundary escape must never be
    // reclassified as propagation (that would hide real process death).
    const std::string boundary =
        "[EXC-UNCAUGHT-TOP] LE; escaped the app boundary at LA;.b pc=0x0 depth=1";
    check(std::string(classify_uncaught_log_entry(boundary)) !=
              "EXC-UNWIND-PROPAGATE",
          "L6: boundary escape is never downgraded to propagation");

    std::printf("F-BG-48 crash entry classification: %d passed, %d failed\n",
                g_pass, g_fail);
    return g_fail == 0 ? 0 : 1;
}
