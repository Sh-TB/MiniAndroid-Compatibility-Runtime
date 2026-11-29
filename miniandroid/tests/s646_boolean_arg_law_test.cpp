// s646_boolean_arg_law_test — A-1/B-3 (#636 systemic boolean-arg law).
// Contract: a DEX boolean parameter arrives as DalvikType::BOOLEAN with its
// payload in bool_val (1 byte of the payload union). The ONE sanctioned
// reader is DalvikValue::as_bool(): BOOLEAN -> bool_val; integral shapes ->
// != 0 (reflection-boundary narrowing); NULL/unset/reference -> false.
// The defect classes this law pins:
//   (1) REJECTION — `type == INT32` tests at setter-decode sites skip the
//       handler body for the NORMAL boolean call shape (AOSP setX(boolean)).
//   (2) ALIASING — reading int_val off a BOOLEAN-tagged value leaves the
//       upper 3 bytes of the 4-byte payload unspecified (bool_val writes 1).
// The reader contract is engine-independent (dalvik_engine_types.h) — the
// full 574-site sweep lands incrementally under this law.
#include "../src/dex/dalvik_engine_types.h"

#include <iostream>
#include <string>

using miniandroid::dalvik::DalvikValue;
using miniandroid::dalvik::DalvikType;

static int g_pass = 0, g_fail = 0;
static void record(const std::string& name, bool passed,
                   const std::string& detail = "") {
    std::cout << (passed ? "  PASS  " : "  FAIL  ") << name;
    if (!detail.empty()) std::cout << " — " << detail;
    std::cout << "\n";
    if (passed) ++g_pass; else ++g_fail;
}

int main() {
    std::cout << "== s646_boolean_arg_law ==\n";

    // 1-2: the normal call shape — BOOLEAN payloads read through bool_val.
    record("as_bool(BOOLEAN true)", DalvikValue::make_bool(true).as_bool());
    record("as_bool(BOOLEAN false)", !DalvikValue::make_bool(false).as_bool());

    // 3-5: integral narrowing at reflection boundaries (int != 0).
    record("as_bool(INT32 1)", DalvikValue::make_int(1).as_bool());
    record("as_bool(INT32 0)", !DalvikValue::make_int(0).as_bool());
    record("as_bool(INT32 -2)", DalvikValue::make_int(-2).as_bool());

    // 6-7: wide/narrow integral shapes.
    record("as_bool(INT64 0)", !DalvikValue::make_long(0).as_bool());
    record("as_bool(INT64 7)", DalvikValue::make_long(7).as_bool());

    // 8-9: byte/short/char shapes.
    record("as_bool(BYTE 1)", DalvikValue::make_byte(1).as_bool());
    record("as_bool(SHORT 0)", !DalvikValue::make_short(0).as_bool());
    record("as_bool(CHAR 'a')", DalvikValue::make_char('a').as_bool());

    // 10-12: non-numeric shapes answer false (never alias into the union).
    DalvikValue unset;
    record("as_bool(REGISTER_UNSET)", !unset.as_bool());
    record("as_bool(NULL_REF)", !DalvikValue::make_null().as_bool());
    record("as_bool(STRING_REF)", !DalvikValue::make_string("x", 1).as_bool());

    // 13: payload-member coherence — make_bool writes bool_val, and
    // as_bool must agree with the raw member for both polarities.
    {
        auto t = DalvikValue::make_bool(true);
        auto f = DalvikValue::make_bool(false);
        record("payload bool_val coherence",
               t.bool_val == true && f.bool_val == false &&
                   t.as_bool() != f.as_bool());
    }

    // 14: is_integral contract coherence — BOOLEAN counts as integral
    // (the pre-existing correct predicate the handlers must call), and
    // as_bool is defined for every is_integral shape.
    {
        bool ok = DalvikValue::make_bool(true).is_integral() &&
                  DalvikValue::make_int(0).is_integral() &&
                  DalvikValue::make_byte(0).is_integral() &&
                  DalvikValue::make_short(0).is_integral() &&
                  !DalvikValue::make_null().is_integral();
        record("is_integral includes BOOLEAN", ok);
    }

    std::cout << "s646: " << g_pass << "/" << (g_pass + g_fail) << "\n";
    return g_fail == 0 ? 0 : 1;
}
