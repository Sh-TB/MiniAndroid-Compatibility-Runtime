// M27 (#582 RUNTIME-STRUCT-003) — the AOSP multidex ENTRY-ORDER law test.
//
// DEFECT (source-confirmed, then executed here): the engine's DEX
// extraction loop sorted entry names LEXICOGRAPHICALLY
// (std::sort on std::string), so an APK with >= 10 dex entries got the
// slot order classes.dex, classes10.dex, classes2.dex, classes3.dex —
// while ART (libdexfile/dex/dex_file_loader.cc, DexFileLoader::Open)
// enumerates NUMERICALLY BY CONSTRUCTION:
//   GetMultiDexZipEntryName(0) == "classes.dex"
//   GetMultiDexZipEntryName(i) == "classes{i+1}.dex"   for i = 1, 2, ...
// with no sort at all. The slot order is execution-visible in
// MiniAndroid because BOTH class-resolution consumers are
// first-slot-wins:
//   - build_class_dex_index raw walk (dalvik_engine_core.cpp):
//       "Only assign if not already mapped (first DEX wins)"
//     → class_to_dex_index_ → current_dex_index_ (per-DEX method_ids /
//     string_ids resolution during bytecode execution) and
//     defining_dex_name_for (S18 R2-4 diagnostics naming).
//   - inject_secondary_dex_classes: the merged ClassInfo table keeps
//     the FIRST slot's definition of a duplicate class ("R8/proguard
//     can produce duplicates" — the code's own words).
// A class defined in BOTH classes2.dex and classes10.dex therefore
// resolved from classes10.dex (lexicographic slot 1) instead of
// classes2.dex (ART element order).
//
// THE REPRODUCER: a crafted STORED-ZIP APK with the mission's
// discriminating entry set — classes.dex, classes2.dex, classes3.dex,
// classes10.dex — where Lcom/dup/X; is defined in BOTH classes2.dex
// (source_file "DupFromClasses2.java") and classes10.dex (source_file
// "DupFromClasses10.java"), the zip entries deliberately stored in a
// HOSTILE order (classes10.dex first) so only the sort — not zip luck
// — can produce the ART element order. Every crafted DEX is a real
// parseable DEX (magic/checksum/header/string_ids/type_ids/class_defs)
// with a slot-identifying marker string in its pool.
//
// LAWS PINNED (post-fix green; the pre-fix binary fails L1b/L4a/L4b/L4c):
//   L1  numeric entry order: extraction slots are exactly
//       classes.dex, classes2.dex, classes3.dex, classes10.dex
//       regardless of zip order (hostile + friendly zip layouts agree).
//   L2  DEX-to-data alignment: slot i's raw bytes are the bytes of the
//       entry named by per_dex_names_[i] (marker strings prove it).
//   L3  class identity: every distinct class maps to its defining slot
//       and the exact entry name.
//   L4  duplicate-class precedence — THE ART LAW: Lcom/dup/X; resolves
//       from classes2.dex, never classes10.dex:
//       (a) class_to_dex_index_[X] == the classes2 slot,
//       (b) defining_dex_name_for(X) == "classes2.dex",
//       (c) the merged ClassInfo for X is the classes2.dex copy
//           (source_file DupFromClasses2.java).
//   L5  merged-table census: inject_secondary_dex_classes injects the
//       4 unseen classes (Second, X, Third, Tenth) and skips exactly 1
//       duplicate (X from classes10.dex).
//   L6  comparator units: classes9 < classes10 < classes2 is FALSE in
//       ART terms (numeric law) — the discriminating pairs, the
//       primary-first law, and the foreign-name tail (classesZ.dex
//       after every numeric entry — a documented MiniAndroid
//       extension; ART never opens such entries at all).
#include "../src/apk/apk_parser.h"
#include "../src/dex/dalvik_engine_impl.h"
#include "../src/dex/dex_parser.h"

#include <zlib.h>

#include <algorithm>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <string>
#include <vector>

using miniandroid::apk::ApkParser;
using miniandroid::apk::compare_dex_entry_names;
using miniandroid::apk::sort_dex_entry_names_numerically;
using miniandroid::dalvik::DalvikExecutionEngine;
using miniandroid::dex::DexParser;

static int g_pass = 0, g_fail = 0;
static void check(bool ok, const std::string& what) {
    if (ok) { g_pass++; std::cout << "  PASS  " << what << "\n"; }
    else    { g_fail++; std::cout << "  FAIL  " << what << "\n"; }
}

// ── minimal STORED-ZIP writer (the m26 law: LFH/CDE/EOCD, crc unchecked) ──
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
        put32z(out, 0x04034b50u);            // LFH sig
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
        put32z(out, 0x02014b50u);            // CDE sig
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

// #835 Slice 1 (finding A) fixture modernization: the zip fixtures used a
// 4-byte garbage AndroidManifest.xml — accepted only while the parser
// fail-open set is_valid=true for ANY manifest. The ingress-truth law now
// rejects it, so the DEX-ordering fixtures carry a REAL minimal AXML
// manifest (package com.example.nolaunch, 250 bytes, crafted by the
// m835_ingress_truth_law_test AXML builder — identical bytes).
static const uint8_t kValidManifestAxml[] = {
    3, 0, 8, 0, 250, 0, 0, 0, 1, 0, 28, 0,
    102, 0, 0, 0, 4, 0, 0, 0, 0, 0, 0, 0,
    0, 1, 0, 0, 44, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 11, 0, 0, 0, 21, 0, 0, 0,
    44, 0, 0, 0, 8, 8, 109, 97, 110, 105, 102, 101,
    115, 116, 0, 7, 7, 112, 97, 99, 107, 97, 103, 101,
    0, 20, 20, 99, 111, 109, 46, 101, 120, 97, 109, 112,
    108, 101, 46, 110, 111, 108, 97, 117, 110, 99, 104, 0,
    11, 11, 97, 112, 112, 108, 105, 99, 97, 116, 105, 111,
    110, 0, 2, 1, 16, 0, 56, 0, 0, 0, 1, 0,
    0, 0, 255, 255, 255, 255, 255, 255, 255, 255, 0, 0,
    0, 0, 20, 0, 20, 0, 1, 0, 255, 255, 255, 255,
    255, 255, 255, 255, 255, 255, 1, 0, 0, 0, 2, 0,
    0, 0, 8, 0, 0, 3, 2, 0, 0, 0, 2, 1,
    16, 0, 36, 0, 0, 0, 1, 0, 0, 0, 255, 255,
    255, 255, 255, 255, 255, 255, 3, 0, 0, 0, 20, 0,
    20, 0, 0, 0, 255, 255, 255, 255, 255, 255, 3, 1,
    16, 0, 24, 0, 0, 0, 1, 0, 0, 0, 255, 255,
    255, 255, 255, 255, 255, 255, 3, 0, 0, 0, 3, 1,
    16, 0, 24, 0, 0, 0, 1, 0, 0, 0, 255, 255,
    255, 255, 255, 255, 255, 255, 0, 0, 0, 0
};

// ── minimal VALID DEX writer ──────────────────────────────────────────────
// Layout: header(0x70) | string_ids | type_ids | class_defs | string data.
// Each class_def carries class_data_off=0 (no methods) — the DexParser and
// build_class_dex_index contracts only need class identity here. A unique
// marker string per DEX proves DEX-to-data alignment at the byte level.
struct DexClassSpec {
    std::string descriptor;   // e.g. "Lcom/dup/X;"
    std::string source_file;  // e.g. "DupFromClasses2.java"
};

static void put_u32(std::vector<uint8_t>& b, size_t off, uint32_t v) {
    b[off]     = v & 0xFF;
    b[off + 1] = (v >> 8) & 0xFF;
    b[off + 2] = (v >> 16) & 0xFF;
    b[off + 3] = (v >> 24) & 0xFF;
}
static void put_u16(std::vector<uint8_t>& b, size_t off, uint16_t v) {
    b[off] = v & 0xFF; b[off + 1] = (v >> 8) & 0xFF;
}

static std::vector<uint8_t> craft_minimal_dex(const std::string& marker,
                                              const std::vector<DexClassSpec>& classes) {
    // String pool: marker + per-class {descriptor, source_file}.
    std::vector<std::string> strings;
    strings.push_back(marker);
    for (const auto& c : classes) {
        strings.push_back(c.descriptor);
        strings.push_back(c.source_file);
    }
    const size_t n_str = strings.size();

    const size_t header_size = 0x70;
    const size_t string_ids_off = header_size;
    const size_t type_ids_off = string_ids_off + n_str * 4;      // 4-aligned
    const size_t class_defs_off = type_ids_off + classes.size() * 4;
    const size_t data_off = class_defs_off + classes.size() * 32;

    // Pre-serialize string data (uleb128 utf16-size + bytes + NUL).
    std::vector<uint8_t> str_data;
    std::vector<uint32_t> str_data_off(n_str);
    for (size_t i = 0; i < n_str; i++) {
        str_data_off[i] = (uint32_t)(data_off + str_data.size());
        const std::string& s = strings[i];
        if (s.size() < 128) {
            str_data.push_back((uint8_t)s.size());  // uleb128 for ASCII len < 128
        } else {
            str_data.push_back((uint8_t)((s.size() & 0x7F) | 0x80));
            str_data.push_back((uint8_t)(s.size() >> 7));
        }
        str_data.insert(str_data.end(), s.begin(), s.end());
        str_data.push_back(0);
    }
    const size_t total = data_off + str_data.size();

    std::vector<uint8_t> d(total, 0);
    const char magic[8] = {'d', 'e', 'x', '\n', '0', '3', '5', '\0'};
    std::memcpy(d.data(), magic, 8);
    put_u32(d, 0x20, (uint32_t)total);   // file_size
    put_u32(d, 0x24, 0x70);              // header_size
    put_u32(d, 0x28, 0x12345678);        // endian_tag
    put_u32(d, 0x38, (uint32_t)n_str);   // string_ids_size
    put_u32(d, 0x3C, (uint32_t)string_ids_off);
    put_u32(d, 0x40, (uint32_t)classes.size());  // type_ids_size
    put_u32(d, 0x44, (uint32_t)type_ids_off);
    // proto/field/method ids: 0 (absent tables are valid)
    put_u32(d, 0x60, (uint32_t)classes.size());  // class_defs_size
    put_u32(d, 0x64, (uint32_t)class_defs_off);

    for (size_t i = 0; i < n_str; i++)
        put_u32(d, string_ids_off + i * 4, str_data_off[i]);
    // type_ids[i] → string index of classes[i].descriptor == 1 + i*2
    for (size_t i = 0; i < classes.size(); i++)
        put_u32(d, type_ids_off + i * 4, (uint32_t)(1 + i * 2));
    // class_defs: class_idx=i, access=1, super=NONE, interfaces=0,
    // source_file_idx = 2 + i*2, annotations=0, class_data=0, statics=0
    for (size_t i = 0; i < classes.size(); i++) {
        const size_t cd = class_defs_off + i * 32;
        put_u32(d, cd + 0, (uint32_t)i);
        put_u32(d, cd + 4, 1);
        put_u32(d, cd + 8, 0xFFFFFFFF);
        put_u32(d, cd + 12, 0);
        put_u32(d, cd + 16, (uint32_t)(2 + i * 2));
        put_u32(d, cd + 20, 0);
        put_u32(d, cd + 24, 0);
        put_u32(d, cd + 28, 0);
    }
    std::memcpy(d.data() + data_off, str_data.data(), str_data.size());

    // Real adler32 (bytes 12..end) — the parser warns on mismatch; keep it exact.
    const uint32_t ad = (uint32_t)adler32(0L, Z_NULL, 0);
    const uint32_t ck = (uint32_t)adler32(ad, d.data() + 12,
                                          (uInt)(total - 12));
    put_u32(d, 8, ck);
    return d;
}

static bool write_file(const std::string& path, const std::vector<uint8_t>& bytes) {
    std::ofstream f(path, std::ios::binary | std::ios::trunc);
    if (!f) return false;
    f.write((const char*)bytes.data(), (std::streamsize)bytes.size());
    return f.good();
}

static bool bytes_contain(const std::vector<uint8_t>& hay,
                          const std::string& needle) {
    return std::search(hay.begin(), hay.end(),
                       needle.begin(), needle.end()) != hay.end();
}

// The engine's extraction loop semantics (execution_engine.cpp:966-983):
// numeric sort → extract non-empty entries → slot-aligned names.
struct Extraction {
    std::vector<std::vector<uint8_t>> raw;
    std::vector<std::string> names;
};

static Extraction extract_slots(ApkParser& parser,
                                const std::vector<std::string>& dex_files) {
    Extraction ex;
    std::vector<std::string> sorted = dex_files;
    sort_dex_entry_names_numerically(sorted);
    for (const auto& name : sorted) {
        auto raw = parser.extract_entry_cached(name);
        if (!raw.empty()) {
            ex.raw.push_back(std::move(raw));
            ex.names.push_back(name);
        }
    }
    return ex;
}

// Drive the real engine consumers over the extracted slots and return the
// observable state the laws assert on.
struct EngineFace {
    std::string dup_name;       // defining_dex_name_for("Lcom/dup/X;")
    uint32_t dup_slot;          // class_to_dex_index_["Lcom/dup/X;"]
    std::string dup_source;     // merged ClassInfo source_file for X
    size_t injected;            // inject_secondary_dex_classes() return
    size_t classes_total;       // merged report.classes size
    bool primary_ok;
    bool second_ok, third_ok, tenth_ok;
};

static EngineFace run_engine(const Extraction& ex) {
    EngineFace f{};
    DalvikExecutionEngine eng;
    eng.set_per_dex_raw_data(ex.raw);
    eng.set_per_dex_names(ex.names);

    // Primary parse (the real flow: classes.dex parsed as the report).
    DexParser dp;
    dp.set_verbose(false);
    auto rep = dp.parse_data(ex.raw[0], "classes.dex");
    f.primary_ok = rep.is_valid && rep.classes.size() == 1 &&
                   rep.classes[0].name == "Lcom/a/Primary;";

    eng.dex_report_ = &rep;             // public: same as engine internals
    eng.build_class_dex_index(rep);     // raw walk + report fallback
    f.injected = eng.inject_secondary_dex_classes();
    f.classes_total = rep.classes.size();

    auto cit = eng.class_to_dex_index_.find("Lcom/dup/X;");
    f.dup_slot = (cit == eng.class_to_dex_index_.end()) ? 0xFFFFFFFFu
                                                        : cit->second;
    f.dup_name = eng.defining_dex_name_for("Lcom/dup/X;");
    for (const auto& c : rep.classes)
        if (c.name == "Lcom/dup/X;") f.dup_source = c.source_file;
    f.second_ok = eng.defining_dex_name_for("Lcom/b/Second;") == "classes2.dex";
    f.third_ok  = eng.defining_dex_name_for("Lcom/c/Third;") == "classes3.dex";
    f.tenth_ok  = eng.defining_dex_name_for("Lcom/d/Tenth;") == "classes10.dex";
    return f;
}

int main() {
    // ── L6: comparator units (the ART element-order law in isolation) ────
    {
        check(compare_dex_entry_names("classes.dex", "classes2.dex") < 0,
              "L6a primary classes.dex precedes classes2.dex");
        check(compare_dex_entry_names("classes2.dex", "classes3.dex") < 0,
              "L6b classes2 < classes3 (numeric)");
        check(compare_dex_entry_names("classes3.dex", "classes10.dex") < 0,
              "L6c classes3 < classes10 (numeric — lexicographic says the opposite)");
        check(compare_dex_entry_names("classes9.dex", "classes10.dex") < 0,
              "L6d classes9 < classes10 (the 9→10 boundary)");
        check(compare_dex_entry_names("classes10.dex", "classes2.dex") > 0,
              "L6e classes10 > classes2 — THE discriminator");
        check(compare_dex_entry_names("classes.dex", "classes.dex") == 0,
              "L6f equal names compare 0");
        check(compare_dex_entry_names("classes.dex", "classesZ.dex") < 0,
              "L6g numeric entries precede foreign names");
        check(compare_dex_entry_names("classes2.dex", "classes01.dex") < 0,
              "L6h leading-zero name is foreign (ART never generates it)");
        std::vector<std::string> v = {"classes3.dex", "classes.dex",
                                      "classes10.dex", "classes2.dex",
                                      "classesZ.dex"};
        sort_dex_entry_names_numerically(v);
        check(v == std::vector<std::string>({"classes.dex", "classes2.dex",
                                             "classes3.dex", "classes10.dex",
                                             "classesZ.dex"}),
              "L6i full-set sort = ART element order + foreign tail");
    }

    const std::string dir = "/tmp/m27_struct003";
    (void)system(("mkdir -p " + dir).c_str());

    // The four crafted DEXes. classes2 and classes10 BOTH define
    // Lcom/dup/X; — distinguishable only by source_file.
    auto dex_primary = craft_minimal_dex(
        "MARKER_slot_classes", {{ "Lcom/a/Primary;", "Primary.java" }});
    auto dex_second = craft_minimal_dex(
        "MARKER_slot_classes2",
        { { "Lcom/b/Second;", "Second.java" },
          { "Lcom/dup/X;", "DupFromClasses2.java" } });
    auto dex_third = craft_minimal_dex(
        "MARKER_slot_classes3", {{ "Lcom/c/Third;", "Third.java" }});
    auto dex_tenth = craft_minimal_dex(
        "MARKER_slot_classes10",
        { { "Lcom/d/Tenth;", "Tenth.java" },
          { "Lcom/dup/X;", "DupFromClasses10.java" } });

    // Sanity: each crafted DEX parses clean (the whole test is void if
    // the fixtures are structurally invalid).
    {
        DexParser dp; dp.set_verbose(false);
        auto r = dp.parse_data(dex_second, "fixture-classes2");
        check(r.is_valid && r.classes.size() == 2 &&
                  r.classes[1].name == "Lcom/dup/X;" &&
                  r.classes[1].source_file == "DupFromClasses2.java",
              "L0a fixture DEX parses with the expected class identity");
    }

    // HOSTILE zip order: classes10 first, primary third — only the numeric
    // sort can recover ART's element order. (Friendly order built below.)
    const std::string apk_hostile = dir + "/hostile_order.apk";
    check(write_file(apk_hostile, craft_stored_zip({
              {"classes10.dex", dex_tenth},
              {"AndroidManifest.xml",
               std::vector<uint8_t>(kValidManifestAxml,
                                    kValidManifestAxml + sizeof(kValidManifestAxml))},
              {"classes3.dex", dex_third},
              {"classes.dex", dex_primary},
              {"classes2.dex", dex_second},
          })), "L0b hostile-order APK written");

    ApkParser parser;
    auto info = parser.parse(apk_hostile);
    check(info.is_valid && info.dex_files.size() == 4,
          "L0c ApkParser found the 4 dex entries");

    Extraction ex = extract_slots(parser, info.dex_files);

    // ── L1: numeric entry order (zip-order independent) ──────────────────
    check(ex.names == std::vector<std::string>({"classes.dex", "classes2.dex",
                                                "classes3.dex", "classes10.dex"}),
          "L1a extraction slots in ART element order (hostile zip layout)");
    check(ex.raw.size() == 4, "L1b all four slots carry raw bytes");

    // ── L2: DEX-to-data alignment (marker per slot) ──────────────────────
    check(bytes_contain(ex.raw[0], "MARKER_slot_classes") &&
              !bytes_contain(ex.raw[0], "MARKER_slot_classes2"),
          "L2a slot 0 bytes are classes.dex (marker)");
    check(bytes_contain(ex.raw[1], "MARKER_slot_classes2"),
          "L2b slot 1 bytes are classes2.dex (marker)");
    check(bytes_contain(ex.raw[2], "MARKER_slot_classes3"),
          "L2c slot 2 bytes are classes3.dex (marker)");
    check(bytes_contain(ex.raw[3], "MARKER_slot_classes10"),
          "L2d slot 3 bytes are classes10.dex (marker)");

    // ── L3/L4/L5: real engine consumers over the slots ───────────────────
    EngineFace f = run_engine(ex);
    check(f.primary_ok, "L3a primary class parsed from slot 0");
    check(f.second_ok && f.third_ok && f.tenth_ok,
          "L3b distinct classes map to their exact defining entry names");
    check(f.dup_slot == 1,
          "L4a duplicate class maps to the classes2.dex slot (ART precedence)");
    check(f.dup_name == "classes2.dex",
          "L4b defining_dex_name_for(dup) == classes2.dex");
    check(f.dup_source == "DupFromClasses2.java",
          "L4c merged ClassInfo is the classes2.dex definition");
    check(f.injected == 4, "L5a inject_secondary_dex_classes injected 4 classes");
    check(f.classes_total == 5,
          "L5b merged table = 1 primary + 4 injected, 1 duplicate skipped");

    // ── L1 (friendly layout): zip order must not matter ──────────────────
    const std::string apk_friendly = dir + "/friendly_order.apk";
    check(write_file(apk_friendly, craft_stored_zip({
              {"AndroidManifest.xml",
               std::vector<uint8_t>(kValidManifestAxml,
                                    kValidManifestAxml + sizeof(kValidManifestAxml))},
              {"classes.dex", dex_primary},
              {"classes2.dex", dex_second},
              {"classes3.dex", dex_third},
              {"classes10.dex", dex_tenth},
          })), "L0d friendly-order APK written");
    ApkParser parser2;
    auto info2 = parser2.parse(apk_friendly);
    Extraction ex2 = extract_slots(parser2, info2.dex_files);
    check(ex2.names == ex.names && ex2.raw.size() == 4,
          "L1c friendly zip layout yields the identical slot order");
    EngineFace f2 = run_engine(ex2);
    check(f2.dup_slot == 1 && f2.dup_name == "classes2.dex" &&
              f2.dup_source == "DupFromClasses2.java",
          "L4d duplicate precedence is zip-order independent");

    // ── L7: NEGATIVE CONTROL — the pre-fix lexicographic order, executed ──
    // The engine consumers (build_class_dex_index raw walk,
    // inject_secondary_dex_classes, defining_dex_name_for) are UNCHANGED
    // by the M27 fix; what changed is only the slot ORDER the extraction
    // loop feeds them. Replaying the slots in the pre-fix lexicographic
    // order (classes.dex, classes10.dex, classes2.dex, classes3.dex —
    // what std::sort produced) must reproduce the defect face: the
    // duplicate resolves from classes10.dex. This row is the executed
    // pre-fix reproduction; if it ever PASSES, either the engine
    // consumers changed precedence semantics or this law drifted.
    {
        Extraction pre;
        std::vector<std::string> lex = info.dex_files;  // re-sort hostily
        std::sort(lex.begin(), lex.end());              // the OLD code
        for (const auto& name : lex) {
            auto raw = parser.extract_entry_cached(name);
            if (!raw.empty()) {
                pre.raw.push_back(std::move(raw));
                pre.names.push_back(name);
            }
        }
        check(pre.names == std::vector<std::string>(
                  {"classes.dex", "classes10.dex", "classes2.dex",
                   "classes3.dex"}),
              "L7a lexicographic replay reproduces the pre-fix slot order");
        EngineFace pf = run_engine(pre);
        check(pf.dup_slot == 1 && pf.dup_name == "classes10.dex",
              "L7b pre-fix order: duplicate resolves from classes10.dex (defect face)");
        check(pf.dup_source == "DupFromClasses10.java",
              "L7c pre-fix order: merged ClassInfo is the classes10.dex definition (defect face)");
    }

    std::printf("m27_multidex_ordering_law_test: %d pass, %d fail\n",
                g_pass, g_fail);
    return g_fail == 0 ? 0 : 1;
}
