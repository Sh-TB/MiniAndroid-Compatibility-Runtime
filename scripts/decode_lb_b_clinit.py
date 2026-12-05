#!/usr/bin/env python3
# Decode Lb/b;: resolve sget/sput field ids + dump <clinit>.
import zipfile
from androguard.core.dex import DEX

z = zipfile.ZipFile("/tmp/apks/droidtop.apk")
d = DEX(z.read("classes.dex"))
idx_m = {}
for i, mid in enumerate(d.get_methods()):
    idx_m[i] = (mid.get_class_name(), mid.get_name(), mid.get_descriptor())
idx_f = {}
for i, fid in enumerate(d.get_fields()):
    idx_f[i] = (fid.get_class_name(), fid.get_name(), fid.get_descriptor())

for cls in d.get_classes():
    if cls.get_name() != "Lb/b;":
        continue
    print("== static fields ==")
    try:
        for f in cls.get_fields():
            print("  field:", f.get_name(), f.get_descriptor())
    except Exception as e:
        print("  (fields listing failed:", e, ")")
    for m in cls.get_methods():
        if m.get_name() not in ("<clinit>",):
            continue
        code = m.get_code()
        if not code:
            continue
        print(f"=== Lb/b;.{m.get_name()}{m.get_descriptor()} ===")
        off = 0
        for ins in code.get_bc().get_instructions():
            op = ins.get_name()
            raw = ins.get_raw()
            line = f"pc={off:4d} {op:22s}"
            if ("invoke" in op) and len(raw) >= 4:
                mth = int.from_bytes(raw[2:4], "little")
                t = idx_m.get(mth, ("<?>", "?", "?"))
                line += f" meth@{mth:#x} -> {t[0]}.{t[1]}{t[2]}"
            elif op.startswith(("sget", "sput")) and len(raw) >= 4:
                fth = int.from_bytes(raw[2:4], "little")
                t = idx_f.get(fth, ("<?>", "?", "?"))
                line += f" field@{fth:#x} -> {t[0]}.{t[1]} {t[2]}"
            print(line)
            off += ins.get_length()
