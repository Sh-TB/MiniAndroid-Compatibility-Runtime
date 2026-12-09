// S261 (#706 MW-002 + walk-side closure) — ArrayAdapter add → HEAP backing
// store → row re-materialization law.
// The final architecture (after the walk-side fix): ArrayAdapterShadow DEFERS
// the add face (not_handled) so the S191 F-NEW-602 domain add law serves it —
// heap append (array[i]/__array_length__), the AOSP mNotifyOnChange contract,
// and materialize_adapter_rows_for (the ListView row rebuild). The dialog row
// chain (DialogShadow windows) stays consistent because items_for() reads the
// SAME heap backing store. Assertions here exercise the LIVE bridge path
// (engine.bridge_to_api → the domain law) and the heap state the renderer
// reads — no private-shadow store is consulted.
// ADAPTER-LEVEL proof; application-level evidence (probe_adapter_add APK,
// gmdice runtime receipts) is recorded on the issue separately.
// English-only per the standing instruction recorded in issue #734.
#include "../src/framework/android_shadows.h"
#include "../src/framework/dialog_shadow.h"
#include "../src/framework/heap_adapter.h"

#include <cstdio>
#include <string>
#include <vector>

#include "../src/dex/dalvik_engine_impl.h"
#include "../src/framework/shadow_registry.h"  // S16 (S13-split IWYU): instantiates ShadowRegistry

using namespace miniandroid;
using dalvik::DalvikExecutionEngine;
using dalvik::DalvikValue;
using dalvik::ApiCallTrace;
using framework::CallContext;
using framework::CallResult;
using framework::ShadowRegistry;

static int g_pass = 0, g_fail = 0;
static void check(bool ok, const std::string& what) {
    if (ok) { g_pass++; printf("  PASS: %s\n", what.c_str()); }
    else    { g_fail++; printf("  FAIL: %s\n", what.c_str()); }
}

static void adapter_heap_sync_law() {
    printf("── S261 (#706) ArrayAdapter add→heap→rows law ──\n");
    DalvikExecutionEngine eng;
    auto& heap = eng.get_heap();
    framework::DalvikHeapAdapter hadap(&heap, &eng);
    ShadowRegistry reg;
    reg.set_heap(&hadap);
    framework::ArrayAdapterShadow* aa =
        reg.register_shadow<framework::ArrayAdapterShadow>();
    eng.set_shadow_registry(&reg);

    const uint32_t ad = heap.allocate("Landroid/widget/ArrayAdapter;", 0, 0);
    // simulate the <init> law's state (AOSP: mNotifyOnChange defaults true;
    // the field is written by <init>, which this bare-allocated object skipped)
    heap.set_object_field(ad, "__ad_notify__", DalvikValue::make_int(1));

    // 1) the shadow DEFERS the add face (the walk-side fix)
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
        check(!r.handled,
              std::string("shadow defers add(\"") + row +
                  "\") to the domain law");
    }

    // 2) the LIVE domain law serves the add through the engine bridge —
    //    heap append + mNotifyOnChange + row re-materialization
    int served = 0;
    for (int i = 0; i < 3; ++i) {
        std::vector<DalvikValue> args;
        args.push_back(DalvikValue::make_object(
            ad, "Landroid/widget/ArrayAdapter;"));
        args.push_back(DalvikValue::make_string(std::string("ROW-") +
                                                    char('A' + i),
                                                0));
        DalvikValue result;
        ApiCallTrace::Status st = ApiCallTrace::Status::STUBBED;
        if (eng.bridge_to_api("Landroid/widget/ArrayAdapter;", "add", args,
                              result, st))
            served++;
    }
    check(served == 3, "S191 domain law served all three add calls");

    // 3) the HEAP store (the renderer's source of truth) holds all three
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

    // 4) the dialog row chain reads the SAME heap store
    check(aa->items_for(ad).size() == 3,
          "items_for (dialog row chain) renders from the heap store");
}

int main() {
    printf("── S261 ArrayAdapter add→heap→rows battery (#706) ──\n");
    adapter_heap_sync_law();
    printf("── RESULT: %d passed, %d failed ──\n", g_pass, g_fail);
    return g_fail == 0 ? 0 : 1;
}
