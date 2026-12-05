#!/usr/bin/env python3
"""TWOAPP-8: trace DroidTop adapter row-source.

Find ListView.setAdapter callers, resolve BaseAdapter subclasses, map the
fields backing getCount/getView, and locate every writer of those fields
plus the gate conditions around them.
"""
import sys
from androguard.misc import AnalyzeAPK
from androguard.core.analysis.analysis import ExternalMethod

APK = sys.argv[1] if len(sys.argv) > 1 else "corpus/droidtop-v1.12.apk"

a, d_list, dx = AnalyzeAPK(APK)

# 1. all BaseAdapter subclasses (non-abstract, app classes)
adapters = {}
for m in dx.get_methods():
    if m.is_external() or not m.get_method():
        continue
    cls = m.get_method().get_class_name()
    if not cls.startswith("L") or cls.startswith("Landroid/") or cls.startswith("Ljava/"):
        continue
    real = m.get_method()
    if real.get_name() in ("getCount", "getView") and not real.get_descriptor().startswith("(") or \
       real.get_name() in ("getCount", "getView"):
        adapters.setdefault(cls, set()).add(real.get_name())

print("=== adapter-like classes (have getCount/getView) ===")
for cls in sorted(adapters):
    print(cls, "->", ",".join(sorted(adapters[cls])))

# 2. setAdapter call sites (app code)
print("\n=== setAdapter call sites ===")
for m in dx.find_methods(".*", "^setAdapter$"):
    caller = m.get_method()
    if caller.get_class_name().startswith(("Landroid/", "Ljava/")):
        continue
    print(f"{caller.get_class_name()}->{caller.get_name()}{caller.get_descriptor()}")
    try:
        src = caller.get_source()
        # show the 12 lines around setAdapter
        lines = src.splitlines()
        for i, ln in enumerate(lines):
            if "setAdapter" in ln:
                lo, hi = max(0, i - 4), min(len(lines), i + 6)
                for j in range(lo, hi):
                    print("   ", lines[j][:110])
                break
    except Exception as e:
        print("   <src err>", e)
