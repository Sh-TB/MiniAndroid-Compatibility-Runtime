#!/usr/bin/env python3
# interp_splice_fix.py — repair the w4_split.py splice damage in
# dalvik_interpreter.cpp: restore the diag_env/halt-helper/namespace/
# fetch_decode_execute preamble from the last-known-good commit
# (64a64af2b) and keep the HEAD body from "// EXP-071 Phase 6 debug".
import subprocess

GOOD_REV = "64a64af2b"
PATH = "miniandroid/src/dex/dalvik_interpreter.cpp"

head = open(PATH).read().split("\n")
good = subprocess.run(["git", "show", f"{GOOD_REV}:{PATH}"],
                      capture_output=True, text=True).stdout.split("\n")

def find(lines, needle, start=0):
    for i in range(start, len(lines)):
        if needle in lines[i]:
            return i
    return -1

# GOOD: start of the diag_env preamble comment block
g_start = find(good, "an environ walk per opcode")
assert g_start > 0, "good diag_env preamble not found"
# GOOD: the fetch_decode_execute body line just before the Phase 6 debug
g_debug = find(good, "// EXP-071 Phase 6 debug")
assert g_debug > g_start, "good debug marker not found"

# HEAD: start of the corrupted zone = the comment banner right before
# the stray '#include "dex/dalvik_engine_internal.h"' + diag_env splice.
h_inc = find(head, '#include "dex/dalvik_engine_internal.h"')
assert h_inc > 0, "HEAD splice include not found"
# walk back over the banner comment line(s) to the splice start
h_start = h_inc - 1
while h_start > 0 and (head[h_start].startswith("//") or
                       head[h_start].startswith("────") or
                       head[h_start].strip() == ""):
    h_start -= 1
h_start += 1
# HEAD: resume point = the Phase 6 debug line (first occurrence AFTER splice)
h_debug = find(head, "// EXP-071 Phase 6 debug", h_inc)
assert h_debug > h_inc, "HEAD resume marker not found"

print(f"good[{g_start}..{g_debug-1}] + head[{h_debug}..]  "
      f"(replacing head[{h_start}..{h_debug-1}], "
      f"{h_debug-h_start} damaged lines)")
out = head[:h_start] + good[g_start:g_debug] + head[h_debug:]
open(PATH, "w").write("\n".join(out))
# sanity: brace balance
txt = "\n".join(out)
print("braces:", txt.count("{") - txt.count("}"),
      "| diag_env defs:", txt.count("static bool diag_env"),
      "| namespace opens:", txt.count("namespace dalvik {"))
