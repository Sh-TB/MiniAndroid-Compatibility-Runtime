// ────────────────────────────────────────────────────────────────────────────
// list_indexed_add_law.h — F-NEW-815 (S12 recovery, self-implemented): the
// java.util.List.add(int index, E element) form-classification law.
//
// DEFECT (reproduced on main 680a58149): the indexed-add gate required the
// ITEM argument to be OBJECT_REF — a String item (STRING_REF) fell through
// to the 2-arg append arm, which stored the INDEX (an int) as the element
// and dropped the actual String. add(0, "text") poisoned every string-list
// build site (menus, adapters, preference key lists).
//
// AOSP java.util.List (ArrayList.add):
//   add(E)          → boolean true   (args: receiver, item)
//   add(int, E)     → void           (args: receiver, index:int32, item)
// The ITEM slot accepts OBJECT_REF (incl. null) or STRING_REF — boxed
// primitives arrive as OBJECT_REF (Integer etc.); a DEX list can never
// hold a raw primitive, so INT32 in the item slot means the call is NOT
// the indexed form (it is add(E) whose receiver slot shifted).
// ────────────────────────────────────────────────────────────────────────────
#pragma once
#include <cstdint>
#include <string>
#include <vector>

namespace miniandroid {
namespace dalvik {

// Minimal structural view of one dispatch argument (engine-agnostic so the
// pure law test can drive it without a heap).
enum class ListArgKind { INT32, OBJECT_REF, STRING_REF, OTHER };

struct ListArg {
    ListArgKind kind = ListArgKind::OTHER;
    bool is_null = false;
};

// True iff the argument shape is add(int index, E element):
// args[1] = INT32 index, args.size() >= 3, args[2] = a reference item
// (OBJECT_REF or STRING_REF; null allowed — AOSP stores null).
inline bool list_indexed_add_is_indexed_form(const ListArg* args, size_t n) {
    if (n < 3) return false;
    if (args[1].kind != ListArgKind::INT32) return false;
    if (args[2].kind == ListArgKind::OBJECT_REF) return true;
    if (args[2].kind == ListArgKind::STRING_REF) return true;  // F-NEW-815
    return false;
}

// Pure indexed-insert over slot storage (mirrors the bridge's slot model):
// inserts `item` at `idx` (clamped to [0, n]), shifting the tail right.
// Returns the new element list — order and size are the test contract.
inline std::vector<std::string> list_indexed_insert(
        const std::vector<std::string>& slots, int32_t idx,
        const std::string& item) {
    const int32_t n = static_cast<int32_t>(slots.size());
    if (idx < 0) idx = 0;
    if (idx > n) idx = n;
    std::vector<std::string> out;
    out.reserve(static_cast<size_t>(n) + 1);
    for (int32_t i = 0; i < idx; ++i) out.push_back(slots[i]);
    out.push_back(item);
    for (int32_t i = idx; i < n; ++i) out.push_back(slots[i]);
    return out;
}

}  // namespace dalvik
}  // namespace miniandroid
