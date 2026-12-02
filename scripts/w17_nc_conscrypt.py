#!/usr/bin/env python3
"""W17 Coder-4: decompile NC's Conscrypt.getVersion + Version.major chain."""
import sys, zipfile
from loguru import logger
logger.remove()
from androguard.misc import AnalyzeDex

APK = '/home/z/my-project/upload/com.nextcloud.client_350000290.apk'
zf = zipfile.ZipFile(APK)
for n in sorted(zf.namelist()):
    if n.endswith('.dex') and b'org/conscrypt/Conscrypt;' in zf.read(n)[:50_000_000]:
        pass
# find which dex has the Conscrypt class
target = None
for n in sorted(zf.namelist()):
    if not n.endswith('.dex'): continue
    data = zf.read(n)
    if b'Lorg/conscrypt/Conscrypt;' in data:
        print('Conscrypt in', n)
        target = data
        break
open('/tmp/nc_cons.dex','wb').write(target)
res = AnalyzeDex('/tmp/nc_cons.dex')
dx = res[-1]

def disasm(cls, meth, max_ins=45):
    for c in dx.get_classes():
        if c.name == cls:
            for m in c.get_methods():
                if m.name == meth:
                    print(f'\n===== {c.name} -> {m.name} {m.descriptor} =====')
                    mm = m.get_method()
                    if not mm.get_code():
                        print('  (no code — abstract/native)'); continue
                    i = 0
                    for ins in mm.get_instructions():
                        print('  ', ins.get_name(), ins.get_output()[:120])
                        i += 1
                        if i >= max_ins: break
                    return

disasm('Lorg/conscrypt/Conscrypt;', 'getVersion', 40)
disasm('Lorg/conscrypt/Conscrypt$Version;', 'major', 25)
# also the Version constructor / holder
for c in dx.get_classes():
    if 'Conscrypt$Version' in c.name and c.name != 'Lorg/conscrypt/Conscrypt$Version;':
        print('\nclass found:', c.name)
