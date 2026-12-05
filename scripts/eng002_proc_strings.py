#!/usr/bin/env python3
"""eng002_proc_strings.py — census which /proc-related string constants each
DroidTop method references (ENG-002: find the cpu%/mem parse sites)."""
import sys, warnings
warnings.filterwarnings("ignore")
from loguru import logger
logger.remove()
import zipfile
from androguard.core.dex import DEX

APK = sys.argv[1] if len(sys.argv) > 1 else "/tmp/dt.apk"
z = zipfile.ZipFile(APK)
d = DEX(z.read("classes.dex"))
hits = {}
for cls in d.get_classes():
    for m in cls.get_methods():
        code = m.get_code()
        if not code:
            continue
        off = 0
        for ins in code.get_bc().get_instructions():
            op = ins.get_name(); raw = ins.get_raw()
            if op.startswith("const-string") and len(raw) >= 4:
                sidx = int.from_bytes(raw[2:4], "little")
                try:
                    s = d.get_string(sidx)
                except Exception:
                    s = ""
                if s and any(k in s for k in ("/proc", "stat", "VmRSS",
                                              "MemTotal", "statm")) and len(s) < 40:
                    key = f"{cls.get_name()}.{m.get_name()}"
                    hits.setdefault(key, set()).add(s)
            off += ins.get_length()
for k in sorted(hits):
    print(k, "→", sorted(hits[k])[:8])
