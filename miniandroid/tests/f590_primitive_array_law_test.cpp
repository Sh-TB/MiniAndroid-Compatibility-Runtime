// F590 PRIMITIVE-ARRAY LAW TEST — issue #771 (MISSION 22)
//
// The three F590 candidates from the owner's external-audit investigation
// ticket, as executable regression tests (the #771 "Mandatory Main Coder
// workflow" step 5/6: real tests; each pre-fix failure demonstrated, or
// the candidate rejected with evidence).
//
// CANDIDATE-1 (char[] loses its upper 8 bits):
//   A1/A2  interpreter round-trip: aput-char 0x1234 / 0xABCD → aget-char
//          must preserve the full 16-bit value (pre-fix: 0x34 / 0xCD).
//   A3     f590 snapshot of a [C holding CHAR-typed 16-bit elements must
//          serialize the full UTF-16 code unit (pre-fix: low byte only —
//          the storage type itself was 8-bit).
//   A4     f590 commit of a native 0x1234 store into [C must land the full
//          value (pre-fix: make_char((char)(h & 0xFF)) → 0x0034).
// CANDIDATE-2 (multidimensional arrays misclassified as primitive):
//   B1/B2  [[I and [[Ljava/lang/String; must be REJECTED by both the
//          snapshot and the write path (pre-fix: the desc[1]=='L' guard
//          passes them — [[… descriptors carry '[' at desc[1] — and the
//          write path CORRUPTS their elements with make_byte stores).
//   B3/B4  [Ljava/lang/String; and non-array classes stay rejected.
//   B5     the EIGHT primitive descriptors ([Z [B [C [S [I [J [F [D) are
//          accepted with the correct byte lengths (the acceptance sweep).
// CANDIDATE-3 (unchanged [B writes cause INT32 → BYTE type drift):
//   C1     [B with INT32-stored elements {0,1,127,128,255}: an IDENTICAL
//          write-back must not rewrite any element (pre-fix: 128/255
//          compare unequal against the sign-extended byte and are
//          spuriously rewritten as BYTE).
//   C2     a genuinely CHANGED byte is rewritten in the canonical BYTE
//          form (the rewrite path itself — regression guard).
//   C3     the F-NEW-606 element-type family (BYTE/BOOLEAN storage) keeps
//          matching identical writes (no rewrite) — regression guard.
//
// Build: make build/tests/f590_primitive_array_law_test  (linked against
// the production split CORE_OBJECTS — DALVIK_SPLIT=1 default build).

#include "../src/dex/dalvik_engine_impl.h"

#include <cstdint>
#include <cstring>
#include <iostream>
#include <string>
#include <vector>

using miniandroid::dalvik::DalvikExecutionEngine;
using miniandroid::dalvik::DalvikValue;
using miniandroid::dalvik::DalvikType;
using miniandroid::dex::ClassInfo;
using miniandroid::dex::DexReport;
using miniandroid::dex::MethodInfo;

struct TestResult {
    std::string name;
    bool passed = false;
    std::string detail;
};
static std::vector<TestResult> g_results;

static void record(const std::string& name, bool passed,
                   const std::string& detail = "") {
    g_results.push_back({name, passed, detail});
    std::cout << (passed ? "  PASS  " : "  FAIL  ") << name;
    if (!detail.empty()) std::cout << " — " << detail;
    std::cout << "\n";
}

// ------------------------------------------------------------- encodings
// const/4 vA, #+B — 11n
static uint16_t const4(uint8_t reg, int8_t lit) {
    return static_cast<uint16_t>((static_cast<uint16_t>(lit & 0xF) << 12) |
                                 (static_cast<uint16_t>(reg & 0xF) << 8) | 0x12);
}
// const/16 vAA, #+BBBB — 21s
static void const16(std::vector<uint16_t>& c, uint8_t reg, int16_t lit) {
    c.push_back(static_cast<uint16_t>((static_cast<uint16_t>(reg) << 8) | 0x13));
    c.push_back(static_cast<uint16_t>(lit));
}
// const vAA, #+BBBBBBBB — 31i
static void const32(std::vector<uint16_t>& c, uint8_t reg, int32_t lit) {
    c.push_back(static_cast<uint16_t>((static_cast<uint16_t>(reg) << 8) | 0x14));
    const uint32_t u = static_cast<uint32_t>(lit);
    c.push_back(static_cast<uint16_t>(u & 0xFFFF));
    c.push_back(static_cast<uint16_t>(u >> 16));
}
// new-array vA, vB, type@CCCC — 22c
static void new_array(std::vector<uint16_t>& c, uint8_t dest, uint8_t size_reg,
                      uint16_t type_idx) {
    c.push_back(static_cast<uint16_t>((static_cast<uint16_t>(size_reg) << 12) |
                                      (static_cast<uint16_t>(dest) << 8) | 0x23));
    c.push_back(type_idx);
}
// 23x helpers (AA|op, BB|CC)
static void op23x(std::vector<uint16_t>& c, uint8_t a, uint8_t op,
                  uint8_t b, uint8_t cc) {
    c.push_back(static_cast<uint16_t>((static_cast<uint16_t>(a) << 8) | op));
    c.push_back(static_cast<uint16_t>(b | (static_cast<uint16_t>(cc) << 8)));
}
static void aput(std::vector<uint16_t>& c, uint8_t src, uint8_t arr, uint8_t idx) {
    op23x(c, src, 0x4B, arr, idx);   // aput
}
static void aput_char(std::vector<uint16_t>& c, uint8_t src, uint8_t arr, uint8_t idx) {
    op23x(c, src, 0x50, arr, idx);   // aput-char
}
static void aget_char(std::vector<uint16_t>& c, uint8_t dst, uint8_t arr, uint8_t idx) {
    op23x(c, dst, 0x49, arr, idx);   // aget-char
}
static uint16_t return_void() { return 0x0E; }

// ------------------------------------------------------------ heap helpers

static uint32_t make_array(DalvikExecutionEngine& engine, const std::string& desc,
                           int len) {
    auto& heap = engine.get_heap_public();
    const uint32_t oid = heap.allocate(desc, 0, 0);
    heap.set_object_field(oid, "__array_length__", DalvikValue::make_int(len));
    return oid;
}

static std::optional<DalvikValue> elem(DalvikExecutionEngine& engine,
                                       uint32_t oid, int i) {
    return engine.get_heap_public().get_object_field(
        oid, "array[" + std::to_string(i) + "]");
}

// ------------------------------------------------------- interpreter cases
// The fixture's shared type table.

enum TypeIdx { T_TEST = 0, T_CHAR_ARR = 1, T_INT_ARR = 2 };
static const char* kTypes[] = {"LTest;", "[C", "[I"};

static DexReport make_report() {
    DexReport report;
    report.strings.push_back("f590-fixture");
    for (const char* t : kTypes) report.types.push_back(t);
    report.strings.push_back("LTest;");
    return report;
}

static void push_test_class(DexReport& report, const MethodInfo& mi) {
    ClassInfo ci;
    ci.name = "LTest;";
    ci.superclass_name = "Ljava/lang/Object;";
    ci.direct_methods.push_back(mi);
    report.classes.push_back(ci);
}

static uint32_t find_array_id(const DalvikExecutionEngine& engine) {
    for (uint32_t id : engine.get_heap().get_all_ids()) {
        const auto* obj = engine.get_heap().get(id);
        if (obj && !obj->class_descriptor.empty() &&
            obj->class_descriptor[0] == '[') return id;
    }
    return 0;
}

static int32_t heap_elem_int(const DalvikExecutionEngine& engine,
                             uint32_t arr_id, int idx) {
    // R-NEW-548: array elements live in the dense array_store vector —
    // read through the "array[N]" adapter API, never the fields map.
    auto v = engine.get_heap().get_object_field(
        arr_id, "array[" + std::to_string(idx) + "]");
    if (!v.has_value() || v->type != miniandroid::dalvik::DalvikType::INT32)
        return -999999;
    return v->int_val;
}

// A1/A2: v0 = new char[2]; v2 = <value>; v0[0] = (char) v2;
//        v4 = v0[0]; v0[1] = v4;  — the aget result is materialized in the
//        heap by the plain aput so the round-trip is observable.
static bool case_char_roundtrip(DalvikExecutionEngine& engine,
                                int32_t value, std::string* d) {
    DexReport report = make_report();
    MethodInfo mi;
    mi.name = "m"; mi.descriptor = "()V"; mi.defining_class = "LTest;";
    mi.registers_size = 16; mi.ins_size = 0; mi.outs_size = 2;
    mi.bytecode.push_back(const4(1, 2));                 // v1 = 2
    new_array(mi.bytecode, 0, 1, T_CHAR_ARR);            // v0 = new [C[2]
    if (value >= -32768 && value <= 32767) {
        const16(mi.bytecode, 2, static_cast<int16_t>(value));
    } else {
        const32(mi.bytecode, 2, value);                  // const v2, value
    }
    mi.bytecode.push_back(const4(3, 0));                // v3 = idx 0
    aput_char(mi.bytecode, 2, 0, 3);                     // v0[0] = (char) v2
    aget_char(mi.bytecode, 4, 0, 3);                     // v4 = v0[0]
    mi.bytecode.push_back(const4(5, 1));                // v5 = idx 1
    aput(mi.bytecode, 4, 0, 5);                          // v0[1] = v4 (INT32)
    mi.bytecode.push_back(return_void());
    push_test_class(report, mi);
    engine.execute_method(report.classes[0].direct_methods[0], report, {}, false);
    const uint32_t arr = find_array_id(engine);
    const int32_t got = heap_elem_int(engine, arr, 1);
    const bool ok = arr != 0 && got == value;
    char buf[96];
    std::snprintf(buf, sizeof(buf), "stored 0x%X roundtrip 0x%X", value, got);
    *d = buf;
    return ok;
}

// ------------------------------------------------------------- f590 cases

// A3: [C snapshot must serialize the FULL 16-bit code unit.
static bool case_C_snapshot_16bit(DalvikExecutionEngine& e, std::string* d) {
    const uint32_t oid = make_array(e, "[C", 2);
    auto& heap = e.get_heap_public();
    heap.set_object_field(oid, "array[0]",
                          DalvikValue::make_char(static_cast<uint16_t>(0x1234)));
    heap.set_object_field(oid, "array[1]",
                          DalvikValue::make_char(static_cast<uint16_t>(0xABCD)));
    void* addr = nullptr; size_t len = 0;
    if (!e.f590_primitive_array(oid, &addr, &len)) { *d = "snapshot rejected"; return false; }
    const uint8_t* b = static_cast<const uint8_t*>(addr);
    const bool ok = len == 4 && b[0] == 0x34 && b[1] == 0x12 &&
                    b[2] == 0xCD && b[3] == 0xAB;
    char buf[128];
    std::snprintf(buf, sizeof(buf), "len=%zu bytes=%02X %02X %02X %02X",
                  len, len > 0 ? b[0] : 0, len > 1 ? b[1] : 0,
                  len > 2 ? b[2] : 0, len > 3 ? b[3] : 0);
    *d = buf;
    std::free(addr);
    return ok;
}

// A4: a native commit of 0x1234 into [C must land the full value.
static bool case_C_commit_16bit(DalvikExecutionEngine& e, std::string* d) {
    const uint32_t oid = make_array(e, "[C", 1);
    e.get_heap_public().set_object_field(
        oid, "array[0]", DalvikValue::make_int(0x0041));   // 'A'
    void* addr = nullptr; size_t len = 0;
    if (!e.f590_primitive_array(oid, &addr, &len)) { *d = "snapshot rejected"; return false; }
    // native code writes the UTF-16 code unit 0x1234 (little-endian)
    uint8_t modified[2] = {0x34, 0x12};
    const bool wok = e.f590_primitive_array_write(oid, modified, 2);
    std::free(addr);
    if (!wok) { *d = "write rejected"; return false; }
    const auto v = elem(e, oid, 0);
    if (!v.has_value()) { *d = "element missing"; return false; }
    uint32_t got = 0xDEAD;
    if (v->type == DalvikType::CHAR) got = v->char_val;
    else if (v->type == DalvikType::INT32) got = static_cast<uint32_t>(v->int_val) & 0xFFFF;
    const bool ok = got == 0x1234;
    char buf[96];
    std::snprintf(buf, sizeof(buf), "committed type=%s value=0x%X",
                  v->type == DalvikType::CHAR ? "CHAR"
                  : v->type == DalvikType::INT32 ? "INT32" : "other", got);
    *d = buf;
    return ok;
}

// B1/B2/B3: the descriptor whitelist (snapshot AND write must reject).
static bool case_reject_descriptor(DalvikExecutionEngine& e,
                                   const std::string& desc, std::string* d) {
    const uint32_t oid = make_array(e, desc, 2);
    auto& heap = e.get_heap_public();
    heap.set_object_field(oid, "array[0]", DalvikValue::make_int(0x77));
    void* addr = nullptr; size_t len = 0;
    const bool snap_ok = e.f590_primitive_array(oid, &addr, &len);  // want false
    if (addr) std::free(addr);
    uint8_t data[2] = {0x11, 0x22};
    const bool write_ok =
        e.f590_primitive_array_write(oid, data, 2);                   // want false
    const auto v = elem(e, oid, 0);
    const bool untouched =
        v.has_value() && v->type == DalvikType::INT32 && v->int_val == 0x77;
    const bool ok = !snap_ok && !write_ok && untouched;
    *d = "snapshot_ret=" + std::to_string(snap_ok) +
         " write_ret=" + std::to_string(write_ok) +
         " elem_touched=" + std::to_string(!untouched);
    return ok;
}

// B4: non-array class descriptor rejected.
static bool case_reject_non_array(DalvikExecutionEngine& e, std::string* d) {
    const uint32_t oid = e.get_heap_public().allocate(
        "Ljava/lang/String;", 0, 0);
    void* addr = nullptr; size_t len = 0;
    const bool ok = oid != 0 &&
                    !e.f590_primitive_array(oid, &addr, &len);
    if (addr) std::free(addr);
    *d = std::string("snapshot_ret=") + std::to_string(ok ? 0 : 1);
    return ok;
}

// B5: the eight primitive descriptors — accepted, correct byte length,
// spot-checked content.
static bool case_primitive_sweep(DalvikExecutionEngine& e, std::string* d) {
    struct Row { const char* desc; int count; size_t want_len; };
    const Row rows[] = {
        {"[Z", 2, 2}, {"[B", 2, 2}, {"[C", 2, 4}, {"[S", 2, 4},
        {"[I", 2, 8}, {"[J", 1, 8}, {"[F", 1, 4}, {"[D", 1, 8},
    };
    for (const auto& r : rows) {
        const uint32_t oid = make_array(e, r.desc, r.count);
        void* addr = nullptr; size_t len = 0;
        if (!e.f590_primitive_array(oid, &addr, &len) || len != r.want_len) {
            *d = std::string(r.desc) + " len=" + std::to_string(len) +
                 " want=" + std::to_string(r.want_len);
            if (addr) std::free(addr);
            return false;
        }
        std::free(addr);
    }
    *d = "8/8 primitive descriptors accepted with correct byte lengths";
    return true;
}

// C1: [B INT32-stored {0,1,127,128,255} — identical write-back must NOT
// rewrite any element.
static bool case_B_no_drift(DalvikExecutionEngine& e, std::string* d) {
    const int32_t vals[5] = {0, 1, 127, 128, 255};
    const uint32_t oid = make_array(e, "[B", 5);
    auto& heap = e.get_heap_public();
    for (int i = 0; i < 5; ++i)
        heap.set_object_field(oid, "array[" + std::to_string(i) + "]",
                              DalvikValue::make_int(vals[i]));
    void* addr = nullptr; size_t len = 0;
    if (!e.f590_primitive_array(oid, &addr, &len) || len != 5) {
        *d = "snapshot failed";
        if (addr) std::free(addr);
        return false;
    }
    const bool wok = e.f590_primitive_array_write(oid, addr, len);  // identical
    std::free(addr);
    if (!wok) { *d = "write rejected"; return false; }
    for (int i = 0; i < 5; ++i) {
        const auto v = elem(e, oid, i);
        if (!v.has_value() || v->type != DalvikType::INT32 ||
            v->int_val != vals[i]) {
            *d = "element " + std::to_string(i) + " (value " +
                 std::to_string(vals[i]) + ") was rewritten to type " +
                 std::to_string(static_cast<int>(v ? v->type
                                                   : DalvikType::REGISTER_UNSET));
            return false;
        }
    }
    *d = "5/5 unchanged INT32 elements kept their type and value";
    return true;
}

// C2: a genuinely changed byte is rewritten in the canonical BYTE form.
static bool case_B_changed_byte(DalvikExecutionEngine& e, std::string* d) {
    const uint32_t oid = make_array(e, "[B", 2);
    auto& heap = e.get_heap_public();
    heap.set_object_field(oid, "array[0]", DalvikValue::make_int(0x00));
    heap.set_object_field(oid, "array[1]", DalvikValue::make_int(0x7F));
    uint8_t data[2] = {0x7F, 0x7F};   // element 0 changed 0x00 -> 0x7F
    if (!e.f590_primitive_array_write(oid, data, 2)) {
        *d = "write rejected"; return false;
    }
    const auto v0 = elem(e, oid, 0);
    const auto v1 = elem(e, oid, 1);
    const bool ok = v0.has_value() && v0->type == DalvikType::BYTE &&
                    v0->byte_val == 0x7F &&
                    v1.has_value() && v1->type == DalvikType::INT32 &&
                    v1->int_val == 0x7F;
    *d = std::string("changed elem type=") +
         (v0 && v0->type == DalvikType::BYTE ? "BYTE(ok)" : "other") +
         " unchanged elem kept=" +
         (v1 && v1->type == DalvikType::INT32 ? "yes" : "no");
    return ok;
}

// C3: the F-NEW-606 family (BYTE/BOOLEAN storage) still matches identical
// writes (no rewrite) — regression guard for the compare change.
static bool case_B_family_guard(DalvikExecutionEngine& e, std::string* d) {
    const uint32_t oid = make_array(e, "[B", 2);
    auto& heap = e.get_heap_public();
    heap.set_object_field(oid, "array[0]", DalvikValue::make_byte(-56));  // 0xC8
    heap.set_object_field(oid, "array[1]", DalvikValue::make_bool(true)); // 0x01
    void* addr = nullptr; size_t len = 0;
    if (!e.f590_primitive_array(oid, &addr, &len) || len != 2) {
        *d = "snapshot failed";
        if (addr) std::free(addr);
        return false;
    }
    const uint8_t want[2] = {0xC8, 0x01};
    const bool bytes_ok = std::memcmp(addr, want, 2) == 0;
    const bool wok = e.f590_primitive_array_write(oid, addr, len);
    std::free(addr);
    if (!wok || !bytes_ok) { *d = "snapshot bytes or write failed"; return false; }
    const auto v0 = elem(e, oid, 0);
    const auto v1 = elem(e, oid, 1);
    const bool ok = v0.has_value() && v0->type == DalvikType::BYTE &&
                    v1.has_value() && v1->type == DalvikType::BOOLEAN;
    *d = "BYTE/BOOLEAN family unchanged (no rewrite)";
    return ok;
}

int main() {
    std::cout << "=== F590 primitive-array law test (issue #771) ===\n";

    {   // CANDIDATE-1 — interpreter round-trips (fresh engine per case)
        DalvikExecutionEngine e; e.config_.generate_trace = false;
        std::string d;
        record("A1_char_roundtrip_0x1234",
               case_char_roundtrip(e, 0x1234, &d), d);
    }
    {
        DalvikExecutionEngine e; e.config_.generate_trace = false;
        std::string d;
        record("A2_char_roundtrip_0xABCD",
               case_char_roundtrip(e, 0xABCD, &d), d);
    }
    {   // CANDIDATE-1 — f590 snapshot + commit (16-bit preservation)
        DalvikExecutionEngine e; e.config_.generate_trace = false;
        std::string d;
        record("A3_C_snapshot_16bit", case_C_snapshot_16bit(e, &d), d);
    }
    {
        DalvikExecutionEngine e; e.config_.generate_trace = false;
        std::string d;
        record("A4_C_commit_16bit", case_C_commit_16bit(e, &d), d);
    }
    {   // CANDIDATE-2 — descriptor whitelist
        DalvikExecutionEngine e; e.config_.generate_trace = false;
        std::string d;
        record("B1_nested_int_array_rejected",
               case_reject_descriptor(e, "[[I", &d), d);
    }
    {
        DalvikExecutionEngine e; e.config_.generate_trace = false;
        std::string d;
        record("B2_nested_string_array_rejected",
               case_reject_descriptor(e, "[[Ljava/lang/String;", &d), d);
    }
    {
        DalvikExecutionEngine e; e.config_.generate_trace = false;
        std::string d;
        record("B3_object_array_rejected",
               case_reject_descriptor(e, "[Ljava/lang/String;", &d), d);
    }
    {
        DalvikExecutionEngine e; e.config_.generate_trace = false;
        std::string d;
        record("B4_non_array_rejected", case_reject_non_array(e, &d), d);
    }
    {
        DalvikExecutionEngine e; e.config_.generate_trace = false;
        std::string d;
        record("B5_primitive_sweep", case_primitive_sweep(e, &d), d);
    }
    {   // CANDIDATE-3 — [B unchanged-write type drift
        DalvikExecutionEngine e; e.config_.generate_trace = false;
        std::string d;
        record("C1_B_identical_write_no_drift", case_B_no_drift(e, &d), d);
    }
    {
        DalvikExecutionEngine e; e.config_.generate_trace = false;
        std::string d;
        record("C2_B_changed_byte_rewritten", case_B_changed_byte(e, &d), d);
    }
    {
        DalvikExecutionEngine e; e.config_.generate_trace = false;
        std::string d;
        record("C3_B_family_guard", case_B_family_guard(e, &d), d);
    }

    int passed = 0, failed = 0;
    for (const auto& r : g_results) (r.passed ? passed : failed)++;
    std::cout << "\nRESULT: " << passed << " passed, " << failed << " failed\n";
    return failed == 0 ? 0 : 1;
}
