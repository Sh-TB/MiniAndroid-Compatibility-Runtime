#!/usr/bin/env python3
# Decode Lb/b;.a bytecode across all dex files (androguard 4.x class iteration).
import zipfile
from androguard.core.dex import DEX

z = zipfile.ZipFile("/tmp/apks/droidtop.apk")
for name in [n for n in z.namelist() if n.startswith("classes") and n.endswith(".dex")]:
    d = DEX(z.read(name))
    idx_info = {}
    for i, mid in enumerate(d.get_methods()):
        idx_info[i] = (mid.get_class_name(), mid.get_name(), mid.get_descriptor())
    for cls in d.get_classes():
        if cls.get_name() != "Lb/b;":
            continue
        for m in cls.get_methods():
            if m.get_name() != "a":
                continue
            code = m.get_code()
            if not code:
                continue
            print(f"=== classes.dex Lb/b;.a{m.get_descriptor()} ===")
            off = 0
            for ins in code.get_bc().get_instructions():
                op = ins.get_name()
                raw = ins.get_raw()
                line = f"pc={off:4d} {op:22s}"
                if "invoke" in op and len(raw) >= 4:
                    mth = int.from_bytes(raw[2:4], "little")
                    tgt = idx_info.get(mth, ("<?>", "?", "?"))
                    line += f" meth@{mth:#06x} -> {tgt[0]}.{tgt[1]}{tgt[2]}"
                print(line)
                off += ins.get_length()
            raise SystemExit
print("NOT FOUND")
