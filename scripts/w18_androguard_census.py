#!/usr/bin/env python3
"""W18 Coder-4: androguard-driven FULL API-DEMAND CENSUS for the 4 target APKs.

Doctrine (user directive, W18): androguard is the static oracle.
The runtime's uncaught-tail policy answers unknown methods with a generic
stub (null/false/0) SILENTLY — FinalStatus::HALTED_MISSING_METHOD is never
assigned — so the only reliable way to see what the apps DEMAND is a static
census of every external method/field reference in the DEX files.

Part 1 of 2: per-APK demand census.
  - parses every classes*.dex (androguard >= 4.1: DEX(raw_bytes))
  - class_defs across ALL dexes => app-owned class set
  - scans invoke-*/field access instructions; operands resolve directly to
    'LCls;->name(proto)ret' / 'LCls;->field type' strings
  - an external ref (class not defined in the app's own dexes) is DEMAND
Output: evidence/w18/demand_<pkg>.json  +  demand_summary.json

Run: python3 scripts/w18_androguard_census.py
"""
import json
import re
import sys
import zipfile
from collections import Counter, defaultdict
from pathlib import Path

BASE = Path('/home/z/my-project')
OUT = BASE / 'evidence/w18'
OUT.mkdir(parents=True, exist_ok=True)
DEX_CACHE = BASE / 'evidence/w18/dex_cache'

APPS = [
    ('TB', 'net.thunderbird.android', BASE / 'upload/net.thunderbird.android_33.apk'),
    ('TSK', 'com.keylesspalace.tusky', BASE / 'upload/com.keylesspalace.tusky_145.apk'),
    ('NC', 'com.nextcloud.client', BASE / 'upload/com.nextcloud.client_350000290.apk'),
    ('CB', 'org.connectbot', BASE / 'upload/org.connectbot_11101000.apk'),
]

MREF = re.compile(r'^(L[^;]+;)->([^\(]+)(\(.*)$')
FREF = re.compile(r'^(L[^;]+;)->(\S+) (.*)$')

INVOKE_WORDS = ('invoke-virtual', 'invoke-super', 'invoke-direct',
                'invoke-static', 'invoke-interface')
FIELD_PREFIXES = ('iget', 'iput', 'sget', 'sput')


def classify(desc: str) -> str:
    if desc.startswith('Ljava/') or desc.startswith('Ljavax/'):
        return 'java'
    if desc.startswith('Landroid/'):
        return 'android'
    if desc.startswith('Landroidx/'):
        return 'androidx'
    if desc.startswith('Lkotlin/') or desc.startswith('Lkotlinx/'):
        return 'kotlin'
    if desc.startswith('Lcom/google/') or desc.startswith('Lcom/android/'):
        return 'google'
    if desc.startswith('Lorg/'):
        return 'org'
    return 'other'


def census_app(tag: str, pkg: str, apk: Path) -> dict:
    from androguard.core.dex import DEX

    cache = DEX_CACHE / pkg
    cache.mkdir(parents=True, exist_ok=True)
    dex_paths = sorted(cache.glob('*.dex'))
    if not dex_paths:
        with zipfile.ZipFile(apk) as z:
            for n in z.namelist():
                if n.startswith('classes') and n.endswith('.dex'):
                    (cache / Path(n).name).write_bytes(z.read(n))
        dex_paths = sorted(cache.glob('*.dex'))
    print(f'[{tag}] {pkg}: {len(dex_paths)} dex files', flush=True)

    defined = set()
    invoke_counts = Counter()    # (cls, name) -> call sites
    invoke_protos = {}           # (cls, name) -> set of protos seen
    field_counts = Counter()     # (cls, field) -> access sites

    for dp in dex_paths:
        raw = dp.read_bytes()
        try:
            d = DEX(raw)
        except Exception as e:
            print(f'  WARN {dp.name}: {e}')
            continue
        for c in d.get_classes():
            defined.add(c.get_name())
        for c in d.get_classes():
            for m in c.get_methods():
                code = m.get_code()
                if code is None:
                    continue
                try:
                    bc = code.get_bc()
                except Exception:
                    continue
                if bc is None:
                    continue
                for ins in bc.get_instructions():
                    nm = ins.get_name()
                    if nm.startswith(INVOKE_WORDS):
                        ops = ins.get_operands()
                        if not ops:
                            continue
                        last = ops[-1]
                        if isinstance(last, tuple) and len(last) == 3 and isinstance(last[2], str):
                            mm = MREF.match(last[2])
                            if mm:
                                key = (mm.group(1), mm.group(2))
                                invoke_counts[key] += 1
                                invoke_protos.setdefault(key, set()).add(mm.group(3))
                    elif nm.startswith(FIELD_PREFIXES):
                        ops = ins.get_operands()
                        if not ops:
                            continue
                        last = ops[-1]
                        if isinstance(last, tuple) and len(last) == 3 and isinstance(last[2], str):
                            fm = FREF.match(last[2])
                            if fm:
                                field_counts[(fm.group(1), fm.group(2))] += 1

    ext_methods = defaultdict(list)
    for (cls, name), cnt in invoke_counts.items():
        if cls in defined:
            continue
        ext_methods[cls].append({'name': name,
                                 'protos': sorted(invoke_protos[(cls, name)]),
                                 'callsites': cnt})
    ext_fields = defaultdict(list)
    for (cls, name), cnt in field_counts.items():
        if cls in defined:
            continue
        ext_fields[cls].append({'name': name, 'accesses': cnt})

    ns_cls = Counter()
    ns_calls = Counter()
    for cls, lst in ext_methods.items():
        ns = classify(cls)
        ns_cls[ns] += 1
        ns_calls[ns] += sum(e['callsites'] for e in lst)

    result = {
        'apk': apk.name,
        'n_dex': len(dex_paths),
        'n_defined_classes': len(defined),
        'n_external_classes': len(ext_methods),
        'n_external_method_refs': sum(len(v) for v in ext_methods.values()),
        'n_external_field_refs': sum(len(v) for v in ext_fields.values()),
        'total_external_invokes': sum(invoke_counts.values()) - sum(
            invoke_counts[k] for k in invoke_counts if k[0] in defined),
        'ns_class_counts': dict(ns_cls),
        'ns_invoke_counts': dict(ns_calls),
        'methods': {cls: sorted(lst, key=lambda e: -e['callsites'])
                    for cls, lst in ext_methods.items()},
        'fields': {cls: sorted(lst, key=lambda e: -e['accesses'])
                   for cls, lst in ext_fields.items()},
    }
    (OUT / f'demand_{pkg}.json').write_text(json.dumps(result))
    print(f'  defined={len(defined)} ext_cls={len(ext_methods)} '
          f'ext_mref={result["n_external_method_refs"]} '
          f'ext_invoke={result["total_external_invokes"]} ns={dict(ns_calls)}', flush=True)
    return result


def main():
    import gc
    import subprocess
    all_res = {}
    for tag, pkg, apk in APPS:
        if not apk.exists():
            print(f'[{tag}] MISSING APK: {apk}')
            continue
        # resume support + memory isolation: each app in its own subprocess
        outp = OUT / f'demand_{pkg}.json'
        if outp.exists():
            print(f'[{tag}] {pkg}: cached, skip')
            all_res[pkg] = json.loads(outp.read_text())
            continue
        r = subprocess.run([sys.executable, __file__, '--one', pkg])
        if r.returncode != 0 or not outp.exists():
            print(f'[{tag}] {pkg}: SUBPROCESS FAILED rc={r.returncode}')
            continue
        all_res[pkg] = json.loads(outp.read_text())
        gc.collect()
    (OUT / 'demand_summary.json').write_text(json.dumps(all_res, indent=1))
    print('WROTE', OUT / 'demand_summary.json')


if __name__ == '__main__':
    if len(sys.argv) >= 3 and sys.argv[1] == '--one':
        target = sys.argv[2]
        for tag, pkg, apk in APPS:
            if pkg == target:
                census_app(tag, pkg, apk)
                break
    else:
        main()
