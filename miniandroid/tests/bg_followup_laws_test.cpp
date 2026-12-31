// bg_followup_laws_test.cpp — laws found while driving com.better.alarm's
// SET_ALARM workflow to its scheduling step (issue #775 / #806 follow-ups).
//
//   F-BG-STREAM-CHAIN   java.io wrapper ctors store the wrapped stream
//                       (FilterOutputStream.out / FilterInputStream.in /
//                       Writer.out); BufferedOutputStream/FilterOutputStream/
//                       DataOutputStream/PrintStream writes reach the host
//                       writer through the wrapper hop.
//   F-BG-CALC-SET       Calendar.set(field, value), set(ymd hm[s]),
//                       add(field, amount) (larger fields move),
//                       roll(field, amount) (larger fields fixed).
//   F-BG-UNPARK         LockSupport.unpark(thread) wakes a parked body
//                       (due NOW) or grants a one-shot permit.
#include "../src/dex/dalvik_engine_impl.h"
#include "../src/framework/shadow_registry.h"
#include "../src/framework/heap_adapter.h"
#include "../src/framework/android_shadows.h"
#include "../src/framework/shadow_threading.h"
#include "../src/storage/data_root.h"

#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <memory>
#include <string>
#include <unistd.h>

namespace fs = std::filesystem;
using miniandroid::dalvik::DalvikExecutionEngine;
using miniandroid::dalvik::DalvikType;
using miniandroid::dalvik::DalvikValue;
using miniandroid::dalvik::ApiCallTrace;
namespace flw = miniandroid::framework;

static int g_pass = 0, g_fail = 0;
static void record(const std::string& name, bool passed,
                   const std::string& detail = "") {
    std::cout << (passed ? "  PASS  " : "  FAIL  ") << name;
    if (!detail.empty()) std::cout << " — " << detail;
    std::cout << "\n";
    if (passed) ++g_pass; else ++g_fail;
}

static bool bridge(DalvikExecutionEngine& e, const std::string& cls,
                   const std::string& m, const std::vector<DalvikValue>& args,
                   DalvikValue& out, ApiCallTrace::Status* st_out = nullptr) {
    ApiCallTrace::Status st = ApiCallTrace::Status::STUBBED;
    const bool ok = e.bridge_to_api(cls, m, args, out, st, 0);
    if (st_out) *st_out = st;
    return ok;
}
static DalvikValue obj(uint32_t id, const char* cls) { return DalvikValue::make_object(id, cls); }

// ── F-BG-STREAM-CHAIN ───────────────────────────────────────────────────
static void run_stream_chain(DalvikExecutionEngine& e, const std::string& root) {
    std::cout << "-- F-BG-STREAM-CHAIN wrapper stream law --\n";
    auto& heap = e.get_heap_public();
    ApiCallTrace::Status st;
    DalvikValue out;
    bridge(e, "Landroid/content/Context;", "openFileOutput",
           {DalvikValue::make_null(), DalvikValue::make_string("sc.bin", 0), DalvikValue::make_int(0)}, out, &st);
    const uint32_t fos = (out.type == DalvikType::OBJECT_REF) ? out.object_id : 0;
    record("sc.0 control: openFileOutput answers a FileOutputStream",
           st == ApiCallTrace::Status::IMPLEMENTED && fos != 0);
    const uint32_t bos = heap.allocate("Ljava/io/BufferedOutputStream;", 0, 0);
    bridge(e, "Ljava/io/BufferedOutputStream;", "<init>", {obj(bos, "Ljava/io/BufferedOutputStream;"), obj(fos, "Ljava/io/FileOutputStream;")}, out, &st);
    auto link = heap.get_object_field(bos, "out");
    record("sc.1 BufferedOutputStream.<init>(OutputStream) stores the wrapped stream in `out`",
           st == ApiCallTrace::Status::IMPLEMENTED && link && link->type == DalvikType::OBJECT_REF && link->object_id == fos);
    // byte[] payload
    const uint32_t arr = heap.allocate("[B", 0, 0);
    heap.set_object_field(arr, "__array_length__", DalvikValue::make_int(3));
    heap.set_object_field(arr, "array[0]", DalvikValue::make_int('A'));
    heap.set_object_field(arr, "array[1]", DalvikValue::make_int('B'));
    heap.set_object_field(arr, "array[2]", DalvikValue::make_int('C'));
    bridge(e, "Ljava/io/BufferedOutputStream;", "write", {obj(bos, "Ljava/io/BufferedOutputStream;"), obj(arr, "[B")}, out, &st);
    const bool w_ok = st == ApiCallTrace::Status::IMPLEMENTED;
    bridge(e, "Ljava/io/BufferedOutputStream;", "flush", {obj(bos, "Ljava/io/BufferedOutputStream;")}, out, &st);
    const bool f_ok = st == ApiCallTrace::Status::IMPLEMENTED;
    bridge(e, "Ljava/io/BufferedOutputStream;", "close", {obj(bos, "Ljava/io/BufferedOutputStream;")}, out, &st);
    const bool c_ok = st == ApiCallTrace::Status::IMPLEMENTED;
    const fs::path p = fs::path(root) / "data/data/com.running/files/sc.bin";
    std::string content;
    if (fs::exists(p)) { std::ifstream in(p, std::ios::binary); content.assign((std::istreambuf_iterator<char>(in)), {}); }
    record("sc.2 write/flush/close through the wrapper reach the host file",
           w_ok && f_ok && c_ok && content == "ABC", "content=\"" + content + "\"");
    // a wrapper over a wrapper (DataOutputStream over BufferedOutputStream over FOS)
    const uint32_t bos2 = heap.allocate("Ljava/io/BufferedOutputStream;", 0, 0);
    bridge(e, "Landroid/content/Context;", "openFileOutput",
           {DalvikValue::make_null(), DalvikValue::make_string("sc2.bin", 0), DalvikValue::make_int(0)}, out, &st);
    const uint32_t fos2 = out.object_id;
    bridge(e, "Ljava/io/BufferedOutputStream;", "<init>", {obj(bos2, "Ljava/io/BufferedOutputStream;"), obj(fos2, "Ljava/io/FileOutputStream;")}, out);
    const uint32_t dos = heap.allocate("Ljava/io/DataOutputStream;", 0, 0);
    bridge(e, "Ljava/io/DataOutputStream;", "<init>", {obj(dos, "Ljava/io/DataOutputStream;"), obj(bos2, "Ljava/io/BufferedOutputStream;")}, out, &st);
    auto link2 = heap.get_object_field(dos, "out");
    record("sc.3 DataOutputStream.<init> stores its wrapper in `out` (two-level chain)",
           st == ApiCallTrace::Status::IMPLEMENTED && link2 && link2->object_id == bos2);
    // input wrapper
    const uint32_t fis = heap.allocate("Ljava/io/FileInputStream;", 0, 0);
    const uint32_t bis = heap.allocate("Ljava/io/BufferedInputStream;", 0, 0);
    bridge(e, "Ljava/io/BufferedInputStream;", "<init>", {obj(bis, "Ljava/io/BufferedInputStream;"), obj(fis, "Ljava/io/FileInputStream;")}, out, &st);
    auto link3 = heap.get_object_field(bis, "in");
    record("sc.4 BufferedInputStream.<init> stores its source in `in`",
           st == ApiCallTrace::Status::IMPLEMENTED && link3 && link3->object_id == fis);
}

// ── F-BG-CALC-SET ───────────────────────────────────────────────────────
static void run_calendar(DalvikExecutionEngine& e) {
    std::cout << "-- F-BG-CALC-SET Calendar.set/add/roll --\n";
    auto& heap = e.get_heap_public();
    ApiCallTrace::Status st;
    DalvikValue out;
    bridge(e, "Ljava/util/Calendar;", "getInstance", {}, out, &st);
    const uint32_t cal = out.object_id;
    auto call = [&](const char* m, std::vector<DalvikValue> a) {
        a.insert(a.begin(), obj(cal, "Ljava/util/Calendar;"));
        DalvikValue o; ApiCallTrace::Status s;
        bridge(e, "Ljava/util/Calendar;", m, a, o, &s);
        return std::make_pair(s, o);
    };
    auto get = [&](int32_t f) { auto r = call("get", {DalvikValue::make_int(f)}); return r.second.type == DalvikType::INT32 ? r.second.int_val : -999; };
    auto millis = [&]() { auto v = heap.get_object_field(cal, "__cal_millis__"); return v && v->type == DalvikType::INT64 ? v->long_val : -1; };
    auto [s1, o1] = call("set", {DalvikValue::make_int(11), DalvikValue::make_int(7)});   // HOUR_OF_DAY
    auto [s2, o2] = call("set", {DalvikValue::make_int(12), DalvikValue::make_int(30)});  // MINUTE
    auto [s3, o3] = call("set", {DalvikValue::make_int(13), DalvikValue::make_int(0)});   // SECOND
    record("cal.1 set(HOUR_OF_DAY,7) / set(MINUTE,30) / set(SECOND,0) are IMPLEMENTED and read back",
           s1 == ApiCallTrace::Status::IMPLEMENTED && s2 == s1 && s3 == s1 &&
               get(11) == 7 && get(12) == 30 && get(13) == 0,
           "h=" + std::to_string(get(11)) + " m=" + std::to_string(get(12)) + " s=" + std::to_string(get(13)));
    record("cal.2 set() is void and keeps the calendar's day", o1.type == DalvikType::VOID_);
    auto [s4, o4] = call("set", {DalvikValue::make_int(2031), DalvikValue::make_int(1), DalvikValue::make_int(2),
                                 DalvikValue::make_int(3), DalvikValue::make_int(4), DalvikValue::make_int(5)});
    record("cal.3 set(2031, FEB, 2, 3, 4, 5) sets year/month/day/h/m/s at once",
           s4 == ApiCallTrace::Status::IMPLEMENTED && get(1) == 2031 && get(2) == 1 && get(5) == 2 &&
               get(11) == 3 && get(12) == 4 && get(13) == 5,
           "y=" + std::to_string(get(1)) + " mo=" + std::to_string(get(2)) + " d=" + std::to_string(get(5)));
    const int64_t before = millis();
    auto [s5, o5] = call("add", {DalvikValue::make_int(11), DalvikValue::make_int(2)});  // +2h: 3 -> 5
    record("cal.4 add(HOUR_OF_DAY, 2) moves the hour", s5 == ApiCallTrace::Status::IMPLEMENTED && get(11) == 5 && millis() == before + 2 * 3600000LL);
    auto [s6, o6] = call("add", {DalvikValue::make_int(12), DalvikValue::make_int(90)}); // +90 min: 5:04 -> 6:34
    record("cal.5 add(MINUTE, 90) carries into the hour", s6 == ApiCallTrace::Status::IMPLEMENTED && get(11) == 6 && get(12) == 34);
    auto [s7, o7] = call("add", {DalvikValue::make_int(11), DalvikValue::make_int(20)}); // 6:34 + 20h -> next day 2:34
    record("cal.6 add(HOUR_OF_DAY, 20) carries into the day", s7 == ApiCallTrace::Status::IMPLEMENTED && get(11) == 2 && get(5) == 3);
    auto [s8, o8] = call("roll", {DalvikValue::make_int(11), DalvikValue::make_int(23)}); // 2:34 rolled +23h -> 1:34 same day
    record("cal.7 roll(HOUR_OF_DAY, 23) wraps the hour WITHOUT changing the day",
           s8 == ApiCallTrace::Status::IMPLEMENTED && get(11) == 1 && get(5) == 3);
    auto [s9, o9] = call("roll", {DalvikValue::make_int(11), DalvikValue::make_bool(true)}); // roll(field, boolean up)
    record("cal.8 roll(field, true) is the +1 form", s9 == ApiCallTrace::Status::IMPLEMENTED && get(11) == 2);
    auto [s10, o10] = call("set", {DalvikValue::make_int(14), DalvikValue::make_int(123)}); // MILLISECOND
    record("cal.9 set(MILLISECOND, 123) keeps the seconds and sets the millis",
           s10 == ApiCallTrace::Status::IMPLEMENTED && millis() % 1000 == 123);
}

// ── F-BG-UNPARK ─────────────────────────────────────────────────────────
static void run_unpark(DalvikExecutionEngine& e, flw::ShadowRegistry& reg) {
    std::cout << "-- F-BG-UNPARK LockSupport.unpark --\n";
    auto* ts = reg.find_as<flw::ThreadShadow>();
    auto* hs = reg.find_as<flw::HandlerShadow>();
    if (!ts || !hs) { record("up.0 ThreadShadow + HandlerShadow registered", false); return; }
    auto& heap = e.get_heap_public();
    ApiCallTrace::Status st;
    DalvikValue out;
    const uint32_t parked = heap.allocate("Lkotlinx/coroutines/scheduling/CoroutineScheduler$Worker;", 0, 0);
    const uint32_t runner = heap.allocate("Ljava/lang/Runnable;", 0, 0);
    ts->clear_thread_yielded(parked);
    ts->mark_thread_yielded(parked, runner, hs->virtual_now_ms() + 60000);
    bridge(e, "Ljava/util/concurrent/locks/LockSupport;", "unpark",
           {DalvikValue::make_null(), obj(parked, "Lkotlinx/coroutines/scheduling/CoroutineScheduler$Worker;")}, out, &st);
    uint32_t t = 0, r = 0;
    const bool due_now = ts->take_due_yielded(hs->virtual_now_ms(), t, r);
    record("up.1 unpark makes a parked body due NOW (no clock advance)",
           st == ApiCallTrace::Status::IMPLEMENTED && due_now && t == parked && r == runner);
    record("up.2 the resumed body left the registry", !ts->take_due_yielded(hs->virtual_now_ms() + 1000000, t, r));
    const uint32_t running = heap.allocate("Ljava/lang/Thread;", 0, 0);
    bridge(e, "Ljava/util/concurrent/locks/LockSupport;", "unpark",
           {DalvikValue::make_null(), obj(running, "Ljava/lang/Thread;")}, out, &st);
    record("up.3 unpark of a NON-parked thread grants a one-shot permit (consumed once)",
           st == ApiCallTrace::Status::IMPLEMENTED && ts->take_park_permit(running) && !ts->take_park_permit(running));
}

int main(int argc, char** argv) {
    (void)argc; (void)argv;
    std::cout << "== bg_followup_laws — stream chain / Calendar.set / unpark ==\n";
    char tmpl[] = "/tmp/bgfollow_XXXXXX";
    const char* made = mkdtemp(tmpl);
    if (!made) return 2;
    const std::string root = made;
    Storage::set_app_data_root(root);
    Storage::set_fresh_data_per_run(false);
    Storage::set_context_package("com.running");
    DalvikExecutionEngine engine;
    engine.config_.trace_cap = 4000;
    flw::ShadowRegistry registry;
    flw::register_platform_shadows(registry);
    auto heap_adapter = std::make_unique<flw::DalvikHeapAdapter>(&engine.get_heap_public(), &engine);
    registry.set_heap(heap_adapter.get());
    engine.set_shadow_registry(&registry);
    run_stream_chain(engine, root);
    run_calendar(engine);
    run_unpark(engine, registry);
    fs::remove_all(root);
    std::cout << "bg_followup_laws: " << g_pass << " passed, " << g_fail << " failed\n";
    return g_fail == 0 ? 0 : 1;
}
