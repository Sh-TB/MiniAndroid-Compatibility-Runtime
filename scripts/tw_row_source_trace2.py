#!/usr/bin/env python3
"""TWOAPP-8b: dump Lb/l0; adapter data path — fields read by getCount/getView,
every writer of those fields, and the surrounding gate conditions."""
import sys
from androguard.misc import AnalyzeAPK

APK = sys.argv[1] if len(sys.argv) > 1 else "corpus/droidtop-v1.12.apk"
TARGET = sys.argv[2] if len(sys.argv) > 2 else "Lb/l0;"

a, d_list, dx = AnalyzeAPK(APK)

# collect fields read in getCount/getView of TARGET
fields = set()
bodies = {}
for m in dx.find_methods("^" + TARGET.replace("$", "\\$") + "$", "^(getCount|getView|getItem|notifyDataSetChanged)$"):
    mm = m.get_method()
    try:
        src = mm.get_source()
    except Exception:
        src = ""
    bodies[mm.get_name()] = src
    for ln in src.splitlines():
        for tok in ln.replace("(", " ").replace(",", " ").split():
            if tok.startswith("L") and "->" in tok and tok[0].islower():
                fields.add(tok.split()[0])

print("=== bodies ===")
for name, src in bodies.items():
    print(f"--- {name} ---")
    for ln in src.splitlines()[:40]:
        print("   ", ln[:112])

print("\n=== fields touched ===")
for f in sorted(fields):
    print("  ", f)

# writers (iput-object / aput) of those fields anywhere in app code
print("\n=== writers of these fields ===")
for f in sorted(fields):
    fname = f.split("->")[1].split(":")[0] if "->" in f else f
    for m in dx.find_methods("^L.*;$", "^.*$"):
        mm = m.get_method()
        cname = mm.get_class_name()
        if cname.startswith(("Landroid/", "Ljava/")):
            continue
        try:
            src = mm.get_source()
        except Exception:
            continue
        if fname in src and ("iput-object" in src or "iput " in src or "invoke" in src and "add" in src):
            if f"\"{fname}\"" in src or f"{fname};" in src or fname in src:
                hits = [ln.strip()[:100] for ln in src.splitlines() if fname in ln]
                if hits:
                    print(f"[{cname}->{mm.get_name()}]")
                    for h in hits[:6]:
                        print("   ", h)
                    break  # first writer per field is enough for now
