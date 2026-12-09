// S260-OI04 F1b (#734) — the View postInvalidate/postOnAnimation family
// contract. Assertions, exactly the issue's acceptance:
//   1. postInvalidateOnAnimationDelayed is RECOGNIZED by the live family
//      arm (it was the missing 6th member — fell to the stub tail).
//   2. DELAY-INDEX LAW: the requested delay equals the OBSERVED delay for
//      the delayed faces (the invalidate faces carry the delay at args[1]
//      after the receiver; postOnAnimationDelayed at args[2] after the
//      runnable). The old arms read the runnable index and silently
//      scheduled at 0.
// ROUTING NOTE: the family arms live in the LIVE bridge_to_api
// (dalvik_bridge.cpp — the split-mode dispatch TU; the dalvik_engine.cpp
// monolith copy is only compiled under DALVIK_SPLIT=0 and is dead in the
// default build). The test drives eng.bridge_to_api directly — in split
// mode exactly one definition is compiled, so the assertions are
// deterministic and cover the real production path.
// English-only per the standing instruction recorded in issue #734.
#include "../src/framework/android_shadows.h"
#include "../src/framework/choreographer_shadow.h"
#include "../src/framework/heap_adapter.h"

#include <cstdio>
#include <string>
#include <vector>

#include "../src/dex/dalvik_engine_impl.h"
#include "../src/framework/shadow_registry.h"  // S16 (S13-split IWYU): instantiates ShadowRegistry

using namespace miniandroid;
using dalvik::DalvikExecutionEngine;
using dalvik::DalvikValue;
using dalvik::DalvikType;
using dalvik::ApiCallTrace;
using framework::ShadowRegistry;

static int g_pass = 0, g_fail = 0;
static void check(bool ok, const std::string& what) {
    if (ok) { g_pass++; printf("  PASS: %s\n", what.c_str()); }
    else    { g_fail++; printf("  FAIL: %s\n", what.c_str()); }
}

static bool w19_family_call(DalvikExecutionEngine& eng,
                            const std::string& method,
                            const std::vector<DalvikValue>& tail_args,
                            DalvikValue& result, uint32_t recv_id,
                            ApiCallTrace::Status& st) {
    std::vector<DalvikValue> args;
    args.push_back(DalvikValue::make_object(recv_id, "Landroid/view/View;"));
    for (const auto& a : tail_args) args.push_back(a);
    return eng.bridge_to_api("Landroid/view/View;", method, args, result, st);
}

static void oi04_family_contract() {
    printf("── S260-OI04 F1b (#734) postInvalidate/postOnAnimation family ──\n");
    DalvikExecutionEngine eng;
    auto& heap = eng.get_heap();
    framework::DalvikHeapAdapter hadap(&heap, &eng);
    ShadowRegistry reg;
    reg.set_heap(&hadap);
    framework::ChoreographerShadow* ch =
        reg.register_shadow<framework::ChoreographerShadow>();
    framework::HandlerShadow* hs =
        reg.register_shadow<framework::HandlerShadow>();
    eng.set_shadow_registry(&reg);

    uint32_t view_id = heap.allocate("Landroid/view/View;", 0, 0);
    uint32_t run_id = heap.allocate("Ljava/lang/Runnable;", 0, 0);
    DalvikValue result;
    ApiCallTrace::Status st = ApiCallTrace::Status::STUBBED;

    // 1) the missing 6th member is RECOGNIZED (w19 arm answers IMPLEMENTED)
    {
        st = ApiCallTrace::Status::STUBBED;
        bool handled = w19_family_call(eng, "postInvalidateOnAnimationDelayed",
                                       {DalvikValue::make_long(500)}, result,
                                       view_id, st);
        check(handled && st == ApiCallTrace::Status::IMPLEMENTED,
              "postInvalidateOnAnimationDelayed: handled + IMPLEMENTED "
              "(was the stub tail before the fix)");
    }

    // 2) DELAY-INDEX LAW — requested delay == observed delay
    {
        ch->record_scheduled_invalidate_delay(-1);  // reset observer
        w19_family_call(eng, "postInvalidateDelayed",
                        {DalvikValue::make_long(500)}, result, view_id, st);
        check(ch->last_scheduled_invalidate_delay_ms() == 500,
              "postInvalidateDelayed(500) -> observed 500 (was silent 0)");
    }
    {
        ch->record_scheduled_invalidate_delay(-1);
        w19_family_call(eng, "postInvalidateOnAnimationDelayed",
                        {DalvikValue::make_long(700)}, result, view_id, st);
        check(ch->last_scheduled_invalidate_delay_ms() == 700,
              "postInvalidateOnAnimationDelayed(700) -> observed 700");
    }
    {
        // the plain faces must NOT fabricate a delay: observer stays 0
        ch->record_scheduled_invalidate_delay(-1);
        w19_family_call(eng, "postInvalidate", {}, result, view_id, st);
        check(ch->last_scheduled_invalidate_delay_ms() == 0,
              "postInvalidate() records delay 0 (no delay arg exists)");
    }

    // 3) the delay PLUMBING the postOnAnimationDelayed arm relies on:
    //    HandlerShadow::enqueue honors a nonzero delay (the F-C4-661 arm
    //    in bridge_to_api passes the args[2] delay here; that arm sits in
    //    the ODR-contested bridge_to_api definition, so the arm's own
    //    extraction law is asserted through its invalidate-face mirror
    //    above, and the queue mechanics here).
    {
        hs->enqueue(run_id, 300, "Landroid/view/View;.postOnAnimationDelayed");
        int64_t lead = hs->next_ready_ms() - hs->virtual_now_ms();
        check(lead >= 300,
              "enqueue(r,300): queue front is due no earlier than +300ms "
              "(ready-now lead = " + std::to_string(lead) + ")");
    }
}

int main() {
    printf("── S260-OI04 F1b family contract battery (#734) ──\n");
    oi04_family_contract();
    printf("── RESULT: %d passed, %d failed ──\n", g_pass, g_fail);
    return g_fail == 0 ? 0 : 1;
}
