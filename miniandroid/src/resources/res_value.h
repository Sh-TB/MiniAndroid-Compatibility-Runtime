/*
 * res_value.h — the Android resource VALUE MODEL, extracted byte-verbatim
 * from arsc_parser.h (S16, issue #767: the resource-cluster fan-out
 * decomposition). This header owns: the chunk constants, DataType, DimUnit,
 * ResValue, and the shared complex-dimension decoder declaration.
 *
 * Self-contained by design: NO dependency on res_config.h or res_id.h —
 * consumers of the resolved-value model stop rebuilding when the
 * configuration or id models change. arsc_parser.h re-exports this whole
 * surface for historical consumers (compatibility law).
 */

#ifndef MINIANDROID_RES_VALUE_H
#define MINIANDROID_RES_VALUE_H

#include <cstdint>
#include <cstring>
#include <string>
#include <set>
#include <vector>
#include <map>
#include <unordered_map>
#include <optional>
#include <sstream>
#include <algorithm>

namespace miniandroid {
namespace resources {

// ---------------------------------------------------------------------------
// Android resource constants (from AOSP ResourceTypes.h)
// ---------------------------------------------------------------------------
static constexpr uint16_t RES_STRING_POOL_TYPE      = 0x0001;
static constexpr uint16_t RES_TABLE_TYPE            = 0x0002;
static constexpr uint16_t RES_XML_START_ELEMENT     = 0x0102;
static constexpr uint16_t RES_XML_END_ELEMENT       = 0x0103;
static constexpr uint16_t RES_XML_RESOURCE_MAP      = 0x0180;
static constexpr uint16_t RES_TABLE_PACKAGE_TYPE    = 0x0200;
// C9-15 (CODER 9): AOSP ResourceTypes.h — RES_TABLE_LIBRARY_TYPE. Sibling of
// the package chunks under the root table; declares {packageId, packageName}
// pairs the table's DYNAMIC_REFERENCE values refer to.
static constexpr uint16_t RES_TABLE_LIBRARY_TYPE    = 0x0203;
static constexpr uint16_t RES_TABLE_TYPE_TYPE       = 0x0201;
static constexpr uint16_t RES_TABLE_TYPE_SPEC_TYPE  = 0x0202;

static constexpr uint32_t RES_STRING_POOL_UTF8_FLAG = 1u << 8;
static constexpr uint32_t NO_ENTRY                  = 0xFFFFFFFFu;

// Res_value dataType
enum class DataType : uint8_t {
    NULL_ = 0x00, REFERENCE = 0x01, ATTRIBUTE = 0x02, STRING = 0x03,
    FLOAT = 0x04, DIMENSION = 0x05, FRACTION = 0x06,
    INT_DEC = 0x10, INT_HEX = 0x11, INT_BOOLEAN = 0x12,
    COLOR_ARGB8 = 0x1C, COLOR_RGB8 = 0x1D, COLOR_ARGB4 = 0x1E, COLOR_RGB4 = 0x1F,
    DYNAMIC_REFERENCE = 0x07,
};

// ResTable_entry flags (AOSP ResourceTypes.h main — ResTable_entry::enum).
// S127 R-NEW-423: PUBLIC is 0x0002 (was mislabeled WEAK at 0x0002),
// WEAK is 0x0004, COMPACT (0x0008) marks the 8-byte ResTable_entry::Compact
// {u16 key, u16 flags(high8 = Res_value dataType, low8 = these flags),
//  u32 inline data} — the modern aapt2 encoding for simple entries.
static constexpr uint16_t ENTRY_FLAG_COMPLEX = 0x0001;
static constexpr uint16_t ENTRY_FLAG_PUBLIC  = 0x0002;
static constexpr uint16_t ENTRY_FLAG_WEAK    = 0x0004;
static constexpr uint16_t ENTRY_FLAG_COMPACT = 0x0008;
// ResTable_type flags
static constexpr uint8_t  TYPE_FLAG_SPARSE   = 0x01;

// Dimension units (Res_value.dataType == DIMENSION, data = COMPLEX_MANTISSA|unit<<4)
enum DimUnit : uint8_t { DIM_PX = 0, DIM_DIP = 1, DIM_SP = 2, DIM_PT = 3, DIM_IN = 4, DIM_MM = 5 };

struct ResValue {
    DataType  type = DataType::NULL_;
    uint32_t  data = 0;          // raw data word
    std::string string_value;    // resolved for STRING
    // For DIMENSION: decoded
    float     dim_value = 0.0f;
    uint8_t   dim_unit = DIM_PX;
    // For REFERENCE: target resource id
    uint32_t  ref_id = 0;

    bool is_reference() const { return type == DataType::REFERENCE || type == DataType::ATTRIBUTE || type == DataType::DYNAMIC_REFERENCE; }
    bool is_string()    const { return type == DataType::STRING; }
    bool is_color()     const {
        switch (type) {
            case DataType::COLOR_ARGB8: case DataType::COLOR_RGB8:
            case DataType::COLOR_ARGB4: case DataType::COLOR_RGB4: return true;
            default: return false;
        }
    }
    bool is_dimension() const { return type == DataType::DIMENSION; }
    bool is_fraction()  const { return type == DataType::FRACTION; }
    bool is_bool()      const { return type == DataType::INT_BOOLEAN; }
    bool is_int()       const { return type == DataType::INT_DEC || type == DataType::INT_HEX; }
    bool is_null()      const { return type == DataType::NULL_; }
};

} // namespace resources
} // namespace miniandroid

// shared complex-dimension decoder (defined in arsc_parser.cpp)
namespace miniandroid { namespace resources { float complex_to_float(uint32_t data); } }

#endif // MINIANDROID_RES_VALUE_H
