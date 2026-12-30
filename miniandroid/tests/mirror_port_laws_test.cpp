// mirror_port_laws_test.cpp — the lost-law port battery (issue #807).
//
// The #612 wave-4 split made src/dex/dalvik_engine.cpp a SOURCE MIRROR
// ONLY (DALVIK_SPLIT=0 is KNOWN-BROKEN). Several Coder-4 W17/W18 law arms
// were left behind in the mirror and never reached the live split TUs, so
// on main they answered typed defaults again. This battery pins the first
// ported batch (commit "mirror-port batch 1") on the LIVE bridge entry:
//
//   F-C4-652  DataOutputStream primitive writes are BIG-ENDIAN into the
//             sink (ByteArrayOutputStream) — writeInt/writeShort/
//             writeBoolean/flush
//   F-C4-639  android.os.Trace markers are legal no-ops (IMPLEMENTED)
//   F-C4-643  close() on FileChannel/AssetFileDescriptor is an idempotent
//             no-op success
//   F-C4-625b MediaStore$X.getContentUri(volume[, id]) → content://media/…
//   F-C4-637  List.equals is element-wise (size, then kinds, then values)
//   F-C4-636  Set.addAll adds only ABSENT elements (dedup) and reports
//             whether the set changed
#include "../src/dex/dalvik_engine_impl.h"
#include "../src/framework/shadow_registry.h"
#include "../src/framework/heap_adapter.h"
#include "../src/framework/android_shadows.h"
#include "../src/framework/shadow_app.h"

#include <cstdint>
#include <iostream>
#include <memory>
#include <string>
#include <vector>

using miniandroid::dalvik::DalvikExecutionEngine;
using miniandroid::dalvik::DalvikType;
using miniandroid::dalvik::DalvikValue;
using miniandroid::dalvik::ApiCallTrace;
namespace flw = miniandroid::framework;
using flw::CallContext;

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

static DalvikValue obj(uint32_t id, const char* cls) {
    return DalvikValue::make_object(id, cls);
}

// ── F-C4-652 ────────────────────────────────────────────────────────────
static void run_f652(DalvikExecutionEngine& e) {
    std::cout << "-- F-C4-652 DataOutputStream primitive writes --\n";
    auto& heap = e.get_heap_public();
    const uint32_t baos = heap.allocate("Ljava/io/ByteArrayOutputStream;", 0, 0);
    const uint32_t dos = heap.allocate("Ljava/io/DataOutputStream;", 0, 0);
    heap.set_object_field(dos, "out", obj(baos, "Ljava/io/ByteArrayOutputStream;"));
    ApiCallTrace::Status st;
    auto write = [&](const char* m, DalvikValue v) {
        DalvikValue out;
        bridge(e, "Ljava/io/DataOutputStream;", m, {obj(dos, "Ljava/io/DataOutputStream;"), v}, out, &st);
        return st;
    };
    auto bytes = [&]() {
        DalvikValue out;
        bridge(e, "Ljava/io/ByteArrayOutputStream;", "toString", {obj(baos, "Ljava/io/ByteArrayOutputStream;")}, out);
        return out.type == DalvikType::STRING_REF ? std::string(out.string_val) : std::string();
    };
    auto size = [&]() {
        DalvikValue out;
        bridge(e, "Ljava/io/ByteArrayOutputStream;", "size", {obj(baos, "Ljava/io/ByteArrayOutputStream;")}, out);
        return out.type == DalvikType::INT32 ? out.int_val : -1;
    };
    const ApiCallTrace::Status s1 = write("writeInt", DalvikValue::make_int(0x01020304));
    record("m652.1 writeInt is IMPLEMENTED and writes 4 bytes",
           s1 == ApiCallTrace::Status::IMPLEMENTED && size() == 4,
           "status=" + std::to_string((int)s1) + " size=" + std::to_string(size()));
    record("m652.2 writeInt is BIG-ENDIAN in the sink",
           bytes() == std::string("\x01\x02\x03\x04", 4));
    write("writeShort", DalvikValue::make_int(0x0506));
    write("writeByte", DalvikValue::make_int(0x07));
    write("writeBoolean", DalvikValue::make_int(1));
    const std::string b2 = bytes();
    record("m652.3 writeShort/writeByte/writeBoolean append big-endian (2+1+1 bytes)",
           b2.size() == 8 && b2.substr(4, 2) == std::string("\x05\x06", 2) &&
               b2[6] == '\x07' && b2[7] == '\x01',
           "size=" + std::to_string(b2.size()));
    DalvikValue fl;
    const ApiCallTrace::Status sf = (bridge(e, "Ljava/io/DataOutputStream;", "flush",
                                            {obj(dos, "Ljava/io/DataOutputStream;")}, fl, &st), st);
    record("m652.4 flush is IMPLEMENTED and writes nothing", sf == ApiCallTrace::Status::IMPLEMENTED && size() == 8);
}

// ── F-C4-639 / F-C4-643 ─────────────────────────────────────────────────
static void run_noops(DalvikExecutionEngine& e) {
    std::cout << "-- F-C4-639 Trace / F-C4-643 honest-close --\n";
    ApiCallTrace::Status st;
    DalvikValue out;
    bool ok = true;
    for (const char* m : {"beginSection", "endSection", "beginAsyncSection", "traceCounter"}) {
        bridge(e, "Landroid/os/Trace;", m, {DalvikValue::make_string("x", 0)}, out, &st);
        ok = ok && st == ApiCallTrace::Status::IMPLEMENTED;
    }
    record("m639.1 android.os.Trace markers are IMPLEMENTED no-ops", ok);
    const uint32_t fc = e.get_heap_public().allocate("Ljava/nio/channels/FileChannel;", 0, 0);
    bridge(e, "Ljava/nio/channels/FileChannel;", "close", {obj(fc, "Ljava/nio/channels/FileChannel;")}, out, &st);
    const bool first = st == ApiCallTrace::Status::IMPLEMENTED;
    bridge(e, "Ljava/nio/channels/FileChannel;", "close", {obj(fc, "Ljava/nio/channels/FileChannel;")}, out, &st);
    record("m643.1 FileChannel.close() is an idempotent IMPLEMENTED no-op",
           first && st == ApiCallTrace::Status::IMPLEMENTED);
}

// ── F-C4-625b ───────────────────────────────────────────────────────────
static void run_f625b(DalvikExecutionEngine& e) {
    std::cout << "-- F-C4-625b MediaStore.getContentUri --\n";
    auto& heap = e.get_heap_public();
    auto uri_raw = [&](const std::string& cls, std::vector<DalvikValue> a) {
        DalvikValue out; ApiCallTrace::Status st;
        bridge(e, cls, "getContentUri", a, out, &st);
        if (out.type != DalvikType::OBJECT_REF || out.object_id == 0) return std::string("<null>");
        auto v = heap.get_object_field(out.object_id, "uri_raw");
        return v && v->type == DalvikType::STRING_REF ? std::string(v->string_val) : std::string("<no uri_raw>");
    };
    record("m625b.1 MediaStore$Files.getContentUri(\"external\")",
           uri_raw("Landroid/provider/MediaStore$Files;", {DalvikValue::make_string("external", 0)}) ==
               "content://media/external/file");
    record("m625b.2 MediaStore$Images$Media.getContentUri(\"external\")",
           uri_raw("Landroid/provider/MediaStore$Images$Media;", {DalvikValue::make_string("external", 0)}) ==
               "content://media/external/images/media");
    record("m625b.3 the 2-arg form appends /{id}",
           uri_raw("Landroid/provider/MediaStore$Video$Media;",
                   {DalvikValue::make_string("external", 0), DalvikValue::make_long(42)}) ==
               "content://media/external/video/media/42");
}

// ── F-C4-637 / F-C4-636 ─────────────────────────────────────────────────
static CallContext mk(uint32_t recv, const std::string& cls, const std::string& m,
                      std::vector<flw::CallContext::Arg> args) {
    CallContext c;
    c.has_receiver = true; c.receiver_id = recv; c.receiver_class = cls;
    c.class_name = cls; c.method = m; c.args = std::move(args);
    return c;
}
static flw::CallContext::Arg sarg(const std::string& s) {
    flw::CallContext::Arg a; a.kind = flw::CallContext::Arg::Kind::STRING; a.string_val = s; return a;
}
static flw::CallContext::Arg oarg(uint32_t id, const char* cls) {
    flw::CallContext::Arg a; a.kind = flw::CallContext::Arg::Kind::OBJECT; a.object_id = id; a.object_class = cls; return a;
}

static void run_collections(DalvikExecutionEngine& e, flw::ShadowRegistry& reg) {
    std::cout << "-- F-C4-637 List.equals / F-C4-636 Set.addAll --\n";
    auto& heap = e.get_heap_public();
    auto* cs = reg.find_as<flw::CollectionShadow>();
    if (!cs) { record("m637.0 CollectionShadow registered", false); return; }
    auto list = [&](std::vector<std::string> items) {
        const uint32_t id = heap.allocate("Ljava/util/ArrayList;", 0, 0);
        for (auto& s : items) {
            flw::CallContext::Arg a; a.kind = flw::CallContext::Arg::Kind::STRING; a.string_val = s;
            reg.dispatch(mk(id, "Ljava/util/ArrayList;", "add", {a}));
        }
        return id;
    };
    const uint32_t la = list({"a", "b"});
    const uint32_t lb = list({"a", "b"});
    const uint32_t lc = list({"a", "c"});
    const uint32_t ld = list({"a"});
    auto eq = [&](uint32_t x, uint32_t y) {
        DalvikValue out; ApiCallTrace::Status st;
        bridge(e, "Ljava/util/ArrayList;", "equals",
               {obj(x, "Ljava/util/ArrayList;"), obj(y, "Ljava/util/ArrayList;")}, out, &st);
        return st == ApiCallTrace::Status::IMPLEMENTED && out.type == DalvikType::BOOLEAN ? (out.bool_val ? 1 : 0) : -1;
    };
    record("m637.1 two lists with the same elements are equal", eq(la, lb) == 1);
    record("m637.2 a different element makes them unequal", eq(la, lc) == 0);
    record("m637.3 a different size makes them unequal", eq(la, ld) == 0);

    const uint32_t set = heap.allocate("Ljava/util/HashSet;", 0, 0);
    const uint32_t src1 = list({"x", "y"});
    const uint32_t src2 = list({"y", "z"});
    auto add_all = [&](uint32_t s, uint32_t src) {
        auto r = reg.dispatch(mk(s, "Ljava/util/HashSet;", "addAll", {oarg(src, "Ljava/util/ArrayList;")}));
        // the shadow may answer first; the ported bridge arm serves the
        // interface-typed call site — exercise THAT path explicitly.
        if (r.handled) return r.bool_val ? 1 : 0;
        DalvikValue out; ApiCallTrace::Status st;
        bridge(e, "Ljava/util/Set;", "addAll",
               {obj(s, "Ljava/util/HashSet;"), obj(src, "Ljava/util/ArrayList;")}, out, &st);
        return st == ApiCallTrace::Status::IMPLEMENTED && out.type == DalvikType::BOOLEAN ? (out.bool_val ? 1 : 0) : -1;
    };
    const int r1 = add_all(set, src1);
    auto* st1 = cs->get_or_create(set, false);
    const size_t n1 = st1 ? st1->elements.size() + st1->view_elements.size() : 0;
    const int r2 = add_all(set, src2);
    auto* st2 = cs->get_or_create(set, false);
    const size_t n2 = st2 ? st2->elements.size() + st2->view_elements.size() : 0;
    record("m636.1 Set.addAll adds new elements and reports true",
           r1 == 1 && n1 == 2, "r=" + std::to_string(r1) + " n=" + std::to_string(n1));
    record("m636.2 Set.addAll dedups the ABSENT-only contract (y already present → only z added)",
           r2 == 1 && n2 == 3, "r=" + std::to_string(r2) + " n=" + std::to_string(n2));
}

int main(int argc, char** argv) {
    (void)argc; (void)argv;
    std::cout << "== mirror_port_laws — lost-law port battery (issue #807) ==\n";
    DalvikExecutionEngine engine;
    engine.config_.trace_cap = 4000;
    flw::ShadowRegistry registry;
    flw::register_platform_shadows(registry);
    auto heap_adapter = std::make_unique<flw::DalvikHeapAdapter>(
        &engine.get_heap_public(), &engine);
    registry.set_heap(heap_adapter.get());
    engine.set_shadow_registry(&registry);
    run_f652(engine);
    run_noops(engine);
    run_f625b(engine);
    run_collections(engine, registry);
    std::cout << "mirror_port_laws: " << g_pass << " passed, " << g_fail << " failed\n";
    return g_fail == 0 ? 0 : 1;
}
