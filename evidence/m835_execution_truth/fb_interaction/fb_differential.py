#!/usr/bin/env python3
"""m835_fb_differential.py — Frozen Bubble reference-frame differential
(#859 RENDER stage): MiniAndroid framebuffer vs the Android 2.2 reference
playfield at the same 320x480/density-160 profile. Region-based metrics
(HUD, bubble board, launcher), not a single global number."""
from PIL import Image
import json, sys

O = '/tmp/my-project/m835_fb_interaction'
R = ('/tmp/my-project/MiniAndroid-Compatibility-Runtime/'
     'evidence/m76_api8_froyo/reference/frozenbubble')

def load(p):
    return Image.open(p).convert('RGB')

def region_stats(im, box):
    """Mean color + row-banding census for a region box (l,t,r,b)."""
    px = im.crop(box)
    w, h = px.size
    data = list(px.getdata())
    n = len(data)
    mean = tuple(sum(c[i] for c in data) // n for i in range(3))
    # distinct-color census (quantized to 32-levels) — the bubble-band
    # geometry proxy: how many distinct color families occupy the region
    quant = {}
    for c in data:
        q = (c[0] // 32, c[1] // 32, c[2] // 32)
        quant[q] = quant.get(q, 0) + 1
    distinct = len([k for k, v in quant.items() if v > n * 0.005])
    return mean, distinct

def row_nonbg(im, bg=(0, 0, 0)):
    """Per-row count of pixels differing from the dominant bg by >40."""
    w, h = im.size
    rows = []
    for y in range(h):
        cnt = 0
        for x in range(0, w, 4):
            p = im.getpixel((x, y))
            if abs(p[0]-bg[0]) + abs(p[1]-bg[1]) + abs(p[2]-bg[2]) > 120:
                cnt += 1
        rows.append(cnt)
    return rows

mini = load(f'{O}/control/screenshot.png')
ref_menu = load(f'{R}/ref_fb_menu_playfield.png')
ref_play = load(f'{R}/ref_fb_before_shot.png')

out = {'profile': '320x480 density160 API8', 'regions': {}}

# Region map (the FB layout): HUD/score top band, bubble board, launcher
# bottom area. The reference playfield geometry (from the M76 record):
REGIONS = {
    'hud_top': (0, 0, 320, 24),
    'bubble_board': (0, 24, 320, 340),
    'launcher_zone': (0, 400, 320, 480),
}

for name, box in REGIONS.items():
    m_mean, m_dist = region_stats(mini, box)
    r_mean, r_dist = region_stats(ref_play, box)
    out['regions'][name] = {
        'mini_mean_rgb': m_mean, 'mini_distinct_colors': m_dist,
        'ref_mean_rgb': r_mean, 'ref_distinct_colors': r_dist,
        'mean_delta': sum(abs(a-b) for a, b in zip(m_mean, r_mean)),
    }

# Bubble-row census: rows with substantial non-background content inside
# the board region — the structural "rows of bubbles" proxy.
def bubble_rows(im):
    board = im.crop(REGIONS['bubble_board'])
    w, h = board.size
    rows = []
    for y in range(0, h, 4):
        cnt = 0
        for x in range(0, w, 8):
            p = board.getpixel((x, y))
            if sum(p) > 90 and sum(p) < 720:   # not black bg, not white
                cnt += 1
        rows.append(cnt)
    # a bubble row = a band of consecutive sampled rows with >= 8 hits
    bands, in_band = 0, False
    for c in rows:
        if c >= 8 and not in_band:
            bands += 1; in_band = True
        elif c < 8:
            in_band = False
    return bands

out['mini_bubble_row_bands'] = bubble_rows(mini)
out['ref_bubble_row_bands'] = bubble_rows(ref_play)
out['ref_menu_bubble_row_bands'] = bubble_rows(ref_menu)

print(json.dumps(out, indent=1))
