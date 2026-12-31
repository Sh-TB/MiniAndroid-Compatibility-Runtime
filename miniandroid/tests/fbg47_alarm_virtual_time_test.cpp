// F-BG-47 (ANDROID-RUNTIME-06) — AlarmManager temporal contract, deterministic.
//
// Pins the laws F-BG-47 delivers, with NO sleeps and NO host clock:
//   A  future alarm          — nothing before the deadline, alarm stays pending
//   B  one unit before       — no delivery
//   C  exact deadline        — exactly one delivery
//   D  after the deadline    — no duplicate delivery
//   E  multiple alarms       — trigger-time order, seq tie-break
//   F  cancellation          — a cancelled alarm never fires
//   G  replacement           — one alarm per sender identity
//   H  edge cases            — past/zero/equal deadlines, horizon overflow,
//                              clock-family reconciliation, repeating re-arm
// plus the mapping law itself (alarm_delay_ms): delay = trigger - primary.
//
// The APK-level end-to-end proof (real AlarmsReceiver at the mapped virtual
// deadline) lives in background_runtime/F_BG_47_EVIDENCE/.

#include <framework/pending_intent_shadow.h>

#include <cstdint>
#include <cstdio>
#include <string>
#include <vector>

using miniandroid::framework::PendingIntentShadow;

namespace {

int g_fail = 0;
int g_pass = 0;

// Earliest mapped deadline in the table (INT64_MAX when empty), computed
// from the public alarm table: the contract needs no production accessor.
int64_t next_due(const PendingIntentShadow& p) {
    int64_t next = INT64_MAX;
    for (const auto& a : p.alarms())
        if (a.due_virtual_ms < next) next = a.due_virtual_ms;
    return next;
}

void check(bool ok, const std::string& what) {
    if (ok) {
        ++g_pass;
    } else {
        ++g_fail;
        std::printf("FAIL: %s\n", what.c_str());
    }
}

PendingIntentShadow::Alarm mk_alarm(uint32_t pi, const std::string& identity,
                                    int64_t due_virtual, int64_t interval = 0) {
    PendingIntentShadow::Alarm a;
    a.pi_oid = pi;
    a.kind = "BROADCAST";
    a.request_code = static_cast<int32_t>(pi);
    a.intent_oid = 1000 + pi;
    a.type = 0;  // RTC_WAKEUP
    a.trigger_ms = due_virtual;  // absolute wall request (unused by the table)
    a.due_virtual_ms = due_virtual;
    a.interval_ms = interval;
    a.pi_flags = 0;
    a.identity = identity;
    return a;
}

// ── mapping law ─────────────────────────────────────────────────────────
void test_mapping_law() {
    const int64_t wall_now = 1600000000000LL;   // the anchored clock
    const int64_t elapsed_now = 5000LL;         // the elapsed family

    check(PendingIntentShadow::alarm_delay_ms(wall_now + 19995, wall_now,
                                              elapsed_now) == 19995,
          "A/map: future RTC trigger -> 19995ms delay");
    check(PendingIntentShadow::alarm_delay_ms(wall_now - 1, wall_now,
                                              elapsed_now) == 0,
          "H/map: past trigger on both clocks -> 0 (fire at next gate)");
    check(PendingIntentShadow::alarm_delay_ms(wall_now, wall_now, elapsed_now) == 0,
          "H/map: equal trigger/now -> 0");
    // Horizon: a trigger 200 days out on the primary clock is rejected, then
    // accepted through the secondary (elapsed) family reading.
    const int64_t far = wall_now + 200LL * 24 * 3600 * 1000;
    check(PendingIntentShadow::alarm_delay_ms(far, wall_now, far - 1234) == 1234,
          "H/map: beyond-horizon primary reconciles on the secondary clock");
    // Both families beyond the horizon -> clamp to 0 (never fabricate).
    check(PendingIntentShadow::alarm_delay_ms(far, wall_now, elapsed_now) == 0,
          "H/map: beyond horizon on both clocks -> 0");
    // The horizon itself is accepted (boundary, inclusive).
    check(PendingIntentShadow::alarm_delay_ms(
              wall_now + PendingIntentShadow::kAlarmHorizonMs, wall_now,
              elapsed_now) == PendingIntentShadow::kAlarmHorizonMs,
          "H/map: horizon boundary accepted");
}

// ── A/B/C/D — one-shot lifecycle around the deadline ────────────────────
void test_one_shot_lifecycle() {
    PendingIntentShadow p;
    const int64_t due = 19995;
    p.schedule_alarm(mk_alarm(1, "BROADCAST|rc1|A", due));

    std::vector<PendingIntentShadow::FiredAlarm> fired;

    // A: virtual time 0 — nothing fires, the alarm is still pending.
    check(p.pop_due_alarms(0, &fired) == 0, "A: no delivery at t=0");
    check(p.live_alarms() == 1, "A: alarm still pending");
    check(next_due(p) == due, "A: next_alarm_ms == mapped deadline");

    // B: one unit before the deadline.
    fired.clear();
    check(p.pop_due_alarms(due - 1, &fired) == 0, "B: no delivery at due-1");

    // C: exactly at the deadline — exactly one delivery, correct stamp.
    fired.clear();
    const int64_t due_at_delivery = next_due(p);
    check(p.pop_due_alarms(due, &fired) == 1, "C: exactly one delivery at due");
    check(due_at_delivery == due,
          "C: the delivered alarm sat at the mapped deadline");
    check(!fired.empty() && fired[0].kind == "BROADCAST" &&
              fired[0].request_code == 1,
          "C: fired row carries kind + request code");

    // D: after the deadline — a one-shot must not re-deliver.
    fired.clear();
    check(p.pop_due_alarms(due + 5000, &fired) == 0,
          "D: no duplicate delivery after the deadline");
    check(p.live_alarms() == 0, "D: one-shot consumed");
}

// ── E — multiple alarms, ordering ───────────────────────────────────────
void test_ordering() {
    PendingIntentShadow p;
    p.schedule_alarm(mk_alarm(1, "BROADCAST|rc1|A", 3000));
    p.schedule_alarm(mk_alarm(2, "BROADCAST|rc2|B", 1000));
    p.schedule_alarm(mk_alarm(3, "BROADCAST|rc3|C", 2000));

    check(next_due(p) == 1000, "E: earliest deadline is the next gate");
    std::vector<PendingIntentShadow::FiredAlarm> fired;
    check(p.pop_due_alarms(1500, &fired) == 1 && fired[0].request_code == 2,
          "E: only the 1000ms alarm is due at 1500");
    check(next_due(p) == 2000, "E: gate advances to 2000");
    fired.clear();
    check(p.pop_due_alarms(3000, &fired) == 2, "E: two alarms due at 3000");
    check(fired.size() == 2 && fired[0].request_code == 3 &&
              fired[1].request_code == 1,
          "E: trigger-time order (2000 then 3000)");
    check(p.live_alarms() == 0, "E: all one-shots consumed");

    // Equal deadlines: scheduling order (seq) breaks the tie.
    PendingIntentShadow q;
    q.schedule_alarm(mk_alarm(7, "BROADCAST|rc7|X", 4000));
    q.schedule_alarm(mk_alarm(8, "BROADCAST|rc8|Y", 4000));
    std::vector<PendingIntentShadow::FiredAlarm> eq;
    check(q.pop_due_alarms(4000, &eq) == 2, "H: both equal-deadline alarms due");
    check(eq.size() == 2 && eq[0].request_code == 7 && eq[1].request_code == 8,
          "H: equal deadlines keep scheduling order");
}

// ── F — cancellation ────────────────────────────────────────────────────
void test_cancel() {
    PendingIntentShadow p;
    p.schedule_alarm(mk_alarm(1, "BROADCAST|rc1|A", 5000));
    p.schedule_alarm(mk_alarm(2, "BROADCAST|rc2|B", 8000));
    check(p.cancel_alarms_for(1) == 1, "F: cancel removes the armed alarm");
    check(p.live_alarms() == 1, "F: the unrelated alarm survives");
    std::vector<PendingIntentShadow::FiredAlarm> fired;
    check(p.pop_due_alarms(10000, &fired) == 1 && fired[0].request_code == 2,
          "F: only the surviving alarm fires past both deadlines");
    check(p.cancel_alarms_for(2) == 0, "F: cancelling an already-fired alarm is a no-op");
}

// ── G — replacement ─────────────────────────────────────────────────────
void test_replacement() {
    PendingIntentShadow p;
    p.schedule_alarm(mk_alarm(1, "BROADCAST|rc1|SAME", 5000));
    p.schedule_alarm(mk_alarm(1, "BROADCAST|rc1|SAME", 9000));
    check(p.live_alarms() == 1, "G: re-arming the same sender replaces, never appends");
    check(next_due(p) == 9000, "G: the replacement deadline wins");
    std::vector<PendingIntentShadow::FiredAlarm> fired;
    check(p.pop_due_alarms(5000, &fired) == 0,
          "G: the replaced (earlier) deadline does not fire");
    fired.clear();
    check(p.pop_due_alarms(9000, &fired) == 1,
          "G: only the replacement fires");

    // A different sender identity is a different alarm.
    PendingIntentShadow q;
    q.schedule_alarm(mk_alarm(1, "BROADCAST|rc1|A", 1000));
    q.schedule_alarm(mk_alarm(2, "BROADCAST|rc2|B", 1000));
    check(q.live_alarms() == 2, "G: distinct identities coexist");
}

// ── H — repeating ───────────────────────────────────────────────────────
void test_repeating() {
    PendingIntentShadow p;
    p.schedule_alarm(mk_alarm(1, "BROADCAST|rc1|R", 2000, /*interval=*/1000));
    std::vector<PendingIntentShadow::FiredAlarm> fired;
    check(p.pop_due_alarms(1999, &fired) == 0, "H/rep: not before the first tick");
    fired.clear();
    check(p.pop_due_alarms(2000, &fired) == 1,
          "H/rep: first tick fires");
    check(p.live_alarms() == 1, "H/rep: repeating alarm stays armed");
    check(next_due(p) == 3000, "H/rep: re-armed at the next interval");
    fired.clear();
    check(p.pop_due_alarms(2500, &fired) == 0, "H/rep: no early second tick");
    fired.clear();
    check(p.pop_due_alarms(3000, &fired) == 1, "H/rep: second tick at 3000");
    // Missed intervals coalesce into one delivery (AOSP law).
    fired.clear();
    check(p.pop_due_alarms(9000, &fired) == 1, "H/rep: missed ticks coalesce");
    check(next_due(p) == 10000, "H/rep: gate lands past the coalesced tick");
}

}  // namespace

int main() {
    test_mapping_law();
    test_one_shot_lifecycle();
    test_ordering();
    test_cancel();
    test_replacement();
    test_repeating();
    std::printf("F-BG-47 alarm temporal contract: %d passed, %d failed\n",
                g_pass, g_fail);
    return g_fail == 0 ? 0 : 1;
}
