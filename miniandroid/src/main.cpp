/*
 * MiniAndroid Runtime v0.1 - Main Entry Point
 * EXP-001: HelloWorld Loader
 * 
 * Command-line interface for the MiniAndroid runtime.
 */

#include <iostream>
#include <new>
#include <string>
#include <vector>
#include <fstream>
#include <sstream>
#include <ctime>
// ISSUE-607 item 8 (W22): generated version/commit header (see VERSION +
// scripts/generate_version_header.py). Optional so a bare source compile
// still builds — the #ifdef guards in print_version() handle its absence.
#if __has_include("miniandroid_version.h")
#include "miniandroid_version.h"
#endif
#include "diagnostics/crash_forensics.h"
#include "jni/dlopen_exec.h"  // FIX-TTT teardown law (loader-poisoned exit)
#include <filesystem>
#include <cstdlib>
// ─── S61 PERF: poor-man's sampling profiler (env MINIANDROID_SAMPLE=1) ───
#include <execinfo.h>
#include <dlfcn.h>
#include <signal.h>
#include <sys/time.h>
#include <unistd.h>
#include <vector>
#include <algorithm>
namespace {
struct SampleProfiler {
    static SampleProfiler& inst() { static SampleProfiler s; return s; }
    std::vector<std::vector<void*>> samples;
    static void handler(int) {
        void* bt[24];
        int n = backtrace(bt, 24);
        std::vector<void*> s(bt, bt + n);
        auto& sp = inst();
        if (sp.samples.size() < 100000) sp.samples.push_back(s);
    }
    void start() {
        struct sigaction sa{};
        sa.sa_handler = &SampleProfiler::handler;
        sigemptyset(&sa.sa_mask);
        sa.sa_flags = SA_RESTART;
        sigaction(SIGPROF, &sa, nullptr);
        struct itimerval timer{};
        timer.it_interval.tv_usec = 10000;  // 10ms
        timer.it_value.tv_usec = 10000;
        setitimer(ITIMER_PROF, &timer, nullptr);
    }
    void stop_and_report() {
        struct itimerval zero{};
        setitimer(ITIMER_PROF, &zero, nullptr);
        fprintf(stderr, "[SAMPLES] total=%zu\n", samples.size());
        // top unique innermost-frame PCs
        std::vector<void*> tops;
        for (auto& s : samples) if (!s.empty()) tops.push_back(s[1] ? s[1] : s[0]);
        std::sort(tops.begin(), tops.end());
        // count contiguous runs
        size_t i = 0;
        std::vector<std::pair<void*, size_t>> counts;
        while (i < tops.size()) {
            size_t j = i;
            while (j < tops.size() && tops[j] == tops[i]) ++j;
            counts.push_back({tops[i], j - i});
            i = j;
        }
        std::sort(counts.begin(), counts.end(),
                  [](auto& a, auto& b){ return a.second > b.second; });
        for (size_t k = 0; k < counts.size() && k < 40; ++k) {
            char* dem = nullptr;
            char buf[128];
            void* addr = counts[k].first;
            Dl_info info{};
            if (dladdr(addr, &info) && info.dli_sname)
                fprintf(stderr, "[SAMPLE-TOP] %5zu  %s (+%p)\n", counts[k].second,
                        info.dli_sname, (void*)((char*)addr - (char*)info.dli_saddr));
            else
                fprintf(stderr, "[SAMPLE-TOP] %5zu  %p\n", counts[k].second, addr);
            (void)dem; (void)buf;
        }
        fflush(stderr);
    }
};
}
#define S61_SAMPLE 1
#include <cstring>
#include <pthread.h>

#include "runtime/execution_engine.h"
#include "framework/shadow_registry.h"  // S13 split: register_platform_shadows
#include "resources/res_config.h"  // T9-M03 (#752) screen override
#include "runtime/route_law.h"  // S188 alley law: route decision at launch
#include "apk/apk_parser.h"

// S108 ROOT-018: the `miniandroid run` CLI path NEVER registered the JNI
// bridge — only ApplicationRuntime::execute_on_create did (a different
// pipeline). Every native method in every APK therefore degraded to
// fail-soft defaults ("no handler registered"). Registering both the
// default stubs AND the real org.telegram.SQLite sqlite3 surface here.
#include "jni/jni_bridge.h"
#include "jni/telegram_sqlite_jni.h"
// F-NEW-231 INSTALLED_APK_ACCESS: the package store (AOSP PackageManagerService
// install law — /data/app/<package>/base.apk + PackageInfo metadata + app data
// dirs). Lets the agent install an APK once and then discover/inspect/launch it
// FROM THE INSTALLED STATE (package identity only), never needing the original
// sideload path again.
#include <openssl/evp.h>
// EXP-086 Phase 7 (B4 FIX): ShadowRegistry + HandlerShadow for Runnable queue
#include "shadow_threading.h"
#include "shadow_activity.h"
#include "shadow_view.h"
#include "shadow_app.h"
#include "framework/display_shadow.h"
#include "framework/dialog_shadow.h"
// GATE A (issue #370): installed-environment inspection surface.
#include "diagnostics/install_inspection.h"
#include "framework/clipboard_shadow.h"
#include "framework/canvas_shadow.h"
#include "dex/dex_parser.h"

using namespace miniandroid;

void print_version() {
    // ISSUE-607 item 8 (W22): version + commit come from the ONE generated
    // source (VERSION file + git HEAD -> miniandroid_version.h), never a
    // hand-written string literal, so README/runtime/release identity cannot
    // drift.
#ifdef MINIANDROID_VERSION
    std::cout << "MiniAndroid Runtime v" << MINIANDROID_VERSION << std::endl;
#else
    std::cout << "MiniAndroid Runtime (version unknown)" << std::endl;
#endif
#ifdef MINIANDROID_COMMIT
    std::cout << "Commit: " << MINIANDROID_COMMIT << std::endl;
#endif
    std::cout << "EXP-001: HelloWorld Loader" << std::endl;
    std::cout << "Evidence-driven Android compatibility runtime" << std::endl;
}

void print_usage(const char* program_name) {
    print_version();
    std::cout << "\nUsage:\n";
    std::cout << "  " << program_name << " <command> [options] <apk_path>\n\n";
    std::cout << "Commands:\n";
    std::cout << "  analyze   Parse APK and display information\n";
    std::cout << "  dex       Parse DEX files and show class/method info\n";
    std::cout << "  run       Execute APK and generate output\n";
    std::cout << "  install   Install an APK into the package store (--data-root required)\n";
    std::cout << "  list-packages  List installed packages from the package store\n";
    std::cout << "  uninstall  Remove an installed package completely: codePath,\n";
    std::cout << "             record, internal + external data trees (--package + --data-root)\n";
    std::cout << "  pkgaudit  Audit an installed package: identity, integrity re-hash,\n";
    std::cout << "            recursive code+data inventory (--package + --data-root)\n";
    std::cout << "  pkginspect  GATE A installed-environment inspection: identity,\n";
    std::cout << "            manifest/components, APK entries, DEX, resources, assets,\n";
    std::cout << "            native libs, data/external trees, databases, preferences,\n";
    std::cout << "            provenance (--package + --data-root, or --apk <path>;\n";
    std::cout << "            --what identity,manifest,... selects sections; --jsonl <out>\n";
    std::cout << "            writes the full-fidelity machine-readable stream)\n";
    std::cout << "  version   Show version information\n";
    std::cout << "  help      Show this help message\n\n";
    std::cout << "Options:\n";
    std::cout << "  -o, --output <dir>     Output directory (default: ./run)\n";
    std::cout << "  -v, --verbose          Enable verbose output\n";
    std::cout << "  --width <pixels>       Screen width (default: 1080)\n";
    std::cout << "  --height <pixels>      Screen height (default: 1920)\n";
    std::cout << "  --text <text>          Override displayed text\n";
    std::cout << "  --click-test           Dispatch real clicks on clickable views after the first frame\n";
    std::cout << "  --trace                S135 runtime event backbone: trace.jsonl + trace_summary.json\n";
    std::cout << "  --trace-ui             S135 visual trace overlay: trace_overlay.png (semantic boot panel)\n";
    std::cout << "                         MINIANDROID_TRACE_UI=1|header|expanded selects the panel mode\n";
    std::cout << "  --max-seconds <s>      Wall-clock soft budget for the run (graceful evidence stop)\n";
    std::cout << "  --long-press <x>,<y>   Long-press gesture at coordinates after the first frame\n";
    std::cout << "  --tap <x>,<y>         Canonical tap gesture (DOWN/UP law pipeline) after the first frame\n";
    std::cout << "                         (hit test -> 500ms timeout -> onLongClick; consumed\n";
    std::cout << "                          long press suppresses the UP click — AOSP law)\n";
    std::cout << "  --ime-submit <text>   Type <text> + IME_ACTION_DONE into the EditText with an\n";
    std::cout << "  --type <text>         Type <text> into the first EditText (F614/F-NEW-776d; no\n";
    std::cout << "                        editor-action listener needed — the button-driven form)\n";
    std::cout << "                         OnEditorActionListener (console-app input pipeline)\n";
    std::cout << "  --execution-mode <mode> Execution mode: legacy | real-dalvik (default: real-dalvik)\n";
    std::cout << "  --data-root <dir>       App private storage root (Android /data/data analog).\n";
    std::cout << "                          Determinism/persistence drivers MUST set this per run.\n";
    std::cout << "  --package <pkg>         Run an INSTALLED package: resolve\n";
    std::cout << "                          <data-root>/data/app/<pkg>/base.apk (F-NEW-231).\n";
    std::cout << "                          Package identity is the only input — no APK path.\n\n";
    std::cout << "Examples:\n";
    std::cout << "  " << program_name << " analyze HelloWorld.apk\n";
    std::cout << "  " << program_name << " run -o ./output HelloWorld.apk\n";
    std::cout << "  " << program_name << " run --text \"Custom Text\" HelloWorld.apk\n";
    std::cout << "  " << program_name << " run --execution-mode=real-dalvik HelloWorld.apk\n";
    std::cout << "  " << program_name << " run --execution-mode=legacy HelloWorld.apk\n";
}

int cmd_analyze(const std::string& apk_path, bool verbose) {
    std::cout << "[*] Analyzing APK: " << apk_path << std::endl;
    
    runtime::ExecutionEngine engine;
    
    // Use APK parser directly
    apk::ApkParser parser;
    parser.set_verbose(verbose);
    
    auto result = parser.parse(apk_path);
    
    if (!result.is_valid) {
        std::cerr << "[ERROR] Failed to parse APK: " << result.validation_error << std::endl;
        return 1;
    }
    
    // Output JSON-like report
    std::cout << "\n=== APK Analysis Report ===\n\n";
    std::cout << "{\n";
    std::cout << "  \"apk_name\": \"" << result.apk_name << "\",\n";
    std::cout << "  \"package_name\": \"" << result.package_name << "\",\n";
    std::cout << "  \"version_name\": \"" << result.version_name << "\",\n";
    std::cout << "  \"version_code\": " << result.version_code << ",\n";
    std::cout << "  \"min_sdk\": \"" << result.min_sdk_version << "\",\n";
    std::cout << "  \"target_sdk\": \"" << result.target_sdk_version << "\",\n";
    std::cout << "  \"main_activity\": \"" << result.main_activity << "\",\n";
    std::cout << "  \"main_activity_full\": \"" << result.main_activity_full << "\",\n";
    
    std::cout << "  \"permissions\": [\n";
    for (size_t i = 0; i < result.permissions.size(); i++) {
        std::cout << "    \"" << result.permissions[i] << "\"";
        if (i < result.permissions.size() - 1) std::cout << ",";
        std::cout << "\n";
    }
    std::cout << "  ],\n";
    
    std::cout << "  \"dex_files\": [\n";
    for (size_t i = 0; i < result.dex_files.size(); i++) {
        std::cout << "    \"" << result.dex_files[i] << "\"";
        if (i < result.dex_files.size() - 1) std::cout << ",";
        std::cout << "\n";
    }
    std::cout << "  ],\n";
    
    std::cout << "  \"native_libraries\": [\n";
    for (size_t i = 0; i < result.native_libraries.size(); i++) {
        std::cout << "    \"" << result.native_libraries[i] << "\"";
        if (i < result.native_libraries.size() - 1) std::cout << ",";
        std::cout << "\n";
    }
    std::cout << "  ],\n";
    
    std::cout << "  \"total_entries\": " << result.all_entries.size() << ",\n";
    std::cout << "  \"file_size\": " << result.file_size << "\n";
    std::cout << "}\n\n";
    
    // Save to file
    std::ofstream out("run/apk_info.json");
    if (out.is_open()) {
        // Would use proper JSON library here
        out << "// APK Info for: " << result.apk_name << "\n";
        out << "// Package: " << result.package_name << "\n";
        out.close();
        std::cout << "[+] Saved to run/apk_info.json\n";
    }
    
    return 0;
}

int cmd_dex(const std::string& apk_path, bool verbose) {
    std::cout << "[*] Analyzing DEX from: " << apk_path << std::endl;
    
    // First parse APK to extract DEX
    apk::ApkParser apk_parser;
    auto apk_info = apk_parser.parse(apk_path);
    
    if (!apk_info.is_valid) {
        std::cerr << "[ERROR] Failed to parse APK: " << apk_info.validation_error << std::endl;
        return 1;
    }
    
    if (apk_info.dex_files.empty()) {
        std::cerr << "[ERROR] No DEX files found in APK" << std::endl;
        return 1;
    }
    
    // Extract and parse DEX
    dex::DexParser dex_parser;
    dex_parser.set_verbose(verbose);
    
    auto dex_data = apk_parser.extract_entry(apk_path, "classes.dex");
    if (dex_data.empty()) {
        std::cerr << "[ERROR] Failed to extract classes.dex" << std::endl;
        return 1;
    }
    
    auto report = dex_parser.parse_data(dex_data, "classes.dex");
    
    if (!report.is_valid) {
        std::cerr << "[ERROR] DEX parsing failed: " << report.validation_error << std::endl;
        return 1;
    }
    
    // Output DEX report
    std::cout << "\n=== DEX Analysis Report ===\n\n";
    std::cout << "DEX Version: " << report.dex_version << "\n";
    std::cout << "Strings: " << report.strings_count << "\n";
    std::cout << "Types: " << report.types_count << "\n";
    std::cout << "Prototypes: " << report.prototypes_count << "\n";
    std::cout << "Fields: " << report.fields_count << "\n";
    std::cout << "Methods: " << report.methods_count << "\n";
    std::cout << "Classes: " << report.classes_count << "\n\n";
    
    // Class details
    std::cout << "--- Classes ---\n\n";
    for (const auto& cls : report.classes) {
        std::cout << "Class: " << cls.name << "\n";
        if (!cls.superclass_name.empty()) {
            std::cout << "  Extends: " << cls.superclass_name << "\n";
        }
        
        auto methods = cls.all_methods();
        if (!methods.empty()) {
            std::cout << "  Methods (" << methods.size() << "):\n";
            for (const auto& method : methods) {
                std::cout << "    - " << method.name << method.descriptor;
                if (method.is_constructor) std::cout << " [constructor]";
                if (method.is_static) std::cout << " [static]";
                if (method.is_native) std::cout << " [native]";
                std::cout << "\n";
            }
        }
        std::cout << "\n";
    }
    
    return 0;
}

#include "storage/data_root.h"

// ────────────────────────────────────────────────────────────────────
// F-083 (S55, R-NEW-361): the DEX interpreter recurses once per invoked
// method (fetch_decode_execute → execute_invoke_* → try_recursive_invoke
// → fetch_decode_execute). EXP-053 measured ~80KB of C++ stack per DEX
// frame, which capped MAX_RECURSION_DEPTH at 80 under the process's 8MB
// stack. Deep-but-LEGITIMATE initialization recursion (Compose node and
// SlotTable setup, androidx.collection ScatterMap init) exceeded 80 and
// every frame past the cap was SILENTLY dropped onto the API bridge —
// the dropped void initializer Ln/a;.r left a ScatterMap with ghost
// metadata bytes (no EMPTY 0x80) and its probe spun forever (the
// R-NEW-361 HALT-LOOP face). ART's contract: app recursion is bounded
// by the THREAD STACK, not a fixed frame count. Restore that contract
// by running the engine on a dedicated thread whose stack is large
// (virtual reservation — Linux commits pages on touch) and raising the
// DEX frame budget to match. No interpreter frame layout is changed.
// ────────────────────────────────────────────────────────────────────
namespace {
struct F083Invoke {
    runtime::ExecutionEngine* engine;
    const std::string* apk;
    const runtime::ExecutionConfig* config;
    runtime::ExecutionResult result;
};
void* f083_tramp(void* arg) {
    auto* inv = static_cast<F083Invoke*>(arg);
    inv->result = inv->engine->execute(*inv->apk, *inv->config);
    return nullptr;
}
runtime::ExecutionResult run_on_art_sized_stack(
    runtime::ExecutionEngine& engine,
    const std::string& apk_path,
    const runtime::ExecutionConfig& config) {
    F083Invoke inv{&engine, &apk_path, &config, {}};
    pthread_attr_t attr;
    int rc = pthread_attr_init(&attr);
    // AUDIT-L5 (2026-11-23): destroy() ran even when attr_init failed
    // (destroy on an UNINITIALIZED attr object is UB per POSIX). The
    // attr is destroyed exactly once, on the init-success paths only.
    bool attr_live = (rc == 0);
    if (attr_live) {
        // 1GB VIRTUAL stack ≈ 12k DEX frames at the measured 80KB/frame
        // (ART main-thread budgets are thousands of frames). Virtual
        // reservation only; resident cost stays proportional to the
        // real depth actually reached.
        rc = pthread_attr_setstacksize(&attr, (size_t)1 << 30);
    }
    pthread_t tid;
    if (rc == 0) rc = pthread_create(&tid, &attr, f083_tramp, &inv);
    if (rc == 0) {
        pthread_attr_destroy(&attr);
        pthread_join(tid, nullptr);
        return inv.result;
    }
    if (attr_live) pthread_attr_destroy(&attr);
    // Deep-stack thread unavailable (rlimit): fall back to the caller
    // stack — the pre-F-083 behavior — rather than fail the run.
    inv.result = engine.execute(apk_path, config);
    return inv.result;
}
} // namespace

// ════════════════════════════════════════════════════════════════════
// F-NEW-231 INSTALLED_APK_ACCESS — the MiniAndroid package store.
//
// AOSP LAW (android-14 source, PackageManagerService / PackageInstaller):
//  * An install commits the APK into the package code path under /data/app
//    as `base.apk` (PMS: preparePackageLI → rename to codePath; split APKs
//    become base.apk + split_*.apk siblings).
//  * PackageInfo/ApplicationInfo.sourceDir points at the installed base.apk
//    (NOT the original sideload path — the installer does not preserve it).
//  * PackageManager.getInstalledPackages() enumerates installed packages
//    from the package settings (our scan of the store metadata).
//  * App-private storage lives under /data/data/<package>/{files,cache,
//    shared_prefs,databases} (Environment.getDataDirectory + package).
//
// MINIANDROID DEVIATION LAW (deliberate, documented): AOSP randomizes the
// per-install directory (/data/app/~~rand==/<pkg>-rand==/base.apk). MiniAndroid
// uses the DETERMINISTIC mapping <data-root>/data/app/<package>/base.apk —
// the platform-audit requirement is agent inspectability ("agent can discover
// the installed package from package identity alone"), which a randomized
// path would defeat. Recorded in every package.json.
// ════════════════════════════════════════════════════════════════════
namespace pkgstore {

std::string sha256_file(const std::string& path, bool* ok) {
    *ok = false;
    FILE* f = fopen(path.c_str(), "rb");
    if (!f) return "";
    EVP_MD_CTX* ctx = EVP_MD_CTX_new();
    unsigned char digest[EVP_MAX_MD_SIZE];
    unsigned int dlen = 0;
    std::string hex;
    if (ctx && EVP_DigestInit_ex(ctx, EVP_sha256(), nullptr) == 1) {
        char buf[65536];
        size_t n;
        bool stream_ok = true;
        while ((n = fread(buf, 1, sizeof(buf), f)) > 0) {
            if (EVP_DigestUpdate(ctx, buf, n) != 1) { stream_ok = false; break; }
        }
        if (stream_ok && !ferror(f) &&
            EVP_DigestFinal_ex(ctx, digest, &dlen) == 1) {
            static const char* H = "0123456789abcdef";
            for (unsigned int i = 0; i < dlen; i++) {
                hex += H[digest[i] >> 4];
                hex += H[digest[i] & 0xf];
            }
            *ok = true;
        }
    }
    if (ctx) EVP_MD_CTX_free(ctx);
    fclose(f);
    return hex;
}

std::string json_escape(const std::string& s) {
    std::string out;
    for (char c : s) {
        switch (c) {
            case '"': out += "\\\""; break;
            case '\\': out += "\\\\"; break;
            case '\n': out += "\\n"; break;
            case '\r': out += "\\r"; break;
            case '\t': out += "\\t"; break;
            default:
                if (static_cast<unsigned char>(c) < 0x20) {
                    char b[8]; snprintf(b, sizeof(b), "\\u%04x", c);
                    out += b;
                } else out += c;
        }
    }
    return out;
}

std::filesystem::path store_root(const std::string& data_root) {
    return std::filesystem::path(data_root) / "data" / "app";
}

std::filesystem::path package_dir(const std::string& data_root,
                                  const std::string& package) {
    return store_root(data_root) / package;
}

std::filesystem::path package_json(const std::string& data_root,
                                   const std::string& package) {
    return package_dir(data_root, package) / "package.json";
}

// One installed-package record. Fields mirror the PackageInfo the AOSP
// PackageParser produces (package, versionName, versionCode, main activity,
// requested permissions) + the integrity/provenance fields the evidence
// laws require (apk sha256, size, install timestamp).
struct PackageRecord {
    std::string package;
    std::string version_name;
    long long version_code = 0;
    std::string main_activity;
    std::vector<std::string> permissions;
    std::string apk_sha256;
    unsigned long long apk_size = 0;
    std::string installed_at;
    std::string min_sdk;
    std::string target_sdk;
};

// The record body writer shared by the live store and the F-NEW-376 staging
// generation. Identity fields (codePath/hostCodePath) ALWAYS describe the
// LIVE package location: a staged record must describe the location it will
// occupy after promotion (the generation moves as one directory unit, so the
// embedded identity stays valid after the rename). This is what keeps the
// staged record byte-identical to the committed record — no post-promotion
// rewrite, no mixed identity.
static std::string record_json_body(const std::string& data_root,
                                    const PackageRecord& rec) {
    std::ostringstream out;
    out << "{\n";
    out << "  \"package\": \"" << json_escape(rec.package) << "\",\n";
    out << "  \"versionName\": \"" << json_escape(rec.version_name) << "\",\n";
    out << "  \"versionCode\": " << rec.version_code << ",\n";
    out << "  \"mainActivity\": \"" << json_escape(rec.main_activity) << "\",\n";
    out << "  \"minSdk\": \"" << json_escape(rec.min_sdk) << "\",\n";
    out << "  \"targetSdk\": \"" << json_escape(rec.target_sdk) << "\",\n";
    out << "  \"requestedPermissions\": [";
    for (size_t i = 0; i < rec.permissions.size(); i++) {
        out << "\n    \"" << json_escape(rec.permissions[i]) << "\"";
        if (i + 1 < rec.permissions.size()) out << ",";
    }
    out << (rec.permissions.empty() ? "" : "\n  ") << "],\n";
    // NOTE (AOSP law): the original sideload path is deliberately NOT recorded —
    // the installer does not preserve it; post-install identity = package only.
    out << "  \"origin\": \"sideload\",\n";
    out << "  \"codePath\": \"" << json_escape("/data/app/" + rec.package + "/base.apk")
        << "\",\n";
    out << "  \"hostCodePath\": \"" << json_escape((package_dir(data_root, rec.package)
              / "base.apk").string()) << "\",\n";
    out << "  \"apkSha256\": \"" << rec.apk_sha256 << "\",\n";
    out << "  \"apkSize\": " << rec.apk_size << ",\n";
    out << "  \"installedAt\": \"" << rec.installed_at << "\",\n";
    out << "  \"installLayout\": \"MiniAndroid deterministic package store "
           "(F-NEW-231; AOSP /data/app law, deterministic mapping deviation)\"\n";
    out << "}\n";
    return out.str();
}

// Write package.json into an arbitrary GENERATION directory (staging or
// live). F-NEW-376: the staged record is written BEFORE promotion and moves
// with the directory — a record is never written into a live generation
// separately from its code bytes.
bool write_record_to(const std::filesystem::path& gen_dir,
                     const std::string& data_root, const PackageRecord& rec) {
    std::error_code ec;
    std::filesystem::create_directories(gen_dir, ec);
    if (ec) return false;
    std::ofstream out((gen_dir / "package.json").string(),
                      std::ios::binary | std::ios::trunc);
    if (!out.is_open()) return false;
    out << record_json_body(data_root, rec);
    return out.good();
}

bool write_record(const PackageRecord& rec, const std::string& data_root) {
    // App-private dirs (AOSP /data/data/<pkg> family law; F-NEW-234 aligns
    // the runtime Context family with this exact layout — code_cache and
    // no_backup are created at first Context use on AOSP; eager here).
    std::error_code ec;
    for (const char* sub : {"files", "cache", "shared_prefs", "databases",
                            "code_cache", "no_backup"}) {
        std::filesystem::create_directories(
            std::filesystem::path(data_root) / "data" / "data" / rec.package / sub, ec);
    }
    return write_record_to(package_dir(data_root, rec.package), data_root, rec);
}

} // namespace pkgstore

int cmd_install(const std::string& apk_path, const std::string& data_root,
                bool verbose) {
    std::cout << "[*] Installing APK: " << apk_path << "\n";
    if (data_root.empty()) {
        std::cerr << "[ERROR] install requires --data-root <dir> (the MiniAndroid "
                     "package store root)\n";
        return 1;
    }
    apk::ApkParser parser;
    parser.set_verbose(verbose);
    auto info = parser.parse(apk_path);
    if (!info.is_valid) {
        std::cerr << "[ERROR] Failed to parse APK: " << info.validation_error << "\n";
        return 1;
    }
    if (info.package_name.empty()) {
        std::cerr << "[ERROR] Manifest has no package name — cannot install\n";
        return 1;
    }
    bool sha_ok = false;
    std::string sha = pkgstore::sha256_file(apk_path, &sha_ok);
    if (!sha_ok) {
        std::cerr << "[ERROR] SHA-256 of APK could not be computed\n";
        return 1;
    }
    std::error_code ec;
    unsigned long long size = std::filesystem::file_size(apk_path, ec);
    if (ec) size = 0;
    std::time_t now = std::time(nullptr);
    char ts[32];
    std::strftime(ts, sizeof(ts), "%Y-%m-%dT%H:%M:%SZ", std::gmtime(&now));

    pkgstore::PackageRecord rec;
    rec.package = info.package_name;
    rec.version_name = info.version_name;
    rec.version_code = info.version_code;
    rec.main_activity = info.main_activity_full;
    rec.permissions = info.permissions;
    rec.apk_sha256 = sha;
    rec.apk_size = size;
    rec.installed_at = ts;
    rec.min_sdk = info.min_sdk_version;
    rec.target_sdk = info.target_sdk_version;

    // ── F-NEW-376 INSTALL ATOMICITY LAW: staging + one-generation promotion.
    // AOSP PMS law: a package generation (code bytes + identity metadata +
    // native libs) is BUILT in a staging area and committed as ONE unit.
    // A failed install leaves the previous committed generation untouched
    // and usable; a successful install leaves code bytes and identity
    // metadata from the SAME generation. Two independent file renames are
    // NOT a transaction — the unit of atomicity is the whole package
    // DIRECTORY:
    //   <store>/data/app/<pkg>             committed (live) generation —
    //                                      the ONLY path readers resolve
    //   <store>/data/app/.staging/<tag>    generation under construction
    //   <store>/data/app/.trash/<tag>      parked old generation (update)
    // Fresh install: ONE rename(staging → live) is the atomic commit point.
    // Update: park old → promote new → drop parked. Any promotion failure
    // rolls the parked old generation back to live. POSIX rename cannot
    // replace an existing non-empty directory (ENOTEMPTY), so the park step
    // is mandatory on update; the park→promote window is closed by rollback
    // on every error path (proven by fault injection at each boundary).
    // Deterministic fault-injection capability (test-only, env-gated,
    // generic — no package conditionals):
    //   MINIANDROID_INSTALL_FAULT=stage_copy|stage_hash|record_write|
    //     lib_extract|promote|promote_mid|cleanup
    //   (promote = fail BEFORE the commit rename(s); promote_mid = update
    //    only — fail AFTER park-old, BEFORE promote-new, exercising the
    //    rollback; cleanup = commit succeeded, parked-trash removal skipped).
    const char* fault_env = std::getenv("MINIANDROID_INSTALL_FAULT");
    auto fault_active = [&](const char* name) {
        return fault_env && std::string(fault_env) == name;
    };
    auto store = pkgstore::store_root(data_root);
    auto live_dir = pkgstore::package_dir(data_root, rec.package);
    auto staging_root = store / ".staging";
    auto trash_root = store / ".trash";
    char stage_tag[48];
    snprintf(stage_tag, sizeof(stage_tag), "%ld", (long)getpid());
    auto stage_dir = staging_root / (rec.package + "." + stage_tag);
    std::error_code sec;
    std::filesystem::create_directories(staging_root, sec);
    if (sec) {
        std::cerr << "[ERROR] staging root create failed: " << sec.message() << "\n";
        return 1;
    }
    std::filesystem::create_directories(stage_dir, sec);
    if (sec) {
        std::cerr << "[ERROR] staging dir create failed: " << sec.message() << "\n";
        return 1;
    }
    auto discard_staging = [&](const std::string& why) {
        std::error_code dec;
        std::filesystem::remove_all(stage_dir, dec);
        std::cerr << "[ERROR] " << why << "\n"
                  << "[ERROR] Staging discarded — committed generation untouched\n";
        return 1;
    };

    // Stage 1: copy the APK into STAGING (never onto the live generation).
    if (fault_active("stage_copy"))
        return discard_staging(
            "F-NEW-376 fault-injection 'stage_copy' activated (staged copy skipped)");
    auto staged_apk = stage_dir / "base.apk";
    std::filesystem::copy_file(apk_path, staged_apk,
                               std::filesystem::copy_options::overwrite_existing,
                               sec);
    if (sec) return discard_staging("Staged APK copy failed: " + sec.message());
    // Stage 2: staged-bytes integrity — the gate must see the REAL bytes.
    if (fault_active("stage_hash")) {
        // Positive control: flip one staged byte so the integrity check
        // genuinely fails (fault-injected corruption, not a simulated skip).
        FILE* cf = fopen(staged_apk.string().c_str(), "r+b");
        if (cf) {
            fseek(cf, 0, SEEK_END);
            long sz = ftell(cf);
            if (sz > 0) {
                fseek(cf, sz / 2, SEEK_SET);
                int b = fgetc(cf);
                fseek(cf, sz / 2, SEEK_SET);
                fputc(b == EOF ? 0xFF : (b ^ 0xFF), cf);
            }
            fclose(cf);
        }
    }
    {
        bool st_ok = false;
        std::string st_sha = pkgstore::sha256_file(staged_apk.string(), &st_ok);
        if (!st_ok || st_sha != sha)
            return discard_staging(
                "Staged base.apk integrity check FAILED (sha mismatch)");
    }
    // Stage 3: identity record — written INTO STAGING, describing the live
    // location it will occupy after promotion (shared body writer law).
    if (fault_active("record_write"))
        return discard_staging(
            "F-NEW-376 fault-injection 'record_write' activated (staged record write skipped)");
    if (!pkgstore::write_record_to(stage_dir, data_root, rec))
        return discard_staging("Staged package.json write failed");
    // Stage 4: native library extraction into the STAGED generation — moves
    // with the directory at promotion; extraction never touches the live
    // generation (the old gap: a mid-extraction failure left partial live
    // state; now it discards staging only).
    if (fault_active("lib_extract"))
        return discard_staging(
            "F-NEW-376 fault-injection 'lib_extract' activated (staged code+record complete, before promotion)");
    // #371 PHASE B2 ABI-scoped extraction law (retained): install extracts
    // ONE ABI's lib/ tree — the device's preferred ABI present in the APK
    // (x86_64 host-EXECUTABLE, x86, arm64-v8a/armeabi-v7a extraction-only
    // for provenance; load attempts report the REAL dlopen refusal).
    // Extracted bytes are REAL (entry-extracted + verified); the manifest
    // lives in native_libs.json beside package.json. F-NEW-376: extraction
    // lands in the STAGED generation and moves with the directory rename.
    std::string primary_abi;
    std::vector<std::pair<std::string, unsigned long long>> extracted;
    {
        static const char* kAbiOrder[] = {"x86_64", "x86", "arm64-v8a",
                                          "armeabi-v7a"};
        std::vector<std::string> libs = info.native_libraries;
        if (libs.empty()) {
            for (const auto& e : info.all_entries)
                if (e.rfind("lib/", 0) == 0 && e.size() > 3 &&
                    e.compare(e.size() - 3, 3, ".so") == 0)
                    libs.push_back(e);
        }
        for (const char* abi : kAbiOrder) {
            std::string prefix = std::string("lib/") + abi + "/";
            std::vector<std::string> sel;
            for (const auto& l : libs)
                if (l.rfind(prefix, 0) == 0) sel.push_back(l);
            if (sel.empty()) continue;
            primary_abi = abi;
            auto lib_dir = stage_dir / "lib" / abi;
            std::error_code lex;
            std::filesystem::create_directories(lib_dir, lex);
            bool extract_ok = true;
            for (const auto& entry : sel) {
                std::vector<uint8_t> bytes =
                    parser.extract_entry(apk_path, entry);
                if (bytes.empty()) { extract_ok = false; continue; }
                auto slash = entry.rfind('/');
                std::string fname = slash == std::string::npos
                                        ? entry
                                        : entry.substr(slash + 1);
                auto dstp = lib_dir / fname;
                FILE* of = fopen(dstp.string().c_str(), "wb");
                if (!of) { extract_ok = false; continue; }
                size_t wn = fwrite(bytes.data(), 1, bytes.size(), of);
                fclose(of);
                if (wn != bytes.size()) { extract_ok = false; continue; }
                extracted.emplace_back(entry, (unsigned long long)bytes.size());
            }
            if (!extract_ok)
                std::cerr << "[WARN] native lib extraction incomplete for "
                          << abi << "\n";
            break;  // AOSP: ONE ABI per install
        }
        // Machine-readable extraction manifest (native_libs.json) — staged
        // alongside the code bytes it describes (same-generation law).
        auto nl_path = stage_dir / "native_libs.json";
        std::ofstream nl(nl_path.string());
        if (nl) {
            nl << "{\n  \"primaryAbi\": \""
               << pkgstore::json_escape(primary_abi) << "\",\n";
            nl << "  \"nativeLibraryDir\": \"/data/app/"
               << pkgstore::json_escape(rec.package) << "/lib/"
               << pkgstore::json_escape(primary_abi) << "\",\n";
            nl << "  \"extracted\": [\n";
            for (size_t i = 0; i < extracted.size(); ++i) {
                nl << "    {\"entry\": \""
                   << pkgstore::json_escape(extracted[i].first)
                   << "\", \"size\": " << extracted[i].second << "}"
                   << (i + 1 < extracted.size() ? "," : "") << "\n";
            }
            nl << "  ],\n  \"count\": " << extracted.size() << "\n}\n";
        }
    }
    // ── Stage 5: PROMOTION — the atomic generation switch.
    bool live_exists = std::filesystem::exists(live_dir, sec);
    if (!live_exists) {
        // FRESH install: ONE rename is the whole commit — atomic.
        if (fault_active("promote") || fault_active("promote_mid"))
            return discard_staging(
                "F-NEW-376 fault-injection activated before fresh-install rename (no committed generation existed)");
        std::filesystem::rename(stage_dir, live_dir, sec);
        if (sec)
            return discard_staging("Promotion rename failed: " + sec.message());
    } else {
        // UPDATE: park old → promote new → drop parked; ANY failure rolls
        // the parked old generation back to live.
        if (fault_active("promote"))
            return discard_staging(
                "F-NEW-376 fault-injection 'promote' activated before update commit renames (live generation untouched)");
        auto trash_dir = trash_root / (rec.package + "." + stage_tag);
        std::filesystem::create_directories(trash_root, sec);
        if (sec)
            return discard_staging("Trash root create failed: " + sec.message());
        std::filesystem::rename(live_dir, trash_dir, sec);
        if (sec)
            return discard_staging("Park-old rename failed: " + sec.message() +
                                   " (live generation untouched)");
        if (fault_active("promote_mid")) {
            // The window state: old parked, new staged. Roll back.
            std::error_code rrec;
            std::filesystem::rename(trash_dir, live_dir, rrec);
            if (rrec) {
                std::cerr << "[ERROR] ROLLBACK FAILED — previous generation preserved at "
                          << trash_dir.string() << "\n";
                std::filesystem::remove_all(stage_dir, rrec);
                return 1;
            }
            return discard_staging(
                "F-NEW-376 fault-injection 'promote_mid' activated — ROLLED BACK to previous generation");
        }
        std::filesystem::rename(stage_dir, live_dir, sec);
        if (sec) {
            std::error_code rrec;
            std::filesystem::rename(trash_dir, live_dir, rrec);
            if (rrec) {
                std::cerr << "[ERROR] ROLLBACK FAILED — previous generation preserved at "
                          << trash_dir.string() << " (live path empty)\n";
                std::filesystem::remove_all(stage_dir, rrec);
                return 1;
            }
            return discard_staging("Promotion rename failed: " + sec.message() +
                                   " — ROLLED BACK to previous generation");
        }
        if (fault_active("cleanup")) {
            std::cerr << "[WARN] F-NEW-376 fault-injection 'cleanup' activated — committed generation is the NEW one; parked trash not removed\n";
        } else {
            std::error_code cec;
            std::filesystem::remove_all(trash_dir, cec);
            if (cec)
                std::cerr << "[WARN] parked-generation cleanup failed: "
                          << cec.message() << "\n";
        }
    }
    // Post-commit: app-private data scaffolding (AOSP first-Context law) —
    // idempotent, package-owned, no identity impact. Moved here from the
    // record writer: data dirs appear only after the generation commits.
    for (const char* sub : {"files", "cache", "shared_prefs", "databases",
                            "code_cache", "no_backup"}) {
        std::filesystem::create_directories(
            std::filesystem::path(data_root) / "data" / "data" / rec.package / sub,
            sec);
    }
    auto committed_apk = live_dir / "base.apk";
    std::cout << "\n=== Install Result ===\n\n";
    std::cout << "{\n";
    std::cout << "  \"install\": \"SUCCESS\",\n";
    std::cout << "  \"package\": \"" << pkgstore::json_escape(rec.package) << "\",\n";
    std::cout << "  \"versionName\": \"" << pkgstore::json_escape(rec.version_name)
              << "\",\n";
    std::cout << "  \"versionCode\": " << rec.version_code << ",\n";
    std::cout << "  \"codePath\": \"/data/app/"
              << pkgstore::json_escape(rec.package) << "/base.apk\",\n";
    std::cout << "  \"hostCodePath\": \"" << pkgstore::json_escape(committed_apk.string()) << "\",\n";
    std::cout << "  \"apkSha256\": \"" << sha << "\",\n";
    std::cout << "  \"apkSize\": " << size << ",\n";
    std::cout << "  \"installedAt\": \"" << ts << "\"\n";
    std::cout << ", \"installAtomicity\": \"F-NEW-376 staged-generation promotion\"\n";
    std::cout << ", \"nativePrimaryAbi\": \""
              << pkgstore::json_escape(primary_abi) << "\"\n";
    std::cout << ", \"nativeLibsExtracted\": " << extracted.size() << "\n";
    std::cout << "}\n";
    std::cout << "\n[+] Installed. Post-install identity = package name + data-root only.\n";
    return 0;
}

// UNINSTALL SEMANTICS (AOSP PackageManager.deletePackage law): the package
// leaves the store COMPLETELY — codePath (base.apk), its package record, the
// internal data tree (/data/data/<pkg>) and the external app dirs
// (/storage/emulated/0/Android/<data|media|obb>/<pkg>). Any OTHER package's
// trees must remain byte-identical (package isolation). Generic: no package
// conditionals; the package identity comes from --package alone.
struct UninstallReport {
    bool found = false;
    std::vector<std::string> removed;
    std::vector<std::string> absent;   // legal: tree never created by any run
    std::vector<std::string> errors;
};

static void uninstall_remove_tree(const std::filesystem::path& p,
                                  const char* label, UninstallReport& rep) {
    std::error_code ec;
    if (!std::filesystem::exists(p, ec)) {
        rep.absent.push_back(std::string(label) + "=" + p.string());
        return;
    }
    std::filesystem::remove_all(p, ec);
    if (ec) {
        rep.errors.push_back(std::string(label) + "=" + ec.message());
        return;
    }
    if (std::filesystem::exists(p, ec)) {
        rep.errors.push_back(std::string(label) + "=still-present-after-remove_all");
        return;
    }
    rep.removed.push_back(std::string(label) + "=" + p.string());
}

int cmd_uninstall(const std::string& package, const std::string& data_root) {
    namespace fs = std::filesystem;
    if (data_root.empty() || package.empty()) {
        std::cerr << "[ERROR] uninstall requires --package <pkg> --data-root <dir>\n";
        return 1;
    }
    // Identity honesty: only a package that is actually installed (record or
    // codePath present) may be uninstalled — mirrors PMS NAME_NOT_FOUND.
    auto code_dir = pkgstore::package_dir(data_root, package);
    std::error_code ec;
    bool has_record = fs::exists(pkgstore::package_json(data_root, package), ec);
    bool has_code = fs::exists(code_dir / "base.apk", ec);
    if (!has_record && !has_code) {
        std::cout << "{\n  \"uninstall\": \"NOT_INSTALLED\",\n  \"package\": \""
                  << pkgstore::json_escape(package) << "\"\n}\n";
        return 2;
    }
    UninstallReport rep;
    rep.found = true;
    uninstall_remove_tree(code_dir, "codePath", rep);                       // /data/app/<pkg>
    uninstall_remove_tree(pkgstore::package_json(data_root, package),
                          "packageRecord", rep);                            // package.json
    uninstall_remove_tree(fs::path(data_root) / "data" / "data" / package,
                          "internalData", rep);                             // /data/data/<pkg>
    // External app dirs (all three AOSP families under the virtual external
    // root; absent trees are legal and reported as such).
    for (const char* fam : {"Android/data", "Android/media", "Android/obb"}) {
        uninstall_remove_tree(fs::path(data_root) / "storage" / "emulated" / "0" /
                              fs::path(fam) / package, fam, rep);
    }
    std::cout << "{\n  \"uninstall\": \""
              << (rep.errors.empty() ? "SUCCESS" : "ERROR") << "\",\n";
    std::cout << "  \"package\": \"" << pkgstore::json_escape(package) << "\",\n";
    std::cout << "  \"removed\": [";
    for (size_t i = 0; i < rep.removed.size(); i++)
        std::cout << (i ? ", ":"") << "\"" << pkgstore::json_escape(rep.removed[i]) << "\"";
    std::cout << "],\n";
    std::cout << "  \"absent\": [";
    for (size_t i = 0; i < rep.absent.size(); i++)
        std::cout << (i ? ", ":"") << "\"" << pkgstore::json_escape(rep.absent[i]) << "\"";
    std::cout << "]\n}\n";
    return rep.errors.empty() ? 0 : 1;
}

int cmd_list_packages(const std::string& data_root) {
    if (data_root.empty()) {
        std::cerr << "[ERROR] list-packages requires --data-root <dir>\n";
        return 1;
    }
    std::error_code ec;
    auto root = pkgstore::store_root(data_root);
    if (!std::filesystem::exists(root, ec)) {
        std::cout << "[]\n";
        return 0;
    }
    std::vector<std::string> packages;
    for (auto it = std::filesystem::directory_iterator(root, ec);
         it != std::filesystem::directory_iterator(); ++it) {
        // F-NEW-376: dot-prefixed store internals (.staging/.trash) are
        // generation machinery, never packages — a package name cannot
        // start with '.'; readers resolve only committed generations.
        std::string name = it->path().filename().string();
        if (it->is_directory(ec) && !name.empty() && name[0] != '.')
            packages.push_back(name);
    }
    std::sort(packages.begin(), packages.end());
    std::cout << "[\n";
    for (size_t i = 0; i < packages.size(); i++) {
        std::ifstream in(pkgstore::package_json(data_root, packages[i]).string());
        std::stringstream ss; ss << in.rdbuf();
        std::cout << "  {\"package\": \"" << pkgstore::json_escape(packages[i])
                  << "\", \"record\": ";
        std::string body = ss.str();
        while (!body.empty() && (body.back() == '\n' || body.back() == '\r'))
            body.pop_back();
        std::cout << (body.empty() ? "null" : body) << "}";
        if (i + 1 < packages.size()) std::cout << ",";
        std::cout << "\n";
    }
    std::cout << "]\n";
    return 0;
}

// ═══════════════════════════════════════════════════════════════════════
// IAPK CAMPAIGN — pkgaudit: reusable INSTALLED-APP AUDIT capability.
// Takes --package <pkg> --data-root <dir> and produces a machine-readable
// audit of the installed state — identity, codePath, integrity re-hash,
// and a recursive inventory of the package-owned filesystem. Generic for
// ANY installed APK; no package-specific logic anywhere.
// ═══════════════════════════════════════════════════════════════════════
int cmd_pkg_audit(const std::string& package, const std::string& data_root) {
    if (data_root.empty() || package.empty()) {
        std::cerr << "[ERROR] pkgaudit requires --package <pkg> --data-root <dir>\n";
        return 1;
    }
    namespace fs = std::filesystem;
    auto code_dir = pkgstore::package_dir(data_root, package);
    auto base_apk = code_dir / "base.apk";
    auto data_dir = fs::path(data_root) / "data" / "data" / package;
    if (!fs::exists(base_apk)) {
        std::cerr << "[ERROR] Package not installed: " << package << " (looked for "
                  << base_apk.string() << ")\n";
        return 1;
    }

    std::cout << "{\n";
    std::cout << "  \"audit\": \"INSTALLED_APP_AUDIT\",\n";
    std::cout << "  \"package\": \"" << pkgstore::json_escape(package) << "\",\n";

    // Identity: the package.json record (verbatim) + integrity re-hash.
    std::ifstream rec(pkgstore::package_json(data_root, package).string());
    if (rec.is_open()) {
        std::stringstream ss; ss << rec.rdbuf();
        std::string body = ss.str();
        while (!body.empty() && (body.back() == '\n' || body.back() == '\r'))
            body.pop_back();
        std::cout << "  \"record\": " << body << ",\n";
    } else {
        std::cout << "  \"record\": null,\n";
    }
    bool sha_ok = false;
    std::string live_sha = pkgstore::sha256_file(base_apk.string(), &sha_ok);
    std::cout << "  \"codePath\": \"/data/app/"
              << pkgstore::json_escape(package) << "/base.apk\",\n";
    std::cout << "  \"hostCodePath\": \"" << pkgstore::json_escape(base_apk.string())
              << "\",\n";
    std::cout << "  \"liveBaseApkSha256\": \"" << live_sha << "\",\n";

    // Recursive inventory of both package-owned trees.
    auto audit_tree = [&](const char* label, const fs::path& root) {
        unsigned long long files = 0, dirs = 0, bytes = 0;
        std::map<std::string, unsigned long long> exts;
        std::vector<std::pair<unsigned long long, std::string>> largest;
        if (fs::exists(root)) {
            std::error_code walk_ec;
            for (auto it = fs::recursive_directory_iterator(
                     root, fs::directory_options::skip_permission_denied, walk_ec);
                 it != fs::recursive_directory_iterator();
                 it.increment(walk_ec)) {
                std::error_code ec;
                if (it->is_directory(ec)) { dirs++; continue; }
                if (!it->is_regular_file(ec)) continue;
                files++;
                unsigned long long sz = it->file_size(ec);
                if (!ec) bytes += sz;
                largest.emplace_back(sz, it->path().string());
                std::string ext = it->path().extension().string();
                for (auto& c : ext) c = std::tolower(static_cast<unsigned char>(c));
                exts[ext.empty() ? "<none>" : ext]++;
            }
        }
        std::sort(largest.rbegin(), largest.rend());
        std::cout << "  \"" << label << "\": {\n";
        std::cout << "    \"root\": \"" << pkgstore::json_escape(root.string())
                  << "\",\n";
        std::cout << "    \"exists\": " << (fs::exists(root) ? "true" : "false")
                  << ",\n";
        std::cout << "    \"files\": " << files << ", \"dirs\": " << dirs
                  << ", \"bytes\": " << bytes << ",\n";
        std::cout << "    \"extHistogram\": {";
        bool first = true;
        for (const auto& [e, n] : exts) {
            if (!first) std::cout << ", ";
            std::cout << "\"" << pkgstore::json_escape(e) << "\": " << n;
            first = false;
        }
        std::cout << "},\n";
        std::cout << "    \"largestFiles\": [";
        first = true;
        for (size_t i = 0; i < largest.size() && i < 5; i++) {
            if (!first) std::cout << ", ";
            bool ok = false;
            std::string h = pkgstore::sha256_file(largest[i].second, &ok);
            std::cout << "\n      {\"path\": \""
                      << pkgstore::json_escape(largest[i].second)
                      << "\", \"size\": " << largest[i].first
                      << ", \"sha256\": \"" << h << "\"}";
            first = false;
        }
        std::cout << (first ? "" : "\n    ") << "]\n";
        std::cout << "  }";
    };
    audit_tree("codeTree", code_dir);
    std::cout << ",\n";
    audit_tree("dataTree", data_dir);
    std::cout << "\n}\n";
    return 0;
}

int cmd_run(const std::string& apk_path, const runtime::ExecutionConfig& config,
            const std::string& package_hint = std::string()) {
    std::cout << "[*] Running APK: " << apk_path << std::endl;
    std::cout << "[*] Output directory: " << config.output_directory << std::endl;

    // S188 W2 (user directive): THE ALLEY LAW — determine which route the
    // app takes BEFORE execution. A Java app must not pass through the
    // HTML5 alley; an MKV app must not be pushed through an MP4 substitute.
    // The profile is static evidence only (UNOBSERVED != PASS).
    runtime::RouteLaw::instance().load_for_apk(apk_path, package_hint);
    
    // S108 ROOT-018: register the JNI bridge on THIS path too (previously
    // only ApplicationRuntime::execute_on_create did it — a different
    // pipeline; here every native call was "no handler registered").
    miniandroid::jni::JNIBridge::instance().register_default_stubs();
    miniandroid::jni::telegram_sqlite::register_all();
    
    // M3 FINDING-012: apply the app-data root law BEFORE any storage
    // consumer initializes. Precedence: --data-root > MINIANDROID_DATA_ROOT
    // > process default ("runtime/data", CWD-relative, back-compat).
    if (!config.data_root.empty()) {
        Storage::set_app_data_root(config.data_root);
    } else if (const char* env_root = std::getenv("MINIANDROID_DATA_ROOT");
               env_root && *env_root) {
        Storage::set_app_data_root(env_root);
    }
    runtime::ExecutionEngine engine;
    // EXP-086 Phase 7 (B4 FIX): Set up ShadowRegistry so Handler/Looper
    // dispatch is wired up. Without this, Handler.post() calls during
    // onCreate are silently dropped.
    // EXP-087 Phase 3 (B2 FIX): Also set APK path on ActivityShadow so
    // setContentView(int) can find layout_cache.json.
    // EXP-092+ FIX: Register CollectionShadow so HashMap.put/get actually
    // store and retrieve entries. Without CollectionShadow, HashMap.put is
    // a silent no-op and HashMap.get always returns null. This breaks
    // Telegram's PhoneView.setCountry which calls HashMap.get("US") to
    // look up the country code — without CollectionShadow, the get returns
    // null, setCountry returns early, countryState stays at 1, and
    // onNextPressed takes the needShowAlert side path instead of reaching
    // auth.sendCode.
    framework::ShadowRegistry shadow_registry;
    // MASTER CAMPAIGN FIX (F20 §23): ONE canonical platform shadow list.
    // This registry previously held a REDUCED shadow set (no ThreadShadow,
    // LooperShadow, ArchTaskExecutorShadow) while ApplicationRuntime built a
    // FULL one — whichever registry won DalvikExecutionEngine::
    // set_shadow_registry left the other's shadows invisible. On this path
    // the androidx main-thread identity chain
    // (Looper.getMainLooper().getThread() == Thread.currentThread()) then
    // fell to the legacy bridge with mismatching object ids and every
    // LifecycleRegistry.enforceMainThreadIfNeeded call threw
    // IllegalStateException (fr.neamar.kiss v224 = motivating failure).
    framework::register_platform_shadows(shadow_registry);
    auto* handler_shadow = shadow_registry.find_as<framework::HandlerShadow>();
    // F-NEW-621 (S200 device-clock law): the DEVICE == the data-root.
    // Read the persisted boot base so SystemClock.elapsedRealtime() is
    // monotonic across runs sharing this data-root (AOSP: shared
    // monotonic since device boot). Fresh store == fresh device boot
    // (base 0) — deterministic reruns stay byte-identical.
    if (handler_shadow && !config.data_root.empty()) {
        int64_t device_boot_base = 0;
        std::ifstream dcin(std::filesystem::path(config.data_root)
                           / "data" / "system" / "device_clock");
        if (dcin) dcin >> device_boot_base;
        handler_shadow->set_device_boot_base_ms(device_boot_base);
        std::cout << "[DEVICE-CLOCK] boot_base=" << device_boot_base
                  << "ms (device=" << config.data_root << ")" << std::endl;
    }
    auto* view_shadow = shadow_registry.find_as<framework::ViewShadow>();
    auto* dialog_shadow = shadow_registry.find_as<framework::DialogShadow>();
    auto* array_adapter_shadow = shadow_registry.find_as<framework::ArrayAdapterShadow>();
    auto* canvas_shadow = shadow_registry.find_as<framework::CanvasShadow>();
    auto* activity_shadow = shadow_registry.find_as<framework::ActivityShadow>();
    auto* collection_shadow = shadow_registry.find_as<framework::CollectionShadow>();
    if (activity_shadow) {
        activity_shadow->set_apk_path(apk_path);
    }
    (void)handler_shadow; (void)view_shadow; (void)collection_shadow; (void)dialog_shadow; (void)array_adapter_shadow; (void)canvas_shadow;
    engine.set_shadow_registry(&shadow_registry);
    // F-083: execute on the ART-sized stack (see the runner's comment).
    auto result = run_on_art_sized_stack(engine, apk_path, config);
    
    std::cout << "\n=== Execution Result ===\n\n";
    
    switch (result.status) {
        case runtime::ExecutionStatus::SUCCESS:
            std::cout << "Status: SUCCESS ✅\n";
            break;
        case runtime::ExecutionStatus::PARTIAL_SUCCESS:
            std::cout << "Status: PARTIAL SUCCESS ⚠️\n";
            break;
        case runtime::ExecutionStatus::FAILURE:
            std::cout << "Status: FAILURE ❌\n";
            break;
        case runtime::ExecutionStatus::CRASH:
            std::cout << "Status: CRASH 💥\n";
            break;
    }
    
    std::cout << "\nMessage: " << result.status_message << "\n\n";
    std::cout << "--- Metrics ---\n";
    std::cout << "API Calls: " << result.metrics.api_calls_count << "\n";
    std::cout << "Frames Rendered: " << result.metrics.frames_rendered << "\n";
    std::cout << "Execution Time: " << result.metrics.duration_ms << "ms\n";
    std::cout << "Errors: " << result.metrics.errors_count << "\n";
    std::cout << "Warnings: " << result.metrics.warnings_count << "\n\n";
    
    if (!result.screenshot_path.empty()) {
        std::cout << "Screenshot: " << result.screenshot_path << "\n";
    }
    if (!result.report_path.empty()) {
        std::cout << "Report: " << result.report_path << "\n";
    }
    
    // F-NEW-621: persist the device clock (boot base + final local now) so
    // the next run on this data-root boots on a non-rewinding clock.
    // Monotone guard: only write when it advances the device clock.
    if (handler_shadow && !config.data_root.empty()) {
        std::filesystem::path sysdir = std::filesystem::path(config.data_root)
                                       / "data" / "system";
        std::error_code fs_ec;
        std::filesystem::create_directories(sysdir, fs_ec);
        int64_t total = handler_shadow->device_now_ms();
        int64_t prev = 0;
        std::ifstream dcin(sysdir / "device_clock");
        if (dcin) dcin >> prev;
        if (total > prev) {
            std::ofstream dcout(sysdir / "device_clock", std::ios::trunc);
            dcout << total;
            std::cout << "[DEVICE-CLOCK] persist=" << total
                      << "ms (prev=" << prev << ")" << std::endl;
        }
    }

    return (result.status == runtime::ExecutionStatus::SUCCESS) ? 0 : 1;
}

int main(int argc, char* argv[]) {
    // S100 §3/§7 (issue #345): every signal death must leave an evidence
    // block (signal, fault addr, last DEX ops, native frames) — never a
    // silent mystery. Installed before any runtime work.
    CrashForensics::install();
    // ── M3c LANE-B (#475): the std::bad_alloc throw-site catcher. The
    // terminate→abort chain unwinds the thrower before the S100 handler
    // runs, so the crash block shows only glibc frames. A new-handler runs
    // INSIDE the throwing allocation: log the marker and abort so the S100
    // backtrace captures the REAL allocation site's call chain.
    std::set_new_handler([] {
        std::cerr << "[LANE-B-NEW] operator new OUT OF MEMORY — full "
                     "backtrace below (raw addresses, symbolize offline):"
                  << std::endl;
        void* nb_frames[128];
        int nb_nf = backtrace(nb_frames, 128);
        for (int nb_i = 0; nb_i < nb_nf; ++nb_i)
            std::cerr << "  [NB] #" << nb_i << " " << nb_frames[nb_i]
                      << std::endl;
        abort();
    });
    if (argc < 2) {
        print_usage(argv[0]);
        return 1;
    }
    
    std::string command = argv[1];
    
    // Handle version/help immediately
    if (command == "version" || command == "--version" || command == "-v") {
        print_version();
        return 0;
    }
    
    if (command == "help" || command == "--help" || command == "-h") {
        print_usage(argv[0]);
        return 0;
    }
    
    // Parse options
    runtime::ExecutionConfig config;
    if (std::getenv("MINIANDROID_SAMPLE")) {
        SampleProfiler::inst().start();
        atexit([] { SampleProfiler::inst().stop_and_report(); });
    }
    std::string apk_path;
    bool verbose = false;
    // F-NEW-231: run-by-package (installed state; package identity only).
    std::string run_package;
    // GATE A (issue #370): pkginspect options.
    std::string inspect_what = "all";
    std::string inspect_jsonl;
    std::string inspect_file_io;   // #371 PHASE C: runtime file-IO trace
    std::string inspect_api_trace; // #371 PHASE C: runtime API trace

    // F-107b2 (R-NEW-381, S61): per-instruction tracing is OFF by default
    // (trace_cap=0). The gprof profile showed the always-on InstructionTrace
    // machinery (Clock::now() ×2 per instruction + ring-buffer erase O(n))
    // is a top-2 interpreter cost while its output is a forensic artifact,
    // not primary evidence. Opt in per run: MINIANDROID_TRACE_CAP=<n>.
    if (const char* tc = std::getenv("MINIANDROID_TRACE_CAP"); tc && *tc) {
        unsigned long v = std::strtoul(tc, nullptr, 10);
        config.trace_cap = static_cast<size_t>(v);
        std::cout << "[*] TRACE-CAP enabled (" << v << " instruction traces)" << std::endl;
    }
    if (const char* ac = std::getenv("MINIANDROID_API_TRACE_CAP"); ac && *ac) {
        unsigned long v = std::strtoul(ac, nullptr, 10);
        config.api_call_trace_cap = static_cast<size_t>(v);
        std::cout << "[*] API-TRACE-CAP set to " << v << std::endl;
    }
    
    for (int i = 2; i < argc; i++) {
        std::string arg = argv[i];
        
        if ((arg == "-o" || arg == "--output") && i + 1 < argc) {
            config.output_directory = argv[++i];
        } else if (arg == "-v" || arg == "--verbose") {
            verbose = true;
            config.verbose_logging = true;
        } else if (arg == "--width" && i + 1 < argc) {
            config.screen_width = std::stoi(argv[++i]);
        } else if (arg == "--height" && i + 1 < argc) {
            config.screen_height = std::stoi(argv[++i]);
        } else if (arg == "--text" && i + 1 < argc) {
            config.simulated_text = argv[++i];
        } else if (arg == "--action" && i + 1 < argc) {
            // F-BG-22-LAUNCH-INTENT-1 (ANDROID-RUNTIME-06): the launch
            // Intent ACTION (AOSP `am start -a`). With no --component the
            // manifest launcher activity is still the entry point, but its
            // getIntent() carries this action instead of ACTION_MAIN.
            config.launch_action = argv[++i];
            std::cout << "[*] LAUNCH-ACTION: " << config.launch_action << "\n";
        } else if (arg == "--component" && i + 1 < argc) {
            // AOSP `am start -n <component>`: the named class is the ENTRY
            // point (dotted fqcn; a leading '.' is resolved against the
            // manifest package at launch time).
            config.launch_component = argv[++i];
            std::cout << "[*] LAUNCH-COMPONENT: " << config.launch_component
                      << "\n";
        } else if (arg == "--launch-package" && i + 1 < argc) {
            config.launch_package = argv[++i];
            std::cout << "[*] LAUNCH-PACKAGE: " << config.launch_package << "\n";
        } else if (arg == "--category" && i + 1 < argc) {
            config.launch_categories.push_back(argv[++i]);
            std::cout << "[*] LAUNCH-CATEGORY: " << config.launch_categories.back()
                      << "\n";
        } else if (arg == "--extra" && i + 1 < argc) {
            // Typed extra, AOSP `am start --ei/--el/--es/--ez`:
            //   --extra i:<key>=<int> | l:<key>=<long> | s:<key>=<text>
            //                         | z:<key>=<0|1|true|false>
            // Malformed specs are rejected loudly at launch wiring (the
            // engine counts and reports REJECTED_MALFORMED) — never
            // silently dropped.
            config.launch_extras.push_back(argv[++i]);
            std::cout << "[*] LAUNCH-EXTRA: " << config.launch_extras.back()
                      << "\n";
        } else if (arg == "--click-test") {
            // UNIFIED_011.2 CLICK-TEST: probe every clickable view, verify
            // touch → callback → state change → second frame (§10).
            config.click_test = true;
            std::cout << "[*] CLICK-TEST enabled (dispatch real clicks after first frame)\n";
        } else if (arg == "--trace-ui") {
            // S135 VISUAL RUNTIME BOOT/TRACE LOGGER: render the runtime
            // boot/trace panel onto a COPY of the authoritative frame →
            // trace_overlay.png (the authoritative screenshot stays clean).
            // Default panel; MINIANDROID_TRACE_UI=header/expanded overrides.
            setenv("MINIANDROID_TRACE_UI",
                   getenv("MINIANDROID_TRACE_UI") ? getenv("MINIANDROID_TRACE_UI") : "1",
                   0);
            setenv("MINIANDROID_BOOT_TRACE", "1", 0);
            std::cout << "[*] TRACE-UI enabled (S135 visual runtime trace overlay)\n";
        } else if (arg == "--trace") {
            // S135 machine-readable trace only (trace.jsonl + summary, no UI).
            setenv("MINIANDROID_BOOT_TRACE", "1", 0);
            std::cout << "[*] BOOT-TRACE enabled (S135 runtime event backbone)\n";
        } else if (arg == "--keep-app-data") {
            // S26-W1 fresh-device-per-run opt-out: the default law resets the
            // package's persisted data families (data/data/<pkg> etc.) at the
            // set_context_package bind so every run is a fresh install (the
            // randomix determinism root-cause). This flag keeps leftovers.
            Storage::set_fresh_data_per_run(false);
            std::cout << "[*] KEEP-APP-DATA: persisted package data survives "
                         "across runs (fresh-device-per-run disabled)\n";
        } else if (arg.rfind("--trace-live", 0) == 0) {
            // GP S223 LOG-020 (issue #582): ONE switch enables the EXISTING
            // instrumentation backbones with safe bounded defaults — boot/
            // dispatch events, graphics trace, provenance, file-I/O, frame
            // truth. No new logger: this wires the env switches the systems
            // already read, so one run manifest has every tracer. Optional
            // value: --trace-live=verbose additionally enables per-call
            // typed arguments (CALL-014 typed schema).
            const std::string lvl =
                arg.size() > 12 && arg[12] == '=' ? arg.substr(13) : "1";
            setenv("MINIANDROID_BOOT_TRACE", "1", 0);
            setenv("MINIANDROID_GFX_TRACE", "1", 0);
            setenv("MINIANDROID_GFX_PROVENANCE", "1", 0);
            setenv("MINIANDROID_FILE_IO", "1", 0);  // the switch file_io_trace.h actually reads
            setenv("MINIANDROID_RESOURCE_TRACE", "1", 0);  // S16 §4.4: the resource lifecycle trace
            setenv("MINIANDROID_EXEC_TRACE", "1", 0);  // S17: the DEX exception-event trace
            if (lvl == "verbose") {
                setenv("MINIANDROID_GFX_TRACE_VERBOSE", "1", 0);
                std::cout << "[*] TRACE-LIVE verbose (typed per-call args on)\n";
            } else {
                std::cout << "[*] TRACE-LIVE enabled (bounded default preset: "
                             "boot+gfx+provenance+file-io, failure-first)\n";
            }
        } else if (arg == "--dump-api-trace") {
            // S69 SOURCE-LINKED CAMPAIGN: dump the engine's ApiCallTrace
            // ring to <output>/api_calls.json (live dispatch surface:
            // class.method + descriptor + IMPLEMENTED/STUBBED/MISSING/ERROR
            // status per call). Data source of the API coverage matrix.
            config.dump_api_trace = true;
            std::cout << "[*] DUMP-API-TRACE enabled (api_calls.json after execution)\n";
        } else if (arg == "--dump-view-tree") {
            // S67 FOUNDATION: dump the live ViewShadow tree to
            // <output>/view_tree.json (canonical view→pixel provenance
            // artifact; x/y/w/h/class/text/visibility per node).
            config.dump_view_tree = true;
            std::cout << "[*] DUMP-VIEW-TREE enabled (view_tree.json after final capture)\n";
        } else if (arg == "--max-seconds" && i + 1 < argc) {
            // S60 (R-NEW-380): wall-clock soft budget for the DEX dispatch.
            // Graceful stop identical to the instruction budget — the
            // end-of-run evidence pipeline (screenshot/trace/report) still
            // runs. 0 (default) = disabled.
            config.max_wall_seconds = static_cast<uint64_t>(std::stoul(argv[++i]));
            std::cout << "[*] MAX-SECONDS enabled (" << config.max_wall_seconds
                      << " s wall-clock soft budget)\n";
        } else if (arg == "--max-instructions" && i + 1 < argc) {
            // F-NEW-084 closeout (cont375): session INSTRUCTION BUDGET knob.
            // This is a RESOURCE budget (like --max-seconds), NOT the
            // semantic loop-visit guard — the 50k stale-branch forward-
            // progress law is untouched. Rationale: fairymahjong's
            // Lw4;.<init> tile-atlas scan is a legitimately bounded
            // computation that needs >100M interpreter instructions
            // (progress proven: branch operands advance, full-body PC
            // cycling 145..178/257, RSS grows with real decode; recorded
            // [PROGRESS] evidence). The default 100M budget must remain
            // for ordinary runs; long-running games opt in explicitly.
            config.max_instructions = static_cast<uint64_t>(
                std::stoull(argv[++i]));
            std::cout << "[*] MAX-INSTRUCTIONS enabled ("
                      << config.max_instructions
                      << " instruction budget; loop-visit law unchanged)\n";
        } else if (arg == "--click-count" && i + 1 < argc) {
            // DEMO-CLICK-SEQUENCE: dispatch N sequential clicks (round-robin
            // over all clickable views), re-rendering and saving a PNG frame
            // after each click into <output>/frames/. The state transitions
            // in those frames come from the APK's own DEX logic.
            config.click_count = std::stoi(argv[++i]);
            std::cout << "[*] CLICK-SEQUENCE enabled (" << config.click_count
                      << " clicks, frames saved to <output>/frames/)\n";
        } else if (arg == "--frames" && i + 1 < argc) {
            // TIME-DRIVEN FRAME CAPTURE: advance the Handler virtual clock by
            // --frame-delay per frame, fire every due postDelayed Runnable
            // (self-reposting animation tickers step here), re-render, save.
            // State transitions come from the APK's DEX logic reacting to
            // Looper time. Mutually exclusive with --click-count.
            config.frame_count = std::stoi(argv[++i]);
            std::cout << "[*] FRAME-SEQUENCE enabled (" << config.frame_count
                      << " frames @ +" << config.frame_delay_ms
                      << "ms virtual each, saved to <output>/frames/)\n";
        } else if (arg == "--long-press" && i + 1 < argc) {
            // GOLDEN-02: coordinate-anchored long-press gesture. After the
            // launch frame: hit_test(x,y) → target → 500ms long-press
            // timeout → performLongClick → onLongClick dispatch; consumed
            // long press suppresses the UP click (AOSP View.java law).
            std::string spec = argv[++i];
            auto comma = spec.find(',');
            if (comma == std::string::npos) {
                std::cerr << "[ERROR] --long-press expects <x>,<y> (got \""
                          << spec << "\")\n";
                return 1;
            }
            config.long_press_enabled = true;
            config.long_press_x = std::stoi(spec.substr(0, comma));
            config.long_press_y = std::stoi(spec.substr(comma + 1));
            std::cout << "[*] LONG-PRESS gesture enabled at ("
                      << config.long_press_x << "," << config.long_press_y
                      << ") — frame saved to <output>/frames/\n";
        } else if (arg == "--tap" && i + 1 < argc) {
            // G06 §4/§6: canonical tap gesture through the TouchDispatcher
            // law pipeline: DOWN → pressed frame → UP → queued PerformClick
            // (one-MessageQueue law) → UnsetPressedState → post-click frame.
            std::string spec = argv[++i];
            // S73 F-117 extension: `x,y@frame` fires the tap after frame
            // `frame` renders (scheduled-input cadence). All-or-none: if any
            // tap carries '@', every tap must (validated below).
            int tap_at_frame = -1;
            auto at_sign = spec.rfind('@');
            if (at_sign != std::string::npos) {
                tap_at_frame = std::stoi(spec.substr(at_sign + 1));
                spec = spec.substr(0, at_sign);
            }
            auto comma = spec.find(',');
            if (comma == std::string::npos) {
                std::cerr << "[ERROR] --tap expects <x>,<y> or <x>,<y>@<frame> (got \""
                          << spec << "\")\n";
                return 1;
            }
            config.tap_enabled = true;
            config.tap_sequence.emplace_back(std::stoi(spec.substr(0, comma)),
                                             std::stoi(spec.substr(comma + 1)));
            if (tap_at_frame >= 0)
                config.tap_at_frames.push_back(tap_at_frame);
            if (!config.tap_at_frames.empty() &&
                config.tap_at_frames.size() != config.tap_sequence.size()) {
                std::cerr << "[ERROR] --tap '@frame' is all-or-none: "
                          << config.tap_sequence.size() << " taps but "
                          << config.tap_at_frames.size()
                          << " scheduled frames\n";
                return 1;
            }
            std::cout << "[*] TAP gesture " << config.tap_sequence.size()
                      << " queued at (" << config.tap_sequence.back().first
                      << "," << config.tap_sequence.back().second
                      << (tap_at_frame >= 0
                              ? (") after frame " + std::to_string(tap_at_frame))
                              : "")
                      << ") — frames + touch trace saved to <output>/frames/\n";
        } else if (arg == "--key" && i + 1 < argc) {
            // #835/#859: generic scheduled key press (`<code>[@<frame>]`,
            // default frame 1) — e.g. `--key 23@8` = DPAD_CENTER after
            // frame 8 renders. DOWN then UP through the canonical key
            // pipeline (OnKeyListener -> onKeyDown/onKeyUp), deepest view
            // first, first consumer wins.
            std::string spec = argv[++i];
            int at = 1;
            auto at_sign = spec.rfind('@');
            if (at_sign != std::string::npos) {
                at = std::stoi(spec.substr(at_sign + 1));
                spec = spec.substr(0, at_sign);
            }
            config.scheduled_keys.push_back({at, std::stoi(spec)});
            std::cout << "[*] KEY " << spec << " queued after frame " << at
                      << std::endl;
        } else if (arg == "--menu" && i + 1 < argc) {
            // F-NEW-879 (#124): the classic options-menu key — the
            // hardware MENU press, scheduled like a tap (after frame N
            // renders). Pre-appcompat activities get PhoneWindow's
            // options panel: the app's real onCreateOptionsMenu fills it,
            // every visible item a tappable bottom-anchored panel row.
            config.menu_at_frame = std::stoi(argv[++i]);
            std::cout << "[*] MENU key press queued after frame "
                      << config.menu_at_frame
                      << " — the classic options panel\n";
        } else if (arg == "--ime-submit" && i + 1 < argc) {
            // S18m app-campaign (#766 Mancala lane): the AOSP IME submit
            // contract — type <text> into the EditText-family view holding
            // an OnEditorActionListener, then dispatch
            // onEditorAction(view, IME_ACTION_DONE=6, null KeyEvent)
            // through the real DEX listener. REPEATABLE: each --ime-submit
            // appends one console turn (pits → seeds → moves → game over).
            config.ime_submit_enabled = true;
            config.ime_submit_texts.emplace_back(argv[++i]);
            std::cout << "[*] IME-SUBMIT " << config.ime_submit_texts.size()
                      << ": type \"" << config.ime_submit_texts.back()
                      << "\" + IME_ACTION_DONE (ime_submit.json + frames)\n";
        } else if (arg == "--type" && i + 1 < argc) {
            // F-NEW-776d (#738 F614 re-derivation, M29): type <text> into
            // the first EditText-family view through the generic
            // dispatch_text_input_by_class channel (the F614 --type law:
            // "an interactive app whose only input is a text field could
            // not be tested end to end" — re-derived from the published
            // spec; the original commit 484bc3da never reached main).
            // REPEATABLE: each --type appends one typing turn.
            config.type_enabled = true;
            config.type_texts.emplace_back(argv[++i]);
            std::cout << "[*] TYPE " << config.type_texts.size()
                      << ": type \"" << config.type_texts.back()
                      << "\" into the EditText (type_input.json + frames)\n";
        } else if (arg == "--swipe" && i + 1 < argc) {
            // S129 (R-NEW-425/426): generic swipe/drag gesture through the
            // TouchDispatcher law pipeline. DOWN at (x1,y1), N MOVEs at 16ms
            // virtual intervals (60Hz) (linear interpolation), UP at (x2,y2).
            // `x1,y1,x2,y2@frame` schedules the fire frame (F-117 cadence).
            std::string spec = argv[++i];
            int swipe_at_frame = 2;
            auto at_sign = spec.rfind('@');
            if (at_sign != std::string::npos) {
                swipe_at_frame = std::stoi(spec.substr(at_sign + 1));
                spec = spec.substr(0, at_sign);
            }
            std::vector<int> vals;
            size_t pos = 0;
            while (vals.size() < 4) {
                auto comma = spec.find(',', pos);
                if (comma == std::string::npos) {
                    vals.push_back(std::stoi(spec.substr(pos)));
                    break;
                }
                vals.push_back(std::stoi(spec.substr(pos, comma - pos)));
                pos = comma + 1;
            }
            if (vals.size() != 4) {
                std::cerr << "[ERROR] --swipe expects x1,y1,x2,y2[@frame] (got \""
                          << argv[i] << "\")\n";
                return 1;
            }
            config.swipe_enabled = true;
            config.swipe_x1 = vals[0];
            config.swipe_y1 = vals[1];
            config.swipe_x2 = vals[2];
            config.swipe_y2 = vals[3];
            config.swipe_at_frame = swipe_at_frame;
            std::cout << "[*] SWIPE gesture queued (" << vals[0] << "," << vals[1]
                      << ") -> (" << vals[2] << "," << vals[3] << ") after frame "
                      << swipe_at_frame << " — frames + touch trace saved to <output>/frames/\n";
        } else if (arg == "--frame-delay" && i + 1 < argc) {
            config.frame_delay_ms = std::stoi(argv[++i]);
            std::cout << "[*] frame delay: " << config.frame_delay_ms << "ms virtual\n";
        } else if ((arg == "--data-root" || arg.rfind("--data-root=", 0) == 0) ) {
            // M3 FINDING-012: per-invocation app private storage root.
            std::string root;
            if (arg.rfind("--data-root=", 0) == 0) {
                root = arg.substr(strlen("--data-root="));
            } else if (i + 1 < argc) {
                root = argv[++i];
            }
            if (root.empty()) {
                std::cerr << "[ERROR] --data-root expects a directory\n";
                return 1;
            }
            config.data_root = root;
        } else if (arg == "--package" && i + 1 < argc) {
            run_package = argv[++i];
        } else if (arg == "--what" && i + 1 < argc) {
            // GATE A: section filter for pkginspect (comma-separated).
            inspect_what = argv[++i];
        } else if (arg == "--jsonl" && i + 1 < argc) {
            // GATE A: full-fidelity machine-readable JSONL output path.
            inspect_jsonl = argv[++i];
        } else if (arg == "--file-io" && i + 1 < argc) {
            // #371 PHASE C: bind a runtime file-IO trace (MINIANDROID_FILE_IO
            // JSONL) so pkginspect serves the RUNTIME + DIAGNOSTICS sections.
            inspect_file_io = argv[++i];
        } else if (arg == "--api-trace" && i + 1 < argc) {
            // #371 PHASE C: bind a run api_trace.json for the API census +
            // first-divergence diagnostics.
            inspect_api_trace = argv[++i];
        } else if (arg.find("--execution-mode") == 0) {
            // EXP-031: Parse execution mode
            std::string mode_str;
            if (arg.find('=') != std::string::npos) {
                mode_str = arg.substr(arg.find('=') + 1);
            } else if (i + 1 < argc) {
                mode_str = argv[++i];
            }
            
            if (mode_str == "legacy" || mode_str == "LEGACY") {
                config.execution_mode = runtime::ExecutionMode::LEGACY;
                std::cout << "[*] Execution mode: LEGACY (simulated lifecycle)\n";
            } else if (mode_str == "real-dalvik" || mode_str == "REAL_DALVIK") {
                config.execution_mode = runtime::ExecutionMode::REAL_DALVIK;
                std::cout << "[*] Execution mode: REAL_DALVIK (bytecode interpretation)\n";
            } else {
                std::cerr << "[ERROR] Unknown execution mode: " << mode_str << std::endl;
                std::cerr << "[INFO] Valid modes: legacy, real-dalvik\n";
                return 1;
            }
        } else if (arg[0] != '-') {
            apk_path = arg;
        } else {
            std::cerr << "[WARNING] Unknown option: " << arg << std::endl;
        }
    }
    
    if (apk_path.empty() && run_package.empty() && command != "list-packages" &&
        command != "pkgaudit" && command != "pkginspect" && command != "uninstall") {
        std::cerr << "[ERROR] No APK file specified\n\n";
        print_usage(argv[0]);
        return 1;
    }

    // F-NEW-231: resolve an installed package from identity alone. The run
    // then operates on the INSTALLED base.apk — provenance flows from the
    // resolved codePath (ApplicationInfo.sourceDir law), not the sideload.
    // (pkgaudit does its own resolution + JSON — keep stdout machine-clean.)
    // (pkginspect likewise resolves internally and keeps stdout machine-
    // readable — GATE A inspection is its own resolution authority.)
    // (uninstall must NOT be pre-guarded: NOT_INSTALLED is its own honest
    // verdict with its own exit contract, like PMS NAME_NOT_FOUND.)
    if (!run_package.empty() && command != "pkgaudit" && command != "pkginspect" &&
        command != "uninstall") {
        if (config.data_root.empty()) {
            std::cerr << "[ERROR] --package requires --data-root <dir>\n";
            return 1;
        }
        auto installed = pkgstore::package_dir(config.data_root, run_package)
                         / "base.apk";
        std::error_code ec;
        if (!std::filesystem::exists(installed, ec)) {
            std::cerr << "[ERROR] Package not installed: " << run_package
                      << " (looked for " << installed.string() << ")\n";
            return 1;
        }
        std::cout << "[*] INSTALLED-PACKAGE MODE: " << run_package << "\n";
        std::cout << "[*] codePath: " << installed.string() << "\n";
        apk_path = installed.string();
    }

    // Interaction drivers are mutually exclusive: one manifest writer per run.
    if (config.click_count > 0 && config.frame_count > 0) {
        std::cerr << "[ERROR] --click-count and --frames are mutually exclusive "
                  << "(use two runs to capture both proof modes)\n";
        return 1;
    }
    
    // Execute command
    if (command == "install") {
        return cmd_install(apk_path, config.data_root, verbose);
    } else if (command == "uninstall") {
        return cmd_uninstall(run_package, config.data_root);
    } else if (command == "list-packages") {
        return cmd_list_packages(config.data_root);
    } else if (command == "pkgaudit") {
        return cmd_pkg_audit(run_package, config.data_root);
    } else if (command == "pkginspect") {
        // GATE A (issue #370): installed-environment inspection. Package
        // resolution is INTERNAL (pkgaudit-style: stdout stays machine-clean).
        miniandroid::gatea::InspectRequest req;
        req.package = run_package;
        req.data_root = config.data_root;
        req.apk_path = apk_path;
        req.what = inspect_what;
        req.jsonl_out = inspect_jsonl;
        req.file_io_path = inspect_file_io;
        req.api_trace_path = inspect_api_trace;
        req.verbose = verbose;
        return miniandroid::gatea::cmd_pkg_inspect(req);
    } else if (command == "analyze") {
        return cmd_analyze(apk_path, verbose);
    } else if (command == "dex") {
        return cmd_dex(apk_path, verbose);
    } else if (command == "run") {
        // T9-M03 (#752): the --width/--height flags were parsed into
        // config.screen_width/height but never consumed anywhere — wire them
        // into the ONE screen authority before the engine materializes any
        // DisplayMetrics/Configuration.
        if (config.screen_width > 0 && config.screen_height > 0)
            resources::override_device_screen(config.screen_width,
                                              config.screen_height);
        // F-NEW-953: the app-visible Display/DisplayMetrics size is the SAME
        // configured surface (DisplayShadow used to answer a hardcoded
        // 1080x1920 while the frame was any other size).
        framework::DisplayShadow::set_screen(config.screen_width,
                                             config.screen_height);
        int rc = cmd_run(apk_path, config, run_package);
        // FIX-TTT (CONT-120) teardown law: when a native fault poisoned the
        // loader this process (fork-probe missed, guarded dlopen faulted),
        // the partially-loaded library's _dl_fini walk at exit can hang —
        // the run itself completed and its evidence is flushed, so leave
        // via _exit (no atexit/fini walk). Normal runs keep the full
        // destructor path.
        std::cout.flush();
        std::cerr.flush();
        if (miniandroid::nativeexec::loader_poisoned()) ::_exit(rc);
        return rc;
    } else {
        std::cerr << "[ERROR] Unknown command: " << command << "\n\n";
        print_usage(argv[0]);
        return 1;
    }
}
