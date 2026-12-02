#!/usr/bin/env python3
"""W21 Coder-4 regression battery: 11 corpus titles + goldens on the W21
binary (merged tree S206+W17-W20, F720 gated default-off, framework table
installed). Regression law: no B anchor may drop vs the W10/W12 recorded
tiers; the goldens (bouncy/unote/dooz) byte-exact.

Chunked invocation (whole battery exceeds a 9-min command cap; each chunk
below fits comfortably in one command):
  python3 scripts/w21_battery.py titles A     # titles[0:4]
  python3 scripts/w21_battery.py titles B     # titles[4:8]
  python3 scripts/w21_battery.py titles C     # titles[8:11] (merges verdict)
  python3 scripts/w21_battery.py titles 0 4   # explicit index range
  python3 scripts/w21_battery.py goldens      # bouncy/unote/dooz
  python3 scripts/w21_battery.py merge        # merge partials -> verdict
  python3 scripts/w21_battery.py all          # legacy single-shot (W20-style)
"""
import hashlib, json, shutil, sys
from pathlib import Path

BASE = Path('/home/z/my-project')
sys.path.insert(0, str(BASE / 'scripts'))
import s188_w2_first_renders as w2

w2.OUT = BASE / 'evidence/w21'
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
    'bouncy': 'ac44245d',
    'unote': '2a6571e8',
    'dooz': 'a0fae907',
}

CHUNKS = {'A': (0, 4), 'B': (4, 8), 'C': (8, 11)}
PARTIAL = 'W21_BATTERY_{}.json'


def clean_stale(tag):
    # Stale store_/rundirs from an earlier campaign on this OUT would poison
    # install detection (run_one picks any pre-existing data/app dir even if
    # the fresh install failed) -- always start the tag clean.
    for d in (w2.RUNS / f'store_{tag}', w2.RUNS / tag):
        shutil.rmtree(d, ignore_errors=True)


def run_title(t):
    apk = BASE / f'upload/stuck_apks/{t}.apk'
    if not apk.exists():
        print('  NO_APK', flush=True)
        return dict(pkg=t, status='NO_APK'), None
    try:
        clean_stale(t)
        r = w2.run_one(t, str(apk))
        tier = r.get('tier') or r.get('timed_face', {}).get('tier', '?')
        floor = FLOOR.get(t)
        drop = None
        if floor and tier in ORDER and floor in ORDER and ORDER[tier] < ORDER[floor]:
            drop = dict(pkg=t, tier=tier, floor=floor)
        print('  tier=', tier, 'floor=', floor, flush=True)
        return r, drop
    except Exception as e:
        print('  ERR', e, flush=True)
        return dict(pkg=t, status='RUN_ERR', error=str(e)[:200]), None


def run_titles(idxs, tag):
    results, drops = [], []
    for i in idxs:
        t = TITLES[i]
        print('==', t, flush=True)
        r, drop = run_title(t)
        results.append(r)
        if drop:
            drops.append(drop)
        # incremental write so a killed command keeps completed titles
        (w2.OUT / PARTIAL.format(tag)).write_text(json.dumps(results, indent=1))
    print('CHUNK', tag, 'DROPS:', drops, flush=True)
    merge()


def merge():
    """Merge chunk partials (in TITLES order) -> W21_BATTERY.json + verdict."""
    merged = []
    for c in 'ABC':
        p = w2.OUT / PARTIAL.format(c)
        if p.exists():
            merged.extend(json.loads(p.read_text()))
    seen, uniq = set(), []
    for r in merged:  # dedupe (rerun of a chunk overwrites its partial anyway)
        if r.get('pkg') not in seen:
            seen.add(r.get('pkg'))
            uniq.append(r)
    rank = {t: i for i, t in enumerate(TITLES)}
    uniq.sort(key=lambda r: rank.get(r.get('pkg'), 999))
    drops = []
    for r in uniq:
        t, floor = r.get('pkg'), FLOOR.get(r.get('pkg'))
        tier = r.get('tier') or r.get('timed_face', {}).get('tier')
        if floor and tier in ORDER and floor in ORDER and ORDER[tier] < ORDER[floor]:
            drops.append(dict(pkg=t, tier=tier, floor=floor))
    (w2.OUT / 'W21_BATTERY.json').write_text(json.dumps(uniq, indent=1))
    bad = [r.get('pkg') for r in uniq if r.get('status') != 'OK']
    if len(uniq) < len(TITLES):
        print('BATTERY INCOMPLETE', f'{len(uniq)}/{len(TITLES)} titles merged', flush=True)
    if bad:
        print('NON_OK_STATUS:', bad, flush=True)
    print('DROPS:', drops)
    print('BATTERY', 'CLEAN' if not drops else f'REGRESSION x{len(drops)}')


def run_goldens():
    # goldens (canonical APKs; sha16 of the final frame)
    print('== goldens', flush=True)
    CANON = {
        'bouncy': 'com.dozingcatsoftware.bouncy_43.apk',
        'unote': 'app.varlorg.unote_30.apk',
        'dooz': 'io.github.yamin8000.dooz_23.apk',
    }
    gres = {}
    ndiff = 0
    for name in ('bouncy', 'unote', 'dooz'):
        try:
            clean_stale(name)
            r = w2.run_one(name, str(BASE / 'upload/canonical_apks' / CANON[name]))
            shot = r.get('screenshot') or r.get('final_frame')
            if shot and Path(shot).exists():
                h = hashlib.sha256(Path(shot).read_bytes()).hexdigest()[:16]
            else:
                h = 'NO_SHOT'
            want = GOLDENS[name]
            gres[name] = h
            ok = h[:len(want)] == want  # want is the recorded sha16 prefix
            if not ok:
                ndiff += 1
            print(f'  {name}: {h} (want {want})',
                  'OK' if ok else 'DIFF', flush=True)
        except Exception as e:
            gres[name] = f'ERR {str(e)[:80]}'
            ndiff += 1
            print('  ERR', e, flush=True)
    (w2.OUT / 'W21_GOLDENS.json').write_text(json.dumps(gres, indent=1))
    print('GOLDENS', 'CLEAN' if ndiff == 0 else f'DIFF/ERR x{ndiff}')


def main():
    mode = sys.argv[1] if len(sys.argv) > 1 else 'all'
    if mode == 'titles':
        a = sys.argv[2] if len(sys.argv) > 2 else 'all'
        if a.upper() in CHUNKS:
            lo, hi = CHUNKS[a.upper()]
            run_titles(range(lo, hi), a.upper())
        elif a.isdigit() and len(sys.argv) > 3 and sys.argv[3].isdigit():
            run_titles(range(int(a), int(sys.argv[3])), f'R{a}_{sys.argv[3]}')
        else:
            run_titles(range(len(TITLES)), 'ALL')
    elif mode == 'goldens':
        run_goldens()
    elif mode == 'merge':
        merge()
    elif mode == 'all':
        run_titles(range(len(TITLES)), 'ALL')
        run_goldens()
    else:
        sys.exit(f'unknown mode {mode!r}: titles|goldens|merge|all')


if __name__ == '__main__':
    main()
