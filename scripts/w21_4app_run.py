#!/usr/bin/env python3
"""W21: 4APP regression battery on the MERGED tree (HEAD 2f0550ed = S206 +
W17-W20 laws + framework_res/resources.arsc). Adapts the W20 4APP harness
(scripts/w20_4app_run.py, invoked as `w20_4app_run.py <tag> 45`):
45s boots + MINIANDROID_STUB_CENSUS=1 -> per-app uncaught counts + stub
censuses; NC additionally gets MINIANDROID_W20_MAP=1 (W20-GET injector-map
hits, per the W20 K-3 verify pattern).

Store: evidence/w21/store is a copy of evidence/w20/store (warm app data,
no base.apk) so every app reinstalls exactly like W20's final4 tag did —
the only variable vs the W20 reference is the binary (S206 + framework
table).

Usage:
  python3 w21_4app_run.py install <tb|tsk|nc|cb|pkg-substring>
  python3 w21_4app_run.py run    <tb|tsk|nc|cb|pkg-substring>
  python3 w21_4app_run.py merge          # parts/* -> evidence/w21/W21_4APP.json
"""
import json, subprocess, re, sys, shutil, hashlib, os, time
from pathlib import Path

BASE = Path('/home/z/my-project')
BIN = BASE / 'miniandroid/build/miniandroid'
OUT = BASE / 'evidence/w21'
PARTS = OUT / 'parts'
PARTS.mkdir(parents=True, exist_ok=True)
TAG = 'w21'
SECS = 45

APPS = [
    ('tb',  'net.thunderbird.android', BASE / 'upload/net.thunderbird.android_33.apk'),
    ('tsk', 'com.keylesspalace.tusky', BASE / 'upload/com.keylesspalace.tusky_145.apk'),
    ('nc',  'com.nextcloud.client',    BASE / 'upload/com.nextcloud.client_350000290.apk'),
    ('cb',  'org.connectbot',          BASE / 'upload/org.connectbot_11101000.apk'),
]
STORE = OUT / 'store'


def pick(sel):
    if not sel:
        return APPS
    s = sel.lower()
    out = [a for a in APPS if s in a[0] or s in a[1]]
    if not out:
        sys.exit('no app matches %r (known: %s)' % (sel, [a[0] for a in APPS]))
    return out


def install(pkg, apk):
    t0 = time.time()
    r = subprocess.run([str(BIN), 'install', str(apk), '--data-root', str(STORE)],
                       capture_output=True, timeout=600)
    dt = time.time() - t0
    ok = (STORE / 'data' / 'app' / pkg / 'base.apk').exists()
    print('install %-28s rc=%s %.1fs base.apk=%s' % (pkg, r.returncode, dt, ok))
    if not ok:
        print((r.stdout[-500:] + r.stderr[-500:]).decode('utf-8', 'ignore'))
    return ok


def analyze(pkg, console, rundir):
    log = console.read_text(errors='ignore')
    lines = log.splitlines()
    # grep -ci "uncaught" (per W21 spec) + the W20-comparable regex count
    uc_lines = [l for l in lines if 'uncaught' in l.lower()]
    uncaught_w20 = re.findall(r'FATAL|Uncaught|uncaught at caller', log)
    excs = re.findall(r'(\w+(?:Exception|Error)[^:\n]*(?::[^\n]*)?)', log)
    # F-NEW-200 success roll-up census
    m = re.search(r'F-NEW-200 stub-census: ([\d,]+) IMPLEMENTED, (\d+) STUBBED,'
                  r' (\d+) MISSING, (\d+) ERROR', log)
    f200 = dict(implemented=int(m.group(1).replace(',', '')), stubbed=int(m.group(2)),
                missing=int(m.group(3)), error=int(m.group(4))) if m else None
    # F-C4-633 generic-stub census
    census_map = {k: int(v) for k, v in
                  re.findall(r'\[STUB-CENSUS\] \d+ (\S+) = (\d+)', log)}
    uniq = re.findall(r'\[STUB-CENSUS\] unique=(\d+)', log)
    # verdict (trace_summary first, log fallback)
    verdict = None
    ts = rundir / 'trace_summary.json'
    if ts.exists():
        try:
            d = json.loads(ts.read_text())
            fa = d.get('frame_analysis') or {}
            verdict = {k: fa[k] for k in
                       ('verdict', 'first_missing_stage', 'app_owned_pixels',
                        'unique_colors', 'deferred_ui_pending')
                       if k in fa} or None
        except Exception as e:
            verdict = {'parse_error': str(e)}
    if not verdict:
        vm = re.search(r'verdict[=: ]+(\S+)', log)
        verdict = vm.group(1) if vm else None
    shot = None
    for cand in ([rundir / 'final_frame.png'] +
                 sorted(rundir.glob('**/*.png'), reverse=True)):
        if cand.exists():
            shot = cand
            break
    shot_sha = hashlib.sha256(shot.read_bytes()).hexdigest()[:16] if shot else ''
    w20get = re.findall(r'\[W20-GET\] .*?hit=(\d)', log)
    return dict(
        status='OK',
        face=shot_sha or None, screenshot=str(shot) if shot else None,
        uncaught=len(uc_lines), uncaught_w20regex=len(uncaught_w20),
        last_uncaught=uc_lines[-2:],
        last_exc=(excs[-6:] if excs else []),
        stub_census=dict(unique=(int(uniq[-1]) if uniq else 0),
                         calls=sum(census_map.values()), f200=f200,
                         top=sorted(census_map.items(), key=lambda kv: -kv[1])[:20]),
        verdict=verdict,
        f696_windows=log.count('F696-CREATED-WINDOW'),
        f720_nevernull=log.count('F720-NEVERNULL'),
        w20_get_total=len(w20get),
        w20_get_hits=sum(int(h) for h in w20get),
        log=str(console), log_lines=len(lines), secs=SECS,
    )


def run_one(pkg, apk):
    print('==', pkg, flush=True)
    if not (STORE / 'data' / 'app' / pkg / 'base.apk').exists():
        if not install(pkg, apk):
            part = dict(status='INSTALL_FAIL', pkg=pkg)
            (PARTS / f'{TAG}_{pkg}.json').write_text(json.dumps(part, indent=1))
            return part
    rundir = OUT / f'run_{TAG}_{pkg}'
    shutil.rmtree(rundir, ignore_errors=True)
    console = OUT / f'{TAG}_{pkg}.console.log'
    env = dict(os.environ)
    env['MINIANDROID_STUB_CENSUS'] = '1'
    if pkg == 'com.nextcloud.client':
        env['MINIANDROID_W20_MAP'] = '1'   # W20-GET injector-map forensics (NC only)
    cmd = [str(BIN), 'run', '--execution-mode', 'real-dalvik',
           '--data-root', str(STORE), '-o', str(rundir),
           '--package', pkg, '--max-seconds', str(SECS), '--trace']
    t0 = time.time()
    with open(console, 'wb') as cf:
        try:
            subprocess.run(cmd, stdout=cf, stderr=subprocess.STDOUT,
                           cwd=str(BASE), timeout=SECS + 240, env=env)
        except subprocess.TimeoutExpired:
            print('   (run hit harness timeout — log kept)')
    dt = time.time() - t0
    r = analyze(pkg, console, rundir)
    r['run_seconds'] = round(dt, 1)
    (PARTS / f'{TAG}_{pkg}.json').write_text(json.dumps(r, indent=1))
    sc = r['stub_census']
    print('   uncaught(ci)=%d w20re=%d shot=%s verdict=%s f696=%d stubs=%d/%d%s' %
          (r['uncaught'], r['uncaught_w20regex'], r['face'] or 'NONE',
           (r['verdict'].get('verdict') if isinstance(r['verdict'], dict)
            else r['verdict']), r['f696_windows'],
           sc['unique'], sc['calls'],
           (' w20get=%d/%d' % (r['w20_get_hits'], r['w20_get_total']))
           if r['w20_get_total'] else ''))
    return r


def merge():
    merged = {}
    for _, pkg, _ in APPS:
        p = PARTS / f'{TAG}_{pkg}.json'
        if p.exists():
            merged[pkg] = json.loads(p.read_text())
    out = OUT / 'W21_4APP.json'
    out.write_text(json.dumps(merged, indent=1))
    print('saved', out, 'apps:', len(merged))
    return merged


if __name__ == '__main__':
    mode = sys.argv[1] if len(sys.argv) > 1 else 'run'
    sel = sys.argv[2] if len(sys.argv) > 2 else None
    if mode == 'merge':
        merge()
    elif mode == 'install':
        for short, pkg, apk in pick(sel):
            install(pkg, apk)
    else:
        for short, pkg, apk in pick(sel):
            run_one(pkg, apk)
        merge()
