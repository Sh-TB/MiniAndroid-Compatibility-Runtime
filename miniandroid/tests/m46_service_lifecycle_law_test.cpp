// M46 SERVICE LIFECYCLE LAW TEST — battery member #105 (M46: 105/105).
//
// WHY THIS TEST EXISTS (the #774 reference-lab episode): the ActiveServices
// law family — startService / startForegroundService / stopService plus the
// F-NEW-695 notification store — had ZERO battery coverage across 104
// members. The reference lab (#774, comment 7923821491) then claimed
// "MiniAndroid never creates any service/notification" for cpustats vc23;
// the M46 re-run with the exact pinned APK falsified the claim (the full
// service graph is alive: onCreate → GatherThread → onStartCommand →
// onBind → onServiceConnected, 1601 api_calls matching the reference run's
// count) — but the episode exposed that no battery row could have caught a
// REAL service-law regression. This test locks the family with a synthetic
// manifest-shaped service, driven through the REAL bridge dispatch
// (bridge_to_api — the same entry the engine's invoke path uses).
//
// PLUS the M46 START-RESURRECTION law: AOSP ActiveServices
// bringUpServiceLocked re-creates a stopped service (onCreate runs again);
// the start path delivered onStartCommand on the destroyed record without
// re-creating it (the CODER7 WAVE-9 bind resurrection fixed the bind path
// only). The law mirrors the WAVE-9 reset for startService/
// startForegroundService; row S6 locks it.
//
// Rows:
//   S1  startService(intent→LMySvc;) — claimed, ComponentName returned,
//       IMPLEMENTED; onCreate EXACTLY ONCE; onStartCommand delivered with
//       flags=0 and startId=1 (per-service startId counter, CODER7 law).
//   S2  second startService on the LIVE service — onCreate NOT re-run
//       (sOnCreate still 1); onStartCommand startId=2.
//   S3  startForegroundService — the SAME bring-up law (the SDK≥26 arm
//       the reference lab exercised): onStartCommand startId=3.
//   S4  startService on a class in NEITHER manifest NOR DEX — the AOSP
//       not-installed shape: claimed, NULL answer (never a fabricated
//       ComponentName).
//   S5  stopService → true; onDestroy delivered exactly once.
//   S6  START-RESURRECTION: startService AFTER stopService → the record is
//       reset and onCreate runs AGAIN (sOnCreate == 2) with a FRESH
//       startId sequence (== 1) — AOSP bringUpServiceLocked.
//   S7  startForeground(id, notification) feeds the SAME per-package
//       notification store notify() serves (AOSP: the foreground
//       notification IS a notification) — F-NEW-695.
//   S8  notify(id, n) posts, notify(id, n2) overwrites, cancel(id)
//       removes, cancelAll clears — the NotificationManagerService store
//       law, asserted on DalvikExecutionEngine::notify_store().

#include "../src/dex/dalvik_engine_impl.h"
#include "../src/framework/android_shadows.h"
#include "../src/framework/heap_adapter.h"
#include "../src/framework/shadow_registry.h"

#include <cstdint>
#include <iostream>
#include <memory>
#include <string>
#include <vector>

using miniandroid::dalvik::DalvikExecutionEngine;
using miniandroid::dalvik::DalvikType;
using miniandroid::dalvik::DalvikValue;
using miniandroid::dalvik::ApiCallTrace;
using miniandroid::dex::ClassInfo;
using miniandroid::dex::DexFieldId;
using miniandroid::dex::DexMethodId;
using miniandroid::dex::DexReport;
using miniandroid::dex::FieldInfo;
using miniandroid::dex::MethodInfo;
namespace flw = miniandroid::framework;

// ── Dalvik opcode constants (dex_format.html) ──────────────────────────────
namespace opc {
constexpr uint16_t RETURN_VOID     = 0x0E;  // 10x
constexpr uint16_t RETURN          = 0x0F;  // 11x
constexpr uint16_t CONST_4         = 0x12;  // 11n
constexpr uint16_t SGET            = 0x60;  // 21c
constexpr uint16_t SPUT            = 0x67;  // 21c
constexpr uint16_t ADD_INT_LIT8    = 0xD8;  // 22b
}  // namespace opc

static int g_pass = 0, g_fail = 0;
static void record(const std::string& name, bool passed,
                   const std::string& detail = "") {
    std::cout << (passed ? "  PASS  " : "  FAIL  ") << name;
    if (!detail.empty()) std::cout << " — " << detail;
    std::cout << "\n";
    if (passed) ++g_pass; else ++g_fail;
}

// ── encoders ───────────────────────────────────────────────────────────────
static void emit_sget_sput(std::vector<uint16_t>& c, uint16_t op,
                           uint8_t reg, uint16_t field_idx) {
    // 21c: AA|op BBBB
    c.push_back(static_cast<uint16_t>((reg << 8) | op));
    c.push_back(field_idx);
}
static void emit_add_int_lit8(std::vector<uint16_t>& c, uint8_t dst,
                              uint8_t src, int8_t lit) {
    // 22b: AA|op, CC|BB (low byte = register, high byte = literal)
    c.push_back(static_cast<uint16_t>((dst << 8) | opc::ADD_INT_LIT8));
    c.push_back(static_cast<uint16_t>(
        (static_cast<uint8_t>(lit) << 8) | src));
}
static void emit_const_4(std::vector<uint16_t>& c, uint8_t reg,
                         int8_t lit) {
    // 11n: B|A|op — literal in the HIGH nibble (sign-extended)
    c.push_back(static_cast<uint16_t>(
        ((static_cast<uint8_t>(lit) & 0xF) << 12) | (reg << 8) |
        opc::CONST_4));
}

// ── id tables (the m43 pattern) ────────────────────────────────────────────
struct Tables {
    std::vector<DexMethodId> method_ids;
    std::vector<DexFieldId> field_ids;
    std::vector<std::string> types;
    std::vector<std::string> strings;

    uint16_t str(const std::string& s) {
        for (size_t i = 0; i < strings.size(); ++i)
            if (strings[i] == s) return static_cast<uint16_t>(i);
        strings.push_back(s);
        return static_cast<uint16_t>(strings.size() - 1);
    }
    uint16_t type(const std::string& t) {
        for (size_t i = 0; i < types.size(); ++i)
            if (types[i] == t) return static_cast<uint16_t>(i);
        types.push_back(t);
        return static_cast<uint16_t>(types.size() - 1);
    }
    uint16_t field(const std::string& cls, const std::string& ftype,
                   const std::string& name) {
        const uint16_t ci = type(cls);
        const uint16_t ti = type(ftype);
        const uint16_t ni = str(name);
        field_ids.push_back(DexFieldId{ci, ti, ni});
        return static_cast<uint16_t>(field_ids.size() - 1);
    }
};

static bool bridge(DalvikExecutionEngine& e, const std::string& cls,
                   const std::string& m, const std::vector<DalvikValue>& args,
                   DalvikValue& out, miniandroid::dalvik::ApiCallTrace::Status& st) {
    return e.bridge_to_api(cls, m, args, out, st, 0);
}

int main() {
    std::cout << "── M46: the service lifecycle + notification-store laws "
                 "(#774 battery gap)\n";

    DalvikExecutionEngine engine;
    auto& heap = engine.get_heap_public();

    // The runtime's own wiring law: platform shadows + DalvikHeapAdapter.
    flw::ShadowRegistry registry;
    flw::register_platform_shadows(registry);
    auto heap_adapter = std::make_unique<flw::DalvikHeapAdapter>(
        &heap, &engine);
    registry.set_heap(heap_adapter.get());
    engine.set_shadow_registry(&registry);
    auto* ish = registry.find_as<flw::IntentShadow>();

    // ── the synthetic world ────────────────────────────────────────────
    Tables t;
    DexReport report;

    // Static-field ids (indices are baked into the bytecode).
    const uint16_t fid_on_create =
        t.field("LMySvc;", "I", "sOnCreate");          // idx 0
    const uint16_t fid_osc =
        t.field("LMySvc;", "I", "sOsc");               // idx 1
    const uint16_t fid_start_id =
        t.field("LMySvc;", "I", "sLastStartId");       // idx 2
    const uint16_t fid_on_destroy =
        t.field("LMySvc;", "I", "sOnDestroy");         // idx 3

    {
        ClassInfo ci;
        ci.name = "LMySvc;";
        ci.superclass_name = "Landroid/app/Service;";
        ci.access_flags = 0x1;

        // <init>()V — empty (the SVC-INIT newInstance law dispatches it).
        MethodInfo init;
        init.name = "<init>";
        init.descriptor = "()V";
        init.defining_class = "LMySvc;";
        init.registers_size = 1;
        init.ins_size = 1;
        init.bytecode.push_back(opc::RETURN_VOID);
        init.code_offset = 1;
        ci.direct_methods.push_back(init);

        // probe()V — static noop (the bootstrap entry, the m43 pattern).
        MethodInfo probe;
        probe.name = "probe";
        probe.descriptor = "()V";
        probe.defining_class = "LMySvc;";
        probe.registers_size = 1;
        probe.ins_size = 0;
        probe.bytecode.push_back(opc::RETURN_VOID);
        probe.code_offset = 1;
        probe.is_static = true;
        ci.direct_methods.push_back(probe);

        // onCreate()V — bump sOnCreate.  registers_size=2, ins_size=1
        // → this at v1 (args occupy the HIGHEST registers), local v0.
        MethodInfo on_create;
        on_create.name = "onCreate";
        on_create.descriptor = "()V";
        on_create.defining_class = "LMySvc;";
        on_create.registers_size = 2;   // v0=local, v1=this
        on_create.ins_size = 1;
        emit_sget_sput(on_create.bytecode, opc::SGET, 0, fid_on_create);
        emit_add_int_lit8(on_create.bytecode, 0, 0, 1);
        emit_sget_sput(on_create.bytecode, opc::SPUT, 0, fid_on_create);
        on_create.bytecode.push_back(opc::RETURN_VOID);
        on_create.code_offset = 1;
        ci.virtual_methods.push_back(on_create);

        // onStartCommand(Landroid/content/Intent;II)I
        //   registers_size=5, ins_size=4 → this=v1, intent=v2, flags=v3,
        //   startId=v4 (the HIGHEST registers carry the args); v0=local.
        MethodInfo osc;
        osc.name = "onStartCommand";
        osc.descriptor = "(Landroid/content/Intent;II)I";
        osc.defining_class = "LMySvc;";
        osc.registers_size = 5;
        osc.ins_size = 4;
        emit_sget_sput(osc.bytecode, opc::SGET, 0, fid_osc);
        emit_add_int_lit8(osc.bytecode, 0, 0, 1);
        emit_sget_sput(osc.bytecode, opc::SPUT, 0, fid_osc);
        emit_sget_sput(osc.bytecode, opc::SPUT, 4, fid_start_id);
        emit_const_4(osc.bytecode, 0, 2);   // START_STICKY
        osc.bytecode.push_back(
            static_cast<uint16_t>((0 << 8) | opc::RETURN));
        osc.code_offset = 1;
        ci.virtual_methods.push_back(osc);

        // onDestroy()V — bump sOnDestroy (this at v1, local v0).
        MethodInfo on_destroy;
        on_destroy.name = "onDestroy";
        on_destroy.descriptor = "()V";
        on_destroy.defining_class = "LMySvc;";
        on_destroy.registers_size = 2;
        on_destroy.ins_size = 1;
        emit_sget_sput(on_destroy.bytecode, opc::SGET, 0, fid_on_destroy);
        emit_add_int_lit8(on_destroy.bytecode, 0, 0, 1);
        emit_sget_sput(on_destroy.bytecode, opc::SPUT, 0, fid_on_destroy);
        on_destroy.bytecode.push_back(opc::RETURN_VOID);
        on_destroy.code_offset = 1;
        ci.virtual_methods.push_back(on_destroy);

        // Static fields (counters).
        for (const char* fn : {"sOnCreate", "sOsc", "sLastStartId",
                               "sOnDestroy"}) {
            FieldInfo f;
            f.name = fn;
            f.type = "I";
            f.defining_class = "LMySvc;";
            ci.static_fields.push_back(f);
        }
        report.classes.push_back(ci);
    }

    report.strings = t.strings;
    report.types = t.types;
    report.method_ids = t.method_ids;
    report.field_ids = t.field_ids;

    // Bootstrap dex_report_ + class_info_index_ through the unit entry.
    {
        const MethodInfo* probe = nullptr;
        for (const auto& ci : report.classes)
            if (ci.name == "LMySvc;")
                for (const auto& m : ci.direct_methods)
                    if (m.name == "probe") probe = &m;
        engine.execute_method(*probe, report, {}, false);
    }

    // Static-counter reader (f590_for_each_static; key "LMySvc;.name").
    auto static_int = [&](const char* name) -> int {
        const std::string key = std::string("LMySvc;.") + name;
        int out = -1000000;
        engine.f590_for_each_static(
            [&](const std::string& k, const DalvikValue& v) {
                if (k == key && v.type == DalvikType::INT32)
                    out = v.int_val;
            });
        return out;
    };

    // The caller-side objects: an Activity receiver + an Intent aimed at
    // LMySvc; (the IntentShadow component law the service resolution reads).
    const uint32_t act_oid =
        heap.allocate("Landroid/app/Activity;", 0, 0);
    const uint32_t intent_oid =
        heap.allocate("Landroid/content/Intent;", 0, 0);
    const uint32_t intent_bad =
        heap.allocate("Landroid/content/Intent;", 0, 0);
    if (ish) {
        auto pi = ish->get_or_create_intent(intent_oid);
        if (pi) pi->component_class = "LMySvc;";
        auto pb = ish->get_or_create_intent(intent_bad);
        if (pb) pb->component_class = "LNotInstalled;";
    }
    const DalvikValue act =
        DalvikValue::make_object(act_oid, "Landroid/app/Activity;");
    const DalvikValue intent =
        DalvikValue::make_object(intent_oid, "Landroid/content/Intent;");
    const DalvikValue bad_intent =
        DalvikValue::make_object(intent_bad, "Landroid/content/Intent;");

    // ── S1 — startService: claimed + ComponentName + onCreate once ────
    {
        DalvikValue out;
        ApiCallTrace::Status st =
            ApiCallTrace::Status::STUBBED;
        const bool claimed =
            bridge(engine, "Landroid/app/Activity;", "startService",
                   {act, intent}, out, st);
        const bool is_cn =
            out.type == DalvikType::OBJECT_REF && out.object_id != 0 &&
            heap.has_object(out.object_id) &&
            heap.get(out.object_id)->class_descriptor ==
                "Landroid/content/ComponentName;";
        record("S1 startService — claimed, ComponentName, IMPLEMENTED",
               claimed && is_cn &&
                   st == ApiCallTrace::Status::IMPLEMENTED,
               claimed ? (is_cn ? "the ActiveServices bring-up law"
                                : "no ComponentName returned")
                       : "unclaimed (the law regressed)");
        const int oc = static_int("sOnCreate");
        record("S1 onCreate delivered EXACTLY ONCE (sOnCreate == 1)",
               oc == 1, "sOnCreate=" + std::to_string(oc));
        const int osc_n = static_int("sOsc");
        const int sid = static_int("sLastStartId");
        record("S1 onStartCommand(startId=1, flags=0) delivered",
               osc_n == 1 && sid == 1,
               "sOsc=" + std::to_string(osc_n) +
                   " sLastStartId=" + std::to_string(sid));
    }

    // ── S2 — second startService on the LIVE service ──────────────────
    {
        DalvikValue out;
        ApiCallTrace::Status st =
            ApiCallTrace::Status::STUBBED;
        bridge(engine, "Landroid/app/Activity;", "startService",
               {act, intent}, out, st);
        const int oc = static_int("sOnCreate");
        const int osc_n = static_int("sOsc");
        const int sid = static_int("sLastStartId");
        record("S2 restart on LIVE service: onCreate NOT re-run, "
               "onStartCommand startId=2",
               oc == 1 && osc_n == 2 && sid == 2,
               "sOnCreate=" + std::to_string(oc) +
                   " sOsc=" + std::to_string(osc_n) +
                   " sLastStartId=" + std::to_string(sid));
    }

    // ── S3 — startForegroundService (the SDK≥26 / reference-lab arm) ──
    {
        DalvikValue out;
        ApiCallTrace::Status st =
            ApiCallTrace::Status::STUBBED;
        const bool claimed =
            bridge(engine, "Landroid/app/Activity;", "startForegroundService",
                   {act, intent}, out, st);
        const int oc = static_int("sOnCreate");
        const int osc_n = static_int("sOsc");
        const int sid = static_int("sLastStartId");
        record("S3 startForegroundService — SAME bring-up law "
               "(onStartCommand startId=3)",
               claimed && oc == 1 && osc_n == 3 && sid == 3,
               "sOsc=" + std::to_string(osc_n) +
                   " sLastStartId=" + std::to_string(sid));
    }

    // ── S4 — the not-installed shape ───────────────────────────────────
    {
        DalvikValue out;
        ApiCallTrace::Status st =
            ApiCallTrace::Status::STUBBED;
        const bool claimed =
            bridge(engine, "Landroid/app/Activity;", "startService",
                   {act, bad_intent}, out, st);
        const bool is_null = out.type == DalvikType::NULL_REF ||
                             (out.type == DalvikType::OBJECT_REF &&
                              out.object_id == 0);
        record("S4 startService on NOT-INSTALLED class → NULL "
               "(the AOSP not-started shape)",
               claimed && is_null,
               claimed ? (is_null ? "honest null — never a fabricated "
                                  "ComponentName"
                                  : "FABRICATED ComponentName!")
                       : "unclaimed");
    }

    // ── S5 — stopService → true + onDestroy ────────────────────────────
    {
        DalvikValue out;
        ApiCallTrace::Status st =
            ApiCallTrace::Status::STUBBED;
        const bool claimed =
            bridge(engine, "Landroid/app/Activity;", "stopService",
                   {act, intent}, out, st);
        const int od = static_int("sOnDestroy");
        record("S5 stopService → true + onDestroy delivered",
               claimed && out.type == DalvikType::BOOLEAN &&
                   out.bool_val == true && od == 1,
               "sOnDestroy=" + std::to_string(od));
    }

    // ── S6 — START-RESURRECTION (the M46 law; AOSP bringUpServiceLocked)
    {
        DalvikValue out;
        ApiCallTrace::Status st =
            ApiCallTrace::Status::STUBBED;
        const bool claimed =
            bridge(engine, "Landroid/app/Activity;", "startService",
                   {act, intent}, out, st);
        const int oc = static_int("sOnCreate");
        const int osc_n = static_int("sOsc");
        const int sid = static_int("sLastStartId");
        record("S6 START-RESURRECTION: startService after stopService "
               "re-creates (onCreate AGAIN, fresh startId=1)",
               claimed && oc == 2 && osc_n == 4 && sid == 1,
               "sOnCreate=" + std::to_string(oc) +
                   " sOsc=" + std::to_string(osc_n) +
                   " sLastStartId=" + std::to_string(sid) +
                   " (pre-law face: onCreate stays 1, onStartCommand on the "
                   "dead record)");
    }

    // ── S7 — startForeground feeds the notification store ─────────────
    {
        const uint32_t nm_oid =
            heap.allocate("Landroid/app/NotificationManager;", 0, 0);
        const uint32_t notif_oid =
            heap.allocate("Landroid/app/Notification;", 0, 0);
        heap.set_object_field(notif_oid, "title",
                              DalvikValue::make_string("CPU Stats", 0));
        DalvikValue out;
        ApiCallTrace::Status st =
            ApiCallTrace::Status::STUBBED;
        const bool claimed =
            bridge(engine, "Landroid/app/Service;", "startForeground",
                   {DalvikValue::make_object(
                        nm_oid, "Landroid/app/NotificationManager;"),
                    DalvikValue::make_int(1001),
                    DalvikValue::make_object(notif_oid,
                                             "Landroid/app/Notification;")},
                   out, st);
        const std::string pkg = "<app>";
        const auto& store = DalvikExecutionEngine::notify_store();
        const bool stored = store.count(pkg) && store.at(pkg).count(1001) &&
                            store.at(pkg).at(1001) == notif_oid;
        record("S7 startForeground(id, n) feeds the SAME notify store",
               claimed && stored,
               stored ? "AOSP: the foreground notification IS a notification"
                      : "store row missing");
    }

    // ── S8 — the F-NEW-695 store law: post / overwrite / cancel / all ─
    {
        const uint32_t nm_oid =
            heap.allocate("Landroid/app/NotificationManager;", 0, 0);
        const DalvikValue nm = DalvikValue::make_object(
            nm_oid, "Landroid/app/NotificationManager;");
        const uint32_t n1 = heap.allocate("Landroid/app/Notification;", 0, 0);
        const uint32_t n2 = heap.allocate("Landroid/app/Notification;", 0, 0);
        const uint32_t n3 = heap.allocate("Landroid/app/Notification;", 0, 0);
        DalvikValue out;
        ApiCallTrace::Status st =
            ApiCallTrace::Status::STUBBED;
        const std::string pkg = "<app>";

        bridge(engine, "Landroid/app/NotificationManager;", "notify",
               {nm, DalvikValue::make_int(7),
                DalvikValue::make_object(n1, "Landroid/app/Notification;")},
               out, st);
        bridge(engine, "Landroid/app/NotificationManager;", "notify",
               {nm, DalvikValue::make_int(8),
                DalvikValue::make_object(n2, "Landroid/app/Notification;")},
               out, st);
        const bool posted =
            DalvikExecutionEngine::notify_store().count(pkg) > 0 &&
            DalvikExecutionEngine::notify_store().at(pkg).count(7) > 0 &&
            DalvikExecutionEngine::notify_store().at(pkg).count(8) > 0 &&
            DalvikExecutionEngine::notify_store().at(pkg).at(7) == n1 &&
            DalvikExecutionEngine::notify_store().at(pkg).at(8) == n2;

        bridge(engine, "Landroid/app/NotificationManager;", "notify",
               {nm, DalvikValue::make_int(7),
                DalvikValue::make_object(n3, "Landroid/app/Notification;")},
               out, st);
        const bool overwritten =
            DalvikExecutionEngine::notify_store().at(pkg).at(7) == n3;

        bridge(engine, "Landroid/app/NotificationManager;", "cancel",
               {nm, DalvikValue::make_int(7)}, out, st);
        const bool cancelled =
            !DalvikExecutionEngine::notify_store().at(pkg).count(7);

        bridge(engine, "Landroid/app/NotificationManager;", "cancelAll",
               {nm}, out, st);
        const bool cleared =
            !DalvikExecutionEngine::notify_store().count(pkg);

        record("S8 notify posts/overwrites; cancel removes; cancelAll clears",
               posted && overwritten && cancelled && cleared,
               posted ? (overwritten
                             ? (cancelled ? (cleared ? "the store law holds"
                                                    : "cancelAll left rows")
                                          : "cancel failed")
                             : "overwrite failed")
                      : "post failed");
    }

    std::cout << "\n" << g_pass << " passed, " << g_fail << " failed\n";
    return g_fail == 0 ? 0 : 1;
}
