#pragma once
// ============================================================================
// F-BG-48 (ANDROID-RUNTIME-06) — crash.log entry classification.
//
// The engine keeps ONE bounded forensic ring (`uncaught_in_flight_log()`)
// holding two DIFFERENT dispositions:
//   [EXC-UNWIND] ...       a mid-stack propagation step: the frame declared
//                          no covering handler, so the exception continued
//                          to the next outer invoke site. This is normal
//                          Dalvik unwinding — the exception may still be
//                          caught further up (measured: Kotlin's
//                          FlowKt__ReduceKt.first catches its own
//                          AbortFlowException after 8 such steps).
//   [EXC-UNCAUGHT-TOP] ... no DEX frame remained to search: ART would kill
//                          the process here. This is the app-boundary escape
//                          the ART honesty metric counts.
//
// Reporting both under the single type "EXC-UNCAUGHT-TOP" fabricates
// uncaught failures out of ordinary control flow (F-BG-47 read the
// AbortFlowException propagation steps as an escape frontier). The
// classifier below keeps the two dispositions apart without touching the
// metric itself (`uncaught_in_flight_count_` already counts only boundary
// escapes).
// ============================================================================

#include <string>

namespace miniandroid {
namespace diagnostics {

inline const char* classify_uncaught_log_entry(const std::string& entry) {
    // Exact marker prefixes only — an unknown shape keeps the historical
    // bucket so no evidence can silently change category.
    if (entry.rfind("[EXC-UNCAUGHT-TOP]", 0) == 0) return "EXC-UNCAUGHT-TOP";
    if (entry.rfind("[EXC-UNWIND]", 0) == 0) return "EXC-UNWIND-PROPAGATE";
    return "EXC-UNCAUGHT-TOP";
}

}  // namespace diagnostics
}  // namespace miniandroid
