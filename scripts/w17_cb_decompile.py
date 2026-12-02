#!/usr/bin/env python3
"""W17 Coder-4: androguard-decompile the CB missing-args chain to find where
'hostId' loses its 'h' (becomes 'ostId')."""
import sys, zipfile
from loguru import logger
logger.remove()
from androguard.misc import AnalyzeDex

APK = '/home/z/my-project/upload/org.connectbot_11101000.apk'
zf = zipfile.ZipFile(APK)
dexdata = None
for n in sorted(zf.namelist()):
    if not n.endswith('.dex'): continue
    data = zf.read(n)
    # quick containment check
    if b'NavDestinationBuilder' in data:
        print('NavDestinationBuilder in', n)
        if dexdata is None: dexdata = (n, data)

open('/tmp/cb_nav.dex','wb').write(dexdata[1])
res = AnalyzeDex('/tmp/cb_nav.dex')
dx = res[-1]

def disasm(class_sub, method_sub, max_ins=80):
    found = False
    for c in dx.get_classes():
        if class_sub in c.name:
            for m in c.get_methods():
                if method_sub in (m.name or ''):
                    print(f'\n===== {c.name} -> {m.name} {m.descriptor} =====')
                    mm = m.get_method()
                    if not mm.get_code():
                        print('  (no code)'); continue
                    n = 0
                    for ins in mm.get_instructions():
                        print('  ', ins.get_name(), ins.get_output()[:120])
                        n += 1
                        if n >= max_ins:
                            print('   ...'); break
                    found = True
    if not found:
        print(f'!! no method {class_sub}#{method_sub}')

# 1. the builder that throws
disasm('NavDestinationBuilder', 'build', 120)
# 2. the missing-args name parser (androidx navigation internals)
for sub in ['NavDestinationKt', 'NavRoute', 'RouteBuilderKt', 'nav/NavDestination;']:
    disasm(sub, 'missing', 60)
