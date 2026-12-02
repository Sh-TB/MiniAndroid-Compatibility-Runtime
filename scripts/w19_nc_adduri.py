#!/usr/bin/env python3
"""W19: find UriMatcher.addURI callers + the matcher construction in NC."""
import sys, os, zipfile, logging
try:
    from loguru import logger as _lg; _lg.remove()
except Exception:
    pass
logging.disable(logging.CRITICAL)
from androguard.core.dex import DEX

apk = '/home/z/my-project/upload/com.nextcloud.client_350000290.apk'

with zipfile.ZipFile(apk) as z:
    for n in z.namelist():
        if not (n.startswith('classes') and n.endswith('.dex')):
            continue
        d = DEX(z.read(n))
        for cls in d.get_classes():
            for meth in cls.get_methods():
                code = meth.get_code()
                if code is None:
                    continue
                # quick scan: any UriMatcher;->addURI in body
                try:
                    ops = list(meth.get_instructions())
                except Exception:
                    continue
                for i, ins in enumerate(ops):
                    if 'UriMatcher;->addURI' in ins.get_output():
                        print(f"\n=== {cls.get_name()} :: {meth.get_name()} "
                              f"{meth.get_descriptor()} ({n})")
                        # print surrounding const-strings + addURI calls
                        for j in range(max(0, i-8), min(len(ops), i+8)):
                            op = ops[j].get_name()
                            out = ops[j].get_output()
                            if any(k in op for k in ('const-string', 'invoke',
                                                     'new-instance', 'sput',
                                                     'sget', 'const/')):
                                mark = '>>>' if j == i else '   '
                                print(f"  {mark} {op:28s} {out}")
                        break
