// #835 Slice 2 — DEX INVENTORY + CODE-ITEM + CLASS-LOADING TRUTH law test.
//
// THE LAWS PINNED HERE (all fixtures crafted in-memory — deterministic,
// no network, no emulator; the m26/m27 law-test pattern):
//
//   B1  multi-DEX inventory: every discovered entry is accounted for
//       (name/sizes/parse verdict/counts); a corrupt secondary DEX is a
//       NAMED failure, never a silent loss; the unique class in
//       classes2.dex is discoverable by the engine.
//   B2  no-DEX APK: dex_files empty — honestly classified at the parser
//       level (the engine emits NO_DEX_ENTRIES; proven by run evidence).
//   B3  empty secondary entry: extraction yields 0 bytes — the inventory
//       row records the exact loss (engine run evidence shows the
//       DEX_ENTRY_SKIPPED event; here the extraction law itself).
//   C1  valid direct+virtual methods with real code → decoded bytecode,
//       zero failures, NOT partial (positive control).
//   C2  code_off beyond EOF → code_items_failed=1, report partial, the
//       first failure names class+method+offset (was: silent success).
//   C3  insns_size overrun → FAILED code item (was: log + return true
//       with an empty bytecode vector).
//   C4  tries_size overrun → tries_truncated: bytecode decoded, the
//       exception-table loss recorded, report partial.
//   C5  truncated class-data list (malformed ULEB128 at EOF) →
//       classes_with_truncated_data=1, report partial (was: silent
//       short list).
//   C6  out-of-range method_idx delta → invalid_method_indices=1, the
//       method named <invalid method idx:N>, report partial.
//   C7  zero-length code where valid (insns_size=0) → NOT a failure.
//   D1  class-loading truth vocabulary: parsed metadata (DexReport
//       classes) vs engine-resolvable (class_to_dex_index_) vs runtime
//       initialized (initialized_classes_count()==0 without execution)
//       are DISTINCT observable states.
#include "../src/apk/apk_parser.h"
#include "../src/dex/dex_parser.h"
#include "../src/dex/dalvik_engine_impl.h"

#include <cstring>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>
#include <zlib.h>

using miniandroid::apk::ApkParser;
using miniandroid::dex::DexParser;
using miniandroid::dalvik::DalvikExecutionEngine;

static int g_pass = 0, g_fail = 0;
static void check(bool ok, const std::string& what) {
    if (ok) { g_pass++; std::cout << "  PASS  " << what << "\n"; }
    else    { g_fail++; std::cout << "  FAIL  " << what << "\n"; }
}
static bool contains(const std::string& hay, const std::string& needle) {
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
// indexed writers (the m27 put_u32/put_u16 pattern) for fixed-layout
// structs written into a pre-sized buffer
static void put16at(std::vector<uint8_t>& b, size_t off, uint16_t v) {
    b[off] = v & 0xFF; b[off + 1] = (v >> 8) & 0xFF;
}
static void put32at(std::vector<uint8_t>& b, size_t off, uint32_t v) {
    b[off] = v & 0xFF; b[off + 1] = (v >> 8) & 0xFF;
    b[off + 2] = (v >> 16) & 0xFF; b[off + 3] = (v >> 24) & 0xFF;
}
static void put_uleb(std::vector<uint8_t>& b, uint32_t v) {
    do {
        uint8_t byte = v & 0x7F;
        v >>= 7;
        if (v) byte |= 0x80;
        b.push_back(byte);
    } while (v);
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

// ── binary-AXML manifest (no launcher: package + application only) ───────
static const uint32_t NO_INDEX = 0xFFFFFFFFu;
static std::vector<uint8_t> craft_string_pool(
        const std::vector<std::string>& strings) {
    std::vector<uint8_t> data;
    std::vector<uint32_t> offs;
    for (const auto& s : strings) {
        offs.push_back((uint32_t)data.size());
        data.push_back((uint8_t)s.size());
        data.push_back((uint8_t)s.size());
        data.insert(data.end(), s.begin(), s.end());
        data.push_back(0);
    }
    const uint32_t header = 28;
    const uint32_t strings_start = header + (uint32_t)(4 * strings.size());
    const uint32_t chunk = strings_start + (uint32_t)data.size();
    std::vector<uint8_t> out;
    put16z(out, 0x0001); put16z(out, (uint16_t)header);
    put32z(out, chunk);
    put32z(out, (uint32_t)strings.size());
    put32z(out, 0); put32z(out, 0x100);
    put32z(out, strings_start); put32z(out, 0);
    for (uint32_t o : offs) put32z(out, o);
    out.insert(out.end(), data.begin(), data.end());
    return out;
}
static std::vector<uint8_t> craft_start_element(
        uint32_t name_idx,
        const std::vector<std::pair<uint32_t, uint32_t>>& attrs) {
    const uint32_t header = 16, body = 20;
    const uint32_t chunk = header + body + (uint32_t)(20 * attrs.size());
    std::vector<uint8_t> out;
    put16z(out, 0x0102); put16z(out, (uint16_t)header);
    put32z(out, chunk);
    put32z(out, 1); put32z(out, NO_INDEX);
    put32z(out, NO_INDEX); put32z(out, name_idx);
    put16z(out, 20); put16z(out, 20); put16z(out, (uint16_t)attrs.size());
    put16z(out, 0xFFFF); put16z(out, 0xFFFF); put16z(out, 0xFFFF);
    for (const auto& [name_i, val_i] : attrs) {
        put32z(out, NO_INDEX); put32z(out, name_i); put32z(out, val_i);
        put16z(out, 8); out.push_back(0); out.push_back(0x03);  // STRING
        put32z(out, val_i);
    }
    return out;
}
static std::vector<uint8_t> craft_end_element(uint32_t name_idx) {
    std::vector<uint8_t> out;
    put16z(out, 0x0103); put16z(out, 16); put32z(out, 24);
    put32z(out, 1); put32z(out, NO_INDEX);
    put32z(out, NO_INDEX); put32z(out, name_idx);
    return out;
}
static std::vector<uint8_t> craft_axml(
        const std::vector<std::string>& strings,
        const std::vector<std::vector<uint8_t>>& chunks) {
    std::vector<uint8_t> body;
    for (const auto& c : chunks) body.insert(body.end(), c.begin(), c.end());
    std::vector<uint8_t> out;
    put16z(out, 0x0003); put16z(out, 8);
    put32z(out, 8 + (uint32_t)body.size());
    out.insert(out.end(), body.begin(), body.end());
    return out;
}
// A no-launcher manifest for package pkg (identity decodes clean).
static std::vector<uint8_t> manifest_no_launcher(const std::string& pkg) {
    std::vector<std::string> pool = {"manifest", "package", pkg, "application"};
    auto idx = [&](const std::string& s) {
        for (size_t i = 0; i < pool.size(); i++)
            if (pool[i] == s) return (uint32_t)i;
        return NO_INDEX;
    };
    return craft_axml(pool, {
        craft_string_pool(pool),
        craft_start_element(idx("manifest"), {{idx("package"), idx(pkg)}}),
        craft_start_element(idx("application"), {}),
        craft_end_element(idx("application")),
        craft_end_element(idx("manifest")),
    });
}

// ── the method-bearing DEX builder (findings C/D) ─────────────────────────
//
// One class Lcom/t/A; (super Ljava/lang/Object;) with TWO direct methods:
//   <init>()V and public-static run()V, each with a 1-unit return-void
// body. Corruption knobs produce the law-violating variants WITHOUT
// changing the layout discipline (class_data stays the final section so
// a wrong list count runs into EOF).
struct DexCorruption {
    bool code_off_oob = false;        // C2: <init> code_off beyond EOF
    bool insns_overrun = false;       // C3: run insns_size overruns
    bool tries_overrun = false;       // C4: run tries_size overruns
    bool uleb_truncated_list = false; // C5: direct_methods_size = 5
    bool bad_method_delta = false;    // C6: run method_idx_diff = 0x7F
    bool zero_insn_body = false;      // C7: run insns_size = 0 (legal)
    bool bad_superclass = false;      // D1: superclass_idx out of range
};

static std::vector<uint8_t> craft_method_dex(const std::string& marker,
                                             const DexCorruption& c) {
    // strings: [0]marker [1]class [2]source [3]<init> [4]run [5]V
    //          [6]Ljava/lang/Object;
    std::vector<std::string> strings = {
        marker, "Lcom/t/A;", "A.java", "<init>", "run", "V",
        "Ljava/lang/Object;"};
    auto sidx = [&](const std::string& s) {
        for (size_t i = 0; i < strings.size(); i++)
            if (strings[i] == s) return (uint32_t)i;
        return NO_INDEX;
    };
    // types: [0]class [1]V [2]Object
    const uint32_t type_class = 0, type_void = 1, type_object = 2;
    const uint32_t n_types = 3;

    const size_t header_size = 0x70;
    const size_t string_ids_off = header_size;
    const size_t type_ids_off = string_ids_off + strings.size() * 4;
    const size_t proto_ids_off = type_ids_off + n_types * 4;
    const size_t method_ids_off = proto_ids_off + 12;
    const size_t class_defs_off = method_ids_off + 2 * 8;
    const size_t data_off = class_defs_off + 32;

    // string data blob
    std::vector<uint8_t> str_data;
    std::vector<uint32_t> str_data_off(strings.size());
    for (size_t i = 0; i < strings.size(); i++) {
        str_data_off[i] = (uint32_t)(data_off + str_data.size());
        put_uleb(str_data, (uint32_t)strings[i].size());
        str_data.insert(str_data.end(), strings[i].begin(), strings[i].end());
        str_data.push_back(0);
    }
    // 4-byte align the code items
    while ((data_off + str_data.size()) % 4 != 0) str_data.push_back(0);
    const size_t code_init_off = data_off + str_data.size();
    const size_t code_run_off = code_init_off + 16 + 2;  // 1 insn unit
    const size_t class_data_off = code_run_off + 16 + 2;

    std::vector<uint8_t> d(class_data_off + 64, 0);
    const char magic[8] = {'d', 'e', 'x', '\n', '0', '3', '5', '\0'};
    std::memcpy(d.data(), magic, 8);
    put32at(d, 0x20, (uint32_t)class_data_off + 64);   // provisional file_size
    put32at(d, 0x24, 0x70);
    put32at(d, 0x28, 0x12345678);
    put32at(d, 0x38, (uint32_t)strings.size());
    put32at(d, 0x3C, (uint32_t)string_ids_off);
    put32at(d, 0x40, n_types);
    put32at(d, 0x44, (uint32_t)type_ids_off);
    put32at(d, 0x48, 1);                       // proto_ids_size
    put32at(d, 0x4C, (uint32_t)proto_ids_off);
    put32at(d, 0x50, 0);                       // field_ids_size = 0
    put32at(d, 0x58, 2);                       // method_ids_size
    put32at(d, 0x5C, (uint32_t)method_ids_off);
    put32at(d, 0x60, 1);                       // class_defs_size
    put32at(d, 0x64, (uint32_t)class_defs_off);
    put32at(d, 0x68, (uint32_t)(class_data_off - data_off));  // data_size

    for (size_t i = 0; i < strings.size(); i++)
        put32at(d, string_ids_off + i * 4, str_data_off[i]);
    put32at(d, type_ids_off + 0 * 4, sidx("Lcom/t/A;"));
    put32at(d, type_ids_off + 1 * 4, sidx("V"));
    put32at(d, type_ids_off + 2 * 4, sidx("Ljava/lang/Object;"));
    // proto[0]: shorty=V, return=void, params=0
    put32at(d, proto_ids_off + 0, sidx("V"));
    put32at(d, proto_ids_off + 4, type_void);
    put32at(d, proto_ids_off + 8, 0);
    // method[0]: <init> on the class; method[1]: run
    put16at(d, method_ids_off + 0, (uint16_t)type_class);
    put16at(d, method_ids_off + 2, 0);
    put32at(d, method_ids_off + 4, sidx("<init>"));
    put16at(d, method_ids_off + 8, (uint16_t)type_class);
    put16at(d, method_ids_off + 10, 0);
    put32at(d, method_ids_off + 12, sidx("run"));
    // class_def
    put32at(d, class_defs_off + 0, type_class);
    put32at(d, class_defs_off + 4, 1);                          // public
    put32at(d, class_defs_off + 8, c.bad_superclass ? 0x7F00 : type_object);
    put32at(d, class_defs_off + 12, 0);                         // interfaces
    put32at(d, class_defs_off + 16, sidx("A.java"));
    put32at(d, class_defs_off + 20, 0);                         // annotations
    put32at(d, class_defs_off + 24, (uint32_t)class_data_off);
    put32at(d, class_defs_off + 28, 0);                         // statics

    std::memcpy(d.data() + data_off, str_data.data(), str_data.size());

    // <init> code item: regs=2 ins=1 outs=0 tries=0 insns=[return-void]
    put16at(d, code_init_off + 0, 2);
    put16at(d, code_init_off + 2, 1);
    put16at(d, code_init_off + 4, 0);
    put16at(d, code_init_off + 6, 0);
    put32at(d, code_init_off + 8, 0);
    put32at(d, code_init_off + 12, 1);
    put16at(d, code_init_off + 16, 0x000e);          // return-void

    // run code item
    put16at(d, code_run_off + 0, 2);
    put16at(d, code_run_off + 2, 0);
    put16at(d, code_run_off + 4, 0);
    put16at(d, code_run_off + 6, c.tries_overrun ? 0x100 : 0);
    put32at(d, code_run_off + 8, 0);
    put32at(d, code_run_off + 12,
           c.insns_overrun ? 0x10000u : (c.zero_insn_body ? 0u : 1u));
    put16at(d, code_run_off + 16, 0x000e);

    // class_data (LAST section — a wrong list count runs into EOF)
    std::vector<uint8_t> cd;
    put_uleb(cd, 0);                                    // static fields
    put_uleb(cd, 0);                                    // instance fields
    put_uleb(cd, c.uleb_truncated_list ? 5 : 2);        // direct methods
    put_uleb(cd, 0);                                    // virtual methods
    put_uleb(cd, 0);                                    // <init> idx diff
    put_uleb(cd, 1);                                    // public
    put_uleb(cd, c.code_off_oob ? 0x7FFFFF00u
                                : (uint32_t)code_init_off);
    put_uleb(cd, c.bad_method_delta ? 0x7F : 1);        // run idx diff
    put_uleb(cd, 9);                                    // public static
    put_uleb(cd, (uint32_t)code_run_off);
    std::memcpy(d.data() + class_data_off, cd.data(), cd.size());
    const size_t total = class_data_off + cd.size();
    d.resize(total);
    put32at(d, 0x20, (uint32_t)total);

    // real adler32 (bytes 12..end)
    const uint32_t ad = (uint32_t)adler32(0L, Z_NULL, 0);
    const uint32_t ck = (uint32_t)adler32(ad, d.data() + 12, (uInt)(total - 12));
    put32at(d, 8, ck);
    return d;
}

static bool write_file(const std::string& path, const std::vector<uint8_t>& bytes) {
    std::ofstream f(path, std::ios::binary | std::ios::trunc);
    if (!f) return false;
    f.write(reinterpret_cast<const char*>(bytes.data()),
            (std::streamsize)bytes.size());
    return f.good();
}
static const std::string kDir = "/tmp/m835_dex_truth";

int main() {
    (void)system(("mkdir -p " + kDir).c_str());

    // ── C1: positive control — both methods decode with real bytecode ──
    {
        DexParser dp; dp.set_verbose(false);
        auto r = dp.parse_data(craft_method_dex("C1_positive", {}), "c1.dex");
        check(r.is_valid, "C1a valid DEX parses");
        check(!r.partial && r.code_items_failed == 0 &&
              r.code_items_recovered == 0 &&
              r.classes_with_truncated_data == 0 &&
              r.invalid_method_indices == 0,
              "C1b clean decode: no partial, zero failures");
        check(r.classes.size() == 1 && r.classes[0].name == "Lcom/t/A;",
              "C1c the class identity decoded");
        const auto* init_m = r.classes[0].find_method("<init>");
        const auto* run_m = r.classes[0].find_method("run");
        check(init_m && init_m->bytecode.size() == 1 &&
              init_m->bytecode[0] == 0x000e && !init_m->code_decode_failed,
              "C1d <init> direct method carries its decoded bytecode");
        check(run_m && run_m->bytecode.size() == 1 && !run_m->code_decode_failed,
              "C1e run() direct method carries its decoded bytecode");
        check(r.classes[0].superclass_name == "Ljava/lang/Object;",
              "C1f the superclass name decoded");
    }

    // ── C2: code_off beyond EOF ─────────────────────────────────────────
    {
        DexCorruption c; c.code_off_oob = true;
        DexParser dp; dp.set_verbose(false);
        auto r = dp.parse_data(craft_method_dex("C2_oob", c), "c2.dex");
        check(r.is_valid, "C2a metadata still parses (usable, not clean)");
        check(r.partial, "C2b report is PARTIAL (was: silent clean success)");
        check(r.code_items_failed == 1, "C2c exactly one code item failed");
        check(contains(r.first_code_failure, "Lcom/t/A;") &&
              contains(r.first_code_failure, "<init>") &&
              contains(r.first_code_failure, "code_off"),
              "C2d the first failure names class+method+offset");
        const auto* init_m = r.classes[0].find_method("<init>");
        check(init_m && init_m->code_decode_failed && init_m->bytecode.empty(),
              "C2e the failed method carries its failure marker + no bytecode");
        const auto* run_m = r.classes[0].find_method("run");
        check(run_m && !run_m->code_decode_failed && run_m->bytecode.size() == 1,
              "C2f the OTHER method still decoded (recovery is per-method)");
    }

    // ── C3: insns_size overruns the DEX ─────────────────────────────────
    {
        DexCorruption c; c.insns_overrun = true;
        DexParser dp; dp.set_verbose(false);
        auto r = dp.parse_data(craft_method_dex("C3_insns", c), "c3.dex");
        check(r.is_valid && r.partial, "C3a report is PARTIAL");
        check(r.code_items_failed == 1, "C3b the overrun code item FAILED");
        check(contains(r.first_code_failure, "run") &&
              contains(r.first_code_failure, "instructions extend beyond DEX"),
              "C3c the failure names the exact reason");
        const auto* run_m = r.classes[0].find_method("run");
        check(run_m && run_m->code_decode_failed && run_m->bytecode.empty(),
              "C3d no silent empty-bytecode success");
    }

    // ── C4: tries_size overruns (bytecode itself valid) ─────────────────
    {
        DexCorruption c; c.tries_overrun = true;
        DexParser dp; dp.set_verbose(false);
        auto r = dp.parse_data(craft_method_dex("C4_tries", c), "c4.dex");
        check(r.is_valid && r.partial, "C4a report is PARTIAL (recorded loss)");
        check(r.code_items_recovered == 1 && r.code_items_failed == 0,
              "C4b recovered-with-loss, not failed");
        const auto* run_m = r.classes[0].find_method("run");
        check(run_m && run_m->tries_truncated && run_m->bytecode.size() == 1,
              "C4c bytecode decoded; the exception-table loss is marked");
    }

    // ── C5: truncated class-data list (ULEB128 at EOF) ──────────────────
    {
        DexCorruption c; c.uleb_truncated_list = true;
        DexParser dp; dp.set_verbose(false);
        auto r = dp.parse_data(craft_method_dex("C5_uleb", c), "c5.dex");
        check(r.is_valid && r.partial, "C5a report is PARTIAL");
        check(r.classes_with_truncated_data == 1,
              "C5b the truncated class-data list is counted");
        check(contains(r.first_code_failure, "class-data list truncated"),
              "C5c the failure names the truncation");
        check(r.classes[0].direct_methods.size() == 2,
              "C5d the methods that DID decode are kept (recovery)");
    }

    // ── C6: out-of-range method_idx delta ───────────────────────────────
    {
        DexCorruption c; c.bad_method_delta = true;
        DexParser dp; dp.set_verbose(false);
        auto r = dp.parse_data(craft_method_dex("C6_delta", c), "c6.dex");
        check(r.is_valid && r.partial, "C6a report is PARTIAL");
        check(r.invalid_method_indices == 1, "C6b the bad delta is counted");
        check(contains(r.first_code_failure, "method_idx") &&
              contains(r.first_code_failure, "out of range"),
              "C6c the failure names the invalid index");
        bool found_marker = false;
        for (const auto& m : r.classes[0].direct_methods)
            if (contains(m.name, "<invalid method idx:"))
                found_marker = true;
        check(found_marker, "C6d the corrupt entry is named, not anonymous");
    }

    // ── C7: zero-length code where valid ────────────────────────────────
    {
        DexCorruption c; c.zero_insn_body = true;
        DexParser dp; dp.set_verbose(false);
        auto r = dp.parse_data(craft_method_dex("C7_zero", c), "c7.dex");
        check(r.is_valid && !r.partial && r.code_items_failed == 0,
              "C7a a legal empty body is NOT a failure");
        const auto* run_m = r.classes[0].find_method("run");
        check(run_m && run_m->bytecode.empty() && !run_m->code_decode_failed,
              "C7b the empty body decodes as empty, not failed");
    }

    // ── D1: metadata vs resolvable vs initialized — distinct states ─────
    {
        DexCorruption c; c.bad_superclass = true;
        auto dex = craft_method_dex("D1_states", c);
        DexParser dp; dp.set_verbose(false);
        auto rep = dp.parse_data(dex, "d1.dex");
        check(rep.is_valid && rep.classes.size() == 1,
              "D1a metadata DISCOVERED: the class is in the report");
        check(rep.classes[0].superclass_name.find("<invalid type idx") == 0,
              "D1b a corrupt superclass index is a visible placeholder, "
              "never invented");
        DalvikExecutionEngine eng;
        eng.set_per_dex_raw_data({dex});
        eng.set_per_dex_names({"classes.dex"});
        eng.dex_report_ = &rep;
        eng.build_class_dex_index(rep);
        check(eng.class_to_dex_index_.count("Lcom/t/A;") == 1,
              "D1c the class is INDEXABLE (resolution candidate exists)");
        check(eng.initialized_classes_count() == 0,
              "D1d NOTHING is runtime-initialized without execution — "
              "discovered != initialized");
    }

    // ── B1: multi-DEX inventory — every entry accounted for ─────────────
    {
        auto dex_primary = craft_method_dex("B1_slot0", {});
        // A minimal secondary DEX with one UNIQUE class (m27 pattern).
        std::vector<uint8_t> dex_second;
        {
            std::vector<std::string> strings = {"B1_slot1", "Lcom/b/Second;",
                                                "Second.java"};
            const size_t header = 0x70;
            const size_t sids = header, tids = sids + strings.size() * 4,
                        cds = tids + 4, dat = cds + 32;
            std::vector<uint8_t> str_data;
            std::vector<uint32_t> soff(strings.size());
            for (size_t i = 0; i < strings.size(); i++) {
                soff[i] = (uint32_t)(dat + str_data.size());
                put_uleb(str_data, (uint32_t)strings[i].size());
                str_data.insert(str_data.end(), strings[i].begin(),
                                strings[i].end());
                str_data.push_back(0);
            }
            const size_t total = dat + str_data.size();
            dex_second.assign(total, 0);
            const char magic[8] = {'d', 'e', 'x', '\n', '0', '3', '5', '\0'};
            std::memcpy(dex_second.data(), magic, 8);
            put32at(dex_second, 0x20, (uint32_t)total);
            put32at(dex_second, 0x24, 0x70);
            put32at(dex_second, 0x28, 0x12345678);
            put32at(dex_second, 0x38, (uint32_t)strings.size());
            put32at(dex_second, 0x3C, (uint32_t)sids);
            put32at(dex_second, 0x40, 1);
            put32at(dex_second, 0x44, (uint32_t)tids);
            put32at(dex_second, 0x60, 1);
            put32at(dex_second, 0x64, (uint32_t)cds);
            for (size_t i = 0; i < strings.size(); i++)
                put32at(dex_second, sids + i * 4, soff[i]);
            put32at(dex_second, tids, 1);           // type[0] -> "Lcom/b/Second;"
            put32at(dex_second, cds + 0, 0);        // class_idx
            put32at(dex_second, cds + 4, 1);        // public
            put32at(dex_second, cds + 8, 0xFFFFFFFF);
            put32at(dex_second, cds + 16, 2);       // source_file idx
            put32at(dex_second, cds + 24, 0);       // no class_data
            std::memcpy(dex_second.data() + dat, str_data.data(),
                        str_data.size());
            const uint32_t ad = (uint32_t)adler32(0L, Z_NULL, 0);
            put32at(dex_second, 8,
                   (uint32_t)adler32(ad, dex_second.data() + 12,
                                     (uInt)(total - 12)));
        }
        std::vector<uint8_t> dex_corrupt = {'G', 'A', 'R', 'B', 'A', 'G', 'E'};

        const std::string apk = kDir + "/b1_multidex.apk";
        check(write_file(apk, craft_stored_zip({
                  {"classes.dex", dex_primary},
                  {"AndroidManifest.xml", manifest_no_launcher("com.example.b1")},
                  {"classes3.dex", dex_corrupt},       // hostile zip order
                  {"classes2.dex", dex_second},
              })), "B1 fixture written");

        ApkParser parser;
        auto info = parser.parse(apk);
        check(info.is_valid, "B1a the multi-DEX APK parses (manifest clean)");
        check(info.dex_files.size() == 3, "B1b three DEX entries discovered");

        // The inventory law itself: every entry gets a verdict row.
        std::vector<std::string> sorted = info.dex_files;
        miniandroid::apk::sort_dex_entry_names_numerically(sorted);
        check(sorted == std::vector<std::string>(
                  {"classes.dex", "classes2.dex", "classes3.dex"}),
              "B1c numeric entry order (the ART law)");
        size_t valid_rows = 0, corrupt_rows = 0;
        std::string corrupt_reason;
        for (const auto& name : sorted) {
            auto raw = parser.extract_entry_cached(name);
            check(!raw.empty(), "B1d entry " + name + " extracts non-empty");
            if (name == "classes3.dex") {
                // the corrupt entry must be a NAMED failure
                DexParser dp; dp.set_verbose(false);
                auto rep = dp.parse_data(raw, name);
                check(!rep.is_valid,
                      "B1e classes3.dex (garbage) is an INVALID DEX");
                corrupt_rows++;
                corrupt_reason = rep.validation_error;
            } else {
                DexParser dp; dp.set_verbose(false);
                auto rep = dp.parse_data(raw, name);
                check(rep.is_valid && !rep.partial,
                      "B1f " + name + " parses clean");
                valid_rows++;
            }
        }
        check(valid_rows == 2 && corrupt_rows == 1,
              "B1g inventory: 2 clean rows + 1 NAMED corrupt row (none lost)");
        check(!corrupt_reason.empty(),
              "B1h the corrupt row carries its exact failure reason");

        // The unique class in the secondary DEX is engine-discoverable.
        DalvikExecutionEngine eng;
        eng.set_per_dex_raw_data({dex_primary, dex_second});
        eng.set_per_dex_names({"classes.dex", "classes2.dex"});
        DexParser dp0; dp0.set_verbose(false);
        auto rep0 = dp0.parse_data(dex_primary, "classes.dex");
        eng.dex_report_ = &rep0;
        eng.build_class_dex_index(rep0);
        eng.inject_secondary_dex_classes();
        check(eng.defining_dex_name_for("Lcom/b/Second;") == "classes2.dex",
              "B1i the unique classes2.dex class resolves to its DEX slot");
        check(eng.initialized_classes_count() == 0,
              "B1j secondary-DEX metadata is still not runtime-initialization");
    }

    // ── B2: no-DEX APK — the honest classification at parser level ──────
    {
        const std::string apk = kDir + "/b2_nodex.apk";
        check(write_file(apk, craft_stored_zip({
                  {"AndroidManifest.xml",
                   manifest_no_launcher("com.example.b2")},
                  {"res/drawable/icon.png", {0x89, 0x50, 0x4E, 0x47}},
              })), "B2 fixture written");
        ApkParser parser;
        auto info = parser.parse(apk);
        check(info.is_valid, "B2a the resource-only APK itself stays valid");
        check(info.dex_files.empty(),
              "B2b no DEX entries — the honest NO_DEX_ENTRIES input");
    }

    // ── B3: empty secondary entry — extraction law ──────────────────────
    {
        auto dex_primary = craft_method_dex("B3_slot0", {});
        const std::string apk = kDir + "/b3_empty_secondary.apk";
        check(write_file(apk, craft_stored_zip({
                  {"AndroidManifest.xml",
                   manifest_no_launcher("com.example.b3")},
                  {"classes.dex", dex_primary},
                  {"classes2.dex", {}},          // PRESENT but empty
              })), "B3 fixture written");
        ApkParser parser;
        auto info = parser.parse(apk);
        check(info.is_valid, "B3a the APK itself stays valid");
        check(info.dex_files.size() == 2,
              "B3b the empty classes2.dex IS in the discovered inventory");
        auto raw2 = parser.extract_entry_cached("classes2.dex");
        check(raw2.empty(),
              "B3c the empty entry extracts 0 bytes — the loss condition");
        // The engine-side law (stage_parse_dex/handoff) turns this into a
        // NAMED DEX_ENTRY_SKIPPED row; proven by run evidence on this
        // exact fixture (see the delivery comment).
    }

    // ── B4: #835 Slice 2b (@8288526133) — strict DEX filename grammar ───
    // A host APK may legally carry backup/asset files whose names merely
    // RESEMBLE DEX members. They are NOT executable DEX entries: the old
    // inventory predicate (starts-with "classes" && contains ".dex")
    // admitted them as phantom slots.
    {
        auto dex_primary = craft_method_dex("B4_slot0", {});
        const std::string apk = kDir + "/b4_foreign_names.apk";
        check(write_file(apk, craft_stored_zip({
                  {"AndroidManifest.xml",
                   manifest_no_launcher("com.example.b4")},
                  {"classes.dex", dex_primary},
                  // ── the five foreign shapes from the finding ──
                  {"classes.dex.bak", {'B', 'A', 'K'}},
                  {"classesZ.dex", {0xde, 0xad}},
                  {"classes2.dex.tmp", {0x01, 0x02}},
                  {"classes01.dex", {0x03}},
                  {"classes.dex.extra", {0x04}},
              })), "B4 fixture written");
        ApkParser parser;
        auto info = parser.parse(apk);
        check(info.is_valid, "B4a the APK stays valid (manifest clean)");
        check(info.dex_files.size() == 1 &&
                  info.dex_files[0] == "classes.dex",
              "B4b ONLY classes.dex is a DEX inventory row (no phantom slots)");
        for (const char* foreign :
             {"classes.dex.bak", "classesZ.dex", "classes2.dex.tmp",
              "classes01.dex", "classes.dex.extra"}) {
            bool in_all = false;
            for (const auto& n : info.all_entries) in_all |= (n == foreign);
            check(in_all,
                  std::string("B4c provenance kept: ") + foreign +
                      " remains in all_entries (not vanished, not DEX)");
        }
        check(info.has_primary_dex && info.dex_inventory_error.empty(),
              "B4d primary present — no inventory error");
        // The grammar helper itself (one shared authority for inventory
        // AND sort).
        using miniandroid::apk::is_canonical_dex_entry_name;
        check(is_canonical_dex_entry_name("classes.dex") &&
                  is_canonical_dex_entry_name("classes2.dex") &&
                  is_canonical_dex_entry_name("classes10.dex") &&
                  is_canonical_dex_entry_name("classes999999999.dex"),
              "B4e canonical positives: classes.dex/classes2/classes10/9-digit");
        check(!is_canonical_dex_entry_name("classes.dex.bak") &&
                  !is_canonical_dex_entry_name("classesZ.dex") &&
                  !is_canonical_dex_entry_name("classes2.dex.tmp") &&
                  !is_canonical_dex_entry_name("classes01.dex") &&
                  !is_canonical_dex_entry_name("classes.dex.extra") &&
                  !is_canonical_dex_entry_name("classes0.dex") &&
                  !is_canonical_dex_entry_name("classes.dexdex") &&
                  !is_canonical_dex_entry_name("myclasses.dex") &&
                  !is_canonical_dex_entry_name("classes1000000000.dex"),
              "B4f foreign/negative grammar: bak/Z/tmp/leading-zero/10-digit");
    }

    // ── B5: #835 Slice 2b (@8288579019) — classes2.dex is NOT a primary ─
    // AOSP 2.2 dvmJarFileOpen looks up exactly kDexInJarName; an archive
    // with only classes2.dex FAILS to open. The old engine silently
    // sorted classes2.dex into slot 0 as the primary.
    {
        auto dex_second = craft_method_dex("B5_slot_second", {});
        const std::string apk = kDir + "/b5_no_primary.apk";
        check(write_file(apk, craft_stored_zip({
                  {"AndroidManifest.xml",
                   manifest_no_launcher("com.example.b5")},
                  {"classes2.dex", dex_second},
                  {"classes3.dex", dex_second},   // both secondary
              })), "B5 fixture written");
        ApkParser parser;
        auto info = parser.parse(apk);
        check(info.dex_files.size() == 2,
              "B5a both secondary members are discovered rows");
        check(!info.has_primary_dex,
              "B5b has_primary_dex is FALSE (classes.dex absent)");
        check(contains(info.dex_inventory_error, "no primary classes.dex"),
              "B5c the structured inventory error names the exact law");
        check(contains(info.dex_inventory_error, "classes2.dex") &&
                  contains(info.dex_inventory_error, "classes3.dex"),
              "B5d the error lists every secondary member");
        // (The engine-side gate — stage_parse_dex fails with
        // DEX_FAILURE/DEX_INVENTORY_ERROR instead of promoting
        // classes2.dex to slot 0 — is proven by the stage fixtures in
        // the ingress test + run evidence in the delivery comment.)
    }

    // ── B6: positive control — canonical multidex set stays intact ──────
    {
        auto d0 = craft_method_dex("B6_slot0", {});
        auto d2 = craft_method_dex("B6_slot2", {});
        auto d10 = craft_method_dex("B6_slot10", {});
        const std::string apk = kDir + "/b6_canonical_multidex.apk";
        check(write_file(apk, craft_stored_zip({
                  {"AndroidManifest.xml",
                   manifest_no_launcher("com.example.b6")},
                  {"classes10.dex", d10},   // hostile lexicographic order
                  {"classes.dex", d0},
                  {"classes2.dex", d2},
              })), "B6 fixture written");
        ApkParser parser;
        auto info = parser.parse(apk);
        check(info.is_valid, "B6a the canonical multidex APK stays valid");
        check(info.dex_files.size() == 3,
              "B6b all three canonical members discovered");
        check(info.has_primary_dex && info.dex_inventory_error.empty(),
              "B6c primary present, no inventory error");
        std::vector<std::string> sorted = info.dex_files;
        miniandroid::apk::sort_dex_entry_names_numerically(sorted);
        check(sorted == std::vector<std::string>(
                  {"classes.dex", "classes2.dex", "classes10.dex"}),
              "B6d numeric order preserved: 0 < 2 < 10 (not lexicographic)");
    }

    std::cout << "\nM835 DEX TRUTH: passed=" << g_pass
              << " failed=" << g_fail << "\n";
    return g_fail == 0 ? 0 : 1;
}
