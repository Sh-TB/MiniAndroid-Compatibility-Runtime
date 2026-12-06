#!/usr/bin/env python3
# rerun_api_need_fails.py — re-run the API_NEED_LEDGER FAIL(L0) titles at the
# CURRENT head and compare the failure signatures vs the recorded ones.
import json, os, shutil, subprocess, sys
from pathlib import Path

W = Path("/home/z/my-project/miniandroid")
ENG = W / "build" / "miniandroid"
APK_DIR = Path("/home/z/my-project/upload/canonical_apks")
ENV = {"MINIANDROID_WALL_SLEEP": "1", "PATH": "/usr/bin:/bin"}

TITLES = [  # (package, apk substring) — the 7 FAIL(L0) rows of API_NEED_LEDGER.md @ 6c0d8f5f
    ("com.emmanuelmess.tictactoe", "tictactoe"),
    ("com.kaeruct.raumballer", "raumballer"),
    ("com.serwylo.babydots", "babydots"),
    ("crypto.o0o0o0o0o.games.blackjack", "blackjack"),
    ("eu.veldsoft.free.klondike", "klondike"),
    ("eu.veldsoft.tri.peaks", "tripeaks"),
    ("io.github.ebraminio.bouncy", "bouncy"),
]

def apk_for(sub):
    c = list(APK_DIR.glob(f"*{sub}*.apk"))
    return c[0] if c else None

def run(pkg, apk):
    store = Path(f"/tmp/anl_store_{pkg.replace('.', '_')}")
    shutil.rmtree(store, ignore_errors=True)
    r = subprocess.run([str(ENG), "install", "--data-root", str(store), str(apk)],
                       env=ENV, cwd=W, capture_output=True, timeout=180)
    if r.returncode != 0:
        return {"install": "FAIL"}
    out = Path(f"/tmp/anl_out_{pkg.replace('.', '_')}")
    shutil.rmtree(out, ignore_errors=True)
    r = subprocess.run([str(ENG), "run", "--execution-mode", "real-dalvik",
                        "--data-root", str(store), "-o", str(out),
                        "--package", pkg, "--frames", "8", "--frame-delay", "300"],
                       env=ENV, cwd=W, capture_output=True, timeout=300)
    log = r.stderr.decode('utf-8', 'replace') + r.stdout.decode('utf-8', 'replace')
    exc = {}
    for m in ("RuntimeException", "NullPointerException", "ClassNotFoundException",
              "IllegalStateException", "ClassCastException", "Uncaught"):
        n = log.count(m)
        if n: exc[m] = n
    fatal = log.count("FATAL")
    return {"rc": r.returncode, "exceptions": exc, "FATAL": fatal}

results = {}
for pkg, sub in TITLES:
    apk = apk_for(sub)
    if not apk:
        results[pkg] = {"apk": "NOT-IN-CORPUS"}
        continue
    res = run(pkg, apk)
    res["apk"] = apk.name
    results[pkg] = res
    print(pkg, json.dumps(res))
json.dump(results, open('/tmp/api_need_rerun.json', 'w'), indent=1)
print("saved /tmp/api_need_rerun.json")
