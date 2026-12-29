// M3 F-018 ROOT FIX — android.app intent-sender + alarm scheduling family.
// See pending_intent_shadow.h for the AOSP law mapping and the root-gap
// evidence chain.
#include "pending_intent_shadow.h"
#include "shadow_registry.h"  // S13 split: registry_->find_as (direct, was carrier)
#include "shadow_allocator.h"  // S13 split: heap_-> field/element access

#include "../diagnostics/file_io_trace.h"
#include "../dex/dalvik_engine_types.h"  // F-BG-11: DalvikType for the arg law

#include <iostream>
// S14 G4 (IWYU): direct narrow shadow includes — was transitive via carriers
#include "shadow_activity.h"

namespace miniandroid { namespace framework {

CallResult PendingIntentShadow::record_for(Record rec) {
    if (!heap_) return CallResult::not_handled();
    const std::string key = rec.kind + "|" + std::to_string(rec.request_code) +
                            "|" + std::to_string(rec.intent_oid) +
                            "|" + std::to_string(rec.flags);
    // AMS IntentSenderRecord caching law: equal key → SAME object.
    auto it = records_.find(key);
    if (it != records_.end() && heap_->has_object(it->second.object_id)) {
        return CallResult::handled_object(it->second.object_id,
                                          "Landroid/app/PendingIntent;");
    }
    // ── N-19 (issue #375 §11): FLAG_NO_CREATE HONESTY LAW (AOSP
    // PendingIntent.java: "Flag indicating that if the described
    // PendingIntent does not already exist, then simply return null
    // instead of creating it."). The old law fabricated a record for
    // every get*() call — FLAG_NO_CREATE semantics were ignored and
    // apps gating on a null return (alarm-cancel guards, polling
    // existence checks) took wrong branches. AOSP: no record + NO_CREATE
    // → null. Never a fabricated sender.
    static const int32_t kFlagNoCreate = 0x20000000;
    if (rec.flags & kFlagNoCreate) {
        std::cerr << "[PENDING-INTENT] NO_CREATE for unregistered "
                  << rec.kind << " rc=" << rec.request_code
                  << " -> null (AOSP law)" << std::endl;
        return CallResult::handled_null();
    }
    uint32_t obj = heap_->allocate("Landroid/app/PendingIntent;");
    rec.object_id = obj;
    // Mirror the record fields onto the object (identity evidence).
    int32_t kind_code = rec.kind == "BROADCAST" ? 1
                      : rec.kind == "ACTIVITY"  ? 2
                                                : 3;
    heap_->set_object_int_field(obj, "__pi_kind__", kind_code);
    heap_->set_object_int_field(obj, "__pi_request_code__", rec.request_code);
    heap_->set_object_int_field(obj, "__pi_intent_oid__",
                                (int32_t)rec.intent_oid);
    heap_->set_object_int_field(obj, "__pi_flags__", rec.flags);
    records_[key] = rec;
    oid_index_[obj] = &records_[key];
    std::cerr << "[PENDING-INTENT] record " << rec.kind
              << " rc=" << rec.request_code
              << " intent=" << rec.intent_oid
              << " flags=0x" << std::hex << rec.flags << std::dec
              << " -> obj=" << obj
              << " (AMS record law: non-null, identity cached)" << std::endl;
    return CallResult::handled_object(obj, "Landroid/app/PendingIntent;");
}

CallResult PendingIntentShadow::factory(const CallContext& ctx,
                                        const std::string& kind) {
    // get*(Context, int requestCode, Intent intent, int flags[, ...])
    int32_t request_code = ctx.arg_as_int(1, 0);
    uint32_t intent_oid = ctx.arg_as_object(2, 0);
    int32_t flags = ctx.arg_as_int(3, 0);
    Record rec;
    rec.kind = kind;
    rec.request_code = request_code;
    rec.intent_oid = intent_oid;
    rec.flags = flags;
    return record_for(rec);
}

CallResult PendingIntentShadow::send_pending(const CallContext& ctx) {
    // AOSP PendingIntent.send(Context, int, Intent[, ...]) — the record
    // identity is the RECEIVER (this); the fill-in Intent (arg 2 in the
    // 3-arg overload, absent in the 1-arg) is merged per the IMMUTABLE
    // law. Every branch is loud; a denial is a REAL CanceledException.
    auto it = oid_index_.find(ctx.receiver_id);
    if (it == oid_index_.end()) {
        // Unknown/unregistered sender — AOSP sendInner on a dead record:
        // CanceledException, never a silent void.
        miniandroid::diagnostics::FileIoTrace::instance().record(
            "PI-SEND", "unknown", false,
            "no live IntentSenderRecord — CanceledException",
            ctx.caller);
        return CallResult::handled_exception(
            "Landroid/app/PendingIntent$CanceledException;", "canceled");
    }
    Record* rec = it->second;
    if (rec->one_shot_canceled) {
        miniandroid::diagnostics::FileIoTrace::instance().record(
            "PI-SEND-CANCELED", rec->kind, false,
            "FLAG_ONE_SHOT record already sent — CanceledException "
            "(AOSP PendingIntentRecord.sendInner)",
            ctx.caller);
        std::cerr << "[PENDING-INTENT] send() on canceled ONE_SHOT record "
                  << rec->kind << " rc=" << rec->request_code
                  << " -> CanceledException" << std::endl;
        return CallResult::handled_exception(
            "Landroid/app/PendingIntent$CanceledException;", "canceled");
    }
    static const int32_t kFlagOneShot = 0x40000000;    // 1<<30 (AOSP)
    static const int32_t kFlagImmutable = 0x04000000;  // 1<<26 (AOSP)
    // fill-in Intent: send(Context, code, Intent) — arg 2 (may be null).
    uint32_t fillin_oid = ctx.arg_as_object(2, 0);
    if (fillin_oid != 0 && heap_) {
        if (rec->flags & kFlagImmutable) {
            // AOSP: "Flag indicating that the created PendingIntent should
            // be immutable... the fill-in Intent supplied to send() is
            // IGNORED." Loud evidence row, frozen intent untouched.
            miniandroid::diagnostics::FileIoTrace::instance().record(
                "PI-SEND-FILLIN", rec->kind, true,
                "FLAG_IMMUTABLE — fill-in intent IGNORED (AOSP law)",
                ctx.caller);
            std::cerr << "[PENDING-INTENT] IMMUTABLE record ignores the "
                      << "fill-in intent (AOSP law)" << std::endl;
        } else {
            // Mutable record: the fill-in EXTRAS overwrite/insert onto the
            // frozen intent (AOSP PendingIntentRecord.sendInner merge);
            // loud row.
            auto* ish = registry_ ? registry_->find_as<IntentShadow>()
                                  : nullptr;
            auto frozen = ish ? ish->get_or_create_intent(rec->intent_oid)
                              : nullptr;
            auto fill = ish ? ish->get_or_create_intent(fillin_oid)
                            : nullptr;
            if (frozen && fill) {
                size_t c7_merged = 0;
                for (const auto& [k, v] : fill->extras_string) {
                    frozen->extras_string[k] = v; ++c7_merged;
                }
                for (const auto& [k, v] : fill->extras_int) {
                    frozen->extras_int[k] = v; ++c7_merged;
                }
                for (const auto& [k, v] : fill->extras_bool) {
                    frozen->extras_bool[k] = v; ++c7_merged;
                }
                miniandroid::diagnostics::FileIoTrace::instance().record(
                    "PI-SEND-FILLIN", rec->kind, true,
                    "mutable record — " + std::to_string(c7_merged) +
                        " fill-in extra(s) merged (AOSP sendInner law)",
                    ctx.caller);
            }
        }
    }
    if (!send_dispatcher_) {
        // No dispatcher wired (no-store / pre-wiring shapes): the LOUD
        // documented boundary — never a silent null, never a fabricated
        // delivery.
        std::cerr << "[PENDING-INTENT][BOUNDARY] send() recorded; no "
                  << "dispatch channel wired (documented boundary)"
                  << std::endl;
        miniandroid::diagnostics::FileIoTrace::instance().record(
            "PI-SEND", rec->kind, false,
            "no send dispatcher wired (documented boundary)", ctx.caller);
        return CallResult::handled_void();
    }
    std::string c7_err;
    const bool c7_ok =
        send_dispatcher_(rec->kind, rec->intent_oid, c7_err);
    if (!c7_ok) {
        miniandroid::diagnostics::FileIoTrace::instance().record(
            "PI-SEND", rec->kind, false,
            "dispatch refused: " + c7_err, ctx.caller);
        std::cerr << "[PENDING-INTENT] send() dispatch refused: " << c7_err
                  << std::endl;
        return CallResult::handled_void();
    }
    ++sends_executed_;
    miniandroid::diagnostics::FileIoTrace::instance().record(
        "PI-SEND", rec->kind, true,
        "dispatched through the component pipeline (kind=" + rec->kind +
            ")",
        ctx.caller);
    std::cerr << "[PENDING-INTENT] send() dispatched: " << rec->kind
              << " rc=" << rec->request_code
              << " intent=" << rec->intent_oid << std::endl;
    // AOSP FLAG_ONE_SHOT: after ONE successful send the record is
    // canceled — the NEXT send() throws CanceledException.
    if (rec->flags & kFlagOneShot) {
        rec->one_shot_canceled = true;
        std::cerr << "[PENDING-INTENT] ONE_SHOT record canceled after "
                  << "first send (AOSP law)" << std::endl;
    }
    return CallResult::handled_void();
}

// ── F-BG-11 (ANDROID-RUNTIME-04): the alarm table laws ──────────────────
// One alarm per SENDER (AOSP scheduling-replaces law, across types): the
// same sender can arrive as a NEW heap object after a relaunch, so the
// replace matches on the persisted identity string as well as the oid.
std::string PendingIntentShadow::identity_for(uint32_t pi_oid) const {
    if (pi_oid == 0) return std::string();
    auto it = oid_index_.find(pi_oid);
    if (it == oid_index_.end()) return std::string();
    const Record* r = it->second;
    std::string id = r->kind + "|rc" + std::to_string(r->request_code) +
                     "|f" + std::to_string(r->flags) + "|";
    id += identity_provider_ ? identity_provider_(r->intent_oid)
                             : std::string();
    return id;
}

// F-BG-47-ALARM-MAP-1 (ANDROID-RUNTIME-06): wall-clock trigger → virtual
// delay. Measured need (com.better.alarm): the app built its alarm Calendar
// from the HOST clock while AlarmManager compared against the anchored
// deterministic clock, so the raw difference (~6.3 years) exceeded the
// horizon and the alarm collapsed to delay=0 — due_virtual=0, i.e. an
// immediate fire. The clocks now agree (F-BG-47-WALLCLOCK-ONE-AUTHORITY-1);
// this function keeps the reconciliation law for apps that mix
// java.lang.System and android.os.SystemClock, and makes the contract
// directly testable.
int64_t PendingIntentShadow::alarm_delay_ms(int64_t trigger_ms,
                                           int64_t primary_now_ms,
                                           int64_t secondary_now_ms) {
    int64_t delay = trigger_ms - primary_now_ms;
    if (delay < 0 || delay > kAlarmHorizonMs) {
        // Clock-authority reconciliation: accept the interpretation that
        // puts the trigger in the future; a past-due trigger on BOTH clocks
        // fires at the next gate.
        const int64_t alt = trigger_ms - secondary_now_ms;
        delay = (alt >= 0 && alt <= kAlarmHorizonMs) ? alt : 0;
    }
    return delay;
}

void PendingIntentShadow::schedule_alarm(Alarm a) {
    if (a.identity.empty()) a.identity = identity_for(a.pi_oid);
    for (auto it = alarms_.begin(); it != alarms_.end();) {
        // AOSP: one alarm per SENDER — the same sender can arrive as a new
        // heap object after a relaunch, so match on identity as well.
        if (it->pi_oid == a.pi_oid ||
            (!a.identity.empty() && it->identity == a.identity))
            it = alarms_.erase(it);
        else
            ++it;
    }
    a.seq = alarm_seq_++;
    alarms_.push_back(a);
    if (on_change_) on_change_();
}

size_t PendingIntentShadow::cancel_alarms_for(uint32_t pi_oid) {
    const std::string id = identity_for(pi_oid);
    size_t n = 0;
    for (auto it = alarms_.begin(); it != alarms_.end();) {
        if (it->pi_oid == pi_oid || (!id.empty() && it->identity == id)) {
            it = alarms_.erase(it);
            ++n;
        } else {
            ++it;
        }
    }
    if (n > 0 && on_change_) on_change_();
    return n;
}

int64_t PendingIntentShadow::next_alarm_ms() const {
    int64_t next = INT64_MAX;
    for (const auto& a : alarms_)
        if (a.due_virtual_ms < next) next = a.due_virtual_ms;
    return next;
}

size_t PendingIntentShadow::pop_due_alarms(int64_t now_ms,
                                           std::vector<FiredAlarm>* out) {
    if (out == nullptr) return 0;
    static const int64_t kMaxPerPump = 64;
    size_t fired = 0;
    bool table_changed = false;  // one-shot row removed / repeating re-armed
    while (fired < static_cast<size_t>(kMaxPerPump)) {
        // Deterministic order: earliest due first, scheduling order breaks
        // ties (AOSP AlarmManagerService: delivery order by trigger time).
        long pick = -1;
        for (size_t i = 0; i < alarms_.size(); ++i) {
            if (alarms_[i].due_virtual_ms > now_ms) continue;
            if (pick < 0 ||
                alarms_[i].due_virtual_ms < alarms_[pick].due_virtual_ms ||
                (alarms_[i].due_virtual_ms == alarms_[pick].due_virtual_ms &&
                 alarms_[i].seq < alarms_[pick].seq))
                pick = static_cast<long>(i);
        }
        if (pick < 0) break;
        Alarm a = alarms_[pick];
        out->push_back({a.pi_oid, a.kind, a.request_code, a.intent_oid,
                        a.due_virtual_ms, a.interval_ms > 0});
        ++fired;
        if (a.interval_ms > 0) {
            // Repeating: self-advance past now (missed ticks coalesce into
            // this one delivery — AOSP law).
            int64_t next = a.due_virtual_ms;
            while (next <= now_ms) next += a.interval_ms;
            table_changed = true;
            alarms_[pick].due_virtual_ms = next;
        } else {
            alarms_.erase(alarms_.begin() + pick);
            table_changed = true;
        }
    }
    if (table_changed && on_change_) on_change_();
    return fired;
}

uint32_t PendingIntentShadow::live_intent_oid(uint32_t pi_oid) const {
    const Record* r = record_by_oid(pi_oid);
    return r ? r->intent_oid : 0;
}

CallResult PendingIntentShadow::schedule_alarm_from_ctx(const CallContext& ctx) {
    // AlarmManager.set*(int type, long triggerAtMillis[, long intervalMillis,]
    //                   PendingIntent operation) — AOSP AlarmManager.java.
    // set/setExact/setAndAllowWhileIdle/setExactAndAllowWhileIdle/setWindow:
    //   (type, trigger, pi); setRepeating/setInexactRepeating:
    //   (type, trigger, interval, pi).
    const std::string& m = ctx.method;
    const bool repeating = (m == "setRepeating" || m == "setInexactRepeating");
    const int32_t type = ctx.arg_as_int(0, 0);
    int64_t trigger = 0;
    if (ctx.args.size() > 1 &&
        (ctx.args[1].kind == CallContext::Arg::Kind::LONG ||
         ctx.args[1].kind == CallContext::Arg::Kind::INT))
        trigger = ctx.args[1].long_val;
    int64_t interval = 0;
    if (repeating && ctx.args.size() > 2 &&
        (ctx.args[2].kind == CallContext::Arg::Kind::LONG ||
         ctx.args[2].kind == CallContext::Arg::Kind::INT))
        interval = ctx.args[2].long_val;
    const uint32_t pi_oid = ctx.arg_as_object(repeating ? 3 : 2, 0);
    const Record* r = record_by_oid(pi_oid);
    if (pi_oid == 0 || r == nullptr) {
        std::cerr << "[ALARM-MANAGER][BOUNDARY] " << m
                  << " with no live PendingIntent record (arg index "
                  << (repeating ? 3 : 2) << ") — recorded, not armed"
                  << std::endl;
        return CallResult::handled_void();
    }
    if (!has_now_providers()) {
        // No clocks wired (pre-wiring shapes): the LOUD documented boundary.
        std::cerr << "[ALARM-MANAGER][BOUNDARY] " << m
                  << " recorded (no clock providers — alarms do not fire; "
                  << "documented boundary)" << std::endl;
        return CallResult::handled_void();
    }
    // F-BG-47-ALARM-MAP-1: the horizon now lives on the class
    //     (PendingIntentShadow::kAlarmHorizonMs) so the law is testable.
    // Trigger-clock law: ELAPSED_REALTIME(+WAKEUP) = type 0/1 (elapsed
    // since boot); RTC(+WAKEUP) = type 2/3 (wall clock). Both map onto the
    // ONE deterministic virtual timeline.
    const bool elapsed_family = (type == 0 || type == 1);
    const int64_t wall_now = wall_now_ms_();
    const int64_t elapsed_now = elapsed_now_ms_();
    const int64_t primary = elapsed_family ? elapsed_now : wall_now;
    const int64_t secondary = elapsed_family ? wall_now : elapsed_now;
    const int64_t delay = alarm_delay_ms(trigger, primary, secondary);
    Alarm a;
    a.pi_oid = pi_oid;
    a.kind = r->kind;
    a.request_code = r->request_code;
    a.intent_oid = r->intent_oid;
    a.type = type;
    a.trigger_ms = trigger;
    a.due_virtual_ms = virtual_now_ms_() + delay;
    a.interval_ms = repeating ? (interval > 0 ? interval : 0) : 0;
    a.pi_flags = r->flags;
    schedule_alarm(std::move(a));
    std::cerr << "[ALARM-MANAGER] " << m << " armed kind=" << r->kind
              << " rc=" << r->request_code << " type=" << type
              << " trigger=" << trigger
              << " delay=" << delay << "ms"
              << " interval=" << interval << "ms"
              << " (one-sender identity law)" << std::endl;
    return CallResult::handled_void();
}

CallResult PendingIntentShadow::dispatch(const CallContext& ctx) {
    const std::string& cls = ctx.class_name;
    const std::string& m = ctx.method;
    if (!handles_class(cls)) return CallResult::not_handled();

    // ── PendingIntent static factories — AMS getIntentSender law ────────
    if (cls == "Landroid/app/PendingIntent;") {
        if (m == "getBroadcast")
            return factory(ctx, "BROADCAST");
        if (m == "getActivity")
            return factory(ctx, "ACTIVITY");
        if (m == "getService" || m == "getForegroundService")
            return factory(ctx, "SERVICE");
        if (m == "getActivities")
            return factory(ctx, "ACTIVITY");
        if (m == "send") {
            // CODER7 WAVE-8 L2: the REAL send() law — the record pipeline
            // (ONE_SHOT / IMMUTABLE / CanceledException) + the wired
            // dispatcher that routes the frozen intent through the SAME
            // gated broadcast/service/activity pipeline the app-context
            // calls use. Unwired channel stays a LOUD documented boundary.
            return send_pending(ctx);
        }
        if (m == "cancel") {
            // AOSP PendingIntent.cancel(): the record is removed — a
            // subsequent send() throws CanceledException (dead record).
            if (heap_) {
                auto it = oid_index_.find(ctx.receiver_id);
                if (it != oid_index_.end()) {
                    records_.erase(it->second->kind + "|" +
                                   std::to_string(it->second->request_code) +
                                   "|" +
                                   std::to_string(it->second->intent_oid) +
                                   "|" +
                                   std::to_string(it->second->flags));
                    oid_index_.erase(it);
                }
            }
            std::cerr << "[PENDING-INTENT] cancel() record removed "
                      << "(AOSP law)" << std::endl;
            return CallResult::handled_void();
        }
        return CallResult::not_handled();
    }

    // ── AlarmManager family ─────────────────────────────────────────────
    if (cls == "Landroid/app/AlarmManager;") {
        if (m == "canScheduleExactAlarms") {
            // AOSP API 31+ law derived from the RUNNING APK's manifest
            // (USE_EXACT_ALARM auto-grant / SCHEDULE_EXACT_ALARM grant).
            // MiniAndroid INSTALL-TIME GRANT identity: declared ⇒ granted.
            bool capable = manifest_exact_alarm_capable_;
            std::cerr << "[ALARM-MANAGER] canScheduleExactAlarms -> "
                      << (capable ? "true" : "false")
                      << " (manifest-derived law)" << std::endl;
            return CallResult::handled_bool(capable);
        }
        if (m == "cancel") {
            // CANCEL LAW: remove the matching record AND every armed alarm
            // of that sender (unknown senders ignored). Void, no exception.
            uint32_t pi_oid = ctx.arg_as_object(0, 0);
            // F-BG-11: the alarm-table half of the cancel law — identity
            // reconciled (a post-relaunch cancel must kill the RESTORED
            // alarm even though the sender is a new heap object). Runs
            // BEFORE the record erase: identity_for needs the live record.
            const size_t c7_cancelled = cancel_alarms_for(pi_oid);
            if (c7_cancelled > 0)
                std::cerr << "[ALARM-MANAGER] cancel removed "
                          << c7_cancelled << " armed alarm(s) (AOSP law)"
                          << std::endl;
            auto it = oid_index_.find(pi_oid);
            if (it != oid_index_.end()) {
                std::cerr << "[ALARM-MANAGER] cancel pi=" << pi_oid
                          << " kind=" << it->second->kind
                          << " rc=" << it->second->request_code
                          << " (record law)" << std::endl;
                records_.erase(it->second->kind + "|" +
                               std::to_string(it->second->request_code) + "|" +
                               std::to_string(it->second->intent_oid) + "|" +
                               std::to_string(it->second->flags));
                oid_index_.erase(it);
            } else {
                std::cerr << "[ALARM-MANAGER] cancel pi=" << pi_oid
                          << " (unknown sender ignored — AOSP law)"
                          << std::endl;
            }
            return CallResult::handled_void();
        }
        if (m.rfind("set", 0) == 0) {
            // F-BG-11 (ANDROID-RUNTIME-04): set/setExact/setAndAllowWhileIdle/
            // setExactAndAllowWhileIdle/setRepeating/setInexactRepeating/
            // setWindow arm the alarm on the virtual timeline (the engine
            // pumps due alarms through the gated send pipeline). An unwired
            // pre-wiring shape stays a LOUD documented boundary.
            return schedule_alarm_from_ctx(ctx);
        }
        return CallResult::not_handled();
    }

    return CallResult::not_handled();
}

}} // namespace miniandroid::framework
