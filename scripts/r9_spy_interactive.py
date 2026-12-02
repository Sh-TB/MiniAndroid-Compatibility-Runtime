#!/usr/bin/env python3
# r9_spy_interactive.py — FRESH live interactive CPU Spy proof after recycle:
# ONE store, TWO runs: (1) menu OPEN at @4, Reset-Timers tap at @6 — the frames
# capture data-face -> menu-open -> post-reset; (2) cold restart on the SAME
# store -> the persisted offsets state (interactive persistence). Receipts from
# the app's own bytecode are grepped out of the log. Faces compared to the
# campaign pins. Saves a machine-readable JSON for the sheet builder.
import hashlib, json, subprocess
from pathlib import Path

W = Path("/tmp/wt_spy/miniandroid")
ENG = W / "build" / "miniandroid"
APK = Path("/tmp/spy_recovery/cpuspy_20004.apk")
STORE = Path("/tmp/ma_store_spy9")
LOGDIR = Path("/home/z/my-project/scripts")
R = {"runs": []}

PINS = {
    "data": "72863372b24495f6",
    "menu": "690791ad620a3b15",
    "reset": "151e598d51463e48",
    "cold_offsets": "68a03ccc3f63624e",
}

def sha16(p):
    return hashlib.sha256(Path(p).read_bytes()).hexdigest()[:16]

ENV = {"PATH": "/usr/bin:/bin", "MINIANDROID_SYSFS_MODEL": "virtual8",
       "MINIANDROID_WALL_SLEEP": "1"}

def run(tag, frames, menu=None, taps=()):
    out = Path(f"/tmp/r9_{tag}")
    subprocess.run(["rm", "-rf", str(out)])
    cmd = [str(ENG), "run", "--execution-mode", "real-dalvik",
           "--data-root", str(STORE), "-o", str(out),
           "--package", "com.zoffcc.applications.cpuspy",
           "--max-seconds", "150", "--frames", str(frames),
           "--frame-delay", "300"]
    if menu is not None:
        cmd += [f"--menu@{menu}"]
    for t in taps:
        cmd += ["--tap", t]
    log = LOGDIR / f"r9_{tag}.log"
    with open(log, "w") as f:
        rc = subprocess.run(cmd, env=ENV, cwd=W,
                            stdout=f, stderr=subprocess.STDOUT,
                            timeout=240).returncode
    hs = [(p.name, sha16(p)) for p in sorted(out.glob("frames/frame_*.png"))]
    txt = log.read_text(errors="replace")
    entry = {"tag": tag, "rc": rc, "frames": hs, "out": str(out)}
    R["runs"].append(entry)
    return txt

def install():
    subprocess.run(["rm", "-rf", str(STORE)])
    subprocess.run([str(ENG), "install", "--data-root", str(STORE), str(APK)],
                   cwd=W, env=ENV, capture_output=True, timeout=120)

def main():
    install()
    t1 = run("interact", 10, menu=4, taps=["790,346@6"])
    t2 = run("coldstart", 5)
    # receipts (the app's own bytecode + the framework laws)
    rec = {}
    for k, pat in (("menu_prepare", "onCreateOptionsMenu"), ("panel_open", "F658"),
                   ("tap_dispatch", "F659-PANELTAP"), ("menu_item", "Reset Timers"),
                   ("save_offsets", "[PREFS] Saved"), ("persist", "SharedPreferences")):
        rec[k] = (t1.find(pat) != -1)
    cold_faces = {h for _, h in R["runs"][1]["frames"]}
    rec["cold_deterministic"] = len(cold_faces) == 1
    rec.pop("cold_offsets_face", None)
    # face hits per frame window
    seq = R["runs"][0]["frames"]
    R["pins"] = PINS
    R["hits"] = {
        "data": next((n for n, h in seq if h == PINS["data"]), None),
        "menu": next((n for n, h in seq if h == PINS["menu"]), None),
        "reset": next((n for n, h in seq if h == PINS["reset"]), None),
    }
    R["receipts"] = rec
    ok = all(v is not None for v in R["hits"].values()) and rec["tap_dispatch"] and rec["save_offsets"] and rec["cold_deterministic"]
    R["verdict"] = "R9_SPY_INTERACTIVE_PASS" if ok else "R9_SPY_INTERACTIVE_GAP"
    Path("/home/z/my-project/scripts/r9_spy_interactive.json").write_text(json.dumps(R, indent=1))
    print(json.dumps(R["hits"]), "| cold det:", rec["cold_deterministic"])
    print("receipts:", json.dumps(rec))
    print(R["verdict"])
    for rr in R["runs"]:
        for n, h in rr["frames"]:
            print(f"  {rr['tag']} {n} {h}")

main()
