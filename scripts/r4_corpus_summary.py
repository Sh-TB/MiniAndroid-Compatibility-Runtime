#!/usr/bin/env python3
# r4_corpus_summary.py — parse r4_corpus_results.txt + the post-hoc uncaught
# analysis into corpus_verdicts_r4.json.
# TWO verdict rules are recorded (the audit surfaced this divergence):
#   verdict            — the r3f-record rule: cross-run frame pins identical
#                        (rc recorded as data; 11 apps end rc=1 IDENTICALLY
#                        in the surviving r3f record and in r4)
#   rc_strict_verdict  — the wall script's own rule: rc!=0 downgrades to
#                        RC-FAIL even when pins are stable
import json, re

RES = '/home/z/my-project/download/render100_audit_r4/corpus/corpus_results.txt'
UNC = '/home/z/my-project/scripts/r4_corpus_uncaught.json'
OUT = '/home/z/my-project/scripts/corpus_verdicts_r4.json'

apps = {}
cur = None
for line in open(RES, encoding='utf-8', errors='replace'):
    line = line.rstrip('\n')
    m = re.match(r'^=== (.+)$', line)
    if m:
        cur = m.group(1)
        apps[cur] = {'verdict': 'NO-PKG', 'rc_strict_verdict': 'NO-PKG',
                     'rcs': [None, None, None], 'pins': {}}
        continue
    if cur is None:
        continue
    m = re.match(r'^run([123]) rc=(\d+)$', line)
    if m:
        apps[cur]['rcs'][int(m.group(1)) - 1] = int(m.group(2))
        continue
    m = re.match(r'^run([123]) (frame_\d+)\.png ([0-9a-f]{16})$', line)
    if m:
        run, frame, h = int(m.group(1)), m.group(2), m.group(3)
        if run == 1:
            apps[cur]['pins'][frame] = h
        continue
    m = re.match(r'^VERDICT (.+?): (.+)$', line)
    if m:
        apps[m.group(1)]['rc_strict_verdict'] = m.group(2)
        # r3f rule: stable pins (the wall only downgrades DETERMINISTIC ->
        # RC-FAIL for rc/NO-FRAMES; frames were cross-run equal whenever the
        # verdict is DETERMINISTIC or RC-FAIL)
        apps[m.group(1)]['verdict'] = \
            'DETERMINISTIC' if m.group(2).startswith('DETERMINISTIC') \
            or m.group(2) == 'RC-FAIL' else m.group(2)

try:
    unc = json.load(open(UNC))
    for a, rows in unc.items():
        if a in apps:
            apps[a]['runs_detail'] = rows
except OSError:
    pass

ndet = sum(1 for v in apps.values() if v['verdict'] == 'DETERMINISTIC')
nstrict = sum(1 for v in apps.values()
              if v['rc_strict_verdict'] == 'DETERMINISTIC')
out = {'meta': {'source': RES, 'apps': len(apps),
                'deterministic': ndet,
                'rc_strict_deterministic': nstrict,
                'verdict_rules_note':
                    'verdict = r3f-record rule (frame pins; rc recorded '
                    'as data — 11 apps end rc=1 IDENTICALLY in r3f and r4); '
                    'rc_strict_verdict = wall-script rule (rc!=0 -> RC-FAIL)'},
       'apps': apps}
with open(OUT, 'w') as f:
    json.dump(out, f, indent=1, sort_keys=True)
print(f'apps: {len(apps)}  DETERMINISTIC (r3f rule): {ndet}  '
      f'DETERMINISTIC (rc-strict): {nstrict}')
for name, v in sorted(apps.items()):
    if v['verdict'] != 'DETERMINISTIC':
        print(f'  NON-DET: {name} -> {v["verdict"]} '
              f'(strict: {v["rc_strict_verdict"]}) rcs={v["rcs"]}')
