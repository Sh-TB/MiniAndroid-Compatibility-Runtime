// c10_constructor_execution_law_test.cpp — C10 (M69, #373)
//
// THE LAW: constructors are resolved by (name, proto) and ALWAYS RUN.
// A loop guard may fire only on a GENUINE CYCLE (the same (class,
// method) re-entered while an earlier frame of it is still active) —
// never on a class-name substring. The four EXP-058 name-based
// constructor suppression gates (EmojiInputFilter / HelperInternal19 /
// SkippingHelper19 / HelperInternal) refused the constructor dispatch
// BEFORE the class lookup, handing every consumer a zero-filled object
// (BatteryIndicator: mHelperDelegate never assigned →
// HelperInternal19.setEnabled on a null → the "ActionBar is null"
// family). This test pins the post-fix behavior with REAL crafted DEX
// bytecode driven through the actual invoke-direct dispatch (the same
// seam the gates lived in — try_recursive_invoke):
//
//   R1..R4  a class whose descriptor carries each gated spelling
//           (the REAL androidx spellings) gets its <init> EXECUTED:
//           the crafted body writes a distinct int field through iput
//           and the field readback proves the body ran (pre-fix: the
//           gate returned false and the field stayed 0);
//   R5      field-initialization fidelity + legitimate REPETITION: the
//           same constructor invoked for 10 FRESH receivers from
//           disjoint driver frames initializes EVERY receiver (the
//           old EXP-058 lifetime-counter flaw shape — legitimate
//           repeated invocation is not a cycle);
//   R6      legal constructor DELEGATION runs (the F-023 ctor-chain
//           exemption): <init>(TextView) delegates to the overloaded
//           <init>(TextView, I) and BOTH bodies' field writes land;
//   R7      bounded payload-distinct recursion completes cleanly: a
//           static countdown run(n) → run(n-1) … 0 runs to its base
//           case inside the F-C4-543 active-depth guard (no premature
//           stub, no hang) — genuine cycles stay bounded by the guard
//           family + the MAX_RECURSION_DEPTH backstop. (An INFINITE
//           self-delegating constructor is ILLEGAL DEX — the verifier
//           forbids ctor cycles — and is not a lawful fixture; the
//           engine's bound for it is the C++ stack, a pre-existing
//           documented property, not something C10 changed.)
//
// Exit 0 iff all rows PASS.
#include "../src/dex/dalvik_engine_impl.h"
#include "../src/dex/dex_parser.h"

#include <cstdint>
#include <iostream>
#include <string>
#include <vector>

using miniandroid::dalvik::DalvikExecutionEngine;
using miniandroid::dalvik::DalvikExecutionResult;
using miniandroid::dalvik::DalvikType;
using miniandroid::dalvik::DalvikValue;
using miniandroid::dex::ClassInfo;
using miniandroid::dex::DexFieldId;
using miniandroid::dex::DexMethodId;
using miniandroid::dex::DexReport;
using miniandroid::dex::MethodInfo;

static int g_pass = 0, g_fail = 0;
static void record(const std::string& name, bool passed,
                   const std::string& detail = "") {
    std::cout << (passed ? "  PASS  " : "  FAIL  ") << name;
    if (!detail.empty()) std::cout << " — " << detail;
    std::cout << "\n";
    if (passed) ++g_pass; else ++g_fail;
}

// ── opcode encoders (the s271/m43 shapes) ─────────────────────────────────
static void emit_const(std::vector<uint16_t>& c, uint8_t reg, int32_t imm) {
    c.push_back(static_cast<uint16_t>((reg << 8) | 0x14));  // const (31i)
    c.push_back(static_cast<uint16_t>(imm & 0xFFFF));
    c.push_back(static_cast<uint16_t>((imm >> 16) & 0xFFFF));
}
static void emit_invoke_direct(std::vector<uint16_t>& c,
                               const std::vector<uint8_t>& regs,
                               uint16_t method_idx) {
    const uint16_t word0 = static_cast<uint16_t>(
        (static_cast<uint16_t>(regs.size()) << 12) | 0x70u);  // invoke-direct
    uint16_t word2 = 0;
    for (size_t i = 0; i < 4 && i < regs.size(); ++i)
        word2 = static_cast<uint16_t>(word2 | (regs[i] << (4 * i)));
    c.push_back(word0);
    c.push_back(method_idx);
    c.push_back(word2);
}
static void emit_iput(std::vector<uint16_t>& c, uint8_t val_reg,
                      uint8_t obj_reg, uint16_t field_idx) {
    // 22x: B|A|op CCCC — A = value reg, B = object reg
    c.push_back(static_cast<uint16_t>((obj_reg << 12) | (val_reg << 8) |
                                      0x59));  // iput
    c.push_back(field_idx);
}

// ── fixture tables (ALL ids registered before the first execute — the
//    method_resolve_cache_ lane-sizing law, the s271 pattern) ──────────────
struct Tables {
    std::vector<DexMethodId> method_ids;
    std::vector<DexFieldId> field_ids;
    std::vector<std::string> types;
    std::vector<std::string> strings;
    uint16_t str(const std::string& s) {
        for (size_t i = 0; i < strings.size(); i++)
            if (strings[i] == s) return static_cast<uint16_t>(i);
        strings.push_back(s);
        return static_cast<uint16_t>(strings.size() - 1);
    }
    uint16_t type(const std::string& t) {
        for (size_t i = 0; i < types.size(); i++)
            if (types[i] == t) return static_cast<uint16_t>(i);
        types.push_back(t);
        return static_cast<uint16_t>(types.size() - 1);
    }
    uint16_t method(const std::string& cls, const std::string& name) {
        const uint16_t ci = type(cls);
        const uint16_t ni = str(name);
        method_ids.push_back(DexMethodId{ci, 0, ni});
        return static_cast<uint16_t>(method_ids.size() - 1);
    }
    uint16_t field(const std::string& cls, const std::string& ftype,
                   const std::string& name) {
        const uint16_t ci = type(cls);
        const uint16_t ti = type(ftype);
        const uint16_t ni = str(name);
        field_ids.push_back(DexFieldId{ci, ti, ni});
        return static_cast<uint16_t>(field_ids.size() - 1);
    }
};

int main() {
    std::cout << "== c10_constructor_execution_law (C10, #373) ==\n";

    Tables t;
    // The four REAL androidx spellings the gates matched (plus the
    // dummy param type and the self-recursor).
    const std::string kFilter =
        "Landroidx/appcompat/widget/AppCompatEditText$EmojiInputFilter;";
    const std::string kInternal19 =
        "Landroidx/core/text/EmojiTextViewHelper$HelperInternal19;";
    const std::string kSkipping19 =
        "Landroidx/core/text/EmojiTextViewHelper$SkippingHelper19;";
    const std::string kInternal =
        "Landroidx/core/text/EmojiTextViewHelper$HelperInternal;";
    const std::string kBase = "Ltest/Base;";
    const std::string kDriver = "LC10Drv;";
    const std::string kParam = "Landroid/widget/TextView;";

    const uint16_t m_filter_ctor = t.method(kFilter, "<init>");
    const uint16_t m_internal19_ctor = t.method(kInternal19, "<init>");
    const uint16_t m_skipping19_ctor = t.method(kSkipping19, "<init>");
    const uint16_t m_internal_ctor = t.method(kInternal, "<init>");
    const uint16_t m_base_ctor = t.method(kBase, "<init>");
    const uint16_t m_count = t.method(kSkipping19, "count");
    const uint16_t f_filter = t.field(kFilter, "I", "mInitMark");
    const uint16_t f_internal19 = t.field(kInternal19, "I", "mInitMark");
    const uint16_t f_skipping19 = t.field(kSkipping19, "I", "mInitMark");
    const uint16_t f_internal = t.field(kInternal, "I", "mInitMark");
    const uint16_t f_overload = t.field(kBase, "I", "mBaseMark");
    const uint16_t f_count = t.field(kSkipping19, "I", "mCount");

    DalvikExecutionEngine engine;
    engine.config_.trace_cap = 4000;
    auto& heap = engine.get_heap_public();

    static DexReport rep;
    rep.method_ids = t.method_ids;
    rep.field_ids = t.field_ids;
    rep.types = t.types;
    rep.strings = t.strings;

    // Crafted ctor bodies: <init>(Landroid/widget/TextView;)V —
    //   const v0, MARK ; iput v0, p0, field ; return-void
    // (registers 4, ins 2: p0 = v2 receiver, p1 = v3 TextView)
    auto make_ctor = [&](const std::string& cls, uint16_t field_idx,
                         int32_t mark) {
        MethodInfo m;
        m.name = "<init>";
        m.descriptor = "(Landroid/widget/TextView;)V";
        m.defining_class = cls;
        m.registers_size = 4;
        m.ins_size = 2;
        m.outs_size = 0;
        emit_const(m.bytecode, 0, mark);
        emit_iput(m.bytecode, 0, 2, field_idx);
        m.bytecode.push_back(0x0E);  // return-void
        m.code_offset = 1;
        return m;
    };
    // The kInternal ctor DELEGATES to its SUPER constructor (legal
    // Java/Kotlin constructor chaining — the F-023 exemption): writes
    // its own mark, then invoke-directs Ltest/Base;.<init>(TextView, I)
    // which writes the base mark.
    MethodInfo internal_ctor;
    internal_ctor.name = "<init>";
    internal_ctor.descriptor = "(Landroid/widget/TextView;)V";
    internal_ctor.defining_class = kInternal;
    internal_ctor.registers_size = 4;
    internal_ctor.ins_size = 2;
    internal_ctor.outs_size = 3;
    emit_const(internal_ctor.bytecode, 0, 4);
    emit_iput(internal_ctor.bytecode, 0, 2, f_internal);
    {   // const v1, 77 ; invoke-direct {v2, v3, v1}, Base.<init>(TV, I)
        internal_ctor.bytecode.push_back(
            static_cast<uint16_t>((1u << 8) | 0x14));
        internal_ctor.bytecode.push_back(77);
        internal_ctor.bytecode.push_back(0);
        const uint16_t w0 =
            static_cast<uint16_t>((3u << 12) | 0x70u);
        const uint16_t w2 = static_cast<uint16_t>(
            (2u << 0) | (3u << 4) | (1u << 8));
        internal_ctor.bytecode.push_back(w0);
        internal_ctor.bytecode.push_back(m_base_ctor);
        internal_ctor.bytecode.push_back(w2);
    }
    internal_ctor.bytecode.push_back(0x0E);
    internal_ctor.code_offset = 1;
    // The BASE <init>(TextView, I): writes mBaseMark = 555 + the int arg
    // (registers 5, ins 3: p0=v2, p1=v3, p2=v4).
    MethodInfo base_ctor;
    base_ctor.name = "<init>";
    base_ctor.descriptor = "(Landroid/widget/TextView;I)V";
    base_ctor.defining_class = kBase;
    base_ctor.registers_size = 5;
    base_ctor.ins_size = 3;
    base_ctor.outs_size = 0;
    emit_const(base_ctor.bytecode, 0, 555);
    {   // add-int v0, v0, v4 (23x: word0 = A<<12 | B<<8 | op, word1 = C)
        base_ctor.bytecode.push_back(static_cast<uint16_t>(
            (0u << 12) | (0u << 8) | 0x90));
        base_ctor.bytecode.push_back(4);
    }
    emit_iput(base_ctor.bytecode, 0, 2, f_overload);
    base_ctor.bytecode.push_back(0x0E);
    base_ctor.code_offset = 1;
    // The payload-distinct countdown: count(I)V on kSkipping19 —
    // mCount++ then, if n != 0, count(n-1).
    MethodInfo count_m;
    count_m.name = "count";
    count_m.descriptor = "(I)V";
    count_m.defining_class = kSkipping19;
    count_m.registers_size = 6;
    count_m.ins_size = 2;
    count_m.outs_size = 2;
    {   // registers_size 6, ins_size 2: this = v4, n = v5.
        // iget v0, v4, f_count
        count_m.bytecode.push_back(
            static_cast<uint16_t>((4u << 12) | (0u << 8) | 0x52));
        count_m.bytecode.push_back(f_count);
        // add-int/lit8 v0, v0, 1
        count_m.bytecode.push_back(static_cast<uint16_t>((0u << 8) | 0xD8));
        count_m.bytecode.push_back(
            static_cast<uint16_t>((1u << 8) | 0u));
        // iput v0, v4, f_count
        count_m.bytecode.push_back(
            static_cast<uint16_t>((4u << 12) | (0u << 8) | 0x59));
        count_m.bytecode.push_back(f_count);
        // if-eqz v5, +7 (to return-void at u13)
        count_m.bytecode.push_back(static_cast<uint16_t>((5u << 8) | 0x38));
        count_m.bytecode.push_back(7);
        // add-int/lit8 v1, v5, -1
        count_m.bytecode.push_back(static_cast<uint16_t>((1u << 8) | 0xD8));
        count_m.bytecode.push_back(
            static_cast<uint16_t>((0xFFu << 8) | 5u));
        // invoke-virtual {v4, v1}, m_count
        const uint16_t w0 = static_cast<uint16_t>((2u << 12) | 0x6Eu);
        const uint16_t w2 =
            static_cast<uint16_t>((4u << 0) | (1u << 4));
        count_m.bytecode.push_back(w0);
        count_m.bytecode.push_back(m_count);
        count_m.bytecode.push_back(w2);
        // return-void
        count_m.bytecode.push_back(0x0E);
    }
    count_m.code_offset = 1;

    {
        ClassInfo c;
        c.name = kFilter;
        c.superclass_name = "Ljava/lang/Object;";
        c.direct_methods.push_back(make_ctor(kFilter, f_filter, 1));
        rep.classes.push_back(c);
    }
    {
        ClassInfo c;
        c.name = kInternal19;
        c.superclass_name = "Ljava/lang/Object;";
        c.direct_methods.push_back(make_ctor(kInternal19, f_internal19, 2));
        rep.classes.push_back(c);
    }
    {
        ClassInfo c;
        c.name = kSkipping19;
        c.superclass_name = "Ljava/lang/Object;";
        c.direct_methods.push_back(make_ctor(kSkipping19, f_skipping19, 3));
        c.virtual_methods.push_back(count_m);
        rep.classes.push_back(c);
    }
    {
        ClassInfo c;
        c.name = kInternal;
        c.superclass_name = kBase;
        c.direct_methods.push_back(internal_ctor);
        rep.classes.push_back(c);
    }
    {
        ClassInfo c;
        c.name = kBase;
        c.superclass_name = "Ljava/lang/Object;";
        c.direct_methods.push_back(base_ctor);
        rep.classes.push_back(c);
    }

    // The DRIVER: a static run(obj, tv) whose body invoke-directs the
    // target ctor — the REAL dispatch seam (try_recursive_invoke), the
    // exact place the gates refused the call.
    auto make_driver = [&](const std::string& name, uint16_t ctor_idx) {
        MethodInfo d;
        d.name = name;
        d.descriptor = "(Ljava/lang/Object;Landroid/widget/TextView;)V";
        d.defining_class = kDriver;
        d.registers_size = 4;
        d.ins_size = 2;
        d.outs_size = 2;
        d.is_static = true;
        emit_invoke_direct(d.bytecode, {2, 3}, ctor_idx);
        d.bytecode.push_back(0x0E);
        d.code_offset = 1;
        return d;
    };
    MethodInfo drv_filter = make_driver("runFilter", m_filter_ctor);
    MethodInfo drv_internal19 = make_driver("runInternal19", m_internal19_ctor);
    MethodInfo drv_skipping19 =
        make_driver("runSkipping19", m_skipping19_ctor);
    MethodInfo drv_internal = make_driver("runInternal", m_internal_ctor);
    MethodInfo drv_deleg = make_driver("runDeleg", m_internal_ctor);
    // the countdown driver: run(obj, n) → invoke-virtual obj.count(n)
    MethodInfo drv_count;
    drv_count.name = "runCount";
    drv_count.descriptor = "(Ljava/lang/Object;I)V";
    drv_count.defining_class = kDriver;
    drv_count.registers_size = 4;
    drv_count.ins_size = 2;
    drv_count.outs_size = 2;
    drv_count.is_static = true;
    {   // invoke-virtual {v2, v3}, m_count
        const uint16_t w0 = static_cast<uint16_t>((2u << 12) | 0x6Eu);
        const uint16_t w2 =
            static_cast<uint16_t>((2u << 0) | (3u << 4));
        drv_count.bytecode.push_back(w0);
        drv_count.bytecode.push_back(m_count);
        drv_count.bytecode.push_back(w2);
        drv_count.bytecode.push_back(0x0E);
    }
    drv_count.code_offset = 1;
    {
        ClassInfo c;
        c.name = kDriver;
        c.superclass_name = "Ljava/lang/Object;";
        c.direct_methods.push_back(drv_filter);
        c.direct_methods.push_back(drv_internal19);
        c.direct_methods.push_back(drv_skipping19);
        c.direct_methods.push_back(drv_internal);
        c.direct_methods.push_back(drv_deleg);
        c.direct_methods.push_back(drv_count);
        rep.classes.push_back(c);
    }

    // Install the report (the dummy-execute fixture law).
    {
        MethodInfo dummy;
        dummy.defining_class = "Lnone/None;";
        dummy.name = "none";
        engine.execute_method(dummy, rep, {}, false);
    }

    uint32_t tv_oid = heap.allocate(kParam, 0, 0);
    auto run_ctor_case = [&](const char* row_name, MethodInfo& drv,
                             const std::string& cls,
                             int32_t expect_mark) -> bool {
        uint32_t oid = heap.allocate(cls, 0, 0);
        std::vector<DalvikValue> ins{DalvikValue::make_object(oid, cls),
                                     DalvikValue::make_object(tv_oid, kParam)};
        DalvikExecutionResult r =
            engine.execute_method(drv, rep, ins, false);
        auto v = heap.get_object_field(oid, "mInitMark");
        const int32_t got = (v && v->type == DalvikType::INT32) ? v->int_val
                                                                : -99999;
        record(row_name, got == expect_mark,
               "field mInitMark " + std::to_string(got) + " == ctor mark " +
                   std::to_string(expect_mark) + " (status=" +
                   std::to_string(static_cast<int>(r.final_status)) + ")");
        return got == expect_mark;
    };

    // R1..R4: each formerly-gated constructor EXECUTES and initializes
    // its field (pre-fix discriminator: the gate returned false before
    // the class lookup and the field stayed 0).
    run_ctor_case("r1_emoji_input_filter_ctor_executes", drv_filter, kFilter, 1);
    run_ctor_case("r2_helper_internal19_ctor_executes", drv_internal19,
                  kInternal19, 2);
    run_ctor_case("r3_skipping_helper19_ctor_executes", drv_skipping19,
                  kSkipping19, 3);
    run_ctor_case("r4_helper_internal_ctor_executes", drv_internal,
                  kInternal, 4);

    // R5: legitimate REPETITION — the same constructor for 10 FRESH
    // receivers from disjoint driver frames initializes EVERY one (the
    // old EXP-058 lifetime-counter flaw shape: repeated invocation is
    // not a cycle and must never be stubbed).
    {
        int ok_n = 0;
        for (int i = 0; i < 10; i++) {
            uint32_t oid = heap.allocate(kFilter, 0, 0);
            std::vector<DalvikValue> ins{
                DalvikValue::make_object(oid, kFilter),
                DalvikValue::make_object(tv_oid, kParam)};
            engine.execute_method(drv_filter, rep, ins, false);
            auto v = heap.get_object_field(oid, "mInitMark");
            if (v && v->type == DalvikType::INT32 && v->int_val == 1)
                ok_n++;
        }
        record("r5_repeated_ctor_ten_receivers_all_initialized",
               ok_n == 10,
               std::to_string(ok_n) + "/10 receivers carry the ctor mark");
    }

    // R6: legal constructor DELEGATION runs — <init>(TextView) delegates
    // to the overloaded <init>(TextView, I); both bodies' field writes
    // land (the F-023 ctor-chain exemption keeps delegation running).
    {
        uint32_t oid = heap.allocate(kSkipping19, 0, 0);
        std::vector<DalvikValue> ins{
            DalvikValue::make_object(oid, kSkipping19),
            DalvikValue::make_object(tv_oid, kParam)};
        DalvikExecutionResult r =
            engine.execute_method(drv_deleg, rep, ins, false);
        auto v1 = heap.get_object_field(oid, "mInitMark");
        auto v2 = heap.get_object_field(oid, "mBaseMark");
        const int32_t g1 =
            (v1 && v1->type == DalvikType::INT32) ? v1->int_val : -99999;
        const int32_t g2 =
            (v2 && v2->type == DalvikType::INT32) ? v2->int_val : -99999;
        record("r6_ctor_delegation_runs",
               g1 == 4 && g2 == 555 + 77,
               "delegating ctor mark " + std::to_string(g1) +
                   " + super-ctor mark " + std::to_string(g2) +
                   " (555 + the chained int 77) both landed (status=" +
                   std::to_string(static_cast<int>(r.final_status)) + ")");
    }
    // R7: bounded payload-distinct recursion completes cleanly inside
    // the F-C4-543 guard family (no premature stub, no hang).
    {
        uint32_t box_oid = heap.allocate(kSkipping19, 0, 0);
        std::vector<DalvikValue> ins{DalvikValue::make_object(box_oid,
                                                              kSkipping19),
                                     DalvikValue::make_int(32)};
        DalvikExecutionResult r =
            engine.execute_method(drv_count, rep, ins, false);
        auto v = heap.get_object_field(box_oid, "mCount");
        const int32_t got =
            (v && v->type == DalvikType::INT32) ? v->int_val : -99999;
        record("r7_bounded_recursion_completes",
               got == 33,
               "32-level countdown completed, mCount=" +
                   std::to_string(got) +
                   " (status=" +
                   std::to_string(static_cast<int>(r.final_status)) + ")");
    }

    std::cout << (g_fail == 0 ? "ALL PASS" : "FAILURES") << " (" << g_pass
              << "/" << (g_pass + g_fail) << ")\n";
    return g_fail == 0 ? 0 : 1;
}
