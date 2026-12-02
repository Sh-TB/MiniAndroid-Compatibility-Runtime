#!/usr/bin/env python3
"""W17 Coder-4: decompile NavHostKt.composable$default — the put at pc=50
computes the destination argument name; find the 'hostId'->'ostId' mangler."""
import sys
from loguru import logger
logger.remove()
from androguard.misc import AnalyzeDex

res = AnalyzeDex('/tmp/cb_nav.dex')
dx = res[-1]

def disasm_addr(class_sub, method_sub, max_ins=200, around_pc=None):
    for c in dx.get_classes():
        if class_sub in c.name:
            for m in c.get_methods():
                if method_sub in (m.name or ''):
                    print(f'===== {c.name} -> {m.name} {m.descriptor} =====')
                    mm = m.get_method()
                    if not mm.get_code():
                        print('  (no code)'); continue
                    n = 0
                    for ins in mm.get_instructions():
                        out = ins.get_output()[:125]
                        mark = ' <<<' if (around_pc is not None and f'pc=50' in str(n)) else ''
                        print('  ', ins.get_name(), out)
                        n += 1
                        if n >= max_ins:
                            print('   ...'); break
                    return

disasm_addr('compose/NavHostKt', 'composable$default', 130)
# The route parser helpers in navigation-common 2.8
for cls, meth in [
    ('navigation/NavDestinationBuilder', 'route', ),
    ('navigation/internal/', 'parse'),
]:
    disasm_addr(cls, meth, 90)
