// m56_typed_element_law_test.cpp — battery member #111: the two M56 laws.
//
// PART A — F-NEW-953 (#783): the TYPED-ELEMENT toArray law.
//   ROOT CAUSE (clock_3, live-proven, evidence/m56/F953_TYPED_ZERO_TOARRAY.md):
//   CollectionShadow::toArray's shadow-store loop was KIND-BLIND — it wrote
//   elements[i] (an OBJECT ID) for every slot, but the parallel stores keep
//   real STRING elements in elem_strings (kind 2, elements[i]==0) and INT
//   elements in elem_ints (kind 3). Every kind-2 slot landed as INT32-0 in
//   the minted array. Live chain: commons/c/g.b (SMT getStoragePaths)
//   builds HashSet<String>={"/storage/emulated/0"}, returns
//   paths.toTypedArray() → [INT32-0] where ART answers
//   ["/storage/emulated/0"] → kotlin trimEnd's
//   Intrinsics.checkParameterIsNotNull(INT32-0) threw the recorded IAE
//   (kotlin/d/b/f;.c pc=69, 81 throw traces/run; the #783 sixth frontier).
//   LAW: dispatch the loop on elem_kinds — kind 2 → string ref, kind 3 →
//   int, kind 4 → TYPED NULL_REF slot, absent kind → kind-1 object (the
//   R360 copy-ctor legacy contract).
//
// PART B — F-C4-589b (#787): the TRUE OpenJDK File resolve law.
//   ROOT CAUSE (retromusic 10.7.0 Koin NoBeanDefFoundException "oe.h"):
//   the retired F-C4-589 law made an ABSOLUTE child REPLACE the parent
//   (the Windows FileSystem behavior). JDK 21 ground truth
//   (scripts/FileLaw.java, live run): UnixFileSystem.resolve CONCATENATES —
//   File("/data/data/pkg/cache", "/okhttp-lastfm/") =
//   "/data/data/pkg/cache/okhttp-lastfm". The wrong law answered
//   "/okhttp-lastfm/" — outside the app sandbox namespace → mkdirs DENIED
//   → the Koin oe.h lambda honestly returned null → the misleading
//   NoBeanDefFoundException at org/koin/core/scope/a.c pc=435 (the
//   definition EXISTED; the INSTANCE came back null).
//   LAW: parent empty → child; child empty → parent; else parent + "/" +
//   child; duplicate slashes collapsed; trailing slash stripped.
//
// Pre-fix expectation: A1/B1 FAIL (the typed-zero / the dropped parent).
// Post-fix expectation: ALL PASS.
#include "../src/dex/dalvik_engine_impl.h"
#include "../src/framework/android_shadows.h"
#include "../src/framework/shadow_registry.h"
#include "../src/framework/heap_adapter.h"

#include <iostream>
#include <string>
#include <vector>

using miniandroid::dalvik::ApiCallTrace;
using miniandroid::dalvik::DalvikExecutionEngine;
using miniandroid::dalvik::DalvikType;
using miniandroid::dalvik::DalvikValue;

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
                   DalvikValue& out) {
    ApiCallTrace::Status st = ApiCallTrace::Status::STUBBED;
    return e.bridge_to_api(cls, m, args, out, st, 0);
}

// The production ownership law (eventbus test precedent): the registry
// holds a CollectionShadow wired to a DalvikHeapAdapter over the engine.
static miniandroid::framework::ShadowRegistry g_registry;
static miniandroid::framework::DalvikHeapAdapter* g_adapter = nullptr;

static DalvikExecutionEngine& armed_engine(DalvikExecutionEngine& e) {
    static bool init = false;
    if (!init) {
        g_adapter = new miniandroid::framework::DalvikHeapAdapter(
            &e.get_heap_public(), &e);
        g_registry.set_heap(g_adapter);
        g_registry.register_shadow<
            miniandroid::framework::CollectionShadow>();
        init = true;
    }
    e.set_shadow_registry(&g_registry);
    return e;
}

static DalvikValue obj(uint32_t id, const std::string& cls) {
    return DalvikValue::make_object(id, cls);
}

// Field read helper — the heap's own typed view (the law's storage truth).
static bool field_of(DalvikExecutionEngine& e, uint32_t oid,
                     const std::string& name, DalvikValue& out) {
    auto v = e.get_heap_public().get_object_field(oid, name);
    if (!v) return false;
    out = *v;
    return true;
}

int main() {
    std::cout << "== m56_typed_element_law_test — F-NEW-953 (#783) + "
                 "F-C4-589b (#787) ==\n";

    // ── PART A — F-NEW-953: the typed-element toArray law ────────────────
    {
        DalvikExecutionEngine engine;
        armed_engine(engine);
        auto& heap = engine.get_heap_public();
        auto* reg = engine.get_shadow_registry();
        auto* csh = reg ? reg->find_as<miniandroid::framework::CollectionShadow>()
                        : nullptr;
        if (!csh) {
            record("A0 CollectionShadow registered", false);
            return 1;
        }

        // A1 — the #783 EXACT shape: HashSet<String> with ONE kind-2
        // string element, elements[i]==0 (the live o397 face:
        // [M56-TZ-PROBE] n=1 kinds=[2]).
        {
            const std::string cls = "Ljava/util/HashSet;";
            uint32_t hs = heap.allocate(cls, 0, 0);
            auto* st = csh->get_or_create(hs, /*is_map=*/false);
            st->elements.clear(); st->elem_kinds.clear();
            st->elem_strings.clear(); st->elem_ints.clear();
            st->is_view = false;
            st->elements.push_back(0);            // kind-2: no object id
            st->elem_kinds.push_back(2);
            st->elem_strings.push_back("/storage/emulated/0");
            st->elem_ints.push_back(0);
            DalvikValue out;
            if (!bridge(engine, cls, "toArray", {obj(hs, cls)}, out) ||
                out.type != DalvikType::OBJECT_REF) {
                record("A1 clock_3 shape: toArray answers an array", false,
                       "bridge failed");
            } else {
                DalvikValue f0;
                const bool has = field_of(engine, out.object_id, "array[0]", f0);
                const bool is_str = has && f0.type == DalvikType::STRING_REF &&
                                    f0.string_val == "/storage/emulated/0";
                std::string detail = "array[0] missing";
                if (has) {
                    detail = is_str
                        ? std::string(f0.string_val)
                        : "slot type=" + std::to_string((int)f0.type);
                }
                record("A1 clock_3 shape: storage path lands as the REAL "
                       "String (pre-fix: INT32-0 typed-zero)", is_str, detail);
            }
        }

        // A2 — the mixed-kind law: [string, int, object, null] each land
        // in its OWN typed slot.
        {
            const std::string cls = "Ljava/util/ArrayList;";
            uint32_t al = heap.allocate(cls, 0, 0);
            uint32_t oX = heap.allocate("Ljava/lang/Object;", 0, 0);
            auto* st = csh->get_or_create(al, /*is_map=*/false);
            st->elements.clear(); st->elem_kinds.clear();
            st->elem_strings.clear(); st->elem_ints.clear();
            st->is_view = false;
            // slot 0: kind-2 string
            st->elements.push_back(0); st->elem_kinds.push_back(2);
            st->elem_strings.push_back("s0"); st->elem_ints.push_back(0);
            // slot 1: kind-3 int
            st->elements.push_back(0); st->elem_kinds.push_back(3);
            st->elem_strings.push_back(""); st->elem_ints.push_back(42);
            // slot 2: kind-1 object
            st->elements.push_back(oX); st->elem_kinds.push_back(1);
            st->elem_strings.push_back(""); st->elem_ints.push_back(0);
            // slot 3: kind-4 typed null
            st->elements.push_back(0); st->elem_kinds.push_back(4);
            st->elem_strings.push_back(""); st->elem_ints.push_back(0);

            DalvikValue out;
            if (!bridge(engine, cls, "toArray", {obj(al, cls)}, out) ||
                out.type != DalvikType::OBJECT_REF) {
                record("A2 mixed kinds: toArray answers an array", false,
                       "bridge failed");
            } else {
                DalvikValue f0, f1, f2, f3;
                const bool h0 = field_of(engine, out.object_id, "array[0]", f0);
                const bool h1 = field_of(engine, out.object_id, "array[1]", f1);
                const bool h2 = field_of(engine, out.object_id, "array[2]", f2);
                const bool h3 = field_of(engine, out.object_id, "array[3]", f3);
                const bool ok0 = h0 && f0.type == DalvikType::STRING_REF &&
                                 f0.string_val == "s0";
                const bool ok1 = h1 && f1.type == DalvikType::INT32 &&
                                 f1.int_val == 42;
                const bool ok2 = h2 && f2.type == DalvikType::OBJECT_REF &&
                                 f2.object_id == oX;
                const bool ok3 = h3 && f3.type == DalvikType::NULL_REF;
                record("A2a kind-2 slot answers the String", ok0);
                record("A2b kind-3 slot answers the int 42", ok1);
                record("A2c kind-1 slot answers the object ref", ok2);
                record("A2d kind-4 slot answers a TYPED null (not int 0)",
                       ok3);
                // __array_length__ mirror
                DalvikValue fl;
                const bool hl = field_of(engine, out.object_id,
                                         "__array_length__", fl);
                record("A2e array length == 4", hl && fl.type == DalvikType::INT32 &&
                                                 fl.int_val == 4);
            }
        }

        // A3 — the R360 legacy contract: elements WITHOUT elem_kinds are
        // kind-1 objects (backward compatible — the copy-ctor arm pushes
        // bare object ids).
        {
            const std::string cls = "Ljava/util/ArrayList;";
            uint32_t al = heap.allocate(cls, 0, 0);
            uint32_t o1 = heap.allocate("Ljava/lang/Object;", 0, 0);
            uint32_t o2 = heap.allocate("Ljava/lang/Object;", 0, 0);
            auto* st = csh->get_or_create(al, /*is_map=*/false);
            st->elements.clear(); st->elem_kinds.clear();
            st->elem_strings.clear(); st->elem_ints.clear();
            st->is_view = false;
            st->elements.push_back(o1);      // NO elem_kinds entries
            st->elements.push_back(o2);
            DalvikValue out;
            if (!bridge(engine, cls, "toArray", {obj(al, cls)}, out) ||
                out.type != DalvikType::OBJECT_REF) {
                record("A3 R360 legacy: toArray answers an array", false,
                       "bridge failed");
            } else {
                DalvikValue f0, f1;
                const bool ok = field_of(engine, out.object_id, "array[0]", f0) &&
                                field_of(engine, out.object_id, "array[1]", f1) &&
                                f0.type == DalvikType::OBJECT_REF &&
                                f0.object_id == o1 &&
                                f1.type == DalvikType::OBJECT_REF &&
                                f1.object_id == o2;
                record("A3 absent kinds default to kind-1 object refs", ok);
            }
        }

        // A4 — toArray(T[] a) identity: a FITTING caller array is reused
        // (OpenJDK law) and its slots carry the typed elements.
        {
            const std::string cls = "Ljava/util/ArrayList;";
            uint32_t al = heap.allocate(cls, 0, 0);
            uint32_t arr = heap.allocate("Larray;", 0, 0);
            heap.set_object_field(arr, "__array_length__",
                                  DalvikValue::make_int(2));
            auto* st = csh->get_or_create(al, /*is_map=*/false);
            st->elements.clear(); st->elem_kinds.clear();
            st->elem_strings.clear(); st->elem_ints.clear();
            st->is_view = false;
            st->elements.push_back(0); st->elem_kinds.push_back(2);
            st->elem_strings.push_back("p1"); st->elem_ints.push_back(0);
            st->elements.push_back(0); st->elem_kinds.push_back(2);
            st->elem_strings.push_back("p2"); st->elem_ints.push_back(0);
            DalvikValue out;
            if (!bridge(engine, cls, "toArray",
                        {obj(al, cls), obj(arr, "Larray;")}, out)) {
                record("A4 toArray(T[]): bridge answers", false,
                       "bridge failed");
            } else {
                const bool ident = out.type == DalvikType::OBJECT_REF &&
                                   out.object_id == arr;
                DalvikValue f0;
                const bool ok0 = field_of(engine, arr, "array[0]", f0) &&
                                 f0.type == DalvikType::STRING_REF &&
                                 f0.string_val == "p1";
                record("A4a fitting caller array reused (identity law)",
                       ident);
                record("A4b reused array carries the REAL typed elements",
                       ok0);
            }
        }
    }

    // ── PART B — F-C4-589b: the JDK-21-verified File resolve law ────────
    {
        DalvikExecutionEngine engine;
        armed_engine(engine);
        auto& heap = engine.get_heap_public();

        auto file_ctor = [&](const std::string& parent,
                             const std::string& child) -> std::string {
            uint32_t f = heap.allocate("Ljava/io/File;", 0, 0);
            DalvikValue out;
            if (!bridge(engine, "Ljava/io/File;", "<init>",
                        {obj(f, "Ljava/io/File;"),
                         DalvikValue::make_string(parent, 0),
                         DalvikValue::make_string(child, 0)},
                        out)) {
                return "<bridge-failed>";
            }
            auto v = heap.get_object_field(f, "path");
            if (!v || v->type != DalvikType::STRING_REF) return "<no-path>";
            return v->string_val;
        };
        auto file_ctor_ff = [&](const std::string& parent,
                                const std::string& child) -> std::string {
            // File(File parent, String child): mint the parent File first.
            uint32_t pf = heap.allocate("Ljava/io/File;", 0, 0);
            heap.set_object_field(pf, "path",
                                  DalvikValue::make_string(parent, 0));
            uint32_t f = heap.allocate("Ljava/io/File;", 0, 0);
            DalvikValue out;
            if (!bridge(engine, "Ljava/io/File;", "<init>",
                        {obj(f, "Ljava/io/File;"), obj(pf, "Ljava/io/File;"),
                         DalvikValue::make_string(child, 0)},
                        out)) {
                return "<bridge-failed>";
            }
            auto v = heap.get_object_field(f, "path");
            if (!v || v->type != DalvikType::STRING_REF) return "<no-path>";
            return v->string_val;
        };

        // B1 — the retromusic Koin root shape: an ABSOLUTE child
        // CONCATENATES (the parent is NEVER dropped).
        {
            const std::string got = file_ctor(
                "/data/data/code.name.monkey.retromusic/cache",
                "/okhttp-lastfm/");
            record("B1 File(cache, \"/okhttp-lastfm/\") = cache + "
                   "\"/okhttp-lastfm\" (JDK-21 ground truth)",
                   got == "/data/data/code.name.monkey.retromusic/cache/okhttp-lastfm",
                   "got \"" + got + "\"");
        }
        // B2 — the File(File, String) arm, same law.
        {
            const std::string got = file_ctor_ff("/data/data/pkg/cache",
                                                 "/okhttp-lastfm/");
            record("B2 File(File(cache), \"/okhttp-lastfm/\") concatenates",
                   got == "/data/data/pkg/cache/okhttp-lastfm",
                   "got \"" + got + "\"");
        }
        // B3 — the JDK edge laws (FileLaw.java verified each).
        {
            record("B3a parent ending in '/' does not double the slash",
                   file_ctor("/data/data/pkg/cache/", "okhttp-lastfm") ==
                       "/data/data/pkg/cache/okhttp-lastfm");
            record("B3b empty child answers the parent",
                   file_ctor("/data/data/pkg/cache", "") ==
                       "/data/data/pkg/cache");
            record("B3c empty parent answers the child",
                   file_ctor("", "okhttp-lastfm") == "/okhttp-lastfm");
            record("B3d trailing slash stripped",
                   file_ctor("/data/data/pkg/cache", "okhttp-lastfm/") ==
                       "/data/data/pkg/cache/okhttp-lastfm");
            record("B3e full absolute child STILL concatenates (the retired "
                   "F-C4-589 replacement law)",
                   file_ctor("/storage/emulated/0/Android/data/pkg/cache",
                             "/data/data/pkg/no_backup/x.lck") ==
                       "/storage/emulated/0/Android/data/pkg/cache/data/"
                       "data/pkg/no_backup/x.lck");
        }
    }

    std::cout << "== m56 result: pass=" << g_pass << " fail=" << g_fail
              << " ==\n";
    return g_fail == 0 ? 0 : 1;
}
