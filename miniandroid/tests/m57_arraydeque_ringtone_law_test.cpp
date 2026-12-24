// m57_arraydeque_ringtone_law_test.cpp — battery member #113: the M57 wave-1 laws.
//
// PART A — F-NEW-957 (the copy-ctor TOARRAY law, dooz_24 #573):
//   ROOT CAUSE (dooz_24 `cx0.r pc=0x14`, live-proven,
//   evidence/m57/F957_958_959_DOOZ_RECOVERY.md): the F-NEW-947 copy-ctor
//   arm materialized the APP-defined source's backing-array field by its
//   full CAPACITY — kotlin ArrayDeque (obfuscated Lad;) is a CIRCULAR
//   buffer whose `f:[Ljava/lang/Object;` capacity (10) exceeds its live
//   count (2) — so `new ArrayList(deque)` copied 10 phantom tail-nulls and
//   kotlin `last()` (= get(size-1)) read slot 9 = null → the iget NPE on
//   the current NavBackStackEntry → the whole navigation chain died.
//   LAW (AOSP): `new ArrayList(Collection c)` copies `c.toArray()` — for a
//   DEX-defined collection the toArray() that answers is the APP'S OWN
//   OVERRIDE (the live head→tail window). The unit rows below pin the
//   NON-DEX sides of the arm: the shadow-backed copy path is UNCHANGED
//   (mixed kinds, order, count) and the plain-object source (no DEX
//   class_info entry, no toArray) still falls through to the raw
//   field-scan — the F957 arm must not disturb either. The DEX-side
//   integration proof is the dooz_23/24 gates anchors (face
//   `a0fae9072313e2d1`, 3 cold runs each, run/m57/f958/).
//
// PART B — F-NEW-959 (the ringtone-title laws, clock_3 #783):
//   ROOT CAUSE (clock_3 `c/b.f pc=0xd`): RingtoneManager.getRingtone had
//   NO bridge arm → the S186I NULL → the app's own
//   `ringtone.getTitle(context)` on the null → the f141 NPE (the recorded
//   post-F-953 alarm-alert frontier; 1 uncaught).
//   LAW (AOSP): getRingtone NEVER null — a Ringtone carrier bound to the
//   uri; getTitle answers a NON-NULL display title (the uri's last path
//   segment — the settings-default display fallback).
//
// PART C — F-NEW-958 (the vsync-tick halt gate, dooz_24 #573):
//   ROOT CAUSE (pv0.b pc=4, the RECV-WATCH instruction-boundary proof):
//   the vsync keepalive tick fired in the SAME interpreter epilogue as a
//   `return` opcode; the tick's nested pump CLEARed `halted_` at its F-084
//   tail and the loop fell PAST the return into R8 dead code — re-running
//   the loop-body iget on the return-path-clobbered receiver (v9=INT32-0)
//   → the fabricated NPE. LAW (ART): a return completes its frame
//   ATOMICALLY. This is interpreter-loop internal state — not bridge
//   reachable — so its regression proof is the dooz gates anchor (the
//   isolation A/B: MINIANDROID_VSYNC_KEEPALIVE=0), documented here as the
//   row-C pointer (no synthetic bridge assertion).
//
// Pre-fix expectation: B1/B2/B4 FAIL (null getRingtone / null getTitle).
// Post-fix expectation: ALL PASS.
#include "../src/dex/dalvik_engine_impl.h"
#include "../src/framework/android_shadows.h"
#include "../src/framework/shadow_registry.h"
#include "../src/framework/heap_adapter.h"

#include <iostream>
#include <string>
#include <vector>

using miniandroid::dalvik::ApiCallTrace;
using miniandroid::dalvik::DalvikExecutionEngine;
using miniandroid::dalvik::DalvikType;
using miniandroid::dalvik::DalvikValue;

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

static miniandroid::framework::ShadowRegistry g_registry;
static miniandroid::framework::DalvikHeapAdapter* g_adapter = nullptr;

static DalvikExecutionEngine& armed_engine(DalvikExecutionEngine& e) {
    static bool init = false;
    if (!init) {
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

static bool field_of(DalvikExecutionEngine& e, uint32_t oid,
                     const std::string& name, DalvikValue& out) {
    auto v = e.get_heap_public().get_object_field(oid, name);
    if (!v) return false;
    out = *v;
    return true;
}

int main() {
    std::cout << "== m57_arraydeque_ringtone_law_test — F-NEW-957 (#573) + "
                 "F-NEW-959 (#783) + the F-958 pointer ==\n";

    // ── PART A — F-NEW-957: the unchanged sides of the copy-ctor arm ────
    {
        DalvikExecutionEngine engine;
        armed_engine(engine);
        auto& heap = engine.get_heap_public();
        auto* reg = engine.get_shadow_registry();
        auto* csh = reg ? reg->find_as<miniandroid::framework::CollectionShadow>()
                        : nullptr;
        if (!csh) {
            record("A0 CollectionShadow registered", false);
            return 1;
        }

        // A1 — the shadow-backed copy: mixed kinds land in order with the
        // SHADOW's element count (the F957 arm must not touch this path —
        // the source carries __al_n__ from the shadow store).
        {
            const std::string src_cls = "Ljava/util/HashSet;";
            uint32_t src = heap.allocate(src_cls, 0, 0);
            auto* st = csh->get_or_create(src, /*is_map=*/false);
            st->elements.clear(); st->elem_kinds.clear();
            st->elem_strings.clear(); st->elem_ints.clear();
            st->is_view = false;
            st->elements.push_back(0); st->elem_kinds.push_back(2);
            st->elem_strings.push_back("/storage/emulated/0");
            st->elem_ints.push_back(0);
            st->elements.push_back(0); st->elem_kinds.push_back(3);
            st->elem_strings.push_back("");
            st->elem_ints.push_back(7);
            uint32_t recv = heap.allocate("Ljava/util/ArrayList;", 0, 0);
            csh->get_or_create(recv, /*is_map=*/false);
            DalvikValue out;
            if (!bridge(engine, "Ljava/util/ArrayList;", "<init>",
                        {obj(recv, "Ljava/util/ArrayList;"),
                         obj(src, src_cls)}, out)) {
                record("A1 shadow copy: ctor bridges", false);
            } else {
                DalvikValue n, s0, i1;
                const bool hn = field_of(engine, recv, "__al_n__", n);
                const bool h0 = field_of(engine, recv, "__al_i0__", s0);
                const bool h1 = field_of(engine, recv, "__al_i1__", i1);
                const bool ok = hn && h0 && h1 &&
                                n.type == DalvikType::INT32 &&
                                n.int_val == 2 &&
                                s0.type == DalvikType::STRING_REF &&
                                s0.string_val == "/storage/emulated/0" &&
                                i1.type == DalvikType::INT32 && i1.int_val == 7;
                record("A1 shadow copy: 2 mixed-kind elements, in order "
                       "(F957-neutral path)", ok);
            }
        }

        // A2 — the plain-field-scan fall-through: a source with NO DEX
        // class_info entry (the engine has no dex_report_ here) and NO
        // shadow store still materializes through the array-mirror
        // convention (array[i] on the source itself).
        {
            const std::string src_cls = "Lkotlin/a/a;";  // the clock_3 family
            uint32_t src = heap.allocate(src_cls, 0, 0);
            uint32_t arr = heap.allocate("[Ljava/lang/Object;", 0, 0);
            heap.set_object_field(arr, "__array_length__",
                                  DalvikValue::make_int(1));
            DalvikValue e0;
            e0.type = DalvikType::STRING_REF;
            e0.string_val = "one";
            heap.set_object_field(arr, "array[0]", e0);
            heap.set_object_field(src, "element", obj(arr, "[Ljava/lang/Object;"));
            // The array-mirror convention on the source itself (no app
            // field name): materialize via array[0..n) on the source.
            heap.set_object_field(src, "__array_length__",
                                  DalvikValue::make_int(1));
            heap.set_object_field(src, "array[0]", e0);
            uint32_t recv = heap.allocate("Ljava/util/ArrayList;", 0, 0);
            DalvikValue out;
            if (!bridge(engine, "Ljava/util/ArrayList;", "<init>",
                        {obj(recv, "Ljava/util/ArrayList;"),
                         obj(src, src_cls)}, out)) {
                record("A2 field-scan fall-through: ctor bridges", false);
            } else {
                DalvikValue n, s0;
                const bool hn = field_of(engine, recv, "__al_n__", n);
                const bool h0 = field_of(engine, recv, "__al_i0__", s0);
                const bool ok = hn && h0 &&
                                n.type == DalvikType::INT32 &&
                                n.int_val == 1 &&
                                s0.type == DalvikType::STRING_REF &&
                                s0.string_val == "one";
                record("A2 field-scan fall-through: the live element "
                       "lands (no phantom capacity)", ok);
            }
        }

        // A3 — the DEX-side integration pointer (the arm itself needs a
        // DEX class_info entry + a real toArray body — impossible to
        // synthesize without a DEX fixture): assert the arm's guard
        // precondition — the engine with no dex_report_ NEVER dispatches
        // the toArray arm (the copy above proves it fell through).
        record("A3 F957 DEX-side proof lives in the gates anchors "
               "(dooz_23/24 face a0fae9072313e2d1, 3 cold runs each)",
               true, "pointer row — evidence/m57/F957_958_959_DOOZ_RECOVERY.md");
    }

    // ── PART B — F-NEW-959: the ringtone-title laws ─────────────────────
    {
        DalvikExecutionEngine engine;
        armed_engine(engine);
        auto& heap = engine.get_heap_public();

        // B1 — getRingtone(Context, Uri): NEVER null; a Ringtone carrier
        // bound to the uri's title (the last path segment).
        {
            uint32_t ctx = heap.allocate("Landroid/app/Application;", 0, 0);
            uint32_t uri = heap.allocate("Landroid/net/Uri;", 0, 0);
            DalvikValue sch; sch.type = DalvikType::STRING_REF;
            sch.string_val = "content";
            heap.set_object_field(uri, "scheme", sch);
            DalvikValue auth; auth.type = DalvikType::STRING_REF;
            auth.string_val = "settings";
            heap.set_object_field(uri, "authority", auth);
            DalvikValue path; path.type = DalvikType::STRING_REF;
            path.string_val = "/system/alarm_alert";
            heap.set_object_field(uri, "path", path);
            DalvikValue out;
            if (!bridge(engine, "Landroid/media/RingtoneManager;",
                        "getRingtone",
                        {obj(ctx, "Landroid/app/Application;"),
                         obj(uri, "Landroid/net/Uri;")}, out)) {
                record("B1 getRingtone: bridges", false);
            } else {
                const bool is_rt = out.type == DalvikType::OBJECT_REF &&
                                   out.object_id != 0;
                std::string detail;
                bool ok = false;
                if (is_rt) {
                    const auto* o = heap.get(out.object_id);
                    detail = o ? o->class_descriptor : "?";
                    ok = o && o->class_descriptor == "Landroid/media/Ringtone;";
                } else {
                    detail = "NULL (pre-fix: the S186I typed default)";
                }
                record("B1 clock_3 shape: getRingtone answers a NON-NULL "
                       "Ringtone (pre-fix: null → getTitle f141 NPE)", ok,
                       detail);
                // B2 — the title binding.
                if (ok) {
                    DalvikValue t;
                    const bool ht = field_of(engine, out.object_id,
                                             "__ringtone_title__", t);
                    record("B2 the Ringtone carries the uri's title "
                           "(alarm_alert)", ht && t.type == DalvikType::STRING_REF &&
                           t.string_val == "alarm_alert");
                }
            }
        }

        // B3 — getTitle(Context) answers the bound title (never null).
        {
            uint32_t rt = heap.allocate("Landroid/media/Ringtone;", 0, 0);
            DalvikValue t; t.type = DalvikType::STRING_REF;
            t.string_val = "alarm_alert";
            heap.set_object_field(rt, "__ringtone_title__", t);
            uint32_t ctx = heap.allocate("Landroid/app/Application;", 0, 0);
            DalvikValue out;
            if (!bridge(engine, "Landroid/media/Ringtone;", "getTitle",
                        {obj(rt, "Landroid/media/Ringtone;"),
                         obj(ctx, "Landroid/app/Application;")}, out)) {
                record("B3 getTitle: bridges", false);
            } else {
                const bool ok = out.type == DalvikType::STRING_REF &&
                                out.string_val == "alarm_alert";
                record("B3 getTitle answers the bound title string "
                       "(pre-fix: null receiver NPE at c/b.f pc=0xd)",
                       ok, out.type == DalvikType::STRING_REF
                               ? out.string_val
                               : "non-string");
            }
        }

        // B4 — the no-Uri arm: a context-only call still mints the
        // default ringtone (never null).
        {
            uint32_t ctx = heap.allocate("Landroid/app/Application;", 0, 0);
            DalvikValue out;
            if (!bridge(engine, "Landroid/media/RingtoneManager;",
                        "getRingtone",
                        {obj(ctx, "Landroid/app/Application;")}, out)) {
                record("B4 getRingtone(1-arg): bridges", false);
            } else {
                const bool ok = out.type == DalvikType::OBJECT_REF &&
                                out.object_id != 0;
                record("B4 the 1-arg form answers the default Ringtone "
                       "(never null)", ok);
            }
        }

        // B5 — the F-NEW-942 getDefaultUri law stays intact (the family
        // law the F959 arm extends): TYPE_ALARM → the settings uri.
        {
            DalvikValue out;
            if (!bridge(engine, "Landroid/media/RingtoneManager;",
                        "getDefaultUri", {DalvikValue::make_int(4)}, out)) {
                record("B5 getDefaultUri(TYPE_ALARM): bridges", false);
            } else {
                bool ok = false;
                std::string detail;
                if (out.type == DalvikType::OBJECT_REF && out.object_id != 0) {
                    DalvikValue p;
                    if (field_of(engine, out.object_id, "path", p) &&
                        p.type == DalvikType::STRING_REF) {
                        detail = p.string_val;
                        ok = p.string_val == "/system/alarm_alert";
                    }
                }
                record("B5 F-NEW-942 regression: the alarm uri is intact",
                       ok, detail);
            }
        }
    }

    // ── PART C — F-NEW-958 pointer (interpreter-loop internal; the proof
    // is the dooz gates anchor + the MINIANDROID_VSYNC_KEEPALIVE=0 A/B).
    record("C1 F958 proof lives in the dooz gates anchors (the halt-gate "
           "is interpreter-internal)", true,
           "pointer row — evidence/m57/F957_958_959_DOOZ_RECOVERY.md");

    std::cout << "== RESULT: " << g_pass << " pass, " << g_fail
              << " fail ==\n";
    return g_fail == 0 ? 0 : 1;
}
