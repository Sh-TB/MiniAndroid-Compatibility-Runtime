#!/usr/bin/env python3
"""W17 Coder-4: decompile BundleKt.missingRequiredArguments + the lambda +
NavDeepLink name extraction — find the 'hostId'->'ostId' mangler."""
import sys
from loguru import logger
logger.remove()
from androguard.misc import AnalyzeDex

res = AnalyzeDex('/tmp/cb_nav.dex')
dx = res[-1]

def disasm(class_sub, method_sub, max_ins=100):
    found = False
    for c in dx.get_classes():
        if class_sub in c.name:
            for m in c.get_methods():
                if method_sub in (m.name or ''):
                    print(f'\n===== {c.name} -> {m.name} {m.descriptor} =====')
                    mm = m.get_method()
                    if not mm.get_code():
                        print('  (abstract/no code)'); continue
                    n = 0
                    for ins in mm.get_instructions():
                        print('  ', ins.get_name(), ins.get_output()[:125])
                        n += 1
                        if n >= max_ins:
                            print('   ...'); break
                    found = True
    if not found:
        print(f'!! nothing for {class_sub}#{method_sub}')

disasm('core/os/BundleKt', 'missingRequiredArguments', 110)
disasm('NavDestinationImpl$$ExternalSyntheticLambda1', 'invoke', 60)
# NavDeepLink arg-name path
for ms in ['getArgumentsNames', 'buildRegex']:
    disasm('navigation/NavDeepLink;', ms, 70)
