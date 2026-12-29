// M3 F-018 ROOT FIX — android.app intent-sender + alarm scheduling family.
//
// ROOT GAP (discovered via the F-012 second-run protocol at HEAD 4f0c9e1b):
// microtimer's second-run path (MainActivity.onResume with 1 persisted
// alarm row) re-registers each alarm through MainActivity.b:
//   new Intent → setAction → putExtra ×2 → setFlags →
//   PendingIntent.getBroadcast(...) → Intrinsics.checkNotNullExpressionValue
// The runtime had NO PendingIntent shadow and NO AlarmManager shadow, so
// the static factory fell through the dispatch chain ([EXP088-B-DISPATCH]
// MainActivity → Activity ...) and silently returned NULL. The Kotlin
// Intrinsics null-check ("getBroadcast(...) must not be null") then threw
// NPE in the obfuscated throw helper La/e;.g (pc=17), uncaught at
// MainActivity.onCreate → APP-BOUNDARY unwind → PARTIAL (rc-law failure
// of the F-012 golden). DEX ground truth (bounded probe of the APK):
//   PendingIntent.getBroadcast            ← MainActivity.b pc=46
//   AlarmManager.cancel                   ← MainActivity.onResume pc=58
//   AlarmManager.setExactAndAllowWhileIdle← MainActivity.onPause pc=123
//   AlarmManager.canScheduleExactAlarms   ← Lk/b;.a pc=0
//   PendingIntent.getActivity             ← AlarmReceiver.onReceive pc=80
//
// AOSP laws transferred (frameworks/base android.app.PendingIntent +
// android.app.AlarmManager):
//   * FACTORY NON-NULL LAW: getBroadcast/getActivity/getService/
//     getForegroundService delegate to ActivityManagerService
//     .getIntentSender(...) which either returns a live PendingIntent
//     record or throws SecurityException — the factory NEVER returns
//     null on the success path.
//   * RECORD IDENTITY LAW: AMS caches IntentSenderRecords keyed by
//     (type, requestCode, intent, flags); an equal get* call returns the
//     SAME PendingIntent object (PendingIntent.equals is target identity
//     equality). MiniAndroid deterministic mapping: cache keyed by
//     (kind, requestCode, intent-oid, flags) → heap object id; the
//     record fields are mirrored onto the object so later send()/
//     cancel() semantics can read them.
//   * CANCEL LAW: AlarmManager.cancel(PendingIntent) removes the alarm
//     whose IntentSender matches; unknown senders are ignored (void,
//     no exception). The deterministic runtime records the cancel and
//     drops the scheduled-alarm marker.
//   * EXACT-ALARM CAPABILITY LAW (API 31+): canScheduleExactAlarms()
//     returns true iff the app targets < S, OR declares USE_EXACT_ALARM
//     (auto-granted on 33+), OR was granted SCHEDULE_EXACT_ALARM.
//     MiniAndroid's INSTALL-TIME GRANT identity: manifest-declared
//     special permissions are granted (deterministic emulator law), so
//     the capability is derived from the RUNNING APK's manifest
//     permission list (execution_engine stage_load_apk plumbing via
//     set_manifest_exact_alarm_capable). Never hardcoded per-app.
//   * SCHEDULING BOUNDARY: set*/setExact*/setAndAllowWhileIdle* record
//     the alarm schedule and return void. The runtime has no external
//     alarm dispatch source — alarms do not fire in-run. This is a
//     DOCUMENTED BOUNDARY (loud diagnostic, never silent).
//   * send(): NOT demanded by the corpus (broadcast receivers are not
//     dispatched in-run). LOUD boundary stub — never a silent null.
//
// No fixture-specific code: android.app.PendingIntent/AlarmManager are
// platform classes any alarm/reminder/notification-scheduling APK may
// reference.
//
#ifndef MINIANDROID_FRAMEWORK_PENDING_INTENT_SHADOW_H
#define MINIANDROID_FRAMEWORK_PENDING_INTENT_SHADOW_H

#include "shadow_types.h"
#include "shadow_activity.h"

#include <functional>
#include <map>
#include <string>
#include <vector>

namespace miniandroid { namespace framework {

class PendingIntentShadow : public Shadow {
public:
    std::string name() const override { return "PendingIntentShadow"; }

    bool handles_class(const std::string& cls) const override {
        // Exact family claims only — the catch-all view path must never
        // see these descriptors (registration keeps them early).
        return cls == "Landroid/app/PendingIntent;" ||
               cls == "Landroid/app/AlarmManager;";
    }

    CallResult dispatch(const CallContext& ctx) override;

    // ── manifest-derived exact-alarm capability (AOSP API 31+ law) ──────
    // Set by execution_engine stage_load_apk from the RUNNING APK's
    // parsed manifest permission list. Generic derivation, no app names.
    void set_manifest_exact_alarm_capable(bool granted) {
        manifest_exact_alarm_capable_ = granted;
    }
    bool manifest_exact_alarm_capable() const {
        return manifest_exact_alarm_capable_;
    }

    // ── CODER7 WAVE-8 L2: the real send() dispatch channel ──────────────
    // AOSP PendingIntent.send → ActivityManagerService (the SAME
    // broadcastIntentLocked / startService / startActivityAsUser pipeline
    // the app-context calls reach). The engine wires ONE dispatcher (the
    // DalvikExecutionEngine law path); the shadow owns the RECORD laws
    // (ONE_SHOT cancel, IMMUTABLE fill-in refusal, CanceledException).
    // kind: "BROADCAST" | "SERVICE" | "ACTIVITY"; returns dispatch ok.
    using SendDispatcher = std::function<
        bool(const std::string& kind, uint32_t frozen_intent_oid,
             std::string& err)>;
    void set_send_dispatcher(SendDispatcher fn) {
        send_dispatcher_ = std::move(fn);
    }
    size_t sends_executed() const { return sends_executed_; }
    // CODER7 WAVE-12: the public record law — the TaskStackBuilder
    // .getPendingIntent delegation builds its PendingIntent through the
    // SAME AMS IntentSenderRecord identity/caching law the getActivity
    // family uses (one record law, no duplicated identity cache).
    CallResult record_from(const std::string& kind, int32_t request_code,
                           uint32_t intent_oid, int32_t flags) {
        Record rec;
        rec.kind = kind;
        rec.request_code = request_code;
        rec.intent_oid = intent_oid;
        rec.flags = flags;
        return record_for(rec);
    }

    // ── accessors for evidence / diagnostics ────────────────────────────
    struct Record {
        std::string kind;        // BROADCAST / ACTIVITY / SERVICE
        int32_t request_code = 0;
        uint32_t intent_oid = 0;
        int32_t flags = 0;
        uint32_t object_id = 0;  // heap identity of the PendingIntent
        // CODER7 WAVE-8 L2: FLAG_ONE_SHOT cancel state — after the first
        // successful send the record is canceled and every further send()
        // throws PendingIntent.CanceledException (AOSP sendInner law).
        bool one_shot_canceled = false;
    };
    size_t live_records() const { return records_.size(); }
    const Record* record_by_oid(uint32_t oid) const {
        auto it = oid_index_.find(oid);
        return it == oid_index_.end() ? nullptr : it->second;
    }

    // ── F-BG-11 (ANDROID-RUNTIME-04): the alarm scheduling family ───────
    // AOSP law (frameworks/base AlarmManager.java + AlarmManagerService):
    //   * set*/setExact*/setAndAllowWhileIdle*/setExactAndAllowWhileIdle*
    //     arm ONE alarm per sender on the RTC/ELAPSED timeline;
    //     setRepeating*/setInexactRepeating* arm a repeating alarm whose
    //     due time self-advances by intervalMillis.
    //   * SCHEDULING REPLACES: arming with the same sender replaces the
    //     previous alarm of that sender, ACROSS types (one alarm per
    //     PendingIntentRecord key).
    //   * ELAPSED_REALTIME(+WAKEUP) triggers are elapsed-since-boot
    //     milliseconds; RTC(+WAKEUP) triggers are wall-clock milliseconds.
    //     The runtime maps both onto ONE deterministic virtual timeline:
    //     due_virtual_ms = virtual_now + (trigger - clock_now), clamped to
    //     a 100-day horizon (the patch-era kAlarmHorizonMs law).
    //   * Delivery: the engine pumps due alarms (pump_due_alarms) and
    //     routes each through the SAME gated send pipeline
    //     (c7_send_pending_intent) an app-context send() uses.
    // The engine supplies the clocks (one authority per clock) and —
    // F-BG-14 — an identity provider + change callback for the
    // platform-owned alarm registry (<data-root>/system/alarm_manager.json).
    struct Alarm {
        uint32_t pi_oid = 0;
        std::string kind;         // BROADCAST / SERVICE / ACTIVITY
        int32_t request_code = 0;
        uint32_t intent_oid = 0;
        int32_t type = 0;         // 0/1 ELAPSED, 2/3 RTC (AOSP constants)
        int64_t trigger_ms = 0;   // the app's trigger value (persisted law)
        int64_t due_virtual_ms = 0;
        int64_t interval_ms = 0;  // > 0 → repeating
        uint64_t seq = 0;         // scheduling order (deterministic tie-break)
        int32_t pi_flags = 0;     // the sender's flags (persisted identity half)
        // F-BG-14: the sender identity that outlives the process — the
        // fields AOSP Intent.filterEquals + requestCode + flags compare.
        // A restored alarm and a post-relaunch cancel()/re-schedule must
        // reconcile on THIS string, not on heap object ids.
        std::string identity;
    };
    struct FiredAlarm {
        uint32_t pi_oid = 0;
        std::string kind;
        int32_t request_code = 0;
        uint32_t intent_oid = 0;
        // F-BG-47 dependency closure (ANDROID-RUNTIME-06): the delivered
        // deadline and the repeating flag, so the temporal contract is
        // observable at the delivery site (tests/fbg47_alarm_virtual_time_test.cpp).
        int64_t due_virtual_ms = 0;
        bool repeating = false;
    };
    using ClockFn = std::function<int64_t()>;
    void set_clock_providers(ClockFn wall, ClockFn elapsed, ClockFn virt) {
        wall_now_ms_ = std::move(wall);
        elapsed_now_ms_ = std::move(elapsed);
        virtual_now_ms_ = std::move(virt);
    }
    bool has_now_providers() const {
        return wall_now_ms_ && elapsed_now_ms_ && virtual_now_ms_;
    }
    // F-BG-14: identity + change hooks (the engine owns the registry file).
    using IdentityFn = std::function<std::string(uint32_t intent_oid)>;
    void set_intent_identity_provider(IdentityFn fn) {
        identity_provider_ = std::move(fn);
    }
    void set_on_alarm_change(std::function<void()> fn) {
        on_change_ = std::move(fn);
    }
    /// Canonical sender identity for a live PendingIntent object ("" when
    /// the record/intent is unknown). Same shape the registry stores.
    std::string identity_for(uint32_t pi_oid) const;
    /// AOSP arm law (one alarm per sender identity, scheduling replaces).
    void schedule_alarm(Alarm a);
    /// AOSP-compatible arm of a RESTORED alarm: same table law as
    /// schedule_alarm, keeps the persisted order.
    void restore_alarm(Alarm a) { schedule_alarm(std::move(a)); }
    /// AlarmManager.cancel(PendingIntent): remove the sender's alarms.
    size_t cancel_alarms_for(uint32_t pi_oid);
    /// Pop every alarm due at now_ms (deterministic earliest-due first,
    /// scheduling order breaks ties; ≤64 per pump — AOSP coalescing law).
    size_t pop_due_alarms(int64_t now_ms, std::vector<FiredAlarm>* out);
    const std::vector<Alarm>& alarms() const { return alarms_; }
    size_t live_alarms() const { return alarms_.size(); }
    // F-BG-47 dependency closure (ANDROID-RUNTIME-06): the earliest mapped
    // virtual deadline (INT64_MAX when the table is empty) — the value the
    // drain uses as the alarm clock gate.
    int64_t next_alarm_ms() const;
    /// The frozen intent of a live record (0 when unknown) — the delivery
    /// law dispatches through the intent, never through the heap id.
    uint32_t live_intent_oid(uint32_t pi_oid) const;
    /// The AlarmManager.set* dispatch law (called from dispatch()).
    // F-BG-47-ALARM-MAP-1 (ANDROID-RUNTIME-06): the ONE trigger→virtual
    // mapping law, exposed as a pure function so the temporal contract is
    // testable with a controlled wall clock (tests/fbg47_alarm_virtual_time_test.cpp)
    // instead of being trapped inside the dispatch arm.
    // delay = trigger - primary, reconciled against the secondary clock
    // family when the primary reading would put the trigger outside
    // [now, now + horizon]; a trigger already past on both clocks answers 0
    // (fire at the next gate). The caller adds virtual_now.
    static int64_t alarm_delay_ms(int64_t trigger_ms, int64_t primary_now_ms,
                                  int64_t secondary_now_ms);
    static constexpr int64_t kAlarmHorizonMs = 1000LL * 60 * 60 * 24 * 100;  // 100d

    CallResult schedule_alarm_from_ctx(const CallContext& ctx);

private:
    // IntentSenderRecord cache: (kind|requestCode|intent-oid|flags) → record.
    std::map<std::string, Record> records_;
    // heap object id → record (identity lookups from cancel()).
    std::map<uint32_t, Record*> oid_index_;
    bool manifest_exact_alarm_capable_ = false;
    SendDispatcher send_dispatcher_;
    size_t sends_executed_ = 0;

    // ── F-BG-11 alarm table + clock providers ───────────────────────────
    std::vector<Alarm> alarms_;
    uint64_t alarm_seq_ = 0;
    ClockFn wall_now_ms_;
    ClockFn elapsed_now_ms_;
    ClockFn virtual_now_ms_;
    IdentityFn identity_provider_;
    std::function<void()> on_change_;

    CallResult factory(const CallContext& ctx, const std::string& kind);
    CallResult record_for(Record rec);
    CallResult send_pending(const CallContext& ctx);
};

}} // namespace miniandroid::framework

#endif // MINIANDROID_FRAMEWORK_PENDING_INTENT_SHADOW_H
