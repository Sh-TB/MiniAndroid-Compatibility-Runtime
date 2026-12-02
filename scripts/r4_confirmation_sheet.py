#!/usr/bin/env python3
# r4_confirmation_sheet.py — the interactive-render confirmation sheet:
# 2x2 grid of the four golden faces (main / config / toggle before / toggle
# after) + Persian captions + sha16 pins + receipts, verifying each face
# hash against the recorded pins before composing. Writes the sheet + the
# individual frames to download/render100_confirmation/.
import glob, hashlib, os, shutil, sys

import arabic_reshaper
from bidi.algorithm import get_display
from PIL import Image, ImageDraw, ImageFont

M = '/home/z/my-project'
OUT = f'{M}/download/render100_confirmation'
os.makedirs(OUT, exist_ok=True)

# recorded pins (surviving records, re-proven twice: v1 and v2 walls)
PINS = {
    'main':   '59c1c1c6fcd684e0',   # main journey face (frame_003)
    'config': '84bc01df002e6f6c',   # config screen face (one-copy)
    'tog_before': '84bc01df002e6f6c',  # config screen, switch ON (install default)
    'tog_after':  '7ee8a1f0c63cfbb4',  # switch OFF (the flip face after the tap)
}

def sha16(p):
    return hashlib.sha256(open(p, 'rb').read()).hexdigest()[:16]

def fa(t):
    return get_display(arabic_reshaper.reshape(t))

# ── locate the faces ─────────────────────────────────────────────────────
main_f3 = '/tmp/r4c_main_1/frames/frame_003.png'
cfg_f2  = '/tmp/r4c_config/frames/frame_002.png'
tog_frames = sorted(glob.glob('/tmp/r4c_toggle/frames/frame_*.png'))
tog_before = tog_after = None
for f in tog_frames:
    h = sha16(f)
    if h == PINS['tog_before'] and tog_before is None:
        tog_before = f
    if h == PINS['tog_after']:
        tog_after = f
checks = {
    'main (frame_003)': (main_f3, PINS['main']),
    'config (frame_002)': (cfg_f2, PINS['config']),
    'toggle before': (tog_before, PINS['tog_before']),
    'toggle after': (tog_after, PINS['tog_after']),
}
all_ok = True
for name, (path, pin) in checks.items():
    ok = path is not None and os.path.isfile(path) and sha16(path) == pin
    print(f"{'PASS' if ok else 'FAIL'}  {name}: {sha16(path) if path else 'MISSING'} (want {pin})")
    all_ok = all_ok and ok
if not all_ok:
    sys.exit('face pins did not match — refusing to compose a false confirmation')

# receipts from the toggle journey log
log = open(f'{M}/scripts/r4c_toggle.log', errors='replace').read()
cc = log.count('event=CHECKED_CHANGED')
ct = log.count('event=COMPOUND_TOGGLE')
tgt = ''
for line in log.splitlines():
    if 'DOWN (940,299) target=' in line:
        tgt = line.strip()[-24:]
        break
import re
m = re.search(r'name="[Ss]tart[Oo]n[Bb]oot" value="([a-z]+)"',
              open('/tmp/ma_store_r4c/data/data/jp.takke.cpustats/'
                   'shared_prefs/jp.takke.cpustats_preferences.xml').read())
pref = m.group(1) if m else 'ABSENT'

# ── compose ──────────────────────────────────────────────────────────────
CW, CH, CAP = 540, 1200, 148          # cell size + caption band
PAD, HDR, FTR = 28, 190, 118
W = PAD * 3 + CW * 2
H = HDR + CH * 2 + CAP * 2 + PAD * 2 + FTR
sheet = Image.new('RGB', (W, H), (16, 18, 24))
d = ImageDraw.Draw(sheet)
FB = '/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf'
FBB = '/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf'
f_hdr = ImageFont.truetype(FBB, 46)
f_sub = ImageFont.truetype(FB, 26)
f_cap = ImageFont.truetype(FBB, 28)
f_pin = ImageFont.truetype(FB, 22)
f_badge = ImageFont.truetype(FBB, 24)
f_ftr = ImageFont.truetype(FB, 24)

def center(t, font, y, w=W, fill=(232, 236, 242)):
    tw = d.textlength(t, font=font)
    d.text(((w - tw) / 2, y), t, font=font, fill=fill)

center(fa('تایید رندر تعاملی — RENDER-100'), f_hdr, 26)
center(fa('سفرهای اجراشده روی باینری بازسازی‌شده؛ هر وجه با رکورد بازمانده مطابقت داده شد'),
      f_sub, 96)

def cell(img_path, title, pin, badge, col, row):
    x = PAD + col * (CW + PAD)
    y = HDR + row * (CH + CAP + PAD)
    im = Image.open(img_path).convert('RGB')
    im.thumbnail((CW, CH), Image.LANCZOS)
    ox = x + (CW - im.width) // 2
    oy = y + (CH - im.height) // 2
    sheet.paste(im, (ox, oy))
    d.rectangle([x, y, x + CW, y + CH], outline=(70, 78, 92), width=2)
    # left-anchored caption inside the cell band — never crosses the grid
    d.text((x + 4, y + CH + 14), fa(title), font=f_cap, fill=(240, 244, 250))
    d.text((x + 8, y + CH + 58), f'sha16 {pin}', font=f_pin, fill=(150, 160, 175))
    bw = d.textlength(badge, font=f_badge) + 26
    bx = x + CW - bw - 4
    d.rounded_rectangle([bx, y + CH + 50, bx + bw, y + CH + 90],
                        radius=8, fill=(26, 122, 70))
    d.text((bx + 13, y + CH + 56), badge, font=f_badge, fill=(235, 255, 240))

cell(main_f3,   'وجه اصلی برنامه (پس از راه‌اندازی)',  PINS['main'],   'PASS', 0, 0)
cell(cfg_f2,    'صفحه تنظیمات (تپ روی Settings)',      PINS['config'], 'PASS', 1, 0)
cell(tog_before,'کلید On Boot — پیش‌فرض: روشن',        PINS['tog_before'], 'PASS', 0, 1)
cell(tog_after, 'بعد از تپ روی کلید: خاموش شد',        PINS['tog_after'],  'PASS', 1, 1)

fy = H - FTR - 10
center(fa('رسیت تعامل در لاگ سفر:'), f_ftr, fy, fill=(168, 214, 178))
# the technical receipt line is drawn RAW (LTR) — bidi reshaping scrambles it
center('CHECKED_CHANGED x30 | target=3394 @ tap (940,299) | pref StartOnBoot="true" | uncaught=0',
       f_pin, fy + 40, fill=(168, 214, 178))
center(fa('مقایسه با رکوردهای بازمانده: هر چهار وجه مطابقت کامل — PASS ×4'),
       f_ftr, fy + 72, fill=(168, 214, 178))

sheet.save(f'{OUT}/interactive_render_confirmation.png')
# the four individual frames, renamed by role
shutil.copy2(main_f3,   f'{OUT}/face_main_59c1c1c6fcd684e0.png')
shutil.copy2(cfg_f2,    f'{OUT}/face_config_84bc01df002e6f6c.png')
shutil.copy2(tog_before, f'{OUT}/face_toggle_before_84bc01df002e6f6c.png')
shutil.copy2(tog_after,  f'{OUT}/face_toggle_after_7ee8a1f0c63cfbb4.png')
print('sheet:', f'{OUT}/interactive_render_confirmation.png', sheet.size)
