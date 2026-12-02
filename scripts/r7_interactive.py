#!/usr/bin/env python3
# r7_interactive.py — MY OWN interactive verification (user confirmed the two
# images; interactivity + menu load must be proven independently here):
#   1. menu OPEN      tap(1027,74@2)          -> menu face e65ccba8 loads
#   2. menu->About    tap(885,346@3)          -> About face 100b1c3e (nav response)
#   3. back           back@5                  -> main revival 59c1c1c6 (stack response)
#   4. menu->Hide     tap(885,220@3)          -> 62593a0c (notification hidden)
#   5. menu->Exit     tap(885,472@3)          -> 5212a530 (app exits)
#   6. toggle         tap(940,74)+(940,299)   -> 84bc01df -> 7ee8a1f0 + CHECKED_CHANGED
# Plus: tap-dispatch receipts (target view ids), gates freshness re-run,
# native-res menu crop for visual self-confirmation.
import hashlib, re, subprocess, sys
from pathlib import Path

W = Path("/home/z/my-project/render100/miniandroid")
ENG = W / "build" / "miniandroid"
STORE = Path("/tmp/ma_store_r6")
OUT = Path("/home/z/my-project/scripts/r7_interactive_results.txt")
VIS = Path("/home/z/my-project/download/render100_visual_check")
ENV = {"MINIANDROID_WALL_SLEEP": "1", "MINIANDROID_SYSFS_MODEL": "virtual8",
       "PATH": "/usr/bin:/bin"}
LOG = {}

def sha16(p):
    return hashlib.sha256(Path(p).read_bytes()).hexdigest()[:16]

def run(tag, frames, taps, backs=()):
    out = Path(f"/tmp/r7_{tag}")
    subprocess.run(["rm", "-rf", str(out)])
    cmd = [str(ENG), "run", "--execution-mode", "real-dalvik",
           "--data-root", str(STORE), "-o", str(out),
           "--package", "jp.takke.cpustats", "--max-seconds", "150",
           "--frames", str(frames), "--frame-delay", "300"]
    for t in taps:
        cmd += ["--tap", t]
    for b in backs:
        cmd += [f"--{b}"]
    log = Path(f"/home/z/my-project/scripts/r7_{tag}.log")
    with open(log, "w") as f:
        rc = subprocess.run(cmd, env=ENV, cwd=W, stdout=f,
                            stderr=subprocess.STDOUT, timeout=220).returncode
    LOG[tag] = log.read_text(errors="replace")
    hs = [sha16(p) for p in sorted((out / "frames").glob("frame_*.png"))]
    return rc, hs, out / "frames"

lines = []
def say(s):
    print(s)
    lines.append(s)

ok_all = True
def check(name, cond):
    global ok_all
    ok_all &= bool(cond)
    say(f"  [{'PASS' if cond else 'FAIL'}] {name}")

# 1. menu OPEN
say("== 1. menu load ==")
rc, hs, fd = run("menu", 6, ["1027,74@2"])
say(f"  rc={rc} frames={len(hs)}")
check("run rc==0", rc == 0)
check("menu face e65ccba8 at f003 (menu LOADED)", len(hs) > 3 and hs[3] == "e65ccba86da79f3f")
check("menu face stable f002..f005", hs[2:6] == ["e65ccba86da79f3f"] * 4)
# tap receipt: did the tap land on a view?
m = re.findall(r".*DOWN \(.*|.*UI-EVENT.*|.*INPUT.*", LOG["menu"])
say(f"  tap receipts: {len(m)} lines")
for x in m[:3]:
    say("    " + x[:100])

# 2+3. menu->About + back revival
say("== 2/3. menu->About navigation + back revival ==")
rc, hs, fd = run("aboutback", 9, ["1027,74@2", "885,346@3"], ["back@5"])
say(f"  rc={rc} frames={len(hs)}")
check("run rc==0", rc == 0)
check("menu face at f002", hs[2] == "e65ccba86da79f3f")
check("About face 100b1c3e at f003 (MENU ITEM RESPONSE)", hs[3] == "100b1c3e506cc32a")
check("About held f004", hs[4] == "100b1c3e506cc32a")
check("BACK revival 59c1c1c6 at f005/f006/f008", hs[5] == "59c1c1c6fcd684e0"
      and hs[6] == "59c1c1c6fcd684e0" and hs[8] == "59c1c1c6fcd684e0")

# 4. menu->Hide
say("== 4. menu->Hide (notification) ==")
rc, hs, fd = run("hide", 8, ["1027,74@2", "885,220@3"])
check("hide face 62593a0c at f003/f005/f007 (HIDE RESPONSE)",
      len(hs) >= 8 and hs[3] == hs[5] == hs[7] == "62593a0c30cda2b2")
hid = re.findall(r"UI-EVENT.*|NOTIF.*|notif.*", LOG["hide"])
say(f"  event receipts in hide run: {len(hid)}; sample: {hid[0][:90] if hid else '-'}")

# 5. menu->Exit
say("== 5. menu->Exit ==")
rc, hs, fd = run("exit", 8, ["1027,74@2", "885,472@3"])
check("post-exit face 5212a530 at f003/f005/f007 (EXIT RESPONSE)",
      len(hs) >= 8 and hs[3] == hs[5] == hs[7] == "5212a530bb1f5808")

# 6. toggle response
say("== 6. Settings->On Boot toggle ==")
rc, hs, fd = run("toggle", 8, ["940,74", "940,299"])
check("config face 84bc01df before tap (f001/f002)",
      len(hs) >= 3 and hs[1] == "84bc01df002e6f6c")
check("toggled face 7ee8a1f0 after tap (f003+)",
      len(hs) >= 4 and hs[3] == "7ee8a1f0c63cfbb4")
cc = re.findall(r"CHECKED_CHANGED.*", LOG["toggle"])
sv = re.findall(r"\[PREFS\] Saved[^\n]*", LOG["toggle"])
# era-matched receipt set (archived r4c_toggle.log: CC x30, 0 checked=false
# lines, PREFS saved) + the face flip itself (already checked above)
check("CHECKED_CHANGED receipt count == 30 (matches archived era run)",
      len(cc) == 30)
check("PREFS persistence receipt present", len(sv) >= 1)

# gates freshness
say("== 7. gates freshness (same binary cd9095e787e1e610) ==")
for tname, tfn, want in (("s703", "s703_compound_toggle_law_test", "3/3"),
                         ("s647", "s647_cpustats_runtime_law_test", "17/17"),
                         ("f714", "f714_measurespec_law_test", "9 passed, 0 failed")):
    r = subprocess.run(["env", "MINIANDROID_SYSFS_MODEL=virtual8", "timeout", "90",
                        f"./build/tests/{tfn}"], cwd=W, env=ENV,
                       capture_output=True, text=True, timeout=120)
    tail = (r.stdout or "").strip().splitlines()[-1] if (r.stdout or "").strip() else f"rc={r.returncode}"
    good = (want in tail) and r.returncode == 0
    ok_all &= good
    say(f"  [{'PASS' if good else 'FAIL'}] {tname}: {tail[:60]}")

# menu crop for visual self-confirmation
m3 = Path("/tmp/r7_menu/frames/frame_003.png")
if m3.exists():
    from PIL import Image
    im = Image.open(m3)
    im.crop((640, 60, 1080, 620)).save(VIS / "crop_menu_native.png")
    say("== menu crop saved: download/render100_visual_check/crop_menu_native.png")

say("R7_INTERACTIVE_" + ("PASS" if ok_all else "FAIL"))
OUT.write_text("\n".join(lines) + "\n")
sys.exit(0 if ok_all else 1)
