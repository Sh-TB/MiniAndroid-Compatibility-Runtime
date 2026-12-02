#!/usr/bin/env python3
"""r4_golden_diff.py — R4 AUDIT: (1) verify the archive golden PNGs against
the pinned sha16 hashes; (2) hash the r4 wall faces against the pins;
(3) pixel-diff the r4 faces against the archive goldens."""
import hashlib
from PIL import Image, ImageChops

F = '/home/z/my-project/upload/x_full/cpu-stats-full-evidence/frames'
GOLDENS = [
    ('w33/main_f003_settled_golden.png', '59c1c1c6fcd684e0', 'main settled f003 THE anchor'),
    ('w33/main_f000_minface.png',        'cfa3b274553e5da1', 'main min face pre-W34 (documented re-baseline)'),
    ('w34/main_f000_rebase.png',         '65ebe061d70cb0d3', 'main min face post-W34'),
    ('w34/main_f003_golden_held.png',    '59c1c1c6fcd684e0', 'main settled held W34'),
    ('w38/w38_config_onecopy_84bc01df.png', '84bc01df002e6f6c', 'config one-copy face'),
    ('w38/w38_toggle_flipped_onecopy_7ee8a1f0.png', '7ee8a1f0c63cfbb4', 'toggle flipped one-copy'),
]
R4 = [
    ('/tmp/r4_main_1/frames/frame_000.png', '65ebe061d70cb0d3', 'r4 main f000 (min face post-W34)'),
    ('/tmp/r4_main_1/frames/frame_003.png', '59c1c1c6fcd684e0', 'r4 main f003 (THE anchor)'),
    ('/tmp/r4_main_2/frames/frame_003.png', '59c1c1c6fcd684e0', 'r4 main2 f003'),
    ('/tmp/r4_main_3/frames/frame_003.png', '59c1c1c6fcd684e0', 'r4 main3 f003'),
    ('/tmp/r4_cfg/frames/frame_001.png',    '84bc01df002e6f6c', 'r4 config face (one-copy)'),
    ('/tmp/r4_toggle_1/frames/frame_002.png', '7ee8a1f0c63cfbb4', 'r4 toggle post-tap (flipped one-copy)'),
]
PAIRS = [
    ('/tmp/r4_main_1/frames/frame_003.png', 'w34/main_f003_golden_held.png', 'r4 main f003 vs golden anchor'),
    ('/tmp/r4_main_1/frames/frame_000.png', 'w34/main_f000_rebase.png',      'r4 main f000 vs post-W34 min face'),
    ('/tmp/r4_cfg/frames/frame_001.png',    'w38/w38_config_onecopy_84bc01df.png', 'r4 config face vs one-copy'),
    ('/tmp/r4_toggle_1/frames/frame_002.png', 'w38/w38_toggle_flipped_onecopy_7ee8a1f0.png', 'r4 toggle face vs flipped one-copy'),
]

def sha16(p):
    return hashlib.sha256(open(p, 'rb').read()).hexdigest()[:16]

print('== archive golden verification (input evidence, untouched) ==')
for rel, pin, label in GOLDENS:
    h = sha16(f'{F}/{rel}')
    print(f'  {"MATCH " if h == pin else "DIFFER"} {label}: {h} vs pin {pin}')

print('== r4 faces vs pins ==')
all_ok = True
for p, pin, label in R4:
    try:
        h = sha16(p)
    except OSError as e:
        print(f'  MISSING {label}: {e}')
        all_ok = False
        continue
    ok = h == pin
    all_ok = all_ok and ok
    print(f'  {"MATCH " if ok else "DIFFER"} {label}: {h} vs pin {pin}')
print(f'R4_FACE_PINS_ALL_MATCH={all_ok}')

print('== pixel diff: r4 faces vs archive goldens ==')
for mp, gp, label in PAIRS:
    try:
        a = Image.open(mp).convert('RGB')
        b = Image.open(f'{F}/{gp}').convert('RGB')
    except Exception as e:
        print(f'  {label}: LOAD ERROR {e}')
        continue
    if a.size != b.size:
        print(f'  {label}: SIZE DIFFER r4{a.size} vs golden{b.size}')
        continue
    diff = ImageChops.difference(a, b).convert('L')
    hist = diff.histogram()
    changed = sum(hist[1:])
    total = a.size[0] * a.size[1]
    bbox = diff.getbbox()
    print(f'  {label}: changed {changed}/{total} px ({100*changed/total:.4f}%) bbox={bbox}')
