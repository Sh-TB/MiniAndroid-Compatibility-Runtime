#!/usr/bin/env python3
"""TWOAPP-8e: proper xref — callers of Lb/L;->d and of the adapter notify."""
from androguard.misc import AnalyzeAPK
a, d_list, dx = AnalyzeAPK(APK := "corpus/droidtop-v1.12.apk")

def show_callers(cls_sig, name):
    print(f"=== callers of {cls_sig}->{name} ===")
    for m in dx.find_methods("^" + cls_sig.replace("$", "\\$") + "$", "^" + name + "$"):
        for ref in m.get_xref_from():
            cm = ref[1] if isinstance(ref, tuple) else ref
            mm = cm.get_method() if hasattr(cm, "get_method") else cm
            print("  ", getattr(mm, "class_name", getattr(mm, "get_class_name", lambda: "?")()),
                  "->", getattr(mm, "name", getattr(mm, "get_name", lambda: "?")()))
    print()

show_callers("Lb/L;", "d")
show_callers("Lb/l0;", "notifyDataSetChanged")
show_callers("Lb/l1;", "notifyDataSetChanged")
