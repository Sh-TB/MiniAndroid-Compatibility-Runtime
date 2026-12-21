// M43 F-NEW-921 PREFIX-ONCE LAW TEST — the permanent regression law for the
// single-loop prefix-once resume (the snake #638 breakthrough).
//
// The M42 wave armed the AOSP Thread law (a WORK-first single-loop body
// runs its pre-loop prefix ONCE; every resume after a Thread.sleep park
// re-enters AT the loop head) but the law fired ZERO receipts on any app:
// three stacked defects (the run() scan never reached virtual_methods;
// the opcode-size table was wrong across whole families; the target set
// counted forward branches). The M43/M44 wave repaired all three and
// live-verified the law for the first time (snake 0/15 → 15/15 frame
// movement). This test locks the law with a synthetic Thread subclass
// carrying the EXACT law shape, drained TWICE through the REAL
// run_thread_start_body path.
//
// The law shape (the TimerGameThread family, WORK-first):
//     run() {
//         Helper.prefix(this);            // invoke-static pre-loop prefix
//         while (running) {               // ONE backward target (the head)
//             Helper.tick(this);          // the per-tick work (static)
//             Thread.sleep(50);           // the tail sleep (parks)
//         } }
//
// Eight assertions:
//   A1 first drain: the prefix ran exactly ONCE (sPrefix == 1)
//   A2 first drain: ONE work tick executed before the park (sTicks == 1)
//   A3 first drain: the body classified WORK-first (not sleep-first) —
//      requires the F-NEW-868 discriminator input set to cover
//      invoke-static (the prefix + tick are STATIC helpers)
//   A4 first drain: the single-loop head recorded at the BACK-EDGE target
//      (pc=3, the while-condition iget) — requires the virtual_methods
//      scan (defect 1), the dex_format.html opcode table (defect 2) and
//      backward-edge-only counting (defect 3)
//   A5 first drain: the body is PARKED (registered with the yielded-thread
//      registry — blocked, not dead)
//   A6 second drain: the prefix did NOT re-run (sPrefix STILL 1; a
//      restart-resume would read 2 — the every-tick-reset symptom)
//   A7 second drain: the loop advanced exactly ONE tick (sTicks == 2)
//   A8 second drain: the recorded loop head is STABLE (recorded once; the
//      resume re-entry did not re-derive or clobber it)
//
// The battery member #104 (M43/M44/M45: 104/104).

#include "../src/dex/dalvik_engine_impl.h"
#include "../src/framework/android_shadows.h"
#include "../src/framework/heap_adapter.h"
#include "../src/framework/shadow_registry.h"
#include "../src/framework/shadow_threading.h"

#include <cstdint>
#include <iostream>
#include <memory>
#include <string>
#include <vector>

using miniandroid::dalvik::DalvikExecutionEngine;
using miniandroid::dalvik::DalvikType;
using miniandroid::dalvik::DalvikValue;
using miniandroid::dex::ClassInfo;
using miniandroid::dex::DexFieldId;
using miniandroid::dex::DexMethodId;
using miniandroid::dex::DexReport;
using miniandroid::dex::FieldInfo;
using miniandroid::dex::MethodInfo;
namespace flw = miniandroid::framework;

// ── Dalvik opcode constants (dex_format.html) ──────────────────────────────
namespace opc {
constexpr uint16_t RETURN_VOID     = 0x0E;  // 10x
constexpr uint16_t CONST_WIDE_16   = 0x16;  // 21s
constexpr uint16_t IGET            = 0x52;  // 22x
constexpr uint16_t IPUT            = 0x59;  // 22x
constexpr uint16_t GOTO            = 0x28;  // 10t
constexpr uint16_t IF_EQZ          = 0x38;  // 21t
constexpr uint16_t ADD_INT_LIT8    = 0xD8;  // 22b
constexpr uint16_t INVOKE_STATIC   = 0x71;  // 35c
}  // namespace opc

static int g_pass = 0, g_fail = 0;
static void record(const std::string& name, bool passed,
                   const std::string& detail = "") {
    std::cout << (passed ? "  PASS  " : "  FAIL  ") << name;
    if (!detail.empty()) std::cout << " — " << detail;
    std::cout << "\n";
    if (passed) ++g_pass; else ++g_fail;
}

// ── encoders (same shape as kotlin_family_probe_test) ──────────────────────
static void emit_invoke_static(std::vector<uint16_t>& c,
                               const std::vector<uint8_t>& regs,
                               uint16_t method_idx) {
    const uint16_t word0 = static_cast<uint16_t>(
        (static_cast<uint16_t>(regs.size()) << 12) | opc::INVOKE_STATIC);
    uint16_t word2 = 0;
    for (size_t i = 0; i < 4 && i < regs.size(); ++i)
        word2 |= static_cast<uint16_t>(regs[i] << (4 * i));
    c.push_back(word0);
    c.push_back(method_idx);
    c.push_back(word2);
}
static void emit_iget_iput(std::vector<uint16_t>& c, uint16_t op,
                           uint8_t data_reg, uint8_t obj_reg,
                           uint16_t field_idx) {
    // 22x: B|A|op CCCC — A = data reg, B = object reg
    c.push_back(static_cast<uint16_t>((obj_reg << 12) | (data_reg << 8) |
                                      op));
    c.push_back(field_idx);
}
static void emit_if_eqz(std::vector<uint16_t>& c, uint8_t reg,
                        int16_t offset) {
    c.push_back(static_cast<uint16_t>((reg << 8) | opc::IF_EQZ));
    c.push_back(static_cast<uint16_t>(offset));
}
static void emit_const_wide_16(std::vector<uint16_t>& c, uint8_t reg,
                               int16_t lit) {
    c.push_back(static_cast<uint16_t>((reg << 8) | opc::CONST_WIDE_16));
    c.push_back(static_cast<uint16_t>(lit));
}
static void emit_goto(std::vector<uint16_t>& c, int8_t offset) {
    c.push_back(static_cast<uint16_t>(
        ((static_cast<uint8_t>(offset)) << 8) | opc::GOTO));
}
static void emit_add_int_lit8(std::vector<uint16_t>& c, uint8_t dst,
                              uint8_t src, int8_t lit) {
    // 22b second unit: register vBB in the LOW byte, literal in the HIGH
    // byte (the engine's ARITH_LIT8_CASE decoding — the spec bit layout).
    c.push_back(static_cast<uint16_t>((dst << 8) | opc::ADD_INT_LIT8));
    c.push_back(static_cast<uint16_t>(
        (static_cast<uint8_t>(lit) << 8) | src));
}

// ── id tables ──────────────────────────────────────────────────────────────
struct Tables {
    std::vector<DexMethodId> method_ids;
    std::vector<DexFieldId> field_ids;
    std::vector<std::string> types;
    std::vector<std::string> strings;

    uint16_t str(const std::string& s) {
        for (size_t i = 0; i < strings.size(); ++i)
            if (strings[i] == s) return static_cast<uint16_t>(i);
        strings.push_back(s);
        return static_cast<uint16_t>(strings.size() - 1);
    }
    uint16_t type(const std::string& t) {
        for (size_t i = 0; i < types.size(); ++i)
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

// The counter-bump helper body: iget/add-int/lit8/iput on the passed
// object's field, then return-void. registers_size=2, ins_size=1 (the
// LTt; param at v1).
static MethodInfo make_bumper(const std::string& name, uint16_t field_idx) {
    MethodInfo m;
    m.name = name;
    m.descriptor = "(LTt;)V";
    m.defining_class = "LHelper;";
    m.registers_size = 2;
    m.ins_size = 1;
    m.outs_size = 0;
    emit_iget_iput(m.bytecode, opc::IGET, 0, 1, field_idx);   // u0
    emit_add_int_lit8(m.bytecode, 0, 0, 1);                    // u2
    emit_iget_iput(m.bytecode, opc::IPUT, 0, 1, field_idx);    // u4
    m.bytecode.push_back(opc::RETURN_VOID);                    // u6
    m.code_offset = 1;
    m.is_static = true;
    return m;
}

int main() {
    std::cout << "── M43 F-NEW-921: the single-loop prefix-once resume law\n";

    DalvikExecutionEngine engine;
    auto& heap = engine.get_heap_public();

    // The runtime's own wiring law (ApplicationRuntime / kotlin-probe
    // pattern): platform shadows + DalvikHeapAdapter over the engine heap.
    flw::ShadowRegistry registry;
    flw::register_platform_shadows(registry);
    auto heap_adapter = std::make_unique<flw::DalvikHeapAdapter>(
        &heap, &engine);
    registry.set_heap(heap_adapter.get());
    engine.set_shadow_registry(&registry);
    auto* ts = registry.find_as<flw::ThreadShadow>();

    // ── the synthetic world ────────────────────────────────────────────
    Tables t;
    DexReport report;

    // Method refs (order matters — indices are baked into the bytecode).
    const uint16_t mid_prefix =
        t.method("LHelper;", "prefix");               // idx 0
    const uint16_t mid_tick =
        t.method("LHelper;", "tick");                 // idx 1
    const uint16_t mid_sleep =
        t.method("Ljava/lang/Thread;", "sleep");      // idx 2
    const uint16_t mid_noop =
        t.method("LHelper;", "noop");                 // idx 3
    // Field refs.
    const uint16_t fid_running = t.field("LTt;", "I", "running");
    const uint16_t fid_prefix = t.field("LTt;", "I", "sPrefix");
    const uint16_t fid_ticks = t.field("LTt;", "I", "sTicks");

    // LHelper; — the static helpers (real DEX bodies).
    {
        ClassInfo ci;
        ci.name = "LHelper;";
        ci.superclass_name = "Ljava/lang/Object;";
        ci.access_flags = 0x1;
        ci.direct_methods.push_back(make_bumper("prefix", fid_prefix));
        ci.direct_methods.push_back(make_bumper("tick", fid_ticks));
        MethodInfo noop;
        noop.name = "noop";
        noop.descriptor = "()V";
        noop.defining_class = "LHelper;";
        noop.registers_size = 1;
        noop.ins_size = 0;
        noop.bytecode.push_back(opc::RETURN_VOID);
        noop.code_offset = 1;
        noop.is_static = true;
        ci.direct_methods.push_back(noop);
        report.classes.push_back(ci);
    }

    // LTt; extends Thread — run() is a VIRTUAL method (the defect-1
    // exercise: the M42 scan never reached virtual_methods).
    //
    //   u0:  invoke-static {v3}, LHelper;.prefix(LTt;)V     [3 units]
    //   u3:  iget v0, v3, running                           [2]  ← HEAD
    //   u5:  if-eqz v0, +11 → u16                           [2]
    //   u7:  invoke-static {v3}, LHelper;.tick(LTt;)V       [3]
    //   u10: const-wide/16 v0, 50                           [2]
    //   u12: invoke-static {v0,v1}, Thread;.sleep(J)V       [3]
    //   u15: goto -12 → u3                                  [1]
    //   u16: return-void                                    [1]
    {
        ClassInfo ci;
        ci.name = "LTt;";
        ci.superclass_name = "Ljava/lang/Thread;";
        ci.access_flags = 0x1;
        MethodInfo run;
        run.name = "run";
        run.descriptor = "()V";
        run.defining_class = "LTt;";
        run.registers_size = 4;   // v0/v1 wide + v2 + this at v3
        run.ins_size = 1;
        run.outs_size = 3;
        emit_invoke_static(run.bytecode, {3}, mid_prefix);      // u0
        const size_t head_pc = run.bytecode.size();             // = 3
        emit_iget_iput(run.bytecode, opc::IGET, 0, 3,
                       fid_running);                            // u3
        emit_if_eqz(run.bytecode, 0, 11);                       // u5 → u16
        emit_invoke_static(run.bytecode, {3}, mid_tick);        // u7
        emit_const_wide_16(run.bytecode, 0, 50);                // u10
        emit_invoke_static(run.bytecode, {0, 1}, mid_sleep);    // u12
        // The goto lands at u15 = run.bytecode.size(); its target is the
        // loop head — offset = head_pc - 15 (relative to the goto's pc).
        emit_goto(run.bytecode,
                  static_cast<int8_t>(
                      static_cast<int>(head_pc) -
                      static_cast<int>(run.bytecode.size())));  // u15 → u3
        run.bytecode.push_back(opc::RETURN_VOID);               // u16
        run.code_offset = 1;
        ci.virtual_methods.push_back(run);   // VIRTUAL — the law's home
        // instance fields
        for (const char* fn : {"running", "sPrefix", "sTicks"}) {
            FieldInfo f;
            f.name = fn;
            f.type = "I";
            f.defining_class = "LTt;";
            ci.instance_fields.push_back(f);
        }
        report.classes.push_back(ci);
    }

    report.strings = t.strings;
    report.types = t.types;
    report.method_ids = t.method_ids;
    report.field_ids = t.field_ids;

    // Bootstrap dex_report_ + class_info_index_ through the unit entry
    // (execute_method sets both; the noop run is a no-op by construction).
    {
        const MethodInfo* noop = nullptr;
        for (const auto& ci : report.classes)
            if (ci.name == "LHelper;")
                for (const auto& m : ci.direct_methods)
                    if (m.name == "noop") noop = &m;
        engine.execute_method(*noop, report, {}, false);
    }

    // The Thread-subclass instance: running=1, counters at 0. DEX-defined
    // classes key their heap fields S134-qualified ("LTt;->name") — the
    // same key the engine's iget/iput arms use.
    const uint32_t tid = heap.allocate("LTt;", 0, 0);
    heap.set_object_field(tid, "LTt;->running", DalvikValue::make_int(1));
    heap.set_object_field(tid, "LTt;->sPrefix", DalvikValue::make_int(0));
    heap.set_object_field(tid, "LTt;->sTicks", DalvikValue::make_int(0));

    auto field_int = [&](const char* name) -> int {
        auto v = heap.get_object_field(tid, std::string("LTt;->") + name);
        return (v.has_value() && v->type == DalvikType::INT32)
                   ? v->int_val
                   : -1000000;
    };

    // ── DRAIN 1 — the first park (the prefix runs, one tick, parks) ───
    engine.run_thread_start_body(tid, 0);

    {
        const int p = field_int("sPrefix");
        record("A1 first drain: prefix ran exactly ONCE (sPrefix == 1)",
               p == 1, "sPrefix=" + std::to_string(p) +
                           " (0 = prefix never ran; 2+ = re-run)");
    }
    {
        const int k = field_int("sTicks");
        record("A2 first drain: ONE work tick before the park (sTicks == 1)",
               k == 1, "sTicks=" + std::to_string(k));
    }
    {
        const bool known = ts && ts->thread_loop_shape_known(tid);
        const bool sleep_first = ts && ts->thread_is_sleep_first(tid);
        record("A3 first drain: classified WORK-first (invoke-static input)",
               known && !sleep_first,
               known ? (sleep_first ? "misclassified SLEEP-first"
                                    : "the F-NEW-868 static arm fed the "
                                      "discriminator")
                     : "never classified (park did not register)");
    }
    {
        const uint32_t lh = ts ? ts->thread_loop_head_of(tid) : 0;
        record("A4 first drain: loop head recorded at the back-edge (pc=3)",
               lh == 3,
               "loop_head=" + std::to_string(lh) +
                   " (0 = the scan bailed: virtual_methods/opcode-table/"
                   "backward-edge defect)");
    }
    {
        record("A5 first drain: body PARKED (yielded-thread registry)",
               ts && ts->has_yielded_bodies(),
               "blocked-not-dead (the F-150 registration)");
    }

    // ── DRAIN 2 — the resume (re-enters AT the loop head) ─────────────
    engine.run_thread_start_body(tid, 0);

    {
        const int p = field_int("sPrefix");
        record("A6 resume: prefix did NOT re-run (sPrefix STILL 1)",
               p == 1,
               "sPrefix=" + std::to_string(p) +
                   " (2 = restart-resume — the every-tick-reset symptom)");
    }
    {
        const int k = field_int("sTicks");
        record("A7 resume: the loop advanced ONE tick (sTicks == 2)",
               k == 2, "sTicks=" + std::to_string(k));
    }
    {
        const uint32_t lh = ts ? ts->thread_loop_head_of(tid) : 0;
        record("A8 resume: loop head STABLE (recorded once, not clobbered)",
               lh == 3, "loop_head=" + std::to_string(lh));
    }

    std::cout << "\n" << g_pass << " passed, " << g_fail << " failed\n";
    return g_fail == 0 ? 0 : 1;
}
