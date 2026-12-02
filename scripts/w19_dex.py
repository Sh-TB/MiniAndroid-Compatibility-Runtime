#!/usr/bin/env python3
"""W19 Coder-4: LIGHT DEX bytecode extractor (no xref analysis — the full
AnalyzeAPK OOMs on the NC APK). Usage: w19_dex.py <apk> <class> <method>"""
import sys, os, zipfile, logging
try:
    from loguru import logger as _lg; _lg.remove()
except Exception:
    pass
logging.disable(logging.CRITICAL)

from androguard.core.dex import DEX

def iter_dex(apk_path):
    with zipfile.ZipFile(apk_path) as z:
        for n in z.namelist():
            if n.startswith('classes') and n.endswith('.dex'):
                yield z.read(n)

def find_and_dump(apk_path, cls_name, meth_names):
    hits = 0
    for dex_bytes in iter_dex(apk_path):
        d = DEX(dex_bytes)
        for cls in d.get_classes():
            if cls.get_name() != cls_name:
                continue
            for meth in cls.get_methods():
                nm = meth.get_name()
                if nm not in meth_names:
                    continue
                hits += 1
                print(f"\n######## {cls_name} :: {nm} "
                      f"{meth.get_descriptor()} ########")
                code = meth.get_code()
                if code is None:
                    print('  (no code)')
                    continue
                for ins in meth.get_instructions():
                    op = ins.get_name()
                    out = ins.get_output()
                    if any(k in op for k in
                           ('invoke', 'const-string', 'const/', 'const-',
                            'sget', 'sput', 'new-instance', 'switch', 'if-')):
                        print(f"  {op:30s} {out}")
    if not hits:
        print('no match for', cls_name, meth_names)

if __name__ == '__main__':
    apk, cls, meths = sys.argv[1], sys.argv[2], set(sys.argv[3].split(','))
    find_and_dump(apk, cls, meths)
