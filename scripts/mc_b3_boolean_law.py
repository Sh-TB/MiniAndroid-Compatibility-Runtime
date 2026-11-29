#!/usr/bin/env python3
"""A-1 / B-3: boolean-arg law (#636) — Phase 1 on main.

1. DalvikValue::as_bool() contract reader (BOOLEAN -> bool_val,
   INT32/BYTE/SHORT/CHAR/INT-family -> != 0, NULL/unset -> false).
2. Fix the ALIASING defect class: readers that test BOOLEAN but read
   int_val (union alias — bool_val writes 1 byte; int_val reads 4).
   Conservative same-base-variable rewrite, compile-verified after.
"""
import re
import glob

TYPES = "/home/z/my-project/miniandroid/src/dex/dalvik_engine_types.h"

AS_BOOL = """
    // ── A-1 / B-3 (#636 systemic): the BOOLEAN-ARG CONTRACT READER ─────
    // A DEX boolean arrives as DalvikType::BOOLEAN with its payload in
    // bool_val (1 byte). The union alias means reading int_val for a
    // BOOLEAN leaves the upper 3 bytes unspecified — the aliasing defect
    // class #636 documents. This is the ONE sanctioned reader for
    // "boolean-typed argument": BOOLEAN -> bool_val; integral shapes ->
    // != 0 (Java int-to-boolean narrowing at call boundaries via
    // reflection); NULL/unset -> false. Never read int_val off a
    // BOOLEAN-tagged value anywhere else.
    bool as_bool() const {
        switch (type) {
        case DalvikType::BOOLEAN: return bool_val;
        case DalvikType::INT32: return int_val != 0;
        case DalvikType::INT64: return long_val != 0;
        case DalvikType::BYTE: return byte_val != 0;
        case DalvikType::SHORT: return short_val != 0;
        case DalvikType::CHAR: return char_val != 0;
        default: return false;
        }
    }
"""


def add_contract():
    src = open(TYPES).read()
    if "as_bool() const" in src:
        print("[1] as_bool already present")
        return
    anchor = "bool is_integral() const {"
    i = src.index(anchor)
    # insert before is_integral's preceding comment block? insert right
    # after the closing of the struct's factory region — simplest: before
    # is_integral line, keeping its own comment above it intact.
    src = src[:i] + AS_BOOL.lstrip("\n") + "\n" + src[i:]
    open(TYPES, "w").write(src)
    print("[1] as_bool contract added to DalvikValue")


def fix_aliasing():
    pat = re.compile(r"(\w+(?:->|\.)type\s*==\s*DalvikType::BOOLEAN)")
    total = 0
    for path in glob.glob("/home/z/my-project/miniandroid/src/dex/*.cpp"):
        src = open(path).read()
        lines = src.splitlines(keepends=True)
        out, changed = [], 0
        i = 0
        while i < len(lines):
            m = pat.search(lines[i])
            out.append(lines[i])
            if m:
                base = m.group(1).rsplit("type", 1)[0]  # e.g. "v->" or "x."
                # look ahead up to 3 lines for the same-base int_val read
                for j in range(i + 1, min(i + 4, len(lines))):
                    if pat.search(lines[j]):
                        break
                    iv = re.findall(
                        re.escape(base) + r"int_val", lines[j])
                    if iv:
                        lines[j] = lines[j].replace(
                            base + "int_val", base + "bool_val")
                        changed += len(iv)
                        break
            i += 1
        if changed:
            open(path, "w").write("".join(lines))
            total += changed
            print(f"    {path.split('/')[-1]}: {changed} reads fixed")
    print(f"[2] aliasing reads fixed: {total}")


if __name__ == "__main__":
    add_contract()
    fix_aliasing()
