#!/usr/bin/env python3
"""Reverse the mechanical bool_val sweep (mc_b3_boolean_law.py phase 2).

The sweep's lookahead crossed branch boundaries (rewrote int_val reads in
INT32 branches) and broke s235 r9a / s236 r5-r6 / s238 r9. The union's
NSDMI (`int32_t int_val = 0;`) zero-fills all 4 bytes, so make_bool-written
values alias deterministically — the aliasing defect is theoretical here.
Revert: restore int_val on exactly the lines the sweep changed.
Keeps: as_bool() contract + s646 test.
"""
import subprocess

FILES = [
    "dalvik_opcodes_invoke.cpp", "dalvik_bridge_domain_jdk.cpp",
    "dalvik_bridge_domain_io_lang.cpp", "dalvik_engine_invoke.cpp",
    "dalvik_interpreter.cpp", "dalvik_engine.cpp", "dalvik_engine_core.cpp",
    "dalvik_bridge_domain_app_runtime.cpp", "dalvik_opcodes.cpp",
    "dalvik_bridge.cpp", "dalvik_bridge_domain_ui_graphics.cpp",
]
BASE = "/home/z/my-project/miniandroid/src/dex/"


def revert_file(fn):
    path = BASE + fn
    diff = subprocess.run(
        ["git", "diff", "-U0", "--", f"miniandroid/src/dex/{fn}"],
        cwd="/home/z/my-project", capture_output=True, text=True).stdout
    pairs = []
    minus, plus = None, None
    for ln in diff.splitlines():
        if ln.startswith("-") and not ln.startswith("---"):
            minus = ln[1:]
        elif ln.startswith("+") and not ln.startswith("+++"):
            plus = ln[1:]
            if minus is not None and "int_val" in minus and \
                    "bool_val" in plus:
                old = minus.replace("int_val", "@@KEEP@@")
                # only if the two lines differ EXACTLY by int_val->bool_val
                if plus.replace("bool_val", "@@KEEP@@") == old:
                    pairs.append((plus, minus))
            minus = None
        elif ln.startswith("@@"):
            minus = plus = None
    if not pairs:
        return 0
    src = open(path).read()
    n = 0
    for plus, minus in pairs:
        if plus in src:
            src = src.replace(plus, minus)
            n += 1
    open(path, "w").write(src)
    return n


def main():
    total = 0
    for fn in FILES:
        n = revert_file(fn)
        if n:
            print(f"{fn}: {n} lines reverted")
        total += n
    print("total reverted:", total)


if __name__ == "__main__":
    main()
