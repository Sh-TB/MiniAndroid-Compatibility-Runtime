#!/usr/bin/env python3
# tw_wave2_run.py — WAVE-2 verification: DroidTop on the F-NEW-801 prefs engine.
# Canonical 14-frame run (matches the dt_long pin choreography) + receipts census.
import hashlib, json, subprocess
from pathlib import Path

W = Path("/home/z/my-project/miniandroid")
ENG = W / "build" / "miniandroid"
ENV = {"PATH": "/usr/bin:/bin"}
STORE = Path("/tmp/store_dt801")
OUT = Path("/tmp/tw_dt801")
APK = "/tmp/apks/droidtop.apk"

subprocess.run(["rm", "-rf", str(STORE), str(OUT)], stderr=subprocess.DEVNULL)
subprocess.run([str(ENG), "install", "--data-root", str(STORE), APK],
               cwd=W, env=ENV, capture_output=True, timeout=180)
cmd = [str(ENG), "run", "--execution-mode", "real-dalvik",
       "--data-root", str(STORE), "-o", str(OUT),
       "--package", "io.github.xtratter.droidtop", "--max-seconds", "150",
       "--frames", "14", "--frame-delay", "500"]
with open("/home/z/my-project/scripts/tw_dt801.log", "w") as f:
    rc = subprocess.run(cmd, env=ENV, cwd=W, stdout=f,
                        stderr=subprocess.STDOUT, timeout=280).returncode

hs = [(p.name, hashlib.sha256(p.read_bytes()).hexdigest()[:16])
      for p in sorted(OUT.glob("frames/frame_*.png"))]
txt = Path("/home/z/my-project/scripts/tw_dt801.log").read_text(errors="replace")
R = {
    "rc": rc,
    "faces": hs,
    "adapter_receipts": txt.count("[C102-ADAPTER]"),
    "prefs_intercepts": txt.count("[F-NEW-801-PREFS]"),
    "prefs_miss_after_patch": txt.count("SharedPreferences;.getBoolean caller=Lb/w0"),
    "row_string_receipts": txt.count("21312307"),
    "readlines": txt.count("[EXP071-READLINE]"),
}
print(json.dumps(R, indent=1))
Path("/home/z/my-project/scripts/tw_dt801.json").write_text(json.dumps(R, indent=1))
