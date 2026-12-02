#!/usr/bin/env python3
"""W17 Coder-4 androguard recon: pin the exact next-divergence call sites
in the 4APP corpus BEFORE re-implementing W16 + the W17 probes.

Targets:
  TB  net.thunderbird.android_33      Koin Scope.resolveFromContext chain
  TSK com.keylesspalace.tusky_145     BottomSheetBehavior.from / onAttachedToLayoutParams
  NC  com.nextcloud.client_350000290  WorkContinuationImpl.mWork / EnqueueUtilsKt
  CB  org.connectbot_11101000         post-NavHost frontier census

Fast pass: DEX string/method tables only (no dx cross-refs) — targeted.
"""
import sys, json, zipfile, io
from loguru import logger
logger.remove()  # silence androguard's loguru DEBUG flood
from androguard.core.dex import DEX

APKS = {
    'TB':  '/home/z/my-project/upload/net.thunderbird.android_33.apk',
    'TSK': '/home/z/my-project/upload/com.keylesspalace.tusky_145.apk',
    'NC':  '/home/z/my-project/upload/com.nextcloud.client_350000290.apk',
    'CB':  '/home/z/my-project/upload/org.connectbot_11101000.apk',
}

# per-app probes: (label, class-name substring, method-name substring)
PROBES = {
    'TB': [
        ('scope-resolve', 'Scope', 'resolveFromContext'),
        ('registry-get', 'InstanceRegistry', 'resolveFromContext'),
        ('reversed-list', 'ReversedListReadOnly', None),
        ('koin-get', 'KClassExtKt', 'getFullName'),
        ('qualifier', 'StringQualifier', 'getValue'),
        ('linked-scopes', 'Scope', 'linkTo'),
    ],
    'TSK': [
        ('bsb-from', 'BottomSheetBehavior', 'from'),
        ('bsb-attached', 'BottomSheetBehavior', 'onAttachedToLayoutParams'),
        ('coord-layout', 'CoordinatorLayout', 'onLayoutChild'),
    ],
    'NC': [
        ('enqueue-utils', 'EnqueueUtilsKt', 'checkContentUriTriggerWorkerLimits'),
        ('work-continuation', 'WorkContinuationImpl', None),
        ('work-info', 'WorkInfo', None),
    ],
    'CB': [
        ('nav-host', 'NavHostController', None),
        ('compose-view', 'AndroidComposeView', 'dispatchDraw'),
    ],
}

def iter_dex_names(path):
    """Yield (dex_name, method_full) for every method in every classesN.dex."""
    zf = zipfile.ZipFile(path)
    names = [n for n in zf.namelist() if n.endswith('.dex')]
    for n in names:
        try:
            d = DEX(zf.read(n))
        except Exception as e:
            print(f'  ! {n}: {e}', file=sys.stderr)
            continue
        for m in d.get_methods():
            cls = m.get_class_name() or ''
            yield n, cls, m.get_name(), m.get_descriptor()

def main():
    only = sys.argv[1:] or list(APKS)
    out = {}
    for tag in only:
        path = APKS[tag]
        print(f'== {tag} : {path.rsplit("/",1)[1]}', flush=True)
        hits = {label: [] for label, _, _ in PROBES[tag]}
        n_dex = n_methods = 0
        for dexn, cls, mname, desc in iter_dex_names(path):
            n_methods += 1
            for label, csub, msub in PROBES[tag]:
                if csub in cls and (msub is None or msub in mname):
                    if len(hits[label]) < 8:
                        hits[label].append(f'{cls}->{mname}{desc}')
        out[tag] = dict(apk=path.rsplit('/',1)[1], n_methods_scanned=n_methods, hits=hits)
        for label, lst in hits.items():
            print(f'  [{label}] {len(lst)}+ found')
            for x in lst[:6]:
                print(f'      {x}')
    json.dump(out, open('/home/z/my-project/evidence/w17/androguard_recon.json','w'), indent=1)
    print('saved evidence/w17/androguard_recon.json')

if __name__ == '__main__':
    main()
