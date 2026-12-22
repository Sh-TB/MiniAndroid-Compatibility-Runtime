// M47 DECIMALFORMAT LAW TEST — battery member #106 (M47: 106/106).
//
// WHY THIS TEST EXISTS (the AM-06 episode, #758): java.text.DecimalFormat
// was UNCLAIMED — <init> ran as a bare allocation and format(D)/format(J)
// answered null. AnotherMonitor vc10's dashboard rendered
// "Read interval: null s", "Memory nullkB", "null%" (the AM-06 display-
// cadence family): the first gather was LIVE (the inline Thread.start
// drain), the lists non-empty, the guards passed — only the formatter
// answered null. The reference shapes come from the app's own patterns:
// "##,###,##0" (kB), "##0.0" (percent), "0.#" (interval seconds), "00"
// (ServiceReader two-digit), plus the OpenJDK defaults and the setter
// family. Driven through the REAL bridge dispatch (bridge_to_api).
//
// Rows:
//   D1 <init>("##,###,##0") + format(J 3987120)  → "3,987,120"
//      (grouping size 3, minInt 1 — the MemTotal kB label)
//   D2 <init>("##0.0") + format(D 3.25)          → "3.2"
//      (HALF_EVEN on the exact binary value — BigDecimal.setScale law)
//   D3 <init>("##0.0") + format(D -3.25)         → "-3.2" (negative prefix)
//   D4 <init>("0.#") + format(D 0.5)             → "0.5" (maxFrac 1)
//   D5 <init>("0.#") + format(D 2.0)             → "2"   (minFrac 0 strips)
//   D6 <init>("00") + format(J 7)                → "07"  (minInt 2 zero-pad)
//   D7 default <init>() + format(D 1234.5678)    → "1,234.568"
//      (OpenJDK defaults: grouping on, maxFrac 3 — "#,##0.###")
//   D8 setMaximumFractionDigits(0) on "##0.0" + format(D 3.7) → "4"
//      (the setter family re-arms the pattern state)
//   D9 applyPattern("0.0") on a default ctor + format(D 0.05) → "0.1"
//      (HALF_EVEN: 0.05 exact-binary is above 0.05 → 0.1; glibc %.1f agrees)
//   D10 format(Object boxed Integer 7) on "00"   → "07"
//      (the F-NEW-141 box law: the "value" field)

#include "../src/dex/dalvik_engine_impl.h"
#include "../src/framework/android_shadows.h"
#include "../src/framework/heap_adapter.h"
#include "../src/framework/shadow_registry.h"

#include <cstdint>
#include <iostream>
#include <memory>
#include <string>
#include <vector>

using miniandroid::dalvik::DalvikExecutionEngine;
using miniandroid::dalvik::DalvikType;
using miniandroid::dalvik::DalvikValue;
using miniandroid::dalvik::ApiCallTrace;
namespace flw = miniandroid::framework;

static int g_pass = 0, g_fail = 0;
static void record(const std::string& name, bool passed,
                   const std::string& detail = "") {
    std::cout << (passed ? "[PASS] " : "[FAIL] ") << name;
    if (!passed && !detail.empty()) std::cout << " — " << detail;
    std::cout << "\n";
    passed ? ++g_pass : ++g_fail;
}

static bool bridge(DalvikExecutionEngine& e, const std::string& cls,
                   const std::string& m, const std::vector<DalvikValue>& args,
                   DalvikValue& out,
                   miniandroid::dalvik::ApiCallTrace::Status& st) {
    return e.bridge_to_api(cls, m, args, out, st, 0);
}

static std::string fmt(DalvikExecutionEngine& e, uint32_t dfid,
                       DalvikValue arg) {
    DalvikValue out;
    ApiCallTrace::Status st = ApiCallTrace::Status::MISSING;
    std::vector<DalvikValue> args{DalvikValue::make_object(
        dfid, "Ljava/text/DecimalFormat;")};
    args.push_back(arg);
    if (!bridge(e, "Ljava/text/DecimalFormat;", "format", args, out, st))
        return "<BRIDGE-MISS>";
    if (out.type != DalvikType::STRING_REF)
        return "<NOT-STRING type=" + std::to_string((int)out.type) + ">";
    return (std::string)out.string_val;
}

int main() {
    std::cout << "── M47: the java.text.DecimalFormat laws (AM-06, #758)\n";

    DalvikExecutionEngine engine;
    auto& heap = engine.get_heap_public();

    flw::ShadowRegistry registry;
    flw::register_platform_shadows(registry);
    auto heap_adapter =
        std::make_unique<flw::DalvikHeapAdapter>(&heap, &engine);
    registry.set_heap(heap_adapter.get());
    engine.set_shadow_registry(&registry);

    auto make_df = [&](const std::string& pattern) -> uint32_t {
        uint32_t dfid = heap.allocate("Ljava/text/DecimalFormat;", 0, 0);
        DalvikValue out;
        ApiCallTrace::Status st = ApiCallTrace::Status::MISSING;
        std::vector<DalvikValue> args{DalvikValue::make_object(
            dfid, "Ljava/text/DecimalFormat;")};
        if (!pattern.empty())
            args.push_back(DalvikValue::make_string(pattern, 0));
        bridge(engine, "Ljava/text/DecimalFormat;", "<init>", args, out, st);
        return dfid;
    };

    // D1 — grouping kB label
    {
        uint32_t df = make_df("##,###,##0");
        std::string got = fmt(engine, df, DalvikValue::make_long(3987120));
        record("D1 grouping '##,###,##0' format(J 3987120) → \"3,987,120\"",
               got == "3,987,120", "got \"" + got + "\"");
    }
    // D2 — HALF_EVEN percent
    {
        uint32_t df = make_df("##0.0");
        DalvikValue d;
        d.type = DalvikType::FLOAT64;
        d.double_val = 3.25;
        std::string got = fmt(engine, df, d);
        record("D2 '##0.0' format(D 3.25) → \"3.2\" (HALF_EVEN)",
               got == "3.2", "got \"" + got + "\"");
    }
    // D3 — negative prefix
    {
        uint32_t df = make_df("##0.0");
        DalvikValue d;
        d.type = DalvikType::FLOAT64;
        d.double_val = -3.25;
        std::string got = fmt(engine, df, d);
        record("D3 '##0.0' format(D -3.25) → \"-3.2\"",
               got == "-3.2", "got \"" + got + "\"");
    }
    // D4 — maxFrac 1 interval seconds
    {
        uint32_t df = make_df("0.#");
        DalvikValue d;
        d.type = DalvikType::FLOAT64;
        d.double_val = 0.5;
        std::string got = fmt(engine, df, d);
        record("D4 '0.#' format(D 0.5) → \"0.5\"",
               got == "0.5", "got \"" + got + "\"");
    }
    // D5 — minFrac 0 strips the trailing zero
    {
        uint32_t df = make_df("0.#");
        DalvikValue d;
        d.type = DalvikType::FLOAT64;
        d.double_val = 2.0;
        std::string got = fmt(engine, df, d);
        record("D5 '0.#' format(D 2.0) → \"2\"",
               got == "2", "got \"" + got + "\"");
    }
    // D6 — minInt 2 zero-pad (ServiceReader "00")
    {
        uint32_t df = make_df("00");
        std::string got = fmt(engine, df, DalvikValue::make_long(7));
        record("D6 '00' format(J 7) → \"07\"",
               got == "07", "got \"" + got + "\"");
    }
    // D7 — OpenJDK defaults (grouping on, maxFrac 3)
    {
        uint32_t df = make_df("");
        DalvikValue d;
        d.type = DalvikType::FLOAT64;
        d.double_val = 1234.5678;
        std::string got = fmt(engine, df, d);
        record("D7 default format(D 1234.5678) → \"1,234.568\"",
               got == "1,234.568", "got \"" + got + "\"");
    }
    // D8 — setMaximumFractionDigits(0) re-arms
    {
        uint32_t df = make_df("##0.0");
        DalvikValue out;
        ApiCallTrace::Status st = ApiCallTrace::Status::MISSING;
        std::vector<DalvikValue> sargs{DalvikValue::make_object(
            df, "Ljava/text/DecimalFormat;")};
        sargs.push_back(DalvikValue::make_int(0));
        bridge(engine, "Ljava/text/DecimalFormat;",
               "setMaximumFractionDigits", sargs, out, st);
        DalvikValue d;
        d.type = DalvikType::FLOAT64;
        d.double_val = 3.7;
        std::string got = fmt(engine, df, d);
        record("D8 setMaximumFractionDigits(0) '##0.0' format(D 3.7) → \"4\"",
               got == "4", "got \"" + got + "\"");
    }
    // D9 — applyPattern re-parse
    {
        uint32_t df = make_df("");
        DalvikValue out;
        ApiCallTrace::Status st = ApiCallTrace::Status::MISSING;
        std::vector<DalvikValue> pargs{DalvikValue::make_object(
            df, "Ljava/text/DecimalFormat;")};
        pargs.push_back(DalvikValue::make_string("0.0", 0));
        bridge(engine, "Ljava/text/DecimalFormat;", "applyPattern", pargs,
               out, st);
        DalvikValue d;
        d.type = DalvikType::FLOAT64;
        d.double_val = 0.05;
        std::string got = fmt(engine, df, d);
        record("D9 applyPattern(\"0.0\") format(D 0.05) → \"0.1\"",
               got == "0.1", "got \"" + got + "\"");
    }
    // D10 — format(Object) boxed Integer (the F-NEW-141 box law)
    {
        uint32_t df = make_df("00");
        uint32_t box = heap.allocate("Ljava/lang/Integer;", 0, 0);
        heap.set_object_field(box, "value", DalvikValue::make_int(7));
        std::string got = fmt(
            engine, df,
            DalvikValue::make_object(box, "Ljava/lang/Integer;"));
        record("D10 '00' format(Object Integer(7)) → \"07\"",
               got == "07", "got \"" + got + "\"");
    }

    std::cout << "── M47 DecimalFormat: " << g_pass << " pass, " << g_fail
              << " fail\n";
    return g_fail == 0 ? 0 : 1;
}
