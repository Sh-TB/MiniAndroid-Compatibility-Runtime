#!/usr/bin/env python3
# r6_surface_wall.py — RENDER-100 100%-render extension: replay ALL CPU Stats
# surfaces from the archive choreography (w33_golden_wall.py +
# w33_final_regression.py about-back lane) on the CURRENT lane binary, x2
# passes for determinism. Current-era pins: main f000=65ebe061 (w34 rebase),
# config=84bc01df (w38 one-copy); w33 pins kept for about/menu/hide/exit
# (hypothesis: unchanged by the config-screen one-copy laws) and the main
# anchor 59c1c1c6 for about-back revival.
import hashlib, shutil, subprocess, sys
from pathlib import Path

W = Path("/home/z/my-project/render100/miniandroid")
ENG = W / "build" / "miniandroid"
APK = Path("/home/z/my-project/download/render100_assets/cpustats_26.apk")
STORE = Path("/tmp/ma_store_r6")
LOGDIR = Path("/home/z/my-project/download/render100_r6_surfaces")
LOGDIR.mkdir(parents=True, exist_ok=True)
OUTRES = Path("/home/z/my-project/scripts/r6_surface_results.txt")

GOLD = {
    "main":      {0: "65ebe061d70cb0d3", 3: "59c1c1c6fcd684e0"},
    "config":    {2: "84bc01df002e6f6c", 3: "84bc01df002e6f6c",
                  4: "84bc01df002e6f6c"},
    "about":     {2: "100b1c3e506cc32a", 3: "100b1c3e506cc32a",
                  4: "100b1c3e506cc32a"},
    "menu":      {2: "e65ccba86da79f3f", 3: "e65ccba86da79f3f",
                  4: "e65ccba86da79f3f", 5: "e65ccba86da79f3f"},
    "hide":      {3: "62593a0c30cda2b2", 5: "62593a0c30cda2b2",
                  7: "62593a0c30cda2b2"},
    "exit":      {3: "5212a530bb1f5808", 5: "5212a530bb1f5808",
                  7: "5212a530bb1f5808"},
    "aboutback": {2: "e65ccba86da79f3f", 3: "100b1c3e506cc32a",
                  4: "100b1c3e506cc32a", 5: "59c1c1c6fcd684e0",
                  6: "59c1c1c6fcd684e0", 8: "59c1c1c6fcd684e0"},
}
RUNS = {
    "main":      (4, [], []),
    "config":    (5, ["940,74"], []),
    "about":     (5, ["1027,74", "885,346"], []),
    "menu":      (6, ["1027,74@2"], []),
    "hide":      (8, ["1027,74@2", "885,220@3"], []),
    "exit":      (8, ["1027,74@2", "885,472@3"], []),
    "aboutback": (9, ["1027,74@2", "885,346@3"], ["back@5"]),
}
ENV = {"MINIANDROID_WALL_SLEEP": "1", "MINIANDROID_SYSFS_MODEL": "virtual8",
       "PATH": "/usr/bin:/bin"}


def sha16(p: Path) -> str:
    return hashlib.sha256(p.read_bytes()).hexdigest()[:16]


def install():
    shutil.rmtree(STORE, ignore_errors=True)
    subprocess.run([str(ENG), "install", "--data-root", str(STORE), str(APK)],
                   env=ENV, cwd=W, capture_output=True, timeout=120)


def warmup():
    # lane-0 materialization: config-open first (w39 protocol, fresh store)
    out = Path("/tmp/r6_warm")
    subprocess.run([str(ENG), "run", "--execution-mode", "real-dalvik",
                    "--data-root", str(STORE), "-o", str(out),
                    "--package", "jp.takke.cpustats", "--max-seconds", "60",
                    "--frames", "2", "--frame-delay", "300", "--tap", "940,74"],
                   env=ENV, cwd=W, capture_output=True, timeout=150)


def run(tag, surface):
    frames, taps, backs = RUNS[surface]
    out = Path(f"/tmp/r6_{tag}")
    shutil.rmtree(out, ignore_errors=True)
    cmd = [str(ENG), "run", "--execution-mode", "real-dalvik",
           "--data-root", str(STORE), "-o", str(out),
           "--package", "jp.takke.cpustats", "--max-seconds", "150",
           "--frames", str(frames), "--frame-delay", "300"]
    for t in taps:
        cmd += ["--tap", t]
    for b in backs:
        cmd += [f"--{b}"]  # b == "back@5" -> single token --back@5
    log = LOGDIR / f"run_r6_{tag}.console.log"
    with open(log, "w") as f:
        rc = subprocess.run(cmd, env=ENV, cwd=W, stdout=f,
                            stderr=subprocess.STDOUT, timeout=220).returncode
    fdir = out / "frames"
    hs = [(p.name, sha16(p)) for p in sorted(fdir.glob("frame_*.png"))]
    for name, h in hs:  # keep one copy of each face
        dst = LOGDIR / f"{surface}_{name}"
        if not dst.exists():
            shutil.copy(p := fdir / name, dst)
    return rc, hs


def main() -> int:
    lines = []
    install()
    warmup()
    ok_all = True
    for p in (1, 2):
        print(f"== R6 SURFACE WALL — PASS {p} ==")
        lines.append(f"== PASS {p} ==")
        for surface in ("main", "config", "about", "menu", "hide", "exit",
                        "aboutback"):
            rc, hs = run(f"{surface}{p}", surface)
            good = rc == 0 and len(hs) >= 3
            lines.append(f"[{surface}] rc={rc} frames={len(hs)}")
            print(f"  [{surface}] rc={rc} frames={len(hs)}")
            for idx, want in sorted(GOLD[surface].items()):
                got = hs[idx][1] if idx < len(hs) else "MISSING"
                m = got == want
                good &= m
                row = f"    f{idx:03d}: {got} vs {want} [{('MATCH' if m else 'MISMATCH')}]"
                lines.append(row)
                print(row)
            ok_all &= good
    verdict = ("R6_SURFACE_WALL_PASS" if ok_all
               else "R6_SURFACE_WALL_PARTIAL")
    lines.append(verdict)
    print(verdict)
    OUTRES.write_text("\n".join(lines) + "\n")
    return 0 if ok_all else 1


if __name__ == "__main__":
    sys.exit(main())
