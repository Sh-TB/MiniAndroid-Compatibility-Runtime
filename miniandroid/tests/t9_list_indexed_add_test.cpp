// ────────────────────────────────────────────────────────────────────────────
// t9_list_indexed_add_test.cpp — F-NEW-815 (S12 recovery, self-implemented).
// Drives the PURE indexed-add classifier + insert math
// (src/dex/list_indexed_add_law.h) through the dispatch matrix:
//   * add(0, "text") — STRING_REF item MUST classify as the indexed form
//     (the old gate rejected it and stored the int index as the element)
//   * add(0, Object) — OBJECT_REF still classifies (no regression)
//   * add(0, null)   — null OBJECT_REF classifies (AOSP stores null)
//   * add("text")    — 2-arg append does NOT classify as indexed
//   * add(0, 42)     — INT32 item does NOT classify (a DEX list never
//                      holds a raw primitive; that shape is add(E) with a
//                      receiver-dropped convention)
//   * insert math: index shifts, clamping, size, element order
// ────────────────────────────────────────────────────────────────────────────
#include "dex/list_indexed_add_law.h"

#include <cstdio>
#include <string>
#include <vector>

static int g_pass = 0;
static int g_fail = 0;

#define LAW(cond, num, name)                                           \
    do {                                                               \
        if (cond) { ++g_pass; }                                        \
        else { ++g_fail;                                               \
            std::printf("  LAW %02d FAIL: %s\n", (num), (name)); }     \
    } while (0)

using namespace miniandroid::dalvik;

static ListArg A(ListArgKind k, bool is_null = false) {
    ListArg a; a.kind = k; a.is_null = is_null; return a;
}

int main() {
    // ── F-A: dispatch classification matrix (the DEFECT row first) ───────
    {
        // The S12 defect signature: add(0, "text") — receiver, INT32, STRING.
        ListArg r1[] = {A(ListArgKind::OBJECT_REF), A(ListArgKind::INT32),
                        A(ListArgKind::STRING_REF)};
        LAW(list_indexed_add_is_indexed_form(r1, 3), 1,
            "add(0, \"text\") IS the indexed form (was rejected → int stored)");
        ListArg r2[] = {A(ListArgKind::OBJECT_REF), A(ListArgKind::INT32),
                        A(ListArgKind::OBJECT_REF)};
        LAW(list_indexed_add_is_indexed_form(r2, 3), 2,
            "add(0, Object) still indexed (no regression)");
        ListArg r3[] = {A(ListArgKind::OBJECT_REF), A(ListArgKind::INT32),
                        A(ListArgKind::OBJECT_REF, true)};
        LAW(list_indexed_add_is_indexed_form(r3, 3), 3,
            "add(0, null) indexed (AOSP stores null)");
        // 2-arg append: receiver + item — NOT indexed.
        ListArg r4[] = {A(ListArgKind::OBJECT_REF), A(ListArgKind::STRING_REF)};
        LAW(!list_indexed_add_is_indexed_form(r4, 2), 4,
            "add(\"text\") 2-arg form is NOT indexed");
        ListArg r5[] = {A(ListArgKind::OBJECT_REF), A(ListArgKind::OBJECT_REF)};
        LAW(!list_indexed_add_is_indexed_form(r5, 2), 5,
            "add(Object) 2-arg form is NOT indexed");
        // INT32 item at slot 2 = receiver-dropped add(E) shape, not indexed.
        ListArg r6[] = {A(ListArgKind::OBJECT_REF), A(ListArgKind::INT32),
                        A(ListArgKind::INT32)};
        LAW(!list_indexed_add_is_indexed_form(r6, 3), 6,
            "raw-primitive item slot does NOT classify (boxed = OBJECT_REF)");
        // Truncated arg list guard.
        ListArg r7[] = {A(ListArgKind::OBJECT_REF), A(ListArgKind::INT32)};
        LAW(!list_indexed_add_is_indexed_form(r7, 2), 7,
            "missing item argument does NOT classify");
    }

    // ── F-B: insert math — shifts, order, size ────────────────────────────
    {
        std::vector<std::string> s = {"a", "b", "c"};
        auto out = list_indexed_insert(s, 0, "X");
        LAW(out.size() == 4 && out[0] == "X" && out[1] == "a" &&
            out[2] == "b" && out[3] == "c", 8,
            "insert at head shifts tail right, order kept");
        auto out2 = list_indexed_insert(s, 1, "X");
        LAW(out2.size() == 4 && out2[1] == "X" && out2[2] == "b", 9,
            "insert mid shifts only the tail");
        auto out3 = list_indexed_insert(s, 3, "X");
        LAW(out3.size() == 4 && out3[3] == "X" && out3[2] == "c", 10,
            "insert at n appends (AOSP: index == size is legal)");
        auto out4 = list_indexed_insert(s, 99, "X");
        LAW(out4.size() == 4 && out4[3] == "X", 11,
            "index clamped to n (AOSP IndexOutOfBounds honest-clamped)");
        auto out5 = list_indexed_insert(s, -1, "X");
        LAW(out5.size() == 4 && out5[0] == "X", 12,
            "negative index clamped to 0");
        auto out6 = list_indexed_insert({}, 0, "X");
        LAW(out6.size() == 1 && out6[0] == "X", 13,
            "empty list insert = single element");
    }

    // ── F-C: the poisoning scenario end-to-end (regression story) ────────
    {
        // Two add(0, String) calls on an empty list: the OLD behavior stored
        // the ints (["0","0"]-style) and dropped the strings; the law must
        // yield the strings in reverse order (each insert at head).
        std::vector<std::string> slots;
        slots = list_indexed_insert(slots, 0, "first");
        slots = list_indexed_insert(slots, 0, "second");
        LAW(slots.size() == 2 && slots[0] == "second" && slots[1] == "first",
            14, "add(0,String) chain keeps real elements (no int poisoning)");
    }

    std::printf("t9_list_indexed_add_test: %d/%d PASS\n", g_pass,
                g_pass + g_fail);
    return g_fail == 0 ? 0 : 1;
}
