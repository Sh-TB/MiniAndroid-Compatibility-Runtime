#!/usr/bin/env python3
"""R100-2: verify archive golden PNGs against pinned sha16 hashes, then
pixel-diff the merged-tree faces against the archive goldens."""
import hashlib, sys
from PIL import Image, ImageChops

F = '/home/z/my-project/upload/x_full/cpu-stats-full-evidence/frames'
GOLDENS = [
    ('w33/main_f003_settled_golden.png', '59c1c1c6fcd684e0', 'main settled f003 THE anchor'),
    ('w33/main_f000_minface.png',        'cfa3b274553e5da1', 'main min face pre-W34'),
    ('w34/main_f000_rebase.png',         '65ebe061d70cb0d3', 'main min face post-W34'),
    ('w34/main_f003_golden_held.png',    '59c1c1c6fcd684e0', 'main settled held W34'),
    ('w38/w38_config_onecopy_84bc01df.png', '84bc01df002e6f6c', 'config one-copy face'),
    ('w38/w38_toggle_flipped_onecopy_7ee8a1f0.png', '7ee8a1f0c63cfbb4', 'toggle flipped one-copy'),
]
MERGED = [
    ('/tmp/r100_main_1/frames/frame_000.png', 'd6aba51944bb9a23', 'merged main f000'),
    ('/tmp/r100_main_1/frames/frame_003.png', 'aa36afa1534d5ec0', 'merged main f003'),
    ('/tmp/r100_cfg/frames/frame_001.png',    '99280e87c4f18e68', 'merged config face'),
    ('/tmp/r100_toggle_1/frames/frame_002.png', '175ba34073758ea8', 'merged toggle post-tap'),
]

def sha16(p):
    return hashlib.sha256(open(p, 'rb').read()).hexdigest()[:16]

print('== archive golden verification ==')
ok = {}
for rel, pin, label in GOLDENS:
    h = sha16(f'{F}/{rel}')
    match = h == pin
    if match:
        ok[label] = f'{F}/{rel}'
    print(f'  {"MATCH " if match else "DIFFER"} {label}: {h} vs pin {pin}')

print('== merged faces re-hash ==')
for p, pin, label in MERGED:
    h = sha16(p)
    print(f'  {"MATCH " if h == pin else "DIFFER"} {label}: {h} vs session pin {pin}')

print('== pixel diff: merged faces vs nearest archive goldens ==')
PAIRS = [
    ('/tmp/r100_main_1/frames/frame_003.png', 'w34/main_f003_golden_held.png', 'main f003 vs golden anchor'),
    ('/tmp/r100_main_1/frames/frame_000.png', 'w34/main_f000_rebase.png',      'main f000 vs post-W34 min face'),
    ('/tmp/r100_cfg/frames/frame_001.png',    'w38/w38_config_onecopy_84bc01df.png', 'config face vs one-copy'),
    ('/tmp/r100_toggle_1/frames/frame_002.png', 'w38/w38_toggle_flipped_onecopy_7ee8a1f0.png', 'toggle face vs flipped one-copy'),
]
for mp, gp, label in PAIRS:
    try:
        a = Image.open(mp).convert('RGB')
        b = Image.open(f'{F}/{gp}').convert('RGB')
    except Exception as e:
        print(f'  {label}: LOAD ERROR {e}')
        continue
    if a.size != b.size:
        print(f'  {label}: SIZE DIFFER merged{a.size} vs golden{b.size}')
        continue
    diff = ImageChops.difference(a, b).convert('L')
    hist = diff.histogram()
    changed = sum(hist[1:])  # any non-zero difference
    total = a.size[0] * a.size[1]
    # bounding box of changed pixels
    bbox = diff.getbbox()
    # dominant rows of change
    w, h2 = a.size
    px = diff.load()
    rows = {}
    cols = {}
    for y in range(0, h2, 2):
        for x in range(0, w, 2):
            if px[x, y] > 8:
                rows[y // 64] = rows.get(y // 64, 0) + 1
                cols[x // 64] = cols.get(x // 64, 0) + 1
    top_rows = sorted(rows.items(), key=lambda kv: -kv[1])[:6]
    top_cols = sorted(cols.items(), key=lambda kv: -kv[1])[:6]
    print(f'  {label}: changed {changed}/{total} px ({100*changed/total:.2f}%) bbox={bbox}')
    print(f'    hot 64px-row bands (y-band, sampled hits): {top_rows}')
    print(f'    hot 64px-col bands (x-band, sampled hits): {top_cols}')
