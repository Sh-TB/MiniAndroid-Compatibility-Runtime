#!/usr/bin/env python3
"""TWOAPP-8d: dump Lb/L; — the row pump: methods, gates, P0 build sites."""
import sys
from androguard.misc import AnalyzeAPK

APK = sys.argv[1] if len(sys.argv) > 1 else "corpus/droidtop-v1.12.apk"
a, d_list, dx = AnalyzeAPK(APK)

for m in dx.find_methods("^Lb/L;$", "^.*$"):
    mm = m.get_method()
    print(f"### {mm.get_name()}{mm.get_descriptor()}")
    try:
        src = mm.get_source()
    except Exception as e:
        print("  <err>", e); continue
    lines = src.splitlines()
    # print whole method but cap long ones
    show = lines if len(lines) <= 55 else lines[:55] + ["   ...(%d more lines)" % (len(lines) - 55)]
    for ln in show:
        print("   ", ln[:112])
    print()
