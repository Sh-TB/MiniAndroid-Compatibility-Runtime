#!/usr/bin/env python3
"""W18 Coder-4 part 2: DEMAND (androguard census) vs SUPPLY (runtime source) diff.

Supply extraction (heuristic, low-false-negative by design):
  S1 class supply: every 'L...;' descriptor string literal anywhere in
     miniandroid/src/**/*.{cpp,h,cc,hpp} — the runtime explicitly knows the class.
  S2 method supply: for every 'ctx.class_name == "LCls;"' / 'class_desc ==
     "LCls;"' / 'name == "LCls;"' site, a WINDOW of following lines is scanned
     for 'm == "x"' / 'method_name == "x"' / 'name == "x"' literals -> the
     (class -> {methods}) supply map.

Gap classes:
  CLASS-GAP  : demanded external class with NO descriptor literal in source
               (100% generic-stub -> silent null/false/0).
  METHOD-GAP : demanded (class, method) where the class is known but the
               method never appears in its supply window (lower confidence —
               verified manually before law work).

Ranking: total call sites (all 4 apps), then #apps demanding, then name.
Output: evidence/w18/gap_report.json + gap_worklist.md

Run: python3 scripts/w18_gap_diff.py
"""
import json
import re
from collections import defaultdict
from pathlib import Path

BASE = Path('/home/z/my-project')
OUT = BASE / 'evidence/w18'
SRC = BASE / 'miniandroid' / 'src'

APPS = ['net.thunderbird.android', 'com.keylesspalace.tusky',
        'com.nextcloud.client', 'org.connectbot']

CLS_LIT = re.compile(r'"(L[A-Za-z0-9_/$;\[]+;)"')
CLS_GATE = re.compile(
    r'(?:ctx\.class_name|class_desc|class_name|cls|cname|kclass)\s*==\s*"(L[^"]+;)"')
METH_GATE = re.compile(
    r'(?:\bm|method_name|\bmethod|mn)\s*==\s*"([A-Za-z0-9_$<>]+)"')
WINDOW = 220  # lines after a class gate that belong to its dispatch block


def load_supply():
    class_supply = set()
    class_methods = defaultdict(set)   # cls -> method names
    files = sorted(SRC.rglob('*'))
    files = [f for f in files if f.suffix in ('.cpp', '.h', '.cc', '.hpp')]
    n_files = 0
    for f in files:
        try:
            lines = f.read_text(errors='ignore').splitlines()
        except Exception:
            continue
        n_files += 1
        for ln in lines:
            for m in CLS_LIT.finditer(ln):
                class_supply.add(m.group(1))
        # window scan for class->method pairs
        i = 0
        while i < len(lines):
            mg = CLS_GATE.search(lines[i])
            if mg:
                cls = mg.group(1)
                for j in range(i, min(i + WINDOW, len(lines))):
                    for mm in METH_GATE.finditer(lines[j]):
                        class_methods[cls].add(mm.group(1))
                    # stop window at the next class gate (new block)
                    if j > i and CLS_GATE.search(lines[j]):
                        break
                i += 1
            else:
                i += 1
    return class_supply, class_methods, n_files


def main():
    class_supply, class_methods, n_files = load_supply()
    print(f'supply: {n_files} source files, {len(class_supply)} class literals, '
          f'{len(class_methods)} gated classes with method windows')

    demand = {}
    for pkg in APPS:
        p = OUT / f'demand_{pkg}.json'
        if p.exists():
            demand[pkg] = json.loads(p.read_text())

    class_gaps = defaultdict(lambda: {'callsites': 0, 'apps': set(),
                                      'methods': {}, 'ns': ''})
    method_gaps = []

    for pkg, dd in demand.items():
        for cls, mlist in dd['methods'].items():
            total = sum(e['callsites'] for e in mlist)
            known_cls = cls in class_supply
            if not known_cls:
                g = class_gaps[cls]
                g['callsites'] += total
                g['apps'].add(pkg)
                g['ns'] = cls.split('/')[0][1:]
                for e in mlist:
                    g['methods'][e['name']] = e['callsites']
            else:
                mset = class_methods.get(cls, set())
                for e in mlist:
                    if e['name'] not in mset:
                        method_gaps.append({
                            'cls': cls, 'method': e['name'],
                            'protos': e['protos'], 'callsites': e['callsites'],
                            'app': pkg})

    # aggregate method gaps across apps
    agg = defaultdict(lambda: {'callsites': 0, 'apps': set(), 'protos': set()})
    for g in method_gaps:
        k = (g['cls'], g['method'])
        agg[k]['callsites'] += g['callsites']
        agg[k]['apps'].add(g['app'])
        agg[k]['protos'].update(g['protos'])
    method_gaps_agg = [
        {'cls': k[0], 'method': k[1], **v, 'apps': sorted(v['apps']),
         'protos': sorted(v['protos'])}
        for k, v in sorted(agg.items(), key=lambda kv: -kv[1]['callsites'])]

    class_gaps_list = [
        {'cls': cls, 'ns': g['ns'], 'callsites': g['callsites'],
         'apps': sorted(g['apps']),
         'top_methods': sorted(g['methods'].items(),
                               key=lambda kv: -kv[1])[:12]}
        for cls, g in sorted(class_gaps.items(),
                             key=lambda kv: -kv[1]['callsites'])]

    report = {
        'supply': {'n_class_literals': len(class_supply),
                   'n_gated_classes': len(class_methods)},
        'demand_apps': {pkg: {
            'external_classes': dd['n_external_classes'],
            'external_method_refs': dd['n_external_method_refs'],
            'total_external_invokes': dd['total_external_invokes']}
            for pkg, dd in demand.items()},
        'class_gaps_count': len(class_gaps_list),
        'method_gaps_count': len(method_gaps_agg),
        'class_gaps': class_gaps_list,
        'method_gaps': method_gaps_agg[:400],
    }
    (OUT / 'gap_report.json').write_text(json.dumps(report, indent=1))

    # markdown worklist
    md = ['# W18 androguard demand-vs-supply gap worklist', '',
          f'- supply: {len(class_supply)} class literals, '
          f'{len(class_methods)} gated classes',
          f'- class gaps (fully generic-stubbed): {len(class_gaps_list)}',
          f'- method gaps (class known, method absent): {len(method_gaps_agg)}',
          '', '## TOP 60 class gaps (by call sites)', '',
          '| # | class | ns | callsites | apps | top demanded methods |',
          '|---|-------|----|-----------|------|----------------------|']
    for i, g in enumerate(class_gaps_list[:60], 1):
        tm = ', '.join(f"{n}({c})" for n, c in g['top_methods'][:6])
        apps = '/'.join(a.split('.')[-1][:4] for a in g['apps'])
        md.append(f"| {i} | `{g['cls']}` | {g['ns']} | {g['callsites']} | "
                  f"{apps} | {tm} |")
    md += ['', '## TOP 80 method gaps (by call sites)', '',
           '| # | class | method | callsites | apps |', '|---|-------|--------|-----------|------|']
    for i, g in enumerate(method_gaps_agg[:80], 1):
        apps = '/'.join(a.split('.')[-1][:4] for a in g['apps'])
        md.append(f"| {i} | `{g['cls']}` | `{g['method']}` | {g['callsites']} | {apps} |")
    (OUT / 'gap_worklist.md').write_text('\n'.join(md) + '\n')
    print(f'WROTE {OUT}/gap_report.json')
    print(f'WROTE {OUT}/gap_worklist.md')
    print(f'class_gaps={len(class_gaps_list)} method_gaps={len(method_gaps_agg)}')


if __name__ == '__main__':
    main()
