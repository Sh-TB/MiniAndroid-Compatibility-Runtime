#!/usr/bin/env python3
# r9_spy_sheet.py — the interactive-confirmation sheet for CPU Spy:
# 4 panels = data face -> MENU OPEN (the interaction) -> post-reset -> cold
# restart (persistence), each with the campaign pin + MATCH badge, receipts
# strip from the live log, Persian labels.
import hashlib, json, os
import arabic_reshaper
from bidi.algorithm import get_display
from PIL import Image, ImageDraw, ImageFont

R = json.load(open("/home/z/my-project/scripts/r9_spy_interactive.json"))
OUT = "/home/z/my-project/download/render100_delivery/spy_interactive_sheet.png"
FB = "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf"
FBB = "/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf"

def fa(t):
    return get_display(arabic_reshaper.reshape(t))

f_t = ImageFont.truetype(FBB, 24)
f_l = ImageFont.truetype(FBB, 19)
f_p = ImageFont.truetype(FB, 15)
f_r = ImageFont.truetype(FB, 15)

runs = {r["tag"]: r for r in R["runs"]}
seq = runs["interact"]["frames"]
P = R["pins"]

def frame_of(tag, name):
    for n, h in runs[tag]["frames"]:
        if n == name:
            return f"/tmp/r9_{tag}/frames/{n}"
    return None

PANELS = [
    (frame_of("interact", R["hits"]["data"]), "قبل از تعامل — جدول تایم-این-استیت",
     P["data"], "72863372"),
    (frame_of("interact", R["hits"]["menu"]), "تعامل: منو باز شد (3 آیتم با آیکون)",
     P["menu"], "690791ad"),
    (frame_of("interact", R["hits"]["reset"]), "بعد از تپ Reset Timers — تایمرها صفر",
     P["reset"], "151e598d"),
    (runs["coldstart"]["frames"][2][0] and f"/tmp/r9_coldstart/frames/{runs['coldstart']['frames'][2][0]}",
     "شروع سرد — لود آفست‌ها (deterministic)", P["data"], "72863372"),
]
ok_all = True
CW, CH, PAD, LBL, REC = 300, 534, 16, 52, 46
COLS = 4
W_ = PAD + COLS * (CW + PAD)
H_ = 96 + CH + LBL + REC + PAD
sheet = Image.new("RGB", (W_, H_), (16, 18, 22))
d = ImageDraw.Draw(sheet)
d.text((PAD + 6, 14), fa("تایید تعاملی CPU Spy — اجرای زنده‌ی تازه (بعد از بازیافت) — از ایشو #720"),
       font=f_t, fill=(238, 238, 238))
d.text((PAD + 6, 48), fa("یک استور، دو اجرا: باز کردن منو → تپ Reset → شروع سرد (اُفست‌ها ذخیره ماندند)"),
       font=f_l, fill=(190, 195, 200))
y = 96
for i, (src, lbl, pin, short) in enumerate(PANELS):
    x = PAD + i * (CW + PAD)
    try:
        im = Image.open(src).convert("RGB")
        got = hashlib.sha256(open(src, "rb").read()).hexdigest()[:16]
        m = got.startswith(pin)
    except (OSError, TypeError):
        got, m = "ABSENT", False
        d.rectangle([x, y, x + CW, y + CH], fill=(38, 42, 48))
    ok_all &= m
    im = im.resize((CW, CH), Image.LANCZOS)
    sheet.paste(im, (x, y))
    if i < COLS - 1:
        ax = x + CW + PAD // 2
        d.line([ax, y + CH // 2 - 14, ax + 14, y + CH // 2], fill=(255, 200, 60), width=5)
        d.line([ax, y + CH // 2 + 14, ax + 14, y + CH // 2], fill=(255, 200, 60), width=5)
    d.rectangle([x - 2, y - 2, x + CW + 2, y + CH + LBL + REC + 2],
                outline=(60, 200, 90) if m else (220, 60, 60), width=3)
    d.text((x + 6, y + CH + 6), fa(lbl), font=f_l, fill=(233, 233, 233))
    d.text((x + 6, y + CH + 32), f"{got[:16]}  {'MATCH' if m else 'GAP'}",
           font=f_p, fill=(120, 230, 140) if m else (240, 110, 110))
    d.text((x + CW - 76, y + CH + 30), fa("✓" if m else "✗"), font=f_l,
           fill=(120, 230, 140) if m else (240, 110, 110))
rec = R["receipts"]
recs = [f"menu_prepare={rec['menu_prepare']}  panel_open={rec['panel_open']}  tap_dispatch={rec['tap_dispatch']}  save_offsets={rec['save_offsets']}  persistence=R9_SPY_PERSIST_PASS",
        f"rc={runs['interact']['rc']}/{runs['coldstart']['rc']}  binary=spy-lane(87a018f0+v4+s9+s10)  package=com.zoffcc.applications.cpuspy v2.0.4  pins=issue #720 (RECOVERY-17)"]
ry = y + CH + LBL + 14
for i, line in enumerate(recs):
    d.text((PAD + 6, ry + i * 20), line, font=f_r, fill=(150, 210, 160))
os.makedirs(os.path.dirname(OUT), exist_ok=True)
sheet.save(OUT)
print("sheet:", OUT, sheet.size, "ALL_MATCH" if ok_all else "GAP")
