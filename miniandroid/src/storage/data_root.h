// data_root.h — M3 FINDING-012: ONE app-data root law for the whole runtime.
//
// ─────────────────────────────────────────────────────────────────────────
// LAW (AOSP frameworks/base, Context / Environment):
//   * Android anchors EVERY app's private storage at /data/data/<pkg>/
//     (getFilesDir, getCacheDir, getDatabasePath, getSharedPreferences
//     all resolve inside it). The anchor belongs to the DEVICE INSTANCE,
//     never to the invoking shell's CWD.
//   * MiniAndroid previously resolved all three storage consumers
//     (DatabaseShadow, SharedPreferences XML store, FileSandbox /
//     ApplicationContext) against the CWD-relative literal
//     "runtime/data". Consequence (observed on microtimer): two runs
//     launched from the same directory silently shared one SQLite file —
//     run 2 loaded run 1's Room rows and rendered a different first
//     frame, breaking the 3-run byte-determinism gate; the prior
//     session's identical runs were an ACCIDENT of launching from
//     different CWDs, not a protocol guarantee.
//   * LAW FIX: a single process-wide app-data root, default
//     "runtime/data" (back-compat), overridable per invocation via
//     --data-root <dir> or MINIANDROID_DATA_ROOT. Storage consumers must
//     NEVER hardcode the root literal again.
// ─────────────────────────────────────────────────────────────────────────
#ifndef MINIANDROID_DATA_ROOT_H
#define MINIANDROID_DATA_ROOT_H

#include <filesystem>
#include <string>

namespace Storage {

/// Set the process-wide app-data root (one anchor for sqlite, prefs,
/// files). Forwards to DatabaseShadow::set_databases_dir so the sqlite
/// family obeys the same law. Creates the directory.
void set_app_data_root(const std::string& root);

/// Current app-data root (default "runtime/data" until overridden).
const std::string& app_data_root();

/// True once an explicit --data-root / env override was applied.
bool app_data_root_explicit();

// ═══════════════════════════════════════════════════════════════════════
// F-NEW-234 — PER-PACKAGE CONTEXT LAW (AOSP ContextImpl semantics).
//
// AOSP law (frameworks/base core/java/android/app/ContextImpl.java):
//   * getFilesDir()        → /data/user/0/<package>/files
//   * getCacheDir()        → /data/user/0/<package>/cache
//   * getSharedPreferences → /data/data/<package>/shared_prefs (prefs xml)
//   * getDatabasePath()    → /data/user/0/<package>/databases/<name>
//   * getDir(name, mode)   → /data/user/0/<package>/app_<name>
//   * getExternalFilesDir  → /storage/emulated/0/Android/data/<package>/files
//   * getExternalCacheDir  → /storage/emulated/0/Android/data/<package>/cache
// EVERY Context-anchored directory family is scoped to the RUNNING
// package. Before F-NEW-234 MiniAndroid resolved these from a single flat
// process root with per-site ad-hoc scoping (files/cache flat = cross-
// package contamination; prefs under <root>/<pkg>; the F-NEW-231 install
// created <root>/data/data/<pkg>/* that NO runtime consumer ever read —
// proven live by the IAPK-0 STATE B→C diff).
//
// MiniAndroid mapping (documented deviation, mirrors the F-NEW-231 store
// law): the package data dir is <app-data-root>/data/data/<package>/ and
// the shared external volume is <app-data-root>/storage/emulated/0/.
// ═══════════════════════════════════════════════════════════════════════

/// Bind the RUNNING package identity. All Context-anchored directory
/// families now resolve inside <root>/data/data/<pkg>/. Also re-points
/// DatabaseShadow::set_databases_dir at the package databases dir and
/// creates the AOSP framework dirs (files/cache/shared_prefs/databases/
/// code_cache/no_backup). Empty string resets to the legacy flat root.
/// S26-W1 fresh-device-per-run law: with fresh_data_per_run() (the
/// default), the bind ALSO wipes the package's persisted data families
/// (data/data/<pkg>, data/user_de/0/<pkg>, Android/data/<pkg>) so every
/// run starts from a fresh install — a second run of the same binary
/// otherwise sees the FIRST run's leftovers (randomix: run 1 wrote
/// shared_prefs, run 2 loaded them and diverged — the determinism
/// contract violation). --keep-app-data opts out.
void set_context_package(const std::string& package);

/// S26-W1: default true — every set_context_package() bind resets the
/// package's persisted data families first. false = keep leftovers
/// (operator opt-out via --keep-app-data).
void set_fresh_data_per_run(bool fresh);
bool fresh_data_per_run();

/// The bound running package ("" = none bound → legacy flat resolution).
const std::string& context_package();

/// ── F-BG-06/07 (ANDROID-RUNTIME-06): per-component storage context ─────
/// AOSP binds every Context to its OWN package (LoadedApk): a Service or
/// a cross-package BroadcastReceiver sees ITS package's data directories,
/// never the caller's. The runtime binds ONE running package per run
/// (set_context_package — the fresh-device law applies to that bind
/// only). A ContextPackageScope switches the anchor for the duration of a
/// component callback WITHOUT the fresh-device wipe (it creates the
/// package's directory family if missing) and restores the previous
/// anchor on scope exit (RAII). An empty or traversal package, or the
/// already-bound package, leaves the anchor untouched.
class ContextPackageScope {
public:
    explicit ContextPackageScope(const std::string& package);
    ~ContextPackageScope();
    ContextPackageScope(const ContextPackageScope&) = delete;
    ContextPackageScope& operator=(const ContextPackageScope&) = delete;

private:
    std::string previous_;
    bool active_ = false;
};

/// The running package's private data dir:
///   <root>/data/data/<pkg>   (package bound)
///   <root>                   (no package — legacy flat behavior)
std::filesystem::path package_data_dir();

/// Context-anchored subdirectory (files/cache/shared_prefs/databases/
/// app_<name>/...): package_data_dir() / sub. sub may be "" (the dir
/// itself). No-package fallback: <root>/<sub>.
std::filesystem::path context_dir(const std::string& sub);

/// G-8 (#371): device-protected storage context dir family —
/// <root>/data/user_de/0/<pkg>/[sub] (AOSP ContextImpl
/// createDeviceProtectedStorageContext law; a DISTINCT fence from the
/// credential-protected /data/data tree).
std::filesystem::path device_protected_dir(const std::string& sub);

/// External app-specific directory (AOSP Android/data/<pkg>/<kind>):
///   kind = "files" | "cache" | "media"
/// No-package fallback keeps the legacy flat <root>/external_<leaf> shape.
std::filesystem::path external_app_dir(const std::string& kind);

/// External OBB directory (AOSP Android/obb/<pkg>).
std::filesystem::path external_obb_dir();

// ═══════════════════════════════════════════════════════════════════════
// LOADING-CAMPAIGN (2026-10-03) — ONE CANONICAL ANDROID-PATH LAW.
//
// AOSP law (frameworks/base + libcore): an application-supplied absolute
// path is resolved by the KERNEL inside the app's mount namespace. The
// app can only see:
//   /data/data/<pkg>  ==  /data/user/0/<pkg>   (user-0 alias, same inode)
//   /data/user/<id>/<pkg>                        (per-user homes)
//   /data/user_de/0/<pkg>                        (device-protected)
//   /data/app/.../<pkg>/base.apk                 (its own installed code)
//   /storage/emulated/0/...                      (external volume, FUSE)
//   /system/*, /apex/*, /product/*, /vendor/*    (read-only system image)
//   a handful of device nodes                    (/dev/urandom, /dev/random,
//                                                 /dev/null, /dev/zero)
// ANY OTHER absolute host path (e.g. /etc/passwd, /home, /proc, /tmp on
// the host) is NOT part of the app's namespace and cannot be opened —
// attempts answer ABSENT / EACCES, never silent host access.
//
// MiniAndroid mapping (the ONE authoritative translation; every consumer
// — File family, streams, BitmapFactory, SQLite, prefs, fonts, URI — must
// route through resolve_android_path; no subsystem may invent its own):
//   /data/{data,user/0,user/<id>,user_de/0}/<pkg>/… → <root>/data/data/<pkg>/…
//   /data/app/…base.apk                             → <root>/data/app/<pkg>/base.apk
//   /storage/emulated/0/…                           → <root>/storage/emulated/0/…
//   /system/fonts/<name>                            → <root>/system/fonts/<name>
//   /dev/{urandom,random,null,zero}                 → host node (same semantics)
//   anything else absolute                          → DENIED
// ═══════════════════════════════════════════════════════════════════════

enum class PathCategory {
    RELATIVE_APP_DATA,   // relative path — anchored at the package data dir
    SANDBOX_DATA,        // /data/data|/data/user/<id>|/data/user_de/0 + pkg
    INSTALLED_APK,       // /data/app/**/base.apk (F-NEW-231 store backing)
    VIRTUAL_EXTERNAL,    // /storage/emulated/0/**
    SYSTEM_IMAGE,        // /system/fonts/** (virtual system image backing)
    DEVICE_NODE,         // /dev/urandom|random|null|zero (host node, AOSP-legal)
    SYSFS_VIRTUAL,       // F-NEW-646-CPU (#599 G3): /sys/devices/system/cpu/**
                         // backed by the deterministic virtual8 model tree
                         // (MINIANDROID_SYSFS_MODEL) — reads only
    PROC_VIRTUAL,        // F-W3-PROC (S18m wave 3): /proc/{stat,meminfo,
                         // loadavg,uptime} — each resolve materializes a
                         // FRESH deterministic snapshot at a unique per-tick
                         // host path (<root>/proc/<leaf>.<tick>, the
                         // proc_model_law.h formulas; env-gated by the same
                         // MINIANDROID_SYSFS_MODEL switch) — reads only
    DENIED_HOST_PATH     // any other absolute host path — NOT in the namespace
};

struct PathResolution {
    PathCategory category = PathCategory::DENIED_HOST_PATH;
    std::filesystem::path host_path;  // the physical backing path (allowed cases)
    bool allowed = false;             // false → the Android-failure contract
};

/// THE canonical Android-logical → MiniAndroid-physical mapping.
/// `logical` may be relative (anchored to the running package data dir —
/// R-NEW-346/F-NEW-234 sandbox anchor) or absolute (resolved through the
/// category table above; unknown absolute paths come back DENIED).
PathResolution resolve_android_path(const std::string& logical);

// ── F-NEW-646-CPU (#599 G3): the deterministic virtual-sysfs model ──────
// Materializes (once per data root) the world-readable sysfs tree the
// CPU-monitor titles read: /sys/devices/system/cpu/cpu{0..7}/cpufreq/
// {cpuinfo_min_freq,cpuinfo_max_freq,scaling_cur_freq} + stats/
// time_in_state. Values are FIXED per core (deterministic virtual data —
// goldens stay byte-identical across machines; this is NOT host
// telemetry). Gated by the MINIANDROID_SYSFS_MODEL env (the value names
// the model; "virtual8" = the 8-core schedule).
void ensure_virtual_sysfs_model(const std::filesystem::path& store_root);

// ═══════════════════════════════════════════════════════════════════════
// GATE A (issue #370) — REVERSE mapping: host backing → Android-logical.
// AOSP law: an application NEVER sees a host path. Context.getFilesDir()
// answers /data/user/0/<pkg>/files (alias /data/data/<pkg>/files), never
// the physical store location. MiniAndroid therefore constructs every
// app-visible File object from the ANDROID-LOGICAL spelling; the physical
// mapping happens inside resolve_android_path at open time.
// Returns "" when the host path is not inside the store (no mapping).
// ═══════════════════════════════════════════════════════════════════════
std::string logical_android_path(const std::filesystem::path& host_path);

} // namespace Storage

#endif // MINIANDROID_DATA_ROOT_H
