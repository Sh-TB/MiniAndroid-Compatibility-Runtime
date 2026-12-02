#!/usr/bin/env python3
# twobaseline.py — Phase 1 for DroidTop + ProcessLens: install on fresh
# stores, canonical runs, deterministic face hashes + key receipts.
import hashlib, json, subprocess
from pathlib import Path

W = Path("/home/z/my-project/miniandroid")
ENG = W / "build" / "miniandroid"
ENV = {"PATH": "/usr/bin:/bin"}

def run(tag, apk, pkg, frames, extra=(), env_extra=None):
    store = Path(f"/tmp/store_{tag}")
    subprocess.run(["rm", "-rf", str(store)], stderr=subprocess.DEVNULL)
    subprocess.run([str(ENG), "install", "--data-root", str(store), apk],
                   cwd=W, env=ENV, capture_output=True, timeout=180)
    out = Path(f"/tmp/tw_{tag}")
    subprocess.run(["rm", "-rf", str(out)])
    cmd = [str(ENG), "run", "--execution-mode", "real-dalvik",
           "--data-root", str(store), "-o", str(out),
           "--package", pkg, "--max-seconds", "150",
           "--frames", str(frames), "--frame-delay", "300"] + list(extra)
    with open(f"/home/z/my-project/scripts/tw_{tag}.log", "w") as f:
        rc = subprocess.run(cmd, env=ENV, cwd=W, stdout=f,
                            stderr=subprocess.STDOUT, timeout=240).returncode
    hs = [(p.name, hashlib.sha256(p.read_bytes()).hexdigest()[:16])
          for p in sorted(out.glob("frames/frame_*.png"))]
    txt = Path(f"/home/z/my-project/scripts/tw_{tag}.log").read_text(
        errors="replace")
    return rc, hs, txt

R = {}
for tag, apk, pkg, frames in [
        ("droidtop", "/tmp/apks/droidtop.apk", "io.github.xtratter.droidtop", 6),
        ("processlens", "/tmp/apks/processlens.apk", "com.processlens", 6)]:
    rc, hs, txt = run(tag, apk, pkg, frames)
    inst = open(f"/home/z/my-project/scripts/tw_{tag}.log").read()
    R[tag] = {"rc": rc, "faces": hs,
              "deterministic": len({h for _, h in hs}) <= 2,
              "errors": txt.count("FATAL") + txt.count("error:"),
              "activity": [l for l in txt.splitlines() if "Activity" in l][:2],
              "package_hit": pkg in txt}
    print(tag, "rc=", rc, "faces=", [h for _, h in hs][:3],
          "det=", R[tag]["deterministic"], "errs=", R[tag]["errors"])

Path("/home/z/my-project/scripts/tw_baseline.json").write_text(json.dumps(R, indent=1))
