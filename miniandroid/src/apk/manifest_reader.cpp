/*
 * MiniAndroid Runtime v0.1 - Manifest Reader Implementation
 * EXP-001: HelloWorld Loader
 */

#include "manifest_reader.h"
#include "resources/string_pool.h"  // FIND-REUSE-004: the ONE ResStringPool decoder
#include "resources/arsc_parser.h"  // S75 A7: label/icon resolve through ARSC (-Isrc)
#include <sstream>
#include <iomanip>
                                    // (this reader previously walked entries
                                    //  sequentially with null-terminator skips;
                                    //  the canonical uses the offsets table
                                    //  like AOSP androidfw ResStringPool)

#include <cstring>
#include <cstdio>      // snprintf (used by parse_header)
#include <iostream>
#include <algorithm>

namespace miniandroid {
namespace apk {

// AXML magic number
constexpr uint32_t AXML_MAGIC = 0x00080003;

// String pool flags
constexpr uint32_t STRING_POOL_UTF8_FLAG = 0x00000100;

// CODER7 WAVE-12: the android:foregroundServiceType NAME → BITMASK map
// (AOSP ServiceInfo.java constants, android-14: dataSync 1, mediaPlayback 2,
// phoneCall 4, location 8, connectedDevice 16, mediaProjection 32, camera 64,
// microphone 128, health 256, remoteMessaging 512, systemExempted 1024,
// shortService 2048, specialUse 1<<30). Used only for the uncompiled
// string form; aapt2 output arrives pre-ORed as an INT attribute.
static int parse_fgs_type_names(const std::string& spec) {
    int bits = 0;
    size_t pos = 0;
    while (pos < spec.size()) {
        size_t bar = spec.find('|', pos);
        std::string one = (bar == std::string::npos)
                              ? spec.substr(pos)
                              : spec.substr(pos, bar - pos);
        if (one == "dataSync") bits |= 1;
        else if (one == "mediaPlayback") bits |= 2;
        else if (one == "phoneCall") bits |= 4;
        else if (one == "location") bits |= 8;
        else if (one == "connectedDevice") bits |= 16;
        else if (one == "mediaProjection") bits |= 32;
        else if (one == "camera") bits |= 64;
        else if (one == "microphone") bits |= 128;
        else if (one == "health") bits |= 256;
        else if (one == "remoteMessaging") bits |= 512;
        else if (one == "systemExempted") bits |= 1024;
        else if (one == "shortService") bits |= 2048;
        else if (one == "specialUse") bits |= (1 << 30);
        // unknown names contribute nothing (the AOSP AttrUtils law —
        // an unresolvable name is skipped, never fatal).
        if (bar == std::string::npos) break;
        pos = bar + 1;
    }
    return bits;
}

ManifestReader::ManifestReader() : depth_(0), verbose_(false) {
}

ManifestReader::~ManifestReader() {
}

ManifestInfo ManifestReader::parse(const std::vector<uint8_t>& data) {
    result_ = ManifestInfo();
    strings_.clear();
    resource_ids_.clear();
    namespace_stack_.clear();
    depth_ = 0;
    in_activity_ = false;
    // #835 Slice 1 continuation: per-parse reset of the recoverable-loss
    // flags (a reader instance may be reused across manifests).
    attributes_truncated_ = false;
    attributes_lost_elements_ = 0;
    resource_map_failed_ = false;
    declared_size_overrun_ = false;
    declared_size_ = 0;
    
    if (data.empty()) {
        result_.error_message = "Empty manifest data";
        result_.parse_success = false;
        return result_;
    }
    
    const uint8_t* ptr = data.data();
    size_t size = data.size();
    
    // Check if this is plain XML (not binary AXML)
    // Plain XML starts with '<?' or '<', while AXML starts with 0x00080003
    bool is_plain_xml = false;
    if (size >= 2 && (ptr[0] == '<')) {
        is_plain_xml = true;
        log("Detected plain XML format");
    } else if (size >= 4) {
        uint32_t magic = *reinterpret_cast<const uint32_t*>(ptr);
        if (magic != AXML_MAGIC) {
            // Not AXML magic - check if it looks like text
            if (ptr[0] == '<' || (size >= 5 && strncmp(reinterpret_cast<const char*>(ptr), "<?xml", 5) == 0)) {
                is_plain_xml = true;
                log("Detected plain XML format (fallback)");
            }
        }
    }
    
    // Parse plain XML if detected
    if (is_plain_xml) {
        return parse_plain_xml(data);
    }
    
    // Otherwise parse as binary AXML
    if (size < sizeof(AxmlHeader)) {
        result_.error_message = "Data too small for AXML header";
        result_.parse_success = false;
        return result_;
    }
    
    // Parse main header
    if (!parse_header(ptr, size)) {
        result_.parse_success = false;
        return result_;
    }
    
    // EXP-037 PHASE A Week 3 (BLOCKER-006 FIX):
    // The outer AXML file header (RES_XML_TYPE) is exactly 8 bytes:
    //   uint16_t type         = 0x0003
    //   uint16_t header_size  = 0x0008
    //   uint32_t size         = file_size
    // Inner chunks (STRING_POOL, RESOURCE_MAP, START_NAMESPACE, etc.) begin
    // at offset 8. The previous code used `sizeof(AxmlHeader)` (= 12) which
    // skipped 4 bytes into the middle of the STRING_POOL chunk header,
    // corrupting all subsequent chunk parsing.
    size_t offset = 8;  // was: sizeof(AxmlHeader) — wrong, that's 12 bytes

    // #835 Slice 1 continuation (finding C — header/chunk boundary law):
    // the outer header declares the document size; the chunk stream lives
    // INSIDE that extent (AOSP ResXMLTree iterates within header.size).
    //   declared > actual → the document is truncated (recorded; the
    //                        usable extent is the actual byte count)
    //   declared < actual → trailing bytes beyond the document extent are
    //                        anomalous (recorded; never parsed as chunks)
    size_t extent = size;
    if (declared_size_ > size) {
        declared_size_overrun_ = true;
        log("AXML declared size " + std::to_string(declared_size_) +
            " exceeds the actual " + std::to_string(size) +
            " bytes — document truncated");
    } else if (declared_size_ < size) {
        extent = declared_size_;
        log("AXML: " + std::to_string(size - extent) +
            " trailing byte(s) beyond the declared document size " +
            std::to_string(declared_size_) +
            " — excluded from the chunk stream");
    }
    
    // #835 Slice 1 (finding A): structural-decode accounting. The loop
    // used to break on malformed chunks and STILL finish with an
    // unconditional parse_success=true — a truncated or garbled manifest
    // could never fail, and every downstream gate inherited the lie.
    // New law:
    //   - string pool undecodable AND no strings survived  → hard FAIL
    //   - zero START_ELEMENTs decoded (any reason)          → hard FAIL
    //   - elements decoded but the chunk stream truncated   → PARTIAL
    //   - everything else                                    → clean success
    bool pool_failed = false;
    bool chunk_stream_truncated = false;
    size_t elements_decoded = 0;
    
    while (offset < extent) {
        if (offset + sizeof(AxmlChunkHeader) > extent) {
            log("Trailing bytes at offset " + std::to_string(offset) +
                " cannot form a chunk header");
            chunk_stream_truncated = true;
            break;
        }
        
        const AxmlChunkHeader* chunk = reinterpret_cast<const AxmlChunkHeader*>(ptr + offset);
        
        // EXP-038 DEBUG: log every chunk's type and size (not just elements)
        {
            std::string type_name = "type=0x" + int_to_hex(chunk->type);
            switch (static_cast<AxmlToken>(chunk->type)) {
                case AxmlToken::RES_XML_TYPE: type_name = "RES_XML_TYPE"; break;
                case AxmlToken::STRING_POOL: type_name = "STRING_POOL"; break;
                case AxmlToken::RESOURCE_MAP: type_name = "RESOURCE_MAP"; break;
                case AxmlToken::START_NAMESPACE: type_name = "START_NS"; break;
                case AxmlToken::END_NAMESPACE: type_name = "END_NS"; break;
                case AxmlToken::START_ELEMENT: type_name = "START_ELEM"; break;
                case AxmlToken::END_ELEMENT: type_name = "END_ELEM"; break;
                case AxmlToken::CDATA: type_name = "CDATA"; break;
                default: break;
            }
            // Only log around the LaunchActivity area (offset 43000-49000)
            if (offset >= 43000 && offset <= 49000) {
                std::string elem_name;
                if (static_cast<AxmlToken>(chunk->type) == AxmlToken::START_ELEMENT) {
                    const AxmlStartElement* se = reinterpret_cast<const AxmlStartElement*>(ptr + offset);
                    elem_name = " elem=" + get_string(se->name_index);
                }
                log("CHUNK @ " + std::to_string(offset) + ": " + type_name +
                    " hs=" + std::to_string(chunk->header_size) +
                    " size=" + std::to_string(chunk->size) + elem_name);
            }
        }
        
        if (chunk->size < sizeof(AxmlChunkHeader) || offset + chunk->size > extent) {
            log("Invalid chunk size at offset " + std::to_string(offset) +
                " (type=0x" + int_to_hex(chunk->type) + " size=" + std::to_string(chunk->size) + ")");
            chunk_stream_truncated = true;
            break;
        }
        
        // EXP-037 PHASE A Week 3 (BLOCKER-006 FIX):
        // Real AXML chunk types per AOSP ResourceTypes.h:
        switch (static_cast<AxmlToken>(chunk->type)) {
            case AxmlToken::RES_XML_TYPE:
                // Outer wrapper — already consumed at offset 0, should not appear again
                log("Unexpected nested RES_XML_TYPE at offset " + std::to_string(offset));
                break;
                
            case AxmlToken::STRING_POOL:
                if (!parse_string_pool(ptr + offset, chunk->size)) {
                    log("Failed to parse string pool at offset " + std::to_string(offset));
                    pool_failed = true;
                }
                break;
                
            case AxmlToken::RESOURCE_MAP:
                // #835 Slice 1 continuation (finding B): a failed
                // RESOURCE_MAP sub-parser is a RECORDED recoverable loss —
                // the attribute-name→resid mapping is degraded and the
                // verdict must say PARTIAL. Never silently ignored.
                if (!parse_resource_ids(ptr + offset, chunk->size)) {
                    resource_map_failed_ = true;
                    log("RESOURCE_MAP decode failed at offset " +
                        std::to_string(offset) + " — recorded as PARTIAL loss");
                }
                break;
                
            case AxmlToken::START_NAMESPACE:
            case AxmlToken::END_NAMESPACE:
            case AxmlToken::START_ELEMENT:
            case AxmlToken::END_ELEMENT:
            case AxmlToken::CDATA:
                if (parse_element(ptr, size, offset)) {
                    if (static_cast<AxmlToken>(chunk->type) == AxmlToken::START_ELEMENT)
                        elements_decoded++;
                } else {
                    // #835 Slice 1 (finding A): structural bail inside the
                    // element stream — the parse result must say so.
                    log("Element chunk decode failed at offset " +
                        std::to_string(offset));
                    chunk_stream_truncated = true;
                }
                break;
                
            default:
                log("Unknown AXML chunk type 0x" + int_to_hex(chunk->type) +
                    " at offset " + std::to_string(offset));
                break;
        }
        
        offset += chunk->size;
    }
    
    // #835 Slice 1 (finding A): the honest binary-AXML verdict. The old
    // code fell through to an unconditional parse_success=true here.
    if (pool_failed && strings_.empty()) {
        result_.parse_success = false;
        result_.error_message =
            "AXML string pool undecodable - no element name can resolve";
        log(result_.error_message);
        return result_;
    }
    if (elements_decoded == 0) {
        result_.parse_success = false;
        result_.error_message = chunk_stream_truncated
            ? "AXML truncated before any element was decoded"
            : "AXML contained no start elements";
        log(result_.error_message);
        return result_;
    }
    result_.parse_success = true;
    // #835 Slice 1 continuation: every recoverable loss escalates the
    // verdict to PARTIAL with its exact reason — a clean DECODED now
    // requires the WHOLE document to have decoded lawfully.
    const size_t trailing_beyond_declared =
        (extent < size) ? (size - extent) : 0;
    std::string first_loss;
    int loss_count = 0;
    auto note_loss = [&](const std::string& reason) {
        loss_count++;
        if (first_loss.empty()) first_loss = reason;
        log("PARTIAL loss: " + reason);
    };
    if (chunk_stream_truncated)
        note_loss("AXML element stream truncated after " +
                  std::to_string(elements_decoded) + " element(s) at offset " +
                  std::to_string(offset));
    if (declared_size_overrun_)
        note_loss("AXML declared size " + std::to_string(declared_size_) +
                  " exceeds the actual " + std::to_string(size) + " bytes");
    if (trailing_beyond_declared > 0)
        note_loss(std::to_string(trailing_beyond_declared) +
                  " trailing byte(s) beyond the declared document size " +
                  std::to_string(declared_size_));
    if (attributes_truncated_)
        note_loss("attribute array truncated/invalid on " +
                  std::to_string(attributes_lost_elements_) + " element(s)");
    if (resource_map_failed_)
        note_loss("RESOURCE_MAP chunk failed to decode");
    if (loss_count > 0) {
        result_.partial = true;
        result_.recoverable_warnings += loss_count;
        result_.error_message =
            first_loss + (loss_count > 1
                ? " (+" + std::to_string(loss_count - 1) + " more loss(es))"
                : "") + " - decode is PARTIAL";
        log(result_.error_message);
    }
    log("Manifest parsing complete. Package: " + result_.package_name);
    
    return result_;
}

bool ManifestReader::parse_header(const uint8_t* data, size_t size) {
    // EXP-037 PHASE A Week 3 (BLOCKER-006 FIX):
    // The real AXML file header is just 8 bytes:
    //   uint16_t type        = 0x0003 (RES_XML_TYPE)
    //   uint16_t header_size = 0x0008
    //   uint32_t size        = file_size
    //
    // The previous code read this as AxmlHeader{magic(4), header(8)} = 12 bytes,
    // where `magic` happened to be (header_size<<16)|type = 0x00080003. The
    // magic check therefore worked by accident. BUT the subsequent check
    // `header.header.type != START_DOCUMENT (0x0000)` read bytes 4-5, which
    // are actually the LOW 16 BITS of the file size — for any AXML file
    // larger than 64KB, this would coincidentally match 0x0000; for any file
    // smaller than 64KB it would be the size value itself. For our 2056-byte
    // test APK, bytes 4-5 are `0x08 0x08` = 0x0808, which doesn't match 0x0000,
    // so EVERY real AXML file was rejected with "Invalid AXML header type".
    //
    // Fix: validate only the magic (which encodes both type=0x0003 and
    // header_size=0x0008). Don't validate the type field separately, since
    // there is no separate type field at byte 4 — byte 4 is the start of the
    // size field.
    if (size < 8) {
        result_.error_message = "Data too small for AXML header (need 8 bytes)";
        log(result_.error_message);
        return false;
    }

    const AxmlHeader* header = reinterpret_cast<const AxmlHeader*>(data);

    // magic = (header_size << 16) | type = (0x0008 << 16) | 0x0003 = 0x00080003
    if (header->magic != AXML_MAGIC) {
        // Bytes 0-3 don't match the RES_XML_TYPE + header_size=8 pattern.
        // This is not a valid AXML file.
        char hex[16];
        snprintf(hex, sizeof(hex), "%08x", header->magic);
        result_.error_message = "Invalid AXML magic number: got 0x" + std::string(hex) +
                               ", expected 0x00080003 (RES_XML_TYPE + header_size=8)";
        log(result_.error_message);
        return false;
    }

    // The file size encoded at offset 4 should match the actual data size.
    // (#835 correction of a latent struct/file mismatch: AxmlHeader places
    // header.size at STRUCT offset 8, but the AXML file layout puts the
    // document size at FILE bytes 4-7 — the struct field read file bytes
    // 8-11, i.e. the first inner chunk's type+header_size, e.g.
    // 0x001C0001 for a string-pool-first document. The old code only
    // LOGGED the mismatch, so the garbage read went unnoticed; the extent
    // law makes it authoritative, so it must read the real field.)
    uint32_t declared_size;
    std::memcpy(&declared_size, data + 4, sizeof(uint32_t));
    declared_size_ = declared_size;  // #835: the extent law in parse()
    if (declared_size != size) {
        log("AXML header size mismatch: declared=" + std::to_string(declared_size) +
            ", actual=" + std::to_string(size) + " (continuing anyway)");
    }

    log("AXML header valid, RES_XML_TYPE outer wrapper, document size: " +
        std::to_string(declared_size));
    return true;
}

bool ManifestReader::parse_string_pool(const uint8_t* chunk, size_t size) {
    // FIND-REUSE-004: the parse itself lives ONCE in ResStringPool
    // (resources/string_pool.cpp) — shared with the ARSC pools and the
    // AXML pool. The deleted local copy walked entries SEQUENTIALLY with
    // null-terminator skips; AOSP androidfw ResStringPool (and the
    // canonical) index entries through the offsets table instead, which
    // also removes the BLOCKER-006 alignment class of bugs entirely.
    miniandroid::resources::ResStringPool pool;
    size_t consumed = 0;
    std::string err;
    if (!pool.parse(chunk, size, consumed, &err)) {
        log("String pool parse failed: " + err);
        return false;
    }
    log("String pool: " + std::to_string(pool.count()) + " strings, UTF8=" +
        (pool.utf8_pool ? "true" : "false"));
    strings_ = std::move(pool.strings);
    log("Parsed " + std::to_string(strings_.size()) + " strings from pool");
    return true;
}

bool ManifestReader::parse_resource_ids(const uint8_t* chunk, size_t size) {
    if (size < sizeof(AxmlResourceIdsHeader)) {
        return false;
    }
    
    const AxmlResourceIdsHeader* res_header = reinterpret_cast<const AxmlResourceIdsHeader*>(chunk);
    (void)res_header;  // T9-M11: layout-documenting cast, value unused
    
    // #835 Slice 1 continuation (finding B): the id array is u32-aligned;
    // a payload that is not 4-byte whole carries a TRUNCATED final id —
    // a real mapping loss, reported to the caller (verdict: PARTIAL).
    if ((size - sizeof(AxmlResourceIdsHeader)) % sizeof(uint32_t) != 0) {
        log("RESOURCE_MAP chunk carries a truncated id array (size " +
            std::to_string(size) + " is not 8+4k)");
        return false;
    }
    size_t id_count = (size - sizeof(AxmlResourceIdsHeader)) / sizeof(uint32_t);
    resource_ids_.resize(id_count);
    
    std::memcpy(resource_ids_.data(), chunk + sizeof(AxmlResourceIdsHeader), 
                id_count * sizeof(uint32_t));
    
    log("Parsed " + std::to_string(id_count) + " resource IDs");
    return true;
}

bool ManifestReader::parse_element(const uint8_t* data, size_t size, size_t& offset) {
    if (offset + sizeof(AxmlChunkHeader) > size) {
        return false;
    }
    
    const AxmlChunkHeader* chunk = reinterpret_cast<const AxmlChunkHeader*>(data + offset);
    AxmlToken token_type = static_cast<AxmlToken>(chunk->type);
    
    switch (token_type) {
        case AxmlToken::START_NAMESPACE: {
            if (offset + sizeof(AxmlStartNamespace) > size) return false;
            // #835 Slice 1 continuation (finding C): the node payload must
            // fit inside its OWN chunk — an undersized chunk previously
            // read body bytes out of the NEXT chunk's header.
            if (chunk->size < sizeof(AxmlStartNamespace)) {
                log("START_NAMESPACE chunk too small at offset " +
                    std::to_string(offset) + " (size=" +
                    std::to_string(chunk->size) + ", need " +
                    std::to_string(sizeof(AxmlStartNamespace)) + ")");
                return false;
            }
            
            const AxmlStartNamespace* ns = reinterpret_cast<const AxmlStartNamespace*>(data + offset);
            std::string prefix = get_string(ns->prefix_index);
            std::string uri = get_string(ns->uri_index);
            
            push_namespace(prefix, uri);
            log("NS Start: " + prefix + " = " + uri);
            break;
        }
        
        case AxmlToken::END_NAMESPACE: {
            if (offset + sizeof(AxmlEndNamespace) > size) return false;
            // #835 Slice 1 continuation (finding C): same chunk-payload law.
            if (chunk->size < sizeof(AxmlEndNamespace)) {
                log("END_NAMESPACE chunk too small at offset " +
                    std::to_string(offset) + " (size=" +
                    std::to_string(chunk->size) + ")");
                return false;
            }
            
            const AxmlEndNamespace* ns = reinterpret_cast<const AxmlEndNamespace*>(data + offset);
            std::string prefix = get_string(ns->prefix_index);
            
            pop_namespace();
            log("NS End: " + prefix);
            break;
        }
        
        case AxmlToken::START_ELEMENT: {
            if (offset + sizeof(AxmlStartElement) > size) return false;
            
            const AxmlStartElement* elem = reinterpret_cast<const AxmlStartElement*>(data + offset);
            
            std::string ns = resolve_namespace(elem->namespace_index);
            std::string name = get_string(elem->name_index);
            
            // EXP-038 DEBUG: log EVERY START_ELEMENT's offset and name
            if (offset >= 48000 && offset <= 49000) {
                log("  parse_element START_ELEM @ " + std::to_string(offset) +
                    ": name_idx=" + std::to_string(elem->name_index) +
                    " name='" + name + "'" +
                    " header_size=" + std::to_string(chunk->header_size) +
                    " attr_start=" + std::to_string(elem->attribute_start) +
                    " attr_count=" + std::to_string(elem->attribute_count));
            }
            
            // EXP-037 PHASE A Week 3 (BLOCKER-006 FIX):
            // The previous code computed the attribute offset as
            //   offset + sizeof(AxmlStartElement) + attr_count * sizeof(uint32_t)
            // which was wrong on TWO counts:
            //   1. sizeof(AxmlStartElement) was 24 in the old struct (no
            //      lineNumber/comment/attrStart/attrSize/styleIndex fields),
            //      so it skipped too few bytes.
            //   2. The "+attr_count*4" was meant to skip a per-element
            //      resource-id array, but AXML stores resource IDs in a
            //      separate RESOURCE_MAP chunk at the start of the file,
            //      not inline before each element's attributes.
            //
            // Per AOSP ResourceTypes.h, the correct attribute offset is:
            //   chunk_start + chunk_header.header_size + attrExt.attributeStart
            // where chunk_header.header_size is the size of ResXMLTree_node
            // (= 16 for AAPT2: chunk_header(8) + lineNumber(4) + comment(4))
            // and attributeStart is the offset from the end of the header
            // to where attributes begin (typically = size of attrExt body
            // fields = 4+4+2+2+2+2+2+2 = 20 bytes).
            //
            // For the cachecleanerwidget APK manifest:
            //   chunk_header.header_size = 16
            //   attributeStart = 20
            //   → attrs start at offset 16+20 = 36 from chunk start
            //   → 7 attributes × 20 bytes each = 140 bytes
            //   → total chunk size = 36 + 140 = 176 ✓ matches chunk.size
            size_t attr_array_offset = offset + chunk->header_size + elem->attribute_start;
            size_t attr_array_end = offset + chunk->size;

            // #835 Slice 1 continuation (finding A — the attribute
            // boundary law): the declared attribute array must fit inside
            // the chunk: header_size >= 16 (ResXMLTree_node), stride
            // (attribute_size) >= sizeof(ResXMLTree_attribute)=20 when
            // attributes are declared, and the array must start inside
            // the chunk. A violated law previously produced a silently
            // EMPTY or PARTIAL attribute list on a "successful" element
            // decode — the element is still processed (recoverable) but
            // the loss is RECORDED and the verdict escalates to PARTIAL.
            if (chunk->header_size < 16) {
                log("START_ELEMENT header_size " +
                    std::to_string(chunk->header_size) + " < 16 at offset " +
                    std::to_string(offset) + " — structurally invalid node");
                return false;
            }
            if (elem->attribute_count > 0 &&
                elem->attribute_size < sizeof(AxmlAttribute)) {
                log("attribute_size " + std::to_string(elem->attribute_size) +
                    " < sizeof(ResXMLTree_attribute)=20 at offset " +
                    std::to_string(offset) + " — attribute array law violated");
                attributes_truncated_ = true;
                attributes_lost_elements_++;
                process_start_element(ns, name, {});
                depth_++;
                break;
            }
            if (elem->attribute_count > 0 && attr_array_offset > attr_array_end) {
                log("attribute_start " + std::to_string(elem->attribute_start) +
                    " points outside the node at offset " +
                    std::to_string(offset) + " (array start " +
                    std::to_string(attr_array_offset) + " > chunk end " +
                    std::to_string(attr_array_end) + ")");
                attributes_truncated_ = true;
                attributes_lost_elements_++;
                process_start_element(ns, name, {});
                depth_++;
                break;
            }
            
            // EXP-038 DEBUG: print the offset calculation for category elements
            if (name == "category") {
                log("  CATEGORY parse_element: offset=" + std::to_string(offset) +
                    " header_size=" + std::to_string(chunk->header_size) +
                    " attr_start=" + std::to_string(elem->attribute_start) +
                    " attr_array_offset=" + std::to_string(attr_array_offset) +
                    " attr_count=" + std::to_string(elem->attribute_count));
                // Also print raw bytes at attr_array_offset
                if (attr_array_offset + 20 <= size) {
                    std::string hex;
                    char buf[4];
                    for (int b = 0; b < 20; b++) {
                        snprintf(buf, sizeof(buf), "%02x", data[attr_array_offset + b]);
                        hex += buf;
                    }
                    log("  CATEGORY raw bytes at " + std::to_string(attr_array_offset) + ": " + hex);
                }
            }
            
            std::vector<AxmlAttribute> attrs;
            attrs.reserve(elem->attribute_count);
            
            // #835 Slice 1 continuation (finding A): walk with the DECLARED
            // stride (attribute_size — AOSP ResXMLTree_attrExt semantics;
            // 20 in every aapt2 file, larger strides are legal padding).
            // A truncated array is a RECORDED recoverable loss on this
            // element — never a clean decode of the declared attribute set.
            const uint16_t attr_stride = elem->attribute_size;
            const uint8_t* attr_ptr = data + attr_array_offset;
            for (uint16_t i = 0; i < elem->attribute_count; i++) {
                if (attr_ptr + sizeof(AxmlAttribute) > data + attr_array_end) {
                    log("Attribute " + std::to_string(i) + "/" +
                        std::to_string(elem->attribute_count) +
                        " extends beyond chunk at offset " +
                        std::to_string(offset) + " — element decoded PARTIAL");
                    attributes_truncated_ = true;
                    attributes_lost_elements_++;
                    break;
                }
                AxmlAttribute attr;
                std::memcpy(&attr, attr_ptr, sizeof(AxmlAttribute));
                attrs.push_back(attr);
                attr_ptr += attr_stride;
            }
            
            process_start_element(ns, name, attrs);
            depth_++;
            break;
        }
        
        case AxmlToken::END_ELEMENT: {
            if (offset + sizeof(AxmlEndElement) > size) return false;
            // #835 Slice 1 continuation (finding C): same chunk-payload law.
            if (chunk->size < sizeof(AxmlEndElement)) {
                log("END_ELEMENT chunk too small at offset " +
                    std::to_string(offset) + " (size=" +
                    std::to_string(chunk->size) + ")");
                return false;
            }
            
            const AxmlEndElement* elem = reinterpret_cast<const AxmlEndElement*>(data + offset);
            
            std::string ns = resolve_namespace(elem->namespace_index);
            std::string name = get_string(elem->name_index);

            process_end_element(ns, name);
            // AUDIT-M6 (2026-11-23): an END before any START drove depth_
            // negative and std::string(depth_ * 2, ' ') blew up to
            // std::length_error → terminate in the manifest pipeline.
            if (depth_ > 0) depth_--;
            break;
        }
        
        case AxmlToken::CDATA: {
            // CDATA section - skip for now
            // #835 Slice 1 continuation (finding C): the CDATA body is
            // lineNumber(4)+comment(4)+data(4)+typedValue(8) = 24 bytes;
            // the chunk must carry at least that much.
            if (chunk->size < 24) {
                log("CDATA chunk too small at offset " +
                    std::to_string(offset) + " (size=" +
                    std::to_string(chunk->size) + ", need 24)");
                return false;
            }
            log("CDATA section found");
            break;
        }
        
        default:
            log("Unknown token type: " + std::to_string(chunk->type));
            break;
    }
    
    return true;
}

std::string ManifestReader::get_string(size_t index) const {
    if (index < strings_.size()) {
        return strings_[index];
    }
    return "";  // Empty string for invalid index
}


void ManifestReader::push_namespace(const std::string& prefix, const std::string& uri) {
    if (namespace_stack_.empty()) {
        namespace_stack_.push_back({{prefix, uri}});
    } else {
        namespace_stack_.back()[prefix] = uri;
        namespace_stack_.push_back(namespace_stack_.back());
    }
}

void ManifestReader::pop_namespace() {
    if (!namespace_stack_.empty()) {
        namespace_stack_.pop_back();
    }
}

std::string ManifestReader::resolve_namespace(uint32_t ns_index) const {
    if (ns_index == 0xFFFFFFFF) {
        return "";  // No namespace
    }
    return get_string(ns_index);
}

void ManifestReader::process_start_element(const std::string& ns, const std::string& name,
                                           const std::vector<AxmlAttribute>& attrs) {
    std::string full_path = std::string(depth_ * 2, ' ') + (ns.empty() ? "" : ns + ":") + name;
    log("Element: " + full_path);

    // EXP-038 DEBUG: Always log category processing state
    if (name == "category") {
        std::string cat_val = get_attribute_value(attrs, "name");
        log("  CATEGORY process_start_element: in_activity_=" + std::string(in_activity_ ? "true" : "false") +
            " attrs.size()=" + std::to_string(attrs.size()) +
            " value='" + cat_val + "'");
    }
    
    // Handle manifest element
    if (name == "manifest") {
        result_.package_name = get_attribute_value(attrs, "package");
        result_.version_name = get_attribute_value(attrs, "versionName");
        result_.version_code = get_attribute_int(attrs, "versionCode");
        result_.has_application = true;
        log("Package: " + result_.package_name);
    }
    
    // Handle uses-sdk element
    if (name == "uses-sdk") {
        result_.min_sdk_version = get_attribute_value(attrs, "minSdkVersion");
        result_.target_sdk_version = get_attribute_value(attrs, "targetSdkVersion");
        log("SDK: min=" + result_.min_sdk_version + ", target=" + result_.target_sdk_version);
    }
    
    // Handle application element
    if (name == "application") {
        result_.application_label = get_attribute_value(attrs, "label");
        // ── CODER7 WAVE-9 (AOSP android:enabled on <application>):
        // false disables EVERY component in the application. Same attr
        // shape law as the component-level enabled (INT_BOOLEAN 0x12 or
        // string "true"/"false"); absent ⇒ AOSP default true.
        for (const auto& a : attrs) {
            if (get_string(a.name_index) == "enabled") {
                if ((a.value_data_type & 0xFF) == 0x12)
                    result_.application_enabled = a.value_data != 0;
                else {
                    const std::string es =
                        get_attribute_value(attrs, "enabled");
                    if (es == "true" || es == "false")
                        result_.application_enabled = (es == "true");
                }
                break;
            }
        }
        // EXP-093/F005: Extract custom Application class name.
        // S62+ (AOSP PackageParser.buildClassName law): a leading '.' joins
        // the manifest package; a name with NO dot at all also joins the
        // package; otherwise the name is fully qualified as-is. This is the
        // same three-branch law the main-activity name already applies.
        // Without it ".AnutoApplication" degraded to "L/AnutoApplication;"
        // and the app's real Application class never bound (default
        // Application fallback ran instead — no sInstance, custom-view
        // constructors depending on the app singleton failed).
        result_.application_name = get_attribute_value(attrs, "name");
        {
            const std::string& n = result_.application_name;
            if (!n.empty() && n[0] == '.') {
                result_.application_name = result_.package_name + n;
            } else if (!n.empty() && n.find('.') == std::string::npos) {
                result_.application_name = result_.package_name + "." + n;
            }
        }
        // VISUAL-CAMPAIGN G49: android:theme (attr id 0x01010000) is a
        // REFERENCE to a style resource — capture the raw resid so the
        // renderer can resolve the window background.
        for (const auto& a : attrs) {
            if (std::getenv("MINIANDROID_MF_TRACE")) {
                std::cerr << "[MF-TRACE] application attr name_idx=" << a.name_index
                          << " str='" << get_string(a.name_index)
                          << "' type=0x" << std::hex << (int)a.value_data_type
                          << " data=0x" << a.value_data << std::dec << std::endl;
            }
        }
        for (const auto& a : attrs) {
            if (get_string(a.name_index) == "theme" &&
                (a.value_data_type == 0x01 /*REFERENCE*/ ||
                 a.value_data_type == 0x02 /*ATTRIBUTE*/)) {
                result_.application_theme_resid = a.value_data;
                log("Application theme: @0x" + [] (uint32_t v) {
                    std::string s; std::stringstream ss; ss << std::hex << v; s = ss.str(); return s;
                }(a.value_data));
                break;
            }
        }
        // ── S75 FOUNDATION (A7, user census gap): PackageParser label/icon
        // resolve. AOSP frameworks/base PackageParser.parseApplication
        // reads android:label / android:icon as TypedValue REFERENCES and
        // stores the RESID (ApplicationInfo.labelRes / icon) — it never
        // stringifies the raw reference. Previously a REFERENCE-typed
        // label fell through get_attribute_value's "@0x…" branch (the
        // census A7 bug: label read back as the literal "@0x7f0a0000")
        // and the icon attr was not parsed at all. Law: keep the resid;
        // the STRING resolves later through resources.arsc (see
        // resolve_resid_string + the execution-engine wiring), exactly
        // where AOSP resolves it (Resources.getText — a Resources-side
        // operation, not a manifest-parse operation).
        for (const auto& a : attrs) {
            const std::string aname = get_string(a.name_index);
            if (a.value_data_type != 0x01 /*REFERENCE*/) continue;
            if (aname == "label" && result_.application_label_resid == 0) {
                result_.application_label_resid = a.value_data;
                // Degrade the literal — the resid is the identity now.
                // get_attribute_value returned "@0x…" for this attr; keep
                // application_label empty until the ARSC resolves it.
                result_.application_label.clear();
                log("Application label REFERENCE resid captured (A7): @0x" + [] (uint32_t v) {
                    std::string s; std::stringstream ss; ss << std::hex << v; s = ss.str(); return s;
                }(a.value_data));
            } else if (aname == "icon" && result_.application_icon_resid == 0) {
                result_.application_icon_resid = a.value_data;
                log("Application icon REFERENCE resid captured (A7): @0x" + [] (uint32_t v) {
                    std::string s; std::stringstream ss; ss << std::hex << v; s = ss.str(); return s;
                }(a.value_data));
            }
        }
        log("Application label: " + result_.application_label +
            " name: " + result_.application_name);
    }
    
    // S-1 FIX (LOADING-CAMPAIGN): parse <provider> components — AOSP
    // PackageParser.Provider keeps android:name + android:authorities.
    // The install stage instantiates each provider BEFORE Application
    // onCreate (androidx.startup.InitializationProvider window).
    if (name == "provider") {
        ManifestInfo::ProviderInfo prov;
        prov.name = get_attribute_value(attrs, "name");
        prov.authorities = get_attribute_value(attrs, "authorities");
        // #371: boolean provider attrs (AOSP PackageParser law). AXML bool
        // attributes arrive as TYPE_INT_BOOLEAN (0x12) with value_data 0/1.
        for (const auto& a : attrs) {
            const std::string aname = get_string(a.name_index);
            if (aname == "grantUriPermissions" &&
                (a.value_data_type & 0xFF) == 0x12)
                prov.grant_uri_permissions = a.value_data != 0;
            else if (aname == "exported" &&
                     (a.value_data_type & 0xFF) == 0x12)
                prov.exported = a.value_data != 0;
            // CODER7 WAVE-8 L1: android:readPermission /
            // android:writePermission (AOSP PackageParser.Provider law —
            // ProviderInfo.readPermission / writePermission; the
            // ContentProvider transport checks them per CRUD op at
            // checkContentProviderAccess). String attributes.
            else if (aname == "readPermission")
                prov.read_permission = get_attribute_value(attrs, "readPermission");
            else if (aname == "writePermission")
                prov.write_permission = get_attribute_value(attrs, "writePermission");
            // CODER7 WAVE-3: android:enabled (AOSP disabled-components law).
            else if (aname == "enabled") {
                if ((a.value_data_type & 0xFF) == 0x12) {
                    prov.enabled = a.value_data != 0;
                    prov.enabled_declared = true;
                } else {
                    const std::string es = get_attribute_value(attrs, "enabled");
                    if (es == "true" || es == "false") {
                        prov.enabled = (es == "true");
                        prov.enabled_declared = true;
                    }
                }
            }
        }
        if (!prov.name.empty()) {
            result_.providers.push_back(prov);
            log("Provider: " + prov.name +
                (prov.authorities.empty() ? "" : " (" + prov.authorities + ")"));
        }
        // 371-CLOSEOUT: provider component scope for <meta-data> capture.
        in_provider_ = true;
        current_provider_name_ = prov.name;
    }

    // Handle activity element
    // EXP-038 (BLOCKER-022 FIX): Also track activity-alias elements.
    // Telegram (and many real apps) use <activity-alias> to declare launcher
    // intent-filters. Without tracking activity-alias, the LAUNCHER category
    // inside activity-alias elements is never detected, and the main activity
    // is never resolved.
    if (name == "activity" || name == "activity-alias") {
        current_activity_name_ = get_attribute_value(attrs, "name");
        // S68 W2 (A1/A10): per-activity android:theme (attr 0x01010000).
        // CONT-68: captured for EVERY activity (was: only the main
        // activity's value survived). Reset FIRST — a theme-less activity
        // following a themed one must not inherit the stale pending value.
        activity_theme_resid_pending_ = 0;
        for (const auto& a : attrs) {
            if (get_string(a.name_index) == "theme") {
                if (a.value_data_type == 0x01 || a.value_data_type == 0x02) {
                    activity_theme_resid_pending_ = a.value_data;
                } else {
                    // F-094 family: plain-text/reference-string form.
                    activity_theme_ref_pending_ = get_attribute_value(attrs, "theme");
                }
                break;
            }
        }
        // EXP-038: For activity-alias, also capture targetActivity (the real class)
        current_activity_target_ = get_attribute_value(attrs, "targetActivity");
        activity_has_main_action_ = false;
        activity_has_launcher_category_ = false;
        activity_has_home_category_ = false;
        in_activity_ = true;

        ManifestInfo::ActivityInfo act_info;
        act_info.name = current_activity_name_;
        // CONT-102 (F-NEW-425): parse android:exported + android:launchMode
        // (AOSP PackageParser laws). AXML booleans arrive as
        // TYPE_INT_BOOLEAN (0x12) with value_data 0/1; string forms
        // ("true"/"false") arrive as raw values. launchMode arrives as an
        // INT (attr enum 0..3) or its string spelling.
        for (const auto& a : attrs) {
            const std::string aname = get_string(a.name_index);
            if (aname == "exported") {
                if ((a.value_data_type & 0xFF) == 0x12) {
                    act_info.exported = a.value_data != 0;
                    act_info.exported_declared = true;
                } else {
                    const std::string es = get_attribute_value(attrs, "exported");
                    if (es == "true" || es == "false") {
                        act_info.exported = (es == "true");
                        act_info.exported_declared = true;
                    }
                }
            } else if (aname == "launchMode") {
                if ((a.value_data_type & 0xFF) == 0x10) {
                    act_info.launch_mode = (int)a.value_data & 0x3;
                } else {
                    const std::string lm = get_attribute_value(attrs, "launchMode");
                    if (lm == "standard") act_info.launch_mode = 0;
                    else if (lm == "singleTop") act_info.launch_mode = 1;
                    else if (lm == "singleTask") act_info.launch_mode = 2;
                    else if (lm == "singleInstance") act_info.launch_mode = 3;
                }
            }
            // CODER7 WAVE-3: android:enabled (AOSP PackageParser — a
            // disabled component is invisible to every resolution and
            // delivery law).
            else if (aname == "enabled") {
                if ((a.value_data_type & 0xFF) == 0x12) {
                    act_info.enabled = a.value_data != 0;
                    act_info.enabled_declared = true;
                } else {
                    const std::string es = get_attribute_value(attrs, "enabled");
                    if (es == "true" || es == "false") {
                        act_info.enabled = (es == "true");
                        act_info.enabled_declared = true;
                    }
                }
            }
        }
        // CONT-68 (F-NEW-366): every activity carries its own theme record
        // (the main-activity slot keeps the S68 W2 semantics downstream).
        // CODER7 WAVE-12 (AOSP PackageParser.parseActivity →
        // ActivityInfo.parentActivityName): the declared parent chain
        // link — relative ".Foo" names are kept verbatim here; the
        // engine transfer normalizes them to the dotted absolute form.
        act_info.parent_activity_name = get_attribute_value(
            attrs, "parentActivityName");
        act_info.theme_resid = activity_theme_resid_pending_;
        act_info.theme_ref = activity_theme_ref_pending_;
        // ── F-NEW-875 (S39, #599): the component's android:label in its
        // AOSP forms (ActivityInfo.labelRes / nonLocalizedLabel).
        // REFERENCE (0x01) → label_resid (the identity; resolves through
        // the ARSC at load time — the A7 law, component side). A literal
        // string value → non_localized_label verbatim. Never invented;
        // absent attribute keeps all three fields unset (the loadLabel
        // law then falls back to the application label).
        for (const auto& a : attrs) {
            if (get_string(a.name_index) != "label") continue;
            if ((a.value_data_type & 0xFF) == 0x01 ||
                (a.value_data_type & 0xFF) == 0x02) {
                act_info.label_resid = a.value_data;
                act_info.non_localized_label.clear();
            } else {
                act_info.non_localized_label =
                    get_attribute_value(attrs, "label");
                act_info.label_resid = 0;
            }
            break;
        }
        result_.activities.push_back(act_info);
        
        log("Activity: " + current_activity_name_ + (name == "activity-alias" ? " (alias, target=" + current_activity_target_ + ")" : ""));
    }

    // GATE A (issue #370 §12): <service>/<receiver> components — additive
    // parse mirroring the activity law (name at start tag, actions appended
    // while inside the component element).
    if (name == "service") {
        ManifestInfo::ServiceInfo svc;
        svc.name = get_attribute_value(attrs, "name");
        // CODER7 WAVE-3: component android:enabled + per-filter records for
        // the resolution laws (resolveService/queryIntentServices).
        for (const auto& a : attrs) {
            const std::string aname = get_string(a.name_index);
            if (aname == "exported") {
                if ((a.value_data_type & 0xFF) == 0x12) {
                    svc.exported = a.value_data != 0;
                    svc.has_exported_attr = true;
                } else {
                    const std::string es = get_attribute_value(attrs, "exported");
                    if (es == "true" || es == "false") {
                        svc.exported = (es == "true");
                        svc.has_exported_attr = true;
                    }
                }
            } else if (aname == "permission") {
                svc.permission = get_attribute_value(attrs, "permission");
            } else if (aname == "enabled") {
                if ((a.value_data_type & 0xFF) == 0x12) {
                    svc.enabled = a.value_data != 0;
                    svc.enabled_declared = true;
                } else {
                    const std::string es = get_attribute_value(attrs, "enabled");
                    if (es == "true" || es == "false") {
                        svc.enabled = (es == "true");
                        svc.enabled_declared = true;
                    }
                }
            } else if (aname == "foregroundServiceType") {
                // CODER7 WAVE-12 (AOSP PackageParser.parseService →
                // ServiceInfo.foregroundServiceType): aapt2 compiles the
                // R.attr#foregroundServiceType flag attribute to an INT
                // (0x10) whose value is the OR of the named types (AOSP
                // ServiceInfo: dataSync 1, mediaPlayback 2, phoneCall 4,
                // location 8, connectedDevice 16, mediaProjection 32,
                // camera 64, microphone 128, health 256, remoteMessaging
                // 512, systemExempted 1024, shortService 2048,
                // specialUse 1<<30). The INT form is served verbatim; the
                // string form (uncompiled manifests) maps by name.
                // aapt2 compiles FLAG-typed attributes to the HEX form
                // (0x11) — plain INT (0x10) attrs (e.g. android:priority)
                // use the same value payload; accept both byte-identically.
                {
                    uint8_t c7_t = a.value_data_type & 0xFF;
                    if (c7_t == 0x10 || c7_t == 0x11)
                        svc.foreground_service_type = (int)a.value_data;
                    else
                        svc.foreground_service_type = parse_fgs_type_names(
                            get_attribute_value(attrs, "foregroundServiceType"));
                }
            }
        }
        result_.services.push_back(svc);
        in_service_ = true;
        current_service_name_ = svc.name;
        log("Service: " + svc.name);
    }
    if (name == "receiver") {
        ManifestInfo::ReceiverInfo rcv;
        rcv.name = get_attribute_value(attrs, "name");
        // CODER7 ORDERED-BCAST law: receiver android:exported +
        // android:permission (typed BOOL 0x12 with string fallback).
        for (const auto& a : attrs) {
            const std::string aname = get_string(a.name_index);
            if (aname == "exported") {
                if ((a.value_data_type & 0xFF) == 0x12) {
                    rcv.exported = a.value_data != 0;
                    rcv.has_exported_attr = true;
                } else {
                    const std::string es = get_attribute_value(attrs, "exported");
                    if (es == "true" || es == "false") {
                        rcv.exported = (es == "true");
                        rcv.has_exported_attr = true;
                    }
                }
            } else if (aname == "permission") {
                rcv.permission = get_attribute_value(attrs, "permission");
            } else if (aname == "enabled") {
                if ((a.value_data_type & 0xFF) == 0x12) {
                    rcv.enabled = a.value_data != 0;
                    rcv.enabled_declared = true;
                } else {
                    const std::string es = get_attribute_value(attrs, "enabled");
                    if (es == "true" || es == "false") {
                        rcv.enabled = (es == "true");
                        rcv.enabled_declared = true;
                    }
                }
            }
        }
        result_.receivers.push_back(rcv);
        in_receiver_ = true;
        current_receiver_name_ = rcv.name;
        log("Receiver: " + rcv.name);
    }
    // CODER7 ORDERED-BCAST law: intent-filter android:priority — the AOSP
    // ordered-dispatch ordering key (IntentFilter.setPriority /
    // BroadcastQueueModernImpl priority tranches). Folded as MAX across the
    // receiver's filters at filter-start time (no end-element bookkeeping).
    // CODER7 WAVE-2: each <intent-filter> under a receiver now ALSO opens a
    // per-filter record — the matchable unit the dispatch resolves against
    // (a receiver matching through two filters is delivered twice, each at
    // its own filter priority — AOSP PackageParser/IntentResolver law).
    if (name == "intent-filter" && in_receiver_ && !result_.receivers.empty()) {
        ManifestInfo::ReceiverInfo& rcv = result_.receivers.back();
        rcv.filters.push_back(ManifestInfo::ReceiverInfo::FilterInfo{});
        for (const auto& a : attrs) {
            const std::string aname = get_string(a.name_index);
            if (aname == "priority") {
                int pr = 0;
                if ((a.value_data_type & 0xFF) == 0x10) {
                    pr = (int32_t)a.value_data;
                } else {
                    const std::string ps = get_attribute_value(attrs, "priority");
                    if (!ps.empty()) {
                        try { pr = std::stoi(ps); } catch (...) { pr = 0; }
                    }
                }
                if (pr > rcv.priority) rcv.priority = pr;
                if (!rcv.filters.empty()) rcv.filters.back().priority = pr;
            }
        }
    }

    // CODER7 WAVE-3: intent-filter opens a per-filter record on the
    // enclosing SERVICE too (the matchable unit resolveService /
    // queryIntentServices resolve against — AOSP PackageParser law).
    if (name == "intent-filter" && in_service_ && !result_.services.empty()) {
        result_.services.back().filters.push_back(
            ManifestInfo::ServiceInfo::FilterInfo{});
    }
    // CODER7 WAVE-11: intent-filter opens a per-filter record on the
    // enclosing PROVIDER (AOSP PackageParser.Provider — the matchable
    // unit queryIntentContentProviders resolves against).
    if (name == "intent-filter" && in_provider_ &&
        !result_.providers.empty()) {
        result_.providers.back().filters.push_back(
            ManifestInfo::ProviderInfo::FilterInfo{});
    }
    // CODER7 WAVE-3: intent-filter opens a per-filter record on the
    // enclosing ACTIVITY (MATCH_DEFAULT_ONLY resolution needs the MATCHING
    // filter's own category set).
    if (name == "intent-filter" && in_activity_ && !result_.activities.empty()) {
        result_.activities.back().filters.push_back(
            ManifestInfo::ActivityInfo::FilterInfo{});
        // CODER7 WAVE-8 L4: android:priority on the ACTIVITY filter —
        // the AOSP IntentResolver priority refinement (higher filter
        // priority wins implicit resolution). The receiver block parses
        // the same attribute for the dispatch order; resolution needs it
        // too (probe evidence: a priority-10 filter must beat the
        // priority-0 VIEW filter for the same scheme/host).
        for (const auto& a : attrs) {
            if (get_string(a.name_index) == "priority") {
                if ((a.value_data_type & 0xFF) == 0x10)
                    result_.activities.back().filters.back().priority =
                        (int)a.value_data;
                else {
                    const std::string ps =
                        get_attribute_value(attrs, "priority");
                    if (!ps.empty()) {
                        char* end = nullptr;
                        long pv = ::strtol(ps.c_str(), &end, 10);
                        if (end && *end == '\0')
                            result_.activities.back().filters.back()
                                .priority = (int)pv;
                    }
                }
            }
        }
    }

    // CODER7 WAVE-3: <data> capture — the IntentFilter.matchData match
    // dimensions (mimeType / scheme / host / pathPrefix) on whichever
    // component's filter is open.
    // CODER7 WAVE-8 FIX (probe-discovered): AOSP PackageParser feeds EVERY
    // attribute of EVERY <data> element into IntentFilter's dimension SETS
    // (addDataScheme / addDataAuthority / addDataPath) — a sibling
    //   <data android:scheme="http"/> <data android:host="example.org"/>
    // means "authority example.org for the http scheme". The old capture
    // (1) DROPPED elements with neither mimeType nor scheme (the host-only
    // element above vanished — the W5 index saw schemes with NO authority)
    // and (2) could not associate a sibling authority with its schemes.
    // Live evidence: BrowserActivity (three sibling <data> elements) lost
    // its host in the index → every example.org URL matched it purely by
    // scheme, and the priority-10 singleTask fixture won resolution for
    // ALL paths. The merge below stamps authority/path-only elements onto
    // every scheme-carrying spec that lacks a host (the IntentFilter law).
    if (name == "data") {
        ManifestInfo::DataSpec ds;
        ds.mime_type = get_attribute_value(attrs, "mimeType");
        ds.scheme = get_attribute_value(attrs, "scheme");
        ds.host = get_attribute_value(attrs, "host");
        ds.path_prefix = get_attribute_value(attrs, "pathPrefix");
        if (!ds.mime_type.empty() || !ds.scheme.empty() ||
            !ds.host.empty() || !ds.path_prefix.empty()) {
            auto c7_merge = [](std::vector<ManifestInfo::DataSpec>& dst,
                               const ManifestInfo::DataSpec& nd) {
                if (!nd.mime_type.empty() || !nd.scheme.empty()) {
                    dst.push_back(nd);  // scheme/mime element: its own spec
                    return;
                }
                // Authority/path-only element: the dimension applies to
                // EVERY scheme already declared (AOSP IntentFilter law).
                bool stamped = false;
                for (auto& ex : dst) {
                    if (!ex.scheme.empty() && ex.host.empty()) {
                        ex.host = nd.host;
                        if (ex.path_prefix.empty())
                            ex.path_prefix = nd.path_prefix;
                        stamped = true;
                    }
                }
                if (!stamped) dst.push_back(nd);
            };
            if (in_receiver_ && !result_.receivers.empty()) {
                ManifestInfo::ReceiverInfo& rcvD = result_.receivers.back();
                if (rcvD.filters.empty())
                    rcvD.filters.push_back(
                        ManifestInfo::ReceiverInfo::FilterInfo{});
                c7_merge(rcvD.filters.back().datas, ds);
            }
            if (in_activity_ && !result_.activities.empty()) {
                ManifestInfo::ActivityInfo& actD = result_.activities.back();
                if (actD.filters.empty())
                    actD.filters.push_back(
                        ManifestInfo::ActivityInfo::FilterInfo{});
                c7_merge(actD.filters.back().datas, ds);
            }
            if (in_service_ && !result_.services.empty()) {
                ManifestInfo::ServiceInfo& svcD = result_.services.back();
                if (svcD.filters.empty())
                    svcD.filters.push_back(
                        ManifestInfo::ServiceInfo::FilterInfo{});
                c7_merge(svcD.filters.back().datas, ds);
            }
            // CODER7 WAVE-11: provider filter <data> capture (same law as
            // the service/receiver merges — the matchable unit's dims).
            if (in_provider_ && !result_.providers.empty()) {
                ManifestInfo::ProviderInfo& prD = result_.providers.back();
                if (prD.filters.empty())
                    prD.filters.push_back(
                        ManifestInfo::ProviderInfo::FilterInfo{});
                ManifestInfo::ProviderInfo::FilterInfo& pfD =
                    prD.filters.back();
                // The provider FilterInfo shares the DataSpec shape.
                for (const auto& ex : pfD.datas) {
                    if (ex.mime_type == ds.mime_type &&
                        ex.scheme == ds.scheme && ex.host == ds.host &&
                        ex.path_prefix == ds.path_prefix)
                        goto c7_prd_done;
                }
                pfD.datas.push_back(ds);
            c7_prd_done:;
            }
        }
    }

    // Handle intent-filter elements inside activity
    if (in_activity_) {
        if (name == "action") {
            std::string action_name = get_attribute_value(attrs, "name");
            if (action_name == "android.intent.action.MAIN" || action_name == "MAIN") {
                activity_has_main_action_ = true;
                log("Found MAIN action");
            }
            // S123 ACTION-RESOLVE law: record EVERY action of this
            // activity (not only MAIN) so the runtime's implicit-intent
            // resolver can map action strings → activity classes
            // (live evidence: flappycow's start screen launches the game
            // via `new Intent("com.quchen.flappycow.Game")` — an
            // action-string Intent resolved through the manifest filter).
            if (!action_name.empty() && !result_.activities.empty()) {
                result_.activities.back().actions.push_back(action_name);
                // CODER7 WAVE-3: dual-record into the OPEN activity filter
                // (same law as the wave-2 receiver capture — XML ordering
                // makes the last opened filter the enclosing one).
                ManifestInfo::ActivityInfo& actA = result_.activities.back();
                if (actA.filters.empty())
                    actA.filters.push_back(
                        ManifestInfo::ActivityInfo::FilterInfo{});
                actA.filters.back().actions.push_back(action_name);
            }
        }
        
        if (name == "category") {
            std::string category_name = get_attribute_value(attrs, "name");
            if (category_name == "android.intent.category.LAUNCHER" || category_name == "LAUNCHER") {
                activity_has_launcher_category_ = true;
                log("Found LAUNCHER category");
            }
            // F-NEW-643 (S235-1, #588 Wave-5 lane): MAIN+HOME launch gate —
            // home-screen apps (ADW.Launcher boot stopped at
            // execute_application with an empty launch class) declare
            // android.intent.category.HOME with NO LAUNCHER category;
            // AOSP Intent.resolveActivity treats MAIN+HOME as launchable.
            if (category_name == "android.intent.category.HOME" || category_name == "HOME") {
                activity_has_home_category_ = true;
                log("Found HOME category");
            }
            // CODER7 WAVE-3: the activity's filter category set (the
            // MATCH_DEFAULT_ONLY law reads the MATCHING filter's own
            // categories; union-level data cannot express that).
            if (!category_name.empty() && !result_.activities.empty()) {
                ManifestInfo::ActivityInfo& actC = result_.activities.back();
                if (actC.filters.empty())
                    actC.filters.push_back(
                        ManifestInfo::ActivityInfo::FilterInfo{});
                actC.filters.back().categories.push_back(category_name);
            }
        }
    }

    // CODER7 WAVE-11: provider filter <action>/<category> capture — AOSP
    // PackageParser.Provider parses the provider's intent-filter children
    // (ProviderIntentResolver's match key for
    // queryIntentContentProviders). TOP-LEVEL gates: the provider arms
    // were first nested inside the service/receiver outer condition and
    // never ran (N06 evidence: providers=0 — the same nesting bug the
    // client_call gate had).
    if (name == "action" && in_provider_ && !result_.providers.empty()) {
        std::string action_name = get_attribute_value(attrs, "name");
        if (!action_name.empty()) {
            ManifestInfo::ProviderInfo& prA = result_.providers.back();
            if (prA.filters.empty())
                prA.filters.push_back(
                    ManifestInfo::ProviderInfo::FilterInfo{});
            prA.filters.back().actions.push_back(action_name);
        }
    }
    if (name == "category" && in_provider_ && !result_.providers.empty()) {
        std::string category_name = get_attribute_value(attrs, "name");
        if (!category_name.empty()) {
            ManifestInfo::ProviderInfo& prC = result_.providers.back();
            if (prC.filters.empty())
                prC.filters.push_back(
                    ManifestInfo::ProviderInfo::FilterInfo{});
            prC.filters.back().categories.push_back(category_name);
        }
    }
    // GATE A: intent-filter <action> routing for service/receiver components.
    if (in_service_ || in_receiver_) {
        if (name == "action") {
            std::string action_name = get_attribute_value(attrs, "name");
            if (!action_name.empty()) {
                if (in_service_ && !result_.services.empty()) {
                    result_.services.back().actions.push_back(action_name);
                    // CODER7 WAVE-3: dual-record into the OPEN service filter.
                    ManifestInfo::ServiceInfo& svcA = result_.services.back();
                    if (svcA.filters.empty())
                        svcA.filters.push_back(
                            ManifestInfo::ServiceInfo::FilterInfo{});
                    svcA.filters.back().actions.push_back(action_name);
                }
                if (in_receiver_ && !result_.receivers.empty()) {
                    result_.receivers.back().actions.push_back(action_name);
                    // CODER7 WAVE-2: dual-record into the OPEN filter (the
                    // <intent-filter> start opened it; XML ordering makes it
                    // the last one — defensive fallback reopens a default
                    // record when an action arrives with no open filter).
                    ManifestInfo::ReceiverInfo& rcv7 =
                        result_.receivers.back();
                    if (rcv7.filters.empty())
                        rcv7.filters.push_back(
                            ManifestInfo::ReceiverInfo::FilterInfo{});
                    rcv7.filters.back().actions.push_back(action_name);
                }
            }
        }
        // CODER7 ORDERED-BCAST law: filter <category> capture for receivers —
        // AOSP IntentFilter.matchCategories: a broadcast intent's categories
        // must ALL be declared by the receiver's filter to match.
        if (name == "category" && in_receiver_ && !result_.receivers.empty()) {
            std::string cat_name = get_attribute_value(attrs, "name");
            if (!cat_name.empty()) {
                result_.receivers.back().categories.push_back(cat_name);
                // CODER7 WAVE-2: per-filter category record (same open-filter
                // dual-record law as the action capture above).
                ManifestInfo::ReceiverInfo& rcv7 = result_.receivers.back();
                if (rcv7.filters.empty())
                    rcv7.filters.push_back(
                        ManifestInfo::ReceiverInfo::FilterInfo{});
                rcv7.filters.back().categories.push_back(cat_name);
            }
        }
    }
    
    // Handle permission elements
    if (name == "uses-permission") {
        std::string perm = get_attribute_value(attrs, "name");
        if (!perm.empty()) {
            result_.permissions.push_back(perm);
            log("Permission: " + perm);
        }
    }

    // F-116 (R-NEW-384 family): <meta-data> capture — activity-level and
    // application-level (AOSP PackageItemInfo.metaData contract). Values are
    // stored as the raw manifest string; the read side types numeric-looking
    // values as Bundle ints (Bundle.getInt) and keeps the rest as strings.
    // 371-CLOSEOUT: extended to EVERY component (provider/service/receiver)
    // and to android:resource references (AXML TYPE_REFERENCE 0x01 → resolved
    // resource id, AOSP PackageParser Bundle.putInt contract — the form
    // androidx FileProvider's loadXmlMetaData contract reads).
    if (name == "meta-data") {
        std::string md_name = get_attribute_value(attrs, "name");
        std::string md_value = get_attribute_value(attrs, "value");
        if (!md_name.empty()) {
            // Component key resolution (AOSP meta-data attaches to the
            // enclosing component): activity → its class, provider/service/
            // receiver → their class, else application level.
            std::string comp_key;
            if (in_activity_ && !current_activity_name_.empty())
                comp_key = current_activity_name_;
            else if (in_provider_ && !current_provider_name_.empty())
                comp_key = current_provider_name_;
            else if (in_service_ && !current_service_name_.empty())
                comp_key = current_service_name_;
            else if (in_receiver_ && !current_receiver_name_.empty())
                comp_key = current_receiver_name_;
            ManifestInfo::MetaDataEntry entry;
            entry.name = md_name;
            entry.value = md_value;
            for (const auto& a : attrs) {
                const std::string aname = get_string(a.name_index);
                if (aname == "resource") {
                    // AOSP: android:resource="@xml/foo" → Bundle int = the
                    // resolved resource id (AXML reference value).
                    entry.has_resource = true;
                    entry.resource_id = a.value_data;
                    if ((a.value_data_type & 0xFF) == 0x01)
                        entry.resource_id = a.value_data;
                    else if ((a.value_data_type & 0xFF) == 0x03 &&
                             a.value_string_index != 0xFFFFFFFF) {
                        // string form "@xml/foo" — id resolved later by the
                        // read side against the ARSC; keep 0 and remember.
                        entry.value = get_string(a.value_string_index);
                    }
                }
            }
            result_.component_meta_data[comp_key].push_back(entry);
            if (in_activity_ && !current_activity_name_.empty()) {
                result_.activity_meta_data[current_activity_name_].push_back(
                    {md_name, md_value});
                log("Activity meta-data: " + current_activity_name_ + "::" +
                    md_name + "=" + md_value);
            } else {
                result_.application_meta_data.push_back({md_name, md_value});
                log("Application meta-data: " + md_name + "=" + md_value);
            }
        }
    }

    // Handle uses-feature elements
    if (name == "uses-feature") {
        std::string feature = get_attribute_value(attrs, "name");
        if (!feature.empty()) {
            result_.uses_features.push_back(feature);
        }
    }
}

void ManifestReader::process_end_element(const std::string& ns, const std::string& name) {
    // GATE A: component scope ends with its element (actions routing).
    if (name == "service") in_service_ = false;
    if (name == "receiver") in_receiver_ = false;
    // EXP-038 (BLOCKER-022 FIX): Also handle activity-alias END_ELEMENT
    if ((name == "activity" || name == "activity-alias") && in_activity_) {
        // F-NEW-643 (S235-1): MAIN + (LAUNCHER | HOME) both pick the launch
        // entry — AOSP Intent.resolveActivity contract (home-screen apps).
        if (activity_has_main_action_ &&
            (activity_has_launcher_category_ || activity_has_home_category_)) {
            // EXP-038: Only set main_activity on FIRST match (don't overwrite).
            // Telegram has 6+ activity-alias elements with MAIN+LAUNCHER
            // (DefaultIcon, NoxIcon, TurboIcon, PremiumIcon, AquaIcon, VintageIcon).
            // The first one is typically the default launcher.
            if (result_.main_activity.empty()) {
                // EXP-038: For activity-alias, use targetActivity as the real
                // main activity (the alias itself doesn't exist as a class in DEX).
                std::string effective_activity = current_activity_name_;
                if (!current_activity_target_.empty()) {
                    effective_activity = current_activity_target_;
                    log("  → Using targetActivity for alias: " + effective_activity);
                }
                
                result_.main_activity = effective_activity;
                
                // Convert to full class name if needed
                if (!effective_activity.empty()) {
                    if (effective_activity[0] == '.') {
                        result_.main_activity_full = result_.package_name + effective_activity;
                    } else if (effective_activity.find('.') == std::string::npos) {
                        result_.main_activity_full = result_.package_name + "." + effective_activity;
                    } else {
                        result_.main_activity_full = effective_activity;
                    }
                }
                
                // Mark as main activity in activities list
                for (auto& act : result_.activities) {
                    if (act.name == current_activity_name_) {
                        act.is_main_activity = true;
                        act.is_launcher = true;
                        break;
                    }
                }
                // S68 W2 (A1/A10): this IS the main activity → its
                // android:theme governs the launch window (ActivityInfo.theme
                // overrides <application android:theme>).
                result_.activity_theme_resid = activity_theme_resid_pending_;
                
                log("Main Activity: " + result_.main_activity + " (" + result_.main_activity_full + ")");
            }
        }
        
        in_activity_ = false;
        current_activity_name_.clear();
        activity_theme_ref_pending_.clear();
    }
    // 371-CLOSEOUT: close provider/service/receiver component scopes
    // (meta-data capture keys off these; AOSP PackageParser nests meta-data
    // strictly inside its component element).
    if (name == "provider") {
        in_provider_ = false;
        current_provider_name_.clear();
    }
    if (name == "service") {
        in_service_ = false;
        current_service_name_.clear();
    }
    if (name == "receiver") {
        in_receiver_ = false;
        current_receiver_name_.clear();
    }
}

// ── S75 FOUNDATION (A7): PackageParser label/icon resolve ──────────────
// AOSP law (frameworks/base/core/java/android/content/pm/PackageParser.java
// + ApplicationInfo.loadLabel): the manifest stores android:label /
// android:icon as REFERENCE resids; the STRING form is produced by the
// RESOURCES layer (Resources.getText / Drawable lookup) against the
// app's resources.arsc — never by stringifying the reference. This
// helper is that Resources-side hop for MiniAndroid: one ARSC resolve,
// nullopt on failure (resolution failure is REPORTED, never invented).
std::optional<std::string> ManifestReader::resolve_resid_string(
    uint32_t resid, const resources::ArscParser& arsc) {
    if (resid == 0) return std::nullopt;
    auto s = arsc.resolve_string(resid);
    if (s.has_value() && !s->empty()) return s;
    return std::nullopt;
}

std::string ManifestReader::get_attribute_value(const std::vector<AxmlAttribute>& attrs,
                                                 const std::string& name) const {
    for (const auto& attr : attrs) {
        std::string attr_name = get_string(attr.name_index);
        
        // Try with and without android: prefix
        if (attr_name == name || attr_name == "android:" + name) {
            // EXP-037 PHASE A Week 3 (BLOCKER-006 FIX):
            // The previous code compared attr.value_type (u32) to AxmlDataType
            // enum values, but value_type conflated size+res0+dataType into
            // one u32. The real dataType is now in attr.value_data_type (u8).
            uint8_t dt = attr.value_data_type;
            // GOLDEN-03 §7: dispatch on AOSP Res_value dataTypes (see
            // AxmlDataType in manifest_reader.h — constants now AOSP-faithful).
            if (dt == static_cast<uint8_t>(AxmlDataType::STRING)) {
                // For STRING type, value_data holds a string index (or value_string_index does)
                // Per AOSP, value_data IS the string index for STRING type
                if (attr.value_string_index != 0xFFFFFFFF && attr.value_string_index < strings_.size()) {
                    return get_string(attr.value_string_index);
                }
                return get_string(attr.value_data);
            } else if (dt == static_cast<uint8_t>(AxmlDataType::REFERENCE) ||
                       dt == static_cast<uint8_t>(AxmlDataType::ATTRIBUTE)) {
                return "@0x" + int_to_hex(attr.value_data);
            } else if (dt == static_cast<uint8_t>(AxmlDataType::INT_DEC) ||
                       dt == static_cast<uint8_t>(AxmlDataType::INT_HEX) ||
                       dt == static_cast<uint8_t>(AxmlDataType::INT_BOOLEAN)) {
                return std::to_string(static_cast<int32_t>(attr.value_data));
            } else {
                // Default: try value_string_index first, fall back to value_data
                if (attr.value_string_index != 0xFFFFFFFF && attr.value_string_index < strings_.size()) {
                    return get_string(attr.value_string_index);
                }
                return std::to_string(static_cast<int32_t>(attr.value_data));
            }
        }
    }
    return "";
}

int ManifestReader::get_attribute_int(const std::vector<AxmlAttribute>& attrs,
                                       const std::string& name) const {
    std::string value = get_attribute_value(attrs, name);
    if (!value.empty()) {
        try {
            return std::stoi(value);
        } catch (...) {
            return 0;
        }
    }
    return 0;
}

void ManifestReader::log(const std::string& message) {
    if (verbose_) {
        std::cerr << "[ManifestReader] " << message << std::endl;
    }
}

std::string ManifestReader::int_to_hex(uint32_t value) {
    const char* hex_digits = "0123456789abcdef";
    std::string result(8, '0');
    for (int i = 7; i >= 0; i--) {
        result[i] = hex_digits[value & 0xF];
        value >>= 4;
    }
    return result;
}

ManifestInfo ManifestReader::parse_plain_xml(const std::vector<uint8_t>& data) {
    // Convert to string
    std::string xml_content(data.begin(), data.end());
    log("Parsing plain XML manifest, size: " + std::to_string(xml_content.size()));
    
    // Simple state machine parser for AndroidManifest.xml
    // This handles basic structure: manifest -> application -> activity
    
    enum class XmlState {
        ROOT,
        MANIFEST,
        APPLICATION,
        ACTIVITY,
        INTENT_FILTER,
        ACTION,
        CATEGORY,
        UNKNOWN
    };
    
    std::vector<XmlState> state_stack;
    state_stack.push_back(XmlState::ROOT);
    
    // #835 Slice 1 (finding A): a plain-XML manifest with zero start tags
    // (garbage/empty content between the outer checks) must not finish
    // with parse_success=true.
    size_t plain_elements_seen = 0;
    // #835 Slice 1 continuation (finding D): a truncated tag/comment/CDATA
    // after previously decoded elements must not finish as a clean parse —
    // the verdict becomes PARTIAL with the exact reason.
    std::string plain_truncation_reason;
    
    size_t pos = 0;
    while (pos < xml_content.size()) {
        // Find next tag
        size_t tag_start = xml_content.find('<', pos);
        if (tag_start == std::string::npos) break;
        
        size_t tag_end = xml_content.find('>', tag_start);
        if (tag_end == std::string::npos) {
            // #835 Slice 1 continuation (finding D): a truncated final tag
            // is RECORDED — never a silent clean parse.
            plain_truncation_reason =
                "plain-XML document truncated inside a tag at offset " +
                std::to_string(tag_start);
            break;
        }

        // Comments, processing instructions and CDATA blocks are document
        // structure, not elements — skipped entirely. An unclosed one at
        // EOF is a recorded truncation, not a zero-element manifest.
        if (xml_content.compare(tag_start, 4, "<!--") == 0) {
            size_t close = xml_content.find("-->", tag_start);
            if (close == std::string::npos) {
                plain_truncation_reason =
                    "plain-XML document truncated inside a comment at offset " +
                    std::to_string(tag_start);
                break;
            }
            pos = close + 3;
            continue;
        }
        if (xml_content.compare(tag_start, 2, "<?") == 0) {
            pos = tag_end + 1;
            continue;
        }
        if (xml_content.compare(tag_start, 9, "<![CDATA[") == 0) {
            size_t close = xml_content.find("]]>", tag_start);
            if (close == std::string::npos) {
                plain_truncation_reason =
                    "plain-XML document truncated inside CDATA at offset " +
                    std::to_string(tag_start);
                break;
            }
            pos = close + 3;
            continue;
        }
        
        std::string tag = xml_content.substr(tag_start, tag_end - tag_start + 1);
        pos = tag_end + 1;
        
        // Check for end tag
        if (tag.find("</") == 0) {
            // End tag
            if (!state_stack.empty()) {
                state_stack.pop_back();
            }
            // ASan-found pre-existing defect (S83): back() was called even
            // when the pop left the stack empty — a past-the-end heap read
            // on every manifest whose final </manifest> emptied the stack.
            if (!state_stack.empty() && state_stack.back() == XmlState::ACTIVITY) {
                in_activity_ = false;
            }
            continue;
        }
        
        // Check for self-closing or start tag
        bool self_closing = (tag.find("/>") != std::string::npos);

        // Extract tag name
        // DEMO-MANIFEST-WS (2026-09-04): treat \r\n as whitespace. The tag
        // text spans everything between '<' and '>' INCLUDING newlines when
        // the element is written in the standard AAPT style with one
        // attribute per line:
        //     <activity
        //         android:name="com.foo.MainActivity" ...>
        // The old delimiters only listed "< \t", so name_start stopped at the
        // newline and tag_name became the whole multi-line attribute block —
        // it never matched "activity", every launcher activity was missed and
        // main_activity_full stayed empty (the runtime then fell back to a
        // class-name heuristic for entry-point search).
        std::string tag_name;
        size_t name_start = tag.find_first_not_of("< \t\r\n");
        if (name_start != std::string::npos) {
            size_t name_end = tag.find_first_of(" \t\r\n/>", name_start);
            if (name_end != std::string::npos) {
                tag_name = tag.substr(name_start, name_end - name_start);
            } else {
                tag_name = tag.substr(name_start);
            }
        }
        
        // Extract attributes
        auto extract_attr = [&](const std::string& attr) -> std::string {
            std::string search = attr + "=\"";
            size_t attr_pos = tag.find(search);
            if (attr_pos != std::string::npos) {
                size_t val_start = attr_pos + search.length();
                size_t val_end = tag.find('"', val_start);
                if (val_end != std::string::npos) {
                    return tag.substr(val_start, val_end - val_start);
                }
            }
            return "";
        };
        
        // Handle different elements
        plain_elements_seen++;
        if (tag_name == "manifest") {
            state_stack.push_back(XmlState::MANIFEST);
            result_.package_name = extract_attr("package");
            std::string ver_code = extract_attr("android:versionCode");
            if (!ver_code.empty()) {
                try { result_.version_code = std::stoi(ver_code); } catch (...) {}
            }
            result_.version_name = extract_attr("android:versionName");
            log("Found manifest, package: " + result_.package_name);
            
        } else if (tag_name == "application") {
            state_stack.push_back(XmlState::APPLICATION);
            result_.application_label = extract_attr("android:label");
            // ── CODER7 WAVE-9: the plain-XML twin of the application
            // android:enabled law (binary path above).
            {
                const std::string es = extract_attr("android:enabled");
                if (es == "true" || es == "false")
                    result_.application_enabled = (es == "true");
            }
            // EXP-093/F005: Extract the custom Application class name.
            // Per AOSP: <application android:name="..."> specifies the
            // Application subclass to instantiate. If absent, the default
            // android.app.Application is used.
            result_.application_name = extract_attr("android:name");
            // F-094 (R-NEW-327): plain-text manifests carry android:theme
            // as a reference string — capture it so the theme resolver can
            // turn the style name into a resid through the ARSC.
            result_.application_theme_ref = extract_attr("android:theme");
            log("Found application: label=" + result_.application_label +
                " name=" + result_.application_name +
                " theme=" + result_.application_theme_ref);
            
        } else if (tag_name == "activity") {
            state_stack.push_back(XmlState::ACTIVITY);
            in_activity_ = true;
            current_activity_name_ = extract_attr("android:name");
            activity_has_main_action_ = false;
            activity_has_launcher_category_ = false;
            activity_has_home_category_ = false;

            ManifestInfo::ActivityInfo act;
            act.name = current_activity_name_;
            // F-NEW-875 (S39): the plain-text twin of the binary label
            // capture — "@string/x" reference → label_ref (ARSC find_id
            // at use time, the F-094 theme_ref pattern); a literal is the
            // nonLocalizedLabel verbatim.
            {
                const std::string lb = extract_attr("android:label");
                if (!lb.empty()) {
                    if (lb.rfind("@", 0) == 0) act.label_ref = lb;
                    else act.non_localized_label = lb;
                }
            }
            result_.activities.push_back(act);
            log("Found activity: " + current_activity_name_);
            
        } else if (tag_name == "intent-filter" && in_activity_) {
            state_stack.push_back(XmlState::INTENT_FILTER);
            
        } else if (tag_name == "action" && in_activity_) {
            std::string action_name = extract_attr("android:name");
            if (action_name == "android.intent.action.MAIN") {
                activity_has_main_action_ = true;
                log("Found MAIN action");
            }
            
        } else if (tag_name == "category" && in_activity_) {
            std::string category_name = extract_attr("android:name");
            if (category_name == "android.intent.category.LAUNCHER") {
                activity_has_launcher_category_ = true;
                log("Found LAUNCHER category");
            }
        }
        
        // Check for main activity after processing category
        if (tag_name == "category" && activity_has_main_action_ && activity_has_launcher_category_) {
            if (!current_activity_name_.empty()) {
                result_.main_activity = current_activity_name_;

                // F-NEW-194 (S91): normalize the launcher activity name with the
                // SAME three-form law as process_end_element (AOSP PackageManager
                // law: a bare relative android:name="MainActivity" is resolved
                // against the manifest package, exactly like ".MainActivity" and
                // the fully-qualified form). This path fires EARLIER than
                // process_end_element, and because it already assigned
                // main_activity, the end-element first-match guard never runs —
                // so a bare name survived here unprefixed and the DEX entry-point
                // search failed to match any class (face: s91_resume_probe
                // fixture — the interpreter fell back to the first scanned class
                // and ran MainActivity$ProbeView.<init> instead of
                // MainActivity.onCreate).
                if (!current_activity_name_.empty() && current_activity_name_[0] == '.') {
                    result_.main_activity_full = result_.package_name + current_activity_name_;
                } else if (current_activity_name_.find('.') == std::string::npos) {
                    result_.main_activity_full = result_.package_name + "." + current_activity_name_;
                } else {
                    result_.main_activity_full = current_activity_name_;
                }
                
                // Mark as launcher activity
                for (auto& act : result_.activities) {
                    if (act.name == current_activity_name_) {
                        act.is_main_activity = true;
                        act.is_launcher = true;
                        break;
                    }
                }
                
                log("Main Activity identified: " + result_.main_activity_full);
            }
        }
        
        // Pop state if self-closing
        if (self_closing && !state_stack.empty() && state_stack.back() != XmlState::ROOT) {
            if (state_stack.back() == XmlState::ACTIVITY) {
                in_activity_ = false;
            }
            state_stack.pop_back();
        }
    }
    
    if (plain_elements_seen == 0) {
        // #835 Slice 1 (finding A): nothing was decoded — the old code
        // still reported success.
        result_.parse_success = false;
        result_.error_message = "plain-XML manifest contained no elements";
        log(result_.error_message);
        return result_;
    }
    result_.parse_success = true;
    // #835 Slice 1 continuation (finding D): the recorded truncation
    // escalates the verdict — a usable decode with a documented loss.
    if (!plain_truncation_reason.empty()) {
        result_.partial = true;
        result_.recoverable_warnings++;
        result_.error_message = plain_truncation_reason + " - decode is PARTIAL";
        log(result_.error_message);
    }
    log("Plain XML manifest parsing complete. Package: " + result_.package_name + 
        ", Main Activity: " + result_.main_activity_full);
    
    return result_;
}

} // namespace apk
} // namespace miniandroid
