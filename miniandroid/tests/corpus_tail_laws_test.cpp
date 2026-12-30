// corpus_tail_laws_test.cpp — tail-laws batch 2 (corpus register #808).
//
// Rows measured STUBBED on the 16-APK corpus whose typed default is a
// WRONG value (not a harmless void):
//
//   F-TAIL-FILE-EQ      java.io.File.equals(Object) is path equality
//                       (null / non-File → false); hashCode() is the
//                       path's Java string hash.        (markor ×8)
//   F-TAIL-CONFIG-COPY  Configuration.<init>(Configuration) copies every
//                       field of the source.            (fossifynotes 6,
//                       kiss 6, markor 7)
//   F-C4-637 gate       Collections$SingletonList.equals is the same
//                       element-wise List law.          (dooz ×1)
//   F-C4-639 gate       Trace.isEnabled() is IMPLEMENTED false.
//                                                     (fossifynotes 3, kiss 3)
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

static int g_pass = 0, g_fail = 0;
static void record(const std::string& name, bool passed,
                   const std::string& detail = "") {
    std::cout << (passed ? "  PASS  " : "  FAIL  ") << name;
    if (!detail.empty()) std::cout << " — " << detail;
    std::cout << "\n";
    if (passed) ++g_pass; else ++g_fail;
}

static ApiCallTrace::Status bridge(DalvikExecutionEngine& e, const std::string& cls,
                                   const std::string& m, const std::vector<DalvikValue>& args,
                                   DalvikValue& out) {
    ApiCallTrace::Status st = ApiCallTrace::Status::STUBBED;
    e.bridge_to_api(cls, m, args, out, st, 0);
    return st;
}
static DalvikValue obj(uint32_t id, const char* cls) { return DalvikValue::make_object(id, cls); }
static const ApiCallTrace::Status IMPL = ApiCallTrace::Status::IMPLEMENTED;

// ── F-TAIL-FILE-EQ ──────────────────────────────────────────────────────
static void run_file_equals(DalvikExecutionEngine& e) {
    std::cout << "-- F-TAIL-FILE-EQ java.io.File.equals / hashCode --\n";
    auto& heap = e.get_heap_public();
    const char* FC = "Ljava/io/File;";
    auto mkfile = [&](const std::string& path) {
        const uint32_t id = heap.allocate(FC, 0, 0);
        heap.set_object_field(id, "path", DalvikValue::make_string(path, 0));
        return id;
    };
    auto eq = [&](uint32_t a, DalvikValue other) {
        DalvikValue out;
        const auto st = bridge(e, FC, "equals", {obj(a, FC), other}, out);
        return st == IMPL && out.type == DalvikType::BOOLEAN ? (out.bool_val ? 1 : 0) : -1;
    };
    const uint32_t a = mkfile("/storage/emulated/0/Documents/markor");
    const uint32_t b = mkfile("/storage/emulated/0/Documents/markor");
    const uint32_t c = mkfile("/storage/emulated/0/Documents");
    const uint32_t not_a_file = heap.allocate("Ljava/lang/String;", 0, 0);
    heap.set_object_field(not_a_file, "path", DalvikValue::make_string("/storage/emulated/0/Documents/markor", 0));
    record("f.1 two File objects with the same path are equal", eq(a, obj(b, FC)) == 1);
    record("f.2 a different path is not equal", eq(a, obj(c, FC)) == 0);
    record("f.3 equals(null) is false (not an exception)", eq(a, DalvikValue::make_null()) == 0);
    record("f.4 a non-File argument with the same path text is not equal",
           eq(a, obj(not_a_file, "Ljava/lang/String;")) == 0);
    auto hcode = [&](uint32_t x) {
        DalvikValue out;
        const auto st = bridge(e, FC, "hashCode", {obj(x, FC)}, out);
        return st == IMPL && out.type == DalvikType::INT32 ? out.int_val : -1;
    };
    int32_t want = 0;
    for (unsigned char ch : std::string("/storage/emulated/0/Documents/markor"))
        want = 31 * want + static_cast<int32_t>(ch);
    record("f.5 hashCode() is the path's Java string hash", hcode(a) == want,
           "got=" + std::to_string(hcode(a)) + " want=" + std::to_string(want));
    record("f.6 equal files have equal hash codes", hcode(a) == hcode(b));
}

// ── F-TAIL-CONFIG-COPY ──────────────────────────────────────────────────
static void run_config_copy(DalvikExecutionEngine& e) {
    std::cout << "-- F-TAIL-CONFIG-COPY Configuration.<init>(Configuration) --\n";
    auto& heap = e.get_heap_public();
    const char* CC = "Landroid/content/res/Configuration;";
    const uint32_t src = heap.allocate(CC, 0, 0);
    heap.set_object_field(src, "orientation", DalvikValue::make_int(2));
    heap.set_object_field(src, "fontScale", DalvikValue::make_float(1.15f));
    heap.set_object_field(src, "screenWidthDp", DalvikValue::make_int(411));
    heap.set_object_field(src, "locale_tag", DalvikValue::make_string("fa", 0));
    const uint32_t dst = heap.allocate(CC, 0, 0);  // new-instance defaults
    heap.set_object_field(dst, "orientation", DalvikValue::make_int(1));
    DalvikValue out;
    const auto st = bridge(e, CC, "<init>", {obj(dst, CC), obj(src, CC)}, out);
    auto iget = [&](const char* f) {
        auto v = heap.get_object_field(dst, f);
        return v && v->type == DalvikType::INT32 ? v->int_val : -999;
    };
    auto fget = [&](const char* f) {
        auto v = heap.get_object_field(dst, f);
        return v && v->type == DalvikType::FLOAT32 ? v->float_val : -999.0f;
    };
    auto sget = [&](const char* f) {
        auto v = heap.get_object_field(dst, f);
        return v && v->type == DalvikType::STRING_REF ? std::string(v->string_val) : std::string("<none>");
    };
    record("c.1 the copy ctor is IMPLEMENTED and void",
           st == IMPL && out.type == DalvikType::VOID_);
    record("c.2 every source field is copied over the new-instance defaults",
           iget("orientation") == 2 && fget("fontScale") > 1.14f && fget("fontScale") < 1.16f &&
               iget("screenWidthDp") == 411 && sget("locale_tag") == "fa",
           "orient=" + std::to_string(iget("orientation")) + " sw=" + std::to_string(iget("screenWidthDp")) +
               " tag=" + sget("locale_tag"));
    const uint32_t fresh = heap.allocate(CC, 0, 0);
    heap.set_object_field(fresh, "orientation", DalvikValue::make_int(1));
    DalvikValue o2;
    const auto st2 = bridge(e, CC, "<init>", {obj(fresh, CC)}, o2);
    auto fv = heap.get_object_field(fresh, "orientation");
    record("c.3 control: the no-arg ctor is NOT claimed by the copy arm (S222 defaults stay)",
           st2 != IMPL && fv && fv->type == DalvikType::INT32 && fv->int_val == 1,
           "status=" + std::to_string((int)st2));
}

// ── F-C4-637 gate: SingletonList.equals ─────────────────────────────────
static void run_singleton_equals(DalvikExecutionEngine& e, flw::ShadowRegistry& reg) {
    std::cout << "-- F-C4-637 gate Collections$SingletonList.equals --\n";
    auto& heap = e.get_heap_public();
    auto* cs = reg.find_as<flw::CollectionShadow>();
    if (!cs) { record("s.0 CollectionShadow registered", false); return; }
    const uint32_t elem = heap.allocate("Ljava/lang/Object;", 0, 0);
    // same storage the CollectionShadow singletonList arm uses (elements)
    const uint32_t single = heap.allocate("Ljava/util/Collections$SingletonList;", 0, 0);
    cs->get_or_create(single, false)->elements.push_back(elem);
    const uint32_t list = heap.allocate("Ljava/util/ArrayList;", 0, 0);
    cs->get_or_create(list, false)->elements.push_back(elem);
    const uint32_t other = heap.allocate("Ljava/util/ArrayList;", 0, 0);
    cs->get_or_create(other, false)->elements.push_back(heap.allocate("Ljava/lang/Object;", 0, 0));
    const char* SL = "Ljava/util/Collections$SingletonList;";
    auto eq = [&](const char* cls, uint32_t a, uint32_t b) {
        DalvikValue out;
        const auto st = bridge(e, cls, "equals", {obj(a, cls), obj(b, "Ljava/util/ArrayList;")}, out);
        return st == IMPL && out.type == DalvikType::BOOLEAN ? (out.bool_val ? 1 : 0) : -1;
    };
    record("s.1 singletonList(e).equals([e]) is true", eq(SL, single, list) == 1);
    record("s.2 singletonList(e).equals([other]) is false", eq(SL, single, other) == 0);
    record("s.3 the ArrayList side of the same comparison is true (symmetry)", eq("Ljava/util/ArrayList;", list, single) == 1);
}

// ── F-C4-639 gate: Trace.isEnabled ──────────────────────────────────────
static void run_trace(DalvikExecutionEngine& e) {
    std::cout << "-- F-C4-639 gate Trace.isEnabled --\n";
    DalvikValue out;
    const auto st = bridge(e, "Landroid/os/Trace;", "isEnabled", {}, out);
    record("t.1 Trace.isEnabled() is IMPLEMENTED and false", st == IMPL && out.type == DalvikType::BOOLEAN && !out.bool_val);
}

// ── F-TAIL-BOX-CTOR ────────────────────────────────────────────────────
static void run_box_ctor(DalvikExecutionEngine& e) {
    std::cout << "-- F-TAIL-BOX-CTOR boxed-number constructors --\n";
    auto& heap = e.get_heap_public();
    auto box = [&](const char* cls, DalvikValue arg, const char* unbox) {
        const uint32_t id = heap.allocate(cls, 0, 0);  // new-instance, no fields
        DalvikValue out;
        const auto st = bridge(e, cls, "<init>", {obj(id, cls), arg}, out);
        DalvikValue uv;
        const auto su = bridge(e, cls, unbox, {obj(id, cls)}, uv);
        return std::make_tuple(st == IMPL, su == IMPL, uv);
    };
    { auto [c, u, v] = box("Ljava/lang/Integer;", DalvikValue::make_int(4242), "intValue");
      record("b.1 new Integer(4242).intValue() is 4242", c && u && v.type == DalvikType::INT32 && v.int_val == 4242); }
    { auto [c, u, v] = box("Ljava/lang/Long;", DalvikValue::make_long(5000000000LL), "longValue");
      record("b.2 new Long(5e9).longValue() is 5000000000", c && u && v.type == DalvikType::INT64 && v.long_val == 5000000000LL); }
    { auto [c, u, v] = box("Ljava/lang/Boolean;", DalvikValue::make_int(1), "booleanValue");
      record("b.3 new Boolean(int 1).booleanValue() is true (DEX int-typed boolean)", c && u && v.type == DalvikType::BOOLEAN && v.bool_val,
             "ctor=" + std::to_string(c) + " unbox=" + std::to_string(u) + " vtype=" + std::to_string((int)v.type)); }
    { auto [c, u, v] = box("Ljava/lang/Character;", DalvikValue::make_int('Z'), "charValue");
      record("b.4 new Character('Z').charValue() is 'Z'", c && u && v.type == DalvikType::CHAR && v.int_val == 'Z'); }
    { auto [c, u, v] = box("Ljava/lang/Double;", DalvikValue::make_double(2.5), "doubleValue");
      record("b.5 new Double(2.5).doubleValue() is 2.5", c && u && v.type == DalvikType::FLOAT64 && v.double_val == 2.5); }
    { auto [c, u, v] = box("Ljava/lang/Integer;", DalvikValue::make_string("77", 0), "intValue");
      record("b.6 new Integer(\"77\") parses the string (deprecated ctor)", c && u && v.type == DalvikType::INT32 && v.int_val == 77); }
}

int main(int argc, char** argv) {
    (void)argc; (void)argv;
    std::cout << "== corpus_tail_laws — tail-laws batch 2 (#808) ==\n";
    DalvikExecutionEngine engine;
    engine.config_.trace_cap = 4000;
    flw::ShadowRegistry registry;
    flw::register_platform_shadows(registry);
    auto heap_adapter = std::make_unique<flw::DalvikHeapAdapter>(&engine.get_heap_public(), &engine);
    registry.set_heap(heap_adapter.get());
    engine.set_shadow_registry(&registry);
    run_file_equals(engine);
    run_config_copy(engine);
    run_box_ctor(engine);
    run_singleton_equals(engine, registry);
    run_trace(engine);
    std::cout << "corpus_tail_laws: " << g_pass << " passed, " << g_fail << " failed\n";
    return g_fail == 0 ? 0 : 1;
}
