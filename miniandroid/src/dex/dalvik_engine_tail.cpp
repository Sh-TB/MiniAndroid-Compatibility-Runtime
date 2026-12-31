/*
 * MiniAndroid Runtime v0.2 - Real Dalvik Execution Engine Implementation
 * EXP-030: Real Bytecode Execution
 * 
 * Complete implementation of Dalvik register machine with:
 * - 25+ opcodes executed
 * - Real register state changes
 * - Object heap allocation
 * - Method call stack
 * - API bridge integration
 */

#include "dalvik_engine_impl.h"
#include "dex_parser.h"
#include "mutf8.h"
#include <dlfcn.h>  // #371 PHASE B2: real dlopen/dlerror boundary diagnostics
#include <openssl/evp.h>  // #371 PHASE B2: sha16 file identity for loadLibrary law
#include <atomic>  // CONT-86 F-NEW-390 bounded diag counters
#include "../api/android_stubs.h"
#include "../api/http_client.h"  // S100 NET-001 (MG-247/248): real HTTP(S)
#include "../storage/data_root.h"
#include "../audio/audio_engine.h"  // CONT-65 F-NEW-356: real-decode media law
#include <filesystem>
#include <cstring>  // F-109c: strcmp arith dispatch (S62)
// S12 de-fan (reconstructed): gfx_trace.h include removed — direct-but-unused (zero GfxTrace refs).
// The genuine emitters keep their direct includes.
#include "../diagnostics/mem_probe.h"
#include "../diagnostics/click_audit.h"  // UNIFIED_002 EXP-100: env-gated click audit (DIAGNOSTIC)
#include "../diagnostics/crash_forensics.h"  // S100 §3: last-op ring (issue #345)
#include "../diagnostics/gfx_provenance.h"  // S82-GFX §6: evidence-bit pixel chain
#include "../diagnostics/file_io_trace.h"   // IAPK: file-IO provenance (F-NEW-234 wave)
#include "../diagnostics/install_inspection.h"  // GATE A: zip_contains_entry (System.loadLibrary law)
#include "../jni/jni_bridge.h"
#include "../jni/dlopen_exec.h"  // #371 CLOSEOUT S-2: real native execution layer
#include "../fonts/text_shaper.h"  // F-NEW-344: getDesiredWidth via the SAME
                                   // shaper the drawText replay uses — the
                                   // single source of truth (box == pixels).
#include <nlohmann/json.hpp>  // F-NEW-243: org.json real laws (ordered_json)
#include "../framework/pending_intent_shadow.h"  // F-BG-11 (ANDROID-RUNTIME-04)
#include "../framework/shadow_threading.h"  // F-BG-11: HandlerShadow clocks
#include "../framework/shadow_activity.h"  // F-BG-14: IntentShadow records
#include "../framework/shadow_registry.h"  // F-BG-11: find_as law access
// EXP-051: Shadow registry integration.
// S13 split: shadow_registry.h include removed (zero shadow symbols in this TU).
#include <functional>
#include "../webview/webview_engine.h"
#include "../framework/choreographer_shadow.h"  // R-NEW-345 park-drain: vsync during park
#include "../framework/dialog_shadow.h"
#include "../framework/canvas_shadow.h"

// ─────────────────────────────────────────────────────────────────────────────
// CONT-121 W-01 (FIX-449 endgame): JVM String UTF-16 UNIT LAW helpers.
// Shared by both String.length sites and both String.charAt sites (the C97
// bridge-intrinsic entry and the F-090e deep site).
//
// ROOT (issue #364 F-NEW-449, S36-AOOB telegram play_billing n2.r):
// protobuf-lite's RawMessageInfo info-string decoder walks String.charAt
// under String.length() — both must address UTF-16 CODE UNITS (JVM/AOSP
// law). The engine answered length() as UTF-8 BYTE count and charAt by
// UTF-8 CODE-POINT index. The p3 info string is 40 UTF-16 units but 64
// UTF-8 bytes (12 chars in the Myanmar block are 3 bytes each, 1 unit),
// so the walk loop `i < length()` ran 24 phantom iterations past the real
// data, decoded garbage field descriptors, over-consumed the Object[11]
// entries array, and died at entries[11] (S36-AOOB len=11 idx=11). ASCII-
// only strings have bytes == units == code points, which is why every
// prior anchor stayed byte-identical.
// ─────────────────────────────────────────────────────────────────────────────
namespace {
int32_t str_utf16_unit_count(const std::string& s) {
    int32_t units = 0;
    for (size_t i = 0; i < s.size();) {
        unsigned char b0 = static_cast<unsigned char>(s[i]);
        size_t len = 1;
        if ((b0 & 0xE0) == 0xC0 && i + 1 < s.size()) len = 2;
        else if ((b0 & 0xF0) == 0xE0 && i + 2 < s.size()) len = 3;
        else if ((b0 & 0xF8) == 0xF0 && i + 3 < s.size()) len = 4;
        // 4-byte UTF-8 = supplementary code point = 2 UTF-16 units
        units += (len == 4) ? 2 : 1;
        i += len;
    }
    return units;
}
// Walks to UTF-16 unit `idx`; answers the unit's char value. Returns false
// when idx is outside [0, unit_count) — callers keep the honest-0 OOB rule
// (R-NEW-353 contract unchanged).
bool str_char_at_unit(const std::string& s, int32_t idx, int32_t& out) {
    if (idx < 0) return false;
    int32_t unit = 0;
    for (size_t i = 0; i < s.size();) {
        unsigned char b0 = static_cast<unsigned char>(s[i]);
        size_t len = 1;
        int32_t cp = b0;
        if ((b0 & 0xE0) == 0xC0 && i + 1 < s.size()) {
            len = 2;
            cp = ((b0 & 0x1F) << 6) |
                 (static_cast<unsigned char>(s[i + 1]) & 0x3F);
        } else if ((b0 & 0xF0) == 0xE0 && i + 2 < s.size()) {
            len = 3;
            cp = ((b0 & 0x0F) << 12) |
                 ((static_cast<unsigned char>(s[i + 1]) & 0x3F) << 6) |
                 (static_cast<unsigned char>(s[i + 2]) & 0x3F);
        } else if ((b0 & 0xF8) == 0xF0 && i + 3 < s.size()) {
            len = 4;
            cp = ((b0 & 0x07) << 18) |
                 ((static_cast<unsigned char>(s[i + 1]) & 0x3F) << 12) |
                 ((static_cast<unsigned char>(s[i + 2]) & 0x3F) << 6) |
                 (static_cast<unsigned char>(s[i + 3]) & 0x3F);
        }
        if (cp >= 0x10000) {
            cp -= 0x10000;
            if (unit == idx) {
                out = 0xD800 + (cp >> 10);
                return true;
            }
            if (unit + 1 == idx) {
                out = 0xDC00 + (cp & 0x3FF);
                return true;
            }
            unit += 2;
        } else {
            if (unit == idx) {
                out = cp;
                return true;
            }
            unit += 1;
        }
        i += len;
    }
    return false;
}
}  // namespace

#include "../framework/heap_adapter.h"
#include "../framework/bitmap_shadow.h"  // S109 ROOT-033: getDrawable raster decode
#include "../framework/view_ancestry.h"  // G12 FIX-G12-001: AOSP framework ancestry law
#include "../storage/sqlite_shadow.h"    // M3 F-ROOM-CHAIN: SQLite family shadow
#include "../resources/resource_runtime.h"  // G10 FIX-G10-002: early classifier wiring
#include "../resources/font_family.h"    // C9-16/C9-17 (CODER 9): font-family + weight law
#include "../resources/plurals.h"        // C9-20 (CODER 9): CLDR plural-category law
#include <png.h>                          // C9-7 (CODER 9): Bitmap.compress PNG encode
#include <setjmp.h>                       // C9-7: libpng error contract
#include <chrono>
#include <unordered_map>  // CONT-29 W1: METHOD-CENSUS (env-gated, read-only)
#include <x86intrin.h>  // S61 PERF: __rdtsc phase timers
#include <atomic>
#include <algorithm>
#include <iostream>
#include <malloc.h>
#include <fstream>
#include <regex>
#include <sstream>
#include <iomanip>
#include <cassert>
#include <cctype>    // EXP-071 Phase 6: std::toupper/std::tolower for String.toUpperCase/toLowerCase
#include <fcntl.h>   // LOADING-CAMPAIGN (R-2 FIX): real host fds for openFd/PFD
#include <unistd.h>  // LOADING-CAMPAIGN: ::open/::close/::dup
#include <unordered_set>
#include <set>            // F-023: default-interface-method dispatch visited set

// ────────────────────────────────────────────────────────────────────────
// CONT-96 W1 (F-074 throughput law): diagnostic env presence-checks used
// to call std::getenv() on EVERY interpreter instruction / method entry —
// an environ walk per opcode (measured as a real fraction of the ~310K
// ins/s interpreter wall on the 30s Telegram gate; see the 14530-site
// note for the single-site precedent). Diagnostic flags are
// process-constant: diag_env() caches the first-use answer keyed by the
// literal POINTER (every diagnostic call site passes a string literal;
// literals are stable for the process lifetime). Identical answers,
// identical stderr when a flag is set — only the per-op environ walk is
// gone. Value-using sites (find(getenv(...)), env[0]=='0') keep their
// raw getenv by design.
// ────────────────────────────────────────────────────────────────────────
static bool diag_env(const char* name) {
    struct Entry { const char* name; bool value; };
    static thread_local Entry table[96];
    static thread_local uint32_t count = 0;
    for (uint32_t i = 0; i < count; ++i)
        if (table[i].name == name) return table[i].value;
    const bool v = std::getenv(name) != nullptr;
    if (count < 96) {
        table[count].name = name;
        table[count].value = v;
        ++count;
    }
    return v;
}

#include "dex/dalvik_engine_internal.h"
#include "../resources/res_config.h"  // S16 #767 (IWYU): direct narrow resource include
namespace miniandroid {
namespace dalvik {

// ── S71 ROOT LAW #1: ancestry dispatch helper ──────────────────────────────
// Walks the receiver's superclass chain — DEX chain via class_to_superclass_
// (populated from every loaded dex at :568/:718) plus the built-in AOSP
// platform hierarchy (framework supers are NOT in the APK's DEX) — and
// returns the nearest ancestor name that the substring dispatch guards can
// see (Context/Activity/Service/Application families), or "" when the
// receiver has no framework ancestor. Bounded: 12 DEX hops max; the
// platform table itself terminates at Context (terminal, not a key).
// Platform hierarchy source: AOSP Application/Service/Activity/ContextWrapper
// class declarations (docs/upstream/aosp/CONTEXT_STRING_LAW.md pin).
std::string DalvikExecutionEngine::framework_ancestor_for_dispatch(
    const std::string& cls) {
    static const char* kGuardFamilies[] = {"Context", "Activity", "Service",
                                           "Application"};
    auto matches_guard_family = [&](const std::string& c) {
        for (const char* f : kGuardFamilies)
            if (c.find(f) != std::string::npos) return true;
        return false;
    };
    // AOSP platform hierarchy (class → direct superclass).
    static const std::map<std::string, std::string> kPlatformSuper = {
        {"Landroid/app/Application;", "Landroid/content/Context;"},
        {"Landroid/app/Service;", "Landroid/content/Context;"},
        {"Landroid/app/Activity;", "Landroid/content/ContextThemeWrapper;"},
        {"Landroid/app/Dialog;", "Landroid/content/Context;"},
        {"Landroid/content/ContextThemeWrapper;", "Landroid/content/Context;"},
        {"Landroid/content/ContextWrapper;", "Landroid/content/Context;"},
    };
    std::string cur = cls;
    for (int hop = 0; hop < 12 && !cur.empty(); ++hop) {
        auto it = class_to_superclass_.find(cur);
        std::string sup = (it != class_to_superclass_.end()) ? it->second : "";
        if (sup.empty()) {
            auto pit = kPlatformSuper.find(cur);
            if (pit != kPlatformSuper.end()) sup = pit->second;
        }
        if (sup.empty()) break;
        if (matches_guard_family(sup)) return sup;
        cur = sup;
    }
    return "";
}

// F-150 (S72-W4): hierarchy-aware Thread receiver test. Ground truth:
// zhangman.github.snake @ b4968c39 — GameMainThread.run's unqualified
// sleep(1000/mSpeed) compiles to invoke-static
// Lzhangman/github/snake/SnakePanelView$GameMainThread;->sleep(J)V (javac
// emits the SUBCLASS descriptor for inherited static members), and
// reStartGame's new GameMainThread().start() compiles to invoke-virtual on
// the SUBCLASS. Literal `class_name == Thread` guards never saw those
// calls: the loop spun to the F-084 cap (silent wrongness, §038). The
// DEX superclass chain (class_to_superclass_, loaded from every dex)
// resolves the receiver to Thread; Object terminates the walk.
bool DalvikExecutionEngine::is_thread_receiver(const std::string& cls) {
    if (cls == "Ljava/lang/Thread;") return true;
    std::string cur = cls;
    for (int hop = 0; hop < 12 && !cur.empty(); ++hop) {
        auto it = class_to_superclass_.find(cur);
        if (it == class_to_superclass_.end()) return false;
        cur = it->second;
        if (cur == "Ljava/lang/Thread;") return true;
        if (cur == "Ljava/lang/Object;") return false;
    }
    return false;
}

// EXP-042 Phase 4: Singleton cache helper.
// Returns an existing heap object for the given class descriptor, or allocates
// a fresh one. Cached in api_singletons_ so that getResources() always returns
// the same Resources object across the entire APK execution.
// ── S88 F-NEW-179 — keyed-by-path directory File law ────────────────
// AOSP ContextImpl.getFilesDir/getCacheDir/getExternalFilesDir(“none”)/
// getExternalCacheDir each return a STABLE File for that directory,
// carrying its own path. The previous class-keyed singleton answered the
// SAME pathless File for all four — File.getParentFile then computed no
// parent and answered null (microtimer single-instance guard NPE at
// h/f.v getParentFile).
DalvikValue DalvikExecutionEngine::get_or_create_dir_file(const std::string& path) {
    static const std::string kFileDesc = "Ljava/io/File;";
    // GATE A (issue #370): an application NEVER sees a host path (AOSP
    // ContextImpl law). Store-internal host backings map to their
    // ANDROID-LOGICAL spelling (/data/data/<pkg>/…, /data/app/<pkg>/…,
    // /storage/emulated/0/…, /system/fonts/…) BEFORE the File object is
    // minted; the physical mapping happens in resolve_android_path at
    // open time. Non-store paths (Environment statics, device nodes)
    // pass through unchanged.
    std::string visible = Storage::logical_android_path(path);
    if (visible.empty()) visible = path;
    auto it = dir_files_.find(visible);
    if (it != dir_files_.end() && heap_.has_object(it->second)) {
        DalvikValue v;
        v.type = DalvikType::OBJECT_REF;
        v.object_id = it->second;
        v.class_desc = kFileDesc;
        return v;
    }
    const uint32_t obj_id = heap_.allocate(
        kFileDesc, pc_, call_stack_.empty() ? 0 : call_stack_.top().frame_id);
    heap_.set_object_field(obj_id, "path", DalvikValue::make_string(visible, 0));
    dir_files_[visible] = obj_id;
    DalvikValue v;
    v.type = DalvikType::OBJECT_REF;
    v.object_id = obj_id;
    v.class_desc = kFileDesc;
    return v;
}

// ── S186h F-NEW-188c — obfuscated androidx FragmentManager REAL-INIT law ──
// Probe (tibarj.tranquilstopwatch #170, fresh store, real-dalvik trace):
//   FCV internal ctor (kept name — referenced from layout XML) calls the
//   R8-renamed FragmentManager body: `Lb1/t0;.A(I)Lb1/a0;` (=
//   findFragmentById) reads `Lb0/k;.a` (the fragment store) at its pc=2
//   and NPEs because the F-NEW-188 singleton was minted under the
//   CANONICAL name with an empty field set — the FM <init> never ran.
//   The existing F-NEW-188b findFragmentById intercept is name-keyed and
//   cannot fire on obfuscated method names (A/B/C…), so the real body
//   executed on empty state.
// LAW (generic, Rule 6 — semantics not names):
//   1. The app's REAL FragmentManager class is recoverable STRUCTURALLY:
//      FragmentContainerView's internal constructor signature is
//      (Context, AttributeSet, L<real-fm>;) — R8 can rename FragmentManager
//      but NOT FragmentContainerView (kept for XML) and NOT the signature.
//   2. Mint ONE object; alias BOTH the canonical key and the real class
//      key to it (identity law F-NEW-188 preserved).
//   3. Execute the real <init>()V of the real class on that object ONCE.
//      The store fields then hold genuine androidx state and ANY obfuscated
//      method body executes lawfully — an empty manager answers the
//      androidx @Nullable null contract from its own bytecode tail
//      (measured: b1/t0.A falls through to const/4 v6,0; return-object).
//      No synthetic null-return shim is added for the obfuscated path
//      (SQLITE Rule 1: vend the real behavior, don't rewrite it).
// NOTE: law state lives in function-local statics (NOT class members) —
//   adding members to DalvikExecutionEngine changes sizeof() and would ODR-
//   mismatch the other translation units' objects without a full rebuild
//   (measured S186h: mixed-layout relink crashed dooz golden in
//   std::string::_M_assign during APPLICATION_CREATE).
// F-C4-615b (W14): the INSTANCE-INDEPENDENT real-FM-class resolver.
// The engine object can be RECREATED between the provider phase and the
// activity phase (measured live, itsfrz: the S186h realinit bound
// api_singletons_["LU1/K;"]=obj#16 on the FIRST instance; the SECOND
// instance's map never got the binding because the realinit's static
// done-set still held oid 16 — function-local statics survive instances
// while member maps do not). This resolver runs off the DEX REPORT
// (instance-shared) with its own file-scope cache, so ANY instance can
// re-derive the class name.
static std::string g_w14_resolved_real_fm_class_;
static bool g_w14_resolved_real_fm_done_ = false;

const std::string& w14_resolve_real_fm_class(
    const dex::DexReport* dex_report) {
    if (!g_w14_resolved_real_fm_done_) {
        g_w14_resolved_real_fm_done_ = true;
        if (dex_report != nullptr) {
            const std::string fcv =
                "Landroidx/fragment/app/FragmentContainerView;";
            for (const auto& cls : dex_report->classes) {
                if (cls.name != fcv) continue;
                for (const auto& m : cls.direct_methods) {
                    if (!m.is_constructor) continue;
                    // Internal ctor = 3 params: (Context, AttributeSet, FM)
                    if (m.parameters.size() != 3) continue;
                    const std::string& third = m.parameters[2];
                    if (third.size() > 2 && third[0] == 'L' &&
                        third != fcv &&
                        third != "Landroidx/fragment/app/FragmentManager;") {
                        g_w14_resolved_real_fm_class_ = third;
                    }
                }
                break;
            }
        }
        if (!g_w14_resolved_real_fm_class_.empty()) {
            std::cerr << "[F-NEW-188c/W14] resolved real FM class = "
                      << g_w14_resolved_real_fm_class_ << std::endl;
        }
    }
    return g_w14_resolved_real_fm_class_;
}

// ── C10b (M69, #373): the real androidx fragment chain walk ──────────────
// See the declaration comment in dalvik_engine_impl.h. The field keys are
// the S134 qualified keys the DEX iput path writes for DEX-defined
// (androidx) classes; the bare-name legacy mirror is the fallback (the
// dual-write law keeps both fed).
bool DalvikExecutionEngine::real_fragment_chain_attached(
    uint32_t recv_oid, bool from_controller) const {
    return real_fragment_chain_fm(recv_oid, from_controller) != 0;
}

uint32_t DalvikExecutionEngine::real_fragment_chain_fm(
    uint32_t recv_oid, bool from_controller) const {
    if (recv_oid == 0 || !heap_.has_object(recv_oid)) return 0;
    auto obj_field = [&](uint32_t oid,
                         const char* key) -> uint32_t {
        auto v = heap_.get_object_field(oid, key);
        if (v && v->type == DalvikType::OBJECT_REF && v->object_id != 0 &&
            heap_.has_object(v->object_id))
            return v->object_id;
        return 0;
    };
    uint32_t host = 0;
    if (from_controller) {
        host = obj_field(
            recv_oid, "Landroidx/fragment/app/FragmentController;->mHost");
        if (!host)
            host = obj_field(recv_oid, "mHost");
        if (!host) return 0;
    } else {
        const uint32_t controller = obj_field(
            recv_oid, "Landroidx/fragment/app/FragmentActivity;->mFragments");
        const uint32_t controller2 =
            controller ? controller : obj_field(recv_oid, "mFragments");
        if (!controller2) return 0;
        host = obj_field(
            controller2, "Landroidx/fragment/app/FragmentController;->mHost");
        if (!host) host = obj_field(controller2, "mHost");
        if (!host) return 0;
    }
    const uint32_t fm = obj_field(
        host, "Landroidx/fragment/app/FragmentHostCallback;->mFragmentManager");
    const uint32_t fm2 = fm ? fm : obj_field(host, "mFragmentManager");
    if (!fm2) return 0;
    // attachController wrote mHost (the "attached" marker enqueueAction
    // checks on AOSP).
    uint32_t fm_host = obj_field(
        fm2, "Landroidx/fragment/app/FragmentManager;->mHost");
    if (!fm_host) fm_host = obj_field(fm2, "mHost");
    return fm_host != 0 ? fm2 : 0;
}

void DalvikExecutionEngine::realinit_fragment_manager_singleton(uint32_t fm_oid) {
    static std::set<uint32_t>& done = *new std::set<uint32_t>();
    static std::string resolved_real_fm_class_;
    static bool real_fm_class_resolved_ = false;

    if (fm_oid == 0 || done.count(fm_oid)) return;

    if (!real_fm_class_resolved_) {
        real_fm_class_resolved_ = true;
        resolved_real_fm_class_ = w14_resolve_real_fm_class(dex_report_);
        if (!resolved_real_fm_class_.empty()) {
            std::cerr << "[F-NEW-188c] resolved real FM class = "
                      << resolved_real_fm_class_ << std::endl;
        } else {
            std::cerr << "[F-NEW-188c] no obfuscated FM signature found "
                         "(canonical androidx layout) — real-init skipped"
                      << std::endl;
        }
    }

    const std::string& real_fm = resolved_real_fm_class_;
    if (real_fm.empty()) return;

    // Identity law: ONE object, TWO keys (canonical + real class).
    auto it = api_singletons_.find(real_fm);
    if (it != api_singletons_.end() && it->second != fm_oid) {
        std::cerr << "[F-NEW-188c] WARNING real-FM key already bound to obj#"
                  << it->second << " (kept existing binding)" << std::endl;
        return;
    }
    api_singletons_[real_fm] = fm_oid;

    // Run the real <init>()V ONCE on the shared object.
    done.insert(fm_oid);
    DalvikValue rv;
    DalvikExecutionResult res;
    std::vector<DalvikValue> args;
    args.push_back(DalvikValue::make_object(fm_oid, real_fm));
    bool ok = try_recursive_invoke(real_fm, "<init>", args, rv, res);
    std::cerr << "[F-NEW-188c] real-init " << real_fm << " obj#" << fm_oid
              << " ok=" << (ok ? 1 : 0) << std::endl;
}

DalvikValue DalvikExecutionEngine::get_or_create_singleton(const std::string& class_desc) {
    auto it = api_singletons_.find(class_desc);
    if (it != api_singletons_.end()) {
        // Verify the object still exists in the heap
        if (heap_.has_object(it->second)) {
            DalvikValue v;
            v.type = DalvikType::OBJECT_REF;
            v.object_id = it->second;
            v.class_desc = class_desc;
            return v;
        }
        // CONT-94 probe (bounded): a cached singleton whose heap object is
        // gone is an identity break — log it instead of silently reallocating.
        static thread_local uint64_t c94_stale = 0;
        if (class_desc.find("LaunchActivity") != std::string::npos &&
            c94_stale < 8) {
            ++c94_stale;
            std::cerr << "[C94-SINGLETON] STALE cached " << class_desc
                      << " id=" << it->second << " (heap object missing)"
                      << std::endl;
        }
    }
    // CONT-94 probe (bounded): which key missed, and what we allocate.
    static thread_local uint64_t c94_miss = 0;
    bool c94_probe = class_desc.find("LaunchActivity") != std::string::npos;
    if (c94_probe && c94_miss < 8) {
        ++c94_miss;
        std::cerr << "[C94-SINGLETON] MISS " << class_desc
                  << " (no cache entry) -> allocating new" << std::endl;
    }
    uint32_t obj_id = heap_.allocate(class_desc, pc_,
                                    call_stack_.empty() ? 0 : call_stack_.top().frame_id);
    api_singletons_[class_desc] = obj_id;
    if (c94_probe && c94_miss <= 8) {
        std::cerr << "[C94-SINGLETON] allocated " << class_desc
                  << " obj#" << obj_id << std::endl;
    }
    // Pre-populate known fields for some singletons
    if (class_desc == "Landroid/util/DisplayMetrics;") {
        DalvikValue density;
        density.type = DalvikType::FLOAT32;
        density.float_val = 2.625f;  // THE device-density law (F-149: was
                                     // 1.0 — silently diverged from the
                                     // inflater DeviceMetrics authority)
        heap_.set_object_field(obj_id, "density", density);
        DalvikValue density_dpi;
        // T9-M03 (#752): the same ONE screen authority as every other
        // materialization path (was 420/2.625/1080/1920 hardcode).
        const auto& t9_cfg = resources::device_config();
        const float t9_den =
            t9_cfg.density ? (float)t9_cfg.density / 160.0f : 2.625f;
        density_dpi.type = DalvikType::INT32;
        density_dpi.int_val = (int32_t)t9_cfg.density;
        heap_.set_object_field(obj_id, "densityDpi", density_dpi);
        DalvikValue scaled_d;
        scaled_d.type = DalvikType::FLOAT32;
        scaled_d.float_val = t9_den;  // fontScale 1.0 (F-023 default)
        heap_.set_object_field(obj_id, "scaledDensity", scaled_d);
        DalvikValue width_px;
        width_px.type = DalvikType::INT32;
        width_px.int_val = (int32_t)t9_cfg.screenWidth;
        heap_.set_object_field(obj_id, "widthPixels", width_px);
        DalvikValue height_px;
        height_px.type = DalvikType::INT32;
        height_px.int_val = (int32_t)t9_cfg.screenHeight;
        heap_.set_object_field(obj_id, "heightPixels", height_px);
        DalvikValue screen_layout;
        screen_layout.type = DalvikType::INT32;
        screen_layout.int_val = 0x40;  // SCREENLAYOUT_SIZE_NORMAL
        heap_.set_object_field(obj_id, "screenLayout", screen_layout);
        DalvikValue orientation;
        orientation.type = DalvikType::INT32;
        orientation.int_val = 1;  // ORIENTATION_PORTRAIT
        heap_.set_object_field(obj_id, "orientation", orientation);
        // F-023 (AOSP Configuration.setToDefaults law): fontScale defaults
        // to 1.0f on a fresh Configuration. Material3's non-linear font
        // scaling path check()s "fontScale > 1" when the app opts into
        // non-linear scaling — with an unset (0.0) fontScale the check
        // throws "You should only apply non-linear scaling to font scales
        // > 1" during the FIRST composition (dooz M1/i.f chain, Material3
        // Typography init). Real devices report the user's fontScale
        // (default 1.0 = no scaling).
        DalvikValue font_scale;
        font_scale.type = DalvikType::FLOAT32;
        font_scale.float_val = 1.0f;  // AOSP Configuration.setToDefaults()
        heap_.set_object_field(obj_id, "fontScale", font_scale);
    } else if (class_desc == "Landroid/content/res/Configuration;") {
        // M36 (the #573 board chain, root-caused 2026-12-18): the F-023
        // fontScale=1.0 seeding above sat INSIDE the DisplayMetrics block
        // — this split TU's get_or_create_singleton never had the
        // Configuration branch the dormant monolith mirror carries
        // (dalvik_engine.cpp:101330), so the Resources.getConfiguration()
        // SINGLETON shipped with NO fontScale field. Live face (dooz,
        // MINIANDROID_CFG_FS_TRACE): Lkk;.a(context) — the compose density
        // factory — iget Configuration;->fontScale answered the fabricated
        // 0.0 default → Lsw;(2.625, 0.0) → MultiParagraphLayoutCache packed
        // InlineDensity(2.625, 0.0) from the FIRST text layout → post-tap
        // (New Game) text relayouts degenerated (textLayoutResult=null,
        // constraints=null, history→16k) → the uncaught draw-phase
        // "could not provide TextLayoutResult" ISE storm → the 120s
        // recomposition churn → the surface collapse to white. The fix is
        // the mirror restoration: the monolith block, verbatim law.
        DalvikValue screen_layout;
        screen_layout.type = DalvikType::INT32;
        screen_layout.int_val = 0x40;  // SCREENLAYOUT_SIZE_NORMAL
        heap_.set_object_field(obj_id, "screenLayout", screen_layout);
        DalvikValue orientation;
        orientation.type = DalvikType::INT32;
        orientation.int_val = 1;  // ORIENTATION_PORTRAIT
        heap_.set_object_field(obj_id, "orientation", orientation);
        // F-023 (AOSP Configuration.setToDefaults law): fontScale defaults
        // to 1.0f on a fresh Configuration. Material3's non-linear font
        // scaling path check()s "fontScale > 1" when the app opts into
        // non-linear scaling — with an unset (0.0) fontScale the check
        // throws "You should only apply non-linear scaling to font scales
        // > 1" during the FIRST composition (dooz M1/i.f chain, Material3
        // Typography init). Real devices report the user's fontScale
        // (default 1.0 = no scaling).
        DalvikValue cfg_font_scale;
        cfg_font_scale.type = DalvikType::FLOAT32;
        cfg_font_scale.float_val = 1.0f;  // AOSP Configuration.setToDefaults()
        heap_.set_object_field(obj_id, "fontScale", cfg_font_scale);
    } else if (class_desc == "Ljava/io/File;") {
        DalvikValue path;
        path.type = DalvikType::STRING_REF;
        path.string_val = "/tmp/miniandroid/files";
        path.ref_id = 0;
        heap_.set_object_field(obj_id, "path", path);
    }
    DalvikValue v;
    v.type = DalvikType::OBJECT_REF;
    v.object_id = obj_id;
    v.class_desc = class_desc;
    return v;
}

// ============================================================================
// Utility Methods
// ============================================================================

void DalvikExecutionEngine::log(const std::string& msg) {
    if (verbose_) {
        std::cerr << "[DalvikEngine] " << msg << std::endl;
    }
}

std::string DalvikExecutionEngine::to_hex(uint32_t val) const {
    std::ostringstream o;
    o << "0x" << std::hex << val;
    return o.str();
}

std::string DalvikExecutionEngine::to_hex16(uint16_t val) const {
    std::ostringstream o;
    o << "0x" << std::hex << std::setw(4) << std::setfill('0') << val;
    return o.str();
}

int32_t DalvikExecutionEngine::read_signed_literal(uint16_t val) const {
    // Sign-extend 16-bit to 32-bit
    return static_cast<int32_t>(static_cast<int16_t>(val));
}

std::string DalvikExecutionEngine::get_timestamp() const {
    auto now = std::chrono::system_clock::now();
    auto time_t = std::chrono::system_clock::to_time_t(now);
    std::ostringstream ss;
    ss << std::put_time(std::gmtime(&time_t), "%Y-%m-%dT%H:%M:%SZ");
    return ss.str();
}

// ============================================================================
// Execution Result Serialization
// ============================================================================

json DalvikExecutionResult::to_full_report() const {
    json report;
    report["experiment"] = experiment_id;
    report["timestamp"] = timestamp;
    report["apk"] = apk_name;
    report["sha256"] = apk_sha256;
    
    report["entry_point"] = {
        {"class", main_class},
        {"method", main_method}
    };
    
    report["final_status"] = [this]() -> std::string {
        switch (final_status) {
            case FinalStatus::COMPLETED_SUCCESS: return "SUCCESS";
            case FinalStatus::COMPLETED_PARTIAL: return "PARTIAL";
            case FinalStatus::HALTED_UNIMPLEMENTED_OPCODE: return "HALTED_OPCODE";
            case FinalStatus::HALTED_MISSING_METHOD: return "HALTED_METHOD";
            case FinalStatus::HALTED_API_ERROR: return "HALTED_API";
            case FinalStatus::HALTED_STACK_OVERFLOW: return "HALTED_STACK";
            case FinalStatus::CRASH_EXCEPTION: return "CRASH";
            default: return "UNKNOWN";
        }
    }();
    
    report["halt_reason"] = halt_reason;
    
    report["statistics"] = {
        {"instructions_executed", total_instructions_executed},
        {"opcodes_decoded", total_opcodes_decoded},
        {"execution_ms", total_execution_ms},
        {"heap_objects", heap.size()},
        {"max_call_depth", call_stack.max_depth()},
        {"total_calls", call_stack.get_completed_frames().size()}
    };
    
    report["call_stack"] = call_stack.dump_all_calls();
    report["heap"] = heap.dump();
    
    report["instruction_traces"] = json::array();
    for (const auto& t : instruction_traces) {
        report["instruction_traces"].push_back(t.to_json());
    }
    
    report["api_calls"] = json::array();
    for (const auto& c : api_call_traces) {
        report["api_calls"].push_back(c.to_json());
    }
    
    report["final_registers"] = final_registers;
    
    return report;
}

// ── F-BG-11 (ANDROID-RUNTIME-04): the alarm clock law + the delivery pump
// ═══════════════════════════════════════════════════════════════════════════
// AOSP law: AlarmManagerService owns the pending-alarm table; the app
// process only ARMS it. MiniAndroid's split:
//   * PendingIntentShadow owns the TABLE semantics (one alarm per sender
//     identity, scheduling-replaces, deterministic pop order).
//   * THE ENGINE owns the clocks (one authority per clock), the PUMP and
//     the delivery: a due alarm routes through the SAME gated send
//     pipeline (c7_send_pending_intent) an app-context send() uses —
//     BROADCAST → ContextWrapper.sendBroadcast (own + xpkg resolution,
//     exported/permission gates), SERVICE → startService, ACTIVITY → the
//     resolve + gate + queue law.
//   * F-BG-14: the engine also owns the REGISTRY FILE
//     (<data-root>/system/alarm_manager.json — platform state, not app
//     data) so a SIGKILL cannot lose pending alarms.

void DalvikExecutionEngine::install_alarm_clock_law() {
    if (shadow_registry_ == nullptr) return;
    auto* pis = shadow_registry_->find_as<framework::PendingIntentShadow>();
    auto* hs = shadow_registry_->find_as<framework::HandlerShadow>();
    if (pis == nullptr || hs == nullptr) return;
    if (pis->has_now_providers()) return;  // one wiring, one authority
    // One clock, one authority: wall = the ANCHORED REAL clock
    // (F-BG-47b, the M74 regression fix): kW23WallAnchorMs + real ms
    // since first install — monotonic, REAL rate. The pre-fix provider
    // answered the device clock (boot base + Looper virtual time), whose
    // rate is per-message, not per-millisecond: anothermon's CPU% math
    // divides by Date/Calendar deltas between /proc samples, the virtual
    // deltas were ~0, CPU% saturated, and the graph's red area filled the
    // whole panel (anchor face 4b07e628 -> 85e21dc4; the loading dialog
    // also vanished). AOSP law: wall APIs advance with real time; the
    // deterministic anchor base preserves cross-run reproducibility, and
    // better.alarm's two-clock fix (F-BG-47) holds — Calendar/Date/
    // Instant and the AlarmManager RTC comparison read THIS provider.
    // elapsed/virtual keep the deterministic Looper time (scheduling).
    static const auto w47b_t0 = std::chrono::steady_clock::now();
    pis->set_clock_providers(
        []() {
            return kW23WallAnchorMs +
                   std::chrono::duration_cast<std::chrono::milliseconds>(
                       std::chrono::steady_clock::now() - w47b_t0)
                       .count();
        },
        [hs]() { return hs->virtual_now_ms(); },
        [hs]() { return hs->virtual_now_ms(); });
    w23_wall_provider_ = []() {
        return kW23WallAnchorMs +
               std::chrono::duration_cast<std::chrono::milliseconds>(
                   std::chrono::steady_clock::now() - w47b_t0)
                   .count();
    };
    // F-BG-14: platform-owned alarm table. Identity comes from the Intent
    // record (filterEquals fields), and every mutation flushes the registry
    // so a SIGKILL cannot lose the alarms.
    pis->set_intent_identity_provider(
        [this](uint32_t intent_oid) { return alarm_intent_identity(intent_oid); });
    pis->set_on_alarm_change([this]() { persist_alarm_registry(); });
    std::cerr << "[ALARM-MANAGER] clock providers installed (wall, "
                 "elapsed, virtual) — alarms deliver on the virtual "
                 "timeline" << std::endl;
}

size_t DalvikExecutionEngine::live_alarms() const {
    if (shadow_registry_ == nullptr) return 0;
    auto* pis = shadow_registry_->find_as<framework::PendingIntentShadow>();
    return pis ? pis->live_alarms() : 0;
}

int DalvikExecutionEngine::pump_due_alarms() {
    if (shadow_registry_ == nullptr) return 0;
    auto* pis = shadow_registry_->find_as<framework::PendingIntentShadow>();
    auto* hs = shadow_registry_->find_as<framework::HandlerShadow>();
    if (pis == nullptr || hs == nullptr) return 0;
    // F-BG-14: the registry is loaded on the first pump — the earliest point
    // where the heap and the IntentShadow records are both live (the alarm
    // table must be rebuilt into REAL Intent objects, not fake ids).
    if (!alarm_registry_loaded_) {
        alarm_registry_loaded_ = true;
        restore_alarm_registry();
    }
    const int64_t now_ms = hs->virtual_now_ms();
    std::vector<framework::PendingIntentShadow::FiredAlarm> fired;
    if (pis->pop_due_alarms(now_ms, &fired) == 0) return 0;
    int delivered = 0;
    static thread_local uint64_t fbg11_fire_log = 0;
    for (const auto& fa : fired) {
        // AOSP delivery: the alarm fires its PendingIntent — the SAME
        // gated pipeline the app-context send() law uses (BROADCAST →
        // sendBroadcast resolution/gates, SERVICE → startService,
        // ACTIVITY → resolve + gate + queue).
        std::string err;
        const bool ok = c7_send_pending_intent(fa.kind, fa.intent_oid, err);
        if (fbg11_fire_log++ < 64)
            std::cerr << "[ALARM-FIRE] kind=" << fa.kind
                      << " rc=" << fa.request_code
                      << " intent=" << fa.intent_oid
                      << " dispatch=" << (ok ? "delivered" : "refused")
                      << (ok ? "" : (" (" + err + ")")) << std::endl;
        if (ok) ++delivered;
    }
    return delivered;
}

// ── F-BG-14 (ANDROID-RUNTIME-04) — PERSISTENT SYSTEM-OWNED ALARM REGISTRY
//
// AOSP law: alarms live in system_server (AlarmManagerService.mAlarmList over
// PendingIntentRecord keys), NOT in the app process. Killing the app therefore
// does not lose them; the service re-launches the owner when one is due.
// MiniAndroid kept the table in PendingIntentShadow (process-local) and the
// frozen Intent as a heap object id, so SIGKILL lost both
// (F-BG-13-PD-1, measured: 0 deliveries after relaunch).
//
// This registry gives the runtime the AOSP ownership split:
//   <data-root>/system/alarm_manager.json   ← platform state, not app data
//   {"version":1,"alarms":[{identity,kind,requestCode,flags,type,
//                           triggerMillis,intervalMillis,intent:{...}}]}
//
// * No heap object id is ever persisted — the Intent is serialized by VALUE
//   (action, component, package, categories, type, data, string extras) and
//   re-synthesized into a fresh heap Intent + IntentShadow record on load.
// * Writes are atomic (tmp file + rename) so an interrupted flush leaves the
//   previous registry intact (interrupted-write law).
// * A corrupt/unknown-version file is quarantined as .corrupt and ignored —
//   the device boots with an empty alarm table instead of dying (AOSP:
//   a bad AlarmManagerService state is dropped, the device still boots).
// * Alarms whose trigger is already past fire at the next pump (AOSP
//   past-due delivery law), which is what "kill → relaunch → DELIVERED"
//   means in practice.
// ═══════════════════════════════════════════════════════════════════════════
namespace {
std::string fbg14_registry_path() {
    return (std::filesystem::path(Storage::app_data_root()) /
            "system" / "alarm_manager.json").string();
}
}  // namespace

std::string DalvikExecutionEngine::alarm_registry_path() const {
    return fbg14_registry_path();
}

// Canonical sender identity used by the shadow's arm/cancel reconciliation.
std::string DalvikExecutionEngine::alarm_intent_identity(uint32_t intent_oid) {
    if (shadow_registry_ == nullptr) return std::string();
    auto* ish = shadow_registry_->find_as<framework::IntentShadow>();
    if (ish == nullptr || intent_oid == 0) return std::string();
    auto rec = ish->get_or_create_intent(intent_oid);
    if (!rec) return std::string();
    return rec->action + "|" + rec->component_package + "|" +
           rec->component_class + "|" + rec->type + "|" + rec->data_scheme +
           rec->data_host + rec->data_path;
}

// Persist the live alarm table. Called from the shadow after every mutation.
void DalvikExecutionEngine::persist_alarm_registry() {
    if (alarm_restore_in_progress_ || shadow_registry_ == nullptr) return;
    auto* pis = shadow_registry_->find_as<framework::PendingIntentShadow>();
    auto* ish = shadow_registry_->find_as<framework::IntentShadow>();
    if (pis == nullptr || ish == nullptr) return;
    nlohmann::json doc;
    doc["version"] = 1;
    doc["alarms"] = nlohmann::json::array();
    // The registry is DEVICE state (system_server), but this process only
    // owns its own rows: keep every row another package owns verbatim.
    {
        std::ifstream prev(fbg14_registry_path());
        if (prev.good()) {
            try {
                nlohmann::json old_doc = nlohmann::json::parse(prev);
                for (auto& row : old_doc.value("alarms", nlohmann::json::array())) {
                    const std::string owner = row.value("owner", std::string());
                    if (!owner.empty() && owner != package_name_)
                        doc["alarms"].push_back(row);
                }
            } catch (...) { /* a corrupt file is replaced, never trusted */ }
        }
    }
    for (const auto& a : pis->alarms()) {
        nlohmann::json row;
        row["identity"] = a.identity;
        row["kind"] = a.kind;
        row["requestCode"] = a.request_code;
        row["flags"] = a.pi_flags;
        row["type"] = a.type;
        row["triggerMillis"] = a.trigger_ms;
        row["intervalMillis"] = a.interval_ms;
        const uint32_t ioid = pis->live_intent_oid(a.pi_oid);
        auto rec = ish->get_or_create_intent(ioid != 0 ? ioid : a.intent_oid);
        nlohmann::json in = nlohmann::json::object();
        if (rec) {
            in["action"] = rec->action;
            in["componentPackage"] = rec->component_package;
            in["componentClass"] = rec->component_class;
            in["packageName"] = rec->package_name;
            in["type"] = rec->type;
            in["dataScheme"] = rec->data_scheme;
            in["dataHost"] = rec->data_host;
            in["dataPath"] = rec->data_path;
            in["categories"] = rec->categories;
            nlohmann::json ex = nlohmann::json::object();
            for (const auto& [k, v] : rec->extras_string) ex[k] = v;
            in["extrasString"] = ex;
            nlohmann::json ei = nlohmann::json::object();
            for (const auto& [k, v] : rec->extras_int) ei[k] = v;
            in["extrasInt"] = ei;
        }
        row["owner"] = package_name_;
        row["intent"] = in;
        doc["alarms"].push_back(row);
    }
    const std::string path = fbg14_registry_path();
    const std::string tmp = path + ".tmp";
    std::error_code ec;
    std::filesystem::create_directories(
        std::filesystem::path(path).parent_path(), ec);
    {
        std::ofstream out(tmp, std::ios::trunc);
        if (!out.good()) return;  // never disturb a working registry
        out << doc.dump(2);
        out.flush();
        if (!out.good()) return;
    }
    std::filesystem::rename(tmp, path, ec);
    if (ec) std::filesystem::remove(tmp, ec);
    static thread_local uint64_t fbg14_persist_log = 0;
    if (fbg14_persist_log++ < 24)
        std::cerr << "[ALARM-REGISTRY] persisted " << doc["alarms"].size()
                  << " alarm(s) -> " << path << std::endl;
}

// Rebuild the heap Intent the way the app would have built it: a real
// Landroid/content/Intent; object plus its IntentShadow record. This is the
// engine Intent factory the F-BG-13 design was missing.
uint32_t DalvikExecutionEngine::synthesize_intent(const nlohmann::json& in) {
    if (shadow_registry_ == nullptr) return 0;
    auto* ish = shadow_registry_->find_as<framework::IntentShadow>();
    if (ish == nullptr) return 0;
    const uint32_t ioid = heap_.allocate("Landroid/content/Intent;", pc_, 0);
    auto rec = ish->get_or_create_intent(ioid);
    if (!rec) return 0;
    rec->intent_object_id = ioid;
    rec->action = in.value("action", std::string());
    rec->component_package = in.value("componentPackage", std::string());
    rec->component_class = in.value("componentClass", std::string());
    rec->package_name = in.value("packageName", std::string());
    rec->type = in.value("type", std::string());
    rec->data_scheme = in.value("dataScheme", std::string());
    rec->data_host = in.value("dataHost", std::string());
    rec->data_path = in.value("dataPath", std::string());
    if (in.contains("categories") && in["categories"].is_array())
        for (const auto& c : in["categories"])
            rec->categories.push_back(c.get<std::string>());
    if (in.contains("extrasString") && in["extrasString"].is_object())
        for (auto it = in["extrasString"].begin();
             it != in["extrasString"].end(); ++it)
            rec->extras_string[it.key()] = it.value().get<std::string>();
    if (in.contains("extrasInt") && in["extrasInt"].is_object())
        for (auto it = in["extrasInt"].begin(); it != in["extrasInt"].end();
             ++it)
            rec->extras_int[it.key()] = it.value().get<int32_t>();
    return ioid;
}

// Startup restoration: re-arm every persisted alarm onto the virtual timeline.
size_t DalvikExecutionEngine::restore_alarm_registry() {
    if (shadow_registry_ == nullptr) return 0;
    auto* pis = shadow_registry_->find_as<framework::PendingIntentShadow>();
    auto* hs = shadow_registry_->find_as<framework::HandlerShadow>();
    if (pis == nullptr || hs == nullptr || !pis->has_now_providers()) return 0;
    const std::string path = fbg14_registry_path();
    std::ifstream in(path);
    if (!in.good()) return 0;
    nlohmann::json doc;
    try {
        in >> doc;
    } catch (const std::exception& e) {
        in.close();
        std::error_code ec;
        std::filesystem::rename(path, path + ".corrupt", ec);
        std::cerr << "[ALARM-REGISTRY] corrupt registry quarantined ("
                  << e.what() << ") -> " << path << ".corrupt" << std::endl;
        return 0;
    }
    if (!doc.is_object() || doc.value("version", 0) != 1 ||
        !doc.contains("alarms") || !doc["alarms"].is_array()) {
        std::cerr << "[ALARM-REGISTRY] unknown format ignored (version="
                  << doc.value("version", -1) << ")" << std::endl;
        return 0;
    }
    alarm_restore_in_progress_ = true;
    size_t restored = 0;
    for (const auto& row : doc["alarms"]) {
        const std::string kind = row.value("kind", std::string());
        const std::string owner = row.value("owner", package_name_);
        if (owner != package_name_) continue;  // another app's alarm
        // A row this process armed moments ago is already live: it is not a
        // resurrection. Only rows from an earlier process count as restored.
        const std::string id = row.value("identity", std::string());
        bool already_live = false;
        for (const auto& live : pis->alarms())
            if (!id.empty() && live.identity == id) { already_live = true; break; }
        if (already_live) continue;
        const int32_t rc = row.value("requestCode", 0);
        const int32_t flags = row.value("flags", 0);
        if (kind.empty()) continue;
        const uint32_t ioid =
            synthesize_intent(row.value("intent", nlohmann::json::object()));
        if (ioid == 0) {
            std::cerr << "[ALARM-REGISTRY] skip rc=" << rc
                      << " (no Intent object synthesized)" << std::endl;
            continue;
        }
        framework::CallResult pi = pis->record_from(kind, rc, ioid, flags);
        const uint32_t pi_oid = pi.object_id;
        if (pi_oid == 0) {
            std::cerr << "[ALARM-REGISTRY] skip rc=" << rc
                      << " (PendingIntent record not rebuilt)" << std::endl;
            continue;
        }
        framework::PendingIntentShadow::Alarm a;
        a.pi_oid = pi_oid;
        a.kind = kind;
        a.request_code = rc;
        a.pi_flags = flags;
        a.intent_oid = ioid;
        a.type = row.value("type", 0);
        a.trigger_ms = row.value("triggerMillis", (int64_t)0);
        a.interval_ms = row.value("intervalMillis", (int64_t)0);
        a.identity = row.value("identity", std::string());
        if (a.identity.empty()) a.identity = pis->identity_for(pi_oid);
        // AOSP clock law, same conversion as schedule_alarm_from_ctx: the
        // delay is recomputed against the restored device clock, and a
        // past-due trigger lands at "now" (deliver on the next pump).
        const bool rtc = (a.type == 0 || a.type == 1);
        const int64_t now = rtc ? w23_wall_now_ms() : hs->device_now_ms();
        int64_t delay = a.trigger_ms - now;
        if (delay < 0 || delay > 100LL * 24 * 3600 * 1000) delay = 0;
        a.due_virtual_ms = hs->virtual_now_ms() + delay;
        pis->restore_alarm(a);
        ++restored;
        std::cerr << "[ALARM-REGISTRY] restored kind=" << kind << " rc=" << rc
                  << " type=" << a.type << " delay=" << delay
                  << "ms interval=" << a.interval_ms
                  << " identity=" << a.identity << std::endl;
    }
    alarm_restore_in_progress_ = false;
    std::cerr << "[ALARM-REGISTRY] " << restored
              << " alarm(s) restored from " << path << std::endl;
    return restored;
}

} // namespace dalvik
} // namespace miniandroid
