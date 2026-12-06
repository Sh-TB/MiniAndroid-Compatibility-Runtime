#!/usr/bin/env python3
# wave3_verify_r5.py — runtime-verify the r5 divergence-report claims on the
# TWOAPP-6 tree: DroidTop face + receipts, the np/lrc/dmfs triad, tetris fence.
# Determinism = cross-run sha256 of the screenshots; old-pin attempt = fnv1a64
# over the decoded RGBA (8-hex prefix), reported honestly either way.
import hashlib, json, shutil, subprocess, sys
from pathlib import Path

W = Path("/home/z/my-project/miniandroid")
ENG = W / "build" / "miniandroid"
ENV = {"MINIANDROID_WALL_SLEEP": "1", "PATH": "/usr/bin:/bin"}

APKS = {
    "droidtop": Path("/home/z/my-project/corpus/droidtop-v1.12.apk"),
    "notepad": Path("/home/z/my-project/upload/fdroid_batch/com.nononsenseapps.notepad_72700.apk"),
    "lrceditor": Path("/home/z/my-project/upload/fdroid_batch/com.cg.lrceditor_57.apk"),
    "dmfs": Path("/home/z/my-project/upload/fdroid_batch/org.dmfs.tasks_82200.apk"),
    "tetris": None,  # resolved from canonical_apks by pattern
}

def resolve_tetris():
    for d, pat in ((Path("/home/z/my-project/upload/canonical_apks"), "*tetris*"),
                   (Path("/home/z/my-project/upload/s80_games/build_tetris"), "tetris_v*.apk")):
        for p in sorted(d.glob(pat)):
            return p
    return None

def install_and_run(tag, apk, frames=6, package=None):
    store = Path(f"/tmp/w3_store_{tag}")
    out = Path(f"/tmp/w3_out_{tag}")
    shutil.rmtree(store, ignore_errors=True)
    shutil.rmtree(out, ignore_errors=True)
    r = subprocess.run([str(ENG), "install", "--data-root", str(store), str(apk)],
                       env=ENV, cwd=W, capture_output=True, timeout=180)
    ilog = r.stdout.decode('utf-8', 'replace') + r.stderr.decode('utf-8', 'replace')
    if r.returncode != 0:
        return {"tag": tag, "install_rc": 1, "ilog": ilog[-200:]}
    import re as _re
    m = _re.search(r'"package":\s*"([a-zA-Z0-9._]+)"', ilog) or \
        _re.search(r'package[=:]\s*([a-zA-Z0-9._]+\.[a-zA-Z0-9._]+)', ilog)
    if m:
        package = m.group(1)
    cmd = [str(ENG), "run", "--execution-mode", "real-dalvik",
           "--data-root", str(store), "-o", str(out),
           "--package", package or tag, "--frames", str(frames),
           "--frame-delay", "300"]
    r = subprocess.run(cmd, env=ENV, cwd=W, capture_output=True, timeout=420)
    log = r.stderr.decode('utf-8', 'replace') + r.stdout.decode('utf-8', 'replace')
    shots = sorted(out.rglob("screenshot*.png")) or sorted(out.rglob("*.png"))
    shas = []
    for s in shots[:frames]:
        shas.append(hashlib.sha256(s.read_bytes()).hexdigest()[:16])
    res = {
        "tag": tag, "rc": r.returncode, "FATAL": log.count("FATAL"),
        "r752G": log.count("F-NEW-752G"), "r752H": log.count("F-NEW-752H"),
        "r752I": log.count("F-NEW-752I"),
        "adapter": [ln.strip()[:100] for ln in log.split('\n') if "C102-ADAPTER" in ln][:2],
        "tasks_title": "Tasks" in log,
        "sha": shas, "shots": len(shots),
        "exceptions": {m: log.count(m) for m in ("RuntimeException", "NullPointerException") if log.count(m)},
    }
    # old-pin attempt: fnv1a64 over RGBA of the first screenshot
    try:
        from PIL import Image
        if shots:
            im = Image.open(shots[0]).convert('RGBA')
            fnv = 1469598103934665603
            for b in im.tobytes():
                fnv ^= b
                fnv = (fnv * 1099511628211) & 0xFFFFFFFFFFFFFFFF
            res["fnv8"] = f"{fnv:016x}"[:8]
    except Exception as e:
        res["fnv8"] = f"err:{repr(e)[:30]}"
    return res

def main():
    results = {}
    plan = [("droidtop", 6, "com.example.droidtop"), ("droidtop2", 6, "com.example.droidtop"),
            ("notepad", 6, "com.nononsenseapps.notepad"), ("lrceditor", 6, "com.cg.lrceditor"),
            ("dmfs", 6, "org.dmfs.tasks"), ("tetris", 6, None)]
    for tag, frames, pkg in plan:
        if tag == "tetris":
            apk = resolve_tetris()
            if not apk:
                results[tag] = {"apk": "NOT-IN-CORPUS"}
                continue
            pkg = None  # resolved from install log
        else:
            apk = APKS[tag if not tag.endswith("2") else tag[:-1]]
        res = install_and_run(tag, apk, frames, pkg)
        results[tag] = res
        print(tag, json.dumps(res)[:220])
    json.dump(results, open('/tmp/wave3_results.json', 'w'), indent=1)
    print("saved /tmp/wave3_results.json")

if __name__ == "__main__":
    main()
