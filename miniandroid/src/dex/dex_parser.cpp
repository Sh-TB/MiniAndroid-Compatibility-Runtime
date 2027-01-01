/*
 * MiniAndroid Runtime v0.1 - DEX Parser Implementation
 * EXP-001: HelloWorld Loader
 */

#include "dex_parser.h"
#include "encoded_value.h"  // FIND-REUSE-DEX: AOSP encoded-value law walker
#include "mutf8.h"

#include <fstream>
#include <iostream>
#include <sstream>
#include <cstring>
#include <algorithm>

// For Adler32 checksum
#include <zlib.h>

namespace miniandroid {
namespace dex {

DexParser::DexParser() : verbose_(false), current_data_(nullptr), current_size_(0) {
}

DexParser::~DexParser() {
}

DexReport DexParser::parse(const std::string& path) {
    // Read file
    std::ifstream file(path, std::ios::binary | std::ios::ate);
    if (!file.is_open()) {
        DexReport report;
        report.is_valid = false;
        report.validation_error = "Cannot open DEX file: " + path;
        return report;
    }
    
    auto size = file.tellg();
    file.seekg(0, std::ios::beg);
    // AUDIT-L4 (2026-11-23): a failed tellg() answers -1; the size_t cast
    // made the resize ask for ~2^64 bytes (bad_alloc/length_error, uncaught
    // in this path). Same fence as the other file loads in the tree.
    if (size < 0 || size > (std::streampos)(512u << 20)) {  // 512 MiB cap
        DexReport report;
        report.is_valid = false;
        report.validation_error = "DEX size unreadable or oversized";
        return report;
    }

    std::vector<uint8_t> data(static_cast<size_t>(size));
    if (!file.read(reinterpret_cast<char*>(data.data()), size)) {
        DexReport report;
        report.is_valid = false;
        report.validation_error = "Failed to read DEX file";
        return report;
    }
    
    DexReport report = parse_data(data, path);
    report.dex_path = path;
    
    return report;
}

DexReport DexParser::parse_data(const std::vector<uint8_t>& data, const std::string& source) {
    if (data.empty()) {
        DexReport report;
        report.is_valid = false;
        report.validation_error = "Empty DEX data";
        return report;
    }
    
    return parse_raw(data.data(), data.size(), source);
}

DexReport DexParser::parse_raw(const uint8_t* data, size_t size, const std::string& source) {
    DexReport report;
    report.dex_path = source;
    
    // Reset state
    strings_.clear();
    types_.clear();
    protos_.clear();
    methods_.clear();
    fields_.clear();
    current_data_ = data;
    current_size_ = size;
    
    // Minimum check
    if (size < sizeof(DexHeader)) {
        report.is_valid = false;
        report.validation_error = "Data too small for DEX header";
        return report;
    }
    
    // Parse header
    std::memcpy(&report.header, data, sizeof(DexHeader));
    
    // Validate header
    auto validation_error = validate_header(report.header);
    if (validation_error != DexError::NONE) {
        report.is_valid = false;
        report.validation_error = last_error_;
        return report;
    }
    
    // Extract version
    report.dex_version = std::string(reinterpret_cast<const char*>(report.header.magic + 4), 3);
    log("DEX version: " + report.dex_version);
    
    // Verify checksum (warning only)
    if (!verify_checksum(data, size, report.header)) {
        log("Warning: Checksum mismatch (file may be modified)");
    }
    
    // Verify signature (warning only)
    if (!verify_signature(data, size, report.header)) {
        log("Warning: Signature mismatch");
    }
    
    // Parse all sections
    bool success = true;
    
    success &= parse_string_pool(data, report);
    success &= parse_types(data, report);
    success &= parse_prototypes(data, report);
    success &= parse_fields(data, report);
    success &= parse_methods(data, report);
    success &= parse_class_defs(data, report);
    
    report.is_valid = success;
    
    if (success) {
        log("DEX parsing complete: " + std::to_string(report.classes_count) + " classes, " +
            std::to_string(report.methods_count) + " methods");
    } else {
        report.validation_error = "Error during DEX parsing";
    }
    
    return report;
}

DexError DexParser::validate_header(const DexHeader& header) {
    // Check magic
    if (std::memcmp(header.magic, DEX_MAGIC_035, 8) != 0 &&
        std::memcmp(header.magic, DEX_MAGIC_036, 8) != 0 &&
        std::memcmp(header.magic, DEX_MAGIC_037, 8) != 0 &&
        std::memcmp(header.magic, DEX_MAGIC_038, 8) != 0 &&
        std::memcmp(header.magic, DEX_MAGIC_039, 8) != 0) {
        
        char magic_hex[17];
        for (int i = 0; i < 8; i++) {
            snprintf(magic_hex + i*2, 3, "%02x", header.magic[i]);
        }
        magic_hex[16] = '\0';
        
        last_error_ = "Invalid DEX magic: " + std::string(magic_hex);
        return DexError::INVALID_MAGIC;
    }
    
    // Check header size
    if (header.header_size != 0x70) {
        last_error_ = "Invalid header size: " + std::to_string(header.header_size);
        return DexError::PARSE_ERROR;
    }
    
    // Check endian tag
    if (header.endian_tag != 0x12345678) {
        last_error_ = "Invalid endian tag (wrong endianness?)";
        return DexError::ENDIAN_TAG_INVALID;
    }
    
    // Check file size consistency
    if (header.file_size > current_size_) {
        last_error_ = "File size in header exceeds actual data";
        return DexError::FILE_TOO_SMALL;
    }

    // Structural law (FIND-REUSE-005, adapted from WineDroid dex.rs):
    // a DEX cannot declare a file_size smaller than its own header.
    if (header.file_size < header.header_size) {
        last_error_ = "file_size smaller than header_size";
        return DexError::FILE_TOO_SMALL;
    }
    
    return DexError::NONE;
}

// Section-table structural law (FIND-REUSE-005, adapted from WineDroid
// dex.rs validate_table, Apache-2.0): a non-empty section table needs a
// non-zero, 4-byte-aligned offset, and count*item_size must fit inside
// the DEX. Enforced BEFORE any allocation so a hostile header cannot
// trigger an unbounded vector allocation (OOM guard) or a silent misparse.
bool DexParser::validate_section_table(const char* name, uint32_t count,
                                       uint32_t offset, size_t item_size) {
    if (count == 0) return true;

    if (offset == 0) {
        last_error_ = std::string(name) + " table has items but offset is zero";
        return false;
    }

    if (offset % 4 != 0) {
        last_error_ = std::string(name) + " table is not 4-byte aligned";
        return false;
    }

    uint64_t byte_size = static_cast<uint64_t>(count) * static_cast<uint64_t>(item_size);
    if (offset > current_size_ || byte_size > current_size_ ||
        offset + byte_size > current_size_) {
        last_error_ = std::string(name) + " table extends beyond file";
        return false;
    }

    return true;
}

bool DexParser::verify_checksum(const uint8_t* data, size_t size, const DexHeader& header) {
    // Checksum covers everything except the checksum field itself
    // and is stored at offset 8, covering bytes 12 to end
    
    if (size < 12) return false;
    
    uLong adler = adler32(0L, Z_NULL, 0);
    adler = adler32(adler, data + 12, static_cast<uInt>(size - 12));
    
    return (static_cast<uint32_t>(adler) == header.checksum);
}

bool DexParser::verify_signature(const uint8_t* data, size_t size, const DexHeader& header) {
    // SHA-1 hash covers everything except signature field
    // Signature is at offset 32, 20 bytes long
    
    if (size < 52) return false;
    
    // Note: Full SHA-1 implementation would go here
    // For now, we just verify the field exists
    return true;  // Skip full verification for v0.1
}

bool DexParser::parse_string_pool(const uint8_t* data, DexReport& report) {
    if (report.header.string_ids_size == 0) {
        log("No strings in DEX");
        return true;
    }
    
    if (!validate_section_table("string_ids", report.header.string_ids_size,
                                report.header.string_ids_off, sizeof(DexStringId))) {
        return false;
    }

    // Read string IDs (array of offsets)
    std::vector<DexStringId> string_ids(report.header.string_ids_size);
    size_t ids_offset = report.header.string_ids_off;
    
    std::memcpy(string_ids.data(), data + ids_offset, 
                string_ids.size() * sizeof(DexStringId));
    
    // Read each string
    strings_.reserve(string_ids.size());
    
    for (const auto& str_id : string_ids) {
        if (str_id.string_data_off >= current_size_) {
            strings_.push_back("<invalid offset>");
            continue;
        }
        
        std::string str = read_dex_string(data, str_id.string_data_off);
        strings_.push_back(str);
    }
    
    report.strings_count = static_cast<uint32_t>(strings_.size());
    report.strings = strings_;
    
    log("Parsed " + std::to_string(strings_.size()) + " strings");
    return true;
}

bool DexParser::parse_types(const uint8_t* data, DexReport& report) {
    if (report.header.type_ids_size == 0) {
        log("No types in DEX");
        return true;
    }
    
    if (!validate_section_table("type_ids", report.header.type_ids_size,
                                report.header.type_ids_off, sizeof(DexTypeId))) {
        return false;
    }

    // Read type IDs (array of string indices)
    std::vector<DexTypeId> type_ids(report.header.type_ids_size);
    size_t ids_offset = report.header.type_ids_off;
    
    std::memcpy(type_ids.data(), data + ids_offset,
                type_ids.size() * sizeof(DexTypeId));
    
    // Convert to type descriptors
    types_.reserve(type_ids.size());
    
    for (const auto& type_id : type_ids) {
        std::string type = get_string(type_id.descriptor_idx);
        types_.push_back(type);
    }
    
    report.types_count = static_cast<uint32_t>(types_.size());
    report.types = types_;  // Copy types to report for interpreter use
    
    log("Parsed " + std::to_string(types_.size()) + " types");
    return true;
}

bool DexParser::parse_prototypes(const uint8_t* data, DexReport& report) {
    if (report.header.proto_ids_size == 0) {
        return true;
    }
    
    if (!validate_section_table("proto_ids", report.header.proto_ids_size,
                                report.header.proto_ids_off, sizeof(DexProtoId))) {
        return false;
    }

    std::vector<DexProtoId> proto_ids(report.header.proto_ids_size);
    size_t protos_offset = report.header.proto_ids_off;
    
    std::memcpy(proto_ids.data(), data + protos_offset,
                proto_ids.size() * sizeof(DexProtoId));
    
    protos_ = proto_ids;
    report.prototypes_count = static_cast<uint32_t>(proto_ids.size());
    
    log("Parsed " + std::to_string(proto_ids.size()) + " prototypes");
    return true;
}

bool DexParser::parse_fields(const uint8_t* data, DexReport& report) {
    if (report.header.field_ids_size == 0) {
        return true;
    }
    
    if (!validate_section_table("field_ids", report.header.field_ids_size,
                                report.header.field_ids_off, sizeof(DexFieldId))) {
        return false;
    }

    std::vector<DexFieldId> field_ids(report.header.field_ids_size);
    size_t fields_offset = report.header.field_ids_off;
    
    std::memcpy(field_ids.data(), data + fields_offset,
                field_ids.size() * sizeof(DexFieldId));
    
    fields_ = field_ids;
    report.fields_count = static_cast<uint32_t>(field_ids.size());
    // EXP-037 Phase B (BLOCKER-003): expose field_ids on DexReport so
    // iget/iput/sget/sput handlers can resolve field_idx → field name.
    report.field_ids = field_ids;

    log("Parsed " + std::to_string(field_ids.size()) + " fields");
    return true;
}

bool DexParser::parse_methods(const uint8_t* data, DexReport& report) {
    if (report.header.method_ids_size == 0) {
        return true;
    }
    
    if (!validate_section_table("method_ids", report.header.method_ids_size,
                                report.header.method_ids_off, sizeof(DexMethodId))) {
        return false;
    }

    std::vector<DexMethodId> method_ids(report.header.method_ids_size);
    size_t methods_offset = report.header.method_ids_off;
    
    std::memcpy(method_ids.data(), data + methods_offset,
                method_ids.size() * sizeof(DexMethodId));
    
    methods_ = method_ids;
    report.methods_count = static_cast<uint32_t>(method_ids.size());
    // EXP-037 Phase B (BLOCKER-002): expose method_ids on DexReport so
    // invoke-virtual/super/direct/static/interface handlers can resolve
    // method_idx → method name + declaring class.
    report.method_ids = method_ids;

    log("Parsed " + std::to_string(method_ids.size()) + " method IDs");
    return true;
}

bool DexParser::parse_class_defs(const uint8_t* data, DexReport& report) {
    if (report.header.class_defs_size == 0) {
        log("No class definitions in DEX");
        return true;
    }
    
    if (!validate_section_table("class_defs", report.header.class_defs_size,
                                report.header.class_defs_off, sizeof(DexClassDef))) {
        log("ERROR: " + last_error_);
        return false;
    }

    std::vector<DexClassDef> class_defs(report.header.class_defs_size);
    size_t defs_offset = report.header.class_defs_off;
    
    // ====================================================================
    // EXP-031.6 DEBUG: Trace class_def parsing
    // ====================================================================
    log("=== EXP-031.6 CLASS_DEF PARSING ===");
    log("class_defs_size: " + std::to_string(report.header.class_defs_size));
    log("class_defs_off: 0x" + std::to_string(defs_offset));
    log("file_size: 0x" + std::to_string(current_size_));
    
    if (defs_offset + class_defs.size() * sizeof(DexClassDef) > current_size_) {
        last_error_ = "Class definitions extend beyond file";
        log("ERROR: Class defs extend beyond file!");
        return false;
    }
    
    log("Reading " + std::to_string(class_defs.size()) + " class_defs (" + 
        std::to_string(sizeof(DexClassDef)) + " bytes each)...");
    
    std::memcpy(class_defs.data(), data + defs_offset,
                class_defs.size() * sizeof(DexClassDef));
    
    // Parse each class
    report.classes.reserve(class_defs.size());
    
    for (size_t i = 0; i < class_defs.size(); i++) {
        const auto& class_def = class_defs[i];
        ClassInfo info;
        
        // ====================================================================
        // EXP-031.6 DEBUG: Log raw class_def fields
        // ====================================================================
        log("CLASS_DEF[" + std::to_string(i) + "] @ offset 0x" + 
            std::to_string(defs_offset + i * sizeof(DexClassDef)) + ":");
        log("  class_idx: " + std::to_string(class_def.class_idx) + 
            " (max valid: " + std::to_string(report.header.type_ids_size) + ")");
        log("  access_flags: 0x" + std::to_string(class_def.access_flags));
        log("  superclass_idx: " + std::to_string(class_def.superclass_idx));
        log("  class_data_off: 0x" + std::to_string(class_def.class_data_off));
        
        // Get class name from type index
        info.name = get_type(class_def.class_idx);
        log("  → Resolved name: [" + info.name + "]");
        
        // Get superclass name
        if (class_def.superclass_idx != 0xFFFFFFFF) {
            info.superclass_name = get_type(class_def.superclass_idx);
        }
        
        // Source file
        if (class_def.source_file_idx != 0xFFFFFFFF) {
            info.source_file = get_string(class_def.source_file_idx);
        }
        
        info.access_flags = class_def.access_flags;
        
        // ====================================================================
        // F-023 (DEX DEFAULT-INTERFACE-METHOD DISPATCH LAW): parse the
        // implements-set. class_def.interfaces_off points at a type_list:
        //   type_list { u4 size; type_item[size] { u2 type_idx } }
        // The engine's invoke-interface resolver needs this set to find
        // DEFAULT interface methods (methods with code ON an interface).
        // Real-world impact: androidx.compose.runtime.MonotonicFrameClock
        // provides `getKey()` as a default method on the interface while
        // its implementors (R8-merged) do not redeclare it — without this
        // set, CoroutineContext assembly in every Compose app NPEs.
        // ====================================================================
        // GP-DEX-012 (issue #582): all class_def sub-offset checks widened
        // to 64-bit — `uint32_offset + 4` wrapped before the comparison
        // (interfaces_off = 0xFFFFFFFC passed the guard and memcpy read
        // ~4 GiB past the buffer; ASan SEGV reproduced pre-fix).
        if (class_def.interfaces_off != 0 &&
            (uint64_t)class_def.interfaces_off + 4 <= current_size_) {
            uint32_t if_size = 0;
            std::memcpy(&if_size, data + class_def.interfaces_off, sizeof(if_size));
            if (if_size > 0 && if_size < 0x10000u &&
                (uint64_t)class_def.interfaces_off + 4 + (uint64_t)if_size * 2 <= current_size_) {
                for (uint32_t k = 0; k < if_size; ++k) {
                    uint16_t type_idx = 0;
                    std::memcpy(&type_idx,
                                data + class_def.interfaces_off + 4 + (size_t)k * 2,
                                sizeof(type_idx));
                    if (type_idx < report.header.type_ids_size) {
                        info.interfaces.push_back(get_type(type_idx));
                    }
                }
            }
        }
        
        // ====================================================================
        // F-087 (R-NEW-313): RUNTIME class-annotation parsing.
        // annotations_directory_item { u4 class_annotations_off;
        //                              u4 fields_size; u4 annotated_method_size;
        //                              u4 annotated_params_size; ... }
        // annotation_set_item { u4 size; u4 offsets[size] } → annotation_item
        // annotation_item { u1 visibility; encoded_annotation }
        // encoded_annotation { uleb type_idx; uleb size;
        //                      { uleb name_idx; encoded_value }[size] }
        // Only visibility=1 (RUNTIME) is kept: Class.getAnnotation law.
        // Element decode subset: STRING 0x17, INT 0x04, BOOLEAN 0x1f, CHAR
        // 0x03, BYTE 0x00, SHORT 0x02, LONG 0x06, FLOAT 0x10, DOUBLE 0x11,
        // TYPE 0x18 (→ descriptor); everything else (arrays, nested
        // annotations, enums, fields, methods) is skipped for that element.
        // ====================================================================
        // F-NEW-191: deferred {method_idx → annotation} joins collected by
        // the method-annotation walk below, applied after parse_class_data.
        std::vector<std::pair<uint32_t,
                              std::pair<std::string,
                                        std::vector<std::pair<std::string,
                                                              std::string>>>>>
            pending_method_anns;
        if (class_def.annotations_off != 0 &&
            (uint64_t)class_def.annotations_off + 4 <= current_size_) {
            uint32_t class_ann_off = 0;
            std::memcpy(&class_ann_off, data + class_def.annotations_off,
                        sizeof(class_ann_off));
            if (class_ann_off != 0 &&
                (uint64_t)class_ann_off + 4 <= current_size_) {
                uint32_t ann_set_size = 0;
                std::memcpy(&ann_set_size, data + class_ann_off,
                            sizeof(ann_set_size));
                // Security law (§N): bound every read against the file end
                // before any pointer arithmetic.
                if (ann_set_size > 0 && ann_set_size < 0x1000u &&
                    (uint64_t)class_ann_off + 4 + (uint64_t)ann_set_size * 4 <=
                        current_size_) {
                    for (uint32_t k = 0; k < ann_set_size; ++k) {
                        uint32_t item_off = 0;
                        std::memcpy(&item_off,
                                    data + class_ann_off + 4 + (size_t)k * 4,
                                    sizeof(item_off));
                        if (item_off == 0 || (uint64_t)item_off + 2 > current_size_)
                            continue;
                        uint8_t visibility = data[item_off];
                        if (visibility == 2) {
                            // F-NEW-260 (CONT-11): SYSTEM annotation capture —
                            // ONLY the dalvik InnerClass record. Its accessFlags
                            // element is the JVMS InnerClasses.attribute
                            // access_flags: for member (nested) classes OpenJDK
                            // Class.getModifiers must return THESE flags — the
                            // class_def access_flags of a DEX member class do
                            // NOT carry ACC_STATIC (the support-v4
                            // BackStackRecord.doAddOp chain
                            // getClass→getModifiers→isAnonymousClass→
                            // Modifier.isPublic→isMemberClass→isStatic then
                            // mis-throws "must be a public static class" for
                            // every legitimately static inner fragment).
                            // Reflection visibility is unchanged: this value is
                            // NOT added to class_annotations, so
                            // Class.getAnnotation still cannot see SYSTEM
                            // annotations (F-087 law intact).
                            size_t p = item_off + 1;
                            uint32_t type_idx = 0, elem_count = 0;
                            bool ok = true;
                            type_idx = miniandroid::dex::mutf8::read_uleb128(
                                data, current_size_, p, ok);
                            if (!ok) continue;
                            elem_count = miniandroid::dex::mutf8::read_uleb128(
                                data, current_size_, p, ok);
                            if (!ok || elem_count > 32) continue;
                            std::string ann_type =
                                (type_idx < report.header.type_ids_size)
                                    ? get_type(type_idx)
                                    : std::string();
                            if (ann_type !=
                                "Ldalvik/annotation/InnerClass;")
                                continue;
                            uint32_t icf = 0;
                            bool got_flags = false;
                            for (uint32_t e = 0;
                                 e < elem_count && ok; ++e) {
                                uint32_t name_idx =
                                    miniandroid::dex::mutf8::read_uleb128(
                                        data, current_size_, p, ok);
                                if (!ok || p >= current_size_) { ok = false; break; }
                                uint8_t hdr_byte = data[p++];
                                uint8_t value_type = hdr_byte & 0x1F;
                                uint8_t value_arg = (hdr_byte >> 5) & 0x07;
                                if (value_type == 0x1E) continue;  // NULL value
                                if (value_type == 0x1F) continue;  // BOOLEAN
                                // Integral element: read (value_arg+1) LE bytes
                                uint64_t raw = 0;
                                for (uint8_t b = 0;
                                     b <= value_arg && p < current_size_;
                                     ++b)
                                    raw |= static_cast<uint64_t>(data[p++])
                                           << (8 * b);
                                if (value_type == 0x04 || value_type == 0x02 ||
                                    value_type == 0x00 || value_type == 0x06) {
                                    if (get_string(name_idx) == "accessFlags") {
                                        icf = static_cast<uint32_t>(raw);
                                        got_flags = true;
                                    }
                                }
                                // Non-integral elements (the name element is a
                                // STRING) are skipped — getModifiers needs only
                                // accessFlags; the bounded walk still consumes
                                // the correct number of bytes for INT-family
                                // shapes and stops decoding on other shapes.
                                if (value_type != 0x04 && value_type != 0x02 &&
                                    value_type != 0x00 && value_type != 0x06)
                                    break;
                            }
                            if (got_flags && icf != 0)
                                info.inner_class_flags = icf;
                            static thread_local uint64_t f260_log = 0;
                            if (got_flags && f260_log < 8) {
                                ++f260_log;
                                log("  → F-NEW-260 InnerClass accessFlags=" +
                                    std::to_string(icf) + " on " + info.name);
                            }
                            continue;
                        }
                        if (visibility != 1) continue;  // RUNTIME only
                        // encoded_annotation at item_off + 1
                        size_t p = item_off + 1;
                        uint32_t type_idx = 0, elem_count = 0;
                        bool ok = true;
                        type_idx = miniandroid::dex::mutf8::read_uleb128(
                            data, current_size_, p, ok);
                        if (!ok) continue;
                        elem_count = miniandroid::dex::mutf8::read_uleb128(
                            data, current_size_, p, ok);
                        if (!ok || elem_count > 32) continue;
                        std::string ann_type =
                            (type_idx < report.header.type_ids_size)
                                ? get_type(type_idx)
                                : std::string();
                        if (ann_type.empty()) continue;
                        std::vector<std::pair<std::string, std::string>>
                            elements;
                        bool decode_ok = true;
                        for (uint32_t e = 0;
                             e < elem_count && decode_ok; ++e) {
                            uint32_t name_idx = miniandroid::dex::mutf8::
                                read_uleb128(data, current_size_, p, ok);
                            if (!ok) { decode_ok = false; break; }
                            if (p >= current_size_) { decode_ok = false; break; }
                            uint8_t hdr_byte = data[p++];
                            uint8_t value_type = hdr_byte & 0x1F;
                            uint8_t value_arg = (hdr_byte >> 5) & 0x07;
                            std::string decoded;
                            switch (value_type) {
                                case 0x00:  // BYTE
                                case 0x02:  // SHORT
                                case 0x03:  // CHAR
                                case 0x04:  // INT
                                case 0x06:  // LONG
                                case 0x10:  // FLOAT
                                case 0x11:  // DOUBLE
                                case 0x15:  // METHOD_TYPE
                                case 0x16:  // METHOD_HANDLE
                                case 0x17:  // STRING
                                case 0x18:  // TYPE
                                case 0x19:  // FIELD
                                case 0x1A:  // METHOD
                                case 0x1B: {  // ENUM
                                    uint64_t idx = 0;
                                    for (uint8_t b = 0;
                                         b <= value_arg && p < current_size_;
                                         ++b) {
                                        idx |=
                                            static_cast<uint64_t>(data[p++])
                                            << (8 * b);
                                    }
                                    if (value_type == 0x17) {
                                        // STRING: idx → string data
                                        decoded = get_string(
                                            static_cast<uint32_t>(idx));
                                    } else if (value_type == 0x18) {
                                        decoded =
                                            (idx < report.header.type_ids_size)
                                                ? get_type(
                                                      static_cast<uint32_t>(
                                                          idx))
                                                : std::string();
                                    } else if (value_type == 0x04 ||
                                               value_type == 0x06 ||
                                               value_type == 0x02 ||
                                               value_type == 0x00) {
                                        // INT/LONG/SHORT/BYTE: signed
                                        int64_t sv =
                                            static_cast<int64_t>(idx);
                                        // sign-extend from width
                                        int width =
                                            (value_type == 0x06 ? 8 : 4);
                                        if (value_type == 0x02) width = 2;
                                        if (value_type == 0x00) width = 1;
                                        int shift =
                                            64 - width * 8;
                                        // value_arg width may be < natural —
                                        // sign-extend from actual bytes read.
                                        uint8_t nbytes = value_arg + 1;
                                        if (nbytes < 8) {
                                            shift = 64 - nbytes * 8;
                                            sv = static_cast<int64_t>(
                                                     static_cast<uint64_t>(
                                                         idx)
                                                     << shift) >>
                                                 shift;
                                        }
                                        decoded = std::to_string(sv);
                                    } else if (value_type == 0x03) {
                                        decoded =
                                            std::to_string(idx);  // char unit
                                    } else {
                                        // FLOAT/DOUBLE/METHOD_TYPE/
                                        // METHOD_HANDLE/FIELD/METHOD/ENUM:
                                        // raw index, deterministic but
                                        // opaque — real consumers in the
                                        // current corpus only need strings.
                                        decoded = std::to_string(idx);
                                    }
                                    break;
                                }
                                case 0x1E:  // NULL
                                    decoded = "";
                                    break;
                                case 0x1F:  // BOOLEAN: bit in value_arg
                                    decoded = value_arg ? "true" : "false";
                                    break;
                                case 0x1C: {  // ARRAY: skip payload
                                    uint32_t arr_size =
                                        miniandroid::dex::mutf8::read_uleb128(
                                            data, current_size_, p, ok);
                                    if (!ok) { decode_ok = false; break; }
                                    // Skip each element value conservatively:
                                    // recurse is out of scope — abort decode
                                    // of this annotation (rare shape).
                                    decode_ok = arr_size == 0;
                                    break;
                                }
                                case 0x1D:  // NESTED ANNOTATION: unsupported
                                    decode_ok = false;
                                    break;
                                default:
                                    decode_ok = false;
                                    break;
                            }
                            if (!decode_ok) break;
                            elements.emplace_back(
                                get_string(name_idx), decoded);
                        }
                        if (decode_ok) {
                            info.class_annotations.emplace_back(
                                std::move(ann_type), std::move(elements));
                            static thread_local uint64_t f087_log = 0;
                            if (f087_log < 8) {
                                ++f087_log;
                                log("  → F-087 runtime annotation " +
                                    info.class_annotations.back().first +
                                    " on " + info.name + " (" +
                                    std::to_string(
                                        info.class_annotations.back()
                                            .second.size()) +
                                    " elements)");
                            }
                        }
                    }
                }
            }
        }

        // ====================================================================
        // F-NEW-191 (S90): RUNTIME METHOD-annotation parsing.
        // annotations_directory_item (offset class_def.annotations_off):
        //   u4 class_annotations_off; u4 fields_size;
        //   u4 annotated_method_size; u4 annotated_params_size;
        //   field_annotation fields[fields_size];          ← 8 bytes each
        //   method_annotation methods[annotated_method_size];  ← THEN this
        // method_annotation { u4 method_idx; u4 annotations_off; }
        // (R-NEW-464 closeout: method_idx is an ABSOLUTE method_ids index
        // per the DEX spec — it was misread as diff-encoded here.)
        // The annotation set at annotations_off decodes exactly like the
        // class set above (annotation_set_item → annotation_item list,
        // RUNTIME visibility only, same element-decode subset).
        // Consumer: Method.getAnnotation / isAnnotationPresent — the
        // androidx Lifecycling/ClassesInfoCache @OnLifecycleEvent walk
        // (the F-NEW-162 family root). Method-level reflection without
        // this table answers null for every annotation, which drives the
        // upstream lifecycle-observer resolution down paths the real
        // contract never reaches.
        // ====================================================================
        if (class_def.annotations_off != 0 &&
            (uint64_t)class_def.annotations_off + 16 <= current_size_) {
            uint32_t fields_size = 0, ann_method_size = 0;
            std::memcpy(&fields_size,
                        data + class_def.annotations_off + 4,
                        sizeof(fields_size));
            std::memcpy(&ann_method_size,
                        data + class_def.annotations_off + 8,
                        sizeof(ann_method_size));
            // Bounds: method table lives after the field table.
            uint64_t methods_base = class_def.annotations_off + 16u +
                                    (uint64_t)fields_size * 8u;
            if (ann_method_size > 0 && ann_method_size < 0x1000u &&
                methods_base + (uint64_t)ann_method_size * 8u <=
                    current_size_) {
                // R-NEW-464 closeout — DEX spec (source.android.com
                // dex-format, annotations_directory_item / method_annotation):
                //   method_idx  u4  "index into the method_ids list for the
                //               identity of the method being annotated"
                // It is an ABSOLUTE method_ids index — NOT diff-encoded.
                // (Only class_data encoded_field/encoded_method use
                // *_idx_diff uleb semantics — those joins at the class_data
                // reader keep their += diff law.) The old running-sum read
                // every absolute index as a diff: any class with >1
                // annotated method produced mismatched joins and LOST all
                // its runtime-visible method annotations — EventBus's
                // @Subscribe scan (5 annotated onMessageEvent overloads in
                // org.fossify.clock App) resolved nothing and the scan died
                // on the "no public methods with the @Subscribe annotation"
                // EventBusException. Single-annotation classes joined
                // correctly by coincidence (first diff == absolute), which
                // is why the Lifecycling chain partially worked.
                uint32_t method_ann_idx = 0;
                for (uint32_t k = 0; k < ann_method_size; ++k) {
                    uint32_t method_idx_dir = 0, set_off = 0;
                    std::memcpy(&method_idx_dir,
                                data + methods_base + (size_t)k * 8,
                                sizeof(method_idx_dir));
                    std::memcpy(&set_off,
                                data + methods_base + (size_t)k * 8 + 4,
                                sizeof(set_off));
                    method_ann_idx = method_idx_dir;
                    // ── GP-DEX-012 residual closeout (S232, #582 ledger):
                    // the offset additions must be evaluated in 64-bit
                    // BEFORE the size compare — the same wrap law the
                    // interfaces_off/annotations_off rows already obey
                    // (0xFFFFFFFC + 4 wraps to 0 in uint32, passes the
                    // guard, and data + set_off then reads past the
                    // buffer). set_off is uint32_t: both the guard and
                    // the follow-up range check must cast it first.
                    if (set_off == 0 ||
                        (uint64_t)set_off + 4 > current_size_)
                        continue;
                    // ── decode annotation_set_item at set_off ──
                    uint32_t ann_set_size = 0;
                    std::memcpy(&ann_set_size, data + set_off,
                                sizeof(ann_set_size));
                    if (ann_set_size == 0 || ann_set_size >= 0x1000u ||
                        (uint64_t)set_off + 4 +
                                (uint64_t)ann_set_size * 4 >
                            current_size_)
                        continue;
                    for (uint32_t a = 0; a < ann_set_size; ++a) {
                        uint32_t item_off = 0;
                        std::memcpy(&item_off,
                                    data + set_off + 4 + (size_t)a * 4,
                                    sizeof(item_off));
                        if (item_off == 0 || (uint64_t)item_off + 2 > current_size_)
                            continue;
                        uint8_t visibility = data[item_off];
                        if (visibility != 1) continue;  // RUNTIME only
                        size_t p = item_off + 1;
                        uint32_t type_idx = 0, elem_count = 0;
                        bool ok = true;
                        type_idx = miniandroid::dex::mutf8::read_uleb128(
                            data, current_size_, p, ok);
                        if (!ok) continue;
                        elem_count = miniandroid::dex::mutf8::read_uleb128(
                            data, current_size_, p, ok);
                        if (!ok || elem_count > 32) continue;
                        std::string ann_type =
                            (type_idx < report.header.type_ids_size)
                                ? get_type(type_idx)
                                : std::string();
                        if (ann_type.empty()) continue;
                        std::vector<std::pair<std::string, std::string>>
                            elements;
                        bool decode_ok = true;
                        for (uint32_t e = 0;
                             e < elem_count && decode_ok; ++e) {
                            uint32_t name_idx = miniandroid::dex::mutf8::
                                read_uleb128(data, current_size_, p, ok);
                            if (!ok) { decode_ok = false; break; }
                            if (p >= current_size_) { decode_ok = false; break; }
                            uint8_t hdr_byte = data[p++];
                            uint8_t value_type = hdr_byte & 0x1F;
                            uint8_t value_arg = (hdr_byte >> 5) & 0x07;
                            std::string decoded;
                            switch (value_type) {
                                case 0x00:  // BYTE
                                case 0x02:  // SHORT
                                case 0x03:  // CHAR
                                case 0x04:  // INT
                                case 0x06:  // LONG
                                case 0x10:  // FLOAT
                                case 0x11:  // DOUBLE
                                case 0x17:  // STRING
                                case 0x18:  // TYPE
                                case 0x1B: {  // ENUM (raw index)
                                    uint64_t idx = 0;
                                    for (uint8_t b = 0;
                                         b <= value_arg && p < current_size_;
                                         ++b) {
                                        idx |= static_cast<uint64_t>(data[p++])
                                               << (8 * b);
                                    }
                                    if (value_type == 0x17) {
                                        decoded = get_string(
                                            static_cast<uint32_t>(idx));
                                    } else if (value_type == 0x18) {
                                        decoded =
                                            (idx < report.header.type_ids_size)
                                                ? get_type(static_cast<
                                                               uint32_t>(idx))
                                                : std::string();
                                    } else if (value_type == 0x04 ||
                                               value_type == 0x06 ||
                                               value_type == 0x02 ||
                                               value_type == 0x00) {
                                        uint8_t nbytes = value_arg + 1;
                                        int64_t sv =
                                            static_cast<int64_t>(idx);
                                        if (nbytes < 8) {
                                            int shift = 64 - nbytes * 8;
                                            sv = static_cast<int64_t>(
                                                static_cast<uint64_t>(idx)
                                                << shift) >>
                                                 shift;
                                        }
                                        decoded = std::to_string(sv);
                                    } else if (value_type == 0x03) {
                                        decoded = std::to_string(idx);
                                    } else if (value_type == 0x1B) {
                                        // R-NEW-464 closeout: ENUM element
                                        // value — the uleb is a field_ids
                                        // index naming the constant; store
                                        // "enum:<class>.<name>" so the
                                        // annotation-proxy accessor law can
                                        // resolve the constant identity.
                                        // (AOSP law: encoded_value VALUE_ENUM
                                        // carries a field_ids index.)
                                        // AUDIT-C2 (2026-11-23): the guard
                                        // must also cover the PARSED vector
                                        // — parse_raw keeps going after a
                                        // failed section (success &= …), so
                                        // fields_ can be empty while
                                        // field_ids_size still carries the
                                        // hostile file value → OOB vector
                                        // index. Bound by the real size.
                                        if (idx < report.header.field_ids_size &&
                                            idx < fields_.size()) {
                                            const DexFieldId& fid =
                                                fields_[idx];
                                            decoded =
                                                "enum:" +
                                                get_type(fid.class_idx) +
                                                "." +
                                                get_string(fid.name_idx);
                                        } else {
                                            decode_ok = false;
                                        }
                                    } else {
                                        decoded = std::to_string(idx);
                                    }
                                    break;
                                }
                                case 0x1E:  // NULL
                                    decoded = "";
                                    break;
                                case 0x1F:  // BOOLEAN: bit in value_arg
                                    decoded = value_arg ? "true" : "false";
                                    break;
                                case 0x1C: {  // ARRAY: skip payload
                                    uint32_t arr_size =
                                        miniandroid::dex::mutf8::read_uleb128(
                                            data, current_size_, p, ok);
                                    if (!ok) { decode_ok = false; break; }
                                    decode_ok = arr_size == 0;
                                    break;
                                }
                                case 0x1D:  // NESTED ANNOTATION: unsupported
                                    decode_ok = false;
                                    break;
                                default:
                                    decode_ok = false;
                                    break;
                            }
                            if (!decode_ok) break;
                            elements.emplace_back(
                                get_string(name_idx), decoded);
                        }
                        if (decode_ok) {
                            // Defer the join: class_data (method list) is
                            // parsed AFTER this directory walk — collect
                            // {method_idx → annotation} and join below.
                            std::string ann_type_keep = ann_type;
                            pending_method_anns.emplace_back(
                                method_ann_idx,
                                std::make_pair(std::move(ann_type_keep),
                                               std::move(elements)));
                        }
                    }
                }
            }
        }

        // Parse class data (fields and methods)
        if (class_def.class_data_off != 0 && class_def.class_data_off < current_size_) {
            log("  → Parsing class_data at 0x" + std::to_string(class_def.class_data_off));
            // #835 Slice 2 (finding C): a class whose class_data could not
            // even be entered (header ULEB128 unreadable) is a recorded
            // failure — the class entry survives at name level but the
            // aggregate verdict is PARTIAL.
            if (!parse_class_data(data, class_def, info, report)) {
                report.classes_with_truncated_data++;
                report.partial = true;
                if (report.first_code_failure.empty())
                    report.first_code_failure =
                        info.name + ": class_data header unreadable at 0x" +
                        std::to_string(class_def.class_data_off);
            }
        } else {
            log("  → NO class_data (off=0x" + std::to_string(class_def.class_data_off) + 
                ", size=0x" + std::to_string(current_size_) + ")");
        }

        // F-NEW-191: apply deferred method-annotation joins (method list
        // now exists).
        for (const auto& pending : pending_method_anns) {
            bool joined = false;
            auto join = [&](dex::MethodInfo& mi) {
                if (mi.method_idx != pending.first) return;
                mi.method_annotations.emplace_back(pending.second.first,
                                                   pending.second.second);
                joined = true;
            };
            for (auto& mi : info.direct_methods) join(mi);
            if (!joined)
                for (auto& mi : info.virtual_methods) join(mi);
            static thread_local uint64_t f191_log = 0;
            if (joined && f191_log < 8) {
                ++f191_log;
                log("  → F-NEW-191 method annotation " +
                    pending.second.first + " joined to " + info.name);
            }
        }

        // EXP-062: Parse static field default values from encoded_array_item.
        // MUST be called BEFORE push_back(info) — otherwise the copy in
        // report.classes won't have the default values.
        // These are the values baked into the DEX by the build system.
        // For R classes (R$drawable, R$string, R$color), these contain
        // the actual resource IDs (e.g., 0x7f010001).
        if (class_def.static_values_off != 0 &&
            class_def.static_values_off < current_size_ &&
            !info.static_fields.empty()) {
            parse_static_values(data, class_def.static_values_off, info);
        }

        report.classes.push_back(info);

        log("  → Result: " + std::to_string(info.direct_methods.size()) + " direct methods, " +
            std::to_string(info.virtual_methods.size()) + " virtual methods");
    }
    
    log("=== END CLASS_DEF PARSING ===");
    
    report.classes_count = static_cast<uint32_t>(report.classes.size());
    
    log("Parsed " + std::to_string(report.classes.size()) + " classes");
    return true;
}

// EXP-062: Parse encoded_array_item for static field default values.
// Format: ULEB128 count, then count encoded_value entries.
// Each encoded_value: 1 byte header ((size << 5) | value_type)
// followed by `size` bytes of value data.
// Value types per AOSP dex_format.html:
//   0x00 BYTE, 0x02 SHORT, 0x03 CHAR, 0x04 INT, 0x06 LONG
//   0x10 FLOAT, 0x11 DOUBLE
//   0x15 METHOD_TYPE, 0x16 METHOD_HANDLE
//   0x17 STRING, 0x18 TYPE, 0x19 FIELD, 0x1a METHOD, 0x1b ENUM
//   0x1c ARRAY, 0x1d ANNOTATION
//   0x1e NULL (no bytes follow)
//   0x1f BOOLEAN (size IS the value: 0=false, 1=true)
//
// FIND-REUSE-DEX (P2 audit, source: vova7878/DexFile @1616ed0c,
// raw/DexReader.java readEncodedValue + io/ValueCoder.java — a verbatim
// transfer of the AOSP art/libdexfile encoded-value laws):
//   * signed types (BYTE/SHORT/INT/LONG): payload is value_arg+1 bytes,
//     LITTLE-ENDIAN, SIGN-EXTENDED from width*8 bits (AOSP ValueCoder
//     readSignedInt/readSignedLong: load into high bits, arithmetic shift).
//     The previous decoder assembled little-endian without sign extension,
//     so a sub-width negative (e.g. 1-byte 0xFF VALUE_SHORT) decoded as
//     +255 instead of -1.
//   * CHAR (0x03): UNSIGNED zero-extended index-width payload (AOSP
//     readUnsignedInt fillOnRight=false). Previously dropped entirely.
//   * FLOAT/DOUBLE: payload is value_arg+1 bytes RIGHT-ZERO-EXTENDED
//     (bits in the HIGH positions of the full-width value — AOSP
//     readUnsignedInt/Long fillOnRight=true). Stored here as raw bits.
//   * ARRAY (0x1c) / ANNOTATION (0x1d): VARIABLE-LENGTH payloads —
//     encoded_array = ULEB128 size + size encoded_values; encoded_annotation
//     = uleb name_idx + uleb size + size (name_idx + encoded_value) pairs.
//     The previous fixed `p += value_arg+1` skip DESYNCHRONIZED the whole
//     remainder of the static-values stream (every later field default
//     decoded from the middle of the array payload).
bool DexParser::parse_static_values(const uint8_t* data, uint32_t offset, ClassInfo& info) {
    // EXP-062: Debug trace
    if (info.name.find("R$") != std::string::npos) {
        int with_defaults = 0;
        for (const auto& f : info.static_fields) {
            if (f.has_default_value) with_defaults++;
        }
        std::cerr << "[EXP062-SV] parse_static_values for " << info.name
                  << " offset=0x" << std::hex << offset << std::dec
                  << " static_fields=" << info.static_fields.size()
                  << " with_defaults=" << with_defaults
                  << std::endl;
    }
    size_t p = offset;
    // Read ULEB128 count
    // AUDIT-L3 (2026-11-23): the hand-rolled reader had no 5-byte ceiling —
    // a 6th continuation byte shifted past 32 (UB on int). Cap the shift
    // like mutf8::read_uleb128 (the reader the rest of this codebase
    // already standardizes on).
    uint32_t count = 0;
    int shift = 0;
    while (p < current_size_) {
        uint8_t b = data[p++];
        if (shift < 32) count |= (uint32_t)(b & 0x7f) << shift;
        shift += 7;
        if (!(b & 0x80)) break;
        if (shift >= 35) break;  // 5 bytes carry a u32; longer is malformed
    }

    if (count == 0) return true;
    if (count > info.static_fields.size()) count = info.static_fields.size();

    // FIND-REUSE-DEX-001/002/003: decode every value through the generic
    // law-conforming walker (miniandroid::dex::read_encoded_value) — AOSP
    // sign-extension for BYTE/SHORT/INT/LONG, unsigned CHAR, right-zero-
    // extended FLOAT/DOUBLE bits, variable-length ARRAY/ANNOTATION walks
    // (the old fixed-size skip desynced the whole stream after an array).
    for (uint32_t i = 0; i < count && p < current_size_; i++) {
        if (i >= info.static_fields.size()) break;

        FieldInfo& field = info.static_fields[i];

        dex::EncodedValue v;
        if (!dex::read_encoded_value(data, current_size_, p, v)) {
            // Malformed / truncated stream: stop (defaults seen so far stay).
            log("  static_values: malformed encoded_value for field " + field.name);
            break;
        }

        if (v.has_int) {           // BYTE/SHORT/CHAR/INT/LONG (law-typed)
            field.has_default_value = true;
            // F-042 (MASTER-6 §C): keep the FULL 64-bit value. VALUE_LONG
            // static defaults (e.g. `static long MARKER = 0x8080808080808080L`
            // — the ScatterMap EMPTY constant shape) were truncated to 32
            // bits here, so every sget-wide read back a half-word and the
            // wide value never survived the invoke boundary. The field's
            // declared descriptor decides the width at materialization.
            field.default_int_value = v.int_val;
        } else if (v.has_float_bits) {  // F-028f: VALUE_FLOAT / VALUE_DOUBLE
            field.has_default_value = true;
            field.default_value_has_float_bits = true;
            field.default_float_bits = v.float_bits;
            field.default_float_width = v.float_width;
        } else if (v.is_string) {  // VALUE_STRING
            field.has_default_value = true;
            field.default_value_is_string = true;
            field.default_string_value = get_string(v.string_idx);
        } else if (v.is_bool) {    // VALUE_BOOLEAN
            field.has_default_value = true;
            field.default_int_value = v.bool_val ? 1 : 0;
        } else if (v.is_null) {    // VALUE_NULL
            field.has_default_value = true;
        }
        // Index values (TYPE/FIELD/METHOD/ENUM/...) remain walked-past
        // (FIND-REUSE-DEX-004 reduced scope: float/double now stored).
    }
    // EXP-062: Post-parse trace
    if (info.name.find("R$") != std::string::npos) {
        int with_defaults = 0;
        for (const auto& f : info.static_fields) {
            if (f.has_default_value) with_defaults++;
        }
        if (with_defaults > 0) {
            std::cerr << "[EXP062-SV-DONE] " << info.name
                      << " with_defaults=" << with_defaults
                      << "/" << info.static_fields.size()
                      << std::endl;
        }
    }
    return true;
}

bool DexParser::parse_class_data(const uint8_t* data, const DexClassDef& class_def, ClassInfo& info, DexReport& report) {
    size_t offset = class_def.class_data_off;
    // #835 Slice 2 (finding C): a malformed ULEB128 or incomplete encoded
    // entry inside a class-data list must not silently become a successful
    // class parse — the list is INCOMPLETE and the report says so.
    bool class_data_truncated = false;
    
    // ====================================================================
    // EXP-031.6 DEBUG: Trace class_data parsing
    // ====================================================================
    log("  === EXP-031.6 CLASS_DATA PARSING @ offset=0x" + std::to_string(offset) + " ===");
    
    if (offset >= current_size_) {
        log("  ERROR: offset beyond file end!");
        return false;
    }
    
    // Show first 32 bytes at class_data location for debugging
    {
        std::string hex_dump;
        size_t show_bytes = std::min((size_t)32, current_size_ - offset);
        for (size_t i = 0; i < show_bytes; i++) {
            char buf[4];
            snprintf(buf, sizeof(buf), "%02x ", data[offset + i]);
            hex_dump += buf;
        }
        log("  First bytes: " + hex_dump);
    }
    
    // Read encoded header using ULEB128 - delegated to the shared
    // mutf8::read_uleb128 primitive (FIND-REUSE-001 dedup; adds the
    // 5-byte/32-bit-overflow cap this lambda previously lacked).
    auto read_uleb128 = [&data, &offset, this](uint32_t& value, const char* field_name) -> bool {
        bool ok = true;
        size_t width = 0;
        value = miniandroid::dex::mutf8::read_uleb128(data, current_size_, offset, ok, &width);
        if (!ok) {
            log(std::string("  ULEB128 ERROR at ") + field_name +
                (offset >= current_size_ ? ": offset beyond end" : ": value exceeds 32 bits"));
            return false;
        }

        log("  ULEB128[" + std::string(field_name) + "] @ 0x" + std::to_string(offset - width) +
            " = " + std::to_string(value));
        return true;
    };

    DexClassDataHeader header;
    if (!read_uleb128(header.static_fields_size, "static_fields_size")) return false;
    if (!read_uleb128(header.instance_fields_size, "instance_fields_size")) return false;
    if (!read_uleb128(header.direct_methods_size, "direct_methods_size")) return false;
    if (!read_uleb128(header.virtual_methods_size, "virtual_methods_size")) return false;
    
    log("  → Header: static=" + std::to_string(header.static_fields_size) +
        ", instance=" + std::to_string(header.instance_fields_size) +
        ", direct=" + std::to_string(header.direct_methods_size) +
        ", virtual=" + std::to_string(header.virtual_methods_size));
    
    // Read static fields
    uint32_t field_idx = 0;
    for (uint32_t i = 0; i < header.static_fields_size; i++) {
        DexEncodedField encoded_field;
        if (!read_uleb128(encoded_field.field_idx_diff, "sf_field_diff")) { class_data_truncated = true; break; }
        if (!read_uleb128(encoded_field.access_flags, "sf_access_flags")) { class_data_truncated = true; break; }
        
        field_idx += encoded_field.field_idx_diff;
        
        FieldInfo fi;
        if (field_idx < fields_.size()) {
            fi.name = get_string(fields_[field_idx].name_idx);
            fi.type = get_type(fields_[field_idx].type_idx);
            fi.defining_class = get_type(fields_[field_idx].class_idx);
        }
        fi.is_static = true;
        fi.access_flags = encoded_field.access_flags;
        
        info.static_fields.push_back(fi);
    }
    
    // Read instance fields
    field_idx = 0;
    for (uint32_t i = 0; i < header.instance_fields_size; i++) {
        DexEncodedField encoded_field;
        if (!read_uleb128(encoded_field.field_idx_diff, "if_field_diff")) { class_data_truncated = true; break; }
        if (!read_uleb128(encoded_field.access_flags, "if_access_flags")) { class_data_truncated = true; break; }
        
        field_idx += encoded_field.field_idx_diff;
        
        FieldInfo fi;
        if (field_idx < fields_.size()) {
            fi.name = get_string(fields_[field_idx].name_idx);
            fi.type = get_type(fields_[field_idx].type_idx);
            fi.defining_class = get_type(fields_[field_idx].class_idx);
        }
        fi.is_static = false;
        fi.access_flags = encoded_field.access_flags;
        
        info.instance_fields.push_back(fi);
    }
    
    // Read direct methods
    uint32_t method_idx = 0;
    for (uint32_t i = 0; i < header.direct_methods_size; i++) {
        DexEncodedMethod encoded_method;
        log("  → Direct method[" + std::to_string(i) + "]:");
        if (!read_uleb128(encoded_method.method_idx_diff, "dm_method_diff")) { class_data_truncated = true; break; }
        if (!read_uleb128(encoded_method.access_flags, "dm_access_flags")) { class_data_truncated = true; break; }
        if (!read_uleb128(encoded_method.code_off, "dm_code_off")) { class_data_truncated = true; break; }
        
        method_idx += encoded_method.method_idx_diff;
        
        MethodInfo mi;
        mi.method_idx = method_idx;  // F-NEW-191 join key
        if (method_idx >= methods_.size() && !methods_.empty()) {
            // #835 Slice 2 (finding C): an out-of-range method index delta
            // is recorded corruption — never an anonymous empty method.
            report.invalid_method_indices++;
            report.partial = true;
            if (report.first_code_failure.empty())
                report.first_code_failure =
                    info.name + ": method_idx " + std::to_string(method_idx) +
                    " out of range (method_ids size " +
                    std::to_string(methods_.size()) + ")";
            mi.name = "<invalid method idx:" + std::to_string(method_idx) + ">";
            info.direct_methods.push_back(mi);
            continue;
        }
        if (method_idx < methods_.size()) {
            mi.name = get_string(methods_[method_idx].name_idx);
            
            // Get prototype
            if (methods_[method_idx].proto_idx < protos_.size()) {
                const auto& proto = protos_[methods_[method_idx].proto_idx];
                mi.shorty = get_string(proto.shorty_idx);
                mi.return_type = get_type(proto.return_type_idx);
                
                // Parse parameters
                // AUDIT-C3 (2026-11-23): the old guard
                // `parameters_off < current_size_` admitted an offset one
                // byte short of EOF while the size read is FOUR bytes
                // (3-byte overrun), and `list_size` was trusted with no
                // ceiling (list_size = 0xFFFFFFFF → 4.3e9 silent
                // iterations). Fence: the whole u32 header must be inside
                // the buffer and the element loop is capped by the bytes
                // actually left, breaking at the first out-of-range
                // element.
                if (proto.parameters_off != 0 &&
                    proto.parameters_off + sizeof(uint32_t) <= current_size_) {
                    // Type list starts with size
                    uint32_t list_size;
                    std::memcpy(&list_size, data + proto.parameters_off, sizeof(uint32_t));
                    const size_t proto_left =
                        (current_size_ - proto.parameters_off - sizeof(uint32_t)) /
                        sizeof(uint16_t);
                    if (list_size > proto_left) list_size = (uint32_t)proto_left;

                    for (uint32_t p = 0; p < list_size; p++) {
                        uint16_t type_idx;
                        size_t param_off = proto.parameters_off + sizeof(uint32_t) + p * sizeof(uint16_t);
                        if (param_off + sizeof(uint16_t) > current_size_) break;
                        std::memcpy(&type_idx, data + param_off, sizeof(uint16_t));
                        mi.parameters.push_back(get_type(type_idx));
                    }
                }
            }
            
            // Build descriptor
            mi.descriptor = "(";
            for (const auto& param : mi.parameters) {
                mi.descriptor += param;
            }
            mi.descriptor += ")" + mi.return_type;
            
            mi.defining_class = get_type(methods_[method_idx].class_idx);
        }
        
        mi.is_constructor = (mi.name == "<init>" || mi.name == "<clinit>");
        mi.is_static = (encoded_method.access_flags & 0x0008) != 0;  // ACC_STATIC
        mi.is_native = (encoded_method.access_flags & 0x0100) != 0;   // ACC_NATIVE
        mi.is_abstract = (encoded_method.access_flags & 0x0400) != 0; // ACC_ABSTRACT
        mi.access_flags = encoded_method.access_flags;
        
        // Parse code item if present
        if (encoded_method.code_off != 0 && !mi.is_native && !mi.is_abstract) {
            // #835 Slice 2 (finding C): the code-item decode result is
            // AUTHORITATIVE — a concrete method whose declared bytecode
            // cannot be decoded within the DEX bounds is a recorded
            // method-level failure that escalates the aggregate verdict,
            // never a silent metadata success.
            if (!parse_code_item(data, encoded_method.code_off, mi)) {
                report.code_items_failed++;
                report.partial = true;
                mi.code_decode_failed = true;
                if (mi.code_error.empty())
                    mi.code_error = "code_item decode failed at offset 0x" +
                                    std::to_string(encoded_method.code_off);
                if (report.first_code_failure.empty()) {
                    report.first_code_failure =
                        info.name + "->" + mi.name + mi.descriptor +
                        " code_off=0x" + std::to_string(encoded_method.code_off) +
                        ": " + mi.code_error;
                }
                log("  CODE-ITEM FAILURE: " + report.first_code_failure);
            } else if (mi.tries_truncated) {
                // Recoverable: bytecode decoded, exception table incomplete.
                report.code_items_recovered++;
                report.partial = true;
                if (report.first_code_failure.empty())
                    report.first_code_failure =
                        info.name + "->" + mi.name + mi.descriptor +
                        " tries[] beyond DEX bounds";
            }
        }
        
        info.direct_methods.push_back(mi);
    }
    
    // Read virtual methods
    method_idx = 0;
    for (uint32_t i = 0; i < header.virtual_methods_size; i++) {
        DexEncodedMethod encoded_method;
        log("  → Virtual method[" + std::to_string(i) + "]:");
        if (!read_uleb128(encoded_method.method_idx_diff, "vm_method_diff")) { class_data_truncated = true; break; }
        if (!read_uleb128(encoded_method.access_flags, "vm_access_flags")) { class_data_truncated = true; break; }
        if (!read_uleb128(encoded_method.code_off, "vm_code_off")) { class_data_truncated = true; break; }
        
        method_idx += encoded_method.method_idx_diff;
        
        MethodInfo mi;
        mi.method_idx = method_idx;  // F-NEW-191 join key
        if (method_idx >= methods_.size() && !methods_.empty()) {
            // #835 Slice 2 (finding C): virtual-loop twin of the direct
            // invalid-method-index law.
            report.invalid_method_indices++;
            report.partial = true;
            if (report.first_code_failure.empty())
                report.first_code_failure =
                    info.name + ": method_idx " + std::to_string(method_idx) +
                    " out of range (method_ids size " +
                    std::to_string(methods_.size()) + ")";
            mi.name = "<invalid method idx:" + std::to_string(method_idx) + ">";
            info.virtual_methods.push_back(mi);
            continue;
        }
        if (method_idx < methods_.size()) {
            mi.name = get_string(methods_[method_idx].name_idx);
            
            if (methods_[method_idx].proto_idx < protos_.size()) {
                const auto& proto = protos_[methods_[method_idx].proto_idx];
                mi.shorty = get_string(proto.shorty_idx);
                mi.return_type = get_type(proto.return_type_idx);
                
                if (proto.parameters_off != 0 &&
                    proto.parameters_off + sizeof(uint32_t) <= current_size_) {
                    // AUDIT-C3 (2026-11-23): same fence as the first copy —
                    // four-byte size read needs four bytes of buffer, and
                    // list_size is capped by the bytes actually left.
                    uint32_t list_size;
                    std::memcpy(&list_size, data + proto.parameters_off, sizeof(uint32_t));
                    const size_t proto_left =
                        (current_size_ - proto.parameters_off - sizeof(uint32_t)) /
                        sizeof(uint16_t);
                    if (list_size > proto_left) list_size = (uint32_t)proto_left;

                    for (uint32_t p = 0; p < list_size; p++) {
                        uint16_t type_idx;
                        size_t param_off = proto.parameters_off + sizeof(uint32_t) + p * sizeof(uint16_t);
                        if (param_off + sizeof(uint16_t) > current_size_) break;
                        std::memcpy(&type_idx, data + param_off, sizeof(uint16_t));
                        mi.parameters.push_back(get_type(type_idx));
                    }
                }
            }
            
            mi.descriptor = "(";
            for (const auto& param : mi.parameters) {
                mi.descriptor += param;
            }
            mi.descriptor += ")" + mi.return_type;
            
            mi.defining_class = get_type(methods_[method_idx].class_idx);
        }
        
        mi.is_constructor = (mi.name == "<init>");
        mi.is_static = (encoded_method.access_flags & 0x0008) != 0;
        mi.is_native = (encoded_method.access_flags & 0x0100) != 0;
        mi.is_abstract = (encoded_method.access_flags & 0x0400) != 0;
        mi.access_flags = encoded_method.access_flags;
        
        if (encoded_method.code_off != 0 && !mi.is_native && !mi.is_abstract) {
            // #835 Slice 2 (finding C): same authoritative-result law as
            // the direct-method loop above.
            if (!parse_code_item(data, encoded_method.code_off, mi)) {
                report.code_items_failed++;
                report.partial = true;
                mi.code_decode_failed = true;
                if (mi.code_error.empty())
                    mi.code_error = "code_item decode failed at offset 0x" +
                                    std::to_string(encoded_method.code_off);
                if (report.first_code_failure.empty()) {
                    report.first_code_failure =
                        info.name + "->" + mi.name + mi.descriptor +
                        " code_off=0x" + std::to_string(encoded_method.code_off) +
                        ": " + mi.code_error;
                }
                log("  CODE-ITEM FAILURE: " + report.first_code_failure);
            } else if (mi.tries_truncated) {
                report.code_items_recovered++;
                report.partial = true;
                if (report.first_code_failure.empty())
                    report.first_code_failure =
                        info.name + "->" + mi.name + mi.descriptor +
                        " tries[] beyond DEX bounds";
            }
        }
        
        info.virtual_methods.push_back(mi);
    }
    
    // #835 Slice 2 (finding C): a cut-short class-data list is a recorded
    // partial — the class's member list is incomplete.
    if (class_data_truncated) {
        report.classes_with_truncated_data++;
        report.partial = true;
        if (report.first_code_failure.empty())
            report.first_code_failure =
                info.name + ": class-data list truncated (malformed ULEB128 / incomplete encoded entry)";
    }
    return true;
}

std::string DexParser::read_dex_string(const uint8_t* data, uint32_t offset) {
    if (offset >= current_size_) {
        return "<out of bounds>";
    }

    // FIND-REUSE-001: ONE shared MUTF-8 primitive (src/dex/mutf8.h).
    // Previously this function inlined a second ULEB128 reader and treated
    // the utf16_size prefix as a BYTE count, truncating every non-ASCII
    // string and leaving 0xC0 0x80 (encoded NUL) undecoded.
    const auto r = miniandroid::dex::mutf8::decode_string_data(data, current_size_, offset);
    if (!r.stream_ok) {
        char off_hex[16];
        snprintf(off_hex, sizeof(off_hex), "%x", offset);
        log("  MUTF-8 WARNING: string@0x" + std::string(off_hex) +
            " stream-corrupt (declared_utf16=" + std::to_string(r.declared_units) +
            " decoded=" + std::to_string(r.decoded_units) + ")");
    }
    return r.utf8;
}

std::string DexParser::get_string(uint32_t index) const {
    if (index < strings_.size()) {
        return strings_[index];
    }
    return "<invalid string idx:" + std::to_string(index) + ">";
}

std::string DexParser::get_type(uint32_t index) const {
    if (index < types_.size()) {
        return types_[index];
    }
    return "<invalid type idx:" + std::to_string(index) + ">";
}

bool DexParser::parse_code_item(const uint8_t* data, uint32_t offset, MethodInfo& method) {
    // ====================================================================
    // EXP-031.6 DEBUG: Trace code_item extraction
    // ====================================================================
    log("  === EXP-031.6 CODE_ITEM @ offset=0x" + std::to_string(offset) + " for " + method.name + " ===");
    
    if (offset + sizeof(DexCodeItem) > current_size_) {
        log("  ERROR: code_item header extends beyond file (off=0x" + std::to_string(offset) + 
            ", need=0x" + std::to_string(sizeof(DexCodeItem)) + 
            ", have=0x" + std::to_string(current_size_) + ")");
        // #835 Slice 2 (finding C): the failure carries the exact reason;
        // the caller makes it authoritative on the method + the report.
        method.code_decode_failed = true;
        method.code_error =
            "code_item header extends beyond DEX (offset 0x" +
            std::to_string(offset) + ", need " +
            std::to_string(sizeof(DexCodeItem)) + " bytes, have " +
            std::to_string(current_size_) + ")";
        return false;
    }
    
    DexCodeItem code_item;
    std::memcpy(&code_item, data + offset, sizeof(DexCodeItem));
    
    method.code_offset = offset;
    // EXP-058: Store code_item header fields.
    method.registers_size = code_item.registers_size;
    method.ins_size = code_item.ins_size;
    method.outs_size = code_item.outs_size;
    
    log("  registers_size: " + std::to_string(code_item.registers_size));
    log("  ins_size: " + std::to_string(code_item.ins_size));
    log("  outs_size: " + std::to_string(code_item.outs_size));
    log("  tries_size: " + std::to_string(code_item.tries_size));
    log("  debug_info_off: 0x" + std::to_string(code_item.debug_info_off));
    log("  insns_size: " + std::to_string(code_item.insns_size) + " ← KEY FIELD!");
    
    // Copy bytecode instructions
    if (code_item.insns_size > 0 && 
        offset + sizeof(DexCodeItem) + code_item.insns_size * sizeof(uint16_t) <= current_size_) {
        
        method.bytecode.resize(code_item.insns_size);
        std::memcpy(method.bytecode.data(),
                   data + offset + sizeof(DexCodeItem),
                   code_item.insns_size * sizeof(uint16_t));
        
        log("  ✅ EXTRACTED " + std::to_string(code_item.insns_size) + " INSTRUCTIONS!");
        
        // Show first few opcodes
        std::string first_insns;
        size_t show_count = std::min((size_t)5, method.bytecode.size());
        for (size_t i = 0; i < show_count; i++) {
            char buf[16];
            snprintf(buf, sizeof(buf), "%04x ", method.bytecode[i]);
            first_insns += buf;
        }
        log("  First opcodes: " + first_insns);
        
    } else {
        if (code_item.insns_size == 0) {
            log("  insns_size = 0 (empty method body — legal: a concrete method may declare no instructions)");
        } else {
            log("  Instructions extend beyond file! insns_size=" + std::to_string(code_item.insns_size));
            // #835 Slice 2 (finding C): instructions that extend beyond
            // the DEX are an INVALID code item — the method cannot run as
            // declared. Never a silent success with an empty bytecode
            // vector.
            method.code_decode_failed = true;
            method.code_error =
                "instructions extend beyond DEX (insns_size=" +
                std::to_string(code_item.insns_size) + " units at code offset 0x" +
                std::to_string(offset) + ")";
            return false;
        }
    }

    // EXP-052: Capture the tries[] + encoded_catch_handler_list section.
    //
    // Per AOSP dalvik-format.html: when tries_size > 0, the bytes immediately
    // after insns[] are:
    //   padding (4 bytes if insns_size is odd)
    //   try_item[tries_size]  (each 8 bytes: u32 start_addr, u16 insn_count, u16 handler_off)
    //   encoded_catch_handler_list (variable length, ULEB128-encoded)
    //
    // We don't decode here — we keep the raw bytes in method.tries_data
    // and let the engine decode them on demand when a throw happens.
    // This adds at most a few hundred bytes per method that has try/catch.
    method.tries_size = code_item.tries_size;
    if (code_item.tries_size > 0) {
        // Compute the start of the tries[] array.
        // insns are 2 bytes each; if insns_size is odd, the tries[] array
        // is padded to 4-byte alignment.
        size_t insns_bytes = code_item.insns_size * sizeof(uint16_t);
        size_t padding = (insns_bytes % 4 != 0) ? (4 - insns_bytes % 4) : 0;
        size_t tries_start = offset + sizeof(DexCodeItem) + insns_bytes + padding;
        size_t tries_bytes = static_cast<size_t>(code_item.tries_size) * 8;
        // The encoded_catch_handler_list follows. We don't know its length
        // up-front, so we copy up to the end of the file (bounded by current_size_).
        // The engine will decode it lazily.
        if (tries_start + tries_bytes <= current_size_) {
            // Be generous: include up to 4 KB of catch-handler data.
            // Real methods rarely have more than a handful of handlers.
            size_t max_catch_data = 4096;
            size_t available = current_size_ - tries_start;
            size_t to_copy = std::min(available, tries_bytes + max_catch_data);
            method.tries_data.resize(to_copy);
            std::memcpy(method.tries_data.data(), data + tries_start, to_copy);
        } else {
            log("  tries[] extends beyond file — skipping tries capture");
            // #835 Slice 2 (finding C): the bytecode itself is valid; the
            // exception table is incomplete — a RECORDED recoverable loss.
            method.tries_truncated = true;
        }
    }

    return true;
}

void DexParser::log(const std::string& message) {
    if (verbose_) {
        std::cerr << "[DexParser] " << message << std::endl;
    }
}

// ClassInfo helper implementations
std::vector<MethodInfo> ClassInfo::all_methods() const {
    std::vector<MethodInfo> all;
    all.insert(all.end(), direct_methods.begin(), direct_methods.end());
    all.insert(all.end(), virtual_methods.begin(), virtual_methods.end());
    return all;
}

std::vector<MethodInfo> ClassInfo::get_method(const std::string& name) const {
    std::vector<MethodInfo> results;
    
    for (const auto& m : direct_methods) {
        if (m.name == name) results.push_back(m);
    }
    for (const auto& m : virtual_methods) {
        if (m.name == name) results.push_back(m);
    }
    
    return results;
}

std::optional<MethodInfo> ClassInfo::get_constructor() const {
    for (const auto& m : direct_methods) {
        if (m.name == "<init>") {
            return m;
        }
    }
    return std::nullopt;
}

} // namespace dex
} // namespace miniandroid
