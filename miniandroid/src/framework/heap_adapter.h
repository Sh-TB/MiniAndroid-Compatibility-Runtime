// SPDX-License-Identifier: MIT
// MiniAndroid Compatibility Runtime
// EXP-051 — HeapAllocator adapter that bridges DalvikHeap → ShadowRegistry
//
// DalvikHeap::allocate() takes (class_desc, pc, frame_id). The shadow
// registry doesn't know about pc or frame_id — it just wants a heap
// object_id. This adapter wraps DalvikHeap so shadows can call
// allocate("Lfoo/Bar;") and get back an id.

#ifndef MINIANDROID_FRAMEWORK_HEAP_ADAPTER_H
#define MINIANDROID_FRAMEWORK_HEAP_ADAPTER_H

#include "shadow_types.h"   // S13 split: CallContext/CallResult/Shadow
#include "shadow_allocator.h"  // S13 split: this file implements the HeapAllocator contract
#include "../dex/dalvik_engine_impl.h"

namespace miniandroid { namespace framework {

class DalvikHeapAdapter : public HeapAllocator {
public:
    explicit DalvikHeapAdapter(dalvik::DalvikHeap* heap,
                              dalvik::DalvikExecutionEngine* engine = nullptr)
        : heap_(heap), engine_(engine) {}

    uint32_t allocate(const std::string& class_desc) override {
        if (!heap_) return 0;
        // Allocate with pc=0 and frame_id=0 — the allocation log entry
        // will indicate this came from the shadow registry (not from a
        // specific bytecode location).
        return heap_->allocate(class_desc, /*pc=*/0, /*frame_id=*/0);
    }

    uint32_t get_singleton(const std::string& class_desc) override {
        if (!engine_) return 0;
        // Use the engine's singleton cache. We go through the engine's
        // public get_or_create_singleton_public() method so the cache
        // stays consistent across both legacy bridge and shadow dispatch.
        auto v = engine_->get_or_create_singleton_public(class_desc);
        return v.object_id;
    }

    uint32_t get_or_create(const std::string& class_desc) override {
        if (engine_) {
            auto v = engine_->get_or_create_singleton_public(class_desc);
            return v.object_id;
        }
        // Fall back to a plain allocate if no engine is set.
        return allocate(class_desc);
    }

    bool has_object(uint32_t object_id) override {
        if (!heap_) return false;
        return heap_->has_object(object_id);
    }

    // [R342-COWSET] expose the runtime class of heap objects to shadows.
    bool get_object_class(uint32_t object_id, std::string& out) override {
        if (!heap_) return false;
        auto* o = heap_->get(object_id);
        if (!o) return false;
        out = o->class_descriptor;
        return !out.empty();
    }

    // [R-NEW-360 (S45)] field-name enumeration for wrapper-collection
    // probing (see CollectionShadow copy-ctor array-backed source law).
    std::vector<std::string> get_object_field_names(uint32_t object_id) override {
        std::vector<std::string> out;
        if (!heap_) return out;
        auto* o = heap_->get(object_id);
        if (!o) return out;
        for (const auto& kv : o->fields) out.push_back(kv.first);
        return out;
    }

    // [R-NEW-360 (S45)] OBJECT-REF field read for shadows.
    bool get_object_ref_field(uint32_t object_id,
                              const std::string& field_name,
                              uint32_t& out) override {
        if (!heap_) return false;
        auto v = heap_->get_object_field(object_id, field_name);
        if (!v) return false;
        if (v->type == dalvik::DalvikType::OBJECT_REF && v->object_id != 0) {
            out = v->object_id;
            return true;
        }
        return false;
    }

    // [R-NEW-360 (S45)] OBJECT-REF array-element read for shadows.
    bool get_object_array_ref_element(uint32_t array_id, size_t index,
                                      uint32_t& out) override {
        if (!heap_) return false;
        auto v = heap_->get_object_field(
            array_id, "array[" + std::to_string(index) + "]");
        if (!v) return false;
        if (v->type == dalvik::DalvikType::OBJECT_REF && v->object_id != 0) {
            out = v->object_id;
            return true;
        }
        return false;
    }

    // ROOT-053: STRING field write for shadows (WebViewPackageInfo seeds).
    bool set_string_field(uint32_t object_id, const std::string& field_name,
                          const std::string& value) override {
        if (!heap_) return false;
        return heap_->set_object_field(
            object_id, field_name, dalvik::DalvikValue::make_string(value, 0));
    }

    // ── A-R6 R30: GENERIC VALUE-FIELD R/W (the kotlin.Pair/Triple law) ──
    // Full-kind field write/read through the SAME heap storage the
    // interpreter's iput/iget-object uses (the set_object_field path
    // applies the shared field-key resolver, so the storage lands in the
    // one canonical slot). Arg ↔ DalvikValue conversion here, once.
    bool set_value_field(uint32_t object_id, const std::string& field_name,
                         const CallContext::Arg& value) override {
        if (!heap_) return false;
        dalvik::DalvikValue v;
        switch (value.kind) {
            case CallContext::Arg::Kind::STRING:
                v = dalvik::DalvikValue::make_string(value.string_val, 0);
                break;
            case CallContext::Arg::Kind::OBJECT:
                v = dalvik::DalvikValue::make_object(value.object_id,
                                                     value.object_class);
                break;
            case CallContext::Arg::Kind::INT:
                v = dalvik::DalvikValue::make_int(value.int_val);
                break;
            case CallContext::Arg::Kind::LONG:
                v = dalvik::DalvikValue::make_long(value.long_val);
                break;
            case CallContext::Arg::Kind::BOOL:
                v = dalvik::DalvikValue::make_bool(value.bool_val);
                break;
            case CallContext::Arg::Kind::FLOAT:
                v = dalvik::DalvikValue::make_float(value.float_val);
                break;
            case CallContext::Arg::Kind::DOUBLE:
                v = dalvik::DalvikValue::make_double(value.double_val);
                break;
            case CallContext::Arg::Kind::NULL_REF:
            default:
                v = dalvik::DalvikValue::make_null();
                break;
        }
        return heap_->set_object_field(object_id, field_name, v);
    }

    bool get_value_field(uint32_t object_id, const std::string& field_name,
                         CallContext::Arg& out) override {
        if (!heap_) return false;
        auto v = heap_->get_object_field(object_id, field_name);
        if (!v) return false;
        out = CallContext::Arg{};
        switch (v->type) {
            case dalvik::DalvikType::STRING_REF:
                out.kind = CallContext::Arg::Kind::STRING;
                out.string_val = v->string_val;
                return true;
            case dalvik::DalvikType::OBJECT_REF:
                if (v->object_id == 0) {
                    out.kind = CallContext::Arg::Kind::NULL_REF;
                    return true;
                }
                out.kind = CallContext::Arg::Kind::OBJECT;
                out.object_id = v->object_id;
                out.object_class = v->class_desc;
                return true;
            case dalvik::DalvikType::INT32:
                out.kind = CallContext::Arg::Kind::INT;
                out.int_val = v->int_val;
                return true;
            case dalvik::DalvikType::INT64:
                out.kind = CallContext::Arg::Kind::LONG;
                out.long_val = v->long_val;
                return true;
            case dalvik::DalvikType::BOOLEAN:
                out.kind = CallContext::Arg::Kind::BOOL;
                out.bool_val = v->bool_val;
                return true;
            case dalvik::DalvikType::FLOAT32:
                out.kind = CallContext::Arg::Kind::FLOAT;
                out.float_val = v->float_val;
                return true;
            case dalvik::DalvikType::FLOAT64:
                out.kind = CallContext::Arg::Kind::DOUBLE;
                out.double_val = v->double_val;
                return true;
            case dalvik::DalvikType::NULL_REF:
            default:
                out.kind = CallContext::Arg::Kind::NULL_REF;
                return true;
        }
    }

    // CYCLE-E: expose heap float fields to shadows (RectF geometry reads).
    bool get_object_float_field(uint32_t object_id,
                                const std::string& field_name,
                                float& out) override {
        if (!heap_) return false;
        auto v = heap_->get_object_field(object_id, field_name);
        if (!v) return false;
        if (v->type == dalvik::DalvikType::FLOAT32) { out = v->float_val; return true; }
        if (v->type == dalvik::DalvikType::INT32)   { out = (float)v->int_val; return true; }
        return false;
    }

    // CYCLE-E: expose heap int fields to shadows (Enum.ordinal reads).
    bool get_object_int_field(uint32_t object_id,
                              const std::string& field_name,
                              int32_t& out) override {
        if (!heap_) return false;
        auto v = heap_->get_object_field(object_id, field_name);
        if (!v) return false;
        if (v->type == dalvik::DalvikType::INT32 ||
            v->type == dalvik::DalvikType::BOOLEAN ||
            v->type == dalvik::DalvikType::BYTE ||
            v->type == dalvik::DalvikType::SHORT ||
            v->type == dalvik::DalvikType::CHAR) {
            out = v->int_val;
            return true;
        }
        return false;
    }

    // M3 F-ROOM-CHAIN: String[] element reads for shadows
    // (SQLiteDatabase.rawQueryWithFactory selectionArgs).
    bool get_object_array_length(uint32_t object_id, int32_t& out) override {
        return get_object_int_field(object_id, "__array_length__", out);
    }
    bool get_object_array_string_element(uint32_t object_id, size_t index,
                                         std::string& out) override {
        if (!heap_) return false;
        auto v = heap_->get_object_field(
            object_id, "array[" + std::to_string(index) + "]");
        if (!v) return false;
        if (v->type == dalvik::DalvikType::STRING_REF) { out = v->string_val; return true; }
        return false;
    }
    // M3 F-ROOM-CHAIN: string field writes for shadows
    // (Cursor.getColumnNames String[] materialization).
    bool set_object_string_field(uint32_t object_id, const std::string& field_name,
                                 const std::string& value) override {
        if (!heap_) return false;
        dalvik::DalvikValue v;
        v.type = dalvik::DalvikType::STRING_REF;
        v.string_val = value;
        v.ref_id = 0;
        heap_->set_object_field(object_id, field_name, v);
        return true;
    }

    // M3 F-005 FIX-B: string field reads for shadows
    // (View.setForeground resolving the Drawable's resource path).
    bool get_object_string_field(uint32_t object_id,
                                 const std::string& field_name,
                                 std::string& out) override {
        if (!heap_) return false;
        auto v = heap_->get_object_field(object_id, field_name);
        if (!v) return false;
        if (v->type == dalvik::DalvikType::STRING_REF) { out = v->string_val; return true; }
        return false;
    }
    bool set_object_int_field(uint32_t object_id, const std::string& field_name,
                              int32_t value) override {
        if (!heap_) return false;
        dalvik::DalvikValue v;
        v.type = dalvik::DalvikType::INT32;
        v.int_val = value;
        heap_->set_object_field(object_id, field_name, v);
        return true;
    }

    // S83-GFX-BASE: float field writes (android.graphics.Matrix m0..m8).
    bool set_object_float_field(uint32_t object_id, const std::string& field_name,
                                float value) override {
        if (!heap_) return false;
        dalvik::DalvikValue v;
        v.type = dalvik::DalvikType::FLOAT32;
        v.float_val = value;
        heap_->set_object_field(object_id, field_name, v);
        return true;
    }

    // F-LIST-FP (S226): double field writes — the Number-box twin.
    bool set_object_double_field(uint32_t object_id, const std::string& field_name,
                                 double value) override {
        if (!heap_) return false;
        dalvik::DalvikValue v;
        v.type = dalvik::DalvikType::FLOAT64;
        v.double_val = value;
        heap_->set_object_field(object_id, field_name, v);
        return true;
    }

    // S83-GFX-BASE (Contract C3): float array ELEMENT read — see base-class
    // note. FLOAT32 → float_val; INT32 → raw-bits reinterpret (F-028 law).
    bool set_object_array_float_element(uint32_t array_id, size_t index,
                                        float value) override {
        if (!heap_) return false;
        dalvik::DalvikValue v;
        v.type = dalvik::DalvikType::FLOAT32;
        v.float_val = value;
        heap_->set_object_field(
            array_id, "array[" + std::to_string(index) + "]", v);
        return true;
    }

    bool get_object_array_float_element(uint32_t array_id, size_t index,
                                        float& out) override {
        if (!heap_) return false;
        auto v = heap_->get_object_field(
            array_id, "array[" + std::to_string(index) + "]");
        if (!v) return false;
        if (v->type == dalvik::DalvikType::FLOAT32) {
            out = v->float_val;
            return true;
        }
        if (v->type == dalvik::DalvikType::INT32) {
            const uint32_t bits = static_cast<uint32_t>(v->int_val);
            std::memcpy(&out, &bits, sizeof(out));
            return true;
        }
        return false;
    }

    // M4 F-028d — Atomic*FieldUpdater heap field access.
    bool get_object_ref_field(uint32_t object_id,
                              const std::string& field_name,
                              uint32_t& out_oid,
                              std::string& out_class,
                              std::string& out_string,
                              bool& out_is_string) override {
        if (!heap_) return false;
        auto v = heap_->get_object_field(object_id, field_name);
        if (!v) return false;   // field never written → caller decides default
        if (v->type == dalvik::DalvikType::OBJECT_REF ||
            v->type == dalvik::DalvikType::CLASS_REF) {
            out_oid = v->object_id;
            out_class = v->class_desc;
            out_is_string = false;
            return true;
        }
        if (v->type == dalvik::DalvikType::STRING_REF) {
            out_oid = 0;
            out_class.clear();
            out_string = v->string_val;
            out_is_string = true;
            return true;
        }
        if (v->type == dalvik::DalvikType::NULL_REF) {
            out_oid = 0;
            out_class.clear();
            out_is_string = false;
            return true;
        }
        return false;
    }
    bool set_object_ref_field(uint32_t object_id,
                              const std::string& field_name,
                              uint32_t value_oid,
                              const std::string& value_class,
                              const std::string& value_string,
                              bool value_is_string) override {
        if (!heap_) return false;
        dalvik::DalvikValue v;
        if (value_is_string) {
            v.type = dalvik::DalvikType::STRING_REF;
            v.string_val = value_string;
        } else if (value_oid == 0) {
            v.type = dalvik::DalvikType::NULL_REF;
        } else {
            v.type = dalvik::DalvikType::OBJECT_REF;
            v.object_id = value_oid;
            v.class_desc = value_class;
        }
        heap_->set_object_field(object_id, field_name, v);
        return true;
    }
    bool get_object_long_field(uint32_t object_id,
                               const std::string& field_name,
                               int64_t& out) override {
        if (!heap_) return false;
        auto v = heap_->get_object_field(object_id, field_name);
        if (!v) return false;
        if (v->type == dalvik::DalvikType::INT64) { out = v->long_val; return true; }
        if (v->type == dalvik::DalvikType::INT32) { out = v->int_val; return true; }
        return false;
    }
    bool set_object_long_field(uint32_t object_id,
                               const std::string& field_name,
                               int64_t value) override {
        if (!heap_) return false;
        dalvik::DalvikValue v;
        v.type = dalvik::DalvikType::INT64;
        v.long_val = value;
        heap_->set_object_field(object_id, field_name, v);
        return true;
    }

private:
    dalvik::DalvikHeap* heap_;
    dalvik::DalvikExecutionEngine* engine_;
};

}} // namespace miniandroid::framework

#endif // MINIANDROID_FRAMEWORK_HEAP_ADAPTER_H
