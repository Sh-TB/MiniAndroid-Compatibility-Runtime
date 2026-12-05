#!/usr/bin/env python3
"""eng002_snapshot_chain.py — dump the DroidTop snapshot chain: who builds
Lb/i1; (the process snapshot), and what u0.h reads from it (ENG-002)."""
import warnings
warnings.filterwarnings("ignore")
from loguru import logger
logger.remove()
import zipfile
from androguard.core.dex import DEX

APK = "/tmp/dt.apk"
z = zipfile.ZipFile(APK)
d = DEX(z.read("classes.dex"))
# method_id table order = enumerate(d.get_methods()) for raw-index lookup
mid = [None] * len(d.get_methods())
for i, m in enumerate(d.get_methods()):
    mid[i] = (m.get_class_name(), m.get_name())

code_meths = []   # (method, list position) for real EncodedMethods
for cls in d.get_classes():
    for m in cls.get_methods():
        code_meths.append(m)

def dump(m, label):
    code = m.get_code()
    if not code:
        return
    print(f"--- {label} {m.get_class_name()}.{m.get_name()}{m.get_descriptor()[:50]}")
    off = 0
    for ins in code.get_bc().get_instructions():
        op = ins.get_name(); raw = ins.get_raw()
        if op.startswith("const-string") and len(raw) >= 4 and ins.get_length() > 4:
            sidx = int.from_bytes(raw[2:4], "little")
            try:
                s = d.get_string(sidx)
            except Exception:
                s = ""
            if s:
                print(f"  u{off//2} STR {s[:56]!r}")
        elif "invoke" in op and len(raw) >= 4:
            mth = int.from_bytes(raw[2:4], "little")
            t = mid[mth] if mth < len(mid) else ("?", "?")
            print(f"  u{off//2} CALL {t[0]}.{t[1]}")
        off += ins.get_length()

# who constructs Lb/i1;
for m in code_meths:
    code = m.get_code()
    if not code:
        continue
    off = 0
    for ins in code.get_bc().get_instructions():
        op = ins.get_name(); raw = ins.get_raw()
        if "invoke" in op and len(raw) >= 4:
            mth = int.from_bytes(raw[2:4], "little")
            if mth < len(mid) and mid[mth] == ("Lb/i1;", "<init>"):
                dump(m, "BUILDER")
                break
        off += ins.get_length()

# u0.h + i1 getters
for m in code_meths:
    if m.get_class_name() == "Lb/u0;" and m.get_name() == "h":
        dump(m, "CONV")
for cls in d.get_classes():
    if cls.get_name() == "Lb/i1;":
        for f in cls.get_fields():
            print(f"i1 FIELD {f.get_name()} {f.get_descriptor()}")
