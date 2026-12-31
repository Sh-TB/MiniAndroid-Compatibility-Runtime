// fbg0607_context_isolation_test.cpp — F-BG-06 / F-BG-07 (ANDROID-RUNTIME-06,
// issue #775): per-component storage context.
//
// AOSP binds every Context to its OWN package (LoadedApk): a Service or a
// cross-package BroadcastReceiver sees ITS package's data directories, never
// the caller's. Before these laws the runtime had ONE anchor for the whole
// run (Storage::set_context_package — the fresh-device bind) and
// ServiceInstance carried no package, so two services — own or foreign —
// shared files/shared_prefs/databases state, and a foreign receiver ran in
// the sender's data dir.
//
// Law under test: Storage::ContextPackageScope (RAII, non-wiping anchor
// switch) + DalvikExecutionEngine::invoke_service_method (every Service
// lifecycle callback runs inside its service's package scope) + the
// cross-package receiver delivery scope.
//
//   r1-r5   the scope: switch, restore, same-package no-op, hostile name,
//           nesting order
//   r6-r7   the fresh-device law is NOT triggered by a scope; component
//           callbacks land in separate directories and cannot see each
//           other's files
//   r8-r10  the real Service invoker: two services with different packages
//           bind their own contexts (observable: the package directory
//           family is created during the callback only), the running
//           package's anchor is restored after each callback
#include "../src/dex/dalvik_engine_impl.h"
#include "../src/storage/data_root.h"

#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <string>
#include <unistd.h>

namespace fs = std::filesystem;
using miniandroid::dalvik::DalvikExecutionEngine;
using miniandroid::dalvik::DalvikValue;


static int g_pass = 0, g_fail = 0;
static void record(const std::string& name, bool passed,
                   const std::string& detail = "") {
    std::cout << (passed ? "  PASS  " : "  FAIL  ") << name;
    if (!detail.empty()) std::cout << " — " << detail;
    std::cout << "\n";
    if (passed) ++g_pass; else ++g_fail;
}

static bool path_exists(const fs::path& p) { return fs::exists(p); }
static void put_file(const fs::path& p, const std::string& s) {
    fs::create_directories(p.parent_path());
    std::ofstream(p) << s;
}
static std::string read_file(const fs::path& p) {
    std::ifstream in(p);
    return std::string((std::istreambuf_iterator<char>(in)), {});
}

// A component callback: resolve getFilesDir()-style paths through the
// CURRENT anchor and write a marker there (what real app bytecode does
// through Context.getFilesDir()/openFileOutput()).
static fs::path component_callback_writes(const std::string& marker) {
    const fs::path dir = Storage::context_dir("files");
    put_file(dir / "state.txt", marker);
    return dir / "state.txt";
}

int main() {
    std::cout << "== fbg0607_context_isolation — F-BG-06/07 per-component storage context ==\n";
    char tmpl[] = "/tmp/fbg0607_XXXXXX";
    const char* made = mkdtemp(tmpl);
    if (!made) { std::cout << "mkdtemp failed\n"; return 2; }
    const std::string root = made;
    Storage::set_app_data_root(root);
    Storage::set_fresh_data_per_run(true);

    // The run bind: the running package (fresh-device law applies HERE).
    Storage::set_context_package("com.running");
    const fs::path running_state = component_callback_writes("running");
    record("r0 precondition: the running package's anchor is bound",
           Storage::context_package() == "com.running" && path_exists(running_state));

    // r1: the scope switches the anchor and the directory family.
    {
        Storage::ContextPackageScope scope("com.other");
        const bool anchor = Storage::context_package() == "com.other";
        const fs::path files = Storage::context_dir("files");
        const bool dirs = path_exists(root + "/data/data/com.other/files") &&
                          path_exists(root + "/data/data/com.other/shared_prefs") &&
                          path_exists(root + "/data/data/com.other/databases");
        record("r1 inside a scope the anchor and the dir family are the component's",
               anchor && files.string().find("data/data/com.other/files") != std::string::npos && dirs,
               files.string());
        record("r2 inside the scope the component does NOT see the running package's state",
               !path_exists(Storage::context_dir("files") / "state.txt"));
    }
    record("r3 scope exit restores the previous anchor",
           Storage::context_package() == "com.running");

    // r4: same-package scope is a no-op; hostile names never switch.
    {
        Storage::ContextPackageScope same("com.running");
        const bool a = Storage::context_package() == "com.running";
        Storage::ContextPackageScope empty("");
        const bool b = Storage::context_package() == "com.running";
        Storage::ContextPackageScope trav("../../etc");
        const bool c = Storage::context_package() == "com.running" &&
                       !path_exists(root + "/data/data/etc");
        record("r4 same-package, empty and traversal scopes leave the anchor untouched", a && b && c);
    }
    record("r5 scope exit after no-op scopes keeps the running anchor",
           Storage::context_package() == "com.running");

    // r6: nesting restores in order.
    {
        Storage::ContextPackageScope outer("com.a");
        bool a = Storage::context_package() == "com.a";
        {
            Storage::ContextPackageScope inner("com.b");
            a = a && Storage::context_package() == "com.b";
        }
        a = a && Storage::context_package() == "com.a";
        record("r6 nested scopes restore in LIFO order", a);
    }
    record("r7 after nesting the running anchor is back",
           Storage::context_package() == "com.running");

    // r8: the fresh-device law is NOT triggered by a scope — the running
    // package's state survives component callbacks of OTHER packages.
    {
        Storage::ContextPackageScope a("com.a");
        component_callback_writes("A");
    }
    {
        Storage::ContextPackageScope b("com.b");
        component_callback_writes("B");
    }
    record("r8 a component scope never wipes the running package's data (fresh-device law untouched)",
           path_exists(running_state) && read_file(running_state) == "running");
    record("r9 two component callbacks write into SEPARATE package directories",
           read_file(root + "/data/data/com.a/files/state.txt") == "A" &&
               read_file(root + "/data/data/com.b/files/state.txt") == "B");
    {
        Storage::ContextPackageScope b("com.b");
        record("r10 a component reads ITS OWN state, never another component's",
               read_file(Storage::context_dir("files") / "state.txt") == "B");
    }

    // r11-r13: the REAL Service invoker binds the service's package for the
    // callback (observable: the package's directory family is created
    // DURING the callback only — nothing else in this test creates it) and
    // restores the running anchor afterwards.
    {
        DalvikExecutionEngine engine;
        miniandroid::dalvik::DalvikExecutionEngine::ServiceInstance s1;
        s1.cls = "Lcom/svc/One;";
        s1.package = "com.svc.one";
        s1.oid = engine.get_heap_public().allocate("Lcom/svc/One;", 0, 0);
        miniandroid::dalvik::DalvikExecutionEngine::ServiceInstance s2;
        s2.cls = "Lcom/svc/Two;";
        s2.package = "com.svc.two";
        s2.oid = engine.get_heap_public().allocate("Lcom/svc/Two;", 0, 0);
        const bool pre = !path_exists(root + "/data/data/com.svc.one") &&
                         !path_exists(root + "/data/data/com.svc.two");
        DalvikValue ret;
        engine.invoke_service_method(s1, "onCreate", {}, ret);   // no DEX body: callback absent, scope still binds
        const bool one = path_exists(root + "/data/data/com.svc.one/files") &&
                         !path_exists(root + "/data/data/com.svc.two/files");
        const bool restored1 = Storage::context_package() == "com.running";
        engine.invoke_service_method(s2, "onCreate", {}, ret);
        const bool two = path_exists(root + "/data/data/com.svc.two/files") &&
                         path_exists(root + "/data/data/com.svc.one/files");
        const bool restored2 = Storage::context_package() == "com.running";
        record("r11 invoke_service_method binds the service's package for the callback",
               pre && one, "svc.one dir created during callback=" + std::to_string(one));
        record("r12 a second service with another package binds ITS package (never the first's)",
               two);
        record("r13 the running package's anchor is restored after every service callback",
               restored1 && restored2);
        // Two callbacks of the SAME service keep ONE package; the scope of
        // a service whose package is the running package is a no-op.
        miniandroid::dalvik::DalvikExecutionEngine::ServiceInstance own;
        own.cls = "Lcom/running/Svc;";
        own.package = "com.running";
        own.oid = engine.get_heap_public().allocate("Lcom/running/Svc;", 0, 0);
        engine.invoke_service_method(own, "onStartCommand", {}, ret);
        record("r14 an own-package service's callback leaves the running anchor and its state intact",
               Storage::context_package() == "com.running" &&
                   read_file(running_state) == "running");
    }

    fs::remove_all(root);
    std::cout << "fbg0607_context_isolation: " << g_pass << " passed, " << g_fail
              << " failed\n";
    return g_fail == 0 ? 0 : 1;
}
