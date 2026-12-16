// M26 (#582 RUNTIME-STRUCT-005/006) — ResourceRuntime per-run evidence and
// cross-APK state-isolation law test.
//
// The defect family (source-confirmed on comment 7711952342, reproduced
// here): ResourceRuntime is a process-wide singleton whose ensure_loaded()
// gated its ExecutionLifecycle RESOURCE_TABLE_DECODE write on
// `first_attempt = !loaded_ && load_error_.empty()` — PROCESS history, not
// per-run state. Consequences this test pins:
//
//   LAW-1  same APK, second run: the cached fast path returned before ANY
//          lifecycle write — the fresh run's row stayed NOT_REACHED while
//          resources were in fact served (dishonest diagnostics).
//   LAW-2  different APK after a success: first_attempt == false — no row
//          for the new run even though a real load ran.
//   LAW-3  APK without resources.arsc after a success: no FAILED row, AND
//          the previous APK's parsed table stayed live in arsc() — a
//          direct arsc().resolve/find_id consumer could still resolve the
//          PREVIOUS package's ids after the failed switch (state leakage).
//   LAW-4  invalid APK after a failure: the sticky load_error_ suppressed
//          every later per-run outcome (no row at all).
//   LAW-5  malformed → valid recovery: the original APK must reload with a
//          fresh PASSED row (load_error_ cleared by the success).
//   LAW-6  run-internal one-terminal-outcome law PRESERVED: within ONE
//          run, the first terminal RESOURCE_TABLE_DECODE outcome sticks —
//          a later ensure_loaded failure in the same run must not
//          overwrite an earlier PASSED (the S20 one-shot-honest intent).
//   LAW-7  cross-APK data isolation: after a failed switch, arsc() must
//          answer NO id of the previous package and apk() must expose no
//          previous entry cache (LAW-3 generalizes to the entry cache).
//
// Reproducer APKs are crafted in-process (STORED ZIPs; the ARSC blobs come
// from tests/synthetic_arsc.h — package names and entry names differ so
// table identity is assertable via find_id).
#include "synthetic_arsc.h"

#include "../src/resources/resource_runtime.h"
#include "../src/apk/apk_parser.h"
#include "../src/diagnostics/execution_lifecycle.h"

#include <cstdio>
#include <iostream>  // S31 (#768): std::cout (was transitive via shadow_view.h)
#include <fstream>
#include <string>
#include <vector>

using miniandroid::resources::ResourceRuntime;
using miniandroid::diagnostics::ExecutionLifecycle;
using namespace synthetic_arsc;

static int g_pass = 0, g_fail = 0;
static void check(bool ok, const std::string& what) {
    if (ok) { g_pass++; std::cout << "  PASS  " << what << "\n"; }
    else    { g_fail++; std::cout << "  FAIL  " << what << "\n"; }
}

// ── minimal STORED-ZIP writer (same LFH/CDE/EOCD law as c9_zip tests) ────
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
        put16z(out, 0); put16z(out, 0);      // method=STORED, no time/date
        put32z(out, 0);                      // crc32 (unchecked)
        put32z(out, (uint32_t)data.size());  // compressed (stored)
        put32z(out, (uint32_t)data.size());  // uncompressed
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
        put32z(out, 0);                      // crc32 (unchecked)
        put32z(out, (uint32_t)data.size());  // compressed (stored)
        put32z(out, (uint32_t)data.size());  // uncompressed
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

static bool write_file(const std::string& path, const std::vector<uint8_t>& bytes) {
    std::ofstream f(path, std::ios::binary | std::ios::trunc);
    if (!f) return false;
    f.write((const char*)bytes.data(), (std::streamsize)bytes.size());
    return f.good();
}

// The RESOURCE_TABLE_DECODE row state from the lifecycle JSON.
static std::string row_state() {
    const std::string j = ExecutionLifecycle::instance().render_json();
    const std::string key = "\"stage\": \"RESOURCE_TABLE_DECODE\"";
    size_t p = j.find(key);
    if (p == std::string::npos) return "MISSING_ROW";
    p = j.find("\"state\": \"", p);
    if (p == std::string::npos) return "MISSING_STATE";
    p += 10;
    size_t e = j.find('"', p);
    return j.substr(p, e - p);
}

static void begin_run(const std::string& tag) {
    ExecutionLifecycle::instance().begin_run("m26.test." + tag, "/m26/" + tag);
}

static bool has_id(const char* pkg, const char* type, const char* name) {
    return ResourceRuntime::instance().arsc().find_id(pkg, type, name).has_value();
}

int main() {
    const std::string dir = "/tmp/m26_struct006";
    (void)system(("mkdir -p " + dir).c_str());

    // APK A: package "appa", one string entry "greeting_a".
    std::vector<uint8_t> arsc_a = build(
        {"hello from A"},
        {{1, "string", 0, {{"greeting_a", false, 0, 0x03, 0, /*stridx*/ 0, {}}}}},
        0x7f, "appa");
    // APK B: package "appb", one string entry "greeting_b".
    std::vector<uint8_t> arsc_b = build(
        {"hello from B"},
        {{1, "string", 0, {{"greeting_b", false, 0, 0x03, 0, /*stridx*/ 0, {}}}}},
        0x7f, "appb");

    const std::string apk_a  = dir + "/a.apk";
    const std::string apk_b  = dir + "/b.apk";
    const std::string apk_c  = dir + "/no_arsc.apk";   // valid ZIP, no resources.arsc
    const std::string apk_g  = dir + "/garbage.apk";   // not a ZIP at all
    check(write_file(apk_a, craft_stored_zip(
              {{"AndroidManifest.xml", std::vector<uint8_t>{1, 2, 3, 4}},
               {"resources.arsc", arsc_a}})), "write APK A");
    check(write_file(apk_b, craft_stored_zip(
              {{"AndroidManifest.xml", std::vector<uint8_t>{1, 2, 3, 4}},
               {"resources.arsc", arsc_b}})), "write APK B");
    check(write_file(apk_c, craft_stored_zip(
              {{"AndroidManifest.xml", std::vector<uint8_t>{1, 2, 3, 4}}})),
          "write APK C (no resources.arsc)");
    check(write_file(apk_g, {'n', 'o', 't', ' ', 'a', ' ', 'z', 'i', 'p'}),
          "write garbage APK");

    auto& rt = ResourceRuntime::instance();

    // ── component diagnostics (the reproducer must be self-explaining) ──
    {
        miniandroid::apk::ApkParser ap;
        auto info = ap.parse(apk_a);
        std::cout << "  [diag] ApkParser::parse(A) valid=" << info.is_valid
                  << " err=" << info.validation_error << "\n";
        auto ent = ap.extract_entry_cached("resources.arsc");
        std::cout << "  [diag] A resources.arsc entry=" << ent.size() << " bytes\n";
        miniandroid::resources::ArscParser ap2;
        bool pok = ap2.parse(ent);
        std::cout << "  [diag] ArscParser::parse(A) ok=" << pok
                  << " err=" << ap2.last_error() << "\n";
    }

    // ── LAW-1 basis: first run of A loads and records PASSED ────────────
    begin_run("run1_A");
    bool rc = rt.ensure_loaded(apk_a);
    check(rc,                    "run1 A: ensure_loaded returns true");
    check(row_state() == "PASSED", "run1 A: RESOURCE_TABLE_DECODE == PASSED");
    check(has_id("appa", "string", "greeting_a"), "run1 A: A's id resolvable");

    // ── LAW-1: same APK, second run — cached, still a per-run PASSED ────
    begin_run("run2_A_cached");
    rc = rt.ensure_loaded(apk_a);
    check(rc,                    "run2 A: cached ensure_loaded returns true");
    check(row_state() == "PASSED",
          "run2 A (LAW-1): cached serve records PASSED for THIS run (was NOT_REACHED)");

    // ── LAW-2: different APK B after A's success — a fresh PASSED ───────
    begin_run("run3_B_switch");
    rc = rt.ensure_loaded(apk_b);
    check(rc,                    "run3 B: ensure_loaded returns true");
    check(row_state() == "PASSED",
          "run3 B (LAW-2): APK switch records PASSED for THIS run (was no row)");
    check(has_id("appb", "string", "greeting_b"), "run3 B: B's id resolvable");
    check(!has_id("appa", "string", "greeting_a"),
          "run3 B: A's id GONE after the switch (no cross-APK id bleed)");

    // ── LAW-3/7: valid ZIP without resources.arsc — FAILED + isolation ──
    begin_run("run4_no_arsc");
    rc = rt.ensure_loaded(apk_c);
    check(!rc,                   "run4 C: ensure_loaded returns false");
    check(row_state() == "FAILED",
          "run4 C (LAW-3): no-arsc switch records FAILED for THIS run (was no row)");
    check(!has_id("appa", "string", "greeting_a"),
          "run4 C (LAW-7): A's id NOT resolvable after failed switch");
    check(!has_id("appb", "string", "greeting_b"),
          "run4 C (LAW-7): B's id NOT resolvable after failed switch");
    check(!rt.arsc().valid(),    "run4 C (LAW-7): arsc() carries no stale valid table");
    check(rt.apk().extract_entry_cached("resources.arsc").empty(),
          "run4 C (LAW-7): no stale prior-APK entry cache (resources.arsc)");

    // ── LAW-4: invalid APK — FAILED despite the previous failure ────────
    begin_run("run5_garbage");
    rc = rt.ensure_loaded(apk_g);
    check(!rc,                   "run5 garbage: ensure_loaded returns false");
    check(row_state() == "FAILED",
          "run5 garbage (LAW-4): FAILED recorded despite sticky prior load_error_");

    // ── LAW-5: recovery — the original A reloads with a fresh PASSED ────
    begin_run("run6_A_recovery");
    rc = rt.ensure_loaded(apk_a);
    check(rc,                    "run6 A: recovery ensure_loaded returns true");
    check(row_state() == "PASSED",
          "run6 A (LAW-5): recovery records PASSED (sticky error cleared by success)");
    check(has_id("appa", "string", "greeting_a"), "run6 A: A's id resolvable again");
    check(!has_id("appb", "string", "greeting_b"), "run6 A: B's id gone again");

    // ── LAW-6: one terminal outcome per run — first sticks ──────────────
    begin_run("run7_one_shot");
    rc = rt.ensure_loaded(apk_a);           // PASSED first
    check(rc,                    "run7: first ensure_loaded (A) true");
    rc = rt.ensure_loaded(apk_c);           // later failure, SAME run
    check(!rc,                   "run7: second ensure_loaded (C, no arsc) false");
    check(row_state() == "PASSED",
          "run7 (LAW-6): first terminal outcome sticks — later failure does not overwrite");

    // ── LAW-7b: a PARSE failure (not a no-arsc failure) after a success —
    // the previous APK's entry cache must not survive the failed switch ──
    begin_run("run8_parse_fail_switch");
    rc = rt.ensure_loaded(apk_a);
    check(rc, "run8: A loads (first in run)");
    rc = rt.ensure_loaded(apk_g);           // parse fails outright
    check(!rc, "run8: garbage parse fails");
    check(row_state() == "PASSED",
          "run8 (LAW-6): the run's earlier success sticks; the later parse failure does not overwrite");
    check(rt.apk().extract_entry_cached("resources.arsc").empty(),
          "run8 (LAW-7b): A's resources.arsc NOT extractable after failed switch (entry cache isolated)");

    std::cout << "\nRESULT: " << g_pass << " passed, " << g_fail << " failed\n";
    return g_fail == 0 ? 0 : 1;
}
