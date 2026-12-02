#!/usr/bin/env python3
# tw_sheet.py — two-app Phase-1 evidence sheet: verified faces + receipts.
import hashlib, json, os
import arabic_reshaper
from bidi.algorithm import get_display
from PIL import Image, ImageDraw, ImageFont

OUT = "/home/z/my-project/download/render100_delivery/twoapp_phase1_sheet.png"
FB = "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf"
FBB = "/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf"

def fa(t):
    return get_display(arabic_reshaper.reshape(t))

f_t = ImageFont.truetype(FBB, 22)
f_l = ImageFont.truetype(FBB, 16)
f_p = ImageFont.truetype(FB, 13)

PANELS = [
    ("/tmp/tw_droidtop/frames/frame_003.png",
     "DroidTop v1.12.1 — تولبار واقعی رندر شد", "f6464a6e0323bbe3",
     "div: appcompat menu items without listeners; body not painted yet"),
    ("/tmp/tw_processlens/frames/frame_003.png",
     "ProcessLens v1.2 — پس‌زمینه‌ی Compose", "5e7a323f5b178fbb",
     "div: compose machinery runs (1972 receipts), canvas body absent"),
]
CW, CH, PAD, LBL = 480, 853, 16, 52
W_ = PAD + 2 * (CW + PAD)
H_ = 88 + CH + LBL + 64 + PAD
sheet = Image.new("RGB", (W_, H_), (15, 17, 21))
d = ImageDraw.Draw(sheet)
d.text((PAD + 6, 12), fa("فاز ۱ — دو بیلاین مستقل DroidTop + ProcessLens (APK رسمی، SHA بایت‌دقیق)"),
       font=f_t, fill=(238, 238, 238))
d.text((PAD + 6, 44), fa("هر دو deterministic ×۳ اجرا؛ واگرایی اول مستند شد"), font=f_l,
       fill=(185, 190, 196))
y = 88
ok_all = True
for i, (src, lbl, expect, div) in enumerate(PANELS):
    x = PAD + i * (CW + PAD)
    m, got = False, "ABSENT"
    try:
        im = Image.open(src).convert("RGB")
        got = hashlib.sha256(open(src, "rb").read()).hexdigest()[:16]
        m = got.startswith(expect[:16])
        im = im.resize((CW, CH), Image.LANCZOS)
        sheet.paste(im, (x, y))
    except (OSError, TypeError):
        d.rectangle([x, y, x + CW, y + CH], fill=(36, 40, 46))
    ok_all &= m
    d.rectangle([x - 2, y - 2, x + CW + 2, y + CH + LBL + 2],
                outline=(60, 200, 90) if m else (220, 60, 60), width=3)
    d.text((x + 6, y + CH + 4), fa(lbl), font=f_l, fill=(233, 233, 233))
    d.text((x + 6, y + CH + 26), f"{got[:16]} {'MATCH' if m else 'GAP'}  |  {div}",
           font=f_p, fill=(120, 230, 140) if m else (240, 110, 110))
recs = [
    "droidtop: io.github.xtratter.droidtop v1.12.1 vc20  SHA 40aa5d1e...  F117 DOWN(1005,84) hit node229 -> 'no OnClickListener' (appcompat menu law absent on W23-D ancestor)",
    "processlens: com.processlens v1.2 vc2  SHA 7565bacf...  F117 DOWN(540,960) hit node900; 1972 compose receipts; repro faces identical across 3 runs each",
]
ry = y + CH + LBL + 8
for i, line in enumerate(recs):
    d.text((PAD + 6, ry + i * 18), line, font=f_p, fill=(150, 210, 160))
os.makedirs(os.path.dirname(OUT), exist_ok=True)
sheet.save(OUT)
print("sheet:", sheet.size, "ALL_MATCH" if ok_all else "GAP")
