// s762 — the "two writers, one counter" ArrayList slot law (#762, S294u)
//
// Root cause (measured on the real Opera Mini APK, the S294u field dump):
// the element slots of an ArrayList wrapper (__al_i0__..__al_i15__) were
// FILLED by a bypassing writer (the iput / set_object_field_raw path)
// while __al_n__ — the counter every reader trusts (size(), isEmpty(),
// addAll, the iterator) — stayed 0. 16 registrars stored, size()=0,
// addAll copied nothing, the discovery list stayed empty, Opera Mini had
// no root. The sibling list whose adds arrived as STRING_REF (the bridge
// add() handler, which maintains __al_n__) was correct.
//
// The law (the choke-point fix in DalvikHeap): any writer that stores a
// NON-NULL value into __al_i<N>__ keeps __al_n__ >= N+1. Both Heap entry
// points (set_object_field and set_object_field_raw) route through
// maintain_al_slot_law, so the bridge path, the iput bypass path, and
// every future writer maintain the same counter — one writer, one
// counter. Null stores never raise it (AOSP set(i,null)/remove semantics
// keep size); the counter never shrinks on a lower-slot write.
//
// This law test exercises the DIRECT heap entry points (no DEX needed —
// the failure was below the dispatch layers):
//   A1-A3  the bypass writer (set_object_field_raw) maintains __al_n__
//   B1-B2  the API writer (set_object_field) maintains it identically
//   N1     a NULL_REF store never raises the counter
//   N2     a shift-down store (lower slot, non-null) never shrinks it
//   K1     a non-slot key (an ordinary field) never touches it
//   K2     __al_n__ itself is writable (the bridge's explicit count set)
#include "../src/dex/dalvik_engine_impl.h"

#include <cstdint>
#include <iostream>
#include <string>

using miniandroid::dalvik::DalvikHeap;
using miniandroid::dalvik::DalvikType;
using miniandroid::dalvik::DalvikValue;

static int g_pass = 0, g_fail = 0;

static void record(const std::string& name, bool passed,
                   const std::string& detail) {
    std::cout << (passed ? "  PASS  " : "  FAIL  ") << name;
    if (!detail.empty()) std::cout << " — " << detail;
    std::cout << "\n";
    passed ? ++g_pass : ++g_fail;
}

static DalvikValue make_ref(uint32_t object_id) {
    return DalvikValue::make_object(object_id, "Ljava/lang/Object;");
}

static int64_t read_n(const DalvikHeap& heap, uint32_t o,
                      bool* present = nullptr) {
    auto v = heap.get_object_field(o, "__al_n__");
    if (!v) {
        if (present) *present = false;
        return -1;
    }
    if (present) *present = true;
    if (v->type == DalvikType::INT32 || v->type == DalvikType::SHORT ||
        v->type == DalvikType::BYTE)
        return v->int_val;
    if (v->type == DalvikType::INT64) return v->long_val;
    return -2;
}

int main() {
    std::cout << "== s762_two_writers_law_test — one writer, one counter "
                 "(#762 S294u, the ArrayList slot law) ==\n";
    DalvikHeap heap;
    const uint32_t o = heap.allocate("Ljava/util/ArrayList;", 0, 0);
    const uint32_t elem = heap.allocate("Ljava/lang/Object;", 0, 0);

    // ── A: the BYPASS writer (the #762 failure face) ──
    heap.set_object_field_raw(o, "__al_i0__", make_ref(elem));
    record("a1_raw_writer_slot0", read_n(heap, o) == 1,
           "__al_n__=" + std::to_string(read_n(heap, o)) + " (expected 1)");
    heap.set_object_field_raw(o, "__al_i5__", make_ref(elem));
    record("a2_raw_writer_slot5_jumps", read_n(heap, o) == 6,
           "__al_n__=" + std::to_string(read_n(heap, o)) + " (expected 6)");
    heap.set_object_field_raw(o, "__al_i2__", make_ref(elem));
    record("a3_raw_writer_lower_slot_never_shrinks", read_n(heap, o) == 6,
           "__al_n__=" + std::to_string(read_n(heap, o)) + " (stays 6)");
    heap.set_object_field_raw(o, "__al_i15__", make_ref(elem));
    record("a4_raw_writer_slot15", read_n(heap, o) == 16,
           "__al_n__=" + std::to_string(read_n(heap, o)) + " (expected 16)");

    // ── B: the API writer (the bridge add() path shape) ──
    const uint32_t o2 = heap.allocate("Ljava/util/ArrayList;", 0, 0);
    heap.set_object_field(o2, "__al_i3__", make_ref(elem));
    record("b1_api_writer_slot3", read_n(heap, o2) == 4,
           "__al_n__=" + std::to_string(read_n(heap, o2)) + " (expected 4)");
    heap.set_object_field(o2, "__al_i1__", make_ref(elem));
    record("b2_api_writer_lower_slot_never_shrinks", read_n(heap, o2) == 4,
           "__al_n__=" + std::to_string(read_n(heap, o2)) + " (stays 4)");

    // ── N: the null / non-slot laws ──
    heap.set_object_field_raw(o2, "__al_i10__", DalvikValue::make_null());
    record("n1_null_store_never_raises", read_n(heap, o2) == 4,
           "__al_n__=" + std::to_string(read_n(heap, o2)) + " (stays 4)");
    heap.set_object_field_raw(o2, "someOrdinaryField", make_ref(elem));
    record("n2_ordinary_field_untouched", read_n(heap, o2) == 4,
           "__al_n__=" + std::to_string(read_n(heap, o2)) + " (stays 4)");
    // __al_n__ itself is writable (the bridge's explicit count set is a
    // legal writer — e.g. a clear()/remove() that lowers the count).
    {
        DalvikValue nv;
        nv.type = DalvikType::INT32;
        nv.int_val = 2;
        heap.set_object_field_raw(o2, "__al_n__", nv);
        record("k2_counter_itself_writable", read_n(heap, o2) == 2,
               "__al_n__=" + std::to_string(read_n(heap, o2)) +
                   " (explicit set honored)");
    }

    // ── K: the multi-digit slot parse (__al_i10__ handled as 10) ──
    const uint32_t o3 = heap.allocate("Ljava/util/ArrayList;", 0, 0);
    heap.set_object_field_raw(o3, "__al_i10__", make_ref(elem));
    record("k1_multidigit_slot", read_n(heap, o3) == 11,
           "__al_n__=" + std::to_string(read_n(heap, o3)) + " (expected 11)");

    std::cout << "\n== " << g_pass << " passed / " << g_fail
              << " failed ==\n";
    return g_fail == 0 ? 0 : 1;
}
