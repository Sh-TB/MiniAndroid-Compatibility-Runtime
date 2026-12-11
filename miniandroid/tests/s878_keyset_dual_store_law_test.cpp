// s878_keyset_dual_store_law_test — F-NEW-878 (#573 dooz Navigator-attach gate)
//
// Root cause (measured on the real dooz 23 APK, main a952cd10, run
// base_split_run1): the BaseBundle.keySet()/ContentValues.keySet() laws
// materialized an ArrayList-classed WRAPPER carrying only the EXP-093
// shape (`array` REF field -> backing array with array[i] +
// __array_length__). The S24 list-family iterator claims ArrayList-classed
// receivers and reads __al_n__/__al_i<k>__ — the wrapper carries neither,
// so the minted cursor saw live_n=0:
//
//   [S27-W5-ITER-MINT] it=o36 src=o35 live_n=0
//   [REC-MISS] Ljava/util/Iterator;.hasNext caller=Lkc;.c
//
// The androidx.startup AppInitializer discovery loop (Lkc;->c) iterated
// ZERO initializers (golden lineage: ProcessLifecycleInitializer +
// EmojiCompatInitializer + ProfileInstallerInitializer all discovered),
// the compose process-lifecycle environment never initialized, the
// NavHost composition's remember path died, and ry0.b answered the
// Navigator-attach ISE 13x -> app-boundary death (face d602648e, the
// golden face a0fae9072313e2d1 lost).
//
// The law (S27-W5 dual-store, same doctrine as the #762 choke point):
// every keySet/valueSet materialization stores BOTH conventions — the
// EXP-093 wrapper shape (kept for the F-NEW-510 shadow hop and every
// other consumer) AND the S24 slot store (__al_n__ + __al_i<k>__).
//
// Cases:
//   B1-B3   BaseBundle.keySet over a 3-key Bundle: slots + count + wrapper
//   B4      the full S24 iterator protocol walk (the startup-loop shape)
//   C1-C2   containsKey/isEmpty unchanged laws
//   Z1      empty Bundle: immediate exhaustion, still dual-stored
//   V1-V2   ContentValues.keySet/valueSet dual-store + wrapper
#include "../src/dex/dalvik_engine_impl.h"

#include <algorithm>
#include <cstdint>
#include <iostream>
#include <string>
#include <vector>

using miniandroid::dalvik::DalvikExecutionEngine;
using miniandroid::dalvik::DalvikType;
using miniandroid::dalvik::DalvikValue;
using miniandroid::dalvik::ApiCallTrace;

static int g_pass = 0, g_fail = 0;

static void record(const std::string& name, bool passed,
                   const std::string& detail) {
    std::cout << (passed ? "  PASS  " : "  FAIL  ") << name;
    if (!detail.empty()) std::cout << " — " << detail;
    std::cout << "\n";
    passed ? ++g_pass : ++g_fail;
}

static bool bridge(DalvikExecutionEngine& e, const std::string& cls,
                   const std::string& m, const std::vector<DalvikValue>& args,
                   DalvikValue& out) {
    ApiCallTrace::Status st = ApiCallTrace::Status::STUBBED;
    return e.bridge_to_api(cls, m, args, out, st, 0);
}

static int32_t read_al_n(DalvikExecutionEngine& e, uint32_t o) {
    auto v = e.get_heap_public().get_object_field(o, "__al_n__");
    if (!v || v->type != DalvikType::INT32) return -1;
    return v->int_val;
}

static bool iter_has_next(DalvikExecutionEngine& e, uint32_t it) {
    DalvikValue out;
    if (!bridge(e, "Ljava/util/Iterator;", "hasNext",
                {DalvikValue::make_object(it, "Ljava/util/Iterator;")}, out))
        return false;
    if (out.type == DalvikType::INT32) return out.int_val != 0;
    if (out.type == DalvikType::BOOLEAN) return out.bool_val;
    return false;
}

static std::string iter_next(DalvikExecutionEngine& e, uint32_t it) {
    DalvikValue out;
    if (!bridge(e, "Ljava/util/Iterator;", "next",
                {DalvikValue::make_object(it, "Ljava/util/Iterator;")}, out))
        return "<not-handled>";
    if (out.type == DalvikType::STRING_REF) return out.string_val;
    if (out.type == DalvikType::OBJECT_REF) {
        auto sv = e.get_heap_public().get_object_field(out.object_id,
                                                       "__string_value__");
        if (sv && sv->type == DalvikType::STRING_REF) return sv->string_val;
        return "<obj:" + std::to_string(out.object_id) + ">";
    }
    return "<type:" + std::to_string((int)out.type) + ">";
}

int main() {
    std::cout << "== s878_keyset_dual_store_law_test — F-NEW-878 (#573: the "
                 "keySet wrapper must be iterable by the S24 protocol) ==\n";

    // ── B: BaseBundle.keySet over a 3-key Bundle ──
    {
        DalvikExecutionEngine engine;
        auto& heap = engine.get_heap_public();
        uint32_t bun = heap.allocate("Landroid/os/Bundle;", 0, 0);
        const char* keys[3] = {"androidx.lifecycle.ProcessLifecycleInitializer",
                               "androidx.emoji2.text.EmojiCompatInitializer",
                               "androidx.profileinstaller."
                               "ProfileInstallerInitializer"};
        for (const char* k : keys)
            heap.set_object_field(bun, std::string("bundle:") + k,
                                  DalvikValue::make_string(k, 0));

        DalvikValue out;
        bool handled = bridge(engine, "Landroid/os/BaseBundle;", "keySet",
                              {DalvikValue::make_object(
                                   bun, "Landroid/os/Bundle;")},
                              out);
        record("b0_keyset_handled", handled && out.type == DalvikType::OBJECT_REF,
               handled ? "obj#" + std::to_string(out.object_id) : "not handled");
        if (out.type != DalvikType::OBJECT_REF) {
            std::cout << "\n== " << g_pass << " passed / " << g_fail
                      << " failed ==\n";
            return 1;
        }
        const uint32_t set = out.object_id;

        // B1 — THE discriminator (pre-fix FAIL: no __al_n__ on the wrapper).
        int32_t n = read_al_n(engine, set);
        record("b1_dual_store_count", n == 3,
               "__al_n__=" + std::to_string(n) + " (expected 3)");

        // B2 — the slot elements are the keys (a Set — order unspecified
        // per the AOSP Bundle.keySet contract; assert set equality).
        bool slots_ok = true;
        std::vector<std::string> got;
        for (int i = 0; i < 3; ++i) {
            auto v = heap.get_object_field(set, "__al_i" + std::to_string(i) + "__");
            bool ok = v && v->type == DalvikType::STRING_REF;
            slots_ok = slots_ok && ok;
            if (ok) got.push_back(v->string_val);
        }
        std::sort(got.begin(), got.end());
        std::vector<std::string> want(keys, keys + 3);
        std::sort(want.begin(), want.end());
        record("b2_slot_elements", slots_ok && got == want,
               got.size() == 3 ? got[0] + " | " + got[1] + " | " + got[2]
                               : "slot missing");

        // B3 — the EXP-093 wrapper shape is PRESERVED (F-NEW-510 hop).
        auto arr_ref = heap.get_object_field(set, "array");
        bool wrapper_ok = arr_ref && arr_ref->type == DalvikType::OBJECT_REF;
        std::string w_detail = "array REF " +
                                std::string(wrapper_ok ? "present" : "MISSING");
        if (wrapper_ok) {
            auto len = heap.get_object_field(arr_ref->object_id,
                                             "__array_length__");
            wrapper_ok = len && len->type == DalvikType::INT32 &&
                         len->int_val == 3;
            w_detail += ", backing len=" +
                        (len ? std::to_string(len->int_val) : "<none>");
        }
        record("b3_wrapper_shape_preserved", wrapper_ok, w_detail);

        // B4 — the FULL S24 iterator protocol walk (the androidx.startup
        // discovery-loop shape: Set.iterator -> hasNext/next xN).
        DalvikValue it_out;
        bool it_ok = bridge(engine, "Ljava/util/ArrayList;", "iterator",
                            {DalvikValue::make_object(
                                 set, "Ljava/util/ArrayList;")},
                            it_out) &&
                    it_out.type == DalvikType::OBJECT_REF;
        std::string walk;
        bool walk_ok = false;
        if (it_ok) {
            // The canonical startup-loop shape: hasNext -> next, and the
            // (N+1)-th hasNext AFTER the N nexts answers false.
            const uint32_t it = it_out.object_id;
            std::vector<std::string> walked;
            bool all_ok = true;
            for (int i = 0; i < 3; ++i) {
                all_ok = all_ok && iter_has_next(engine, it);
                walked.push_back(iter_next(engine, it));
            }
            const bool exhausted = !iter_has_next(engine, it);
            std::sort(walked.begin(), walked.end());
            std::vector<std::string> want(keys, keys + 3);
            std::sort(want.begin(), want.end());
            walk_ok = all_ok && exhausted && walked == want;
            walk = "hasNext x3 " + std::string(all_ok ? "T" : "F") +
                   ", post-exhaust " + std::string(exhausted ? "F" : "T") +
                   " elems=" +
                   (walked.size() == 3 ? walked[0] + " | " + walked[1] +
                                             " | " + walked[2]
                                        : std::string("missing"));
        }
        record("b4_iterator_walk", walk_ok,
               it_ok ? walk : "iterator not handled");
    }

    // ── C: the unchanged Bundle laws still hold ──
    {
        DalvikExecutionEngine engine;
        auto& heap = engine.get_heap_public();
        uint32_t bun = heap.allocate("Landroid/os/Bundle;", 0, 0);
        heap.set_object_field(bun, "bundle:alpha",
                              DalvikValue::make_string("1", 0));
        DalvikValue out;
        bridge(engine, "Landroid/os/BaseBundle;", "containsKey",
               {DalvikValue::make_object(bun, "Landroid/os/Bundle;"),
                DalvikValue::make_string("alpha", 0)},
               out);
        bool hit = out.type == DalvikType::BOOLEAN ? out.bool_val
                                                   : out.int_val != 0;
        record("c1_contains_key_hit", hit, "hit answers true");
        bridge(engine, "Landroid/os/BaseBundle;", "containsKey",
               {DalvikValue::make_object(bun, "Landroid/os/Bundle;"),
                DalvikValue::make_string("zzz", 0)},
               out);
        bool miss = out.type == DalvikType::BOOLEAN ? !out.bool_val
                                                    : out.int_val == 0;
        record("c2_contains_key_miss", miss, "absent key answers false");
    }

    // ── Z: the empty Bundle — still dual-stored, immediate exhaustion ──
    {
        DalvikExecutionEngine engine;
        auto& heap = engine.get_heap_public();
        uint32_t bun = heap.allocate("Landroid/os/Bundle;", 0, 0);
        DalvikValue out;
        bridge(engine, "Landroid/os/BaseBundle;", "keySet",
               {DalvikValue::make_object(bun, "Landroid/os/Bundle;")}, out);
        int32_t n = out.type == DalvikType::OBJECT_REF
                        ? read_al_n(engine, out.object_id)
                        : -1;
        record("z1_empty_bundle_zero_stored", n == 0,
               "__al_n__=" + std::to_string(n) + " (expected 0)");
        if (out.type == DalvikType::OBJECT_REF) {
            DalvikValue it;
            bool it_ok = bridge(engine, "Ljava/util/ArrayList;", "iterator",
                                {out}, it) &&
                        it.type == DalvikType::OBJECT_REF;
            record("z2_empty_iter_exhausts",
                   it_ok && !iter_has_next(engine, it.object_id),
                   it_ok ? "hasNext=false on the empty cursor"
                         : "iterator not handled");
        }
    }

    // ── V: ContentValues.keySet/valueSet — same dual-store law ──
    {
        DalvikExecutionEngine engine;
        auto& heap = engine.get_heap_public();
        uint32_t cv = heap.allocate("Landroid/content/ContentValues;", 0, 0);
        bridge(engine, "Landroid/content/ContentValues;", "<init>",
               {DalvikValue::make_object(
                    cv, "Landroid/content/ContentValues;")},
               *(new DalvikValue));
        bridge(engine, "Landroid/content/ContentValues;", "put",
               {DalvikValue::make_object(
                    cv, "Landroid/content/ContentValues;"),
                DalvikValue::make_string("title", 0),
                DalvikValue::make_string("CPU Stats", 0)},
               *(new DalvikValue));
        bridge(engine, "Landroid/content/ContentValues;", "put",
               {DalvikValue::make_object(
                    cv, "Landroid/content/ContentValues;"),
                DalvikValue::make_string("pkg", 0),
                DalvikValue::make_string("jp.takke.cpustats", 0)},
               *(new DalvikValue));

        DalvikValue out;
        bool handled = bridge(engine, "Landroid/content/ContentValues;",
                              "keySet",
                              {DalvikValue::make_object(
                                   cv, "Landroid/content/ContentValues;")},
                              out);
        int32_t n = handled && out.type == DalvikType::OBJECT_REF
                        ? read_al_n(engine, out.object_id)
                        : -1;
        record("v1_contentvalues_dual_store", n == 2,
               "__al_n__=" + std::to_string(n) + " (expected 2)");
        if (handled && out.type == DalvikType::OBJECT_REF) {
            auto s0 = heap.get_object_field(out.object_id, "__al_i0__");
            auto s1 = heap.get_object_field(out.object_id, "__al_i1__");
            bool elems = s0 && s0->type == DalvikType::STRING_REF &&
                        s1 && s1->type == DalvikType::STRING_REF;
            record("v2_contentvalues_slot_elems", elems,
                   elems ? s0->string_val + " | " + s1->string_val
                         : "slot missing");
            auto arr_ref = heap.get_object_field(out.object_id, "array");
            record("v3_contentvalues_wrapper_kept",
                   arr_ref && arr_ref->type == DalvikType::OBJECT_REF,
                   "the F-NEW-510 hop shape survives");
        }
    }

    std::cout << "\n== " << g_pass << " passed / " << g_fail
              << " failed ==\n";
    return g_fail == 0 ? 0 : 1;
}
