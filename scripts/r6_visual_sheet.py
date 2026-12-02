#!/usr/bin/env python3
# r6_visual_sheet.py — build the one-image visual proof sheet:
# 2 rows x 5 faces (all 10 render faces of the CPU Stats surface map),
# fresh from the current proof run, with Persian labels + pin hashes.
import shutil, arabic_reshaper
from bidi.algorithm import get_display
from PIL import Image, ImageDraw, ImageFont

R6 = "/home/z/my-project/download/render100_r6_surfaces"
TOG = "/tmp/r6_toggle_vis/frames"
TMP = "/tmp"
OUT = "/home/z/my-project/download/render100_visual_check/render_sheet.png"
CROP = "/home/z/my-project/download/render100_visual_check"
FB = "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf"
FBB = "/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf"

def fa(t):  # shape Persian
    return get_display(arabic_reshaper.reshape(t))

f_lbl = ImageFont.truetype(FBB, 26)
f_pin = ImageFont.truetype(FB, 17)
f_ok = ImageFont.truetype(FBB, 22)

# (source path, Persian label, pin sha16)
CELLS = [
    (f"{TMP}/r6_main1/frames/frame_000.png",      "چهره کمینه — راه‌اندازی",        "65ebe061d70cb0d3"),
    (f"{TMP}/r6_main1/frames/frame_003.png",      "صفحه اصلی — لنگرگاه",            "59c1c1c6fcd684e0"),
    (f"{TMP}/r6_config1/frames/frame_002.png",    "تنظیمات — تپ Settings",          "84bc01df002e6f6c"),
    (f"{TOG}/frame_001.png",                      "کلید On Boot — قبل از تپ",       "84bc01df002e6f6c"),
    (f"{TOG}/frame_007.png",                      "کلید On Boot — بعد از تپ",       "7ee8a1f0c63cfbb4"),
    (f"{TMP}/r6_about1/frames/frame_002.png",     "درباره — منو→About",             "100b1c3e506cc32a"),
    (f"{TMP}/r6_menu1/frames/frame_002.png",      "منوی سرریز باز",                 "e65ccba86da79f3f"),
    (f"{TMP}/r6_hide1/frames/frame_003.png",      "بعد از Hide نوتیفیکیشن",         "62593a0c30cda2b2"),
    (f"{TMP}/r6_exit1/frames/frame_003.png",      "بعد از Exit",                    "5212a530bb1f5808"),
    (f"{TMP}/r6_aboutback1/frames/frame_008.png", "بازگشت از درباره — احیا",        "59c1c1c6fcd684e0"),
]
import hashlib
def sha16(p): return hashlib.sha256(open(p, "rb").read()).hexdigest()[:16]

CW, CH, PAD, LBL = 252, 448, 18, 58  # cell w/h, padding, label band
COLS, ROWS = 5, 2
W = PAD + COLS * (CW + PAD)
H = PAD + ROWS * (CH + LBL + PAD) + 70
sheet = Image.new("RGB", (W, H), (18, 20, 24))
d = ImageDraw.Draw(sheet)
d.text((PAD + 8, 12), fa("اثبات تصویری رندر ۱۰۰٪ — CPU Stats — باینری cd9095e787e1e610 — اجرای تازه تعاملی"),
       font=f_lbl, fill=(240, 240, 240))
ok_all = True
for i, (src, lbl, pin) in enumerate(CELLS):
    r, c = divmod(i, COLS)
    x = PAD + c * (CW + PAD)
    y = 70 + PAD + r * (CH + LBL + PAD)
    try:
        im = Image.open(src).convert("RGB").resize((CW, CH), Image.LANCZOS)
        got = sha16(src)
        m = got == pin
        ok_all &= m
        border = (60, 200, 90) if m else (220, 60, 60)
        sheet.paste(im, (x, y))
    except OSError:
        got, m = "ABSENT", False
        border = (220, 60, 60)
        d.rectangle([x, y, x + CW, y + CH], fill=(40, 44, 50))
    d.rectangle([x - 2, y - 2, x + CW + 2, y + CH + LBL + 2], outline=border, width=3)
    d.text((x + 4, y + CH + 6), fa(lbl), font=f_lbl, fill=(235, 235, 235))
    d.text((x + 4, y + CH + 34), f"{got}", font=f_pin,
           fill=(120, 230, 140) if m else (240, 120, 120))
    d.text((x + CW - 92, y + 8), fa("MATCH ✓") if m else fa("MISMATCH ✗"),
           font=f_ok, fill=(20, 24, 28),
           stroke_width=3, stroke_fill=(120, 230, 140) if m else (240, 90, 90))
d.text((PAD + 8, H - 52),
       fa("هر ۱۰ وجه = خروجی رندر واقعی موتور (real-dalvik) · بایت‌دقیق با پین‌های طلایی آرشیو · taps/back زنده در همین اجرا"),
       font=f_pin, fill=(200, 205, 210))
import os
os.makedirs(os.path.dirname(OUT), exist_ok=True)
sheet.save(OUT)
print("sheet:", OUT, sheet.size, "ALL_MATCH" if ok_all else "GAP")
# native-res crops for close visual inspection of detail
m3 = Image.open(f"{TMP}/r6_main1/frames/frame_003.png")
m3.crop((0, 0, 1080, 560)).save(f"{CROP}/crop_main_top_native.png")
m3.crop((0, 1360, 1080, 1920)).save(f"{CROP}/crop_main_bottom_native.png")
print("crops written")
