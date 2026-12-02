#!/usr/bin/env python3
# r6_refresh_faces.py — BUGFIX: the saved r6 faces in download/ were written on
# FIRST occurrence (previous turn). For aboutback they are the BUG-ERA faces
# (--back mis-parse, About stuck). Refresh EVERY saved face from the CURRENT
# fresh run dirs, verify against pins, and identify the unknown toggle-run
# frame_000 face (5c96464d) by pixel diff.
import hashlib, shutil
from pathlib import Path
from PIL import Image, ImageChops

R6 = Path("/home/z/my-project/download/render100_r6_surfaces")
TMP = Path("/tmp")
PINS = {  # surface -> {frame_idx: pin}
    "main":      {0: "65ebe061d70cb0d3", 1: "65ebe061d70cb0d3", 2: "65ebe061d70cb0d3",
                  3: "59c1c1c6fcd684e0"},
    "config":    {0: "65ebe061d70cb0d3", 1: "84bc01df002e6f6c", 2: "84bc01df002e6f6c",
                  3: "84bc01df002e6f6c", 4: "84bc01df002e6f6c"},
    "about":     {0: "65ebe061d70cb0d3", 1: "65ebe061d70cb0d3", 2: "100b1c3e506cc32a",
                  3: "100b1c3e506cc32a", 4: "100b1c3e506cc32a"},
    "menu":      {0: "65ebe061d70cb0d3", 1: "65ebe061d70cb0d3", 2: "e65ccba86da79f3f",
                  3: "e65ccba86da79f3f", 4: "e65ccba86da79f3f", 5: "e65ccba86da79f3f"},
    "hide":      {0: "65ebe061d70cb0d3", 1: "65ebe061d70cb0d3", 2: "e65ccba86da79f3f",
                  3: "62593a0c30cda2b2", 4: "62593a0c30cda2b2", 5: "62593a0c30cda2b2",
                  6: "62593a0c30cda2b2", 7: "62593a0c30cda2b2"},
    "exit":      {0: "65ebe061d70cb0d3", 1: "65ebe061d70cb0d3", 2: "e65ccba86da79f3f",
                  3: "5212a530bb1f5808", 4: "5212a530bb1f5808", 5: "5212a530bb1f5808",
                  6: "5212a530bb1f5808", 7: "5212a530bb1f5808"},
    "aboutback": {0: "65ebe061d70cb0d3", 1: "65ebe061d70cb0d3", 2: "e65ccba86da79f3f",
                  3: "100b1c3e506cc32a", 4: "100b1c3e506cc32a", 5: "59c1c1c6fcd684e0",
                  6: "59c1c1c6fcd684e0", 7: "59c1c1c6fcd684e0", 8: "59c1c1c6fcd684e0"},
}

def sha16(p): return hashlib.sha256(Path(p).read_bytes()).hexdigest()[:16]

print("== refresh saved faces from fresh runs ==")
refreshed, stale = 0, []
for surf, pins in PINS.items():
    fdir = TMP / f"r6_{surf}1" / "frames"
    for idx, pin in sorted(pins.items()):
        src = fdir / f"frame_{idx:03d}.png"
        dst = R6 / f"{surf}_frame_{idx:03d}.png"
        if not src.exists():
            print(f"  {dst.name}: SOURCE MISSING"); continue
        g = sha16(src)
        ok = g == pin
        if not ok:
            stale.append(f"  FRESH-RUN MISMATCH {surf} f{idx:03d}: {g} vs {pin}")
        old = sha16(dst) if dst.exists() else "ABSENT"
        if old != g:
            shutil.copy(src, dst); refreshed += 1
            if old != "ABSENT" and old != pin:
                print(f"  {dst.name}: STALE {old} -> refreshed {g} [{'MATCH' if ok else 'MISMATCH'}]")
print(f"refreshed: {refreshed} files; fresh-run mismatches: {len(stale)}")
for s in stale: print(s)

print("== identify unknown toggle-run frame_000 (5c96464d) ==")
u = TMP / "r6_toggle_vis/frames/frame_000.png"
main_f003 = TMP / "r6_main1/frames/frame_003.png"   # 59c1c1c6
config_f002 = TMP / "r6_config1/frames/frame_002.png"  # 84bc01df
ui = Image.open(u).convert("RGB")
for name, ref in (("main 59c1c1c6", main_f003), ("config 84bc01df", config_f002)):
    ri = Image.open(ref).convert("RGB")
    diff = ImageChops.difference(ui, ri)
    bbox = diff.getbbox()
    changed = sum(1 for px in diff.getdata() if px != (0, 0, 0))
    print(f"  vs {name}: diff bbox={bbox} changed_px={changed}/{ui.size[0]*ui.size[1]}")
