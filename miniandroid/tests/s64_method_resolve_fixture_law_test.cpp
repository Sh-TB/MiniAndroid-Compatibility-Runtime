// s64 — the fixture-resolution law (WAVE3, TR-770-6, #769)
//
// The wave-3 root cause: EVERY unit fixture (the execute_method callers
// with in-memory DexReport tables and empty per_dex_raw_data_) starved in
// method_resolve_entry — the LANE-B dex_cap == 0 branch answered the static
// <unknown> sentinel for EVERY resolve, so every fixture invoke dispatched
// to <unknown>.<unknown> : <unknown> (proto ()V) and move-result read VOID
// (ret_type=13). The fixtures were RIGHT the whole time (since 2026-11-11):
// r25 2/12, s234 4/15, s235 5/17, s236 16/17 were all this ONE defect.
//
// The fix (dalvik_engine_core.cpp + the dormant dalvik_engine.cpp mirror):
// when dex_cap == 0 AND dex_report_->method_ids is non-empty AND
// dex_index == 0, size cache lane 0 by the REPORT's method_ids.size() and
// let resolve_*_uncached's merged-report fallback answer. LANE-B's
// anti-bad_alloc law is INTACT: garbage dex_index / method_idx still
// receive the sentinel with the [LANE-B-OOB] diagnostic.
//
// This law test pins the contract with 10 checks:
//   L1 (×3)  every registered fixture midx resolves a REAL name / class /
//            proto — never "<unknown>", never the ()V starvation proto
//   L2       the invoked callee body actually EXECUTES and returns INT32
//            (the pre-fix VOID face ret_type=13 is the starvation signature)
//   L3 (×2)  the cell answers the ART-law value, including the runtime-
//            override dispatch face (the r25 family)
//   L4       the steady-state second resolve is cache-stable (identical)
//   L5 (×2)  the LANE-B sentinel law survives: garbage dex_index and
//            garbage method_idx still answer "<unknown>"
#include "../src/dex/dalvik_engine_impl.h"

#include <cstdint>
#include <iostream>
#include <string>
#include <vector>

using miniandroid::dalvik::DalvikExecutionEngine;
using miniandroid::dalvik::DalvikExecutionResult;
using miniandroid::dalvik::InstructionTrace;
using miniandroid::dex::ClassInfo;
using miniandroid::dex::DexMethodId;
using miniandroid::dex::DexReport;
using miniandroid::dex::MethodInfo;

namespace opc {
constexpr uint16_t CONST          = 0x14;  // 31i
constexpr uint16_t MOVE_RESULT     = 0x0A;  // 11x
constexpr uint16_t RETURN          = 0x0F;  // 11x
constexpr uint16_t NEW_INSTANCE    = 0x22;  // 21c
constexpr uint16_t INVOKE_VIRTUAL  = 0x6E;  // 35c
}  // namespace opc

static int g_pass = 0, g_fail = 0;

static void record(const std::string& name, bool passed,
                   const std::string& detail) {
    std::cout << (passed ? "  PASS  " : "  FAIL  ") << name;
    if (!detail.empty()) std::cout << " — " << detail;
    std::cout << "\n";
    passed ? ++g_pass : ++g_fail;
}

static uint16_t w11x(uint8_t reg, uint16_t op) {
    return static_cast<uint16_t>((reg << 8) | op);
}
static void emit_const(std::vector<uint16_t>& c, uint8_t reg, int32_t imm) {
    c.push_back(w11x(reg, opc::CONST));
    uint32_t u = static_cast<uint32_t>(imm);
    c.push_back(static_cast<uint16_t>(u & 0xFFFF));
    c.push_back(static_cast<uint16_t>(u >> 16));
}
static void emit_new_instance(std::vector<uint16_t>& c, uint8_t reg,
                              uint16_t type_idx) {
    c.push_back(w11x(reg, opc::NEW_INSTANCE));
    c.push_back(type_idx);
}
static void emit_invoke(std::vector<uint16_t>& c, uint16_t op,
                        const std::vector<uint8_t>& regs,
                        uint16_t method_idx) {
    uint16_t word0 = static_cast<uint16_t>(
        (static_cast<uint16_t>(regs.size()) << 12) | op);
    uint16_t word2 = 0;
    for (size_t i = 0; i < 4 && i < regs.size(); ++i)
        word2 |= static_cast<uint16_t>(regs[i] << (4 * i));
    c.push_back(word0);
    c.push_back(method_idx);
    c.push_back(word2);
}

// The id-table builder (the r25 pattern — snapshot AFTER all registrations).
struct MethodIds {
    std::vector<DexMethodId> ids;
    std::vector<std::string> types;
    std::vector<std::string> strings;
    uint16_t add(const std::string& class_desc, const std::string& name) {
        auto add_in = [](std::vector<std::string>& v, const std::string& s) {
            for (size_t i = 0; i < v.size(); ++i)
                if (v[i] == s) return static_cast<uint16_t>(i);
            v.push_back(s);
            return static_cast<uint16_t>(v.size() - 1);
        };
        uint16_t ci = add_in(types, class_desc);
        uint16_t ni = add_in(strings, name);
        ids.push_back(DexMethodId{ci, 0, ni});
        return static_cast<uint16_t>(ids.size() - 1);
    }
    uint16_t type_idx(const std::string& t) {
        for (size_t i = 0; i < types.size(); ++i)
            if (types[i] == t) return static_cast<uint16_t>(i);
        types.push_back(t);
        return static_cast<uint16_t>(types.size() - 1);
    }
};

static MethodInfo make_static(const std::string& name,
                              const std::vector<uint16_t>& code) {
    MethodInfo mi;
    mi.name = name;
    mi.descriptor = "()I";
    mi.defining_class = "LSemTest;";
    mi.registers_size = 8;
    mi.ins_size = 0;
    mi.outs_size = 5;
    mi.bytecode = code;
    return mi;
}

// World: LA.m()I = 41; LB extends LA overrides m()I = 42, n()I = 7;
// LSemTest.main bodies invoke through the registered midx table.
static DexReport build_world(MethodIds& mid) {
    const uint16_t m_a = mid.add("LA;", "m");   // idx 0
    const uint16_t m_b = mid.add("LB;", "m");   // idx 1
    const uint16_t n_b = mid.add("LB;", "n");   // idx 2
    const uint16_t t_a = mid.type_idx("LA;");
    const uint16_t t_b = mid.type_idx("LB;");
    const uint16_t t_sem = mid.type_idx("LSemTest;");
    (void)t_a; (void)t_sem;
    DexReport report;

    // LA; — base, m()I = 41
    {
        ClassInfo ci;
        ci.name = "LA;";
        ci.superclass_name = "Ljava/lang/Object;";
        MethodInfo m;
        m.name = "m";
        m.descriptor = "()I";
        m.defining_class = "LA;";
        m.registers_size = 8;
        m.ins_size = 1;
        m.outs_size = 1;
        emit_const(m.bytecode, 0, 41);
        m.bytecode.push_back(w11x(0, opc::RETURN));
        m.code_offset = 1;
        ci.virtual_methods.push_back(m);
        report.classes.push_back(ci);
    }
    // LB; extends LA; — m()I = 42 (the override), n()I = 7
    {
        ClassInfo ci;
        ci.name = "LB;";
        ci.superclass_name = "LA;";
        MethodInfo m;
        m.name = "m";
        m.descriptor = "()I";
        m.defining_class = "LB;";
        m.registers_size = 8;
        m.ins_size = 1;
        m.outs_size = 1;
        emit_const(m.bytecode, 0, 42);
        m.bytecode.push_back(w11x(0, opc::RETURN));
        m.code_offset = 1;
        ci.virtual_methods.push_back(m);
        MethodInfo n;
        n.name = "n";
        n.descriptor = "()I";
        n.defining_class = "LB;";
        n.registers_size = 8;
        n.ins_size = 1;
        n.outs_size = 1;
        emit_const(n.bytecode, 0, 7);
        n.bytecode.push_back(w11x(0, opc::RETURN));
        n.code_offset = 1;
        ci.virtual_methods.push_back(n);
        report.classes.push_back(ci);
    }
    // LSemTest; — the two entry bodies
    {
        ClassInfo ci;
        ci.name = "LSemTest;";
        ci.superclass_name = "Ljava/lang/Object;";
        MethodInfo body;
        body.name = "run_n";
        body.descriptor = "()I";
        body.defining_class = "LSemTest;";
        body.registers_size = 8;
        body.ins_size = 0;
        body.outs_size = 5;
        emit_new_instance(body.bytecode, 0, t_b);
        emit_invoke(body.bytecode, opc::INVOKE_VIRTUAL, {0}, n_b);
        body.bytecode.push_back(w11x(0, opc::MOVE_RESULT));
        body.bytecode.push_back(w11x(0, opc::RETURN));
        body.code_offset = 1;
        ci.direct_methods.push_back(body);

        MethodInfo body2;
        body2.name = "run_m_override";
        body2.descriptor = "()I";
        body2.defining_class = "LSemTest;";
        body2.registers_size = 8;
        body2.ins_size = 0;
        body2.outs_size = 5;
        emit_new_instance(body2.bytecode, 0, t_b);
        emit_invoke(body2.bytecode, opc::INVOKE_VIRTUAL, {0}, m_b);
        body2.bytecode.push_back(w11x(0, opc::MOVE_RESULT));
        body2.bytecode.push_back(w11x(0, opc::RETURN));
        body2.code_offset = 1;
        ci.direct_methods.push_back(body2);
        report.classes.push_back(ci);
    }
    (void)m_a;
    report.strings = mid.strings;
    report.types = mid.types;
    report.method_ids = mid.ids;
    return report;
}

static int run_cell(DalvikExecutionEngine& engine, DexReport& report,
                    const std::string& method_name, int64_t* out_val,
                    std::string* out_status) {
    MethodInfo* entry = nullptr;
    for (auto& ci : report.classes) {
        if (ci.name != "LSemTest;") continue;
        for (auto& m : ci.direct_methods)
            if (m.name == method_name) entry = &m;
    }
    if (!entry) return -1;
    DalvikExecutionResult r = engine.execute_method(*entry, report, {}, false);
    const InstructionTrace* ret = nullptr;
    for (const auto& t : r.instruction_traces)
        if (t.status == InstructionTrace::Status::HALT_RETURN)
            ret = &t;
    if (out_status) {
        *out_status = std::to_string(static_cast<int>(r.final_status));
        if (ret && ret->return_value)
            *out_status += " ret_type=" +
                           std::to_string(static_cast<int>(
                               ret->return_value->type));
    }
    if (!ret || !ret->return_value) return 0;
    const auto& v = *ret->return_value;
    using T = miniandroid::dalvik::DalvikType;
    if (v.type == T::INT32 || v.type == T::SHORT || v.type == T::BYTE)
        *out_val = v.int_val;
    else if (v.type == T::INT64)
        *out_val = v.long_val;
    else if (v.type == T::CHAR)
        *out_val = v.char_val;
    else
        return 0;
    return 1;
}

int main() {
    std::cout << "== s64_method_resolve_fixture_law_test — the WAVE3 "
                 "fixture-resolution starvation law (TR-770-6, #769) ==\n";
    DalvikExecutionEngine engine;
    engine.config_.trace_cap = 4000;

    MethodIds mid;
    mid.type_idx("LA;"); mid.type_idx("LB;"); mid.type_idx("LSemTest;");
    DexReport report = build_world(mid);

    // The engine must be bound to the report (execute_method does this on
    // entry; do one run first so the resolvers see the bound report, then
    // probe the resolve APIs — the same fixture shape the r25/s234/s235/
    // s236 family exercises).
    int64_t v = 0; std::string st;
    run_cell(engine, report, "run_n", &v, &st);

    // ── L0: a FRESH engine's FIRST resolve (cold cache, first touch) —
    // the true pre-fix starvation face (mid[0] class=<unknown> name=
    // <unknown> proto=<unknown> on every registered index) ──
    {
        DalvikExecutionEngine engine2;
        engine2.config_.trace_cap = 4000;
        int64_t got = 0; std::string s2;
        run_cell(engine2, report, "run_n", &got, &s2);  // binds the report
        const std::string n0 = engine2.resolve_method_name_for_dex(0, 0);
        const std::string c0 = engine2.resolve_method_class_for_dex(0, 0);
        const std::string p0 = engine2.resolve_method_proto_for_dex(0, 0);
        record("l0_fresh_engine_first_touch",
               n0 == "m" && c0 == "LA;" && p0 == "()I",
               "fresh engine midx0 → " + c0 + "." + n0 + " " + p0);
    }

    // ── L1: every registered midx resolves REAL class/name/proto ──
    // (pre-fix: ALL answered "<unknown>" — the r25_probe face "mid[0]
    //  class=<unknown> name=<unknown> proto=<unknown>")
    struct Expect { uint16_t midx; const char* cls; const char* name; };
    const Expect rows[] = {{0, "LA;", "m"}, {1, "LB;", "m"}, {2, "LB;", "n"}};
    for (int i = 0; i < 3; ++i) {
        const std::string name =
            engine.resolve_method_name_for_dex(rows[i].midx, 0);
        const std::string cls =
            engine.resolve_method_class_for_dex(rows[i].midx, 0);
        const std::string proto =
            engine.resolve_method_proto_for_dex(rows[i].midx, 0);
        record(std::string("l1_real_resolve_midx") + char('0' + i),
               name == rows[i].name && cls == rows[i].cls &&
                   proto == "()I",
               "name=" + name + " cls=" + cls + " proto=" + proto);
    }

    // ── L2: the invoked callee body EXECUTES and returns INT32 ──
    // (pre-fix signature: status=SUCCESS but move-result read VOID —
    //  ret_type=13 (DalvikType::VOID_) — the callee never ran)
    {
        int64_t got = 0; std::string status;
        int rc = run_cell(engine, report, "run_n", &got, &status);
        bool type_ok = status.find("ret_type=1") != std::string::npos;
        record("l2_callee_executes_int32", rc == 1 && type_ok,
               "rc=" + std::to_string(rc) + " status=" + status +
                   " (the VOID face ret_type=13 is the pre-fix signature)");
    }

    // ── L3a: the ART-law value through the direct callee ──
    {
        int64_t got = 0; std::string status;
        int rc = run_cell(engine, report, "run_n", &got, &status);
        record("l3a_art_value", rc == 1 && got == 7,
               "expected 7, got " +
                   (rc == 1 ? std::to_string(got)
                            : "<no-return status=" + status + ">"));
    }
    // ── L3b: runtime-override dispatch (the r25 family face) ──
    {
        int64_t got = 0; std::string status;
        int rc = run_cell(engine, report, "run_m_override", &got, &status);
        record("l3b_runtime_override_value", rc == 1 && got == 42,
               "expected 42 (the override, NOT 41), got " +
                   (rc == 1 ? std::to_string(got)
                            : "<no-return status=" + status + ">"));
    }

    // ── L4: cache steady state — the second resolve is identical ──
    {
        const std::string n1 = engine.resolve_method_name_for_dex(2, 0);
        const std::string c1 = engine.resolve_method_class_for_dex(2, 0);
        const std::string n2 = engine.resolve_method_name_for_dex(2, 0);
        const std::string c2 = engine.resolve_method_class_for_dex(2, 0);
        record("l4_cache_stable", n1 == n2 && c1 == c2 && n1 == "n" &&
                                      c1 == "LB;",
               "first=" + c1 + "." + n1 + " second=" + c2 + "." + n2);
    }

    // ── L5: the LANE-B sentinel law survives the fixture fix ──
    // (garbage dex_index / method_idx still answer <unknown>; the
    //  anti-bad_alloc bound is the report table, never grown past)
    {
        const std::string gn = engine.resolve_method_name_for_dex(0, 9);
        record("l5a_garbage_dex_sentinel", gn == "<unknown>",
               "resolve(dex=9) → " + gn);
    }
    {
        const std::string gm =
            engine.resolve_method_name_for_dex(0xFFFFF0, 0);
        record("l5b_garbage_midx_sentinel", gm == "<unknown>",
               "resolve(method_idx=0xFFFFF0) → " + gm);
    }

    std::cout << "\n== " << g_pass << " passed / " << g_fail
              << " failed ==\n";
    return g_fail == 0 ? 0 : 1;
}
