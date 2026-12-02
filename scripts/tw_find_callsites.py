#!/usr/bin/env python3
"""tw_find_callsites.py — locate adapter call sites in a dex.

Finds every method containing an invoke-* to setAdapter /
notifyDataSetChanged / ListAdapter-style methods, printing the owning
class/method plus the adapter class being invoked on. Used for the
twoapp DroidTop ListView binding divergence (F-NEW-752f follow-up).
"""
import sys, zipfile
from androguard.core.dex import DEX

apk = sys.argv[1]
targets = ("setAdapter", "notifyDataSetChanged", "notifyDataSetInvalidated")

with zipfile.ZipFile(apk) as zf:
    dex = zf.read("classes.dex")
dvm = DEX(dex)

for m in dvm.get_methods():
    code = m.get_code()
    if not code:
        continue
    hits = []
    for ins in code.get_bc().get_instructions():
        op = ins.get_name()
        if op.startswith("invoke"):
            ref = ins.get_formatted_operands() if hasattr(ins, "get_formatted_operands") else None
            s = str(ins.get_output())
            if any(t in s for t in targets):
                hits.append(f"    {op} {s.strip()[:100]}")
    if hits:
        print(f"{m.get_class_name()} -> {m.get_name()}{m.get_descriptor()}")
        for h in hits:
            print(h)
