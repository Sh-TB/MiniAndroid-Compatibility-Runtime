#!/usr/bin/env python3
"""W17 Coder-4: R8-proof string probe — find WHICH DEX + which class holds the
exact IAE/NPE message strings, then locate the referencing methods.

Tusky: "The view is not a child of CoordinatorLayout"
NC:    WorkContinuationImpl / EnqueueUtils faces
"""
import sys, json, zipfile
from loguru import logger
logger.remove()
from androguard.core.dex import DEX

def scan(path, needles):
    zf = zipfile.ZipFile(path)
    dexes = sorted(n for n in zf.namelist() if n.endswith('.dex'))
    hits = []
    for n in dexes:
        try:
            d = DEX(zf.read(n))
        except Exception as e:
            print(f'! {n}: {e}', file=sys.stderr); continue
        smap = {}
        for s in d.get_strings():
            for needle in needles:
                if needle in s:
                    smap.setdefault(needle, []).append(s)
        if smap:
            print(f'  {n}:')
            for needle, strs in smap.items():
                print(f'    [{needle[:40]}] {len(strs)} strings')
                for s in strs[:4]:
                    print(f'        "{s[:110]}"')
            hits.append((n, smap))
    return hits

if __name__ == '__main__':
    which = sys.argv[1] if len(sys.argv) > 1 else 'TSK'
    if which == 'TSK':
        scan('/home/z/my-project/upload/com.keylesspalace.tusky_145.apk',
             ['not a child of CoordinatorLayout', 'BottomSheetBehavior',
              'app:layout_behavior', 'behavior_peekHeight'])
    elif which == 'NC':
        scan('/home/z/my-project/upload/com.nextcloud.client_350000290.apk',
             ['must not be null', 'checkContentUri', 'WorkContinuationImpl'])
    elif which == 'TB':
        scan('/home/z/my-project/upload/net.thunderbird.android_33.apk',
             ['NoDefinitionFoundException', 'org.koin', 'Definition not found'])
