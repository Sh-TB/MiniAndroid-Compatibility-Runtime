#!/usr/bin/env python3
"""W20 Coder-4 regression battery: 11 corpus titles + goldens on the W20
binary (F-C4-696..721). Regression law: no B anchor may drop vs the
W10/W12 recorded tiers; the goldens (bouncy/unote/dooz) byte-exact.
"""
import json, sys, shutil
from pathlib import Path

BASE = Path('/home/z/my-project')
sys.path.insert(0, str(BASE / 'scripts'))
import s188_w2_first_renders as w2

w2.OUT = BASE / 'evidence/w20'
w2.RUNS = w2.OUT / 'runs'

TITLES = [
    'com.justdeax.composeStopwatch', 'tibarj.tranquilstopwatch',
    'com.qwde.ccm', 'eu.quelltext.memory', 'cos.premy.mines',
    'eu.veldsoft.no.thanks', 'com.sidhant.queens',
    'com.simondalvai.ball2box', 'xyz.deepdaikon.quinb',
    'org.secuso.privacyfriendlybattleship',
    'crypto.o0o0o0o0o.games.blackjack',
]

FLOOR = {
    'com.justdeax.composeStopwatch': 'FLAT_TWO_TONE_OR_BLANK',
    'tibarj.tranquilstopwatch': 'FLAT_TWO_TONE_OR_BLANK',
    'com.qwde.ccm': 'FLAT_TWO_TONE_OR_BLANK',
    'eu.quelltext.memory': 'B_STRUCTURED',
    'cos.premy.mines': 'B_STRUCTURED',
    'eu.veldsoft.no.thanks': 'B_STRUCTURED',
    'com.sidhant.queens': 'FLAT_TWO_TONE_OR_BLANK',
    'com.simondalvai.ball2box': 'FLAT_TWO_TONE_OR_BLANK',
    'xyz.deepdaikon.quinb': 'FLAT_TWO_TONE_OR_BLANK',
    'org.secuso.privacyfriendlybattleship': 'FLAT_TWO_TONE_OR_BLANK',
    'crypto.o0o0o0o0o.games.blackjack': 'B_STRUCTURED',
}
ORDER = {'FLAT_TWO_TONE_OR_BLANK': 0, 'B_STRUCTURED': 1, 'A_STRUCTURED': 2}

GOLDENS = {
    'bouncy': '8a6c24ac',
    'unote': '3b8dcb0a',
    'dooz': '31ddd4d5',
    'opencalc': 'a84863964c6172d1',
}

def main():
    results = []
    drops = []
    for t in TITLES:
        print('==', t, flush=True)
        apk = BASE / f'upload/stuck_apks/{t}.apk'
        if not apk.exists():
            results.append(dict(pkg=t, status='NO_APK'))
            continue
        try:
            r = w2.run_one(t, str(apk))
            results.append(r)
            tier = r.get('tier') or r.get('timed_face', {}).get('tier', '?')
            floor = FLOOR.get(t)
            if floor and tier in ORDER and floor in ORDER and ORDER[tier] < ORDER[floor]:
                drops.append(dict(pkg=t, tier=tier, floor=floor))
            print('  tier=', tier, 'floor=', floor, flush=True)
        except Exception as e:
            results.append(dict(pkg=t, status='RUN_ERR', error=str(e)[:200]))
            print('  ERR', e, flush=True)
    (w2.OUT / 'W20_BATTERY.json').write_text(json.dumps(results, indent=1))
    print('DROPS:', drops)
    print('BATTERY', 'CLEAN' if not drops else f'REGRESSION x{len(drops)}')

    # goldens (canonical APKs; sha16 of the final frame)
    print('== goldens', flush=True)
    import hashlib
    gres = {}
    CANON = {
        'bouncy': 'com.dozingcatsoftware.bouncy_43.apk',
        'unote': 'app.varlorg.unote_30.apk',
        'dooz': 'io.github.yamin8000.dooz_23.apk',
        'opencalc': 'com.darkempire78.opencalculator_53.apk',
    }
    for name in ('bouncy', 'unote', 'dooz'):
        try:
            r = w2.run_one(name, str(BASE / 'upload/canonical_apks' / CANON[name]))
            shot = r.get('screenshot') or r.get('final_frame')
            if shot and Path(shot).exists():
                h = hashlib.sha256(Path(shot).read_bytes()).hexdigest()[:16]
            else:
                h = 'NO_SHOT'
            gres[name] = h
            print(f'  {name}: {h} (want {GOLDENS[name]})',
                  'OK' if h == GOLDENS[name] else 'DIFF', flush=True)
        except Exception as e:
            gres[name] = f'ERR {str(e)[:80]}'
            print('  ERR', e, flush=True)
    (w2.OUT / 'W20_GOLDENS.json').write_text(json.dumps(gres, indent=1))

if __name__ == '__main__':
    main()
