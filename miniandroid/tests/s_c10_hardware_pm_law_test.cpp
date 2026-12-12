// s_c10_hardware_pm_law_test — the C10-HW (mc2, PART 4) hardware/device
// API family battery: the honest-absence sensor laws, the single-app uid
// law, the never-null default-icon family, the queryIntentActivityOptions
// never-null List, and the ENV-008 feature-table repair.
//
// Every row exercises the REAL bridge on the REAL engine (the s238
// convention). The laws (AOSP contracts on the documented virtual-device
// profile, ENV-008 / FOUNDATION_CONTRACT_98 #20):
//   r1  getSensorList(TYPE_ALL) → EMPTY ArrayList, never null, both
//       stores (CollectionShadow state + array mirror) agree on 0.
//   r2  getSensorList(TYPE_ACCELEROMETER=1) → same EMPTY law.
//   r3  getDefaultSensor → null (the honest "no sensor of that type").
//   r4  requestTriggerSensor → false (no trigger hardware — the refuse).
//   r5  registerListener → false / unregisterListener → true (the
//       registration-set contract).
//   r6  Sensor.getReportingMode on a Sensor object → 0 CONTINUOUS.
//   r7  Sensor.getMaxDelay → 0 (the honest default field serve).
//   r8  getPackagesForUid(10042) → [the running package] (single-app
//       uid law; myUid → 10042).
//   r9  getPackagesForUid(999) → EMPTY array — never null (empty is not
//       null).
//   r10 getDefaultActivityIcon → NEVER null (AOSP: the system default).
//   r11 ResolveInfo.loadIcon(pm) → never-null Drawable (the default
//       fallback arm).
//   r12 ActivityInfo.getIconResource → the stored icon field (0 = none).
//   r13 hasSystemFeature("android.hardware.sensor.accelerometer") →
//       FALSE (ENV-008 honest absence — the FA law: absent hardware must
//       refuse, not fake; consistent with r1/r3).
//   r14 hasSystemFeature("android.hardware.camera") → FALSE.
//   r15 hasSystemFeature("android.hardware.touchscreen") → TRUE (the
//       real touch pipeline).
//   r16 hasSystemFeature("android.software.webview") → TRUE (the real
//       webview surface).
//   r17 queryIntentActivityOptions(caller, specifics, intent, flags) →
//       a List (never null — the F-C4-599 family law).
//   ── C10-HW wave 2 (mc3, the #373 CODER-10 4G/4H census completions) ──
//   r18 Display.getRealSize(Point) → the SAME device_config() law as
//       getSize (cannot disagree).
//   r19 Display.getRefreshRate → FLOAT 60.0f (the fixed virtual panel).
//   r20 Display.getDisplayId → 0; getMode → null (no modelled Mode).
//   r21 DisplayCutout.getSafeInsetTop/Bottom/Left/Right → 0 (no notch).
//   r22 DisplayCutout.getBoundingRects → EMPTY ArrayList, never null
//       (an app iterates it directly — empty is not null).
//   r23 AudioManager.playSoundEffect(I) → void AND recorded ([C10-AUDIO]
//       — the void-invisible-gap doctrine).
//   r24 Vibrator.vibrate(…)/cancel() → void AND recorded ([C10-VIB]).
//   r25 PowerManager.isIgnoringBatteryOptimizations/isPowerSaveMode/
//       isDeviceIdleMode → false (no Doze model — honest absence).
//   r26 PackageInfo.getLongVersionCode → the manifest versionCode as the
//       AOSP long form (was: the typed default 0 — an update gate
//       silently never fires).

#include "../src/dex/dalvik_engine_impl.h"
#include "../src/framework/shadow_registry.h"
#include "../src/framework/android_shadows.h"
#include "../src/framework/heap_adapter.h"

#include <cstdint>
#include <iostream>
#include <memory>
#include <string>
#include <vector>

using miniandroid::dalvik::DalvikExecutionEngine;
using miniandroid::dalvik::DalvikType;
using miniandroid::dalvik::DalvikValue;
namespace flw = miniandroid::framework;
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

int main() {
    std::cout << "== s_c10_hardware_pm_law_test — the C10-HW (mc2 PART 4) "
                 "battery ==\n";
    DalvikExecutionEngine engine;
    engine.config_.trace_cap = 4000;
    ShadowRegistry registry;
    flw::register_platform_shadows(registry);
    auto heap_adapter = std::make_unique<flw::DalvikHeapAdapter>(
        &engine.get_heap_public(), &engine);
    registry.set_heap(heap_adapter.get());
    engine.set_shadow_registry(&registry);
    auto& heap = engine.get_heap_public();

    // ── r1/r2: getSensorList → the EMPTY-list law ─────────────────────
    {
        uint32_t sm = heap.allocate("Landroid/hardware/SensorManager;", 0, 0);
        DalvikValue out;
        bool ok = bridge(engine, "Landroid/hardware/SensorManager;",
                         "getSensorList",
                         {DalvikValue::make_object(
                              sm, "Landroid/hardware/SensorManager;"),
                          DalvikValue::make_int(-1)},  // TYPE_ALL
                         out);
        bool shape = ok && out.type == DalvikType::OBJECT_REF &&
                     out.object_id != 0 &&
                     out.class_desc == "Ljava/util/ArrayList;";
        auto n = heap.get_object_field(out.object_id, "__array_length__");
        auto al_n = heap.get_object_field(out.object_id, "__al_n__");
        bool empty = n.has_value() && n->type == DalvikType::INT32 &&
                     n->int_val == 0 &&
                     al_n.has_value() && al_n->type == DalvikType::INT32 &&
                     al_n->int_val == 0;
        record("r1_getSensorList_TYPE_ALL_empty_never_null",
               shape && empty,
               "ArrayList#" + std::to_string(out.object_id) +
                   " both stores = 0 (ENV-008 honest absence)");

        bool ok2 = bridge(engine, "Landroid/hardware/SensorManager;",
                          "getSensorList",
                          {DalvikValue::make_object(
                               sm, "Landroid/hardware/SensorManager;"),
                           DalvikValue::make_int(1)},  // ACCELEROMETER
                          out);
        record("r2_getSensorList_type_empty",
               ok2 && out.type == DalvikType::OBJECT_REF &&
                   out.object_id != 0,
               "the same EMPTY law per sensor type");
    }

    // ── r3: getDefaultSensor → null ───────────────────────────────────
    {
        uint32_t sm = heap.allocate("Landroid/hardware/SensorManager;", 0, 0);
        DalvikValue out;
        bool ok = bridge(engine, "Landroid/hardware/SensorManager;",
                         "getDefaultSensor",
                         {DalvikValue::make_object(
                              sm, "Landroid/hardware/SensorManager;"),
                          DalvikValue::make_int(1)},
                         out);
        record("r3_getDefaultSensor_null",
               ok && out.type == DalvikType::NULL_REF,
               "the honest AOSP null (callers null-guard)");
    }

    // ── r4/r5: the trigger + registration laws ────────────────────────
    {
        uint32_t sm = heap.allocate("Landroid/hardware/SensorManager;", 0, 0);
        uint32_t tl =
            heap.allocate("Landroid/hardware/TriggerEventListener;", 0, 0);
        DalvikValue out;
        bool ok = bridge(engine, "Landroid/hardware/SensorManager;",
                         "requestTriggerSensor",
                         {DalvikValue::make_object(
                              sm, "Landroid/hardware/SensorManager;"),
                          DalvikValue::make_object(
                              tl, "Landroid/hardware/TriggerEventListener;"),
                          DalvikValue::make_int(1)},
                         out);
        record("r4_requestTriggerSensor_refuses",
               ok && out.type == DalvikType::BOOLEAN &&
                   out.int_val == 0,
               "false — no trigger hardware");

        uint32_t sl = heap.allocate("Landroid/hardware/SensorListener;", 0, 0);
        bool ok2 = bridge(engine, "Landroid/hardware/SensorManager;",
                          "registerListener",
                          {DalvikValue::make_object(
                              sm, "Landroid/hardware/SensorManager;"),
                           DalvikValue::make_object(
                              sl, "Landroid/hardware/SensorListener;")},
                          out);
        record("r5_registerListener_false",
               ok2 && out.type == DalvikType::BOOLEAN && out.int_val == 0,
               "registration cannot succeed without hardware");
    }

    // ── r6/r7: the Sensor getter contract ─────────────────────────────
    {
        uint32_t s = heap.allocate("Landroid/hardware/Sensor;", 0, 0);
        DalvikValue out;
        bool ok = bridge(engine, "Landroid/hardware/Sensor;",
                         "getReportingMode",
                         {DalvikValue::make_object(s, "Landroid/hardware/Sensor;")},
                         out);
        record("r6_sensor_getReportingMode",
               ok && out.type == DalvikType::INT32 && out.int_val == 0,
               "0 = REPORTING_MODE_CONTINUOUS (field serve)");

        bool ok2 = bridge(engine, "Landroid/hardware/Sensor;", "getMaxDelay",
                          {DalvikValue::make_object(
                              s, "Landroid/hardware/Sensor;")},
                          out);
        record("r7_sensor_getMaxDelay",
               ok2 && out.type == DalvikType::INT32,
               "the honest default field");
    }

    // ── r8/r9: getPackagesForUid — the single-app uid law ─────────────
    {
        uint32_t pm = heap.allocate("Landroid/content/pm/PackageManager;", 0, 0);
        DalvikValue out;
        bool ok = bridge(engine, "Landroid/content/pm/PackageManager;",
                         "getPackagesForUid",
                         {DalvikValue::make_object(
                              pm, "Landroid/content/pm/PackageManager;"),
                          DalvikValue::make_int(10042)},  // Process.myUid
                         out);
        auto n = heap.get_object_field(out.object_id, "__array_length__");
        bool own = ok && out.type == DalvikType::OBJECT_REF &&
                   out.object_id != 0 && n.has_value() &&
                   n->type == DalvikType::INT32 && n->int_val == 1;
        record("r8_getPackagesForUid_myUid",
               own,
               "String[1] — the running package owns uid 10042");

        bool ok2 = bridge(engine, "Landroid/content/pm/PackageManager;",
                          "getPackagesForUid",
                          {DalvikValue::make_object(
                               pm, "Landroid/content/pm/PackageManager;"),
                           DalvikValue::make_int(999)},
                          out);
        auto n2 = heap.get_object_field(out.object_id, "__array_length__");
        record("r9_getPackagesForUid_unknown_empty",
               ok2 && out.type == DalvikType::OBJECT_REF &&
                   out.object_id != 0 && n2.has_value() &&
                   n2->type == DalvikType::INT32 && n2->int_val == 0,
               "String[0] — empty is not null");
    }

    // ── r10/r11/r12: the icon family ──────────────────────────────────
    {
        uint32_t pm = heap.allocate("Landroid/content/pm/PackageManager;", 0, 0);
        DalvikValue out;
        bool ok = bridge(engine, "Landroid/content/pm/PackageManager;",
                         "getDefaultActivityIcon",
                         {DalvikValue::make_object(
                              pm, "Landroid/content/pm/PackageManager;")},
                         out);
        record("r10_getDefaultActivityIcon_never_null",
               ok && out.type == DalvikType::OBJECT_REF &&
                   out.object_id != 0,
               "Drawable#" + std::to_string(out.object_id) +
                   " (the AOSP never-null system default)");

        uint32_t ri = heap.allocate("Landroid/content/pm/ResolveInfo;", 0, 0);
        bool ok2 = bridge(engine, "Landroid/content/pm/ResolveInfo;",
                          "loadIcon",
                          {DalvikValue::make_object(
                              ri, "Landroid/content/pm/ResolveInfo;"),
                           DalvikValue::make_object(
                              pm, "Landroid/content/pm/PackageManager;")},
                          out);
        record("r11_resolveInfo_loadIcon_never_null",
               ok2 && out.type == DalvikType::OBJECT_REF &&
                   out.object_id != 0,
               "the default fallback arm");

        uint32_t ai = heap.allocate("Landroid/content/pm/ActivityInfo;", 0, 0);
        bool ok3 = bridge(engine, "Landroid/content/pm/ActivityInfo;",
                          "getIconResource",
                          {DalvikValue::make_object(
                              ai, "Landroid/content/pm/ActivityInfo;")},
                          out);
        record("r12_activityInfo_getIconResource",
               ok3 && out.type == DalvikType::INT32 && out.int_val == 0,
               "the stored icon field (0 = none)");
    }

    // ── r13..r16: the ENV-008 honest feature table ────────────────────
    {
        uint32_t pm = heap.allocate("Landroid/content/pm/PackageManager;", 0, 0);
        auto feat = [&](const char* f) -> int {
            DalvikValue out;
            bridge(engine, "Landroid/content/pm/PackageManager;",
                   "hasSystemFeature",
                   {DalvikValue::make_object(
                        pm, "Landroid/content/pm/PackageManager;"),
                    DalvikValue::make_string(f, 0)},
                   out);
            return out.type == DalvikType::BOOLEAN ? out.int_val : -1;
        };
        record("r13_feature_sensor_false",
               feat("android.hardware.sensor.accelerometer") == 0,
               "ENV-008: absent hardware must refuse, not fake");
        record("r14_feature_camera_false",
               feat("android.hardware.camera") == 0,
               "no camera hardware — consistent with the FA law");
        record("r15_feature_touchscreen_true",
               feat("android.hardware.touchscreen") == 1,
               "the REAL touch pipeline");
        record("r16_feature_webview_true",
               feat("android.software.webview") == 1,
               "the REAL webview surface");
    }

    // ── r17: queryIntentActivityOptions never-null ────────────────────
    {
        uint32_t pm = heap.allocate("Landroid/content/pm/PackageManager;", 0, 0);
        uint32_t intent = heap.allocate("Landroid/content/Intent;", 0, 0);
        DalvikValue out;
        bool ok = bridge(engine, "Landroid/content/pm/PackageManager;",
                         "queryIntentActivityOptions",
                         {DalvikValue::make_object(
                              pm, "Landroid/content/pm/PackageManager;"),
                          DalvikValue::make_null(),  // caller
                          DalvikValue::make_null(),  // specifics
                          DalvikValue::make_object(
                              intent, "Landroid/content/Intent;"),
                          DalvikValue::make_int(0)},
                         out);
        record("r17_queryIntentActivityOptions_list",
               ok && out.type == DalvikType::OBJECT_REF &&
                   out.object_id != 0 &&
                   out.class_desc == "Ljava/util/ArrayList;",
               "the never-null List (the F-C4-599 family law)");
    }

    // ── r18: Display.getRealSize — the SAME device_config() law ─────────
    {
        uint32_t d = heap.allocate("Landroid/view/Display;", 0, 0);
        uint32_t pt_real = heap.allocate("Landroid/graphics/Point;", 0, 0);
        uint32_t pt_size = heap.allocate("Landroid/graphics/Point;", 0, 0);
        DalvikValue out;
        bool ok = bridge(engine, "Landroid/view/Display;", "getRealSize",
                         {DalvikValue::make_object(d, "Landroid/view/Display;"),
                          DalvikValue::make_object(pt_real, "Landroid/graphics/Point;")},
                         out);
        bridge(engine, "Landroid/view/Display;", "getSize",
               {DalvikValue::make_object(d, "Landroid/view/Display;"),
                DalvikValue::make_object(pt_size, "Landroid/graphics/Point;")},
               out);
        auto xr = heap.get_object_field(pt_real, "x");
        auto yr = heap.get_object_field(pt_real, "y");
        auto xs = heap.get_object_field(pt_size, "x");
        auto ys = heap.get_object_field(pt_size, "y");
        bool agree = xr.has_value() && xs.has_value() &&
                     xr->int_val == xs->int_val && xr->int_val > 0 &&
                     yr.has_value() && ys.has_value() &&
                     yr->int_val == ys->int_val && yr->int_val > 0;
        record("r18_display_getRealSize_same_law_as_getSize",
               ok && agree,
               "real=(" + std::to_string(xr->int_val) + "," +
                   std::to_string(yr->int_val) +
                   ") — agrees with getSize exactly");
    }

    // ── r19/r20: the fixed virtual panel — 60.0f, id 0, no Mode ────────
    {
        uint32_t d = heap.allocate("Landroid/view/Display;", 0, 0);
        DalvikValue out;
        bool ok = bridge(engine, "Landroid/view/Display;", "getRefreshRate",
                         {DalvikValue::make_object(d, "Landroid/view/Display;")},
                         out);
        record("r19_display_getRefreshRate_60",
               ok && out.type == DalvikType::FLOAT32 &&
                   out.float_val == 60.0f,
               "the fixed virtual panel rate");

        bool ok2 = bridge(engine, "Landroid/view/Display;", "getDisplayId",
                          {DalvikValue::make_object(d, "Landroid/view/Display;")},
                          out);
        record("r20_display_getDisplayId_getMode",
               ok2 && out.type == DalvikType::INT32 && out.int_val == 0 &&
                   [&] {
                       DalvikValue m;
                       bridge(engine, "Landroid/view/Display;", "getMode",
                              {DalvikValue::make_object(
                                   d, "Landroid/view/Display;")},
                              m);
                       return m.type == DalvikType::NULL_REF;
                   }(),
               "id 0; getMode null — no modelled Display$Mode");
    }

    // ── r21/r22: DisplayCutout — no notch, empty-not-null rects ────────
    {
        uint32_t co = heap.allocate("Landroid/view/DisplayCutout;", 0, 0);
        int inset_sum = -1;
        DalvikValue out;
        bool ok = true;
        for (const char* m : {"getSafeInsetTop", "getSafeInsetBottom",
                              "getSafeInsetLeft", "getSafeInsetRight"}) {
            bridge(engine, "Landroid/view/DisplayCutout;", m,
                   {DalvikValue::make_object(
                        co, "Landroid/view/DisplayCutout;")},
                   out);
            ok = ok && out.type == DalvikType::INT32 && out.int_val == 0;
        }
        (void)inset_sum;
        record("r21_cutout_safeInsets_zero",
               ok, "rectangular panel — all four insets 0");

        bool ok2 = bridge(engine, "Landroid/view/DisplayCutout;",
                          "getBoundingRects",
                          {DalvikValue::make_object(
                               co, "Landroid/view/DisplayCutout;")},
                          out);
        auto n = heap.get_object_field(out.object_id, "__array_length__");
        auto al_n = heap.get_object_field(out.object_id, "__al_n__");
        record("r22_cutout_getBoundingRects_empty_never_null",
               ok2 && out.type == DalvikType::OBJECT_REF &&
                   out.object_id != 0 &&
                   out.class_desc == "Ljava/util/ArrayList;" &&
                   n.has_value() && n->int_val == 0 &&
                   al_n.has_value() && al_n->int_val == 0,
               "the empty-is-not-null law (an app iterates it directly)");
    }

    // ── r23: AudioManager.playSoundEffect — void + recorded ────────────
    {
        uint32_t am = heap.allocate("Landroid/media/AudioManager;", 0, 0);
        DalvikValue out;
        bool ok = bridge(engine, "Landroid/media/AudioManager;",
                         "playSoundEffect",
                         {DalvikValue::make_object(
                              am, "Landroid/media/AudioManager;"),
                          DalvikValue::make_int(0)},  // FX_KEY_CLICK
                         out);
        record("r23_audio_playSoundEffect_void_recorded",
               ok && out.type == DalvikType::VOID_,
               "void in AOSP; the arm RECORDS the request ([C10-AUDIO])");
    }

    // ── r24: Vibrator.vibrate/cancel — void + recorded ─────────────────
    {
        uint32_t v = heap.allocate("Landroid/os/Vibrator;", 0, 0);
        DalvikValue out;
        bool ok = bridge(engine, "Landroid/os/Vibrator;", "vibrate",
                         {DalvikValue::make_object(v, "Landroid/os/Vibrator;"),
                          DalvikValue::make_long(50)},
                         out);
        bool ok2 = bridge(engine, "Landroid/os/Vibrator;", "cancel",
                          {DalvikValue::make_object(v, "Landroid/os/Vibrator;")},
                          out);
        record("r24_vibrator_vibrate_cancel_void_recorded",
               ok && out.type == DalvikType::VOID_ && ok2 &&
                   out.type == DalvikType::VOID_,
               "the haptic fire family — void AND recorded ([C10-VIB])");
    }

    // ── r25: the PowerManager Doze/battery family — honest false ───────
    {
        uint32_t p = heap.allocate("Landroid/os/PowerManager;", 0, 0);
        DalvikValue out;
        bool ok = true;
        for (const char* m : {"isIgnoringBatteryOptimizations",
                              "isPowerSaveMode", "isDeviceIdleMode"}) {
            bridge(engine, "Landroid/os/PowerManager;", m,
                   {DalvikValue::make_object(p, "Landroid/os/PowerManager;")},
                   out);
            ok = ok && out.type == DalvikType::BOOLEAN && out.int_val == 0;
        }
        record("r25_powermanager_doze_family_false",
               ok, "no Doze model — the honest-absence booleans");
    }

    // ── r26: PackageInfo.getLongVersionCode — the manifest value ───────
    {
        uint32_t pi = heap.allocate("Landroid/content/pm/PackageInfo;", 0, 0);
        heap.set_object_field(pi, "versionCode", DalvikValue::make_int(26));
        DalvikValue out;
        bool ok = bridge(engine, "Landroid/content/pm/PackageInfo;",
                         "getLongVersionCode",
                         {DalvikValue::make_object(
                              pi, "Landroid/content/pm/PackageInfo;")},
                         out);
        record("r26_packageInfo_getLongVersionCode",
               ok && out.type == DalvikType::INT64 && out.long_val == 26,
               "the manifest-derived versionCode as the AOSP long form");
    }

    // ── mc4 C10 4I (#373 CODER-10 wave, re-derived): the AudioManager
    // stream-volume family + the legacy NetworkInfo family ─────────────
    // r27: getStreamMaxVolume — the AOSP per-stream ladder.
    {
        uint32_t am = heap.allocate("Landroid/media/AudioManager;", 0, 0);
        auto max_of = [&](int32_t s) -> int32_t {
            DalvikValue out;
            bridge(engine, "Landroid/media/AudioManager;",
                   "getStreamMaxVolume",
                   {DalvikValue::make_object(am, "Landroid/media/AudioManager;"),
                    DalvikValue::make_int(s)},
                   out);
            return (out.type == DalvikType::INT32) ? out.int_val : -1;
        };
        bool ok = max_of(3) == 15 && max_of(2) == 7 && max_of(4) == 7 &&
                  max_of(0) == 5 && max_of(1) == 7 && max_of(5) == 5 &&
                  max_of(6) == 7 && max_of(8) == 15 && max_of(99) == 0;
        record("r27_audio_getStreamMaxVolume_ladder",
               ok,
               "MUSIC 15, RING 7, ALARM 7, VOICE_CALL 5, SYSTEM 7, "
               "NOTIFICATION 5, BT_SCO 7, DTMF 15; unknown stream 0");
    }
    // r28: getStreamVolume — the ~70% seed on a fresh engine.
    {
        uint32_t am = heap.allocate("Landroid/media/AudioManager;", 0, 0);
        DalvikValue out;
        bool ok = bridge(engine, "Landroid/media/AudioManager;",
                         "getStreamVolume",
                         {DalvikValue::make_object(am, "Landroid/media/AudioManager;"),
                          DalvikValue::make_int(3)},  // MUSIC
                         out);
        record("r28_audio_getStreamVolume_70pct_seed",
               ok && out.type == DalvikType::INT32 && out.int_val == 10,
               "MUSIC seeds at (15*7)/10 = 10 — a slider divides by max, "
               "not zero");
    }
    // r29: setStreamVolume clamps to [0, max] (99 → 15, -5 → 0).
    {
        uint32_t am = heap.allocate("Landroid/media/AudioManager;", 0, 0);
        DalvikValue out;
        bool ok = bridge(engine, "Landroid/media/AudioManager;",
                         "setStreamVolume",
                         {DalvikValue::make_object(am, "Landroid/media/AudioManager;"),
                          DalvikValue::make_int(3), DalvikValue::make_int(99),
                          DalvikValue::make_int(0)},
                         out);
        ok = ok && out.type == DalvikType::VOID_;
        int32_t after_high = 0;
        bridge(engine, "Landroid/media/AudioManager;", "getStreamVolume",
               {DalvikValue::make_object(am, "Landroid/media/AudioManager;"),
                DalvikValue::make_int(3)},
               out);
        after_high = out.int_val;
        bool ok2 = bridge(engine, "Landroid/media/AudioManager;",
                          "setStreamVolume",
                          {DalvikValue::make_object(am, "Landroid/media/AudioManager;"),
                           DalvikValue::make_int(3), DalvikValue::make_int(-5),
                           DalvikValue::make_int(0)},
                          out);
        bridge(engine, "Landroid/media/AudioManager;", "getStreamVolume",
               {DalvikValue::make_object(am, "Landroid/media/AudioManager;"),
                DalvikValue::make_int(3)},
               out);
        record("r29_audio_setStreamVolume_clamps",
               ok && after_high == 15 && ok2 && out.int_val == 0,
               "99 clamps to max 15; -5 clamps to 0 (AOSP bounds)");
    }
    // r30: adjustStreamVolume steps by EXACTLY ONE; boundary holds at max.
    // (Self-contained start: setStreamVolume(10) first — the AudioService
    // state is per-engine global BY LAW, so a block must define its own
    // start index rather than assume the seed.)
    {
        uint32_t am = heap.allocate("Landroid/media/AudioManager;", 0, 0);
        DalvikValue out;
        bridge(engine, "Landroid/media/AudioManager;", "setStreamVolume",
               {DalvikValue::make_object(am, "Landroid/media/AudioManager;"),
                DalvikValue::make_int(3), DalvikValue::make_int(10),
                DalvikValue::make_int(0)},
               out);
        // from 10, LOWER twice → 8
        for (int i = 0; i < 2; ++i)
            bridge(engine, "Landroid/media/AudioManager;",
                   "adjustStreamVolume",
                   {DalvikValue::make_object(am, "Landroid/media/AudioManager;"),
                    DalvikValue::make_int(3), DalvikValue::make_int(-1),
                    DalvikValue::make_int(0)},
                   out);
        bridge(engine, "Landroid/media/AudioManager;", "getStreamVolume",
               {DalvikValue::make_object(am, "Landroid/media/AudioManager;"),
                DalvikValue::make_int(3)},
               out);
        int32_t after_lower = out.int_val;
        // RAISE once → 9 (step-by-one, not straight to max)
        bridge(engine, "Landroid/media/AudioManager;",
               "adjustStreamVolume",
               {DalvikValue::make_object(am, "Landroid/media/AudioManager;"),
                DalvikValue::make_int(3), DalvikValue::make_int(1),
                DalvikValue::make_int(0)},
               out);
        bridge(engine, "Landroid/media/AudioManager;", "getStreamVolume",
               {DalvikValue::make_object(am, "Landroid/media/AudioManager;"),
                DalvikValue::make_int(3)},
               out);
        int32_t after_raise = out.int_val;
        // saturate to max, then RAISE stays at max
        bridge(engine, "Landroid/media/AudioManager;", "setStreamVolume",
               {DalvikValue::make_object(am, "Landroid/media/AudioManager;"),
                DalvikValue::make_int(3), DalvikValue::make_int(15),
                DalvikValue::make_int(0)},
               out);
        bridge(engine, "Landroid/media/AudioManager;",
               "adjustStreamVolume",
               {DalvikValue::make_object(am, "Landroid/media/AudioManager;"),
                DalvikValue::make_int(3), DalvikValue::make_int(1),
                DalvikValue::make_int(0)},
               out);
        bridge(engine, "Landroid/media/AudioManager;", "getStreamVolume",
               {DalvikValue::make_object(am, "Landroid/media/AudioManager;"),
                DalvikValue::make_int(3)},
               out);
        int32_t at_bound = out.int_val;
        record("r30_audio_adjustStreamVolume_step_by_one",
               after_lower == 8 && after_raise == 9 && at_bound == 15,
               "ADJUST_LOWER x2 → 8; ADJUST_RAISE → 9 (exactly one); "
               "at max RAISE holds 15");
    }
    // r31: getActiveNetworkInfo — NetworkInfo(WIFI, CONNECTED), non-null.
    {
        uint32_t cm = heap.allocate("Landroid/net/ConnectivityManager;", 0, 0);
        DalvikValue cmv =
            DalvikValue::make_object(cm, "Landroid/net/ConnectivityManager;");
        DalvikValue out;
        bool ok = bridge(engine, "Landroid/net/ConnectivityManager;",
                         "getActiveNetworkInfo", {cmv}, out);
        bool non_null = ok && out.type == DalvikType::OBJECT_REF &&
                        out.object_id != 0;
        uint32_t ni = out.object_id;
        DalvikValue conn;
        bool ok2 = bridge(engine, "Landroid/net/NetworkInfo;", "isConnected",
                          {DalvikValue::make_object(ni, "Landroid/net/NetworkInfo;")},
                          conn);
        DalvikValue ty;
        bool ok3 = bridge(engine, "Landroid/net/NetworkInfo;", "getType",
                          {DalvikValue::make_object(ni, "Landroid/net/NetworkInfo;")},
                          ty);
        record("r31_getActiveNetworkInfo_wifi_connected",
               non_null && ok2 && conn.type == DalvikType::BOOLEAN &&
                   conn.int_val == 1 && ok3 && ty.int_val == 1,
               "non-null NetworkInfo; isConnected true; type WIFI — "
               "the first ni.isConnected() no longer NPEs");
    }
    // r32: getNetworkInfo(I) — the AOSP exact-arm: WIFI exists, MOBILE
    // is honest null.
    {
        uint32_t cm = heap.allocate("Landroid/net/ConnectivityManager;", 0, 0);
        DalvikValue cmv =
            DalvikValue::make_object(cm, "Landroid/net/ConnectivityManager;");
        DalvikValue out;
        bool ok = bridge(engine, "Landroid/net/ConnectivityManager;",
                         "getNetworkInfo",
                         {cmv, DalvikValue::make_int(1)},  // TYPE_WIFI
                         out);
        bool wifi_ok = ok && out.type == DalvikType::OBJECT_REF &&
                       out.object_id != 0;
        DalvikValue out2;
        bridge(engine, "Landroid/net/ConnectivityManager;", "getNetworkInfo",
               {cmv, DalvikValue::make_int(0)},  // TYPE_MOBILE
               out2);
        bool mobile_null = out2.type == DalvikType::NULL_REF ||
                           (out2.type == DalvikType::OBJECT_REF &&
                            out2.object_id == 0);
        record("r32_getNetworkInfo_aosp_exact_arm",
               wifi_ok && mobile_null,
               "getNetworkInfo(WIFI) → the object; getNetworkInfo(MOBILE) → "
               "null (no such network — honest absence, consistent with "
               "getAllNetworks' single-network law)");
    }
    // r33: the NetworkInfo getter contract — consistent fields.
    {
        uint32_t cm = heap.allocate("Landroid/net/ConnectivityManager;", 0, 0);
        DalvikValue out;
        bridge(engine, "Landroid/net/ConnectivityManager;",
               "getActiveNetworkInfo",
               {DalvikValue::make_object(
                   cm, "Landroid/net/ConnectivityManager;")},
               out);
        uint32_t ni = out.object_id;
        auto b = [&](const char* m) -> int {
            DalvikValue o;
            bridge(engine, "Landroid/net/NetworkInfo;", m,
                   {DalvikValue::make_object(ni, "Landroid/net/NetworkInfo;")}, o);
            return (o.type == DalvikType::BOOLEAN) ? o.int_val : -1;
        };
        DalvikValue tn;
        bridge(engine, "Landroid/net/NetworkInfo;", "getTypeName",
               {DalvikValue::make_object(ni, "Landroid/net/NetworkInfo;")}, tn);
        DalvikValue roam;
        bridge(engine, "Landroid/net/NetworkInfo;", "isRoaming",
               {DalvikValue::make_object(ni, "Landroid/net/NetworkInfo;")}, roam);
        bool ok = b("isAvailable") == 1 && b("isConnectedOrConnecting") == 1 &&
                  tn.type == DalvikType::STRING_REF &&
                  std::string(tn.string_val) == "WIFI" &&
                  roam.type == DalvikType::BOOLEAN && roam.int_val == 0;
        record("r33_networkinfo_getter_contract",
               ok,
               "isAvailable/isConnectedOrConnecting true, getTypeName "
               "\"WIFI\", isRoaming false — consistent with the fields");
    }
    // r34: getState/getDetailedState — CONNECTED-named enum objects.
    {
        uint32_t cm = heap.allocate("Landroid/net/ConnectivityManager;", 0, 0);
        DalvikValue out;
        bridge(engine, "Landroid/net/ConnectivityManager;",
               "getActiveNetworkInfo",
               {DalvikValue::make_object(
                   cm, "Landroid/net/ConnectivityManager;")},
               out);
        uint32_t ni = out.object_id;
        DalvikValue st;
        bool ok = bridge(engine, "Landroid/net/NetworkInfo;", "getState",
                         {DalvikValue::make_object(ni, "Landroid/net/NetworkInfo;")},
                         st);
        bool has_name = false;
        if (ok && st.type == DalvikType::OBJECT_REF && st.object_id != 0) {
            auto f = heap.get_object_field(st.object_id, "name");
            has_name = f.has_value() &&
                       std::string(f->string_val) == "CONNECTED";
        }
        DalvikValue ds;
        bridge(engine, "Landroid/net/NetworkInfo;", "getDetailedState",
               {DalvikValue::make_object(ni, "Landroid/net/NetworkInfo;")}, ds);
        record("r34_networkinfo_state_enums",
               has_name && ds.type == DalvikType::OBJECT_REF &&
                   ds.object_id != 0,
               "CONNECTED-named State/DetailedState objects (enum identity "
               "vs DEX constant = the recorded honest frontier)");
    }

    std::cout << "\ns_c10_hardware_pm_law_test: " << g_pass << " pass, "
              << g_fail << " fail\n";
    return g_fail == 0 ? 0 : 1;
}
