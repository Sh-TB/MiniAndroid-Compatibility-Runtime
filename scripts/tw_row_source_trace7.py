#!/usr/bin/env python3
"""TWOAPP-8g: r1 state class — field H type + writers; also field list."""
from androguard.misc import AnalyzeAPK
a, d_list, dx = AnalyzeAPK(APK := "corpus/droidtop-v1.12.apk")

print("=== Lb/r1; fields ===")
for c in d_list:
    for cl in c.get_classes():
        if cl.get_name() == "Lb/r1;":
            for f in cl.get_fields():
                print("  ", f.get_name(), f.get_descriptor())
            break

print("\n=== who reads/writes r1.H ===")
for f in dx.find_fields("^Lb/r1;$", "^H$"):
    try:
        for ref in f.get_xref_write():
            cm = ref[1].get_method()
            print("W:", cm.get_class_name(), "->", cm.get_name())
        for ref in f.get_xref_read():
            cm = ref[1].get_method()
            print("R:", cm.get_class_name(), "->", cm.get_name())
    except Exception as e:
        print("  err:", e)
