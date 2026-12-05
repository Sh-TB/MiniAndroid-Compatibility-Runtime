#!/usr/bin/env python3
# Decode MainActivity.n (and its callees' invoke sites) to find the null.
import zipfile
from androguard.core.dex import DEX

z = zipfile.ZipFile("/tmp/apks/droidtop.apk")
d = DEX(z.read("classes.dex"))
idx_m = {}
for i, mid in enumerate(d.get_methods()):
    idx_m[i] = (mid.get_class_name(), mid.get_name(), mid.get_descriptor())

def dump(cls_name, meth_name, limit=400):
    for cls in d.get_classes():
        if cls.get_name() != cls_name:
            continue
        for m in cls.get_methods():
            if m.get_name() != meth_name:
                continue
            code = m.get_code()
            if not code:
                continue
            print(f"=== {cls_name}.{meth_name}{m.get_descriptor()} ===")
            off = 0
            for ins in code.get_bc().get_instructions():
                op = ins.get_name()
                raw = ins.get_raw()
                line = f"pc={off:4d} {op:20s}"
                if "invoke" in op and len(raw) >= 4:
                    mth = int.from_bytes(raw[2:4], "little")
                    t = idx_m.get(mth, ("<?>", "?", "?"))
                    line += f" -> {t[0]}.{t[1]}{t[2]}"
                elif op.startswith(("const-string",)) and len(raw) >= 4:
                    sidx = int.from_bytes(raw[2:4], "little")
                    try:
                        s = d.get_string(sidx)
                        line += f' -> "{s[:48]}"'
                    except Exception:
                        pass
                print(line)
                off += ins.get_length()
                if off > limit:
                    print("...truncated")
                    return
            return
    print("NOT FOUND", cls_name, meth_name)

dump("Lj/d;", "b", 60)
dump("Lio/github/xtratter/droidtop/MainActivity;", "n", 100000)
