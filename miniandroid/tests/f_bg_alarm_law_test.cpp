// F-BG-11/12/13/14 (ANDROID-RUNTIME-04, issue #775) — the alarm delivery +
// registry law test (W34 recovery campaign, CODER-05 independent lane).
//
// The F-BG wave (six laws + explicit-component broadcast + Bundle.EMPTY +
// the system-owned alarm registry) was implemented by an earlier agent on a
// branch whose transport was denied (contents:write); the wave summary is
// issue #775. This test pins the LAWS at the same level the repo battery
// pins every other law — pure C++ (no APK, no DEX), the established
// precedent (exp088_phasef_handler_queue_semantics.cpp):
// "The C++ side is the source of truth here."
//
// Trigger-clock semantics under test (AOSP AlarmManager.java):
//   ELAPSED_REALTIME(+WAKEUP) = type 0/1: trigger is elapsed-since-boot ms
//   RTC(+WAKEUP)              = type 2/3: trigger is wall-clock ms
// The runtime maps both onto ONE deterministic virtual timeline:
//   due_virtual = virtual_now + (trigger - family_clock_now), clamped to a
//   100-day horizon.
//
// Part A — the shadow TABLE laws:
//   S1 one-shot scheduled before its deadline
//   S2 delivered after virtual-clock advancement (one-shot removed)
//   S3 multiple alarms, different deadlines (earliest-due order)
//   S4 cancellation removes the armed row
//   S5 repeating self-advance (missed ticks coalesce)
//   S6 scheduling REPLACES (one alarm per sender, across types)
//   S7 identity reconciliation (new heap sender, same filter identity)
// Part B — the ENGINE registry laws (F-BG-14):
//   S8  armed alarms PERSIST to <data-root>/system/alarm_manager.json
//   S9  a fresh process RESTORES them (death survival, identity-deduped)
//   S10 the pump DELIVERS through the gated pipeline; a post-relaunch
//       cancel kills the RESTORED alarm; a corrupt registry quarantines.
#include "../src/framework/android_shadows.h"
#include "../src/framework/shadow_registry.h"
#include "../src/framework/pending_intent_shadow.h"
#include "../src/framework/shadow_activity.h"
#include "../src/framework/shadow_threading.h"
#include "../src/framework/heap_adapter.h"
#include "../src/dex/dalvik_engine_impl.h"
#include "../src/storage/data_root.h"

#include <cstdio>
#include <unistd.h>
#include <fstream>
#include <iostream>
#include <map>
#include <string>
#include <vector>

namespace framework = miniandroid::framework;
namespace dalvik = miniandroid::dalvik;
using miniandroid::framework::CallContext;
using miniandroid::framework::CallResult;
using miniandroid::framework::DalvikHeapAdapter;
using miniandroid::framework::HandlerShadow;
using miniandroid::framework::IntentShadow;
using miniandroid::framework::PendingIntentShadow;
using miniandroid::framework::ShadowRegistry;
using miniandroid::dalvik::DalvikHeap;

static int g_pass = 0, g_fail = 0;
static void check(bool ok, const std::string& what) {
    std::cout << (ok ? "  PASS  " : "  FAIL  ") << what << std::endl;
    ok ? ++g_pass : ++g_fail;
}

static const int64_t kWall0 = 1600000000000LL;  // deterministic device wall

// A controllable virtual clock: the test advances it by hand.
struct TestClock {
    int64_t virtual_ms = 1000;  // deterministic Looper time (= elapsed)
    int64_t wall_ms = kWall0;
};

// Identity provider mirroring alarm_intent_identity: the sender identity is
// a pure function of the INTENT RECORD (filterEquals fields), so two intent
// objects with the same action/component reconcile to ONE sender.
static std::map<uint32_t, std::string> g_intent_identity;
static std::string test_identity(uint32_t oid) {
    auto it = g_intent_identity.find(oid);
    return it != g_intent_identity.end()
               ? it->second
               : ("orphan|" + std::to_string(oid));
}

static CallContext alarm_ctx(const std::string& method, int32_t type,
                             int64_t trigger, int64_t interval,
                             uint32_t pi_oid) {
    CallContext ctx;
    ctx.class_name = "Landroid/app/AlarmManager;";
    ctx.method = method;
    ctx.receiver_id = 0;
    CallContext::Arg a0;
    a0.kind = CallContext::Arg::Kind::INT;
    a0.int_val = type;
    a0.long_val = type;
    ctx.args.push_back(a0);
    CallContext::Arg a1;
    a1.kind = CallContext::Arg::Kind::LONG;
    a1.long_val = trigger;
    ctx.args.push_back(a1);
    if (method == "setRepeating") {
        CallContext::Arg a2;
        a2.kind = CallContext::Arg::Kind::LONG;
        a2.long_val = interval;
        ctx.args.push_back(a2);
    }
    CallContext::Arg ap;
    ap.kind = CallContext::Arg::Kind::OBJECT;
    ap.object_id = pi_oid;
    ctx.args.push_back(ap);
    return ctx;
}

// ── Part A: the shadow table laws ─────────────────────────────────────────
static void part_a() {
    std::cout << "[A] PendingIntentShadow alarm table laws" << std::endl;
    DalvikHeap heap;
    dalvik::DalvikExecutionEngine engine;
    framework::DalvikHeapAdapter heap_adapter{&heap, &engine};
    ShadowRegistry reg;
    reg.set_heap(&heap_adapter);
    auto* pis = reg.register_shadow<PendingIntentShadow>();
    reg.register_shadow<IntentShadow>();
    reg.register_shadow<HandlerShadow>();

    TestClock clk;
    pis->set_clock_providers(
        [&clk]() { return clk.wall_ms; },
        [&clk]() { return clk.virtual_ms; },
        [&clk]() { return clk.virtual_ms; });
    pis->set_intent_identity_provider(
        [](uint32_t oid) { return test_identity(oid); });

    size_t flushes = 0;
    pis->set_on_alarm_change([&flushes]() { ++flushes; });

    // S1: one-shot scheduled before its deadline — setExact(ELAPSED, now+5s).
    const uint32_t ioid1 = heap.allocate("Landroid/content/Intent;", 0, 0);
    g_intent_identity[ioid1] = "com.probe.ACTION_TICK|Lcom/probe/Recv;";
    CallResult rec1 = pis->record_from("BROADCAST", 1001, ioid1, 0);
    check(rec1.handled && rec1.object_id != 0,
          "S1 prep: record minted (AMS factory non-null law)");
    const uint32_t pi1 = rec1.object_id;
    auto r1 = pis->dispatch(alarm_ctx("setExact", 0, clk.virtual_ms + 5000, 0, pi1));
    check(r1.handled, "S1: setExact handled (no more BOUNDARY)");
    check(pis->live_alarms() == 1, "S1: exactly one armed alarm");
    check(flushes >= 1, "S1: every mutation flushed the registry hook");
    const auto& a1 = pis->alarms()[0];
    check(a1.due_virtual_ms == clk.virtual_ms + 5000,
          "S1: ELAPSED trigger → due = virtual_now + (trigger - elapsed_now)");
    check(!a1.identity.empty(), "S1: identity captured (F-BG-14 half)");

    // S2: delivered after the clock advances past the deadline; the one-shot
    // row is removed after firing.
    clk.virtual_ms += 5000;
    std::vector<PendingIntentShadow::FiredAlarm> fired;
    pis->pop_due_alarms(clk.virtual_ms, &fired);
    check(fired.size() == 1 && fired[0].request_code == 1001 &&
              fired[0].kind == "BROADCAST",
          "S2: due alarm fired with the right sender identity");
    check(pis->live_alarms() == 0, "S2: one-shot row removed after firing");
    std::vector<PendingIntentShadow::FiredAlarm> fired2;
    pis->pop_due_alarms(clk.virtual_ms + 100000, &fired2);
    check(fired2.empty(), "S2: no phantom re-delivery (one-shot coalescing)");

    // S3: multiple alarms with different deadlines — earliest due first,
    // scheduling order breaks ties.
    const uint32_t ioidA = heap.allocate("Landroid/content/Intent;", 0, 0);
    const uint32_t ioidB = heap.allocate("Landroid/content/Intent;", 0, 0);
    g_intent_identity[ioidA] = "com.probe.ACTION_A|Lcom/probe/RecvA;";
    g_intent_identity[ioidB] = "com.probe.ACTION_B|Lcom/probe/RecvB;";
    CallResult recA = pis->record_from("BROADCAST", 2001, ioidA, 0);
    CallResult recB = pis->record_from("BROADCAST", 2002, ioidB, 0);
    pis->dispatch(alarm_ctx("setExact", 0, clk.virtual_ms + 5000, 0,
                            recA.object_id));  // due now+5000
    pis->dispatch(alarm_ctx("setExact", 0, clk.virtual_ms + 3000, 0,
                            recB.object_id));  // due now+3000
    check(pis->live_alarms() == 2, "S3: two independent senders coexist");
    clk.virtual_ms += 3000;  // B's deadline
    std::vector<PendingIntentShadow::FiredAlarm> fired3;
    pis->pop_due_alarms(clk.virtual_ms, &fired3);
    check(fired3.size() == 1 && fired3[0].request_code == 2002,
          "S3: only the due alarm fires (earliest-due law)");
    clk.virtual_ms += 2000;  // A's deadline
    std::vector<PendingIntentShadow::FiredAlarm> fired4;
    pis->pop_due_alarms(clk.virtual_ms, &fired4);
    check(fired4.size() == 1 && fired4[0].request_code == 2001,
          "S3: second deadline delivers in order");

    // S4: cancellation removes the armed row (AlarmManager.cancel law).
    const uint32_t ioidC = heap.allocate("Landroid/content/Intent;", 0, 0);
    g_intent_identity[ioidC] = "com.probe.ACTION_C|Lcom/probe/RecvC;";
    CallResult recC = pis->record_from("BROADCAST", 3001, ioidC, 0);
    pis->dispatch(alarm_ctx("setExact", 0, clk.virtual_ms + 9000, 0,
                            recC.object_id));
    check(pis->live_alarms() == 1, "S4 prep: armed");
    CallContext cancel_ctx;
    cancel_ctx.class_name = "Landroid/app/AlarmManager;";
    cancel_ctx.method = "cancel";
    CallContext::Arg ap;
    ap.kind = CallContext::Arg::Kind::OBJECT;
    ap.object_id = recC.object_id;
    cancel_ctx.args.push_back(ap);
    pis->dispatch(cancel_ctx);
    check(pis->live_alarms() == 0, "S4: cancel removed the armed alarm");
    clk.virtual_ms += 10000;
    std::vector<PendingIntentShadow::FiredAlarm> fired5;
    pis->pop_due_alarms(clk.virtual_ms, &fired5);
    check(fired5.empty(), "S4: cancelled alarm never delivers");

    // S5: repeating alarm self-advances by interval (missed ticks coalesce).
    const uint32_t ioidR = heap.allocate("Landroid/content/Intent;", 0, 0);
    g_intent_identity[ioidR] = "com.probe.ACTION_TICK|Lcom/probe/Recv;";
    CallResult recR = pis->record_from("BROADCAST", 4001, ioidR, 0);
    pis->dispatch(alarm_ctx("setRepeating", 0, clk.virtual_ms + 1000, 1000,
                            recR.object_id));
    const auto& aR = pis->alarms()[0];
    check(aR.interval_ms == 1000 && aR.due_virtual_ms == clk.virtual_ms + 1000,
          "S5: repeating armed with interval (due = now + 1000)");
    clk.virtual_ms += 2500;  // two intervals pass before the pump
    std::vector<PendingIntentShadow::FiredAlarm> fired6;
    pis->pop_due_alarms(clk.virtual_ms, &fired6);
    check(fired6.size() == 1,
          "S5: missed ticks coalesce into ONE delivery (AOSP law)");
    check(pis->live_alarms() == 1 &&
              pis->alarms()[0].due_virtual_ms > clk.virtual_ms,
          "S5: repeating row re-armed past now (self-advance)");

    // S6: scheduling REPLACES — same sender re-armed → exactly one row with
    // the NEW shape (across types: ELAPSED repeating → RTC one-shot).
    pis->dispatch(alarm_ctx("setRepeating", 0, clk.virtual_ms + 1000, 1000,
                            recR.object_id));
    pis->dispatch(alarm_ctx("set", 2, kWall0 + 60000, 0, recR.object_id));
    check(pis->live_alarms() == 1, "S6: one alarm per sender (replace law)");
    check(pis->alarms()[0].interval_ms == 0 && pis->alarms()[0].type == 2,
          "S6: replacement carries the NEW shape (RTC one-shot)");

    // S7: identity reconciliation — the SAME sender rebuilt on a NEW heap
    // object replaces the row (the post-relaunch cancel/replace law).
    // The AMS record cache keys on the intent heap id, so a rebuilt Intent
    // mints a NEW record; the ALARM table must still reconcile by identity.
    const uint32_t ioidN = heap.allocate("Landroid/content/Intent;", 0, 0);
    g_intent_identity[ioidN] = "com.probe.ACTION_TICK|Lcom/probe/Recv;";
    CallResult recN = pis->record_from("BROADCAST", 4001, ioidN, 0);
    check(recN.object_id != recR.object_id,
          "S7 prep: a rebuilt Intent mints a NEW record (oid-keyed cache)");
    check(pis->identity_for(recN.object_id) ==
              pis->identity_for(recR.object_id),
          "S7 prep: both records carry the SAME sender identity");
    pis->dispatch(alarm_ctx("setExact", 2, kWall0 + 70000, 0, recN.object_id));
    check(pis->live_alarms() == 1,
          "S7: identity-keyed replace held (no ghost alarm)");
}

// ── Part B: the engine registry laws (F-BG-14) ────────────────────────────
static void part_b() {
    std::cout << "[B] the system-owned alarm registry (process-death laws)"
              << std::endl;
    const std::string root =
        "/tmp/f_bg_alarm_law_test_" + std::to_string(::getpid());
    std::filesystem::remove_all(root);
    std::filesystem::create_directories(root);
    Storage::set_app_data_root(root);

    // Process 1: arm two alarms (past-due one-shot + repeating), flush.
    {
        DalvikHeap heap;
        dalvik::DalvikExecutionEngine engine;
        framework::DalvikHeapAdapter heap_adapter{&heap, &engine};
        ShadowRegistry reg_local;
        reg_local.set_heap(&heap_adapter);
        engine.set_shadow_registry(&reg_local);
        auto* pis = reg_local.register_shadow<PendingIntentShadow>();
        auto* ish = reg_local.register_shadow<IntentShadow>();
        reg_local.register_shadow<HandlerShadow>();
        TestClock clk;
        pis->set_clock_providers(
            [&clk]() { return clk.wall_ms; },
            [&clk]() { return clk.virtual_ms; },
            [&clk]() { return clk.virtual_ms; });
        pis->set_intent_identity_provider(
            [](uint32_t oid) { return test_identity(oid); });
        pis->set_on_alarm_change(
            [&engine]() { engine.persist_alarm_registry(); });
        engine.install_alarm_clock_law();

        const uint32_t ioid1 = heap.allocate("Landroid/content/Intent;", 0, 0);
        if (auto ir = ish->get_or_create_intent(ioid1)) {
            ir->action = "com.probe.ACTION_TICK";
            ir->component_package = "com.probe.bg";
            ir->component_class = "com.probe.bg.AlarmRecv";
        }
        g_intent_identity[ioid1] = "com.probe.ACTION_TICK|Lcom/probe/Recv;";
        CallResult r1 = pis->record_from("BROADCAST", 9001, ioid1, 0);
        // trigger = wall NOW → past-due on restore (the F-BG-14 scenario B)
        pis->dispatch(alarm_ctx("set", 2, kWall0, 0, r1.object_id));
        const uint32_t ioid2 = heap.allocate("Landroid/content/Intent;", 0, 0);
        g_intent_identity[ioid2] = "com.probe.ACTION_TICK|Lcom/probe/Recv;";
        CallResult r2 = pis->record_from("BROADCAST", 1002, ioid2, 0);
        pis->dispatch(alarm_ctx("setRepeating", 0, clk.virtual_ms + 2000, 1000,
                                r2.object_id));
        check(engine.live_alarms() == 2, "B prep: two alarms armed");

        // S8: the registry FILE exists, is device state, and carries the
        // by-value intent (no heap ids) + the owner tag.
        const std::string path = engine.alarm_registry_path();
        check(std::filesystem::exists(path),
              "S8: registry persisted at <data-root>/system/alarm_manager.json");
        bool two_rows = false, saw_recv = false, saw_owner = false;
        if (std::filesystem::exists(path)) {
            std::ifstream in(path);
            nlohmann::json doc;
            in >> doc;
            two_rows = doc.value("version", 0) == 1 &&
                       doc["alarms"].size() == 2;
            for (const auto& row : doc["alarms"]) {
                if (row.value("intent", nlohmann::json::object())
                        .value("componentClass", "") == "com.probe.bg.AlarmRecv")
                    saw_recv = true;
                if (row.value("owner", "") == engine.package_name())
                    saw_owner = true;
            }
        }
        check(two_rows && saw_recv, "S8: two rows, identity + by-value intent");
        check(saw_owner, "S8: owner tag = the RUNNING package");
    }

    // Process 2: a FRESH engine on the SAME data root — the first pump
    // restores and the pump DELIVERS through the gated pipeline.
    {
        DalvikHeap heap;
        dalvik::DalvikExecutionEngine engine;
        framework::DalvikHeapAdapter heap_adapter{&heap, &engine};
        ShadowRegistry reg_local;
        reg_local.set_heap(&heap_adapter);
        engine.set_shadow_registry(&reg_local);
        auto* pis = reg_local.register_shadow<PendingIntentShadow>();
        reg_local.register_shadow<IntentShadow>();
        reg_local.register_shadow<HandlerShadow>();
        TestClock clk;
        pis->set_clock_providers(
            [&clk]() { return clk.wall_ms; },
            [&clk]() { return clk.virtual_ms; },
            [&clk]() { return clk.virtual_ms; });
        pis->set_intent_identity_provider(
            [](uint32_t oid) { return test_identity(oid); });
        engine.install_alarm_clock_law();

        // S9: restore on the first pump — rows rebuild into REAL Intent
        // objects (synthesize_intent), past-due lands at now.
        const size_t restored = engine.restore_alarm_registry();
        check(restored == 2, "S9: both pending alarms restored after death");
        check(engine.live_alarms() == 2, "S9: restored rows are live");
        // Re-restore dedup: the same rows must NOT resurrect (identity).
        check(engine.restore_alarm_registry() == 0,
              "S9: identity dedup — a re-restore resurrects nothing");

        // S10: the pump delivers the past-due alarm through the gated
        // pipeline; a post-relaunch cancel with a REBUILT sender (identity
        // law) kills the restored row; a corrupt registry quarantines.
        const int delivered = engine.pump_due_alarms();
        check(delivered >= 1,
              "S10: past-due alarm delivered after relaunch (pump→pipeline)");
        bool cancelled = false;
        for (const auto& a : pis->alarms()) {
            if (a.request_code == 1002) {
                const uint32_t ioid = pis->live_intent_oid(a.pi_oid);
                CallResult rr =
                    pis->record_from(a.kind, a.request_code, ioid, a.pi_flags);
                CallContext cancel_ctx;
                cancel_ctx.class_name = "Landroid/app/AlarmManager;";
                cancel_ctx.method = "cancel";
                CallContext::Arg ap;
                ap.kind = CallContext::Arg::Kind::OBJECT;
                ap.object_id = rr.object_id;
                cancel_ctx.args.push_back(ap);
                pis->dispatch(cancel_ctx);
                cancelled = true;
                break;
            }
        }
        check(cancelled && engine.live_alarms() == 0,
              "S10: delivery + post-relaunch cancel → every row accounted "
              "(0 live; the delivered one-shot auto-removed)");
        // Corrupt-registry quarantine law.
        const std::string path = engine.alarm_registry_path();
        if (std::filesystem::exists(path))
            std::filesystem::rename(path, path + ".bak");
        {
            std::ofstream bad(path);
            bad << "{not json";
        }
        dalvik::DalvikExecutionEngine engine3;
        ShadowRegistry reg3_local;
        engine3.set_shadow_registry(&reg3_local);
        reg3_local.register_shadow<PendingIntentShadow>();
        reg3_local.register_shadow<IntentShadow>();
        reg3_local.register_shadow<HandlerShadow>();
        auto* pis3 = reg3_local.find_as<PendingIntentShadow>();
        pis3->set_clock_providers([]() { return kWall0; },
                                  []() { return 0; },
                                  []() { return 0; });
        engine3.install_alarm_clock_law();
        check(engine3.restore_alarm_registry() == 0 &&
                  std::filesystem::exists(path + ".corrupt"),
              "S10: corrupt registry quarantined (.corrupt), runtime lives");
    }

    std::filesystem::remove_all(root);
    Storage::set_app_data_root("/tmp");
}

int main() {
    std::cout << "f_bg_alarm_law_test — F-BG-11/14 alarm delivery + registry"
              << std::endl;
    part_a();
    part_b();
    std::cout << "----\n" << g_pass << " pass, " << g_fail << " fail"
              << std::endl;
    return g_fail == 0 ? 0 : 1;
}
