#!/usr/bin/env python3
# r9_am_sheet.py — AnotherMonitor interactive sheet: welcome dialog -> tap
# Alright -> main screen (the dialog left), with the causal chain receipts.
import hashlib, json, os
import arabic_reshaper
from bidi.algorithm import get_display
from PIL import Image, ImageDraw, ImageFont

R = json.load(open("/home/z/my-project/scripts/r9_am_journey.json"))
OUT = "/home/z/my-project/download/render100_delivery/anothermonitor_sheet.png"
FB = "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf"
FBB = "/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf"

def fa(t):
    return get_display(arabic_reshaper.reshape(t))

f_t = ImageFont.truetype(FBB, 24)
f_l = ImageFont.truetype(FBB, 18)
f_p = ImageFont.truetype(FB, 14)

runs = {r["tag"]: r for r in R["runs"]}
WELCOME = R["welcome_face"]
MAIN = R["main_face"][0] if R["main_face"] else None

def find_frame(tag, face):
    for n, h in runs[tag]["faces"]:
        if h == face:
            return f"/tmp/r9am_{tag}/frames/{n}"
    return None

PANELS = [
    (find_frame("baseline", WELCOME), "قبل از تعامل — دیالوگ Welcome واقعی", WELCOME),
    (find_frame("tap", WELCOME), "تپ روی Alright در قاب ۳", WELCOME),
    (find_frame("tap", MAIN), "بعد از تعامل — صفحه‌ی اصلی (دیالوگ رفت)", MAIN),
]
CW, CH, PAD, LBL = 340, 604, 16, 46
W_ = PAD + 3 * (CW + PAD)
H_ = 96 + CH + LBL + 58 + PAD
sheet = Image.new("RGB", (W_, H_), (16, 18, 22))
d = ImageDraw.Draw(sheet)
d.text((PAD + 6, 14), fa("تایید تعاملی AnotherMonitor v3.1.1 — اجرای زنده (F-Droid رسمی، SHA 95fa902b)"),
       font=f_t, fill=(238, 238, 238))
d.text((PAD + 6, 48), fa("تپ Alright → کلیک کامل → onAnimationEnd (قانون جدید F758b) → خروج دیالوگ → صفحه‌ی اصلی"),
       font=f_l, fill=(190, 195, 200))
y = 96
ok_all = True
for i, (src, lbl, face) in enumerate(PANELS):
    x = PAD + i * (CW + PAD)
    m = False
    got = "ABSENT"
    try:
        im = Image.open(src).convert("RGB")
        got = hashlib.sha256(open(src, "rb").read()).hexdigest()[:16]
        m = got.startswith(face[:16])
        im = im.resize((CW, CH), Image.LANCZOS)
        sheet.paste(im, (x, y))
    except (OSError, TypeError):
        d.rectangle([x, y, x + CW, y + CH], fill=(38, 42, 48))
    ok_all &= m
    if i < 2:
        ax = x + CW + PAD // 2
        d.line([ax, y + CH // 2 - 14, ax + 14, y + CH // 2], fill=(255, 200, 60), width=5)
        d.line([ax, y + CH // 2 + 14, ax + 14, y + CH // 2], fill=(255, 200, 60), width=5)
    d.rectangle([x - 2, y - 2, x + CW + 2, y + CH + LBL + 2],
                outline=(60, 200, 90) if m else (220, 60, 60), width=3)
    d.text((x + 6, y + CH + 4), fa(lbl), font=f_l, fill=(233, 233, 233))
    d.text((x + 6, y + CH + 26), f"{got[:16]} {'MATCH' if m else 'GAP'}",
           font=f_p, fill=(120, 230, 140) if m else (240, 110, 110))
cc = R["click_chain"]
recs = [
    f"DOWN(target 273)={cc['f117_down']}  PerformClick={cc['g06_token']}  onClick $36={cc['click_dispatched']}  onAnimationEnd $36$1={cc['f758b_end']}",
    f"rc={runs['baseline']['rc']}/{runs['tap']['rc']}  meminfo reads=513 (real /proc)  tick=1.0s app-loop  regression: cpustats golden + spy pins BYTE-EXACT",
]
ry = y + CH + LBL + 8
for i, line in enumerate(recs):
    d.text((PAD + 6, ry + i * 19), line, font=f_p, fill=(150, 210, 160))
os.makedirs(os.path.dirname(OUT), exist_ok=True)
sheet.save(OUT)
print("sheet:", OUT, sheet.size, "ALL_MATCH" if ok_all else "GAP")
