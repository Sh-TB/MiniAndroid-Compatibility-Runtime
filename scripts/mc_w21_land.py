#!/usr/bin/env python3
"""Land the W21 gated stack (issue #575) onto main 42992d2a9.

Non-destructive hunk-11 strategy: skip the coder's bridge_to_api head
refactor (our main's head is newer: F-NEW-655 forward + F-NEW-580b are
present), insert bridge_to_api_w19/w20 as standalone definitions from
hunk-11 adds, let hunk-22's call sites (fuzz-applied) wire them in.
Union semantics; the 64-test battery + golden anchors are the safety net.
"""
import re
import subprocess
import sys

REPO = "/home/z/my-project"
D = f"{REPO}/t282_work/landing_waves/w21_cumulative_src.diff"
SPLIT = f"{REPO}/t282_work/landing_waves/split"
CPP = f"{REPO}/miniandroid/src/dex/dalvik_engine.cpp"
IMPLH = f"{REPO}/miniandroid/src/dex/dalvik_engine_impl.h"


def run(cmd, **kw):
    r = subprocess.run(cmd, shell=True, capture_output=True, text=True, **kw)
    return r.returncode, r.stdout, r.stderr


def split_hunks(path):
    hunks, cur = [], None
    for ln in open(path):
        if ln.startswith("@@"):
            cur = [ln]; hunks.append(cur)
        elif cur is not None:
            cur.append(ln)
    return hunks


def hunk_to_patch(hunks, keep_idx, header):
    body = "".join("".join(h) for h in [hunks[i] for i in keep_idx])
    return header + body


def main():
    # 1. main diff minus the two drifted engine files
    rc, so, se = run(
        f"cd {REPO} && git apply --exclude='*/dalvik_engine.cpp' "
        f"--exclude='*/dalvik_engine.h' {D}")
    print("[1] git apply main-diff:", "rc", rc, (se or so).strip()[:200])
    if rc != 0:
        sys.exit(2)

    # 2. impl.h: retargeted patch (hunk 1 = includes, manual later)
    cpp_hunks = split_hunks(f"{SPLIT}/dalvik_engine.cpp.patch")
    ih_hunks = split_hunks(f"{SPLIT}/dalvik_engine_impl.h.patch")
    hdr = ("--- a/miniandroid/src/dex/dalvik_engine_impl.h\n"
           "+++ b/miniandroid/src/dex/dalvik_engine_impl.h\n")
    open(f"{SPLIT}/impl_h_no1.patch", "w").write(
        hunk_to_patch(ih_hunks, range(1, 6), hdr))
    rc, so, se = run(f"cd {REPO} && patch -p1 --fuzz=3 "
                     f"< {SPLIT}/impl_h_no1.patch")
    print("[2] impl.h fuzz apply:", "rc", rc, (so + se).strip().splitlines()[-1] if (so + se).strip() else "")

    # 3. cpp: all hunks except 11 and 19 (1-based)
    hdr = ("--- a/miniandroid/src/dex/dalvik_engine.cpp\n"
           "+++ b/miniandroid/src/dex/dalvik_engine.cpp\n")
    keep = [i for i in range(len(cpp_hunks)) if i not in (10, 18)]
    open(f"{SPLIT}/cpp_no11_no19.patch", "w").write(
        hunk_to_patch(cpp_hunks, keep, hdr))
    rc, so, se = run(f"cd {REPO} && patch -p1 --fuzz=3 "
                     f"< {SPLIT}/cpp_no11_no19.patch")
    fails = [ln for ln in (so + se).splitlines() if "FAILED" in ln]
    print("[3] cpp fuzz apply (no h11/19): rc", rc, fails or "ALL OK")

    # 4. insert w19+w20 definitions (hunk-11 adds before its new-head marker)
    h11 = "".join(cpp_hunks[10])
    adds, newhead_idx = [], None
    for ln in h11.splitlines():
        if ln.startswith("+") and not ln.startswith("+++"):
            t = ln[1:]
            if newhead_idx is None and "DalvikExecutionEngine::bridge_to_api(" in t:
                newhead_idx = len(adds)
            adds.append(t)
    assert newhead_idx and newhead_idx > 100, f"new-head marker at {newhead_idx}"
    wfunc = "\n".join(adds[:newhead_idx]).rstrip("\n")
    # ensure the extracted block ends with the closing brace of w20
    assert wfunc.rstrip().endswith("}"), "w20 fn does not end with }"
    src = open(CPP).read()
    anchor = "bool DalvikExecutionEngine::bridge_to_api(const std::string& class_name,"
    i = src.index(anchor)
    src = src[:i] + wfunc + "\n\n" + src[i:]
    open(CPP, "w").write(src)
    print(f"[4] inserted w19/w20 defs: {len(adds[:newhead_idx])} lines "
          f"before bridge_to_api")

    # 5. manual merge of hunk 19 (F-C4-694b path-pattern gate widening)
    h19adds = [l[1:] for l in cpp_hunks[18] if l.startswith("+") and not l.startswith("+++")]
    h19minus = [l[1:] for l in cpp_hunks[18] if l.startswith("-") and not l.startswith("---")]
    src = open(CPP).read()
    gate_anchor = "bool eq = rpath == pseg;"
    assert src.count(gate_anchor) == 1, f"gate anchor count {src.count(gate_anchor)}"
    # replace the old gate block (the minus lines) with adds at the anchor
    src = src.replace("\n".join(h19minus), "\n".join(h19adds), 1)
    open(CPP, "w").write(src)
    print(f"[5] hunk19 manual merge: -{len(h19minus)} +{len(h19adds)} lines")

    # 6. impl.h includes (hunk 1)
    ih = open(IMPLH).read()
    added = []
    if "#include <mutex>" not in ih:
        ih = ih.replace("#include <chrono>", "#include <mutex>   // F-C4-672 (W19): Security provider registry lock\n#include <chrono>", 1) if "#include <chrono>" in ih else ih
        added.append("<mutex>")
    if "#include <iostream>" not in ih:
        ih = ih.replace("#include <chrono>", "#include <iostream>  // F-C4-633: stub-census stderr dumps\n#include <chrono>", 1)
        added.append("<iostream>")
    open(IMPLH, "w").write(ih)
    print("[6] impl.h includes added:", added or "none needed")

    # 7. verification greps
    for pat in ("MINIANDROID_F720_LAW", "bridge_to_api_w19", "bridge_to_api_w20",
                "F-C4-696", "F-C4-715b", "F-C4-694b", "F-C4-633", "F-C4-672"):
        n = run(f"cd {REPO} && grep -rn '{pat}' miniandroid/src/ | wc -l")[1].strip()
        print(f"[7] grep {pat}: {n}")


if __name__ == "__main__":
    main()
