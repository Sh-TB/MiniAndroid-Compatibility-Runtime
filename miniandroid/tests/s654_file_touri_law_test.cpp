// S654 — R-NEW-LGEO-FILEURI law battery (#759).
//
// Law references:
//   * OpenJDK java.io.File.toURI():
//       toURI() = getAbsoluteFile().toURI() → a URI with scheme "file",
//       NO authority (one slash after the scheme), NEVER null:
//           file:/data/data/<pkg>/cache/index.html
//     (the exact spelling WebView.loadUrl receives — NOT
//     file:///android_asset/...).
//   * RFC 3986 §3.1: authority-less URIs (file:/data/…) carry a scheme
//     too — getScheme() answers "file", not null.
//
// ROOT (live, com.sanskritbasics.memory — the corpus's one hybrid
// WebView app): the S186I stub answered null → the app's
// `f.toURI().toString()` NPE'd and was swallowed → loadUrl NEVER ran
// → DEFAULT_BACKGROUND_ONLY while the stub census read 0 MISSING
// (a null return is not an error — one stubbed JDK method silently
// killed an entire app class).
//
// Each CHECK names the law it guards.

#include "../src/framework/android_shadows.h"
#include "../src/framework/heap_adapter.h"
#include "../src/storage/data_root.h"
#include "../src/dex/dalvik_engine_impl.h"
#include "../src/framework/shadow_registry.h"

#include <cstdio>
#include <string>
#include <vector>

using namespace miniandroid;
using dalvik::DalvikExecutionEngine;
using dalvik::DalvikType;
using dalvik::DalvikValue;
using dalvik::ApiCallTrace;
using framework::ShadowRegistry;

static int g_checks = 0, g_fail = 0;
static void check(bool ok, const char* what) {
    g_checks++;
    if (!ok) {
        g_fail++;
        printf("  FAIL: %s\n", what);
    }
}

namespace {

struct Rig {
    DalvikExecutionEngine eng;
    ShadowRegistry reg;
    framework::DalvikHeapAdapter* hadap = nullptr;

    Rig() {
        auto& heap = eng.get_heap();
        hadap = new framework::DalvikHeapAdapter(&heap, &eng);
        reg.set_heap(hadap);
        eng.set_shadow_registry(&reg);
    }

    bool bridge(const std::string& cls, const std::string& m,
                const std::vector<DalvikValue>& args, DalvikValue& out) {
        ApiCallTrace::Status st = ApiCallTrace::Status::STUBBED;
        return eng.bridge_to_api(cls, m, args, out, st, 0);
    }

    uint32_t file_of(const std::string& path) {
        auto& heap = eng.get_heap();
        uint32_t f = heap.allocate("Ljava/io/File;", 0, 0);
        heap.set_object_field(f, "path", DalvikValue::make_string(path, 0));
        return f;
    }

    uint32_t touri(uint32_t f) {
        DalvikValue out;
        check(bridge("Ljava/io/File;", "toURI",
                     {DalvikValue::make_object(f, "Ljava/io/File;")}, out),
              "File.toURI served by the bridge law (never a stub miss)");
        check(out.type == DalvikType::OBJECT_REF && out.object_id != 0,
              "toURI NEVER null (the law's headline)");
        return out.type == DalvikType::OBJECT_REF ? out.object_id : 0;
    }

    std::string uri_field(uint32_t u) {
        auto v = eng.get_heap().get_object_field(u, "__uri__");
        if (v.has_value() && v->type == DalvikType::STRING_REF)
            return v->string_val;
        return "(no __uri__)";
    }

    std::string uri_call(uint32_t u, const std::string& m) {
        DalvikValue out;
        if (!bridge("Ljava/net/URI;", m,
                    {DalvikValue::make_object(u, "Ljava/net/URI;")}, out))
            return "(unhandled)";
        if (out.type == DalvikType::NULL_REF) return "(null)";
        if (out.type == DalvikType::STRING_REF) return out.string_val;
        return "(other)";
    }

    uint32_t uri_create(const std::string& s) {
        DalvikValue out;
        check(bridge("Ljava/net/URI;", "create",
                     {DalvikValue::make_string(s, 0)}, out),
              "URI.create served (F-C4-586 never-null law)");
        return out.type == DalvikType::OBJECT_REF ? out.object_id : 0;
    }

    std::string file_call(uint32_t f, const std::string& m) {
        DalvikValue out;
        if (!bridge("Ljava/io/File;", m,
                    {DalvikValue::make_object(f, "Ljava/io/File;")}, out))
            return "(unhandled)";
        if (out.type == DalvikType::STRING_REF) return out.string_val;
        return "(other)";
    }
};

}  // namespace

static void touri_never_null_exact_spelling() {
    printf("── toURI: never null, exact file: spelling, no authority ──\n");
    Rig rig;
    Storage::set_app_data_root("/data/data/com.example.touri");
    uint32_t f = rig.file_of("/data/data/com.example.touri/cache/index.html");
    uint32_t u = rig.touri(f);
    if (!u) return;
    const std::string uri = rig.uri_field(u);
    check(uri == "file:/data/data/com.example.touri/cache/index.html",
          "exact spelling: scheme + ONE slash + absolute path");
    check(rig.uri_call(u, "getScheme") == "file",
          "getScheme() == \"file\" (RFC 3986 authority-less split)");
    check(rig.uri_call(u, "getPath") ==
              "/data/data/com.example.touri/cache/index.html",
          "getPath() == the absolute path");
    check(rig.uri_call(u, "getAuthority") == "(null)",
          "getAuthority() == null (no authority)");
    check(rig.uri_call(u, "getHost") == "(null)",
          "getHost() == null (one-slash form)");
}

static void relative_resolution_and_roundtrip() {
    printf("── relative path resolves under the app-data root; round trip ──\n");
    Rig rig;
    Storage::set_app_data_root("/data/data/com.example.rel");
    uint32_t f = rig.file_of("cache/index.html");
    uint32_t u = rig.touri(f);
    if (!u) return;
    const std::string uri = rig.uri_field(u);
    check(uri.rfind("file:", 0) == 0, "relative file: URI keeps the scheme");
    check(uri.find("/cache/index.html") != std::string::npos,
          "relative path resolved under the data root");
    // URI.create(toURI().toString()) round trip
    const std::string s = rig.uri_call(u, "toString");
    check(!s.empty() && s[0] != '(',
          "URI.toString answers the original spelling");
    uint32_t u2 = rig.uri_create(s);
    if (u2) {
        check(rig.uri_field(u2) == uri,
              "URI.create(toURI().toString()) round-trips");
        check(rig.uri_call(u2, "getScheme") == "file",
              "round-tripped URI still answers scheme file");
    }
}

static void same_guard_siblings_unchanged() {
    printf("── the same File guard: getAbsolutePath/getName unchanged ──\n");
    Rig rig;
    Storage::set_app_data_root("/data/data/com.example.sib");
    uint32_t f = rig.file_of("/data/data/com.example.sib/cache/x.html");
    check(rig.file_call(f, "getAbsolutePath") ==
              "/data/data/com.example.sib/cache/x.html",
          "getAbsolutePath unchanged on the same guard");
    check(rig.file_call(f, "getName") == "x.html",
          "getName unchanged (last segment)");
    check(rig.file_call(f, "toString") ==
              "/data/data/com.example.sib/cache/x.html",
          "toString == getPath (F-C4-575 law preserved)");
}

// Anti-vacuity shape: the scheme split must NOT fire on scheme-less
// paths (an authority-less split is not a path split).
static void scheme_split_negatives() {
    printf("── negative: scheme split stays honest ──\n");
    Rig rig;
    uint32_t u = rig.uri_create("/just/a/path");
    if (u) {
        check(rig.uri_call(u, "getScheme") == "(null)",
              "scheme-less URI answers getScheme null (honest)");
    }
    uint32_t u2 = rig.uri_create("https://example.com/p?q=1#f");
    if (u2) {
        check(rig.uri_call(u2, "getScheme") == "https",
              "authority form still splits (regression guard)");
        check(rig.uri_call(u2, "getHost") == "example.com",
              "authority host still splits");
    }
}

int main() {
    printf("── S654 File.toURI law battery (R-NEW-LGEO-FILEURI) ──\n");
    touri_never_null_exact_spelling();
    relative_resolution_and_roundtrip();
    same_guard_siblings_unchanged();
    scheme_split_negatives();
    printf("── S654 done: %d checks, %d failed ──\n", g_checks, g_fail);
    return g_fail == 0 ? 0 : 1;
}
