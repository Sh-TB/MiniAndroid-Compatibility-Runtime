#!/usr/bin/env python3
"""W17 Coder-4: locate the exact throwing method for an IAE message string
and disassemble it (Tusky BottomSheet wall)."""
import sys, zipfile
from loguru import logger
logger.remove()
from androguard.misc import AnalyzeDex

TARGET = 'The view is not a child of CoordinatorLayout'
APK = '/home/z/my-project/upload/com.keylesspalace.tusky_145.apk'

zf = zipfile.ZipFile(APK)
data = zf.read('classes.dex')
open('/tmp/tusky_classes.dex', 'wb').write(data)
print('dex bytes:', len(data))

res = AnalyzeDex('/tmp/tusky_classes.dex')
d, dx = res[0], res[-1]  # androguard 4.x returns (dvm, dx) or (dvm, d, dx)
print('analysis done', flush=True)

for sa in dx.find_strings(TARGET):
    print('STRING:', sa.get_value())
    for _, meth in sa.get_xref_from():
        print(' referenced by:', meth.class_name, '->', meth.name, meth.descriptor)
        # disassemble the referencing method
        try:
            code = meth.get_method().get_code()
            if code:
                print('   --- bytecode head ---')
                n = 0
                for ins in meth.get_method().get_instructions():
                    print('   ', ins.get_name(), ins.get_output()[:110])
                    n += 1
                    if n > 45: break
        except Exception as e:
            print('   (disasm err)', e)
