// M28 ARRAY-TYPE IDENTITY LAW TEST — issue #573 (the Dooz ComposerImpl
// corruption root) + the Arrays.copyOf same-runtime-class law.
//
// THE DEFECT (executed evidence, dooz v23 run, MINIANDROID_INSTANCEOF_TRACE=2):
//   [INSTANCEOF-DIAG] Lwo;.o pc=15 target=Ljava/util/Set; obj=obj#7402
//     class=[Ljava/util/Set; is_instance=FALSE     ← correct (it is an array)
//   [INSTANCEOF-DIAG] Lwo;.o pc=26 target=[Ljava/lang/Object; obj=obj#7402
//     class=[Ljava/util/Set; is_instance=FALSE     ← WRONG — THE ROOT
//
// AndroidX Compose's ComposerImpl.applyChanges (R8 class Lwo;, method o)
// drains pendingModifications (an AtomicReference) with getAndSet(null)
// and classifies the drained value: null / the Empty sentinel / a Set /
// an Object[] are the LAWFUL shapes; anything else throws
// ComposeRuntimeError("corrupt pendingModifications drain: …") — the 36x
// first-divergence census face of #573 (the upstream cause of the 48x
// requestLookaheadRemeasure symptom family and the flat-face render).
//
// The engine's own new-array (F-NEW-181) correctly stamps the runtime
// descriptor ([Ljava/util/Set;), but is_subclass_of_impl's ARRAY-COVARIANCE
// law extracted BARE element names: Y = want.substr(2, size-3) turned
// "[Ljava/lang/Object;" into "java/lang/Object" and the element recursion
// compared bare "java/util/Set" vs bare "java/lang/Object" — missing every
// class table (full-descriptor keys) AND the every-reference-type-is-Object
// law (full-form check). So [Ljava/util/Set; instanceof [Ljava/lang/Object;
// answered FALSE — a reference array failed its own supertype check.
// The same defect disables the documented "Larray;"-marker fallback
// classification ("Larray;" is an object array of unknown element: instance
// of [Ljava/lang/Object; ONLY), because line is_subclass_of_impl's
// `Y == "Ljava/lang/Object;"` compares the BARE Y against the FULL form —
// never equal. Arrays.copyOf/copyOfRange results (stamped "Larray;")
// therefore fail every array classification.
//
// THE LAWS (ART/JVMS 4.4 + OpenJDK Arrays.java):
//   • an array object's runtime type IS its descriptor (F-NEW-181);
//   • [LS; is an instance of [LT; iff S is assignable to T (covariance);
//   • nested arrays are [Ljava/lang/Object; / Cloneable / Serializable;
//   • primitive arrays ([B [S [I [J [Z [C [F [D) are FINAL — exact match
//     only, never [Ljava/lang/Object;;
//   • the synthetic "Larray;" marker (unknown-element object array)
//     classifies as [Ljava/lang/Object; / Object / Cloneable / Serializable
//     and NOTHING else;
//   • Arrays.copyOf(original, newLength) / copyOfRange allocate the copy
//     with the SAME runtime class as original (OpenJDK: the copy is
//     `Arrays.copyOf(original, newLength, original.getClass())` — element
//     identity preserved).
//
// Pre-fix failures demonstrated: A1 (the executed dooz root), A3, A4,
// A6, B1, B3(copy classification), B5, C1. Everything else is a
// regression guard (already green pre-fix).

#include "../src/dex/dalvik_engine_impl.h"
#include "../src/framework/shadow_registry.h"

#include <cstdint>
#include <cstdio>
#include <iostream>
#include <string>
#include <vector>

using miniandroid::dalvik::DalvikExecutionEngine;
using miniandroid::dalvik::DalvikType;
using miniandroid::dalvik::DalvikValue;
using miniandroid::dalvik::ApiCallTrace;
using miniandroid::dex::ClassInfo;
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

static bool bridge(DalvikExecutionEngine& e, const std::string& cls,
                   const std::string& m, const std::vector<DalvikValue>& args,
                   DalvikValue& out) {
    ApiCallTrace::Status st = ApiCallTrace::Status::STUBBED;
    return e.bridge_to_api(cls, m, args, out, st, 0);
}

static DalvikValue obj(uint32_t id, const std::string& cls) {
    return DalvikValue::make_object(id, cls);
}

// ───────────────────── Group A: the classification law ─────────────────────

static void group_a() {
    DalvikExecutionEngine engine;
    auto sub = [&](const char* a, const char* b) {
        return engine.is_subclass_of(a, b);
    };

    // A1 — THE EXECUTED DOOZ ROOT: a reference array IS an Object[].
    {
        const bool ok = sub("[Ljava/util/Set;", "[Ljava/lang/Object;");
        record("A1 arr_set_is_object_array", ok,
               ok ? "" :
               "[Ljava/util/Set; instanceof [Ljava/lang/Object; answered "
               "FALSE — the Lwo;.o pc=26 drain-corruption decision");
    }
    // A2 — exact descriptor match.
    record("A2 arr_exact_match",
           sub("[Ljava/util/Set;", "[Ljava/util/Set;") &&
           sub("[I", "[I") && sub("[[I", "[[I"));
    // A3 — covariant interface element (Set implements Collection).
    {
        const bool ok = sub("[Ljava/util/Set;", "[Ljava/util/Collection;");
        record("A3 arr_covariant_iface", ok,
               ok ? "" : "[Set; instanceof [Collection; FALSE");
    }
    // A4 — covariant interface chain (SortedSet extends Set).
    {
        const bool ok = sub("[Ljava/util/SortedSet;", "[Ljava/util/Set;") &&
                        sub("[Ljava/util/SortedSet;", "[Ljava/util/Collection;");
        record("A4 arr_covariant_chain", ok,
               ok ? "" : "[SortedSet; covariance chain broken");
    }
    // A5 — primitive arrays are FINAL: exact-only, never Object[].
    record("A5 prim_arrays_final",
           !sub("[I", "[Ljava/lang/Object;") && !sub("[B", "[Ljava/lang/Object;") &&
           !sub("[I", "[B") && !sub("[C", "[Ljava/lang/Object;"));
    // A6 — nested arrays ARE Object[] (JVMS: any [[X is [Ljava/lang/Object;).
    {
        const bool ok = sub("[[I", "[Ljava/lang/Object;") &&
                        sub("[[Ljava/lang/String;", "[Ljava/lang/Object;");
        record("A6 nested_arrays_are_object_arrays", ok,
               ok ? "" : "nested array failed [Ljava/lang/Object;");
    }
    // A7 — the synthetic "Larray;" marker: an Object[] of unknown element.
    {
        const bool ok = sub("Larray;", "[Ljava/lang/Object;");
        record("A7 larray_marker_object_array", ok,
               ok ? "" :
               "\"Larray;\" instanceof [Ljava/lang/Object; FALSE — the "
               "documented fallback law (copyOf/toArray producers)");
    }
    // A8 — the marker is NOT a typed array (only the Object[] supertype).
    record("A8 larray_marker_not_typed_array",
           !sub("Larray;", "[Ljava/util/Set;") &&
           !sub("Larray;", "[Ljava/lang/Cloneable;"));
    // A9 — the marker's CLASS-type laws (regression guard, pre-fix green).
    record("A9 larray_marker_classes",
           sub("Larray;", "Ljava/lang/Object;") &&
           sub("Larray;", "Ljava/lang/Cloneable;") &&
           sub("Larray;", "Ljava/io/Serializable;"));
}

// ─────────────── Group B: the Arrays.copyOf same-class law ────────────────

static void group_b() {
    // B1/B2/B3 — copyOf keeps the source's runtime descriptor, elements
    // verbatim (identity), and classifies as Object[].
    {
        DalvikExecutionEngine engine;
        miniandroid::framework::ShadowRegistry reg;
        engine.set_shadow_registry(&reg);
        auto& heap = engine.get_heap_public();
        const uint32_t e0 = heap.allocate("Lx/Elem;", 0, 0);
        const uint32_t e1 = heap.allocate("Lx/Elem;", 0, 0);
        const uint32_t src = heap.allocate("[Ljava/util/Set;", 0, 0);
        heap.set_object_field(src, "__array_length__",
                              DalvikValue::make_int(2));
        heap.set_object_field(src, "array[0]", obj(e0, "Lx/Elem;"));
        heap.set_object_field(src, "array[1]", obj(e1, "Lx/Elem;"));
        DalvikValue out;
        if (!bridge(engine, "Ljava/util/Arrays;", "copyOf",
                    {obj(src, "[Ljava/util/Set;"), DalvikValue::make_int(3)},
                    out)) {
            record("B1 copyof_keeps_reference_desc", false,
                   "copyOf bridge failed");
        } else {
            const std::string desc =
                heap.has_object(out.object_id)
                    ? heap.get(out.object_id)->class_descriptor
                    : std::string("<none>");
            record("B1 copyof_keeps_reference_desc",
                   out.type == DalvikType::OBJECT_REF &&
                   desc == "[Ljava/util/Set;",
                   "result descriptor = " + desc);
            // B2 — element identity + length.
            auto c0 = heap.get_object_field(out.object_id, "array[0]");
            auto c1 = heap.get_object_field(out.object_id, "array[1]");
            auto c2 = heap.get_object_field(out.object_id, "array[2]");
            auto len = heap.get_object_field(out.object_id,
                                             "__array_length__");
            record("B2 copyof_elements_identity",
                   c0.has_value() && c0->type == DalvikType::OBJECT_REF &&
                   c0->object_id == e0 &&
                   c1.has_value() && c1->type == DalvikType::OBJECT_REF &&
                   c1->object_id == e1 &&
                   (!c2.has_value() || c2->type == DalvikType::VOID_ ||
                    c2->object_id == 0) &&
                   len.has_value() && len->type == DalvikType::INT32 &&
                   len->int_val == 3);
            // B3 — the copy classifies as Object[] (the drain check).
            record("B3 copyof_classifies_object_array",
                   engine.is_subclass_of(desc.c_str(),
                                         "[Ljava/lang/Object;"));
        }
    }
    // B4 — primitive copyOf keeps "[B".
    {
        DalvikExecutionEngine engine;
        miniandroid::framework::ShadowRegistry reg;
        engine.set_shadow_registry(&reg);
        auto& heap = engine.get_heap_public();
        const uint32_t src = heap.allocate("[B", 0, 0);
        heap.set_object_field(src, "__array_length__",
                              DalvikValue::make_int(2));
        heap.set_object_field(src, "array[0]", DalvikValue::make_int(7));
        heap.set_object_field(src, "array[1]", DalvikValue::make_int(9));
        DalvikValue out;
        const bool bridged = bridge(engine, "Ljava/util/Arrays;", "copyOf",
                                    {obj(src, "[B"), DalvikValue::make_int(4)},
                                    out);
        const std::string desc =
            bridged && heap.has_object(out.object_id)
                ? heap.get(out.object_id)->class_descriptor
                : std::string("<none>");
        record("B4 copyof_primitive_desc", bridged && desc == "[B",
               "result descriptor = " + desc);
    }
    // B5 — copyOfRange keeps the source descriptor.
    {
        DalvikExecutionEngine engine;
        miniandroid::framework::ShadowRegistry reg;
        engine.set_shadow_registry(&reg);
        auto& heap = engine.get_heap_public();
        const uint32_t src = heap.allocate("[Ljava/lang/Object;", 0, 0);
        heap.set_object_field(src, "__array_length__",
                              DalvikValue::make_int(3));
        heap.set_object_field(src, "array[0]", DalvikValue::make_string("a", 0));
        heap.set_object_field(src, "array[1]", DalvikValue::make_string("b", 0));
        heap.set_object_field(src, "array[2]", DalvikValue::make_string("c", 0));
        DalvikValue out;
        const bool bridged = bridge(engine, "Ljava/util/Arrays;",
                                    "copyOfRange",
                                    {obj(src, "[Ljava/lang/Object;"),
                                     DalvikValue::make_int(1),
                                     DalvikValue::make_int(3)},
                                    out);
        const std::string desc =
            bridged && heap.has_object(out.object_id)
                ? heap.get(out.object_id)->class_descriptor
                : std::string("<none>");
        bool elems_ok = false;
        if (bridged) {
            auto a0 = heap.get_object_field(out.object_id, "array[0]");
            auto a1 = heap.get_object_field(out.object_id, "array[1]");
            elems_ok = a0.has_value() &&
                       a0->type == DalvikType::STRING_REF &&
                       a0->string_val == "b" &&
                       a1.has_value() &&
                       a1->type == DalvikType::STRING_REF &&
                       a1->string_val == "c";
        }
        record("B5 copyofrange_keeps_desc",
               bridged && desc == "[Ljava/lang/Object;" && elems_ok,
               "result descriptor = " + desc);
    }
}

// ────────── Group C: the interpreter-level drain-shape (DEX) ───────────────
// Mirrors wo.o's exact classification on an engine-created array: the
// bytecode path new-array → instance-of that the drain executes.

// const/4 vA, #+B — 11n
static uint16_t const4(uint8_t reg, int8_t lit) {
    return static_cast<uint16_t>((static_cast<uint16_t>(lit & 0xF) << 12) |
                                 (static_cast<uint16_t>(reg & 0xF) << 8) | 0x12);
}
// new-array vA, vB, type@CCCC — 22c
static void new_array(std::vector<uint16_t>& c, uint8_t dest, uint8_t size_reg,
                      uint16_t type_idx) {
    c.push_back(static_cast<uint16_t>((static_cast<uint16_t>(size_reg) << 12) |
                                      (static_cast<uint16_t>(dest) << 8) | 0x23));
    c.push_back(type_idx);
}
// instance-of vA, vB, type@CCCC — 22c
static void instance_of(std::vector<uint16_t>& c, uint8_t dest, uint8_t src,
                        uint16_t type_idx) {
    c.push_back(static_cast<uint16_t>((static_cast<uint16_t>(src) << 12) |
                                      (static_cast<uint16_t>(dest) << 8) | 0x20));
    c.push_back(type_idx);
}
// aput vAA, vBB, vCC — 23x
static void aput(std::vector<uint16_t>& c, uint8_t src, uint8_t arr, uint8_t idx) {
    c.push_back(static_cast<uint16_t>((static_cast<uint16_t>(src) << 8) | 0x4B));
    c.push_back(static_cast<uint16_t>(arr |
                                      (static_cast<uint16_t>(idx) << 8)));
}

enum CTypeIdx { CT_TEST = 0, CT_SET_ARR = 1, CT_OBJ_ARR = 2, CT_INT_ARR = 3,
                CT_SET = 4 };
static const char* kCTypes[] = {"LTest;", "[Ljava/util/Set;",
                                "[Ljava/lang/Object;", "[I",
                                "Ljava/util/Set;"};

static DexReport make_c_report() {
    DexReport report;
    report.strings.push_back("m28-array-identity-fixture");
    for (const char* t : kCTypes) report.types.push_back(t);
    report.strings.push_back("LTest;");
    return report;
}

// Executes: v1=2; v0=new [Set;[v1]; v3=0;
//           v2=instance-of v0,[Object;[] → aput v2,intarr[0]      (C1)
//           v4=instance-of v0,Set → aput v4,intarr[1]             (C2)
// Reads the materialized ints back from the heap.
static bool run_drain_shape(DalvikExecutionEngine& engine,
                            bool* c1_object_array, bool* c2_not_set,
                            std::string* detail) {
    DexReport report = make_c_report();
    MethodInfo mi;
    mi.name = "m"; mi.descriptor = "()V"; mi.defining_class = "LTest;";
    mi.registers_size = 16; mi.ins_size = 0; mi.outs_size = 2;
    mi.bytecode.push_back(const4(1, 2));                  // v1 = 2
    new_array(mi.bytecode, 0, 1, CT_SET_ARR);             // v0 = new [Set;[2]
    new_array(mi.bytecode, 5, 1, CT_INT_ARR);             // v5 = new int[2]
    mi.bytecode.push_back(const4(3, 0));                  // v3 = 0
    instance_of(mi.bytecode, 2, 0, CT_OBJ_ARR);           // v2 = v0 instanceof Object[]
    aput(mi.bytecode, 2, 5, 3);                           // v5[0] = v2
    instance_of(mi.bytecode, 4, 0, CT_SET);               // v4 = v0 instanceof Set
    mi.bytecode.push_back(const4(6, 1));                  // v6 = 1
    aput(mi.bytecode, 4, 5, 6);                           // v5[1] = v4
    mi.bytecode.push_back(0x0E);                          // return-void
    ClassInfo ci;
    ci.name = "LTest;";
    ci.superclass_name = "Ljava/lang/Object;";
    ci.direct_methods.push_back(mi);
    report.classes.push_back(ci);
    engine.execute_method(report.classes[0].direct_methods[0], report, {},
                          false);

    // Find the int array in the heap.
    uint32_t int_arr = 0, set_arr = 0;
    for (uint32_t id : engine.get_heap().get_all_ids()) {
        const auto* o = engine.get_heap().get(id);
        if (!o) continue;
        if (o->class_descriptor == "[I" && int_arr == 0) int_arr = id;
        if (o->class_descriptor == "[Ljava/util/Set;" && set_arr == 0)
            set_arr = id;
    }
    if (int_arr == 0 || set_arr == 0) {
        *detail = "arrays not materialized in heap";
        return false;
    }
    auto r0 = engine.get_heap().get_object_field(int_arr, "array[0]");
    auto r1 = engine.get_heap().get_object_field(int_arr, "array[1]");
    auto io_val = [](const DalvikValue& v) -> int {
        return (v.type == DalvikType::INT32 || v.type == DalvikType::BOOLEAN)
                   ? v.int_val : -1;
    };
    if (!r0.has_value() || !r1.has_value() ||
        io_val(*r0) < 0 || io_val(*r1) < 0) {
        *detail = "instance-of results not materialized [";
        for (int i = 0; i < 2; ++i) {
            auto v = engine.get_heap().get_object_field(int_arr,
                                                        "array[" +
                                                            std::to_string(i) +
                                                            "]");
            *detail += " array[" + std::to_string(i) + "=";
            if (v.has_value()) *detail += std::to_string((int)v->type);
            else *detail += "none";
        }
        *detail += " intarr=" + std::to_string(int_arr) +
                   " setarr=" + std::to_string(set_arr) + "]";
        return false;
    }
    *c1_object_array = (io_val(*r0) == 1);
    *c2_not_set = (io_val(*r1) == 0);
    return true;
}

static void group_c() {
    DalvikExecutionEngine engine;
    bool c1 = false, c2 = false;
    std::string detail;
    if (!run_drain_shape(engine, &c1, &c2, &detail)) {
        record("C1 new_array_drain_check", false, detail);
        record("C2 new_array_not_set", false, detail);
        return;
    }
    record("C1 new_array_drain_check", c1,
           c1 ? "" :
           "engine-created [Ljava/util/Set; failed instance-of "
           "[Ljava/lang/Object; — the exact Lwo;.o drain face");
    record("C2 new_array_not_set", c2,
           c2 ? "" : "array classified as Set");
}

int main() {
    std::cout << "── M28 array-type identity law test (issue #573 root + "
                 "Arrays.copyOf law)\n";
    group_a();
    group_b();
    group_c();
    std::cout << (g_fail == 0 ? "ALL PASS" : "HAS FAILURES")
              << " — " << g_pass << " passed, " << g_fail << " failed\n";
    return g_fail == 0 ? 0 : 1;
}
