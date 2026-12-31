// data_root.cpp — M3 FINDING-012 implementation (see data_root.h for the law).
#include <set>
#include <fstream>
#include <system_error>
#include "data_root.h"
#include "proc_model_law.h"
#include "cpufreq_model_law.h"
#include "sqlite_shadow.h"

#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <iostream>
#include <vector>

namespace fs = std::filesystem;

namespace Storage {

namespace {
std::string g_app_data_root = "runtime/data";
bool g_explicit = false;
// F-NEW-234: the running package identity ("" = none bound).
std::string g_context_package;
// S26-W1 fresh-device-per-run law: each set_context_package() bind resets
// the package's persisted data families first (default ON). Root-caused on
// randomix (issue #635): run 1 wrote shared_prefs into the workspace, run 2
// loaded them and took a different init path — same binary, different face.
// The determinism contract requires a fresh install per run unless the
// operator explicitly opts out (--keep-app-data).
bool g_fresh_data_per_run = true;

// F-NEW-375 (CONT-72, issue #364 FOUNDATION-3 review probe): lexical
// containment — does `child` stay inside (or equal) `base` after
// normalization? The relative branch previously concatenated
// package_data_dir() / logical with NO check, so a DEX-visible
// "../<other-pkg>/files/x" or "files/../../x" traversal escaped the app
// namespace (runtime-proven: c72priv probe read another package's
// TOPSECRET72 bytes through 4 spellings — AOSP kernel-UID fence has no
// single-process analog, the resolver IS the fence).
bool path_contained(const fs::path& base, const fs::path& child) {
    std::string b = base.lexically_normal().string();
    std::string c = child.lexically_normal().string();
    if (c == b) return true;
    if (c.size() > b.size() && c.compare(0, b.size(), b) == 0 &&
        (b.back() == '/' || c[b.size()] == '/'))
        return true;
    return false;
}
} // namespace

void set_app_data_root(const std::string& root) {
    if (root.empty()) return;
    std::string abs = root;
    try {
        std::error_code ec;
        fs::path p = fs::absolute(fs::path(root), ec);
        if (!ec) abs = p.string();
        fs::create_directories(abs, ec);
        if (ec) {
            std::cerr << "[DATA-ROOT] warning: cannot create " << abs
                      << ": " << ec.message() << "\n";
        }
    } catch (const fs::filesystem_error& e) {
        std::cerr << "[DATA-ROOT] warning: " << e.what() << "\n";
    }
    g_app_data_root = abs;
    g_explicit = true;
    // One law for every storage consumer: sqlite obeys immediately.
    miniandroid::storage::DatabaseShadow::set_databases_dir(abs);
    std::cout << "[DATA-ROOT] app data root = " << abs << "\n";
}

const std::string& app_data_root() { return g_app_data_root; }

bool app_data_root_explicit() { return g_explicit; }

// ── F-NEW-234 per-package context law ──────────────────────────────────
void set_context_package(const std::string& package) {
    g_context_package = package;
    if (package.empty()) {
        // Legacy flat root reset (tool paths without a package identity).
        miniandroid::storage::DatabaseShadow::set_databases_dir(g_app_data_root);
        std::cout << "[DATA-ROOT] context package = (none — legacy flat root)\n";
        return;
    }
    // Create the AOSP framework directory family eagerly: AOSP creates
    // files/cache/shared_prefs/databases (+ code_cache, no_backup) at
    // first Context use; eager creation here makes the installed-package
    // filesystem inspectable from the moment the identity binds.
    fs::path base = fs::path(g_app_data_root) / "data" / "data" / package;
    // S26-W1 fresh-device-per-run law: a persisted workspace must not leak
    // app state ACROSS runs (randomix root-cause, issue #635: run 1's
    // shared_prefs changed run 2's init path — same binary, different
    // face). Reset the package's three persisted families (the CE data
    // fence, the DE fence, the external Android/data volume) so every run
    // starts from a fresh install; --keep-app-data opts out. Defensive
    // guard: never wipe for an empty/traversal package name.
    if (g_fresh_data_per_run && !package.empty() &&
        package.find("..") == std::string::npos) {
        std::error_code wipe_ec;
        uintmax_t removed = 0;
        for (const std::string& family :
             {"data/data/" + package, "data/user_de/0/" + package,
              "storage/emulated/0/Android/data/" + package}) {
            fs::path victim = fs::path(g_app_data_root) / family;
            removed += fs::remove_all(victim, wipe_ec);
        }
        if (wipe_ec) {
            std::cerr << "[DATA-ROOT] fresh-data-per-run warning: "
                      << wipe_ec.message() << "\n";
        }
        std::cout << "[DATA-ROOT] fresh-data-per-run: reset " << package
                  << " (removed " << removed << " entries)\n";
        std::cerr << "[DATA-ROOT] fresh-data-per-run: reset " << package
                  << " (removed " << removed << " entries)\n";
    }
    std::error_code ec;
    for (const char* sub : {"files", "cache", "shared_prefs", "databases",
                            "code_cache", "no_backup"}) {
        fs::create_directories(base / sub, ec);
        if (ec) {
            std::cerr << "[DATA-ROOT] warning: cannot create " << (base / sub)
                      << ": " << ec.message() << "\n";
        }
    }
    // One law for every storage consumer: sqlite obeys immediately.
    miniandroid::storage::DatabaseShadow::set_databases_dir(
        (base / "databases").string());
    std::cout << "[DATA-ROOT] context package = " << package
              << " (data dir " << base.string() << ")\n";
}

const std::string& context_package() { return g_context_package; }

// ── F-BG-06/07 (ANDROID-RUNTIME-06): per-component storage context ─────
namespace {
// Bind the package anchor WITHOUT the fresh-device wipe; create the
// package's directory family if missing (AOSP creates files/cache/
// shared_prefs/databases at first Context use). Empty or traversal
// package → the legacy flat root (the caller never passes one).
void bind_context_package_scoped(const std::string& package) {
    g_context_package = package;
    if (package.empty() || package.find("..") != std::string::npos) {
        miniandroid::storage::DatabaseShadow::set_databases_dir(g_app_data_root);
        return;
    }
    fs::path base = fs::path(g_app_data_root) / "data" / "data" / package;
    std::error_code ec;
    for (const char* sub : {"files", "cache", "shared_prefs", "databases",
                            "code_cache", "no_backup"})
        fs::create_directories(base / sub, ec);
    miniandroid::storage::DatabaseShadow::set_databases_dir(
        (base / "databases").string());
}
}  // namespace

ContextPackageScope::ContextPackageScope(const std::string& package)
    : previous_(g_context_package) {
    active_ = !package.empty() && package.find("..") == std::string::npos &&
              package != previous_;
    if (active_) bind_context_package_scoped(package);
}

ContextPackageScope::~ContextPackageScope() {
    if (active_) bind_context_package_scoped(previous_);
}

void set_fresh_data_per_run(bool fresh) { g_fresh_data_per_run = fresh; }

bool fresh_data_per_run() { return g_fresh_data_per_run; }

std::filesystem::path package_data_dir() {
    if (g_context_package.empty()) return fs::path(g_app_data_root);
    return fs::path(g_app_data_root) / "data" / "data" / g_context_package;
}

std::filesystem::path context_dir(const std::string& sub) {
    if (sub.empty()) return package_data_dir();
    return package_data_dir() / sub;
}

// G-8 FIX (#371): device-protected storage context. AOSP
// ContextImpl.createDeviceProtectedStorageContext: the returned context's
// dir family resolves under /data/user_de/0/<pkg> (separate DE fence).
std::filesystem::path device_protected_dir(const std::string& sub) {
    if (g_context_package.empty())
        return sub.empty() ? fs::path(g_app_data_root)
                           : fs::path(g_app_data_root) / sub;
    fs::path base = fs::path(g_app_data_root) / "data" / "user_de" / "0" /
                    g_context_package;
    return sub.empty() ? base : base / sub;
}

std::filesystem::path external_app_dir(const std::string& kind) {
    if (g_context_package.empty()) {
        // Legacy flat shape (pre-F-NEW-234 tool paths).
        std::string leaf = "external_" + kind;
        return fs::path(g_app_data_root) / leaf;
    }
    // AOSP Environment.getExternalStorageDirectory + Android/data/<pkg> law.
    return fs::path(g_app_data_root) / "storage" / "emulated" / "0" /
           "Android" / "data" / g_context_package / kind;
}

std::filesystem::path external_obb_dir() {
    if (g_context_package.empty())
        return fs::path(g_app_data_root) / "obb";
    return fs::path(g_app_data_root) / "storage" / "emulated" / "0" /
           "Android" / "obb" / g_context_package;
}

// ── LOADING-CAMPAIGN: the ONE canonical Android-path law ────────────────
// See data_root.h for the AOSP source law. Every consumer routes here.
// ── F-NEW-646-CPU (#599 G3): the virtual-sysfs model implementation ────
// AOSP truth: /sys/devices/system/cpu/** is world-readable sysfs and the
// ONLY content source of cpufreq-monitor titles (jp.takke.cpustats reads
// the three cpufreq files per core + the core-count directory listing).
// The host /sys differs per machine (and per host the values drift), so
// goldens MUST run on a deterministic model. The model here is a
// materialized tree under the store root, generated once per root with
// FIXED per-core values: min 300000 kHz, max 2000000 kHz, cur
// 1400000 + core*75000 kHz (8 cores → 1.4…1.925 GHz — the observed
// virtual8 spread), and a small deterministic time_in_state table.
// CLEARLY VIRTUALIZED DATA — never labeled as host telemetry.
void ensure_virtual_sysfs_model(const fs::path& store_root) {
    static std::set<std::string> g_generated;
    std::string key = store_root.string();
    if (g_generated.count(key)) return;
    g_generated.insert(key);
    fs::path base = store_root / "sys" / "devices" / "system" / "cpu";
    std::error_code ec;
    fs::create_directories(base, ec);
    for (int core = 0; core < 8; ++core) {
        fs::path cf = base / ("cpu" + std::to_string(core)) / "cpufreq";
        fs::create_directories(cf / "stats", ec);
        auto write = [&cf](const char* name, const std::string& body) {
            std::ofstream f(cf / name, std::ios::trunc);
            f << body;
        };
        write("cpuinfo_min_freq", "300000\n");
        write("cpuinfo_max_freq", "2000000\n");
        int cur = 1400000 + core * 75000;
        write("scaling_cur_freq", std::to_string(cur) + "\n");
        write("scaling_available_frequencies",
              "300000 600000 900000 1200000 1400000 1600000 1800000 "
              "2000000\n");
        // deterministic time_in_state (kHz ns)
        std::string tis;
        for (int k = 0; k < 8; ++k)
            tis += std::to_string(300000 + k * 250000) + " " +
                   std::to_string(1000 + core * 100 + k * 40) + "\n";
        std::ofstream tf(cf / "stats" / "time_in_state", std::ios::trunc);
        tf << tis;
    }
    // Read-only fence (AOSP sepolicy: apps have NO write perms on sysfs):
    // the model tree is 555/444, so any writer hits host EACCES and the
    // stream arms throw the honest AOSP FileNotFoundException/EACCES.
    for (auto& e : fs::recursive_directory_iterator(base)) {
        fs::permissions(e.path(), fs::perms::owner_write | fs::perms::group_write |
                                      fs::perms::others_write,
                        fs::perm_options::remove, ec);
        (void)ec;
    }
    fs::permissions(base.parent_path(), fs::perms::owner_write | fs::perms::group_write |
                                            fs::perms::others_write,
                    fs::perm_options::remove, ec);
    (void)ec;
    fs::permissions(base, fs::perms::owner_write | fs::perms::group_write |
                              fs::perms::others_write,
                    fs::perm_options::remove, ec);
    (void)ec;
    std::cerr << "[SYSFS-MODEL] virtual8: 8 cores, min 300000 max 2000000"
              << " kHz, deterministic virtual data (not host telemetry)"
              << std::endl;
}

PathResolution resolve_android_path(const std::string& logical) {
    PathResolution r;

    if (logical.empty()) return r;

    // Relative → the running package's data dir (F-NEW-234 sandbox anchor).
    if (logical[0] != '/') {
        r.category = PathCategory::RELATIVE_APP_DATA;
        fs::path base = package_data_dir();
        fs::path host = (base / logical).lexically_normal();
        // F-NEW-375: a relative path navigates per declared Android API
        // semantics but must NEVER escape the app namespace to a sibling
        // package tree or the store/host root (runtime-proven leak rows
        // C72-REL-ESC / C72-REL-ESC2 in the c72priv probe).
        if (!path_contained(base, host)) return r;  // DENY
        r.host_path = host;
        r.allowed = true;
        return r;
    }

    // ── /dev device nodes Android explicitly exposes to apps (sepolicy
    // appdomain: urandom_device r_file_perms). Pass through as-is: the
    // host node has the same semantics. Everything else under /dev DENIED.
    if (logical.rfind("/dev/", 0) == 0) {
        static const char* kAllowedDev[] = {"/dev/urandom", "/dev/random",
                                            "/dev/null", "/dev/zero"};
        for (const char* dev : kAllowedDev) {
            if (logical == dev) {
                r.category = PathCategory::DEVICE_NODE;
                r.host_path = fs::path(logical);
                r.allowed = true;
                return r;
            }
        }
        return r;  // DENIED
    }

    // ── F-NEW-646-CPU (#599 G3): the virtual-sysfs cpufreq family.
    // Env-gated by MINIANDROID_SYSFS_MODEL (the CS-2 route contract);
    // without the env the DENIED face stands (the CS-1 census). Reads
    // only — the write arms deny the category below (sysfs is read-only
    // to apps: AOSP sepolicy).
    if (logical.rfind("/sys/devices/system/cpu", 0) == 0) {
        static const bool sysfs_model_on =
            std::getenv("MINIANDROID_SYSFS_MODEL") != nullptr;
        if (!sysfs_model_on) return r;  // DENIED (the honest CS-1 face)
        ensure_virtual_sysfs_model(fs::path(g_app_data_root));
        // ── F-NEW-871 (S37, #599): the DYNAMIC virtual-cpufreq profile ──
        // Opt-in via MINIANDROID_CPUFREQ_DYNAMIC (any value), composing
        // with the sysfs model above. When on, every scaling_cur_freq
        // open is answered by a FRESH per-tick snapshot (the proc_model
        // doctrine): a deterministic (core, tick) value from the governor
        // table, materialized at a unique host path under <root>/sys/dyn/,
        // chmod 444 (sysfs is read-only to apps — the same fence as the
        // static tree; the side dir keeps the fenced static tree
        // untouched). WHY: the app-side dedupe (UsageUpdateService.a(),
        // pc 0x21a–0x26c — max-freq + whole-usage-vector comparison)
        // skips identical consecutive samples, so the S18m static profile
        // delivered exactly ONE live update; a moving governor makes every
        // sample differ and the app's own delivery fires each interval.
        // The static profile (no env) is UNCHANGED — byte-identical
        // baselines (zero drift on every pinned golden).
        static const bool freq_dynamic =
            std::getenv("MINIANDROID_CPUFREQ_DYNAMIC") != nullptr;
        if (freq_dynamic &&
            logical.size() > strlen("/scaling_cur_freq") &&
            logical.compare(logical.size() - strlen("/scaling_cur_freq"),
                            strlen("/scaling_cur_freq"),
                            "/scaling_cur_freq") == 0) {
            // core index from .../cpuN/cpufreq/scaling_cur_freq. NOTE:
            // a plain find("/cpu") answers the PARENT directory
            // ("/system/cpu/", no digit) and "/cpufreq" also embeds
            // "/cpu" — only a "/cpu" IMMEDIATELY followed by a digit is
            // the core segment (cpu0..cpu7).
            int core = -1;
            for (size_t cpu_at = logical.find("/cpu");
                 cpu_at != std::string::npos;
                 cpu_at = logical.find("/cpu", cpu_at + 1)) {
                const size_t digit_at = cpu_at + strlen("/cpu");
                if (digit_at < logical.size() &&
                    logical[digit_at] >= '0' && logical[digit_at] <= '9') {
                    size_t end = digit_at;
                    while (end < logical.size() &&
                           logical[end] >= '0' && logical[end] <= '9')
                        ++end;
                    core = std::stoi(
                        logical.substr(digit_at, end - digit_at));
                    break;
                }
            }
            if (core >= 0 && core < 8) {
                const unsigned long long tick =
                    miniandroid::storage::cpufreq_model_next_tick();
                const int cur =
                    miniandroid::storage::cpufreq_model_cur_freq(core, tick);
                fs::path dyn_dir = fs::path(g_app_data_root) / "sys" / "dyn";
                std::error_code dyn_ec;
                fs::create_directories(dyn_dir, dyn_ec);
                fs::path host = dyn_dir / ("scaling_cur_freq." +
                                           std::to_string(core) + "." +
                                           std::to_string(tick));
                {
                    std::ofstream out(host,
                                      std::ios::binary | std::ios::trunc);
                    out << std::to_string(cur) << "\n";
                }
                std::error_code perm_ec;
                fs::permissions(host, fs::perms::owner_write |
                                          fs::perms::group_write |
                                          fs::perms::others_write,
                                fs::perm_options::remove, perm_ec);
                (void)perm_ec;
                std::cerr << "[SYSFS-MODEL-DYN] cpu" << core
                          << " tick=" << tick << " cur=" << cur
                          << " kHz (modeled governor step, not host telemetry)"
                          << std::endl;
                r.category = PathCategory::SYSFS_VIRTUAL;
                r.host_path = host;
                r.allowed = true;
                return r;
            }
        }
        fs::path base =
            fs::path(g_app_data_root) / "sys" / "devices" / "system" / "cpu";
        std::string tail = logical.substr(strlen("/sys/devices/system/cpu"));
        fs::path host = (base / (tail.empty() ? std::string(".")
                                              : tail.substr(1)))
                            .lexically_normal();
        if (!path_contained(base, host)) return r;  // the sandbox fence
        r.category = PathCategory::SYSFS_VIRTUAL;
        r.host_path = host;
        r.allowed = true;
        return r;
    }

    // ── F-W3-PROC (S18m app-campaign wave 3): the virtual /proc FILE
    // family. Env-gated by the SAME MINIANDROID_SYSFS_MODEL switch (the
    // virtual-device profile: sysfs cpufreq + procfs snapshots together).
    // Without the env the DENIED face stands (the pinned goldens'
    // /proc-deny policy — AnotherMonitor's recorded EACCES). Only the
    // four GLOBAL files are modeled (stat, meminfo, loadavg, uptime —
    // the proc_model_law.h formulas, the file-open counterpart of the
    // f752 shell law); every other /proc path keeps the DENIED face
    // (per-pid /proc/<pid>/* stays on the shell channel for now — the
    // recorded wave-3 follow-up). Each resolve materializes a FRESH
    // deterministic snapshot at a unique per-tick host path
    // (<root>/proc/<leaf>.<tick>), so every stream open observes
    // advancing counters (a real sampler's kernel view) while each
    // single stream keeps one stable byte-snapshot (procfs per-open
    // file-instance consistency). Model snapshots are NEVER pruned
    // mid-run: an in-flight stream's cache key must keep its backing
    // bytes (each file is a few hundred bytes).
    if (logical.rfind("/proc/", 0) == 0 &&
        logical.find('/', 6) == std::string::npos) {
        static const bool proc_model_on =
            std::getenv("MINIANDROID_SYSFS_MODEL") != nullptr;
        if (proc_model_on) {
            const std::string leaf = logical.substr(6);
            const unsigned long long tick =
                miniandroid::storage::proc_model_next_tick();
            const std::string body =
                miniandroid::storage::proc_model_file_body(logical, tick);
            if (!body.empty()) {
                fs::path pdir = fs::path(g_app_data_root) / "proc";
                std::error_code pm_ec;
                fs::create_directories(pdir, pm_ec);
                fs::path host =
                    pdir / (leaf + "." + std::to_string(tick));
                {
                    std::ofstream out(host,
                                      std::ios::binary | std::ios::trunc);
                    out << body;
                }
                r.category = PathCategory::PROC_VIRTUAL;
                r.host_path = host;
                r.allowed = true;
                return r;
            }
        }
        return r;  // DENIED (the honest /proc-deny face)
    }

    // ── /data family. Shape: /data/<flavor>/<pkg>/<rest…> where flavor ∈
    // {data, user/<id>, user_de/<id>}. /data/user/0/<pkg> ≡ /data/data/<pkg>
    // (user-0 alias — the SAME backing directory, AOSP inode law).
    if (logical.rfind("/data/", 0) == 0) {
        // Installed-APK code path: /data/app/**/base.apk → F-NEW-231 store.
        if (logical.rfind("/data/app/", 0) == 0) {
            // Accept any /data/app/…/base.apk shape; back it with the store
            // law <root>/data/app/<pkg>/base.apk when the running package
            // matches, else with the literal pkg segment extracted from the
            // path (the store dir IS named by package).
            std::string rest = logical.substr(strlen("/data/app/"));
            // strip "~~random~~/" and "<pkg>-<rand>/" style segments: the
            // last component is the apk file; the one before carries the pkg.
            std::vector<std::string> segs;
            size_t pos = 0;
            while (pos < rest.size()) {
                size_t nxt = rest.find('/', pos);
                if (nxt == std::string::npos) { segs.push_back(rest.substr(pos)); break; }
                segs.push_back(rest.substr(pos, nxt - pos));
                pos = nxt + 1;
            }
            std::string pkg;
            if (segs.size() >= 2) {
                // e.g. ["~~abc~~", "com.foo-1", "base.apk"] or ["com.foo","base.apk"]
                for (const auto& s : segs) {
                    if (s == "base.apk") continue;
                    if (!s.empty() && s[0] == '~') continue;
                    std::string cand = s;
                    size_t dash = cand.rfind('-');
                    if (dash != std::string::npos && dash > 0) cand = cand.substr(0, dash);
                    if (cand.find('.') != std::string::npos) { pkg = cand; break; }
                }
            }
            if (!pkg.empty()) {
                r.category = PathCategory::INSTALLED_APK;
                r.host_path = fs::path(g_app_data_root) / "data" / "app" / pkg / "base.apk";
                r.allowed = true;
                return r;
            }
            return r;  // unrecognized /data/app shape → DENIED
        }
        if (logical.rfind("/data/data/", 0) == 0) {
            std::string rest = logical.substr(strlen("/data/data/"));
            size_t slash = rest.find('/');
            std::string pkg = (slash == std::string::npos) ? rest : rest.substr(0, slash);
            std::string tail = (slash == std::string::npos) ? "" : rest.substr(slash + 1);
            if (!pkg.empty() && pkg.find('.') != std::string::npos) {
            // F-NEW-375 caller-identity law (AOSP ActivityManager UID fence):
            // a bound package identity may resolve ONLY ITS OWN CE tree.
            // Empty identity = legacy tool paths (install/analyze — no app
            // caller to fence). PackageManager/metadata APIs are separate
            // surfaces, not raw file reads.
            if (!g_context_package.empty() && pkg != g_context_package)
                return r;  // DENY foreign package private data
            r.category = PathCategory::SANDBOX_DATA;
            fs::path base = fs::path(g_app_data_root) / "data" / "data" / pkg;
            fs::path host = tail.empty() ? base : (base / tail).lexically_normal();
            // AUDIT-C5 (2026-11-23): the tail was appended unchecked while
            // the sibling branches (relative paths, /storage, fonts) apply
            // path_contained — files/../../../* walked straight out of the
            // sandbox to an arbitrary host path. Same fence, same law.
            if (!path_contained(base, host)) return r;  // DENY escape
            r.host_path = host;
            r.allowed = true;
            return r;
            }
            return r;
        }
        if (logical.rfind("/data/user/", 0) == 0 ||
            logical.rfind("/data/user_de/", 0) == 0) {
            // /data/user/<id>/<pkg>/rest  — user_de: DEVICE-PROTECTED storage
            // (#371 G-8 fix: the user_de spelling must strip its OWN prefix —
            // "/data/user_de/..." also startswith "/data/user", so the old
            // ternary stripped 11 chars, read the pkg as "0", and DENIED every
            // user_de path. user_de must be tested FIRST.)
            std::string rest =
                logical.rfind("/data/user_de/", 0) == 0
                    ? logical.substr(strlen("/data/user_de/"))
                    : logical.substr(strlen("/data/user/"));
            size_t uslash = rest.find('/');
            if (uslash == std::string::npos) return r;  // just an id → DENIED
            std::string user_id = rest.substr(0, uslash);
            std::string after = rest.substr(uslash + 1);
            size_t pslash = after.find('/');
            std::string pkg = (pslash == std::string::npos) ? after : after.substr(0, pslash);
            std::string tail = (pslash == std::string::npos) ? "" : after.substr(pslash + 1);
            if (!pkg.empty() && pkg.find('.') != std::string::npos) {
                // F-NEW-375 caller-identity law: same fence as the
                // /data/data branch — the user-0 alias resolves the SAME
                // bytes, so it MUST enforce the SAME owner check (the
                // c72priv probe leaked through /data/user/0/<victim> before
                // this law).
                if (!g_context_package.empty() && pkg != g_context_package)
                    return r;  // DENY foreign package private data
                // User-0 credential-protected alias law: /data/user/0/<pkg>
                // IS /data/data/<pkg> in AOSP (same inode, two spellings).
                // G-8 FIX (#371): /data/user_de/0/<pkg> is DISTINCT storage
                // in AOSP (device-protected vs credential-protected fence:
                // frameworks/base StorageManager.isCeStorageUnlocked law) —
                // it maps to its OWN backing <root>/data/user_de/0/<pkg> so
                // DE files never bleed into the CE tree.
                r.category = PathCategory::SANDBOX_DATA;
                fs::path base;
                if (logical.rfind("/data/user_de/", 0) == 0) {
                    base = fs::path(g_app_data_root) / "data" / "user_de" /
                           user_id / pkg;
                } else if (user_id == "0") {
                    base = fs::path(g_app_data_root) / "data" / "data" / pkg;
                } else {
                    base = fs::path(g_app_data_root) / "data" / "users" /
                           user_id / pkg;
                }
                // AUDIT-C5 (2026-11-23): same tail-containment fence as the
                // /data/data branch — /data/user spells the same sandbox,
                // so it must carry the same escape DENY.
                fs::path host_u = tail.empty() ? base : (base / tail).lexically_normal();
                if (!path_contained(base, host_u)) return r;  // DENY escape
                r.host_path = host_u;
                r.allowed = true;
                return r;
            }
            return r;
        }
        return r;  // other /data/* (system, tombstones…) → DENIED
    }

    // ── external volume (F-NEW-223 virtual mount law).
    // F-NEW-375 component-boundary law: the volume name is ONE path
    // component — "/storage/emulated/0evil" is a DIFFERENT (nonexistent)
    // volume, never a sibling-prefix alias of the primary mount. The old
    // bare-prefix test mapped 0evil/0123… INTO the primary volume.
    if (logical.rfind("/storage/emulated/0", 0) == 0) {
        const size_t kVolLen = 19;  // strlen("/storage/emulated/0")
        if (logical.size() > kVolLen && logical[kVolLen] != '/')
            return r;  // sibling volume name (0evil, 0123…) → DENY
        std::string rest = logical.size() > kVolLen
                               ? logical.substr(kVolLen)
                               : "";
        r.category = PathCategory::VIRTUAL_EXTERNAL;
        fs::path backing = fs::path(g_app_data_root) / "storage" / "emulated" / "0";
        std::error_code mk_ec;
        fs::create_directories(backing, mk_ec);  // mount point exists from boot
        // F-NEW-377 (CONT-74, issue #364 FOUNDATION-7 residual): tail-join
        // containment — the volume component-boundary law above only fences
        // SIBLING-PREFIX volumes (0evil); a `..` sequence INSIDE the tail
        // walks the host path out of the backing volume entirely
        // (runtime-proven: c74esc probe read its own sandbox bytes back
        // through /storage/emulated/0/../../../data/data/<self>/files/own.txt
        // — three .. exit the volume because the backing EXISTS, so the
        // escape is reachable TODAY, not theoretical).
        fs::path vol_host = rest.empty() ? backing : fs::path(backing.string() + rest);
        if (!path_contained(backing, vol_host)) return r;  // DENY
        r.host_path = vol_host;
        r.allowed = true;
        return r;
    }

    // ── system image (read-only). Fonts are the consumed face today: the
    // runtime serves them from <root>/system/fonts (virtual system image,
    // ST-9 namespace). Unknown system files answer ABSENT honestly.
    if (logical.rfind("/system/fonts/", 0) == 0) {
        r.category = PathCategory::SYSTEM_IMAGE;
        // F-NEW-377: same tail-join containment as the volume branch. The
        // resolve layer previously ALLOWED /system/fonts/../../… spellings
        // (IO-unreachable only while <store>/system is absent — the virtual
        // system image must not turn that into a live escape).
        fs::path font_base = fs::path(g_app_data_root) / "system" / "fonts";
        fs::path font_host = font_base / logical.substr(strlen("/system/fonts/"));
        if (!path_contained(font_base, font_host)) return r;  // DENY
        r.host_path = font_host;
        r.allowed = true;
        return r;
    }

    // /system/framework/framework-res.apk → the runtime's copy when present.
    if (logical == "/system/framework/framework-res.apk") {
        r.category = PathCategory::SYSTEM_IMAGE;
        r.host_path = fs::path(g_app_data_root) / "system" / "framework" / "framework-res.apk";
        r.allowed = true;
        return r;
    }

    // EVERYTHING ELSE (host /etc, /home, /proc, /tmp, /var, other /dev,
    // unknown /system subtrees…) is OUTSIDE the app namespace → DENIED.
    return r;
}

// ── GATE A (issue #370): reverse mapping — host backing → logical ───────
// Same category table as resolve_android_path, walked backwards. Only
// store-internal host paths map; anything else returns "" (the caller
// then keeps the host spelling rather than inventing an Android path).
std::string logical_android_path(const fs::path& host_path) {
    std::error_code ec;
    std::string h = fs::absolute(host_path, ec).string();
    if (ec) h = host_path.string();
    // F-NEW-293: canonicalize the ANCHOR exactly like the host side. The
    // default app-data root is the RELATIVE literal "runtime/data" (M3
    // FINDING-012 back-compat; set_app_data_root absolutizes only when an
    // explicit override was applied). A relative prefix table can NEVER
    // match the absolute host side, so the reverse mapping silently no-oped
    // and every Context dir getter minted its File with the HOST spelling
    // ("runtime/data/data/data/<pkg>/files"). Downstream, each consumer
    // re-anchored that relative spelling by its OWN law — resolve_android_
    // path under package_data_dir(), getAbsolutePath/getAbsoluteFile (R-NEW-
    // 390) under app_data_root() — multiplying the prefix
    // (runtime/data/data/data/<pkg>/runtime/data/… DataStore ENOENT face,
    // probe-proven fnew293_pre). AOSP law (ContextImpl): the application
    // NEVER sees a host path. One law: both sides of the comparison resolve
    // against the SAME process anchor (CWD at first use — the same anchor
    // create_directories/materialize already resolved the relative root
    // against). No name dispatch, no per-app branches.
    fs::path anchor = fs::absolute(fs::path(g_app_data_root), ec);
    const std::string root = ec ? g_app_data_root : anchor.string();
    auto map_prefix = [&](const std::string& host_prefix,
                          const char* logical_prefix) -> std::string {
        if (h == host_prefix) return logical_prefix;
        if (h.rfind(host_prefix + "/", 0) == 0)
            return std::string(logical_prefix) + h.substr(host_prefix.size());
        return "";
    };
    std::string out;
    // Sandbox: <root>/data/data/<pkg>/…  → /data/data/<pkg>/…
    out = map_prefix(fs::path(root) / "data" / "data", "/data/data");
    if (!out.empty()) return out;
    // G-8 FIX (#371): device-protected fence.
    out = map_prefix(fs::path(root) / "data" / "user_de", "/data/user_de");
    if (!out.empty()) return out;
    // Installed code: <root>/data/app/<pkg>/… → /data/app/<pkg>/…
    out = map_prefix(fs::path(root) / "data" / "app", "/data/app");
    if (!out.empty()) return out;
    // External volume: <root>/storage/emulated/0… → /storage/emulated/0…
    out = map_prefix(fs::path(root) / "storage" / "emulated", "/storage/emulated");
    if (!out.empty()) return out;
    // System image fonts.
    out = map_prefix(fs::path(root) / "system" / "fonts", "/system/fonts");
    if (!out.empty()) return out;
    return "";
}

} // namespace Storage
