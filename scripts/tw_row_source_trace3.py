#!/usr/bin/env python3
"""TWOAPP-8c: who writes l0.a and who constructs b.P0 rows."""
import sys
from androguard.misc import AnalyzeAPK

APK = sys.argv[1] if len(sys.argv) > 1 else "corpus/droidtop-v1.12.apk"
a, d_list, dx = AnalyzeAPK(APK)

print("=== field l0.a write/read xrefs ===")
for f in dx.find_fields("^Lb/l0;$", "^a$"):
    fa = f
    try:
        for ref in fa.get_xref_write():
            m = ref[0].get_method() if hasattr(ref[0], "get_method") else ref[0]
            print("W:", getattr(m, "class_name", "?"), getattr(m, "name", "?"))
        for ref in fa.get_xref_read():
            m = ref[0].get_method() if hasattr(ref[0], "get_method") else ref[0]
            print("R:", getattr(m, "class_name", "?"), getattr(m, "name", "?"))
    except Exception as e:
        print("  xref err:", e)

print("\n=== b.P0 constructors (row model) ===")
for m in dx.find_methods("^Lb/P0;$", "^<init>$"):
    mm = m.get_method()
    try:
        for ref in m.get_xref_from():
            cm = ref[0].get_method() if hasattr(ref[0], "get_method") else ref[0]
            print("new P0 by:", getattr(cm, "class_name", "?"), "->", getattr(cm, "name", "?"))
    except Exception as e:
        print("  err:", e)

print("\n=== P0 class fields ===")
for c in d_list:
    for cl in c.get_classes():
        if cl.get_name() == "Lb/P0;":
            for f in cl.get_fields():
                print("  ", f.get_name(), f.get_descriptor())
            break
