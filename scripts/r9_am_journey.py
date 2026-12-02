#!/usr/bin/env python3
# r9_am_journey.py — AnotherMonitor interactive journey on ONE fresh store:
# baseline (welcome dialog) -> tap Alright -> main screen with live graphs ->
# menu probe. Faces + receipts + /proc-source honesty into a JSON.
import hashlib, json, subprocess
from pathlib import Path

W = Path("/tmp/wt_spy/miniandroid")
ENG = W / "build" / "miniandroid"
APK = Path("/tmp/spy_recovery/anothermonitor_10.apk")
STORE = Path("/tmp/ma_store_am9")
LOGDIR = Path("/home/z/my-project/scripts")
ENV = {"PATH": "/usr/bin:/bin", "MINIANDROID_SYSFS_MODEL": "virtual8",
       "MINIANDROID_WALL_SLEEP": "1"}

def run(tag, frames, menu=None, taps=()):
    out = Path(f"/tmp/r9am_{tag}")
    subprocess.run(["rm", "-rf", str(out)])
    cmd = [str(ENG), "run", "--execution-mode", "real-dalvik",
           "--data-root", str(STORE), "-o", str(out),
           "--package", "org.anothermonitor",
           "--max-seconds", "150", "--frames", str(frames),
           "--frame-delay", "300"]
    if menu is not None:
        cmd += [f"--menu@{menu}"]
    for t in taps:
        cmd += ["--tap", t]
    with open(LOGDIR / f"r9am_{tag}.log", "w") as f:
        rc = subprocess.run(cmd, env=ENV, cwd=W, stdout=f,
                            stderr=subprocess.STDOUT, timeout=240).returncode
    hs = [(p.name, hashlib.sha256(p.read_bytes()).hexdigest()[:16])
          for p in sorted(out.glob("frames/frame_*.png"))]
    txt = (LOGDIR / f"r9am_{tag}.log").read_text(errors="replace")
    return rc, hs, txt

def sha16(p):
    return hashlib.sha256(Path(p).read_bytes()).hexdigest()[:16]

R = {"runs": []}
subprocess.run(["rm", "-rf", str(STORE)])
subprocess.run([str(ENG), "install", "--data-root", str(STORE), str(APK)],
               cwd=W, env=ENV, capture_output=True, timeout=120)

# 1. baseline: the welcome dialog face
rc1, hs1, t1 = run("baseline", 4)
welcome = hs1[0][1]
R["runs"].append({"tag": "baseline", "rc": rc1, "faces": hs1})
R["welcome_face"] = welcome
R["welcome_deterministic"] = len({h for _, h in hs1}) == 1

# 2. tap Alright @3 -> the main screen
rc2, hs2, t2 = run("tap", 9, taps=["686,661@3"])
R["runs"].append({"tag": "tap", "rc": rc2, "faces": hs2})
post = {h for _, h in hs2[5:]}
R["main_face"] = sorted(post)
R["dismissed"] = welcome not in post and len(post) == 1
R["click_chain"] = {
    "f117_down": "F117-TAP" in t2,
    "click_dispatched": "result=DISPATCHED listener=Lorg/anothermonitor/ActivityMain$36" in t2,
    "g06_token": '"callback":"PerformClick","click_dispatched":true' in t2,
    "f758b_end": "[F758b-VPA] onAnimationEnd" in t2,
    "f748b_detach": "[F748b-POPUP] dismiss" in t2,
}
# main-screen render receipts (the app's real UI nodes)
R["main_screen_nodes"] = {
    "title": 'text="AnotherMonitor"' in t2,
    "cpu_usage_row": 'text="Total CPU usage"' in t2,
    "processes_row": 'text="Processes"' in t2,
    "pid_row": 'text="Pid: 1"' in t2,
    "memory_button": 'text="Memory"' in t2,
}
# /proc source honesty: what did the app's service actually read?
R["proc_reads"] = {
    "proc_stat": t2.count("/proc/stat"),
    "proc_meminfo": t2.count("/proc/meminfo"),
    "denied": t2.count("DENIED") + t2.count("REC-MISS /proc"),
    "synth_exc": t2.count("[SYNTH-EXC]"),
}

# 3. menu probe on the main screen
rc3, hs3, t3 = run("menu", 8, menu=5, taps=["686,661@3"])
R["runs"].append({"tag": "menu", "rc": rc3, "faces": hs3})
menu_faces = {h for _, h in hs3[6:]}
R["menu_face_differs"] = (welcome not in menu_faces) and len(menu_faces) >= 1
R["menu_receipts"] = {
    "prepare": "onCreateOptionsMenu" in t3 or "prepare_options_menu" in t3,
    "f658": "F658" in t3,
    "items": [ln.split('text="')[1].split('"')[0]
              for ln in t3.splitlines()
              if "menu item" in ln and 'text="' in ln][:6],
}
R["verdict"] = (
    "R9_AM_INTERACTIVE_PASS" if (R["welcome_deterministic"] and R["dismissed"]
        and all(R["click_chain"].values()) and R["menu_face_differs"])
    else "R9_AM_PARTIAL")
Path("/home/z/my-project/scripts/r9_am_journey.json").write_text(
    json.dumps(R, indent=1))
print(json.dumps({k: R[k] for k in
                  ("welcome_face", "dismissed", "main_face",
                   "click_chain", "verdict")}, indent=1))
print("menu items:", R["menu_receipts"]["items"])
print("proc:", json.dumps(R["proc_reads"]))
