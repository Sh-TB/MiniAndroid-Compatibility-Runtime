#!/usr/bin/env python3
# r8_spy_sheet.py — CPU Spy visual proof sheet: the fresh faces from the spy
# wall runs, Persian labels, pin hashes, MATCH badges.
import hashlib, os, arabic_reshaper
from bidi.algorithm import get_display
from PIL import Image, ImageDraw, ImageFont

FACES = Path = "/home/z/my-project/download/render100_spy_faces"
OUT = "/home/z/my-project/download/render100_visual_check/spy_render_sheet.png"
FB = "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf"
FBB = "/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf"

def fa(t):
    return get_display(arabic_reshaper.reshape(t))

f_lbl = ImageFont.truetype(FBB, 26)
f_pin = ImageFont.truetype(FB, 17)
f_ok = ImageFont.truetype(FBB, 22)

def sha16(p):
    return hashlib.sha256(open(p, "rb").read()).hexdigest()[:16]

CELLS = [
    (f"{FACES}/baseline1_frame_004.png", "چهره داده — تایم-این-استیت", "72863372b24495f6"),
    (f"{FACES}/menu1_frame_004.png", "منوی گزینه‌ها — آیتم‌ها", "690791ad620a3b15"),
    (f"{FACES}/reset1_frame_005.png", "بعد از Reset Timers", "151e598d51463e48"),
    (f"{FACES}/rotate1_frame_004.png", "چهره لنداسکیپ — چرخش", "51a52480bd5bce16"),
    (f"{FACES}/cs_cs_main1_frame_003.png", "لنگر cpustats روی همین باینری", "59c1c1c6fcd684e0"),
]
ok_all = True
CW, CH, PAD, LBL = 252, 448, 18, 58
COLS = 5
W = PAD + COLS * (CW + PAD)
H = PAD + CH + LBL + PAD + 70
sheet = Image.new("RGB", (W, H), (18, 20, 24))
d = ImageDraw.Draw(sheet)
d.text((PAD + 8, 12), fa("اثبات تصویری رندر CPU Spy — بازسازی از ایشو #720 — اجرای تازه"),
       font=f_lbl, fill=(240, 240, 240))
y = 70 + PAD
for i, (src, lbl, pin) in enumerate(CELLS):
    x = PAD + i * (CW + PAD)
    try:
        im = Image.open(src).convert("RGB")
        got = sha16(src)
        m = got.startswith(pin)
        ok_all &= m
        im = im.resize((CW, CH), Image.LANCZOS)
        sheet.paste(im, (x, y))
    except OSError:
        got, m = "ABSENT", False
        d.rectangle([x, y, x + CW, y + CH], fill=(40, 44, 50))
    border = (60, 200, 90) if m else (220, 60, 60)
    d.rectangle([x - 2, y - 2, x + CW + 2, y + CH + LBL + 2], outline=border, width=3)
    d.text((x + 4, y + CH + 6), fa(lbl), font=f_lbl, fill=(235, 235, 235))
    d.text((x + 4, y + CH + 34), got, font=f_pin,
           fill=(120, 230, 140) if m else (240, 120, 120))
    d.text((x + CW - 92, y + 8), fa("MATCH ✓") if m else fa("MISMATCH ✗"),
           font=f_ok, fill=(20, 24, 28), stroke_width=3,
           stroke_fill=(120, 230, 140) if m else (240, 90, 90))
d.text((PAD + 8, H - 52),
       fa("هر وجه = خروجی رندر واقعی موتور بازساخته‌شده از ایشو #720 · پین‌ها از RECOVERY-17"),
       font=f_pin, fill=(200, 205, 210))
os.makedirs(os.path.dirname(OUT), exist_ok=True)
sheet.save(OUT)
print("sheet:", OUT, sheet.size, "ALL_MATCH" if ok_all else "GAP")
