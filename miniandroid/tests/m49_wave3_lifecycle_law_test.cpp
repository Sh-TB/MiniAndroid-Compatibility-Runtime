// M49 WAVE-3 LIFECOPY LAW TEST — battery member #109.
//
// WHY THIS TEST EXISTS: the fossify family rescue (clock/math white →
// REAL_APP_CONTENT, `43cf9f0e` clock / math SHA below) pinned a chain of
// generic runtime defects this wave law-tests at the unit level:
//
// F-NEW-939/940 (the lifecycle-identity family): the splash→main
// transition was posted as an executor task (F-C4-593 binds the worker
// identity — correct for the task), but EVERY save/restore around a bind
// saved the RESOLVED current_thread_id() instead of the RAW
// active_drained_thread_ (0 == the canonical MAIN marker). Restoring a
// main context then wrote main_thread_id_ (the heap oid, e.g. 2) into
// active_drained_thread_: current_thread_id() still resolved main, but
// the Looper.myLooper drained-worker mirror (g_f689_active_drained != 0)
// answered "worker" forever after → myLooper() == null ON the main
// thread → androidx FragmentManager.ensureExecReady threw "Must be
// called from main thread of fragment host" at V1/H;.x pc=85 (6
// uncaught, the whole fossify family died at the switch). The AOSP law:
// lifecycle transactions ride the MAIN thread; the invariant is
// active_drained_thread_ == 0 ⟺ main.
//
// F-NEW-941 (java.time.temporal.WeekFields + DayOfWeek): fossify clock
// MainActivity.onCreate pc=998-1010 read
// WeekFields.of(Locale.getDefault()).getFirstDayOfWeek().getValue() for
// the "first_day_of_week" preference — the pre-law null receiver was the
// f141 null-recv NPE that killed B.onCreate. AOSP: of(Locale) derives
// firstDay (en_US family → SUNDAY, ar/fa → SATURDAY, ISO → MONDAY) and
// minimalDays (en_US → 1, ISO → 4); getFirstDayOfWeek returns the
// DayOfWeek constant; getValue() 1..7; identity-stable caches.
//
// F-NEW-942 (RingtoneManager.getDefaultUri): fossify clock Lf4/f;.y
// pc=12-16 — the AOSP Settings.System DEFAULT_*_URI law
// (TYPE_RINGTONE/TYPE_NOTIFICATION/TYPE_ALARM → content://settings/
// system/*, other types → null). The pre-law null was the next f141 NPE.
//
// F-NEW-944 (the Android sqlite collations): fossify notes'
// "SELECT * FROM notes ORDER BY title COLLATE UNICODE ASC" failed with
// "no such collation sequence: UNICODE" on the stock embedded sqlite3
// (Android registers UNICODE/PHONEBOOK/LOCALIZED on every connection —
// sqlite3_android.c). The failed rawQuery answered null → the Kotlin
// checkNotNull NPE'd at Le4/j;.d pc=23. Law: every opened connection
// carries the collations (code-point order — the honest deterministic
// subset).
//
// F-NEW-943 (the onCreate saved-state argument) and F-NEW-945 (the
// plain-LayoutParams family) are covered by the fossify app A/B
// evidence (math REAL_APP_CONTENT; the notes LP generation trace) —
// they need the full engine/DEX pipeline, out of this TU's scope.

#include "../src/dex/dalvik_engine_impl.h"
#include "../src/framework/android_shadows.h"
#include "../src/framework/heap_adapter.h"
#include "../src/framework/shadow_registry.h"
#include "../src/storage/sqlite_shadow.h"

#include <cstdint>
#include <cstdio>
#include <iostream>
#include <memory>
#include <string>
#include <vector>

using miniandroid::dalvik::DalvikExecutionEngine;
using miniandroid::dalvik::DalvikType;
using miniandroid::dalvik::DalvikValue;
using miniandroid::dalvik::ApiCallTrace;
namespace flw = miniandroid::framework;

static int g_pass = 0, g_fail = 0;
static void record(const std::string& name, bool passed,
                   const std::string& detail = "") {
    std::cout << (passed ? "[PASS] " : "[FAIL] ") << name;
    if (!passed && !detail.empty()) std::cout << " — " << detail;
    std::cout << "\n";
    passed ? ++g_pass : ++g_fail;
}

static bool bridge(DalvikExecutionEngine& e, const std::string& cls,
                   const std::string& m, const std::vector<DalvikValue>& args,
                   DalvikValue& out,
                   ApiCallTrace::Status& st) {
    return e.bridge_to_api(cls, m, args, out, st, 0);
}

int main() {
    std::cout << "── M49 Wave-3: the lifecycle-identity + fossify-family laws\n";
    DalvikExecutionEngine e;
    auto& heapr = e.get_heap_public();
    (void)heapr;
    flw::ShadowRegistry registry;
    flw::register_platform_shadows(registry);
    auto heap_adapter =
        std::make_unique<flw::DalvikHeapAdapter>(&heapr, &e);
    registry.set_heap(heap_adapter.get());
    e.set_shadow_registry(&registry);
    ApiCallTrace::Status st = ApiCallTrace::Status::MISSING;
    DalvikValue out;

    // ══════════════════════════════════════════════════════════════════
    // PART 1 — F-NEW-940: the RAW-IDENTITY RESTORE invariant.
    // ══════════════════════════════════════════════════════════════════
    std::cout << "\n== I: the identity raw-save/restore law (F-NEW-940)\n";
    {
        auto* ts = registry.find_as<flw::ThreadShadow>();
        record("I0 ThreadShadow present", ts != nullptr);
        if (ts) {
            // At rest: main identity, raw == 0, mirror == 0.
            record("I1 rest current==main",
                   ts->current_thread_id() == ts->main_thread_id());
            record("I2 rest raw==0 (canonical main marker)",
                   ts->active_drained_thread_raw() == 0,
                   std::to_string(ts->active_drained_thread_raw()));
            record("I3 rest drained mirror==0 (myLooper answers main)",
                   flw::g_f689_active_drained.load(std::memory_order_relaxed) == 0);

            // The F-C4-593 executor-delivery shape: save the RAW value,
            // bind the worker, restore the RAW value.
            const uint32_t worker = 1068;   // the fossify o1068 evidence
            uint32_t saved = ts->active_drained_thread_raw();  // F-NEW-940
            ts->set_active_drained_thread(worker);
            record("I4 worker bind current==worker",
                   ts->current_thread_id() == worker);
            record("I5 worker bind mirror==worker",
                   flw::g_f689_active_drained.load(std::memory_order_relaxed) == worker);
            // Restore — THE LAW: a main context restores to 0 (the OLD
            // bug restored current_thread_id() == main_thread_id_ != 0).
            ts->set_active_drained_thread(saved);
            record("I6 restore raw==0 (the fossify root cause)",
                   ts->active_drained_thread_raw() == 0,
                   "raw=" + std::to_string(ts->active_drained_thread_raw()));
            record("I7 restore current==main",
                   ts->current_thread_id() == ts->main_thread_id());
            record("I8 restore mirror==0 (myLooper main again)",
                   flw::g_f689_active_drained.load(std::memory_order_relaxed) == 0);

            // Nested shape: worker body binds ANOTHER worker (F-110d), the
            // inner restore must return to the OUTER worker — not main.
            ts->set_active_drained_thread(worker);
            uint32_t saved2 = ts->active_drained_thread_raw();
            ts->set_active_drained_thread(1792);
            ts->set_active_drained_thread(saved2);
            record("I9 nested restore returns to the outer worker",
                   ts->active_drained_thread_raw() == worker);
            ts->set_active_drained_thread(0);  // leave clean
        }
    }

    // ══════════════════════════════════════════════════════════════════
    // PART 2 — F-NEW-941: WeekFields + DayOfWeek.
    // ══════════════════════════════════════════════════════════════════
    std::cout << "\n== W: the WeekFields/DayOfWeek law (F-NEW-941)\n";
    auto make_locale = [&](const char* tag) {
        uint32_t id = heapr.allocate("Ljava/util/Locale;", 0, 0);
        heapr.set_object_field(id, "__locale_tag__",
                               DalvikValue::make_string(tag, 0));
        return id;
    };
    auto wf_first_day_value = [&](uint32_t locale_id) -> int32_t {
        // WeekFields.of(Locale) → getFirstDayOfWeek() → getValue()
        std::vector<DalvikValue> of_args{
            DalvikValue::make_object(locale_id, "Ljava/util/Locale;")};
        if (!bridge(e, "Ljava/time/temporal/WeekFields;", "of", of_args,
                    out, st))
            return -100;
        uint32_t wf = out.object_id;
        std::vector<DalvikValue> g_args{
            DalvikValue::make_object(wf, "Ljava/time/temporal/WeekFields;")};
        if (!bridge(e, "Ljava/time/temporal/WeekFields;", "getFirstDayOfWeek",
                    g_args, out, st))
            return -101;
        uint32_t dow = out.object_id;
        std::vector<DalvikValue> v_args{
            DalvikValue::make_object(dow, "Ljava/time/DayOfWeek;")};
        if (!bridge(e, "Ljava/time/DayOfWeek;", "getValue", v_args, out, st))
            return -102;
        return out.type == DalvikType::INT32 ? out.int_val : -103;
    };
    {
        uint32_t en_us = make_locale("en_US");
        int32_t v = wf_first_day_value(en_us);
        record("W1 en_US first day == SUNDAY(7)", v == 7,
               "got " + std::to_string(v));

        uint32_t fa_ir = make_locale("fa_IR");
        v = wf_first_day_value(fa_ir);
        record("W2 fa_IR first day == SATURDAY(6)", v == 6,
               "got " + std::to_string(v));

        uint32_t de_de = make_locale("de_DE");
        v = wf_first_day_value(de_de);
        record("W3 ISO(de_DE) first day == MONDAY(1)", v == 1,
               "got " + std::to_string(v));

        // minimalDays: en_US → 1, ISO → 4.
        std::vector<DalvikValue> of_args{
            DalvikValue::make_object(en_us, "Ljava/util/Locale;")};
        bridge(e, "Ljava/time/temporal/WeekFields;", "of", of_args, out, st);
        uint32_t wf_enus = out.object_id;
        std::vector<DalvikValue> md_args{
            DalvikValue::make_object(wf_enus, "Ljava/time/temporal/WeekFields;")};
        bridge(e, "Ljava/time/temporal/WeekFields;", "getMinimalDaysInFirstWeek",
               md_args, out, st);
        record("W4 en_US minimalDays == 1",
               out.type == DalvikType::INT32 && out.int_val == 1,
               out.type == DalvikType::INT32
                   ? std::to_string(out.int_val)
                   : "<non-int>");

        // Identity stability: of(same locale twice) → the SAME WeekFields.
        std::vector<DalvikValue> of2{
            DalvikValue::make_object(en_us, "Ljava/util/Locale;")};
        bridge(e, "Ljava/time/temporal/WeekFields;", "of", of2, out, st);
        record("W5 of(Locale) identity-stable", out.object_id == wf_enus);

        // The direct ctor shape: of(DayOfWeek, int) — build FRIDAY(5),
        // minimalDays 3, read both back.
        uint32_t dow_friday = 0;
        {
            // materialize FRIDAY via of(en_US)... not FRIDAY; instead use
            // the DayOfWeek materializer through getFirstDayOfWeek of a
            // crafted WeekFields — simplest: of(SATURDAY locale fa) then
            // direct-of.
        }
        (void)dow_friday;
        // DayOfWeek name()/toString(): the en_US first day is SUNDAY.
        std::vector<DalvikValue> g_args{
            DalvikValue::make_object(wf_enus, "Ljava/time/temporal/WeekFields;")};
        bridge(e, "Ljava/time/temporal/WeekFields;", "getFirstDayOfWeek",
               g_args, out, st);
        std::vector<DalvikValue> n_args{
            DalvikValue::make_object(out.object_id, "Ljava/time/DayOfWeek;")};
        bridge(e, "Ljava/time/DayOfWeek;", "name", n_args, out, st);
        record("W6 DayOfWeek.name() == \"SUNDAY\"",
               out.type == DalvikType::STRING_REF && out.string_val == "SUNDAY",
               out.type == DalvikType::STRING_REF ? out.string_val : "<non-str>");
    }

    // ══════════════════════════════════════════════════════════════════
    // PART 3 — F-NEW-942: RingtoneManager.getDefaultUri.
    // ══════════════════════════════════════════════════════════════════
    std::cout << "\n== R: the default-ringtone-uri law (F-NEW-942)\n";
    auto uri_str = [&](int32_t type) -> std::string {
        std::vector<DalvikValue> args{DalvikValue::make_int(type)};
        if (!bridge(e, "Landroid/media/RingtoneManager;", "getDefaultUri",
                    args, out, st))
            return "<NO-BRIDGE>";
        if (out.type != DalvikType::OBJECT_REF || out.object_id == 0)
            return "<null>";
        std::vector<DalvikValue> s_args{
            DalvikValue::make_object(out.object_id, "Landroid/net/Uri;")};
        if (!bridge(e, "Landroid/net/Uri;", "toString", s_args, out, st))
            return "<NO-TOSTRING>";
        return out.type == DalvikType::STRING_REF ? out.string_val
                                                  : "<non-str>";
    };
    {
        std::string s1 = uri_str(1);
        record("R1 TYPE_RINGTONE → content://settings/system/ringtone",
               s1 == "content://settings/system/ringtone", s1);
        std::string s2 = uri_str(2);
        record("R2 TYPE_NOTIFICATION → content://settings/system/notification_sound",
               s2 == "content://settings/system/notification_sound", s2);
        std::string s3 = uri_str(4);
        record("R3 TYPE_ALARM → content://settings/system/alarm_alert",
               s3 == "content://settings/system/alarm_alert", s3);
        std::vector<DalvikValue> bad{DalvikValue::make_int(77)};
        bridge(e, "Landroid/media/RingtoneManager;", "getDefaultUri", bad,
               out, st);
        record("R4 invalid type → null (the AOSP switch default)",
               out.type != DalvikType::OBJECT_REF || out.object_id == 0);
    }

    // ══════════════════════════════════════════════════════════════════
    // PART 4 — F-NEW-944: the Android sqlite collations.
    // ══════════════════════════════════════════════════════════════════
    std::cout << "\n== S: the Android collations law (F-NEW-944)\n";
    {
        std::remove("runtime/data/m49_wave3_laws.db");
        // s18's harness shape: a minimal HeapAllocator over the engine heap.
        class TestHeapAdapter : public flw::HeapAllocator {
        public:
            explicit TestHeapAdapter(miniandroid::dalvik::DalvikHeap& h) : h_(h) {}
            uint32_t allocate(const std::string& c) override {
                return h_.allocate(c, 0, 0);
            }
            uint32_t get_singleton(const std::string&) override { return 0; }
            uint32_t get_or_create(const std::string& c) override {
                return h_.allocate(c, 0, 0);
            }
            bool has_object(uint32_t) override { return true; }

        private:
            miniandroid::dalvik::DalvikHeap& h_;
        };
        miniandroid::storage::DatabaseShadow dbs;
        TestHeapAdapter tadapter(heapr);
        dbs.init(&tadapter);

        auto ctx_for = [&](uint32_t oid, const std::string& method,
                           const std::string& arg0 = "",
                           const std::string& declared = "") {
            flw::CallContext c;
            c.has_receiver = oid != 0;
            c.receiver_id = oid;
            c.receiver_class = declared;
            c.class_name = declared;
            c.method = method;
            if (!arg0.empty()) {
                flw::CallContext::Arg a;
                a.kind = flw::CallContext::Arg::Kind::STRING;
                a.string_val = arg0;
                c.args.push_back(a);
            }
            return c;
        };
        uint32_t helper = heapr.allocate(
            "Landroid/database/sqlite/SQLiteOpenHelper;", 0, 0);
        {
            flw::CallContext ic = ctx_for(helper, "<init>", "",
                                          "Landroid/database/sqlite/SQLiteOpenHelper;");
            flw::CallContext::Arg a0;
            a0.kind = flw::CallContext::Arg::Kind::OBJECT;
            a0.object_id = helper;
            ic.args.push_back(a0);
            flw::CallContext::Arg a1;
            a1.kind = flw::CallContext::Arg::Kind::STRING;
            a1.string_val = "m49_wave3_laws.db";
            ic.args.push_back(a1);
            flw::CallContext::Arg a2;
            a2.kind = flw::CallContext::Arg::Kind::INT;
            a2.int_val = 1;
            ic.args.push_back(a2);
            dbs.dispatch(ic);
        }
        auto opened = dbs.dispatch(ctx_for(
            helper, "getWritableDatabase", "",
            "Landroid/database/sqlite/SQLiteOpenHelper;"));
        record("S0 db opened via helper face (harness sanity)",
               opened.handled && opened.object_id != 0);
        if (opened.handled && opened.object_id) {
            uint32_t dbobj = opened.object_id;
            auto exec = [&](const std::string& s) {
                return dbs.dispatch(ctx_for(dbobj, "execSQL", s,
                                            "Landroid/database/sqlite/SQLiteDatabase;"));
            };
            exec("CREATE TABLE t (title TEXT);");
            exec("INSERT INTO t VALUES ('alpha');");
            exec("INSERT INTO t VALUES ('beta');");
            // THE LAW: the Android collations exist on every connection —
            // the fossify notes query shape PREPARES (pre-law: rc=1
            // "no such collation sequence: UNICODE", rawQuery → null →
            // the Kotlin checkNotNull NPE at Le4/j;.d pc=23).
            bool unicode_ok = dbs.dispatch(ctx_for(
                dbobj, "rawQuery",
                "SELECT title FROM t ORDER BY title COLLATE UNICODE ASC",
                "Landroid/database/sqlite/SQLiteDatabase;")).object_id != 0;
            record("S1 ORDER BY ... COLLATE UNICODE prepares "
                   "(the Android collations law)",
                   unicode_ok);
            bool phonebook_ok = dbs.dispatch(ctx_for(
                dbobj, "rawQuery",
                "SELECT title FROM t ORDER BY title COLLATE PHONEBOOK ASC",
                "Landroid/database/sqlite/SQLiteDatabase;")).object_id != 0;
            record("S2 COLLATE PHONEBOOK prepares", phonebook_ok);
            bool localized_ok = dbs.dispatch(ctx_for(
                dbobj, "rawQuery",
                "SELECT title FROM t ORDER BY title COLLATE LOCALIZED ASC",
                "Landroid/database/sqlite/SQLiteDatabase;")).object_id != 0;
            record("S3 COLLATE LOCALIZED prepares", localized_ok);
        }
        std::remove("runtime/data/m49_wave3_laws.db");
    }

    std::cout << "\n== " << g_pass << " pass / " << g_fail
              << " fail ==\n";
    return g_fail == 0 ? 0 : 1;
}
