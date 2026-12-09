// SPDX-License-Identifier: MIT
// MiniAndroid Compatibility Runtime
// S13 header split (Issue #612) — the NARROW STABLE DISPATCH CONTRACT,
// extracted byte-verbatim from shadow_registry.h so the 31 narrow
// consumers (dex engine TUs + framework shadow TUs) stop rebuilding on
// registry-surface edits. This header owns: ApiCallStatus, CallContext,
// CallResult, and the Shadow base class. HeapAllocator lives in
// shadow_allocator.h; the registry surface stays in shadow_registry.h.

#ifndef MINIANDROID_FRAMEWORK_SHADOW_TYPES_H
#define MINIANDROID_FRAMEWORK_SHADOW_TYPES_H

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
// Forward-declare the heap contract: the Shadow base holds it by pointer
// only (the full contract lives in shadow_allocator.h).
namespace miniandroid { namespace framework { class HeapAllocator; }}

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
}} // namespace miniandroid::framework

#endif // MINIANDROID_FRAMEWORK_SHADOW_TYPES_H
