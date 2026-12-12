// s271_rect_intersect_law_test.cpp — #374 / C10-HW (MISSION 14, 2026-12-13):
// the Rect/RectF copy-constructor + intersection law test, re-derived from
// the hardware coder's published spec (#374 comment 7612190530; their local
// commit 9c67d31d was never pushed — HTTP 403 — the same re-derivation
// doctrine as F-NEW-887 / S44).
//
// Law references (AOSP frameworks/base RectF.java / Rect.java):
//   * RectF() / Rect()                       → (0,0,0,0)
//   * RectF(RectF) / Rect(Rect)              → field-for-field copy
//   * RectF(Rect)                            → int fields as floats
//   * Rect(RectF)                            → (int) TRUNCATION per field
//   * intersect(RectF|int×4) / Rect forms:   the strict-inequality law —
//     on overlap the RECEIVER is clipped to the intersection and true
//     returned; on no overlap the receiver is left UNTOUCHED and false
//     returned (the negative/no-mutation law); touching edges are NO
//     overlap; a zero-size rect at the origin still intersects a rect
//     straddling it (AOSP never checks left < right).
//   * static intersects(a, b) = a.intersect(b) — the FIRST operand is
//     mutated on overlap (the documented AOSP oddity), the second never.
//
// Harness pattern follows tests/f714_measurespec_law_test.cpp (real DEX
// bytecode through DalvikExecutionEngine → bridge_to_api; objects passed
// as ins args, geometry set/read through the engine heap — the field
// store IS the 169b object model).
#include "../src/dex/dalvik_engine_impl.h"

#include <cstdint>
#include <cstdio>
#include <string>
#include <vector>

using miniandroid::dalvik::DalvikExecutionEngine;
using miniandroid::dalvik::DalvikExecutionResult;
using miniandroid::dalvik::DalvikValue;
using miniandroid::dalvik::DalvikType;
using miniandroid::dex::ClassInfo;
using miniandroid::dex::DexMethodId;
using miniandroid::dex::DexReport;
using miniandroid::dex::MethodInfo;

namespace opc {
constexpr uint16_t CONST         = 0x14;  // 31i
constexpr uint16_t RETURN        = 0x0F;
constexpr uint16_t RETURN_VOID   = 0x0E;
constexpr uint16_t MOVE_RESULT   = 0x0A;
constexpr uint16_t INVOKE_DIRECT = 0x70;  // 35c
constexpr uint16_t INVOKE_VIRT   = 0x6E;  // 35c
constexpr uint16_t INVOKE_STATIC = 0x71;  // 35c
}

static int g_pass = 0, g_fail = 0;
static void record(const char* name, bool ok, const std::string& detail) {
    std::printf("%s %s %s\n", ok ? "PASS" : "FAIL", name, detail.c_str());
    ok ? ++g_pass : ++g_fail;
}

static uint16_t w11x(uint8_t reg, uint16_t op) {
    return static_cast<uint16_t>((reg << 8) | op);
}
static void emit_const(std::vector<uint16_t>& c, uint8_t reg, int32_t imm) {
    c.push_back(w11x(reg, opc::CONST));
    c.push_back(static_cast<uint16_t>(imm & 0xFFFF));
    c.push_back(static_cast<uint16_t>((imm >> 16) & 0xFFFF));
}
// 35c with up to 5 register operands (the f709/f714 emitter packs only
// the first four; the 5th lives in the instruction word's bits 8-11 —
// the engine's own decoder reads exactly that, dalvik_opcodes_invoke.cpp
// "Extract 5 register args (vG, vH, vI, vJ, vK)").
static void emit_invoke(std::vector<uint16_t>& c, uint16_t op, uint8_t argc,
                        const std::vector<uint8_t>& regs, uint16_t method_idx) {
    uint16_t word0 = static_cast<uint16_t>((argc << 12) | op);
    if (regs.size() >= 5)
        word0 = static_cast<uint16_t>(word0 | (regs[4] << 8));
    uint16_t word2 = 0;
    for (int i = 0; i < 4 && i < static_cast<int>(regs.size()); ++i)
        word2 = static_cast<uint16_t>(word2 | (regs[i] << (4 * i)));
    c.push_back(word0);
    c.push_back(method_idx);
    c.push_back(word2);
}
static void emit_move_result(std::vector<uint16_t>& c, uint8_t reg) {
    c.push_back(w11x(reg, opc::MOVE_RESULT));
}

struct MethodIds {
    std::vector<DexMethodId> ids;
    std::vector<std::string> types;
    std::vector<std::string> strings;
    uint16_t add(const std::string& class_desc, const std::string& name) {
        auto add_in = [](std::vector<std::string>& v, const std::string& s) {
            for (size_t i = 0; i < v.size(); ++i) if (v[i] == s) return static_cast<uint16_t>(i);
            v.push_back(s);
            return static_cast<uint16_t>(v.size() - 1);
        };
        uint16_t ci = add_in(types, class_desc);
        uint16_t ni = add_in(strings, name);
        ids.push_back(DexMethodId{ci, 0, ni});
        return static_cast<uint16_t>(ids.size() - 1);
    }
};
static MethodIds mid;
// ALL method ids registered BEFORE any execute_method call — the
// engine's method_resolve_cache_ lane is sized to the report's
// method_ids.size() at FIRST use (the LANE-B/WAVE3 fixture law); a
// method appended after the first execute would resolve <unknown> and
// never reach the bridge. The f709/f714 one-shared-table pattern.
static uint16_t m_init_rf, m_init_r, m_intersect_rf, m_intersect_r,
               m_intersects_rf, m_intersects_r, m_width_rf;
static void register_all_methods() {
    m_init_rf       = mid.add("Landroid/graphics/RectF;", "<init>");
    m_init_r        = mid.add("Landroid/graphics/Rect;",  "<init>");
    m_intersect_rf  = mid.add("Landroid/graphics/RectF;", "intersect");
    m_intersect_r   = mid.add("Landroid/graphics/Rect;",  "intersect");
    m_intersects_rf = mid.add("Landroid/graphics/RectF;", "intersects");
    m_intersects_r  = mid.add("Landroid/graphics/Rect;",  "intersects");
    m_width_rf      = mid.add("Landroid/graphics/RectF;", "width");
}

static const miniandroid::dalvik::InstructionTrace* find_return(
    const DalvikExecutionResult& r) {
    for (const auto& t : r.instruction_traces)
        if (t.status == miniandroid::dalvik::InstructionTrace::Status::HALT_RETURN)
            return &t;
    return nullptr;
}

static DalvikExecutionResult run_snippet(DalvikExecutionEngine& e,
                                         const std::vector<uint16_t>& code,
                                         const std::string& name,
                                         const std::string& desc,
                                         const std::vector<DalvikValue>& ins) {
    MethodInfo mi;
    mi.name = name;
    mi.descriptor = desc;
    mi.defining_class = "LS271Test;";
    mi.registers_size = 10;
    mi.ins_size = static_cast<uint16_t>(ins.size());
    mi.outs_size = 5;
    mi.bytecode = code;
    DexReport report;
    report.strings = mid.strings;
    report.types = mid.types;
    report.method_ids = mid.ids;
    report.types.push_back("LS271Test;");
    report.strings.push_back("LS271Test;");
    ClassInfo ci;
    ci.name = "LS271Test;";
    ci.superclass_name = "Ljava/lang/Object;";
    ci.direct_methods.push_back(mi);
    report.classes.push_back(ci);
    return e.execute_method(ci.direct_methods[0], report, ins, false);
}

// ── heap field helpers (the 169b object model) ─────────────────────────
static void set_f(DalvikExecutionEngine& e, uint32_t obj,
                  const char* f, float v) {
    e.get_heap().set_object_field(obj, f, DalvikValue::make_float(v));
}
static void set_i(DalvikExecutionEngine& e, uint32_t obj,
                  const char* f, int32_t v) {
    e.get_heap().set_object_field(obj, f, DalvikValue::make_int(v));
}
static float get_f(DalvikExecutionEngine& e, uint32_t obj, const char* f) {
    auto v = e.get_heap().get_object_field(obj, f);
    if (!v.has_value()) return -99999.f;
    if (v->type == DalvikType::FLOAT32) return v->float_val;
    if (v->type == DalvikType::INT32) return (float)v->int_val;
    return -99999.f;
}
static int32_t get_i(DalvikExecutionEngine& e, uint32_t obj, const char* f) {
    auto v = e.get_heap().get_object_field(obj, f);
    if (!v.has_value()) return -99999;
    if (v->type == DalvikType::INT32) return v->int_val;
    if (v->type == DalvikType::FLOAT32) return (int32_t)v->float_val;
    return -99999;
}

static uint32_t new_obj(DalvikExecutionEngine& e, const char* cls) {
    return e.get_heap().allocate(cls, 0, 0);
}
static DalvikValue ref(uint32_t id, const char* cls) {
    return DalvikValue::make_object(id, cls);
}

// Run an instance/direct/static call through REAL DEX bytecode.
// returns the int result (or -99999 on failure).
static int32_t run_call(DalvikExecutionEngine& e, uint16_t op,
                       uint16_t method_idx,
                       const std::vector<DalvikValue>& ins,
                       const std::string& desc, bool returns_value) {
    std::vector<uint16_t> c;
    // receiver / args land in the top ins registers (registers_size 10):
    //   ins.size()==1 → v9;  ins.size()==2 → v8, v9
    std::vector<uint8_t> regs;
    if (ins.size() == 1) {
        regs = {9};
    } else if (ins.size() == 2) {
        regs = {8, 9};
    } else {
        return -88888;
    }
    emit_invoke(c, op, static_cast<uint8_t>(regs.size()), regs, method_idx);
    if (returns_value) {
        emit_move_result(c, 0);
        c.push_back(w11x(0, opc::RETURN));
    } else {
        c.push_back(w11x(0, opc::RETURN_VOID));
    }
    DalvikExecutionResult r = run_snippet(e, c, "s271", desc, ins);
    if (!returns_value) return 0;
    const auto* ret = find_return(r);
    if (ret && ret->return_value) {
        if (ret->return_value->type == DalvikType::FLOAT32)
            return static_cast<int32_t>(ret->return_value->float_val + 0.5f);
        return ret->return_value->int_val;
    }
    return -77777;
}

static bool feq(float a, float b) { return a > b - 0.001f && a < b + 0.001f; }

int main() {
    register_all_methods();
    DalvikExecutionEngine engine;
    engine.config_.trace_cap = 4000;
    const char* RF = "Landroid/graphics/RectF;";
    const char* R  = "Landroid/graphics/Rect;";

    // ── 1. the 4-arg ctor stays intact (the 169b baseline) ────────────
    {
        uint32_t a = new_obj(engine, RF);
        // ctor4: <init>(FFFF) — self at v9, four consts in v0..v3
        std::vector<uint16_t> c;
        emit_const(c, 0, 10); emit_const(c, 1, 20);
        emit_const(c, 2, 30); emit_const(c, 3, 40);
        emit_invoke(c, opc::INVOKE_DIRECT, 5, {9, 0, 1, 2, 3},
                    m_init_rf);
        c.push_back(w11x(0, opc::RETURN_VOID));
        run_snippet(engine, c, "ctor4", "(FFFF)V", {ref(a, RF)});
        record("r1_ctor_4float_baseline",
               feq(get_f(engine, a, "left"), 10) &&
               feq(get_f(engine, a, "right"), 30) &&
               feq(get_f(engine, a, "bottom"), 40),
               "left=" + std::to_string(get_f(engine, a, "left")));
    }

    // ── 2. the no-arg ctor ────────────────────────────────────────────
    {
        uint32_t a = new_obj(engine, RF);
        run_call(engine, opc::INVOKE_DIRECT, m_init_rf, {ref(a, RF)},
                 "()V", false);
        record("r2_ctor_noarg_zero",
               feq(get_f(engine, a, "left"), 0) &&
               feq(get_f(engine, a, "top"), 0) &&
               feq(get_f(engine, a, "right"), 0) &&
               feq(get_f(engine, a, "bottom"), 0), "all four zero");
    }

    // ── 3. RectF(RectF) — the silent-wrong-answer victim ──────────────
    {
        uint32_t src = new_obj(engine, RF);
        set_f(engine, src, "left", 1.5f);  set_f(engine, src, "top", 2.5f);
        set_f(engine, src, "right", 30.5f); set_f(engine, src, "bottom", 40.5f);
        uint32_t dst = new_obj(engine, RF);
        run_call(engine, opc::INVOKE_DIRECT, m_init_rf,
                 {ref(dst, RF), ref(src, RF)}, "(Landroid/graphics/RectF;)V",
                 false);
        record("r3_ctor_rectf_copy",
               feq(get_f(engine, dst, "left"), 1.5f) &&
               feq(get_f(engine, dst, "top"), 2.5f) &&
               feq(get_f(engine, dst, "right"), 30.5f) &&
               feq(get_f(engine, dst, "bottom"), 40.5f),
               "left=" + std::to_string(get_f(engine, dst, "left")));
    }

    // ── 4. RectF(Rect) ────────────────────────────────────────────────
    {
        uint32_t src = new_obj(engine, R);
        set_i(engine, src, "left", 1);  set_i(engine, src, "top", 2);
        set_i(engine, src, "right", 31); set_i(engine, src, "bottom", 42);
        uint32_t dst = new_obj(engine, RF);
        run_call(engine, opc::INVOKE_DIRECT, m_init_rf,
                 {ref(dst, RF), ref(src, R)}, "(Landroid/graphics/Rect;)V",
                 false);
        record("r4_ctor_rectf_from_rect",
               feq(get_f(engine, dst, "left"), 1) &&
               feq(get_f(engine, dst, "right"), 31) &&
               feq(get_f(engine, dst, "bottom"), 42),
               "left=" + std::to_string(get_f(engine, dst, "left")));
    }

    // ── 5. Rect(Rect) ─────────────────────────────────────────────────
    {
        uint32_t src = new_obj(engine, R);
        set_i(engine, src, "left", 5); set_i(engine, src, "top", 6);
        set_i(engine, src, "right", 7); set_i(engine, src, "bottom", 8);
        uint32_t dst = new_obj(engine, R);
        run_call(engine, opc::INVOKE_DIRECT, m_init_r,
                 {ref(dst, R), ref(src, R)}, "(Landroid/graphics/Rect;)V",
                 false);
        record("r5_ctor_rect_copy",
               get_i(engine, dst, "left") == 5 &&
               get_i(engine, dst, "top") == 6 &&
               get_i(engine, dst, "right") == 7 &&
               get_i(engine, dst, "bottom") == 8, "int fields copied");
    }

    // ── 6. Rect(RectF) — (int) TRUNCATION ──────────────────────────────
    {
        uint32_t src = new_obj(engine, RF);
        set_f(engine, src, "left", 1.7f);  set_f(engine, src, "top", 2.3f);
        set_f(engine, src, "right", 5.9f); set_f(engine, src, "bottom", 4.2f);
        uint32_t dst = new_obj(engine, R);
        run_call(engine, opc::INVOKE_DIRECT, m_init_r,
                 {ref(dst, R), ref(src, RF)}, "(Landroid/graphics/RectF;)V",
                 false);
        record("r6_ctor_rect_from_rectf_truncates",
               get_i(engine, dst, "left") == 1 &&
               get_i(engine, dst, "top") == 2 &&
               get_i(engine, dst, "right") == 5 &&
               get_i(engine, dst, "bottom") == 4,
               "left=" + std::to_string(get_i(engine, dst, "left")) +
               " (1.7→1 truncation)");
    }

    // ── 7. the consumer proof: width() reads through after a copy ────
    {
        uint32_t src = new_obj(engine, RF);
        set_f(engine, src, "left", 10); set_f(engine, src, "top", 20);
        set_f(engine, src, "right", 30); set_f(engine, src, "bottom", 50);
        uint32_t dst = new_obj(engine, RF);
        run_call(engine, opc::INVOKE_DIRECT, m_init_rf,
                 {ref(dst, RF), ref(src, RF)}, "(Landroid/graphics/RectF;)V",
                 false);
        int32_t w = run_call(engine, opc::INVOKE_VIRT, m_width_rf,
                             {ref(dst, RF)}, "()F", true);
        // width() answers FLOAT32 — the run_call reader unwraps the int
        // bits; cast the float result for the assertion.
        record("r7_copy_feeds_width_consumer", w == 20,
               "width=" + std::to_string(w) + " (pre-law: 0)");
    }

    // ── 8. intersect(RectF) OVERLAP → true + receiver clipped ─────────
    {
        uint32_t a = new_obj(engine, RF);
        set_f(engine, a, "left", 0); set_f(engine, a, "top", 0);
        set_f(engine, a, "right", 100); set_f(engine, a, "bottom", 100);
        uint32_t b = new_obj(engine, RF);
        set_f(engine, b, "left", 50); set_f(engine, b, "top", 50);
        set_f(engine, b, "right", 150); set_f(engine, b, "bottom", 150);
        int32_t hit = run_call(engine, opc::INVOKE_VIRT, m_intersect_rf,
                               {ref(a, RF), ref(b, RF)},
                               "(Landroid/graphics/RectF;)Z", true);
        record("r8_intersect_overlap_true", hit == 1, "expected 1");
        record("r9_intersect_overlapping_receiver_clipped",
               feq(get_f(engine, a, "left"), 50) &&
               feq(get_f(engine, a, "top"), 50) &&
               feq(get_f(engine, a, "right"), 100) &&
               feq(get_f(engine, a, "bottom"), 100),
               "a=(" + std::to_string(get_f(engine, a, "left")) + "," +
               std::to_string(get_f(engine, a, "right")) + ")");
        record("r10_intersect_source_untouched",
               feq(get_f(engine, b, "left"), 50) &&
               feq(get_f(engine, b, "right"), 150),
               "b geometry verbatim");
    }

    // ── 9. intersect NO OVERLAP → false + receiver UNTOUCHED (the
    //        negative no-mutation law — the mission requirement) ──────
    {
        uint32_t a = new_obj(engine, RF);
        set_f(engine, a, "left", 0); set_f(engine, a, "top", 0);
        set_f(engine, a, "right", 10); set_f(engine, a, "bottom", 10);
        uint32_t b = new_obj(engine, RF);
        set_f(engine, b, "left", 50); set_f(engine, b, "top", 50);
        set_f(engine, b, "right", 60); set_f(engine, b, "bottom", 60);
        int32_t hit = run_call(engine, opc::INVOKE_VIRT, m_intersect_rf,
                               {ref(a, RF), ref(b, RF)},
                               "(Landroid/graphics/RectF;)Z", true);
        record("r11_intersect_no_overlap_false", hit == 0, "expected 0");
        record("r12_intersect_no_overlap_receiver_untouched",
               feq(get_f(engine, a, "left"), 0) &&
               feq(get_f(engine, a, "top"), 0) &&
               feq(get_f(engine, a, "right"), 10) &&
               feq(get_f(engine, a, "bottom"), 10),
               "the receiver keeps its geometry verbatim");
    }

    // ── 10. touching edges are NO overlap (strict inequality) ────────
    {
        uint32_t a = new_obj(engine, RF);
        set_f(engine, a, "left", 0); set_f(engine, a, "top", 0);
        set_f(engine, a, "right", 10); set_f(engine, a, "bottom", 10);
        uint32_t b = new_obj(engine, RF);
        set_f(engine, b, "left", 10); set_f(engine, b, "top", 0);
        set_f(engine, b, "right", 20); set_f(engine, b, "bottom", 10);
        int32_t hit = run_call(engine, opc::INVOKE_VIRT, m_intersect_rf,
                               {ref(a, RF), ref(b, RF)},
                               "(Landroid/graphics/RectF;)Z", true);
        record("r13_touching_edges_false", hit == 0,
               "this.left==right is strict <, not <=");
    }

    // ── 11. contained → true, receiver unchanged ─────────────────────
    {
        uint32_t a = new_obj(engine, RF);
        set_f(engine, a, "left", 0); set_f(engine, a, "top", 0);
        set_f(engine, a, "right", 100); set_f(engine, a, "bottom", 100);
        uint32_t b = new_obj(engine, RF);
        set_f(engine, b, "left", 10); set_f(engine, b, "top", 10);
        set_f(engine, b, "right", 20); set_f(engine, b, "bottom", 20);
        int32_t hit = run_call(engine, opc::INVOKE_VIRT, m_intersect_rf,
                               {ref(a, RF), ref(b, RF)},
                               "(Landroid/graphics/RectF;)Z", true);
        record("r14_contained_true", hit == 1, "expected 1");
        record("r15_contained_receiver_clips_to_intersection",
               feq(get_f(engine, a, "left"), 10) &&
               feq(get_f(engine, a, "top"), 10) &&
               feq(get_f(engine, a, "right"), 20) &&
               feq(get_f(engine, a, "bottom"), 20),
               "a clips to the intersection (10,10,20,20) — the AOSP law");
    }

    // ── 12. the zero-size-at-origin AOSP oddity ───────────────────────
    {
        uint32_t a = new_obj(engine, RF);          // (0,0,0,0)
        uint32_t b = new_obj(engine, RF);
        set_f(engine, b, "left", -10); set_f(engine, b, "top", -10);
        set_f(engine, b, "right", 10); set_f(engine, b, "bottom", 10);
        int32_t hit = run_call(engine, opc::INVOKE_VIRT, m_intersect_rf,
                               {ref(a, RF), ref(b, RF)},
                               "(Landroid/graphics/RectF;)Z", true);
        record("r16_zero_size_origin_intersects_straddle", hit == 1,
               "AOSP never checks left < right");
    }

    // ── 13. the 4-scalar overload (l,t,r,b) ──────────────────────────
    {
        uint32_t a = new_obj(engine, RF);
        set_f(engine, a, "left", 0); set_f(engine, a, "top", 0);
        set_f(engine, a, "right", 100); set_f(engine, a, "bottom", 100);
        // <init>-style snippet: receiver at v9, scalars const v0..v3
        std::vector<uint16_t> c;
        emit_const(c, 0, 50); emit_const(c, 1, 50);
        emit_const(c, 2, 150); emit_const(c, 3, 150);
        emit_invoke(c, opc::INVOKE_VIRT, 5, {9, 0, 1, 2, 3},
                    m_intersect_rf);
        emit_move_result(c, 0);
        c.push_back(w11x(0, opc::RETURN));
        DalvikExecutionResult r = run_snippet(
            engine, c, "isect4", "(FFFF)Z", {ref(a, RF)});
        const auto* ret = find_return(r);
        int32_t hit = ret && ret->return_value
                          ? ret->return_value->int_val : -77777;
        record("r17_intersect_4scalar_true", hit == 1, "expected 1");
        record("r18_intersect_4scalar_clips",
               feq(get_f(engine, a, "left"), 50) &&
               feq(get_f(engine, a, "top"), 50),
               "scalar overload clips like the rect overload");
    }

    // ── 14. Rect.intersect(Rect) — the int form ───────────────────────
    {
        uint32_t a = new_obj(engine, R);
        set_i(engine, a, "left", 0); set_i(engine, a, "top", 0);
        set_i(engine, a, "right", 100); set_i(engine, a, "bottom", 100);
        uint32_t b = new_obj(engine, R);
        set_i(engine, b, "left", 50); set_i(engine, b, "top", 50);
        set_i(engine, b, "right", 150); set_i(engine, b, "bottom", 150);
        int32_t hit = run_call(engine, opc::INVOKE_VIRT, m_intersect_r,
                               {ref(a, R), ref(b, R)},
                               "(Landroid/graphics/Rect;)Z", true);
        record("r19_rect_intersect_int_form_true", hit == 1, "expected 1");
        record("r20_rect_intersect_int_form_clips",
               get_i(engine, a, "left") == 50 &&
               get_i(engine, a, "right") == 100,
               "int geometry clipped");
        // negative: no overlap → untouched
        uint32_t c2 = new_obj(engine, R);
        set_i(engine, c2, "left", 200); set_i(engine, c2, "top", 200);
        set_i(engine, c2, "right", 300); set_i(engine, c2, "bottom", 300);
        int32_t hit2 = run_call(engine, opc::INVOKE_VIRT, m_intersect_r,
                                {ref(a, R), ref(c2, R)},
                                "(Landroid/graphics/Rect;)Z", true);
        record("r21_rect_intersect_no_overlap_false_untouched",
               hit2 == 0 && get_i(engine, a, "left") == 50 &&
               get_i(engine, a, "right") == 100,
               "false + geometry verbatim");
    }

    // ── 15. static RectF.intersects(a, b) — a mutated, b untouched ──
    {
        uint32_t a = new_obj(engine, RF);
        set_f(engine, a, "left", 0); set_f(engine, a, "top", 0);
        set_f(engine, a, "right", 100); set_f(engine, a, "bottom", 100);
        uint32_t b = new_obj(engine, RF);
        set_f(engine, b, "left", 50); set_f(engine, b, "top", 50);
        set_f(engine, b, "right", 150); set_f(engine, b, "bottom", 150);
        int32_t hit = run_call(engine, opc::INVOKE_STATIC, m_intersects_rf,
                               {ref(a, RF), ref(b, RF)},
                               "(Landroid/graphics/RectF;Landroid/graphics/RectF;)Z",
                               true);
        record("r22_static_intersects_true", hit == 1, "expected 1");
        record("r23_static_intersects_mutates_first",
               feq(get_f(engine, a, "left"), 50) &&
               feq(get_f(engine, a, "top"), 50),
               "the AOSP `a.intersect(b)` delegation oddity");
        record("r24_static_intersects_second_untouched",
               feq(get_f(engine, b, "left"), 50) &&
               feq(get_f(engine, b, "right"), 150),
               "b geometry verbatim");
    }

    // ── 16. static intersects no-overlap → false, both untouched ────
    {
        uint32_t a = new_obj(engine, RF);
        set_f(engine, a, "left", 0); set_f(engine, a, "top", 0);
        set_f(engine, a, "right", 10); set_f(engine, a, "bottom", 10);
        uint32_t b = new_obj(engine, RF);
        set_f(engine, b, "left", 50); set_f(engine, b, "top", 50);
        set_f(engine, b, "right", 60); set_f(engine, b, "bottom", 60);
        int32_t hit = run_call(engine, opc::INVOKE_STATIC, m_intersects_rf,
                               {ref(a, RF), ref(b, RF)},
                               "(Landroid/graphics/RectF;Landroid/graphics/RectF;)Z",
                               true);
        record("r25_static_intersects_no_overlap_false",
               hit == 0 && feq(get_f(engine, a, "right"), 10) &&
               feq(get_f(engine, b, "left"), 50),
               "false + both geometries verbatim");
    }

    // ── 17. static Rect.intersects int form ──────────────────────────
    {
        uint32_t a = new_obj(engine, R);
        set_i(engine, a, "left", 0); set_i(engine, a, "top", 0);
        set_i(engine, a, "right", 100); set_i(engine, a, "bottom", 100);
        uint32_t b = new_obj(engine, R);
        set_i(engine, b, "left", 40); set_i(engine, b, "top", 40);
        set_i(engine, b, "right", 60); set_i(engine, b, "bottom", 60);
        int32_t hit = run_call(engine, opc::INVOKE_STATIC, m_intersects_r,
                               {ref(a, R), ref(b, R)},
                               "(Landroid/graphics/Rect;Landroid/graphics/Rect;)Z",
                               true);
        record("r26_static_rect_intersects_true",
               hit == 1 && get_i(engine, a, "left") == 40,
               "true + first operand clipped (40)");
    }

    std::printf("S271 %s %d/%d\n",
                g_fail == 0 ? "ALL-PASS" : "HAS-FAIL", g_pass,
                g_pass + g_fail);
    return g_fail == 0 ? 0 : 1;
}
