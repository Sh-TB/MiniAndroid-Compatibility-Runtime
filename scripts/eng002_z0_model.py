#!/usr/bin/env python3
"""eng002_z0_model.py — dump string constants + invoke targets for the
DroidTop row model (Lb/z0;) and the method that builds rows from it
(ENG-002: locate the cpu%/mem parse path)."""
import warnings
warnings.filterwarnings("ignore")
from loguru import logger
logger.remove()
import zipfile
from androguard.core.dex import DEX

APK = "/tmp/dt.apk"
z = zipfile.ZipFile(APK)
d = DEX(z.read("classes.dex"))

# Pass 1: index all methods, find who invokes z0.<init>
methods = []
for cls in d.get_classes():
    for m in cls.get_methods():
        methods.append(m)
idx_m = {}
for i, m in enumerate(methods):
    idx_m[i] = (m.get_class_name(), m.get_name(), m.get_descriptor())

builders = set()
for i, m in enumerate(methods):
    code = m.get_code()
    if not code:
        continue
    off = 0
    for ins in code.get_bc().get_instructions():
        op = ins.get_name(); raw = ins.get_raw()
        if "invoke" in op and len(raw) >= 4:
            mth = int.from_bytes(raw[2:4], "little")
            t = idx_m.get(mth, ("?", "?", "?"))
            if t[0] == "Lb/z0;" and t[1] == "<init>":
                builders.add(i)
        off += ins.get_length()

print("=== z0 CONSTRUCTORS CALLED FROM:", [f"{idx_m[i][0]}.{idx_m[i][1]}" for i in builders])

# Pass 2: dump strings + invokes of z0 model methods and the builders
targets = set(builders)
for i, (cn, mn, md) in idx_m.items():
    if cn == "Lb/z0;":
        targets.add(i)
for i in sorted(targets):
    cn, mn, md = idx_m[i]
    m = methods[i]
    code = m.get_code()
    if not code:
        continue
    print(f"\n--- {cn}.{mn}{md}")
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
                print(f"  u{off//2} STR {s[:60]!r}")
        elif "invoke" in op and len(raw) >= 4:
            mth = int.from_bytes(raw[2:4], "little")
            t = idx_m.get(mth, ("?", "?", "?"))
            print(f"  u{off//2} CALL {t[0]}.{t[1]} {t[2][:48]}")
        off += ins.get_length()
