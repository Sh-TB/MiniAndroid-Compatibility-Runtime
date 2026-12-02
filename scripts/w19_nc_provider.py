#!/usr/bin/env python3
"""W19 Coder-4: NC FileContentProvider UriMatcher decode — why 'capabilities'
query throws. Extracts <clinit> addURI patterns + query() dispatch from DEX."""
import sys, os, logging
try:
    from loguru import logger as _lg; _lg.remove()
except Exception: pass
logging.disable(logging.CRITICAL)
sys.path.insert(0, '/home/z/my-project/scripts')
from w19_ag import load

BASE = '/home/z/my-project'
a, d, dx = load(f'{BASE}/upload/com.nextcloud.client_350000290.apk')

target = None
for m in dx.get_methods():
    if 'Lcom/owncloud/android/providers/FileContentProvider;' in m.full_name:
        print('METHOD:', m.full_name[:130])
        if '.query' in m.full_name or 'clinit' in m.full_name:
            target = m

# Full bytecode dump of clinit + query with const-string extraction
from androguard.core.dex import DEX
for dex in d:
    for cls in dex.get_classes():
        if cls.get_name() != 'Lcom/owncloud/android/providers/FileContentProvider;':
            continue
        for meth in cls.get_methods():
            nm = meth.get_name()
            if nm not in ('<clinit>', 'query'):
                continue
            print(f"\n######## {nm} ########")
            code = meth.get_code()
            if code is None:
                print('  no code')
                continue
            try:
                for ins in meth.get_instructions():
                    op = ins.get_name()
                    out = ins.get_output()
                    if any(k in op for k in ('invoke', 'const', 'sget', 'sput', 'new-instance')):
                        print(f"  {op:28s} {out}")
            except Exception as e:
                print('  ins err:', e)
