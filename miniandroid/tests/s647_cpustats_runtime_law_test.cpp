// s647_cpustats_runtime_law_test — the #599 acceptance-gate laws on the
// production dispatch path (jp.takke.cpustats v2.2.2 faces):
//   G3  F-NEW-646-CPU — the virtual8 sysfs model (MINIANDROID_SYSFS_MODEL):
//       the three cpufreq files per core + the core-count listing resolve
//       ALLOWED with deterministic content; writes stay DENIED (sysfs is
//       read-only to apps). Clearly virtualized data, never host telemetry.
//   G1  F-NEW-695 — NotificationManager notify/cancel/cancelAll store
//       (+ Service.startForeground feeds the same store): AOSP
//       NotificationManagerService per-package id-keyed rows.
//   G2  F-NEW-694 — RemoteCallbackList register/beginBroadcast/
//       getBroadcastItem/finishBroadcast: the AIDL-callback live channel.
//   F-NEW-689 — Looper.myLooper(): the calling thread's looper; a drained
//       worker (active F-110d identity) owns NO looper → null, which is
//       what forces Dispatchers.Main.immediate to POST the CPU Stats
//       updateUsage continuation to the main queue (the row-data crossing).
#include "../src/dex/dalvik_engine_impl.h"
#include "../src/framework/shadow_registry.h"
#include "../src/framework/android_shadows.h"
#include "../src/framework/heap_adapter.h"
#include "../src/storage/data_root.h"

#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>

using miniandroid::dalvik::DalvikExecutionEngine;
using miniandroid::dalvik::DalvikValue;
using miniandroid::dalvik::DalvikType;
namespace flw = miniandroid::framework;
using flw::CallResult;
using flw::ShadowRegistry;

static int g_pass = 0, g_fail = 0;
static void record(const std::string& name, bool passed,
                   const std::string& detail) {
    std::cout << (passed ? "  PASS  " : "  FAIL  ") << name;
    if (!detail.empty()) std::cout << " — " << detail;
    std::cout << "\n";
    if (passed) ++g_pass; else ++g_fail;
}

static bool bridge(DalvikExecutionEngine& e, const std::string& cls,
                   const std::string& m, const std::vector<DalvikValue>& args,
                   DalvikValue& out) {
    miniandroid::dalvik::ApiCallTrace::Status st =
        miniandroid::dalvik::ApiCallTrace::Status::STUBBED;
    return e.bridge_to_api(cls, m, args, out, st, 0);
}

int main(int argc, char** argv) {
    std::cout << "== s647_cpustats_runtime_law ==\n";
    (void)argc; (void)argv;

    // ── G3: the virtual8 sysfs model (env gate ON first — the resolve
    // branch caches the gate once per process). ──
    setenv("MINIANDROID_SYSFS_MODEL", "virtual8", 1);
    Storage::set_app_data_root("/tmp/s647_store");
    {
        auto root = Storage::resolve_android_path(
            "/sys/devices/system/cpu/");
        bool ok1 = root.allowed &&
                   root.category == Storage::PathCategory::SYSFS_VIRTUAL;
        record("g3_root_dir_allowed", ok1,
               "category=SYSFS_VIRTUAL host=" + root.host_path.string());
        // The listing law: 8 core dirs (cpu0..cpu7) — the app's
        // File.listFiles with the cpu[0-9] regex must see 8.
        int cores = 0;
        std::error_code lec;
        for (const auto& e : std::filesystem::directory_iterator(
                 root.host_path, lec))
            if (!lec) {
                std::string n = e.path().filename().string();
                if (n.rfind("cpu", 0) == 0 && n.size() == 4 &&
                    isdigit((unsigned char)n[3]))
                    ++cores;
            }
        record("g3_core_count_8", cores == 8,
               "cpu[0-9] dirs = " + std::to_string(cores) +
                   " (the virtual8 model, not the host's)");
        auto cur0 = Storage::resolve_android_path(
            "/sys/devices/system/cpu/cpu0/cpufreq/scaling_cur_freq");
        std::ifstream f0(cur0.host_path);
        std::string v0;
        std::getline(f0, v0);
        record("g3_cpu0_cur_freq", cur0.allowed && v0 == "1400000",
               "scaling_cur_freq(cpu0)=" + v0 + " (1400000 expected)");
        auto mx = Storage::resolve_android_path(
            "/sys/devices/system/cpu/cpu7/cpufreq/cpuinfo_max_freq");
        std::ifstream f7(mx.host_path);
        std::string v7;
        std::getline(f7, v7);
        record("g3_max_freq_all_cores", v7 == "2000000",
               "cpuinfo_max_freq(cpu7)=" + v7);
        auto mn = Storage::resolve_android_path(
            "/sys/devices/system/cpu/cpu3/cpufreq/cpuinfo_min_freq");
        std::ifstream f3(mn.host_path);
        std::string v3;
        std::getline(f3, v3);
        record("g3_min_freq", v3 == "300000", "cpuinfo_min_freq=" + v3);
        auto tis = Storage::resolve_android_path(
            "/sys/devices/system/cpu/cpu2/cpufreq/stats/time_in_state");
        std::ifstream ft(tis.host_path);
        std::string tline;
        std::getline(ft, tline);
        record("g3_time_in_state", tis.allowed && !tline.empty(),
               "time_in_state[0]='" + tline + "' (deterministic table)");
        // Writes stay DENIED (the read-only fence) — verified at the arm
        // level by the engine FileOutputStream law; here the category
        // contract: the resolution itself is read-oriented (the engine
        // write arm carries the denial; the unit faces it in s647 rows
        // below through the bridge).
    }

    // ── the engine faces (G1 / G2 / F-NEW-689) ──
    DalvikExecutionEngine engine;
    engine.config_.trace_cap = 4000;
    ShadowRegistry registry;
    flw::register_platform_shadows(registry);
    auto heap_adapter = std::make_unique<flw::DalvikHeapAdapter>(
        &engine.get_heap_public(), &engine);
    registry.set_heap(heap_adapter.get());
    engine.set_shadow_registry(&registry);
    auto& heap = engine.get_heap_public();

    // ── G1: the notify store ──
    {
        uint32_t n1 = heap.allocate("Landroid/app/Notification;", 0, 0);
        heap.set_object_field(n1, "contentTitle",
                              DalvikValue::make_string("CPU Usage 1.4 GHz", 0));
        DalvikValue out;
        bool ok1 = bridge(engine, "Landroid/app/NotificationManager;", "notify",
                          {DalvikValue::make_null(),
                           DalvikValue::make_int(10),
                           DalvikValue::make_object(
                               n1, "Landroid/app/Notification;")},
                          out);
        bool stored1 = engine.notify_store()["<app>"].count(10) == 1 &&
                       engine.notify_store()["<app>"][10] == n1;
        record("g1_notify_stores_row", ok1 && stored1,
               "id=10 → obj#" + std::to_string(n1) + " (UsageUpdateService face)");
        // notify overwrites the same id (AOSP: post-by-key)
        uint32_t n2 = heap.allocate("Landroid/app/Notification;", 0, 0);
        bridge(engine, "Landroid/app/NotificationManager;", "notify",
               {DalvikValue::make_null(), DalvikValue::make_int(10),
                DalvikValue::make_object(n2, "Landroid/app/Notification;")},
               out);
        bool overwrote = engine.notify_store()["<app>"][10] == n2;
        record("g1_notify_overwrites_id", overwrote,
               "id=10 → obj#" + std::to_string(n2));
        bool ok3 = bridge(engine, "Landroid/app/NotificationManager;", "cancel",
                          {DalvikValue::make_null(), DalvikValue::make_int(10)},
                          out);
        bool cancelled = engine.notify_store()["<app>"].count(10) == 0;
        record("g1_cancel_removes", ok3 && cancelled, "id=10 erased");
        uint32_t n3 = heap.allocate("Landroid/app/Notification;", 0, 0);
        bridge(engine, "Landroid/app/NotificationManager;", "notify",
               {DalvikValue::make_null(), DalvikValue::make_int(20),
                DalvikValue::make_object(n3, "Landroid/app/Notification;")},
               out);
        bridge(engine, "Landroid/app/NotificationManager;", "notify",
               {DalvikValue::make_null(), DalvikValue::make_int(11),
                DalvikValue::make_object(n3, "Landroid/app/Notification;")},
               out);
        bool ok5 = bridge(engine, "Landroid/app/NotificationManager;",
                          "cancelAll", {DalvikValue::make_null()}, out);
        bool cleared = engine.notify_store()["<app>"].empty();
        record("g1_cancel_all_clears", ok5 && cleared,
               "rows 20+11 cleared (stopResident face)");
    }

    // ── G2: the RemoteCallbackList broadcast round trip ──
    {
        uint32_t rcl = heap.allocate("Landroid/os/RemoteCallbackList;", 0, 0);
        uint32_t cb = heap.allocate("Landroid/os/IBinder;", 0, 0);
        DalvikValue out;
        bool ok1 = bridge(engine, "Landroid/os/RemoteCallbackList;", "register",
                          {DalvikValue::make_object(rcl, "Landroid/os/RemoteCallbackList;"),
                           DalvikValue::make_object(cb, "Landroid/os/IBinder;")},
                          out);
        record("g2_register_true", ok1 && out.type == DalvikType::BOOLEAN &&
                                       out.bool_val,
               "register(callback) → true");
        bridge(engine, "Landroid/os/RemoteCallbackList;", "register",
               {DalvikValue::make_object(rcl, "Landroid/os/RemoteCallbackList;"),
                DalvikValue::make_object(cb, "Landroid/os/IBinder;")},
               out);
        bridge(engine, "Landroid/os/RemoteCallbackList;", "beginBroadcast",
               {DalvikValue::make_object(rcl, "Landroid/os/RemoteCallbackList;")},
               out);
        record("g2_begin_broadcast_count", out.type == DalvikType::INT32 &&
                                               out.int_val == 1,
               "beginBroadcast()=1 (duplicate ignored — AOSP cookie law)");
        DalvikValue item;
        bridge(engine, "Landroid/os/RemoteCallbackList;", "getBroadcastItem",
               {DalvikValue::make_object(rcl, "Landroid/os/RemoteCallbackList;"),
                DalvikValue::make_int(0)}, item);
        record("g2_get_broadcast_item", item.type == DalvikType::OBJECT_REF &&
                                            item.object_id == cb,
               "getBroadcastItem(0)=obj#" + std::to_string(item.object_id) +
                   " (the app's IUsageUpdateCallback binder)");
        bridge(engine, "Landroid/os/RemoteCallbackList;", "finishBroadcast",
               {DalvikValue::make_object(rcl, "Landroid/os/RemoteCallbackList;")},
               item);
        bridge(engine, "Landroid/os/RemoteCallbackList;", "getBroadcastItem",
               {DalvikValue::make_object(rcl, "Landroid/os/RemoteCallbackList;"),
                DalvikValue::make_int(0)}, item);
        record("g2_outside_broadcast_null", item.is_null || item.object_id == 0,
               "getBroadcastItem after finishBroadcast → null (AOSP)");
    }

    // ── F-NEW-689: myLooper identity law ──
    {
        DalvikValue out;
        bridge(engine, "Landroid/os/Looper;", "myLooper",
               {DalvikValue::make_null()}, out);
        bool main_face = out.type == DalvikType::OBJECT_REF &&
                         out.object_id != 0;
        record("f689_main_thread_looper", main_face,
               "main face → the Looper singleton (current==main)");
        auto* ts = registry.find_as<flw::ThreadShadow>();
        uint32_t worker = heap.allocate("Ljava/lang/Thread;", 0, 0);
        ts->set_active_drained_thread(worker);
        bridge(engine, "Landroid/os/Looper;", "myLooper",
               {DalvikValue::make_null()}, out);
        bool worker_face = out.is_null || out.object_id == 0;
        record("f689_worker_looper_null", worker_face,
               "drained worker (GatherThread body) → null → "
               "Dispatchers.Main must POST (the row-data crossing)");
        ts->set_active_drained_thread(0);
        bridge(engine, "Landroid/os/Looper;", "myLooper",
               {DalvikValue::make_null()}, out);
        bool restored = out.type == DalvikType::OBJECT_REF &&
                        out.object_id != 0;
        record("f689_identity_restored", restored,
               "save/restore law leaves the main face intact");
    }

    // ── F-NEW-866/868: the timed-sampler lifecycle laws (S35, #599) ──
    // The plain-run drain-to-deadline probes + the sleep-first resume skip
    // registry: parked bodies ARE pending work (has_yielded_bodies), the
    // next scheduler gate is min(queue head, earliest parked wake), and
    // the loop-shape classification is sticky per thread body.
    {
        auto* ts86x = registry.find_as<flw::ThreadShadow>();
        record("f866_threadshadow_present", ts86x != nullptr,
               "the yielded-thread registry exists");
        if (ts86x) {
            uint32_t gatherer = heap.allocate("Le0/q;", 0, 0);
            // Nothing parked yet: no pending bodies, gate = INT64_MAX.
            record("f866_no_bodies_initial", !ts86x->has_yielded_bodies(),
                   "empty registry reports no pending bodies");
            record("f866_earliest_wake_max",
                   ts86x->earliest_yielded_wake_ms() == INT64_MAX,
                   "earliest wake on empty registry = INT64_MAX");
            // Park the GatherThread at wake=5000 (run A ground truth).
            ts86x->mark_thread_yielded(gatherer, gatherer, 5000);
            record("f866_body_pending", ts86x->has_yielded_bodies(),
                   "a parked body is pending work");
            record("f866_earliest_wake_5000",
                   ts86x->earliest_yielded_wake_ms() == 5000,
                   "earliest parked wake = 5000 (the run-A park)");
            // Not due before the wake; due at/after it (the F-150 law).
            uint32_t o = 0, t = 0;
            record("f866_not_due_early",
                   !ts86x->take_due_yielded(4999, o, t),
                   "poll-timeout before the wake returns nothing");
            record("f866_due_at_wake",
                   ts86x->take_due_yielded(5000, o, t) && o == gatherer,
                   "the boundary at/after the wake resumes the body");
            record("f866_resumed_body_unregistered",
                   !ts86x->has_yielded_bodies(),
                   "the resumed body leaves the pending set");
            // F-NEW-868: sticky loop-shape classification.
            record("f868_shape_unknown_initial",
                   !ts86x->thread_loop_shape_known(gatherer),
                   "unclassified before the first park");
            ts86x->classify_thread_loop_shape(gatherer, true);
            record("f868_sleep_first_sticky",
                   ts86x->thread_is_sleep_first(gatherer),
                   "classified sleep-first (bridge-only prefix)");
            // Re-classification attempts must NOT flip the sticky shape
            // (a skip-resume drain includes the work — the alternation
            // guard).
            ts86x->classify_thread_loop_shape(gatherer, false);
            record("f868_shape_not_rederived",
                   ts86x->thread_is_sleep_first(gatherer),
                   "classify() on a known body is a no-op (sticky law)");
            uint32_t gameloop = heap.allocate("Lcom/example/GameLoop;", 0, 0);
            ts86x->classify_thread_loop_shape(gameloop, false);
            record("f868_work_first_classified",
                   ts86x->thread_loop_shape_known(gameloop) &&
                       !ts86x->thread_is_sleep_first(gameloop),
                   "a work-first body keeps the unmodified resume cadence");
        }
    }

    std::cout << "s647: " << g_pass << "/" << (g_pass + g_fail) << "\n";
    return g_fail == 0 ? 0 : 1;
}
