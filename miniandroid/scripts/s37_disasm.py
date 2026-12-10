#!/usr/bin/env python3
"""S37: decompile a method's bytecode from the pinned cpustats APK with full
resolution. Usage: s37_disasm.py <Lclass;> <method> [descriptor-substr]
Ground-truth DEX tooling (androguard 4.x EncodedMethod API) — the S34 tool
retargeted at the #599 pin (jp.takke.cpustats_26.apk).
"""
import logging, sys, zipfile
logging.disable(logging.CRITICAL)
from androguard.core.dex import DEX

APK = '/home/z/my-project/research/cpustats_26.apk'


def main():
    cls = sys.argv[1]
    meth = sys.argv[2]
    dsub = sys.argv[3] if len(sys.argv) > 3 else None
    z = zipfile.ZipFile(APK)
    target = None
    for name in z.namelist():
        if name.startswith('classes') and name.endswith('.dex'):
            d = DEX(z.read(name))
            for c in d.get_classes():
                if c.get_name() != cls:
                    continue
                for m in c.get_methods():
                    if m.get_name() != meth:
                        continue
                    if dsub and dsub not in m.get_descriptor():
                        continue
                    target = (name, m)
                    break
                if target:
                    break
        if target:
            break
    if not target:
        print('NOT FOUND')
        return
    name, m = target
    print(f"=== {name} :: {cls}.{m.get_name()} {m.get_descriptor()} ===")
    code = m.get_code()
    if code is None:
        print('  (no code — abstract/native)')
        return
    bc = code.get_bc()
    idx = 0
    for ins in bc.get_instructions():
        try:
            out = ins.get_output()
        except Exception as e:
            out = f'<{e}>'
        print(f'  {idx:04x}: {ins.get_name()} {out}')
        idx += ins.get_length()


if __name__ == '__main__':
    main()
