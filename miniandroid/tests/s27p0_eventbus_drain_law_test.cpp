// s27p0_eventbus_drain_law_test.cpp — the MINIMAL REPRO + permanent
// regression law for the EventBus.post infinite-drain storm (TR-617-3,
// the #762 fifth-path family: one convention mutates, another answers).
//
// ROOT CAUSE (measured live on the pinned Minos APK, 2026-12-11):
//   EventBus.post drains its eventQueue with `isEmpty()/remove(0)` in a
//   loop. The List model has THREE conventions (the S24 slot store
//   __al_n__/__al_i<k>__, the CollectionShadow vector store, the F-036
//   array mirror). `remove(0)` (dalvik_bridge_domain_jdk.cpp) updates the
//   SLOT store and the array mirror — but NOT the CollectionShadow
//   store. On the NEXT List call the entry dual-sync (S27-W5) sees
//   __al_n__==0, materializes the elements from the STALE shadow store
//   back into the slots, and the queue is resurrected → isEmpty() keeps
//   answering false forever → the post loop spins until the F084
//   infinite-loop guard kills the run (50001 iterations, live evidence:
//   `[S27-W5-DUAL-SYNC] recv=o655 materialized 2 elements` ×24,999).
//
// THE LAW (AOSP/OpenJDK): remove(int) must remove the element from the
// list — EVERY view of that list (slots, shadow, mirror) must agree
// after the mutation. A drained list must answer isEmpty()==true.
//
// This test reproduces the EXACT storm shape WITHOUT the APK:
//   build a list whose elements live in the SHADOW store (the way
//   EventBus' PostingThreadState.eventQueue gets its elements via the
//   shadow-side add), then drain it with the smali loop's own call
//   sequence: isEmpty() → remove(0) → … ×N.
//
// Pre-fix expectation: FAIL (isEmpty keeps answering non-empty).
// Post-fix expectation: PASS (the drain terminates; all stores agree).
//
// Build (same harness law as s25_laws_test):
//   g++ -std=c++17 -O2 -Isrc tests/s27p0_eventbus_drain_law_test.cpp \
//       -o build/tests/s27p0_eventbus_drain_law_test
#include "../src/dex/dalvik_engine_impl.h"
#include "../src/resources/layout_inflater.h"
#include "../src/resources/arsc_parser.h"
#include "../src/apk/apk_parser.h"
#include "../src/framework/android_shadows.h"
#include "../src/framework/shadow_registry.h"
#include "../src/framework/heap_adapter.h"

#include <cstdint>
#include <iostream>
#include <string>
#include <vector>

using miniandroid::dalvik::ApiCallTrace;
using miniandroid::dalvik::DalvikExecutionEngine;
using miniandroid::dalvik::DalvikValue;
using miniandroid::dalvik::DalvikType;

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

// Every engine needs its shadow registry attached (the engine does NOT
// own it — the ApplicationRuntime does in production; the test law
// mirrors that ownership). The registry must hold a CollectionShadow —
// the production registration set (android_shadows.h) includes it.
static miniandroid::framework::ShadowRegistry g_registry;
static miniandroid::framework::DalvikHeapAdapter* g_adapter = nullptr;

static DalvikExecutionEngine& armed_engine(DalvikExecutionEngine& e) {
    static bool init = false;
    if (!init) {
        // The production bridge (application_runtime.cpp:1190): the
        // registry gets a DalvikHeapAdapter view of the engine's heap.
        g_adapter = new miniandroid::framework::DalvikHeapAdapter(
            &e.get_heap_public(), &e);
        g_registry.set_heap(g_adapter);
        g_registry.register_shadow<
            miniandroid::framework::CollectionShadow>();
        init = true;
    }
    e.set_shadow_registry(&g_registry);
    return e;
}

static DalvikValue obj(uint32_t id, const std::string& cls) {
    return DalvikValue::make_object(id, cls);
}

// The storm repro: shadow-backed queue drained by the post-loop's own
// call sequence. Returns the iteration count (must be ≤ the element
// count + 1, never unbounded).
static int drain_shadow_backed_queue(DalvikExecutionEngine& engine,
                                      uint32_t queue, int n_elems,
                                      std::string& detail) {
    auto& heap = engine.get_heap_public();
    const std::string al = "Ljava/util/ArrayList;";
    // Put the elements into the SHADOW store directly (the way the
    // ui_graphics shadow-add arms build a list — the measured live face:
    // PostingThreadState.eventQueue o655 had shadow-side elements).
    auto* reg = engine.get_shadow_registry();
    auto* csh = reg ? reg->find_as<miniandroid::framework::CollectionShadow>()
                    : nullptr;
    if (!csh) {
        detail = "CollectionShadow not registered";
        return -1;
    }
    auto* st = csh->get_or_create(queue, /*is_map=*/false);
    st->elements.clear();
    st->elem_kinds.clear();
    st->elem_strings.clear();
    st->elem_ints.clear();
    // NO __al_n__ slot field — the dual-sync materialization is the
    // first contact (the live o655 face).
    heap.set_object_field(queue, "__al_n__", DalvikValue::make_int(0));

    // Drain loop — the exact smali sequence of EventBus.post at :goto_1e:
    //   while (!queue.isEmpty()) { queue.remove(0); }
    int iters = 0;
    const int kMaxIters = 4 * n_elems + 8;  // the honest bound
    while (iters < kMaxIters) {
        DalvikValue empty;
        if (!bridge(engine, al, "isEmpty", {obj(queue, al)}, empty)) {
            detail = "isEmpty bridge failed";
            return -1;
        }
        if (empty.type != DalvikType::INT32) {
            detail = "isEmpty answered non-int";
            return -1;
        }
        if (empty.int_val != 0) break;  // drained — the loop exits
        DalvikValue removed;
        if (!bridge(engine, al, "remove",
                    {obj(queue, al), DalvikValue::make_int(0)}, removed)) {
            detail = "remove bridge failed";
            return -1;
        }
        ++iters;
    }
    return iters;
}

int main() {
    std::cout << "== s27p0_eventbus_drain_law_test — the TR-617-3 storm repro ==\n";

    // ── R1: the storm face — a shadow-backed queue MUST drain ─────────
    {
        DalvikExecutionEngine engine;
        armed_engine(engine);
        auto& heap = engine.get_heap_public();
        const std::string al = "Ljava/util/ArrayList;";
        uint32_t q = heap.allocate(al, 0, 0);
        const int n = 2;  // the live face: o655 held 2 elements
        std::string detail;
        const int iters = drain_shadow_backed_queue(engine, q, n, detail);
        if (iters < 0) {
            record("R1 shadow-backed drain terminates", false, detail);
        } else {
            record("R1 shadow-backed drain terminates", iters <= n,
                   "iters=" + std::to_string(iters) + " (elements=" +
                       std::to_string(n) +
                       "; pre-fix the loop resurrects removed elements)");
            // Every store must agree the queue is EMPTY.
            auto nf = heap.get_object_field(q, "__al_n__");
            record("R1a slot store empty after drain",
                   nf.has_value() && nf->type == DalvikType::INT32 &&
                       nf->int_val == 0,
                   "__al_n__=" +
                       (nf.has_value() ? std::to_string(nf->int_val)
                                       : std::string("(unset)")));
            auto* reg = engine.get_shadow_registry();
            auto* csh = reg
                ? reg->find_as<miniandroid::framework::CollectionShadow>()
                : nullptr;
            if (csh) {
                auto* st = csh->get_or_create(q, false);
                record("R1b shadow store empty after drain",
                       st->elements.empty(),
                       "shadow_n=" + std::to_string(st->elements.size()));
            }
            auto mlen = heap.get_object_field(q, "__array_length__");
            record("R1c mirror length empty after drain",
                   !mlen.has_value() || (mlen->type == DalvikType::INT32 &&
                                         mlen->int_val == 0),
                   "__array_length__=" +
                       (mlen.has_value() ? std::to_string(mlen->int_val)
                                         : std::string("(unset)")));
        }
    }

    // ── R2: the benign path — slot-built lists keep draining ──────────
    {
        DalvikExecutionEngine engine;
        armed_engine(engine);
        auto& heap = engine.get_heap_public();
        const std::string al = "Ljava/util/ArrayList;";
        uint32_t q = heap.allocate(al, 0, 0);
        for (int i = 0; i < 3; ++i) {
            DalvikValue out;
            bridge(engine, al, "add",
                   {obj(q, al), DalvikValue::make_string("e" +
                           std::to_string(i), 0)}, out);
        }
        int iters = 0;
        while (iters < 100) {
            DalvikValue empty;
            bridge(engine, al, "isEmpty", {obj(q, al)}, empty);
            if (empty.type == DalvikType::INT32 && empty.int_val != 0)
                break;
            DalvikValue rm;
            bridge(engine, al, "remove",
                   {obj(q, al), DalvikValue::make_int(0)}, rm);
            ++iters;
        }
        record("R2 slot-built drain still exact", iters == 3,
               "iters=" + std::to_string(iters) + " (3 elements)");
    }

    // ── R3: the remove(Object) arm agrees too ────────────────────────
    {
        DalvikExecutionEngine engine;
        armed_engine(engine);
        auto& heap = engine.get_heap_public();
        const std::string al = "Ljava/util/ArrayList;";
        uint32_t q = heap.allocate(al, 0, 0);
        // shadow-backed single element
        auto* reg = engine.get_shadow_registry();
        auto* csh = reg
            ? reg->find_as<miniandroid::framework::CollectionShadow>()
            : nullptr;
        if (csh) {
            auto* st = csh->get_or_create(q, false);
            st->elements.assign({7u});
            st->elem_kinds.assign({1});
            heap.set_object_field(q, "__al_n__", DalvikValue::make_int(0));
            DalvikValue out;
            bridge(engine, al, "remove",
                   {obj(q, al), DalvikValue::make_object(7, "Ljava/lang/Object;")},
                   out);
            DalvikValue empty;
            bridge(engine, al, "isEmpty", {obj(q, al)}, empty);
            record("R3 remove(Object) drains shadow store",
                   empty.type == DalvikType::INT32 && empty.int_val != 0,
                   "isEmpty=" + std::to_string(empty.int_val));
        }
    }

    // ── R4: clear() also syncs the shadow ─────────────────────────────
    {
        DalvikExecutionEngine engine;
        armed_engine(engine);
        auto& heap = engine.get_heap_public();
        const std::string al = "Ljava/util/ArrayList;";
        uint32_t q = heap.allocate(al, 0, 0);
        auto* reg = engine.get_shadow_registry();
        auto* csh = reg
            ? reg->find_as<miniandroid::framework::CollectionShadow>()
            : nullptr;
        if (csh) {
            auto* st = csh->get_or_create(q, false);
            st->elements.assign({1u, 2u});
            st->elem_kinds.assign({1, 1});
            heap.set_object_field(q, "__al_n__", DalvikValue::make_int(0));
            DalvikValue out;
            bridge(engine, al, "clear", {obj(q, al)}, out);
            auto* st2 = csh->get_or_create(q, false);
            DalvikValue empty;
            bridge(engine, al, "isEmpty", {obj(q, al)}, empty);
            record("R4 clear() drains the shadow store",
                   st2->elements.empty() &&
                       empty.type == DalvikType::INT32 && empty.int_val != 0,
                   "shadow_n=" + std::to_string(st2->elements.size()));
        }
    }

    // ── R5: the queue arms (offer/poll) — the #670 o477 face ─────────
    // A coroutine event queue drains via poll()/offer() (the ArrayDeque
    // law, the Lj$/util/h event-loop family). Pre-arm-sync: poll() shrank
    // the slot store but left BOTH the shadow and the mirror stale — the
    // next entry re-materialized 2 elements and the loop spun forever
    // (Delta Chat o477: 29,521 refill receipts in one 280s run).
    {
        DalvikExecutionEngine engine;
        armed_engine(engine);
        auto& heap = engine.get_heap_public();
        const std::string al = "Ljava/util/ArrayDeque;";
        uint32_t q = heap.allocate(al, 0, 0);
        auto* reg = engine.get_shadow_registry();
        auto* csh = reg
            ? reg->find_as<miniandroid::framework::CollectionShadow>()
            : nullptr;
        if (!csh) {
            record("R5 queue arms registered", false,
                   "CollectionShadow not registered");
        } else {
            auto* st = csh->get_or_create(q, false);
            st->elements.assign({31u, 32u});
            st->elem_kinds.assign({1, 1});
            heap.set_object_field(q, "__al_n__",
                                  DalvikValue::make_int(0));
            // Drain via the queue loop's own sequence:
            //   while ((e = queue.poll()) != null) { ... }
            int iters = 0;
            while (iters < 100) {
                DalvikValue popped;
                if (!bridge(engine, al, "poll", {obj(q, al)}, popped)) {
                    record("R5 poll() bridge answered", false,
                           "poll bridge failed");
                    break;
                }
                if (popped.type == DalvikType::OBJECT_REF ||
                    (popped.type == DalvikType::STRING_REF)) {
                    ++iters;
                    continue;
                }
                break;  // poll answered null — drained
            }
            record("R5 queue drain terminates via poll()", iters == 2,
                   "iters=" + std::to_string(iters) +
                       " (2 shadow-backed elements; pre-sync the drain "
                       "resurrects and iters hits the 100 bound)");
            // All three stores must agree the queue is EMPTY.
            DalvikValue empty;
            bridge(engine, al, "isEmpty", {obj(q, al)}, empty);
            auto* st2 = csh->get_or_create(q, false);
            auto mlen = heap.get_object_field(q, "__array_length__");
            record("R5a queue stores agree empty after poll-drain",
                   empty.type == DalvikType::INT32 && empty.int_val != 0 &&
                       st2->elements.empty() &&
                       (!mlen.has_value() ||
                        (mlen->type == DalvikType::INT32 &&
                         mlen->int_val == 0)),
                   "isEmpty=" +
                       std::to_string(empty.type == DalvikType::INT32
                                          ? empty.int_val
                                          : -1) +
                       " shadow_n=" + std::to_string(st2->elements.size()));
            // R5b: the add-side — offer() must ALSO sync both stores
            // (a shadow-state list that receives an offer must show the
            // new element, not resurrect its stale 2).
            uint32_t q2 = heap.allocate(al, 0, 0);
            auto* st3 = csh->get_or_create(q2, false);
            st3->elements.assign({51u});
            st3->elem_kinds.assign({1});
            heap.set_object_field(q2, "__al_n__",
                                  DalvikValue::make_int(0));
            DalvikValue off;
            bridge(engine, al, "offer",
                   {obj(q2, al), DalvikValue::make_string("x", 0)}, off);
            DalvikValue sz;
            bridge(engine, al, "size", {obj(q2, al)}, sz);
            record("R5b offer() adds (does not resurrect)",
                   sz.type == DalvikType::INT32 && sz.int_val == 2,
                   "size=" +
                       std::to_string(sz.type == DalvikType::INT32
                                          ? sz.int_val
                                          : -1) +
                       " (1 shadow + 1 offered; pre-sync the stale shadow "
                       "overwrote the offer)");
        }
    }

    std::cout << "\n" << g_pass << " PASS, " << g_fail << " FAIL\n";
    return g_fail == 0 ? 0 : 1;
}
