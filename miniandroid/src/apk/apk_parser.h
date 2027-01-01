/*
 * MiniAndroid Runtime v0.1 - APK Parser
 * EXP-001: HelloWorld Loader
 * 
 * Handles ZIP-based APK file parsing and extraction.
 */

#ifndef MINIANDROID_APK_PARSER_H
#define MINIANDROID_APK_PARSER_H

#include <string>
#include <vector>
#include <map>
#include <memory>
#include <cstdint>
#include <functional>
#include "manifest_reader.h"  // 371-CLOSEOUT: ManifestInfo::MetaDataEntry

namespace miniandroid {
namespace apk {

// ZIP/APK error codes
enum class ApkError {
    NONE = 0,
    FILE_NOT_FOUND,
    FILE_TOO_SMALL,
    INVALID_ZIP,
    NO_MANIFEST,
    NO_DEX,
    CORRUPTED_FILE,
    UNSUPPORTED_FORMAT
};

// M27 (#582 RUNTIME-STRUCT-003): the AOSP multidex ENTRY-ORDER law.
//
// ART never sorts DEX zip entries lexicographically. DexFileLoader::Open
// (libdexfile/dex/dex_file_loader.cc) enumerates them NUMERICALLY BY
// CONSTRUCTION: GetMultiDexZipEntryName(0) == "classes.dex",
// GetMultiDexZipEntryName(i) == "classes{i+1}.dex", i = 0,1,2,... —
// classes.dex, classes2.dex, classes3.dex, ..., classes10.dex — and stops
// at the first missing consecutive entry. A plain std::sort on the entry
// names puts "classes10.dex" BEFORE "classes2.dex" ('1' < '2'), diverging
// from ART for every APK with >= 10 dex entries. The divergence is
// execution-visible here because the extraction slot order IS the
// class-resolution precedence (first-slot-wins in
// DalvikExecutionEngine::build_class_dex_index and
// inject_secondary_dex_classes, feeding current_dex_index_ per-DEX
// method_ids resolution and defining_dex_name_for diagnostics): a class
// defined in BOTH classes2.dex and classes10.dex must resolve from
// classes2.dex (ART element order), not classes10.dex.
//
// #835 Slice 2b (findings @8288526133 + @8288579019): the ONE shared
// DEX-entry filename grammar used by BOTH the APK inventory and the
// sort. ART-generated names — and only those — are executable DEX
// members:
//   "classes.dex"      (the primary; AOSP 2.2 JarFile.c looks up exactly
//                       kDexInJarName)
//   "classes<N>.dex"   N = [1-9][0-9]* (no leading zero, at most 9
//                       digits — overflow-checked)
// Everything else ("classesZ.dex", "classes.dex.bak", "classes2.dex.tmp",
// "classes01.dex", "classes.dex.extra", ...) is a foreign/asset name:
// NOT a DEX inventory row, never a phantom slot for DexParser or the
// live engine. The old inventory predicate
// (find("classes")==0 && find(".dex")!=npos) admitted all of those.
bool is_canonical_dex_entry_name(const std::string& name);

// compare_dex_entry_names reproduces ART's element order for well-formed
// entry names: "classes.dex" first, then "classesN.dex" by ascending N.
// Names that do not match the classes[0-9]*.dex shape (a host APK may
// legally contain e.g. "classesZ.dex"; ART never opens such entries,
// MiniAndroid historically extracts them) sort AFTER all numeric ones,
// lexicographically — a deterministic, documented extension, never an
// ART law. Returns <0 / 0 / >0 with std::strcmp semantics.
int compare_dex_entry_names(const std::string& a, const std::string& b);

// In-place numeric-order sort of a DEX entry-name list (see
// compare_dex_entry_names). Equivalent to ART's element order for
// well-formed multidex APKs.
void sort_dex_entry_names_numerically(std::vector<std::string>& names);

// APK information structure (output of parser)
struct ApkInfo {
    // S20 (lifecycle §2.1): which loading sub-stage produced the failure
    // (NONE when is_valid). Set by the parser at its OWN failure sites —
    // the engine's stage lifecycle reads this instead of re-deriving from
    // error strings. is_valid semantics are UNCHANGED (labels only).
    enum class ParseFailureStage {
        NONE = 0,
        APK_DISCOVERY,     // validate(): file open/size/magic
        ZIP_INSPECTION,    // EOCD / central directory
        MANIFEST_DECODE,   // AndroidManifest.xml missing/undecodable
    };
    ParseFailureStage parse_failure_stage = ParseFailureStage::NONE;

    // #835 Slice 1 (finding A): the honest manifest outcome, separate from
    // the ZIP-level validity. The old code set is_valid=true
    // unconditionally after the manifest block — a ZIP-ok APK with an
    // unextractable/undecodable/identity-less manifest passed the gate and
    // stage_load_apk() then emitted MANIFEST_PARSED as CONFIRMED. Law now:
    //   MISSING_ENTRY — zip has no AndroidManifest.xml        (invalid)
    //   FAILED        — unextractable / decode failed / no
    //                   package identity                      (invalid)
    //   PARTIAL       — decoded with recoverable loss          (valid)
    //   DECODED       — clean decode + package identity        (valid)
    // A valid APK with NO launchable activity is NOT corrupt — the engine
    // classifies it NO_LAUNCH_COMPONENT (never a confirmed
    // ACTIVITY_RESOLVED with an empty component name).
    enum class ManifestOutcome {
        NOT_EVALUATED = 0,
        MISSING_ENTRY,
        FAILED,
        PARTIAL,
        DECODED,
    };
    ManifestOutcome manifest_outcome = ManifestOutcome::NOT_EVALUATED;
    std::string manifest_error;  // reason for FAILED / PARTIAL

    // Basic info
    std::string apk_name;
    std::string apk_path;
    size_t file_size = 0;
    
    // Package info from manifest
    std::string package_name;
    std::string version_name;
    int version_code = 0;
    std::string min_sdk_version;
    std::string target_sdk_version;
    
    // Main activity
    std::string main_activity;
    std::string main_activity_full;

    // EXP-093/F005: Custom Application class from manifest
    std::string application_name;

    // S75 FOUNDATION (A7): resolved application label + raw label/icon
    // resids (AOSP ApplicationInfo.labelRes/icon law — the resid is the
    // identity; the label string resolves through the app's ARSC).
    std::string application_label;
    uint32_t application_label_resid = 0;
    uint32_t application_icon_resid = 0;
    
    // F-116 (R-NEW-384 family): activity/application <meta-data> tables
    // (AOSP PackageItemInfo.metaData contract).
    std::vector<std::pair<std::string, std::string>> application_meta_data;
    std::map<std::string, std::vector<std::pair<std::string, std::string>>> activity_meta_data;

    // 371-CLOSEOUT: component meta-data with resource references (AOSP
    // PackageParser Bundle contract; androidx FileProvider loadXmlMetaData).
    std::map<std::string, std::vector<ManifestInfo::MetaDataEntry>> component_meta_data;
    
    // Permissions
    std::vector<std::string> permissions;

    // S-1 FIX (LOADING-CAMPAIGN): manifest <provider> components (AOSP
    // ActivityThread.installContentProviders order — installed BEFORE
    // Application.onCreate; androidx.startup runs in that window).
    struct ApkProviderInfo {
        std::string name;
        std::string authorities;
        bool grant_uri_permissions = false;  // #371: ProviderInfo law
        bool exported = false;               // #371: ProviderInfo law
        bool enabled = true;                 // CODER7 WAVE-3: isEnabled law
    };
    std::vector<ApkProviderInfo> providers;

    // Contents
    // #835 Slice 2b (@8288579019): the primary-member law. AOSP 2.2
    // dvmJarFileOpen looks up exactly "classes.dex"; a secondary entry
    // is never a substitute primary. When the APK carries DEX members
    // but no classes.dex, has_primary_dex stays false and
    // dex_inventory_error carries the exact reason (the engine's DEX
    // stage then fails honestly instead of silently sorting
    // classes2.dex into slot 0).
    bool has_primary_dex = false;
    std::string dex_inventory_error;
    std::vector<std::string> dex_files;
    std::vector<std::string> native_libraries;
    std::vector<std::string> resource_files;
    
    // All entries in ZIP
    std::vector<std::string> all_entries;
    
    // Validation
    bool is_valid = false;
    std::string validation_error;
};

// ZIP local file header structure (simplified)
#pragma pack(push, 1)
struct ZipLocalFileHeader {
    uint32_t signature;        // 0x04034b50 "PK\x03\x04"
    uint16_t version_needed;
    uint16_t flags;
    uint16_t compression_method;
    uint16_t last_mod_time;
    uint16_t last_mod_date;
    uint32_t crc32;
    uint32_t compressed_size;
    uint32_t uncompressed_size;
    uint16_t file_name_length;
    uint16_t extra_field_length;
};
#pragma pack(pop)

// ZIP central directory entry (simplified)
#pragma pack(push, 1)
struct ZipCentralDirEntry {
    uint32_t signature;        // 0x02014b50 "PK\x01\x02"
    uint16_t version_made_by;
    uint16_t version_needed;
    uint16_t flags;
    uint16_t compression_method;
    uint16_t last_mod_time;
    uint16_t last_mod_date;
    uint32_t crc32;
    uint32_t compressed_size;
    uint32_t uncompressed_size;
    uint16_t file_name_length;
    uint16_t extra_field_length;
    uint16_t file_comment_length;
    uint16_t disk_number_start;
    uint16_t internal_file_attributes;
    uint32_t external_file_attributes;
    uint32_t relative_offset_local_header;
};
#pragma pack(pop)

// End of central directory record
#pragma pack(push, 1)
struct ZipEndOfCentralDir {
    uint32_t signature;        // 0x06054b50 "PK\x05\x06"
    uint16_t disk_number;
    uint16_t disk_with_central_dir;
    uint16_t num_entries_on_disk;
    uint16_t num_entries_central_dir;
    uint32_t central_dir_size;
    uint32_t central_dir_offset;
    uint16_t comment_length;
};
#pragma pack(pop)

// Entry in ZIP archive
struct ZipEntry {
    std::string name;
    uint32_t compressed_size = 0;
    uint32_t uncompressed_size = 0;
    uint16_t compression_method = 0;
    uint32_t crc32 = 0;
    uint32_t offset = 0;  // Offset to local file header
    bool is_directory = false;
    // ── C9-2 (CODER 9) — AssetFileDescriptor data-offset law ────────────
    // AOSP AssetManager.openFd (AssetManager2.java → Asset, APPNOTE.TXT
    // §4.3.7): an uncompressed entry is addressable at the offset of its
    // DATA, not of its local file header. data_offset = LFH offset + 30 +
    // LFH file_name_length + LFH extra_field_length — resolved from the
    // LOCAL header because LFH and CDE extra fields may legally differ
    // (APPNOTE.TXT §4.4.11). has_data_offset=false means the LFH could not
    // be validated (hostile/truncated archive) and consumers must not
    // pretend the offset is the data (honest-miss law).
    uint64_t data_offset = 0;
    bool has_data_offset = false;
};

// Callback for progress reporting
using ProgressCallback = std::function<void(const std::string& stage, int percent)>;

/**
 * Main APK Parser class
 * 
 * Usage:
 *   ApkParser parser;
 *   auto result = parser.parse("HelloWorld.apk");
 *   if (result.is_valid) { ... }
 */
class ApkParser {
public:
    ApkParser();
    ~ApkParser();
    
    // Parse APK file and extract metadata
    ApkInfo parse(const std::string& path);
    
    // Parse with progress callback
    ApkInfo parse(const std::string& path, ProgressCallback callback);
    
    // Extract a specific entry from the APK
    std::vector<uint8_t> extract_entry(const std::string& apk_path, const std::string& entry_name);
    
    // Extract to memory using pre-loaded data
    std::vector<uint8_t> extract_entry_from_memory(const std::vector<uint8_t>& apk_data, const std::string& entry_name);

    // EXP-038 (BLOCKER-023): Extract using cached APK data.
    // After parse() is called, the APK data and central directory entries
    // are cached. This method uses the cache for O(1) entry lookup instead
    // of re-parsing the entire central directory on every extraction.
    // Returns empty vector if entry not found or if parse() was never called.
    std::vector<uint8_t> extract_entry_cached(const std::string& entry_name);
    // CYCLE-E (§7): list entries from the ALREADY-PARSED APK cache (no
    // filesystem re-read). Prefix filter e.g. "assets/"; empty prefix = all.
    std::vector<ZipEntry> list_entries_cached(const std::string& prefix = "") const;
    
    // EXP-038 (BLOCKER-023): Check if cached APK data is available.
    bool has_cached_data() const { return !cached_apk_data_.empty(); }
    
    // EXP-038 (BLOCKER-024): Get list of DEX files found during parse.
    const std::vector<std::string>& get_cached_dex_files() const { return cached_dex_files_; }
    
    // List all entries in APK
    std::vector<ZipEntry> list_entries(const std::string& path);
    
    // Validate APK structure
    ApkError validate(const std::string& path);
    
    // Get last error message
    std::string get_last_error() const { return last_error_; }
    
    // Set verbose logging
    void set_verbose(bool verbose) { verbose_ = verbose; }

private:
    // Internal methods
    bool read_file_to_memory(const std::string& path, std::vector<uint8_t>& buffer);
    ApkInfo parse_apk_data(const std::vector<uint8_t>& data, const std::string& path);
    
    // ZIP parsing
    bool find_end_of_central_dir(const std::vector<uint8_t>& data, size_t& eocd_offset);
    bool parse_central_directory(const std::vector<uint8_t>& data, size_t eocd_offset, 
                                 std::vector<ZipEntry>& entries);
    bool parse_local_file_header(const std::vector<uint8_t>& data, size_t offset, ZipEntry& entry);
    
    // Data extraction (with zlib decompression)
    std::vector<uint8_t> decompress_data(const std::vector<uint8_t>& compressed, 
                                         uint32_t compressed_size, 
                                         uint32_t uncompressed_size,
                                         uint16_t method);
    
    // EXP-094 (CM-021): central-directory-driven extraction — used by both
    // extract_entry_from_memory and extract_entry_cached. Reads the local
    // file header ONLY for the data offset (file_name_length + extra_field_length
    // may differ between LFH and CDE per APPNOTE.TXT §4.4.10/§4.4.11). The
    // sizes/method/crc come from the ZipEntry (already populated from the
    // central directory, which is the authoritative source).
    std::vector<uint8_t> extract_entry_using_central_dir_(
        const std::vector<uint8_t>& apk_data, const ZipEntry& entry);
    
    // Manifest analysis (delegates to manifest_reader)
    void analyze_manifest(const std::vector<uint8_t>& manifest_data, ApkInfo& info);
    
    // Helper methods
    static std::string extract_filename(const std::string& path);
    std::vector<ZipEntry> list_entries_from_data(const std::vector<uint8_t>& data);
    
    // Logging
    void log(const std::string& message);
    
    std::string last_error_;
    bool verbose_ = false;

    // EXP-038 (BLOCKER-023): Cached APK data for fast entry extraction.
    // After parse() is called, the entire APK file data is kept in memory
    // and the central directory entries are cached in a map for O(1) lookup.
    // This avoids re-parsing 11,531 ZIP entries on every extract_entry call.
    std::vector<uint8_t> cached_apk_data_;
    std::map<std::string, ZipEntry> cached_entries_;
    std::vector<std::string> cached_dex_files_;  // EXP-038 (BLOCKER-024)
};

} // namespace apk
} // namespace miniandroid

#endif // MINIANDROID_APK_PARSER_H
