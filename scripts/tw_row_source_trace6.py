#!/usr/bin/env python3
"""TWOAPP-8f: dump MainActivity.n(Z) — the refresh driver that calls L.d."""
from androguard.misc import AnalyzeAPK
a, d_list, dx = AnalyzeAPK(APK := "corpus/droidtop-v1.12.apk")

for m in dx.find_methods("^Lio/github/xtratter/droidtop/MainActivity;$", "^(n|h)$"):
    mm = m.get_method()
    print(f"### {mm.get_name()} {mm.get_descriptor()}")
    try:
        src = mm.get_source()
    except Exception as e:
        print("  <err>", e); continue
    lines = src.splitlines()
    show = lines if len(lines) <= 120 else lines[:120] + ["   ...(%d more)" % (len(lines) - 120)]
    for ln in show:
        print("   ", ln[:114])
    print()
