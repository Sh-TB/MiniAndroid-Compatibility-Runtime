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

#ifndef MINIANDROID_FRAMEWORK_SHADOW_REGISTRY_H
#define MINIANDROID_FRAMEWORK_SHADOW_REGISTRY_H

#include <cstdint>
#include <functional>
#include <map>
#include <memory>
#include <mutex>
#include <ostream>
#include <sstream>
#include <string>
#include <unordered_map>
#include <vector>

// Forward-declare DalvikValue to avoid header coupling.
namespace miniandroid { namespace dalvik { struct DalvikValue; }}

namespace miniandroid { namespace framework {

// ─────────────────────────────────────────────────────────────────────────
// ApiCallStatus — mirrors ApiCallTrace::Status in dalvik_engine.h.
// Duplicated here so the registry is dependency-free; the bridge maps
// between the two on return.
// ─────────────────────────────────────────────────────────────────────────
enum class ApiCallStatus {
    IMPLEMENTED,   // shadow provided a real return value
    STUBBED,       // shadow acknowledged the call but returned a default
    FALLBACK,      // no shadow handled this call; legacy chain ran
    UNHANDLED      // nobody handled this call; default null/void returned
};

// ─────────────────────────────────────────────────────────────────────────
// CallContext — arguments + environment passed to every shadow handler.
// ─────────────────────────────────────────────────────────────────────────
struct CallContext {
    std::string class_name;       // DEX descriptor, e.g. "Landroid/os/Looper;"
    std::string method;           // method name, e.g. "getMainLooper"
    std::string descriptor;       // DEX prototype, e.g. "()Landroid/os/Looper;"
    // CONT-38: the executing DEX caller (class.method pc=N) at the dispatch
    // site — paint-state forensics (which Compose site drives setColor).
    std::string caller;

    // Receiver (this) for instance methods. For static methods, receiver
    // is null. object_id is the heap-allocated object ID assigned by the
    // DalvikHeap; class_desc is the runtime-verified class.
    bool has_receiver = false;
    uint32_t receiver_id = 0;
    std::string receiver_class;

    // Argument list. Position 0 is the first parameter (after `this`).
    // The bridge converts each DalvikValue into one of these Arg slots.
    struct Arg {
        enum class Kind { INT, LONG, FLOAT, DOUBLE, BOOL, STRING, OBJECT, NULL_REF };
        Kind kind = Kind::NULL_REF;
        int32_t  int_val = 0;
        int64_t  long_val = 0;
        float    float_val = 0.0f;
        double   double_val = 0.0;
        bool     bool_val = false;
        std::string string_val;
        uint32_t object_id = 0;
        std::string object_class;
    };
    std::vector<Arg> args;

    // Helper: get the i-th argument as int (with default if missing/wrong type).
    int32_t arg_as_int(size_t i, int32_t default_val = 0) const;
    float  arg_as_float(size_t i, float default_val = 0.0f) const;
    bool   arg_as_bool(size_t i, bool default_val = false) const;
    std::string arg_as_string(size_t i, const std::string& default_val = "") const;
    uint32_t arg_as_object(size_t i, uint32_t default_val = 0) const;
};

// ─────────────────────────────────────────────────────────────────────────
// CallResult — what a shadow handler returns.
// ─────────────────────────────────────────────────────────────────────────
struct CallResult {
    bool handled = false;             // false = "I don't handle this; try next shadow"
    ApiCallStatus status = ApiCallStatus::UNHANDLED;

    // ── F-NEW-259g-a: SHADOW EXCEPTION CHANNEL (CONT-16) ────────────────
    // JDK/ART law: framework collection methods THROW on contract
    // violations (ArrayList.get out-of-range → IndexOutOfBoundsException).
    // The old channel had no exception kind — shadows answered silent
    // null/bool and the divergence propagated downstream (f259g probe row
    // K: a 4-iteration walk instead of the JDK IOOBE law). A shadow signals
    // a REAL exception here; the engine's conversion sites turn it into
    // the deferred-throw path — the SAME semantics as the engine-side
    // F-141/F-036 throw_deferred (NPE/NoSuchElementException) laws.
    bool is_exc = false;
    std::string exc_class;   // e.g. "Ljava/lang/IndexOutOfBoundsException;"
    std::string exc_msg;

    // Return value (only meaningful when handled == true and the called
    // method is non-void).
    enum class RetKind { VOID, INT, LONG, FLOAT, DOUBLE, BOOL, STRING, OBJECT, NULL_REF };
    RetKind ret_kind = RetKind::VOID;
    int32_t  int_val = 0;
    int64_t  long_val = 0;
    float    float_val = 0.0f;
    double   double_val = 0.0;
    bool     bool_val = false;
    std::string string_val;
    uint32_t object_id = 0;
    std::string object_class;

    // Convenience factories
    static CallResult handled_int(int32_t v);
    static CallResult handled_long(int64_t v);
    static CallResult handled_float(float v);
    static CallResult handled_double(double v);
    static CallResult handled_bool(bool v);
    static CallResult handled_string(const std::string& s, uint32_t ref_id = 0);
    static CallResult handled_object(uint32_t obj_id, const std::string& cls);
    static CallResult handled_null();
    static CallResult handled_void();
    static CallResult handled_exception(const std::string& cls,
                                        const std::string& msg);
    static CallResult not_handled();   // pass-through to next shadow
};

// ─────────────────────────────────────────────────────────────────────────
// HeapAllocator — abstract over DalvikHeap so shadows can allocate objects
// without depending on the engine header.
// ─────────────────────────────────────────────────────────────────────────
class HeapAllocator {
public:
    virtual ~HeapAllocator() = default;
    // Allocate a fresh heap object with the given class descriptor.
    // Returns the new object_id.
    virtual uint32_t allocate(const std::string& class_desc) = 0;
    // Look up an existing singleton by class descriptor. Returns 0 if
    // no such singleton exists yet.
    virtual uint32_t get_singleton(const std::string& class_desc) = 0;
    // Get-or-create: allocates if missing, returns existing otherwise.
    virtual uint32_t get_or_create(const std::string& class_desc) = 0;
    // Test whether an object exists in the heap.
    virtual bool has_object(uint32_t object_id) = 0;

    // [R-NEW-360 (S45)] Enumerate the FIELD NAMES stored on a heap object.
    // Shadows can then probe an unknown wrapper-collection's internals
    // (e.g. an R8-renamed Arrays$ArrayList whose single field references
    // the backing array) without name-based class special-casing.
    virtual std::vector<std::string> get_object_field_names(uint32_t object_id) {
        (void)object_id;
        return {};
    }

    // [R-NEW-360 (S45)] Read an OBJECT-REF-valued field of a heap object
    // (out = referenced object_id). False when the field is absent or not
    // an object reference.
    virtual bool get_object_ref_field(uint32_t object_id,
                                      const std::string& field_name,
                                      uint32_t& out) {
        (void)object_id; (void)field_name; (void)out;
        return false;
    }

    // ROOT-053: store a STRING-valued field on a heap object (shadows that
    // materialize framework DTOs — e.g. WebViewPackageInfo — must seed the
    // raw fields so iget-object readers and getter-shadows see the same
    // value). Default no-op: adapters that cannot write fields answer false.
    virtual bool set_string_field(uint32_t object_id, const std::string& field_name,
                                  const std::string& value) {
        (void)object_id; (void)field_name; (void)value;
        return false;
    }

    // ── A-R6 R30: GENERIC VALUE-FIELD R/W (the kotlin.Pair/Triple law) ──
    // Shadows that materialize value-carrying guest-world objects must
    // persist their constructor arguments into the SAME heap storage the
    // interpreter's iput/iget-object reads — no shadow-side parallel store
    // (the F-NEW-510 drift lesson). The Arg form carries the full kind
    // spectrum (string/object/int/long/bool/float/double/null); the adapter
    // converts to the heap's DalvikValue. Default no-op (adapters without
    // heap access answer false → the caller logs honestly).
    virtual bool set_value_field(uint32_t object_id, const std::string& field_name,
                                 const CallContext::Arg& value) {
        (void)object_id; (void)field_name; (void)value;
        return false;
    }
    virtual bool get_value_field(uint32_t object_id, const std::string& field_name,
                                 CallContext::Arg& out) {
        (void)object_id; (void)field_name; (void)out;
        return false;
    }

    // [R-NEW-360 (S45)] Read the i-th ELEMENT of an engine-modeled array
    // object ("array[i]" fields) as an OBJECT_REF (out = object_id).
    virtual bool get_object_array_ref_element(uint32_t array_id, size_t index,
                                              uint32_t& out) {
        (void)array_id; (void)index; (void)out;
        return false;
    }

    // [R342-COWSET] Runtime class of a heap object for shadow-returned
    // elements. next()/get() must return the element's REAL class so
    // invoke-interface/vtable dispatch finds the DEX implementation
    // (dooz23: the lifecycle observer yielded as Ljava/lang/Object; was
    // undispatchable → Hilt field injection never ran → lateinit ISE).
    virtual bool get_object_class(uint32_t object_id, std::string& out) {
        (void)object_id; (void)out;
        return false;
    }
    // CYCLE-E: generic object field reads for shadows (RectF geometry,
    // synthesized framework enum ordinals).
    virtual bool get_object_float_field([[maybe_unused]] uint32_t object_id,
                                        [[maybe_unused]] const std::string& field_name,
                                        [[maybe_unused]] float& out) {
        return false;  // default: adapters without field access
    }  // T9-M11: base no-op, structural params
    virtual bool get_object_int_field([[maybe_unused]] uint32_t object_id,
                                      [[maybe_unused]] const std::string& field_name,
                                      [[maybe_unused]] int32_t& out) {
        return false;
    }  // T9-M11: base no-op, params structural (subclass overrides use them)
    // M3 F-ROOM-CHAIN: String[] element access for shadows
    // (SQLiteDatabase.rawQueryWithFactory selectionArgs reads,
    //  Cursor.getColumnNames materialization).
    virtual bool get_object_array_length(uint32_t object_id, int32_t& out) {
        (void)object_id; (void)out; return false;
    }
    virtual bool get_object_array_string_element(uint32_t object_id, size_t index,
                                                 std::string& out) {
        (void)object_id; (void)index; (void)out; return false;
    }
    virtual bool set_object_string_field(uint32_t object_id,
                                         const std::string& field_name,
                                         const std::string& value) {
        (void)object_id; (void)field_name; (void)value; return false;
    }
    // M3 F-005 FIX-B: string field reads for shadows
    // (View.setForeground resolving the Drawable's resource path).
    virtual bool get_object_string_field(uint32_t object_id,
                                         const std::string& field_name,
                                         std::string& out) {
        (void)object_id; (void)field_name; (void)out; return false;
    }
    virtual bool set_object_int_field(uint32_t object_id,
                                      const std::string& field_name,
                                      int32_t value) {
        (void)object_id; (void)field_name; (void)value; return false;
    }
    // S83-GFX-BASE (§5 Contract C3): float array ELEMENT read. The engine's
    // register model stores floats as raw bit patterns (F-028 law — see
    // dalvik_raw_bits32 / ARITH float cases), so a float[] element may sit
    // in the heap either as a typed FLOAT32 (result of a float ALU op /
    // fill-array-data [F) or as INT32 raw bits (const + aput). Scalar
    // get_object_float_field converts INT32 by VALUE (the scalar-field
    // convention); array elements must reinterpret INT32 as float BITS.
    // F-MATRIX-LAW (S226): float array-element writes for shadows — the
    // android.opengl.Matrix family (frustumM/setLookAtM/multiplyMM…)
    // writes its results into the caller's float[] slots.
    virtual bool set_object_array_float_element(uint32_t array_id, size_t index,
                                                float value) {
        (void)array_id; (void)index; (void)value; return false;
    }
    virtual bool get_object_array_float_element(uint32_t array_id, size_t index,
                                                float& out) {
        (void)array_id; (void)index; (void)out; return false;
    }
    // S83-GFX-BASE: float field writes for shadows (android.graphics.Matrix
    // m0..m8).
    virtual bool set_object_float_field(uint32_t object_id,
                                        const std::string& field_name,
                                        float value) {
        (void)object_id; (void)field_name; (void)value; return false;
    }
    // F-LIST-FP (S226): double field writes for shadows — the Float/Double
    // box twins of set_object_float_field (the list element-fidelity law
    // mints Number boxes whose "value" is a real FLOAT64 slot).
    virtual bool set_object_double_field(uint32_t object_id,
                                         const std::string& field_name,
                                         double value) {
        (void)object_id; (void)field_name; (void)value; return false;
    }
    // M4 F-028d — ATOMIC FIELD UPDATER LAW: typed heap field access for
    // the java.util.concurrent.atomic.Atomic*FieldUpdater family. ART
    // field updaters read/write the TARGET object's field via Unsafe;
    // MiniAndroid's heap is name-keyed so the updater shadow goes straight
    // through. Reference fields carry (object_id, class_desc); a null
    // write passes value_oid=0 / value_is_string=false / empty strings.
    // STRING_REF-typed stored fields surface as out_is_string + payload
    // (updaters over string fields are rare but legal).
    virtual bool get_object_ref_field(uint32_t object_id,
                                      const std::string& field_name,
                                      uint32_t& out_oid,
                                      std::string& out_class,
                                      std::string& out_string,
                                      bool& out_is_string) {
        (void)object_id; (void)field_name; (void)out_oid; (void)out_class;
        (void)out_string; (void)out_is_string; return false;
    }
    virtual bool set_object_ref_field(uint32_t object_id,
                                      const std::string& field_name,
                                      uint32_t value_oid,
                                      const std::string& value_class,
                                      const std::string& value_string,
                                      bool value_is_string) {
        (void)object_id; (void)field_name; (void)value_oid; (void)value_class;
        (void)value_string; (void)value_is_string; return false;
    }
    virtual bool get_object_long_field(uint32_t object_id,
                                       const std::string& field_name,
                                       int64_t& out) {
        (void)object_id; (void)field_name; (void)out; return false;
    }
    virtual bool set_object_long_field(uint32_t object_id,
                                       const std::string& field_name,
                                       int64_t value) {
        (void)object_id; (void)field_name; (void)value; return false;
    }
};

// Forward-declare so Shadow can hold a back-pointer to the registry.
class ShadowRegistry;

// ─────────────────────────────────────────────────────────────────────────
// Shadow — base class for all Android framework shadows.
//
// A Shadow groups handlers for one or more related Android classes.
// Examples: ThreadShadow, LooperShadow, ActivityShadow, IntentShadow,
// ViewShadow, HandlerShadow.
//
// Subclasses override handles_class() to claim ownership of a class
// descriptor, and dispatch() to actually handle a method call.
// ─────────────────────────────────────────────────────────────────────────
class Shadow {
public:
    virtual ~Shadow() = default;

    // Name of this shadow (for diagnostics).
    virtual std::string name() const = 0;

    // Called once at startup with a HeapAllocator the shadow can use
    // to allocate persistent objects (singletons, queues, etc.).
    virtual void init(HeapAllocator* heap) { heap_ = heap; }

    // EXP-051: Called by the registry after registration so shadows
    // can do cross-shadow lookups (e.g. ActivityShadow.startActivity
    // needs to mark the IntentShadow's pending intent).
    void set_registry(ShadowRegistry* reg) { registry_ = reg; }

    // Does this shadow want to handle calls to the given class?
    // Default: false — the shadow must explicitly claim classes.
    virtual bool handles_class(const std::string& class_name) const = 0;

    // Dispatch a method call. Returns CallResult with handled=true if
    // the shadow consumed the call, or handled=false to fall through.
    virtual CallResult dispatch(const CallContext& ctx) = 0;

    // Diagnostics: list of method names this shadow actually implements
    // (returns real values for). Used for stub-debt measurement.
    virtual std::vector<std::string> implemented_methods() const { return {}; }
    // Methods this shadow acknowledges but only stubs (returns default).
    virtual std::vector<std::string> stubbed_methods() const { return {}; }

protected:
    HeapAllocator* heap_ = nullptr;
    ShadowRegistry* registry_ = nullptr;
};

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
