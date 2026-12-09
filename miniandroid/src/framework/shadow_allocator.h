// SPDX-License-Identifier: MIT
// MiniAndroid Compatibility Runtime
// S13 header split (Issue #612) — the HeapAllocator CONTRACT, extracted
// byte-verbatim from shadow_registry.h. Consumers that call heap_->
// field/element access include this header directly; everyone else sees
// only a forward declaration via shadow_types.h.

#ifndef MINIANDROID_FRAMEWORK_SHADOW_ALLOCATOR_H
#define MINIANDROID_FRAMEWORK_SHADOW_ALLOCATOR_H

#include "shadow_types.h"   // S13 split: CallContext::Arg (value-field R/W)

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

namespace miniandroid { namespace framework {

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
}} // namespace miniandroid::framework

#endif // MINIANDROID_FRAMEWORK_SHADOW_ALLOCATOR_H
