#!/usr/bin/env python3
# four_games_test.py — full runtime test of the 4 first-campaign games on the
# CURRENT binary (with F-NEW-808/809/810/811): install, run N frames, hash all
# frames, count distinct faces (animation progression), census engine receipts.
import hashlib, json, subprocess
from pathlib import Path

W = Path("/home/z/my-project/miniandroid")
ENG = W / "build" / "miniandroid"
ENV = {"PATH": "/usr/bin:/bin"}
GAMES = [
    ("2048",       "/home/z/my-project/upload/s83_games/build_g2048/g2048_v1.0_vc1.apk"),
    ("MiniTetris", "/home/z/my-project/upload/s83_games/build_tetris/tetris_v1.0_vc1.apk"),
    ("SnakeDeluxe","/home/z/my-project/upload/s80_games/build_sd/snake_deluxe_v1.0_vc1.apk"),
    ("MiniCraft",  "/home/z/my-project/upload/s86_games/build_minicraft/minicraft_v1.0_vc1.apk"),
]

results = {}
for name, apk in GAMES:
    store = Path(f"/tmp/store_g_{name}")
    out = Path(f"/tmp/out_g_{name}")
    subprocess.run(["rm", "-rf", str(store), str(out)], stderr=subprocess.DEVNULL)
    inst = subprocess.run([str(ENG), "install", "--data-root", str(store), apk],
                          cwd=W, env=ENV, capture_output=True, timeout=120, text=True)
    # package from the install JSON ("package": "com.miniandroid.x")
    pkg = ""
    for line in (inst.stdout + inst.stderr).splitlines():
        if '"package"' in line:
            pkg = line.split('"package"')[-1].strip(' :,"')
            break
    if not pkg:
        pkg = "com.miniandroid." + name.lower().replace("deluxe", "")
    log = Path(f"/tmp/game_{name}.log")
    rc = subprocess.run(
        [str(ENG), "run", "--execution-mode", "real-dalvik",
         "--data-root", str(store), "-o", str(out),
         "--package", pkg or "com.miniandroid." + name.lower().replace("deluxe",""),
         "--max-seconds", "90", "--frames", "12", "--frame-delay", "400"],
        cwd=W, env=ENV, stdout=open(log, "w"), stderr=subprocess.STDOUT,
        timeout=200).returncode
    frames = sorted((out / "frames").glob("frame_*.png")) if (out / "frames").exists() else []
    hs = [hashlib.sha256(p.read_bytes()).hexdigest()[:16] for p in frames]
    txt = log.read_text(errors="replace")
    results[name] = {
        "install_rc": inst.returncode,
        "pkg": pkg,
        "run_rc": rc,
        "frames": len(hs),
        "distinct_faces": len(set(hs)),
        "face_list": hs,
        "uncaught": txt.count("APP BOUNDARY unwind"),
        "c102_adapter": txt.count("[C102-ADAPTER]"),
        "fatal_lines": sum(1 for l in txt.splitlines() if "FATAL" in l),
    }
    print(f"{name}: pkg={pkg} install={inst.returncode} run={rc} frames={len(hs)} "
          f"distinct={len(set(hs))} uncaught_boundary={results[name]['uncaught']}")

Path("/home/z/my-project/scripts/four_games_results.json").write_text(
    json.dumps(results, indent=1))
print("saved scripts/four_games_results.json")
