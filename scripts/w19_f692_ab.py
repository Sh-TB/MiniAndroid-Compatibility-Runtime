#!/usr/bin/env python3
"""W19: F-C4-692 A/B — MINIANDROID_F692_LAW=1 executes the androidx
FragmentManager.dispatchStateChange bytecode (the EXP-045 guard skip).
Runs TSK (fragment-driven UI) with the gate ON, compares face/uncaught/
progress vs the W19 default run."""
import json, os, re, subprocess, sys, shutil, hashlib
from pathlib import Path

BASE = Path('/home/z/my-project')
BIN = BASE / 'miniandroid/build/miniandroid'
OUT = BASE / 'evidence/w19'
pkg = 'com.keylesspalace.tusky'
apk = BASE / 'upload/com.keylesspalace.tusky_145.apk'

store = OUT / ('store_' + pkg)
store.mkdir(parents=True, exist_ok=True)
if not (store / 'data').exists():
    subprocess.run([str(BIN), 'install', str(apk), '--data-root', str(store)],
                   capture_output=True, timeout=600)
apps = store / 'data' / 'app'
ds = [d.name for d in sorted(apps.iterdir())
      if d.is_dir() and (d / 'base.apk').exists()]
pkg_real = ds[0]
rundir = OUT / 'run_f692_tsk'
shutil.rmtree(rundir, ignore_errors=True)
console = OUT / 'f692_tsk.console.log'
env = dict(os.environ)
env['MINIANDROID_F692_LAW'] = '1'
env['MINIANDROID_STUB_CENSUS'] = '1'
with open(console, 'wb') as cf:
    try:
        subprocess.run([str(BIN), 'run', '--execution-mode', 'real-dalvik',
                        '--data-root', str(store), '-o', str(rundir),
                        '--package', pkg_real, '--seconds', '40', '--trace'],
                       stdout=cf, stderr=subprocess.STDOUT, timeout=320, env=env)
    except subprocess.TimeoutExpired:
        pass
log = console.read_text(errors='ignore')
shot = rundir / 'final_frame.png'
face = hashlib.sha256(shot.read_bytes()).hexdigest()[:16] if shot.exists() else None
f692 = re.findall(r'\[F692-EXEC\]', log)
frag = re.findall(r'Fragment.*onCreateView|onAttach.*dispatched', log)
uncaught = re.findall(r'FATAL|Uncaught', log)
verdict = re.findall(r'FRAME_ANALYSIS state=(\w+)', log)
infinite = 'loop' in log and f692 and log.count('F692-EXEC') > 500
print(json.dumps(dict(
    f692_exec_count=len(f692), uncaught=len(uncaught),
    verdict=verdict[-1] if verdict else None, face=face,
    infinite_loop_suspected=infinite,
    log_lines=len(log.splitlines())), indent=1))
