// #835 Slice 1 (finding A) — APK/Manifest INGRESS TRUTH law test.
//
// DEFECT (source-confirmed at main f896abd26, then executed here):
//   ApkParser::parse_apk_data() set info.is_valid = true UNCONDITIONALLY
//   after the manifest block (apk_parser.cpp:319). An unextractable
//   manifest (entry present, 0 bytes out) and an identity-less decode
//   only set the S20 parse_failure_stage LABEL — validity still ended
//   true, stage_load_apk() then emitted APK_LOADED + MANIFEST_PARSED as
//   CONFIRMED, and ACTIVITY_RESOLVED carried an EMPTY component name for
//   no-launcher APKs. ManifestReader's binary-AXML loop broke on
//   malformed chunks and STILL finished parse_success=true.
//
// THE LAWS PINNED HERE (post-fix green; the pre-fix binary fails
// A1/A2/A3/A4/A5/A6/A9):
//   A1  missing manifest entry        → invalid, MISSING_ENTRY
//   A2  entry present, 0 bytes out   → invalid, FAILED (fail-closed,
//                                      was: valid + MANIFEST_PARSED OK)
//   A3  garbage non-AXML bytes       → invalid, FAILED
//   A4  truncated before any element → invalid, FAILED
//   A5  undecodable string pool      → invalid, FAILED
//   A6  decoded but NO package id    → invalid, FAILED (AOSP
//                                      PackageParser: "no package name")
//   A7  valid APK, NO launchable
//       activity                     → VALID (DECODED) — NOT corrupt;
//                                      the engine classifies
//                                      NO_LAUNCH_COMPONENT instead of a
//                                      confirmed empty ACTIVITY_RESOLVED
//   A8  full launcher chain          → VALID, DECODED, main activity
//                                      resolved (positive control)
//   A9  elements decoded, trailing
//       truncation                   → VALID, PARTIAL (never a silent
//                                      clean DECODED)
//   A10 real-APK regression wall     → known-good APK still DECODED
//                                      (guards over-tightening; env
//                                      M835_REAL_APK selects the APK)
//
// Every fixture is a real STORED-zip APK crafted in-memory (the m26/m27
// law-test pattern) — deterministic, no network, no emulator.
#include "../src/apk/apk_parser.h"
#include "../src/apk/manifest_reader.h"

#include <cstdlib>
#include <cstring>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

using miniandroid::apk::ApkInfo;
using miniandroid::apk::ApkParser;
using miniandroid::apk::ManifestInfo;
using miniandroid::apk::ManifestReader;

static int g_pass = 0, g_fail = 0;
static void check(bool ok, const std::string& what) {
    if (ok) { g_pass++; std::cout << "  PASS  " << what << "\n"; }
    else    { g_fail++; std::cout << "  FAIL  " << what << "\n"; }
}
static bool contains(const std::string& hay, const char* needle) {
    return hay.find(needle) != std::string::npos;
}

// ── minimal STORED-ZIP writer (the m26/m27 law pattern) ──────────────────
static void put16z(std::vector<uint8_t>& b, uint16_t v) {
    b.push_back(v & 0xFF); b.push_back((v >> 8) & 0xFF);
}
static void put32z(std::vector<uint8_t>& b, uint32_t v) {
    b.push_back(v & 0xFF); b.push_back((v >> 8) & 0xFF);
    b.push_back((v >> 16) & 0xFF); b.push_back((v >> 24) & 0xFF);
}
static std::vector<uint8_t> craft_stored_zip(
        const std::vector<std::pair<std::string, std::vector<uint8_t>>>& entries) {
    std::vector<uint8_t> out;
    std::vector<uint32_t> lfh_off;
    for (const auto& [name, data] : entries) {
        lfh_off.push_back((uint32_t)out.size());
        put32z(out, 0x04034b50u);
        put16z(out, 20); put16z(out, 0); put16z(out, 0);
        put16z(out, 0); put16z(out, 0);      // method=STORED
        put32z(out, 0);                      // crc32 (unchecked)
        put32z(out, (uint32_t)data.size());
        put32z(out, (uint32_t)data.size());
        put16z(out, (uint16_t)name.size()); put16z(out, 0);
        out.insert(out.end(), name.begin(), name.end());
        out.insert(out.end(), data.begin(), data.end());
    }
    const uint32_t cd_start = (uint32_t)out.size();
    for (size_t i = 0; i < entries.size(); i++) {
        const auto& [name, data] = entries[i];
        put32z(out, 0x02014b50u);
        put16z(out, 20); put16z(out, 20); put16z(out, 0); put16z(out, 0);
        put16z(out, 0); put16z(out, 0);
        put32z(out, 0); put32z(out, (uint32_t)data.size());
        put32z(out, (uint32_t)data.size());
        put16z(out, (uint16_t)name.size()); put16z(out, 0); put16z(out, 0);
        put16z(out, 0); put16z(out, 0); put32z(out, 0);
        put32z(out, lfh_off[i]);
        out.insert(out.end(), name.begin(), name.end());
    }
    const uint32_t cd_size = (uint32_t)out.size() - cd_start;
    const uint16_t n = (uint16_t)entries.size();
    put32z(out, 0x06054b50u);
    put16z(out, 0); put16z(out, 0);
    put16z(out, n); put16z(out, n);
    put32z(out, cd_size); put32z(out, cd_start); put16z(out, 0);
    return out;
}

// Write a fixture to disk and parse it through the PUBLIC parse() path
// (the m27 law-test pattern — parse_apk_data is private by design).
static bool write_file(const std::string& path, const std::vector<uint8_t>& bytes) {
    std::ofstream f(path, std::ios::binary | std::ios::trunc);
    if (!f) return false;
    f.write(reinterpret_cast<const char*>(bytes.data()), (std::streamsize)bytes.size());
    return f.good();
}
static const std::string kFixtureDir = "/tmp/m835_ingress";

// ── binary-AXML writer (AOSP ResourceTypes.h layouts, UTF-8 pool) ────────
static const uint32_t NO_INDEX = 0xFFFFFFFFu;

struct AxmlAttrSpec {
    uint32_t name_idx;    // pool index of the attribute NAME
    uint8_t  data_type;   // AOSP Res_value dataType (0x03 = STRING)
    uint32_t data;        // STRING: pool index of the value
};

// One pool: element names, attribute names and STRING values share it.
static std::vector<uint8_t> craft_string_pool(const std::vector<std::string>& strings) {
    std::vector<uint8_t> data;
    std::vector<uint32_t> offs;
    for (const auto& s : strings) {
        offs.push_back((uint32_t)data.size());
        data.push_back((uint8_t)s.size());  // u16len (ASCII < 128: 1 byte)
        data.push_back((uint8_t)s.size());  // u8len
        data.insert(data.end(), s.begin(), s.end());
        data.push_back(0);                  // NUL terminator
    }
    const uint32_t header = 28;             // ResStringPool_header
    const uint32_t strings_start = header + (uint32_t)(4 * strings.size());
    const uint32_t chunk = strings_start + (uint32_t)data.size();
    std::vector<uint8_t> out;
    put16z(out, 0x0001);                    // RES_STRING_POOL_TYPE
    put16z(out, (uint16_t)header);
    put32z(out, chunk);
    put32z(out, (uint32_t)strings.size());  // stringCount
    put32z(out, 0);                         // styleCount
    put32z(out, 0x100);                     // flags: UTF8
    put32z(out, strings_start);             // stringsStart
    put32z(out, 0);                         // stylesStart
    for (uint32_t o : offs) put32z(out, o);
    out.insert(out.end(), data.begin(), data.end());
    return out;
}

static std::vector<uint8_t> craft_start_element(uint32_t name_idx,
                                                const std::vector<AxmlAttrSpec>& attrs) {
    const uint32_t header = 16;             // chunk(8) + lineNumber(4) + comment(4)
    const uint32_t body = 20;               // ns/name + attrStart/Size/Count + 3 idx
    const uint32_t chunk = header + body + (uint32_t)(20 * attrs.size());
    std::vector<uint8_t> out;
    put16z(out, 0x0102);                    // RES_XML_START_ELEMENT
    put16z(out, (uint16_t)header);
    put32z(out, chunk);
    put32z(out, 1);                         // lineNumber
    put32z(out, NO_INDEX);                  // comment
    put32z(out, NO_INDEX);                  // namespace
    put32z(out, name_idx);                  // name
    put16z(out, 20);                        // attributeStart (from end of header)
    put16z(out, 20);                        // attributeSize
    put16z(out, (uint16_t)attrs.size());    // attributeCount
    put16z(out, 0xFFFF);                    // idAttributeIndex
    put16z(out, 0xFFFF);                    // classAttributeIndex
    put16z(out, 0xFFFF);                    // styleAttributeIndex
    for (const auto& a : attrs) {
        put32z(out, NO_INDEX);              // attribute namespace
        put32z(out, a.name_idx);            // attribute name
        put32z(out, a.data);                // rawValue (string index)
        put16z(out, 8);                     // Res_value size
        out.push_back(0);                   // res0
        out.push_back(a.data_type);         // dataType
        put32z(out, a.data);                // data
    }
    return out;
}

// #835 Slice 1 continuation: START_ELEMENT with FULL control over the
// header fields — the boundary-law fixtures need deliberately lawless
// values (truncated attr arrays, out-of-node attribute_start, undersized
// attribute_size, undersized header_size).
static std::vector<uint8_t> craft_start_element_lawless(
        uint32_t name_idx, uint16_t header_size, uint16_t attr_start,
        uint16_t attr_size, uint16_t attr_count,
        size_t attr_bytes_present) {
    // chunk size covers exactly the bytes we ACTUALLY provide — which may
    // be fewer than attr_count * attr_size declares (the truncation law).
    const uint32_t body_bytes = 20;  // the fixed attrExt body (after node hdr)
    const uint32_t fixed = header_size > 16 ? header_size : 16;
    const uint32_t chunk =
        fixed + (attr_start > body_bytes ? attr_start : body_bytes) +
        (uint32_t)attr_bytes_present;
    std::vector<uint8_t> out;
    put16z(out, 0x0102);                    // RES_XML_START_ELEMENT
    put16z(out, header_size);               // may be lawless (< 16)
    put32z(out, chunk);
    put32z(out, 1);                         // lineNumber
    put32z(out, NO_INDEX);                  // comment
    put32z(out, NO_INDEX);                  // namespace
    put32z(out, name_idx);                  // name
    put16z(out, attr_start);                // may point outside the node
    put16z(out, attr_size);                 // may be < 20
    put16z(out, attr_count);                // may exceed available records
    put16z(out, 0xFFFF); put16z(out, 0xFFFF); put16z(out, 0xFFFF);
    // padding between the fixed body and the declared attribute array
    const uint32_t fixed_end = 16 + body_bytes;  // node hdr + attrExt body
    const uint32_t array_at = fixed + attr_start;
    for (uint32_t p = fixed_end; p < array_at; p++) out.push_back(0x00);
    for (size_t b = 0; b < attr_bytes_present; b++) out.push_back(0x11);
    return out;
}

static std::vector<uint8_t> craft_end_element(uint32_t name_idx) {
    std::vector<uint8_t> out;
    put16z(out, 0x0103);                    // RES_XML_END_ELEMENT
    put16z(out, 16);
    put32z(out, 24);
    put32z(out, 1); put32z(out, NO_INDEX);
    put32z(out, NO_INDEX); put32z(out, name_idx);
    return out;
}

// Assemble the AXML file: 8-byte outer wrapper + chunks.
static std::vector<uint8_t> craft_axml(
        const std::vector<std::string>& strings,
        const std::vector<std::vector<uint8_t>>& chunks,
        uint32_t extra_trailing_garbage = 0) {
    std::vector<uint8_t> body;
    for (const auto& c : chunks)
        body.insert(body.end(), c.begin(), c.end());
    std::vector<uint8_t> out;
    put16z(out, 0x0003);                    // RES_XML_TYPE
    put16z(out, 8);                         // header_size
    put32z(out, 8 + (uint32_t)body.size()); // file size (no trailing garbage)
    out.insert(out.end(), body.begin(), body.end());
    for (uint32_t i = 0; i < extra_trailing_garbage; i++)
        out.push_back(0xA5);                // undecodable trailing bytes
    return out;
}

// Shorthand pool indexes for the shared positive-control pool.
struct AxmlPool {
    std::vector<std::string> s;
    std::vector<uint8_t> pool_chunk;
    explicit AxmlPool(std::vector<std::string> strings)
        : s(std::move(strings)), pool_chunk(craft_string_pool(s)) {}
    uint32_t idx(const std::string& v) const {
        for (size_t i = 0; i < s.size(); i++)
            if (s[i] == v) return (uint32_t)i;
        return NO_INDEX;
    }
};

int main() {
    using MO = ApkInfo::ManifestOutcome;
    using PFS = ApkInfo::ParseFailureStage;
    (void)system(("mkdir -p " + kFixtureDir).c_str());

    // ── A0: ManifestReader direct gates ─────────────────────────────────
    {
        ManifestReader r;
        ManifestInfo mi = r.parse({});
        check(!mi.parse_success, "A0a empty manifest data fails the reader");
        check(mi.error_message.find("Empty") != std::string::npos,
              "A0b empty-data failure carries a reason");
        std::vector<uint8_t> garbage(32, 0xEE);
        mi = r.parse(garbage);
        check(!mi.parse_success, "A0c garbage bytes fail the reader (bad magic)");
    }

    // ── A1: missing manifest entry ──────────────────────────────────────
    {
        auto zip = craft_stored_zip({
            {"classes.dex", {'d', 'e', 'x', '\n', 0, 0, 0, 1}},
        });
        ApkParser parser;
        const std::string apk = kFixtureDir + "/a1_missing_manifest.apk";
        check(write_file(apk, zip), "A1 fixture written");
        ApkInfo info = parser.parse(apk);
        check(!info.is_valid, "A1a missing-manifest APK is INVALID");
        check(info.manifest_outcome == MO::MISSING_ENTRY, "A1b outcome=MISSING_ENTRY");
        check(info.parse_failure_stage == PFS::MANIFEST_DECODE, "A1c failure stage labeled");
        check(!info.validation_error.empty(), "A1d validation_error non-empty");
    }

    // ── A2: entry present, extraction yields 0 bytes (fail-closed) ──────
    {
        auto zip = craft_stored_zip({
            {"AndroidManifest.xml", {}},
            {"classes.dex", {'d', 'e', 'x', '\n', 0, 0, 0, 1}},
        });
        ApkParser parser;
        const std::string apk = kFixtureDir + "/a2_zero_byte_manifest.apk";
        check(write_file(apk, zip), "A2 fixture written");
        ApkInfo info = parser.parse(apk);
        check(!info.is_valid, "A2a zero-byte-manifest APK is INVALID (was: valid)");
        check(info.manifest_outcome == MO::FAILED, "A2b outcome=FAILED");
        check(contains(info.manifest_error, "0 bytes"),
              "A2c manifest_error names the unextractable entry");
        check(!info.validation_error.empty(), "A2d validation_error non-empty");
    }

    // ── A3: garbage non-AXML manifest bytes ─────────────────────────────
    {
        std::vector<uint8_t> garbage(64, 0xEE);
        auto zip = craft_stored_zip({
            {"AndroidManifest.xml", garbage},
            {"classes.dex", {'d', 'e', 'x', '\n', 0, 0, 0, 1}},
        });
        ApkParser parser;
        const std::string apk = kFixtureDir + "/a3_garbage_manifest.apk";
        check(write_file(apk, zip), "A3 fixture written");
        ApkInfo info = parser.parse(apk);
        check(!info.is_valid, "A3a garbage-manifest APK is INVALID");
        check(info.manifest_outcome == MO::FAILED, "A3b outcome=FAILED");
        check(!info.manifest_error.empty(), "A3c manifest_error carries the reader reason");
    }

    // ── A4: valid AXML header, truncated before any element ─────────────
    {
        std::vector<uint8_t> header;
        put16z(header, 0x0003); put16z(header, 8);
        put32z(header, 0x1000);               // declared size far beyond the file
        std::vector<uint8_t> chunk_hdr;
        put16z(chunk_hdr, 0x0102);            // claims a START_ELEMENT...
        put16z(chunk_hdr, 16);
        put32z(chunk_hdr, 0x1000);            // ...with a size past EOF
        auto axml = header;
        axml.insert(axml.end(), chunk_hdr.begin(), chunk_hdr.end());
        auto zip = craft_stored_zip({
            {"AndroidManifest.xml", axml},
            {"classes.dex", {'d', 'e', 'x', '\n', 0, 0, 0, 1}},
        });
        ApkParser parser;
        const std::string apk = kFixtureDir + "/a4_truncated_manifest.apk";
        check(write_file(apk, zip), "A4 fixture written");
        ApkInfo info = parser.parse(apk);
        check(!info.is_valid, "A4a truncated-before-elements APK is INVALID");
        check(info.manifest_outcome == MO::FAILED, "A4b outcome=FAILED");
        check(contains(info.manifest_error, "truncated") ||
              contains(info.manifest_error, "no start elements"),
              "A4c manifest_error names the truncation");
    }

    // ── A5: chunk-level valid pool, structurally undecodable ────────────
    {
        std::vector<uint8_t> pool;
        put16z(pool, 0x0001); put16z(pool, 28);
        put32z(pool, 36);                     // chunk size = header + 8 bytes
        put32z(pool, 0x20000000);             // stringCount → offsets overrun
        put32z(pool, 0); put32z(pool, 0x100); put32z(pool, 28); put32z(pool, 0);
        pool.push_back(0); pool.push_back(0); pool.push_back(0); pool.push_back(0);
        pool.push_back(0); pool.push_back(0); pool.push_back(0); pool.push_back(0);
        auto axml = craft_axml({}, {pool});
        auto zip = craft_stored_zip({
            {"AndroidManifest.xml", axml},
            {"classes.dex", {'d', 'e', 'x', '\n', 0, 0, 0, 1}},
        });
        ApkParser parser;
        const std::string apk = kFixtureDir + "/a5_bad_pool.apk";
        check(write_file(apk, zip), "A5 fixture written");
        ApkInfo info = parser.parse(apk);
        check(!info.is_valid, "A5a undecodable-string-pool APK is INVALID");
        check(info.manifest_outcome == MO::FAILED, "A5b outcome=FAILED");
        check(contains(info.manifest_error, "string pool"),
              "A5c manifest_error names the string-pool failure");
    }

    // ── A6: decodes, but no package identity ────────────────────────────
    {
        AxmlPool pool({"manifest", "versionName", "1.0"});
        auto axml = craft_axml(pool.s, {
            pool.pool_chunk,
            craft_start_element(pool.idx("manifest"),
                                {{pool.idx("versionName"), 0x03, pool.idx("1.0")}}),
            craft_end_element(pool.idx("manifest")),
        });
        auto zip = craft_stored_zip({
            {"AndroidManifest.xml", axml},
            {"classes.dex", {'d', 'e', 'x', '\n', 0, 0, 0, 1}},
        });
        ApkParser parser;
        const std::string apk = kFixtureDir + "/a6_no_identity.apk";
        check(write_file(apk, zip), "A6 fixture written");
        ApkInfo info = parser.parse(apk);
        check(!info.is_valid, "A6a identity-less manifest APK is INVALID (was: valid+label)");
        check(info.manifest_outcome == MO::FAILED, "A6b outcome=FAILED");
        check(contains(info.manifest_error, "package identity"),
              "A6c manifest_error names the missing identity");
    }

    // ── A7: valid APK, NO launchable activity ───────────────────────────
    {
        AxmlPool pool({"manifest", "package", "com.example.nolaunch",
                       "application"});
        auto axml = craft_axml(pool.s, {
            pool.pool_chunk,
            craft_start_element(pool.idx("manifest"),
                                {{pool.idx("package"), 0x03, pool.idx("com.example.nolaunch")}}),
            craft_start_element(pool.idx("application"), {}),
            craft_end_element(pool.idx("application")),
            craft_end_element(pool.idx("manifest")),
        });
        auto zip = craft_stored_zip({
            {"AndroidManifest.xml", axml},
            {"classes.dex", {'d', 'e', 'x', '\n', 0, 0, 0, 1}},
        });
        ApkParser parser;
        const std::string apk = kFixtureDir + "/a7_no_launcher.apk";
        check(write_file(apk, zip), "A7 fixture written");
        ApkInfo info = parser.parse(apk);
        check(info.is_valid, "A7a no-launcher APK stays VALID (not corrupt)");
        check(info.manifest_outcome == MO::DECODED, "A7b outcome=DECODED");
        check(info.package_name == "com.example.nolaunch", "A7c package identity decoded");
        check(info.main_activity_full.empty(),
              "A7d no launchable activity → empty name (NO_LAUNCH_COMPONENT input)");
    }

    // ── A8: positive control — full launcher chain ───────────────────────
    {
        AxmlPool pool({"manifest", "package", "com.example.positive",
                       "application", "activity", "name", ".MainActivity",
                       "intent-filter", "action", "android.intent.action.MAIN",
                       "category", "android.intent.category.LAUNCHER"});
        auto axml = craft_axml(pool.s, {
            pool.pool_chunk,
            craft_start_element(pool.idx("manifest"),
                                {{pool.idx("package"), 0x03, pool.idx("com.example.positive")}}),
            craft_start_element(pool.idx("application"), {}),
            craft_start_element(pool.idx("activity"),
                                {{pool.idx("name"), 0x03, pool.idx(".MainActivity")}}),
            craft_start_element(pool.idx("intent-filter"), {}),
            craft_start_element(pool.idx("action"),
                                {{pool.idx("name"), 0x03, pool.idx("android.intent.action.MAIN")}}),
            craft_end_element(pool.idx("action")),
            craft_start_element(pool.idx("category"),
                                {{pool.idx("name"), 0x03, pool.idx("android.intent.category.LAUNCHER")}}),
            craft_end_element(pool.idx("category")),
            craft_end_element(pool.idx("intent-filter")),
            craft_end_element(pool.idx("activity")),
            craft_end_element(pool.idx("application")),
            craft_end_element(pool.idx("manifest")),
        });
        auto zip = craft_stored_zip({
            {"AndroidManifest.xml", axml},
            {"classes.dex", {'d', 'e', 'x', '\n', 0, 0, 0, 1}},
        });
        ApkParser parser;
        const std::string apk = kFixtureDir + "/a8_positive.apk";
        check(write_file(apk, zip), "A8 fixture written");
        ApkInfo info = parser.parse(apk);
        check(info.is_valid, "A8a positive-control APK is VALID");
        check(info.manifest_outcome == MO::DECODED, "A8b outcome=DECODED (clean)");
        check(info.package_name == "com.example.positive", "A8c package identity decoded");
        check(info.main_activity_full == "com.example.positive.MainActivity",
              "A8d launcher activity resolved with the AOSP name law");
    }

    // ── A9: elements decoded, then trailing truncation → PARTIAL ────────
    {
        AxmlPool pool({"manifest", "package", "com.example.partial",
                       "application"});
        auto base = craft_axml(pool.s, {
            pool.pool_chunk,
            craft_start_element(pool.idx("manifest"),
                                {{pool.idx("package"), 0x03, pool.idx("com.example.partial")}}),
            craft_start_element(pool.idx("application"), {}),
            craft_end_element(pool.idx("application")),
            craft_end_element(pool.idx("manifest")),
        });
        auto axml = base;
        axml.push_back(0xA5); axml.push_back(0xA5); axml.push_back(0xA5);
        axml.push_back(0xA5); axml.push_back(0xA5);  // < 8 trailing bytes
        auto zip = craft_stored_zip({
            {"AndroidManifest.xml", axml},
            {"classes.dex", {'d', 'e', 'x', '\n', 0, 0, 0, 1}},
        });
        ApkParser parser;
        const std::string apk = kFixtureDir + "/a9_partial.apk";
        check(write_file(apk, zip), "A9 fixture written");
        ApkInfo info = parser.parse(apk);
        check(info.is_valid, "A9a usable-decode APK stays VALID");
        check(info.manifest_outcome == MO::PARTIAL,
              "A9b outcome=PARTIAL (never a silent clean DECODED)");
        check(!info.manifest_error.empty(), "A9c PARTIAL carries the loss reason");
        check(info.package_name == "com.example.partial", "A9d identity survived the loss");
    }

    // ── A10: real-APK regression wall (opt-in via M835_REAL_APK) ────────
    {
        const char* real = std::getenv("M835_REAL_APK");
        if (real && *real) {
            std::ifstream f(real, std::ios::binary);
            if (!f) {
                check(false, std::string("A10 cannot open M835_REAL_APK=") + real);
            } else {
                std::vector<uint8_t> bytes((std::istreambuf_iterator<char>(f)),
                                           std::istreambuf_iterator<char>());
                ApkParser parser;
                ApkInfo info = parser.parse(real);
                check(info.is_valid, "A10a real known-good APK stays valid");
                check(info.manifest_outcome == MO::DECODED,
                      "A10b real known-good APK decodes CLEAN (no over-tightening)");
            }
        } else {
            std::cout << "  SKIP  A10 real-APK wall (set M835_REAL_APK to enable)\n";
        }
    }

    // ── A11: attribute_count exceeds the available attribute records ───
    {
        AxmlPool pool({"manifest", "package", "com.example.attrcut",
                       "application"});
        // The application node DECLARES 3 attributes but the chunk carries
        // room for exactly 1 — the old loop broke silently and the element
        // still "successfully" decoded with a partial attribute set.
        auto axml = craft_axml(pool.s, {
            pool.pool_chunk,
            craft_start_element(pool.idx("manifest"),
                                {{pool.idx("package"), 0x03, pool.idx("com.example.attrcut")}}),
            craft_start_element_lawless(pool.idx("application"), 16, 20, 20,
                                        /*attr_count=*/3,
                                        /*attr_bytes_present=*/20),
            craft_end_element(pool.idx("application")),
            craft_end_element(pool.idx("manifest")),
        });
        auto zip = craft_stored_zip({
            {"AndroidManifest.xml", axml},
            {"classes.dex", {'d', 'e', 'x', '\n', 0, 0, 0, 1}},
        });
        ApkParser parser;
        const std::string apk = kFixtureDir + "/a11_attr_count_overrun.apk";
        check(write_file(apk, zip), "A11 fixture written");
        ApkInfo info = parser.parse(apk);
        check(info.is_valid, "A11a attr-overrun APK stays VALID (usable decode)");
        check(info.manifest_outcome == MO::PARTIAL,
              "A11b outcome=PARTIAL (was: silent clean DECODED)");
        check(contains(info.manifest_error, "attribute"),
              "A11c manifest_error names the attribute loss");
        check(info.package_name == "com.example.attrcut",
              "A11d the intact manifest element's identity survived");
    }

    // ── A12: attribute_start points outside the node ────────────────────
    {
        AxmlPool pool({"manifest", "package", "com.example.attrout",
                       "application"});
        auto axml = craft_axml(pool.s, {
            pool.pool_chunk,
            craft_start_element(pool.idx("manifest"),
                                {{pool.idx("package"), 0x03, pool.idx("com.example.attrout")}}),
            craft_start_element_lawless(pool.idx("application"), 16, 200, 20,
                                        /*attr_count=*/1,
                                        /*attr_bytes_present=*/0),
            craft_end_element(pool.idx("application")),
            craft_end_element(pool.idx("manifest")),
        });
        auto zip = craft_stored_zip({
            {"AndroidManifest.xml", axml},
            {"classes.dex", {'d', 'e', 'x', '\n', 0, 0, 0, 1}},
        });
        ApkParser parser;
        const std::string apk = kFixtureDir + "/a12_attr_start_outside.apk";
        check(write_file(apk, zip), "A12 fixture written");
        ApkInfo info = parser.parse(apk);
        check(info.is_valid, "A12a attr-outside APK stays VALID");
        check(info.manifest_outcome == MO::PARTIAL,
              "A12b outcome=PARTIAL (out-of-node attribute_start recorded)");
        check(contains(info.manifest_error, "attribute"),
              "A12c manifest_error names the attribute law violation");
    }

    // ── A13: attribute_size smaller than ResXMLTree_attribute ───────────
    {
        AxmlPool pool({"manifest", "package", "com.example.attrsize",
                       "application"});
        auto axml = craft_axml(pool.s, {
            pool.pool_chunk,
            craft_start_element(pool.idx("manifest"),
                                {{pool.idx("package"), 0x03, pool.idx("com.example.attrsize")}}),
            craft_start_element_lawless(pool.idx("application"), 16, 20, 8,
                                        /*attr_count=*/2,
                                        /*attr_bytes_present=*/40),
            craft_end_element(pool.idx("application")),
            craft_end_element(pool.idx("manifest")),
        });
        auto zip = craft_stored_zip({
            {"AndroidManifest.xml", axml},
            {"classes.dex", {'d', 'e', 'x', '\n', 0, 0, 0, 1}},
        });
        ApkParser parser;
        const std::string apk = kFixtureDir + "/a13_attr_size_invalid.apk";
        check(write_file(apk, zip), "A13 fixture written");
        ApkInfo info = parser.parse(apk);
        check(info.is_valid, "A13a undersized-attribute_size APK stays VALID");
        check(info.manifest_outcome == MO::PARTIAL,
              "A13b outcome=PARTIAL (stride law violation recorded)");
        check(contains(info.manifest_error, "attribute"),
              "A13c manifest_error names the stride law");
    }

    // ── A14: START_ELEMENT header_size < 16 (structurally invalid node) ─
    {
        AxmlPool pool({"manifest", "package", "com.example.hdrsize",
                       "application"});
        auto axml = craft_axml(pool.s, {
            pool.pool_chunk,
            craft_start_element(pool.idx("manifest"),
                                {{pool.idx("package"), 0x03, pool.idx("com.example.hdrsize")}}),
            craft_start_element_lawless(pool.idx("application"), /*header_size=*/8,
                                        20, 20, 0, 0),
            craft_end_element(pool.idx("manifest")),
        });
        auto zip = craft_stored_zip({
            {"AndroidManifest.xml", axml},
            {"classes.dex", {'d', 'e', 'x', '\n', 0, 0, 0, 1}},
        });
        ApkParser parser;
        const std::string apk = kFixtureDir + "/a14_header_size_invalid.apk";
        check(write_file(apk, zip), "A14 fixture written");
        ApkInfo info = parser.parse(apk);
        check(info.is_valid, "A14a invalid-node APK stays VALID (usable prefix)");
        check(info.manifest_outcome == MO::PARTIAL,
              "A14b outcome=PARTIAL (structurally invalid node recorded)");
    }

    // ── A15: valid manifest package + malformed child element ───────────
    {
        AxmlPool pool({"manifest", "package", "com.example.childbad",
                       "application", "activity", "name"});
        auto axml = craft_axml(pool.s, {
            pool.pool_chunk,
            craft_start_element(pool.idx("manifest"),
                                {{pool.idx("package"), 0x03, pool.idx("com.example.childbad")}}),
            craft_start_element(pool.idx("application"), {}),
            // The child declares its name attribute but the record is cut.
            craft_start_element_lawless(pool.idx("activity"), 16, 20, 20,
                                        /*attr_count=*/1,
                                        /*attr_bytes_present=*/0),
            craft_end_element(pool.idx("application")),
            craft_end_element(pool.idx("manifest")),
        });
        auto zip = craft_stored_zip({
            {"AndroidManifest.xml", axml},
            {"classes.dex", {'d', 'e', 'x', '\n', 0, 0, 0, 1}},
        });
        ApkParser parser;
        const std::string apk = kFixtureDir + "/a15_malformed_child.apk";
        check(write_file(apk, zip), "A15 fixture written");
        ApkInfo info = parser.parse(apk);
        check(info.is_valid, "A15a malformed-child APK stays VALID");
        check(info.manifest_outcome == MO::PARTIAL,
              "A15b outcome=PARTIAL (the malformed child is a recorded loss)");
        check(info.package_name == "com.example.childbad",
              "A15c the valid parent identity survived the child loss");
        check(info.main_activity_full.empty(),
              "A15d the truncated activity contributed no launcher");
    }

    // ── A16: RESOURCE_MAP with a truncated id array ─────────────────────
    {
        AxmlPool pool({"manifest", "package", "com.example.resmap",
                       "application"});
        std::vector<uint8_t> resmap;
        put16z(resmap, 0x0180);            // RES_XML_RESOURCE_MAP_TYPE
        put16z(resmap, 8);                 // chunk header size
        put32z(resmap, 8 + 5);             // 8-byte header + 5 bytes: NOT 4k
        resmap.push_back(0x01); resmap.push_back(0); resmap.push_back(0);
        resmap.push_back(0);
        resmap.push_back(0xA5);            // the truncated tail byte
        auto axml = craft_axml(pool.s, {
            pool.pool_chunk,
            resmap,
            craft_start_element(pool.idx("manifest"),
                                {{pool.idx("package"), 0x03, pool.idx("com.example.resmap")}}),
            craft_start_element(pool.idx("application"), {}),
            craft_end_element(pool.idx("application")),
            craft_end_element(pool.idx("manifest")),
        });
        auto zip = craft_stored_zip({
            {"AndroidManifest.xml", axml},
            {"classes.dex", {'d', 'e', 'x', '\n', 0, 0, 0, 1}},
        });
        ApkParser parser;
        const std::string apk = kFixtureDir + "/a16_resmap_truncated.apk";
        check(write_file(apk, zip), "A16 fixture written");
        ApkInfo info = parser.parse(apk);
        check(info.is_valid, "A16a truncated-RESOURCE_MAP APK stays VALID");
        check(info.manifest_outcome == MO::PARTIAL,
              "A16b outcome=PARTIAL (the failed sub-parser is no longer ignored)");
        check(contains(info.manifest_error, "RESOURCE_MAP"),
              "A16c manifest_error names the RESOURCE_MAP loss");
    }

    // ── A17: plain-XML truncation family (finding D) ────────────────────
    {
        // (a) elements decoded, then a truncated final tag
        const char* a17a_txt =
            "<manifest package=\"com.example.plaint\">"
            "<application></application></manifest";
        {
            auto zip = craft_stored_zip({
                {"AndroidManifest.xml",
                 std::vector<uint8_t>(a17a_txt, a17a_txt + strlen(a17a_txt))},
                {"classes.dex", {'d', 'e', 'x', '\n', 0, 0, 0, 1}},
            });
            ApkParser parser;
            const std::string apk = kFixtureDir + "/a17a_plain_truncated_tag.apk";
            check(write_file(apk, zip), "A17a fixture written");
            ApkInfo info = parser.parse(apk);
            check(info.is_valid, "A17a-1 truncated-tag plain XML stays VALID");
            check(info.manifest_outcome == MO::PARTIAL,
                  "A17a-2 outcome=PARTIAL (truncated tag recorded — was: clean)");
            check(info.package_name == "com.example.plaint",
                  "A17a-3 the decoded identity survived");
        }
        // (b) comment-only document: zero start tags
        const char* a17b_txt = "<!-- a manifest with no elements at all -->";
        {
            auto zip = craft_stored_zip({
                {"AndroidManifest.xml",
                 std::vector<uint8_t>(a17b_txt, a17b_txt + strlen(a17b_txt))},
                {"classes.dex", {'d', 'e', 'x', '\n', 0, 0, 0, 1}},
            });
            ApkParser parser;
            const std::string apk = kFixtureDir + "/a17b_plain_comment_only.apk";
            check(write_file(apk, zip), "A17b fixture written");
            ApkInfo info = parser.parse(apk);
            check(!info.is_valid, "A17b-1 comment-only plain XML is INVALID");
            check(info.manifest_outcome == MO::FAILED,
                  "A17b-2 outcome=FAILED (comments are not elements)");
        }
        // (c) valid elements, then an unclosed comment
        const char* a17c_txt =
            "<manifest package=\"com.example.plainc\">"
            "<application></application></manifest><!-- dangling";
        {
            auto zip = craft_stored_zip({
                {"AndroidManifest.xml",
                 std::vector<uint8_t>(a17c_txt, a17c_txt + strlen(a17c_txt))},
                {"classes.dex", {'d', 'e', 'x', '\n', 0, 0, 0, 1}},
            });
            ApkParser parser;
            const std::string apk = kFixtureDir + "/a17c_plain_unclosed_comment.apk";
            check(write_file(apk, zip), "A17c fixture written");
            ApkInfo info = parser.parse(apk);
            check(info.is_valid, "A17c-1 unclosed-comment plain XML stays VALID");
            check(info.manifest_outcome == MO::PARTIAL,
                  "A17c-2 outcome=PARTIAL (unclosed comment recorded)");
        }
    }

    // ── A18: outer declared-size extent law (finding C) ─────────────────
    {
        AxmlPool pool({"manifest", "package", "com.example.extent",
                       "application"});
        auto base = craft_axml(pool.s, {
            pool.pool_chunk,
            craft_start_element(pool.idx("manifest"),
                                {{pool.idx("package"), 0x03, pool.idx("com.example.extent")}}),
            craft_start_element(pool.idx("application"), {}),
            craft_end_element(pool.idx("application")),
            craft_end_element(pool.idx("manifest")),
        });
        // (a) declared size LARGER than the actual bytes
        {
            auto axml = base;
            const uint32_t declared =
                8 + (uint32_t)(axml.size() - 8) + 100;
            axml[4] = declared & 0xFF;
            axml[5] = (declared >> 8) & 0xFF;
            axml[6] = (declared >> 16) & 0xFF;
            axml[7] = (declared >> 24) & 0xFF;
            auto zip = craft_stored_zip({
                {"AndroidManifest.xml", axml},
                {"classes.dex", {'d', 'e', 'x', '\n', 0, 0, 0, 1}},
            });
            ApkParser parser;
            const std::string apk = kFixtureDir + "/a18a_declared_overrun.apk";
            check(write_file(apk, zip), "A18a fixture written");
            ApkInfo info = parser.parse(apk);
            check(info.is_valid, "A18a-1 declared-overrun APK stays VALID");
            check(info.manifest_outcome == MO::PARTIAL,
                  "A18a-2 outcome=PARTIAL (declared size exceeds actual bytes)");
            check(contains(info.manifest_error, "exceeds"),
                  "A18a-3 manifest_error names the declared-size overrun");
        }
        // (b) declared size SMALLER than the file + trailing garbage
        {
            auto axml = base;
            for (int i = 0; i < 64; i++) axml.push_back(0xA5);
            auto zip = craft_stored_zip({
                {"AndroidManifest.xml", axml},
                {"classes.dex", {'d', 'e', 'x', '\n', 0, 0, 0, 1}},
            });
            ApkParser parser;
            const std::string apk = kFixtureDir + "/a18b_trailing_beyond_declared.apk";
            check(write_file(apk, zip), "A18b fixture written");
            ApkInfo info = parser.parse(apk);
            check(info.is_valid, "A18b-1 trailing-garbage APK stays VALID");
            check(info.manifest_outcome == MO::PARTIAL,
                  "A18b-2 outcome=PARTIAL (bytes beyond the declared extent)");
            check(contains(info.manifest_error, "trailing"),
                  "A18b-3 manifest_error names the trailing bytes");
        }
    }

    std::cout << "\nM835 INGRESS TRUTH: passed=" << g_pass
              << " failed=" << g_fail << "\n";
    return g_fail == 0 ? 0 : 1;
}
