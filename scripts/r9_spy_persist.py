#!/usr/bin/env python3
# r9_spy_persist.py — cross-process persistence trio with --keep-app-data
# (the fresh-data-per-run opt-out): reset journey -> inspect the offsets file
# -> restore journey -> inspect cleared -> cold restart -> the offsets face.
import hashlib, json, subprocess
from pathlib import Path

W = Path("/tmp/wt_spy/miniandroid")
ENG = W / "build" / "miniandroid"
APK = Path("/tmp/spy_recovery/cpuspy_20004.apk")
STORE = Path("/tmp/ma_store_spy9p")
LOGDIR = Path("/home/z/my-project/scripts")
ENV = {"PATH": "/usr/bin:/bin", "MINIANDROID_SYSFS_MODEL": "virtual8",
       "MINIANDROID_WALL_SLEEP": "1"}
PREFS = STORE / "data" / "data" / "com.zoffcc.applications.cpuspy" / "shared_prefs" / "CpuSpyPreferences.xml"

def run(tag, frames, menu=None, taps=()):
    out = Path(f"/tmp/r9p_{tag}")
    subprocess.run(["rm", "-rf", str(out)])
    cmd = [str(ENG), "run", "--execution-mode", "real-dalvik",
           "--data-root", str(STORE), "-o", str(out),
           "--package", "com.zoffcc.applications.cpuspy",
           "--max-seconds", "150", "--frames", str(frames),
           "--frame-delay", "300", "--keep-app-data"]
    if menu is not None:
        cmd += [f"--menu@{menu}"]
    for t in taps:
        cmd += ["--tap", t]
    with open(LOGDIR / f"r9p_{tag}.log", "w") as f:
        rc = subprocess.run(cmd, env=ENV, cwd=W, stdout=f,
                            stderr=subprocess.STDOUT, timeout=240).returncode
    txt = (LOGDIR / f"r9p_{tag}.log").read_text(errors="replace")
    hs = [(p.name, hashlib.sha256(p.read_bytes()).hexdigest()[:16])
          for p in sorted(out.glob("frames/frame_*.png"))]
    return rc, hs, txt

def sha16(p):
    return hashlib.sha256(Path(p).read_bytes()).hexdigest()[:16]

out = {"steps": []}
subprocess.run(["rm", "-rf", str(STORE)])
subprocess.run([str(ENG), "install", "--data-root", str(STORE), str(APK)],
               cwd=W, env=ENV, capture_output=True, timeout=120)

# 1. reset journey (the campaign shape: menu@2, Reset Timers tap@4)
rc1, hs1, t1 = run("reset", 8, menu=2, taps=["790,346@4"])
saved = "[PREFS] Saved CpuSpyPreferences.xml" in t1
body = PREFS.read_text(errors="replace") if PREFS.exists() else ""
rungs = body.count("long:")
out["steps"].append({"step": "reset", "rc": rc1, "prefs_saved_receipt": saved,
                     "prefs_exists": PREFS.exists(), "long_entries": rungs,
                     "has_58900": "58900" in body})
# 2. cold restart (same store, keep-app-data) -> the LOAD chain runs
rc2, hs2, t2 = run("cold", 5)
cold_faces = {h for _, h in hs2}
out["steps"].append({"step": "cold_with_offsets", "rc": rc2,
                     "faces": sorted(cold_faces),
                     "prefs_loaded_receipt": "[PREFS] Loaded CpuSpyPreferences.xml" in t2,
                     "parse_long_entered": "Long;.parseLong dex_report=YES" in t2,
                     "deterministic": len(cold_faces) == 1})
# 3. restore journey -> the offsets cleared
rc3, hs3, t3 = run("restore", 8, menu=2, taps=["790,472@4"])
body2 = PREFS.read_text(errors="replace") if PREFS.exists() else ""
out["steps"].append({"step": "restore", "rc": rc3,
                     "prefs_exists": PREFS.exists(),
                     "long_entries_after": body2.count("long:") if body2 else 0,
                     "restored_face_matches_data":
                         any(h == "72863372b24495f6" for _, h in hs3[-3:])})
# 4. final cold -> back to the accumulated face
rc4, hs4, t4 = run("cold2", 5)
cold4 = {h for _, h in hs4}
out["steps"].append({"step": "cold_after_restore", "rc": rc4,
                     "data_face_72863372": "72863372b24495f6" in cold4})
ok = (saved and rungs >= 13
      and out["steps"][1]["prefs_loaded_receipt"] and out["steps"][1]["parse_long_entered"]
      and out["steps"][1]["deterministic"]
      and out["steps"][2]["long_entries_after"] <= 1
      and out["steps"][3]["data_face_72863372"])
out["verdict"] = "R9_SPY_PERSIST_PASS" if ok else "R9_SPY_PERSIST_GAP"
Path("/home/z/my-project/scripts/r9_spy_persist.json").write_text(json.dumps(out, indent=1))
for s in out["steps"]:
    print(json.dumps(s))
print(out["verdict"])
