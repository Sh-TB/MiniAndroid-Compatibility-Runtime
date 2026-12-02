#!/usr/bin/env python3
"""W19 Coder-4: androguard deep-dive tool — app code path extraction.
Usage: python3 w19_ag.py <apk> <class-regex> [method-regex]
Prints smali-level call/xref info for matched methods (decompiled via bytecode)."""
import sys, os, logging, pickle, re
logging.disable(logging.CRITICAL)
try:
    from loguru import logger
    logger.remove()
except Exception:
    pass

BASE = '/home/z/my-project'
CACHE = f'{BASE}/evidence/w18/dex_cache'
os.makedirs(CACHE, exist_ok=True)

def load(apk_path):
    key = os.path.basename(apk_path).replace('.apk', '')
    ck = os.path.join(CACHE, f'w19_{key}.pkl')
    if os.path.exists(ck):
        with open(ck, 'rb') as f:
            return pickle.load(f)
    from androguard.misc import AnalyzeAPK
    a, d, dx = AnalyzeAPK(apk_path)
    with open(ck, 'wb') as f:
        pickle.dump((a, d, dx), f)
    return a, d, dx

def show_method(m):
    print(f"=== {m.full_name}")
    try:
        ms = m.get_method()
        if ms is None:
            print("  (no bytecode)")
            return
        # disassembly via androguard DEX bytecode
        code = ms.get_code()
        if code is None:
            print("  (abstract/native)")
            return
        from androguard.core.analysis.analysis import MethodAnalysis
        print(f"  size={code.get_length()}")
    except Exception as e:
        print('  err', e)

if __name__ == '__main__':
    apk = sys.argv[1]
    cls_re = re.compile(sys.argv[2])
    m_re = re.compile(sys.argv[3]) if len(sys.argv) > 3 else None
    a, d, dx = load(apk)
    found = 0
    for m in dx.get_methods():
        fn = m.full_name
        if not cls_re.search(fn):
            continue
        if m_re and not m_re.search(fn.split('(')[0].split(';.')[-1] if ';.' in fn else fn):
            continue
        found += 1
        show_method(m)
        if found > 40:
            print('...truncated')
            break
    if not found:
        print('no match')
