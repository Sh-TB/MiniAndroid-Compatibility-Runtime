#!/usr/bin/env python3
"""S37 visual evidence: the before/after composite — LEFT the static-model
final frame (run F: the numbers frozen at one sample), RIGHT the dynamic-
model final frame (run G: the last of TEN changing samples) — plus the
per-tick value table proving the numbers MOVE every 5 s tick.
"""
from PIL import Image, ImageDraw, ImageFont

EV = '/home/z/my-project/lane_int/miniandroid/evidence/coder06/v071_s37'
W = 1180

def load(p):
    return Image.open(p).convert('RGB')

f = load(f'{EV}/run_f_static/screenshot.png').resize((540, 960), Image.LANCZOS)
g = load(f'{EV}/run_g_dynamic/screenshot.png').resize((540, 960), Image.LANCZOS)

header_h = 92
table_rows = [
    ('tick', 'header (max-core)', 'C1', 'C2', 'C3', 'C4', 'C5', 'C6', 'C7', 'C8'),
    ('0', '0 MHz  [Core 1: 0%]', '0', '0', '0', '0', '0', '0', '0', '0'),
    ('1', '2.0 GHz  [Core 8: 100%]', '64', '52', '35', '64', '17', '88', '0', '100'),
    ('2', '2.0 GHz  [Core 4: 100%]', '35', '17', '0', '100', '52', '64', '76', '88'),
    ('3', '2.0 GHz  [Core 1: 100%]', '100', '52', '35', '0', '52', '52', '35', '35'),
    ('4', '2.0 GHz  [Core 8: 100%]', '52', '64', '0', '52', '0', '17', '64', '100'),
    ('5', '1.6 GHz  [Core 4: 76%]', '64', '35', '0', '76', '17', '76', '17', '0'),
    ('6', '2.0 GHz  [Core 2: 100%]', '17', '100', '17', '100', '100', '76', '17', '17'),
    ('7', '2.0 GHz  [Core 2: 100%]', '88', '100', '100', '64', '52', '0', '52', '76'),
    ('8', '1.8 GHz  [Core 2: 88%]', '17', '88', '52', '0', '0', '17', '88', '88'),
    ('9', '2.0 GHz  [Core 3: 100%]', '88', '52', '100', '0', '76', '0', '88', '88'),
]
table_h = 34 + 30 * len(table_rows)
img = Image.new('RGB', (W, header_h + 960 + table_h + 30), (16, 16, 20))
d = ImageDraw.Draw(img)

def font(sz, bold=False):
    p = (f'/usr/share/fonts/truetype/chinese/NotoSansSC-Regular.ttf')
    try:
        return ImageFont.truetype(p, sz)
    except Exception:
        return ImageFont.load_default()

fh = font(26)
ft = font(19)
fm = font(21, True)

d.text((18, 16), 'RUN F - static model (S36 behavior): ONE live sample, then 9 silent gathers',
       fill=(240, 200, 120), font=fh)
d.text((18, 40), 'RUN G - F-NEW-871 dynamic model: the numbers CHANGE every 5 s tick',
       fill=(140, 240, 160), font=fh)
img.paste(f, (18, header_h))
img.paste(g, (W - 558, header_h))
d.rectangle((18, header_h, 558, header_h + 960), outline=(90, 90, 100), width=2)
d.rectangle((W - 558, header_h, W - 18, header_h + 960), outline=(90, 90, 100), width=2)

y = header_h + 960 + 18
d.text((18, y), 'Run G per-tick UI values (10 update rounds x 9 rows = 90 setText receipts):',
       fill=(230, 230, 235), font=fm)
y += 34
xcols = [30, 110, 400, 500, 570, 640, 710, 780, 850, 920]
for i, row in enumerate(table_rows):
    fill = (200, 210, 230) if i else (250, 220, 120)
    for x, cell in zip(xcols, row):
        d.text((x, y), str(cell), fill=fill, font=ft)
    y += 30
y += 6
d.text((30, y), 'Governor steps (kHz): 300000 600000 900000 1200000 1400000 1600000 1800000 2000000',
       fill=(160, 170, 185), font=ft)

out = '/home/z/my-project/download/cpustats_static_vs_dynamic_s37.png'
img.save(out)
print('saved', out, img.size)
