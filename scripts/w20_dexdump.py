#!/usr/bin/env python3
"""W20: light DEX dump for the NC Hilt chain. Usage: w20_dexdump.py <apk> <class-substr> <method-substr>"""
import sys, zipfile, logging
try:
    from loguru import logger as _lg; _lg.remove()
except Exception:
    pass
logging.disable(logging.CRITICAL)
from androguard.core.dex import DEX

apk_path = sys.argv[1]
cls_sub = sys.argv[2]
meth_sub = sys.argv[3] if len(sys.argv) > 3 else ''

z = zipfile.ZipFile(apk_path)
dexes = [n for n in z.namelist() if n.startswith('classes') and n.endswith('.dex')]
for n in dexes:
    d = DEX(z.read(n))
    for cls in d.get_classes():
        cn = cls.get_name()
        if cls_sub not in cn:
            continue
        for meth in cls.get_methods():
            nm = meth.get_name()
            if meth_sub and meth_sub not in nm:
                continue
            print(f"\n######## {n} :: {cn} :: {nm} {meth.get_descriptor()}")
            code = meth.get_code()
            if code is None:
                print('  (no code)')
                continue
            for ins in meth.get_instructions():
                print('   ', ins.get_name(), ins.get_output())
