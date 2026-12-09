// SPDX-License-Identifier: MIT
// MiniAndroid Compatibility Runtime
// EXP-051 — Android Framework Shadow Registry
//
// A Robolectric-inspired "Shadow" architecture that lets Android API
// behavior be registered, dispatched, and tracked separately from the
// DEX bytecode interpreter.
//
// Design goals:
//   * Each Android framework concept (Thread, Looper, Activity, Intent,
//     View, Handler, ...) lives in its own Shadow subclass.
//   * Shadows register handlers for (class_name, method_name) pairs.
//   * The bridge consults the registry BEFORE falling through to the
//     legacy ad-hoc if/else chain in bridge_to_api.
//   * Every dispatched call is recorded for stub-debt measurement
//     (IMPLEMENTED vs STUBBED vs FALLBACK).
//   * Shadows own their persistent state (singletons, queues, registries)
//     so the engine itself stays free of framework-specific knowledge.
//
// Thread-safety: shadows are NOT thread-safe. The runtime is
// single-threaded (see EXP-051 thread-identity model); all shadow
// state is mutated only from the main interpreter thread.
//
// S13 header split (Issue #612): the stable dispatch contract
// (ApiCallStatus/CallContext/CallResult/Shadow) now lives in
// shadow_types.h and the HeapAllocator contract in shadow_allocator.h.
// This header keeps ONLY the registry surface. Historical consumers
// that reached all three through this header keep compiling unchanged
// (compatibility superset: both are re-included below).

#ifndef MINIANDROID_FRAMEWORK_SHADOW_REGISTRY_H
#define MINIANDROID_FRAMEWORK_SHADOW_REGISTRY_H

#include "shadow_types.h"      // S13 split: the stable dispatch contract
#include "shadow_allocator.h"  // S13 split: the heap contract (compat re-export)

namespace miniandroid { namespace framework {

// ─────────────────────────────────────────────────────────────────────────
// ShadowRegistry — collection of shadows consulted in registration order.
//
// Usage:
//   ShadowRegistry reg;
//   reg.set_heap(&my_heap_allocator);
//   reg.register_shadow<ThreadShadow>();
//   reg.register_shadow<LooperShadow>();
//   ...
//   CallResult r = reg.dispatch(ctx);
//   if (r.handled) { ... use r ... }
//
// Thread-safety: NOT thread-safe. Single-threaded runtime.
// ─────────────────────────────────────────────────────────────────────────
class ShadowRegistry {
public:
    ShadowRegistry() = default;

    void set_heap(HeapAllocator* heap) {
        heap_ = heap;
        // EXP-057: Must call init(heap) on ALL already-registered shadows.
        // Previously, init was only called at registration time — but at
        // that point heap_ was null (set_heap hasn't been called yet).
        // So all shadows had heap_ = nullptr, causing getIntent() and
        // other heap-dependent shadow methods to fail.
        if (heap_) {
            for (auto& s : shadows_) {
                s->init(heap_);
            }
        }
    }

    // Register a shadow. The registry takes ownership. Shadows are
    // consulted in registration order; first handled=true wins.
    template <typename T, typename... Args>
    T* register_shadow(Args&&... args) {
        auto shadow = std::make_unique<T>(std::forward<Args>(args)...);
        T* raw = shadow.get();
        shadow->set_registry(this);
        shadows_.push_back(std::move(shadow));
        if (heap_) raw->init(heap_);
        return raw;
    }

    // Also support pre-built shadows (for tests).
    void add_shadow(std::unique_ptr<Shadow> shadow) {
        shadow->set_registry(this);
        if (heap_) shadow->init(heap_);
        shadows_.push_back(std::move(shadow));
    }

    // Dispatch a method call. Walks shadows in registration order.
    // Returns the first CallResult with handled=true, or a
    // handled=false CallResult if nobody claimed the call.
    CallResult dispatch(const CallContext& ctx);

    // Aggregate stub-debt statistics across all shadows.
    struct Stats {
        size_t shadow_count = 0;
        size_t total_implemented = 0;  // sum of implemented_methods()
        size_t total_stubbed = 0;      // sum of stubbed_methods()
        size_t calls_dispatched = 0;   // runtime counter (since init)
        size_t calls_handled = 0;      // runtime counter
        size_t calls_fallback = 0;     // runtime counter (fell through to legacy)
    };
    Stats stats() const;

    // Lookup a registered shadow by name (for direct configuration).
    Shadow* find(const std::string& name) const;

    // S113 ROOT-059: true when any registered shadow claims the class.
    // The F-141 null-receiver guard routes shadow-claimed invokes to the
    // shadow's own null-receiver law (platform materialization) instead
    // of the ART NPE — androidx's platform chain (Builder→Impl30→consume*)
    // expects non-null WindowInsets objects everywhere, and the runtime's
    // platform law provides them.
    bool claims_class(const std::string& cls) const {
        for (const auto& s : shadows_)
            if (s->handles_class(cls)) return true;
        return false;
    }

    // Direct typed accessor (returns nullptr if not registered).
    template <typename T>
    T* find_as() const {
        for (const auto& s : shadows_) {
            if (auto p = dynamic_cast<T*>(s.get())) return p;
        }
        return nullptr;
    }

    // For testing: clear all state.
    void reset_counters() {
        calls_dispatched_ = 0;
        calls_handled_ = 0;
        calls_fallback_ = 0;
    }

private:
    HeapAllocator* heap_ = nullptr;
    std::vector<std::unique_ptr<Shadow>> shadows_;
    // Runtime counters (mutable so stats() can be const).
    mutable size_t calls_dispatched_ = 0;
    mutable size_t calls_handled_ = 0;
    mutable size_t calls_fallback_ = 0;
};
// ─────────────────────────────────────────────────────────────────────────
// Diagnostic dump (for the EXP-051 report).
// ─────────────────────────────────────────────────────────────────────────
std::string format_shadow_report(const ShadowRegistry& reg);

// MASTER CAMPAIGN FIX (F20 §23 — dual-registry correctness bug):
// ONE canonical registration list for the platform shadow set. Before this
// factory, main.cpp's cmd_run path and ApplicationRuntime each built their
// OWN registry with DIFFERENT shadow sets; whichever called
// DalvikExecutionEngine::set_shadow_registry last won, so shadows registered
// only on the losing registry (ThreadShadow, LooperShadow,
// ArchTaskExecutorShadow on the cmd_run path) were INVISIBLE to dispatch.
// That silently broke the androidx main-thread identity law
// (Looper.getMainLooper().getThread() == Thread.currentThread(), LifecycleRegistry
// enforceMainThreadIfNeeded) for every real APK whose DEX executes it —
// fr.neamar.kiss v224 was the motivating failure (IllegalStateException at
// LifecycleRegistry.enforceMainThreadIfNeeded → PARTIAL).
// Any future shadow MUST be added here exactly once.
void register_platform_shadows(ShadowRegistry& reg);
}} // namespace miniandroid::framework

#endif // MINIANDROID_FRAMEWORK_SHADOW_REGISTRY_H
