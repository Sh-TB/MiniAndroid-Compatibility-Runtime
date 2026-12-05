#!/usr/bin/env python3
# Decode Lb/V0;.run (DroidTop sampler/loader) — find the row gate logic.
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

TARGET = "Lb/V0;"
for cls in d.get_classes():
    if cls.get_name() != TARGET:
        continue
    for m in cls.get_methods():
        if m.get_name() != "run":
            continue
        code = m.get_code()
        if not code:
            continue
        print(f"=== {TARGET}.run{m.get_descriptor()} ===")
        off = 0
        for ins in code.get_bc().get_instructions():
            op = ins.get_name()
            raw = ins.get_raw()
            line = f"u{off//2:4d} {op:22s}"
            if "invoke" in op and len(raw) >= 4:
                mth = int.from_bytes(raw[2:4], "little")
                t = idx_m.get(mth, ("<?>", "?", "?"))
                line += f" -> {t[0]}.{t[1]}{t[2]}"
            elif op.startswith(("sget", "sput", "iget", "iput")) and len(raw) >= 4:
                fth = int.from_bytes(raw[2:4], "little")
                t = idx_f.get(fth, ("<?>", "?", "?"))
                line += f" f@{fth:#x} {t[0]}.{t[1]}"
            print(line)
            off += ins.get_length()
