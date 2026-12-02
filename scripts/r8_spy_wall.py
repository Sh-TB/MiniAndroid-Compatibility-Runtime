#!/usr/bin/env python3
# r8_spy_wall.py — CPU Spy 100% completion verification on the REBUILT spy lane
# (worktree 87a018f0 + v4 + CS-SPY-9 + CS-SPY-10, the issue-#720 recovery chain).
# Faces = the determinism proof (RECOVERY-17: binary hash may differ, faces must
# not). Journeys per the KT-001 app_wall_results.md recipes. 2 passes.
import hashlib, subprocess, sys
from pathlib import Path

W = Path("/tmp/wt_spy/miniandroid")
ENG = W / "build" / "miniandroid"
APK = Path("/tmp/spy_recovery/cpuspy_20004.apk")
STORE = Path("/tmp/ma_store_spy")
ENV = {"MINIANDROID_WALL_SLEEP": "1", "MINIANDROID_SYSFS_MODEL": "virtual8",
       "PATH": "/usr/bin:/bin"}
OUT = Path("/home/z/my-project/scripts/r8_spy_results.txt")
FACES = Path("/home/z/my-project/download/render100_spy_faces")
FACES.mkdir(parents=True, exist_ok=True)

DATA = "72863372b24495f6"   # baseline / refresh / restore-return face
MENU = "690791ad620a3b15"   # menu face (with icons, F-NEW-749)
RESET = "151e598d51463e48"  # reset face
ROT = "51a52480bd5bce16"    # F-NEW-750 landscape face

J = {  # name: (frames, taps, menu, rotate, expect list [(min_frame, pin, label)])
    "baseline": (5, [], None, None, [(3, DATA, "data face")]),
    "menu":     (6, [], 3, None, [(4, MENU, "menu face w/ icons")]),
    "refresh":  (6, ["790,220@4"], 2, None,
                 [(3, MENU, "menu open"), (5, DATA, "data face stable (Refresh)")]),
    "reset":    (6, ["790,346@4"], 2, None, [(5, RESET, "reset face")]),
    "restore":  (6, ["790,472@4"], 2, None, [(5, DATA, "restore returns to data face")]),
    "rotate":   (5, [], None, 2, [(3, ROT, "landscape face")]),
}

def sha16(p):
    return hashlib.sha256(Path(p).read_bytes()).hexdigest()[:16]

def run(tag, frames, taps=(), menu=None, rotate=None, package="com.zoffcc.applications.cpuspy"):
    out = Path(f"/tmp/r8_{tag}")
    subprocess.run(["rm", "-rf", str(out)])
    cmd = [str(ENG), "run", "--execution-mode", "real-dalvik",
           "--data-root", str(STORE), "-o", str(out),
           "--package", package, "--max-seconds", "150",
           "--frames", str(frames), "--frame-delay", "300"]
    if menu is not None:
        cmd += [f"--menu@{menu}"]
    if rotate is not None:
        cmd += [f"--rotate@{rotate}"]
    for t in taps:
        cmd += ["--tap", t]
    log = Path(f"/home/z/my-project/scripts/r8_{tag}.log")
    with open(log, "w") as f:
        rc = subprocess.run(cmd, env=ENV, cwd=W, stdout=f,
                            stderr=subprocess.STDOUT, timeout=240).returncode
    frames_dir = out / "frames"
    hs = [(p.name, sha16(p)) for p in sorted(frames_dir.glob("frame_*.png"))]
    for name, h in hs:
        dst = FACES / f"{tag}_{name}"
        if not dst.exists():
            import shutil
            shutil.copy(frames_dir / name, dst)
    return rc, hs, log.read_text(errors="replace")

lines = []
def say(s):
    print(s)
    lines.append(s)

def install():
    subprocess.run(["rm", "-rf", str(STORE)])
    subprocess.run([str(ENG), "install", "--data-root", str(STORE), str(APK)],
                   env=ENV, cwd=W, capture_output=True, timeout=120)

def main() -> int:
    ok_all = True
    install()
    for p in (1, 2):
        say(f"== SPY WALL — PASS {p} ==")
        for name, (frames, taps, menu, rot, expect) in J.items():
            rc, hs, log = run(f"{name}{p}", frames, taps, menu, rot)
            good = rc == 0
            say(f"  [{name}] rc={rc} frames={len(hs)}")
            uncaught = log.count("uncaught")
            if uncaught:
                say(f"    !! uncaught mentions: {uncaught}")
                good = False
            for minf, pin, label in expect:
                hit = next((n for n, h in hs if int(n.split('_')[1].split('.')[0]) >= minf and h.startswith(pin)), None)
                m = hit is not None
                good &= m
                say(f"    [{'PASS' if m else 'FAIL'}] {label} {pin} (from f{minf:03d}) got="
                    + (f"{dict(hs)[hit]}" if hit else "ABSENT"))
            ok_all &= good
    # persistence receipt: reset wrote offsets, restore cleared them (one store)
    prefs = STORE / "data" / "data" / "com.zoffcc.applications.cpuspy" / "shared_prefs"
    cand = list(prefs.glob("*.xml")) if prefs.is_dir() else []
    body = cand[0].read_text(errors="replace") if cand else ""
    has_offsets = "long:" in body
    say(f"  [prefs] files={[c.name for c in cand]} has_offsets={has_offsets}")
    # cpustats anchors on the SAME spy binary
    say("== cpustats anchors on the spy binary ==")
    CSTATS = Path("/home/z/my-project/download/render100_assets/cpustats_26.apk")
    subprocess.run([str(ENG), "install", "--data-root", str(STORE), str(CSTATS)],
                   env=ENV, cwd=W, capture_output=True, timeout=120)
    for name, frames, taps, pins in (
        ("cs_main", 4, [], [(0, "65ebe061d70cb0d3", "min face"), (3, "59c1c1c6fcd684e0", "anchor")]),
        ("cs_menu", 6, ["1027,74@2"], [(2, "e65ccba86da79f3f", "appcompat menu")]),
        ("cs_toggle", 8, ["940,74", "940,299"], [(4, "7ee8a1f0c63cfbb4", "toggle flipped")]),
    ):
        rc, hs, log = run(f"cs_{name}{1}", frames, taps,
                          package="jp.takke.cpustats")
        good = rc == 0
        say(f"  [{name}] rc={rc} frames={len(hs)}")
        for minf, pin, label in pins:
            hit = next((n for n, h in hs if int(n.split('_')[1].split('.')[0]) >= minf and h.startswith(pin)), None)
            m = hit is not None
            good &= m
            say(f"    [{'PASS' if m else 'FAIL'}] {label} {pin}")
        ok_all &= good
    say("R8_SPY_WALL_" + ("PASS" if ok_all else "FAIL"))
    OUT.write_text("\n".join(lines) + "\n")
    return 0 if ok_all else 1

if __name__ == "__main__":
    sys.exit(main())
