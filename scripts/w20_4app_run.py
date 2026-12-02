#!/usr/bin/env python3
"""W20 Coder-4: 4APP runner with MINIANDROID_STUB_CENSUS — before/after
measurement. Usage: python3 w20_4app_run.py <tag> [secs]"""
import json, subprocess, re, sys, shutil, hashlib, os
from pathlib import Path

BASE = Path('/home/z/my-project')
BIN = BASE / 'miniandroid/build/miniandroid'
OUT = BASE / 'evidence/w20'
OUT.mkdir(parents=True, exist_ok=True)
TAG = sys.argv[1] if len(sys.argv) > 1 else 'run'
SECS = int(sys.argv[2]) if len(sys.argv) > 2 else 40

APPS = [
    ('net.thunderbird.android', BASE / 'upload/net.thunderbird.android_33.apk'),
    ('com.keylesspalace.tusky', BASE / 'upload/com.keylesspalace.tusky_145.apk'),
    ('com.nextcloud.client', BASE / 'upload/com.nextcloud.client_350000290.apk'),
    ('org.connectbot', BASE / 'upload/org.connectbot_11101000.apk'),
]

def run():
    results = {}
    for pkg, apk in APPS:
        print('==', pkg, flush=True)
        store = OUT / 'store'
        store.mkdir(parents=True, exist_ok=True)
        if not (store / 'data' / 'app' / pkg / 'base.apk').exists():
            subprocess.run([str(BIN), 'install', str(apk), '--data-root', str(store)],
                           capture_output=True, timeout=900)
        rundir = OUT / f'run_{TAG}_{pkg}'
        shutil.rmtree(rundir, ignore_errors=True)
        console = OUT / f'{TAG}_{pkg}.console.log'
        env = dict(os.environ)
        env['MINIANDROID_STUB_CENSUS'] = '1'
        cmd = [str(BIN), 'run', '--execution-mode', 'real-dalvik',
               '--data-root', str(store), '-o', str(rundir),
               '--package', pkg, '--max-seconds', str(SECS), '--trace']
        with open(console, 'wb') as cf:
            try:
                subprocess.run(cmd, stdout=cf, stderr=subprocess.STDOUT,
                               cwd=str(BASE), timeout=SECS + 240, env=env)
            except subprocess.TimeoutExpired:
                pass
        log = console.read_text(errors='ignore')
        # F-C4-696 note: the honest count includes the engine's lowercase
        # "uncaught at caller" APP-BOUNDARY unwind lines (the W20 NPE faces
        # surfaced there while the old capital-U-only regex read 0).
        uncaught = re.findall(r'FATAL|Uncaught|uncaught at caller', log)
        excs = re.findall(r'(\w+(?:Exception|Error)[^:\n]*(?::[^\n]*)?)', log)
        shot = None
        for cand in ([rundir / 'final_frame.png'] +
                     sorted(rundir.glob('**/*.png'), reverse=True)):
            if cand.exists():
                shot = cand; break
        shot_sha = ''
        if shot:
            shot_sha = hashlib.sha256(shot.read_bytes()).hexdigest()[:16]
        census_rows = re.findall(
            r'\[STUB-CENSUS\] \d+ (\S+) = (\d+)', log)
        census_map = {k: int(v) for k, v in census_rows}
        uniq = re.findall(r'\[STUB-CENSUS\] unique=(\d+)', log)
        results[pkg] = dict(
            status='OK', uncaught=len(uncaught),
            last_exc=(excs[-6:] if excs else []),
            screenshot=str(shot) if shot else None, shot_sha16=shot_sha,
            log_lines=len(log.splitlines()),
            stub_unique=(int(uniq[-1]) if uniq else 0),
            stub_calls=sum(census_map.values()),
            stub_top=sorted(census_map.items(),
                            key=lambda kv: -kv[1])[:20])
        print('   uncaught=%d shot=%s stub_unique=%s calls=%d' %
              (len(uncaught), shot_sha or 'NONE',
               results[pkg]['stub_unique'], results[pkg]['stub_calls']))
    out = OUT / f'{TAG}_4app.json'
    out.write_text(json.dumps(results, indent=1))
    print('saved', out)

if __name__ == '__main__':
    run()
