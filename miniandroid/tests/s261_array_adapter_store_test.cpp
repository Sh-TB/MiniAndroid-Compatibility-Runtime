// S261 (#706 MW-002) — ArrayAdapter add → HEAP backing-store sync law.
// ADAPTER-LEVEL proof (distinct from application-level rendering evidence):
// the issue's defect A was "the shadow keeps a second, private store" — the
// post-<init> add face wrote ONLY ArrayAdapterShadow::items_, so rows added
// after setAdapter never reached the heap-backed store the F-NEW-602 getView
// bridge law renders from. The fix syncs every add/insert/addLast into the
// heap backing (`__ad_objects__` ArrayList, array[i]/__array_length__
// convention — identical to the S191 ctor-seeded law) and re-arms the AOSP
// mNotifyOnChange flag. Assertions read the HEAP ADAPTER — the same
// HeapAllocator interface the shadow itself writes through, i.e. the engine
// heap state, not the shadow's private items_ map.
// Application-level evidence (probe_adapter_add APK) stays BLOCKED on the
// artifact; the 2026-12-05 gmdice run (4 distinct faces, issue comment
// 7442829979) covers the app-level side separately.
// English-only per the standing instruction recorded in issue #734.
#include "../src/framework/android_shadows.h"
#include "../src/framework/dialog_shadow.h"
#include "../src/framework/heap_adapter.h"

#include <cstdio>
#include <string>
#include <vector>

#include "../src/dex/dalvik_engine_impl.h"

using namespace miniandroid;
using dalvik::DalvikExecutionEngine;
using framework::CallContext;
using framework::CallResult;
using framework::ShadowRegistry;

static int g_pass = 0, g_fail = 0;
static void check(bool ok, const std::string& what) {
    if (ok) { g_pass++; printf("  PASS: %s\n", what.c_str()); }
    else    { g_fail++; printf("  FAIL: %s\n", what.c_str()); }
}

static void adapter_heap_sync_law() {
    printf("── S261 (#706 MW-002) ArrayAdapter heap-sync law ──\n");
    DalvikExecutionEngine eng;
    auto& heap = eng.get_heap();
    framework::DalvikHeapAdapter hadap(&heap, &eng);
    ShadowRegistry reg;
    reg.set_heap(&hadap);
    framework::ArrayAdapterShadow* aa =
        reg.register_shadow<framework::ArrayAdapterShadow>();

    const uint32_t ad = heap.allocate("Landroid/widget/ArrayAdapter;", 0, 0);

    // three adds AFTER <init> (the issue's exact face: rows added after
    // setAdapter must reach the store the renderer reads)
    for (const char* row : {"ROW-A", "ROW-B", "ROW-C"}) {
        CallContext ctx;
        ctx.class_name = "Landroid/widget/ArrayAdapter;";
        ctx.method = "add";
        ctx.has_receiver = true;
        ctx.receiver_id = ad;
        ctx.receiver_class = "Landroid/widget/ArrayAdapter;";
        CallContext::Arg a;
        a.kind = CallContext::Arg::Kind::STRING;
        a.string_val = row;
        ctx.args.push_back(a);
        CallResult r = aa->dispatch(ctx);
        check(r.handled,
              std::string("add(\"") + row + "\") handled by the shadow");
    }

    // the HEAP store (the renderer's source of truth) holds all three
    uint32_t backing = 0;
    check(hadap.get_object_ref_field(ad, "__ad_objects__", backing) &&
              backing != 0,
          "heap backing __ad_objects__ exists after post-ctor adds");
    if (backing != 0) {
        int32_t n = -1;
        hadap.get_object_int_field(backing, "__array_length__", n);
        check(n == 3, "backing __array_length__ == 3 (was 0 rows rendered)");
        for (int i = 0; i < 3; ++i) {
            std::string cell;
            bool ok = hadap.get_object_string_field(
                backing, "array[" + std::to_string(i) + "]", cell);
            check(ok && cell.rfind("ROW-", 0) == 0,
                  "array[" + std::to_string(i) + "] carries the added row");
        }
        int32_t notify = 0;
        hadap.get_object_int_field(ad, "__ad_notify__", notify);
        check(notify == 1, "mNotifyOnChange re-armed (AOSP add law)");
    }

    // the dialog chain still renders from items_for (no regression)
    check(aa->items_for(ad).size() == 3,
          "items_for (dialog row chain) still carries the rows");
}

int main() {
    printf("── S261 ArrayAdapter heap-sync battery (#706 MW-002) ──\n");
    adapter_heap_sync_law();
    printf("── RESULT: %d passed, %d failed ──\n", g_pass, g_fail);
    return g_fail == 0 ? 0 : 1;
}
