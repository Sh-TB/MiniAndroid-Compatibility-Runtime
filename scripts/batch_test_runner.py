#!/usr/bin/env python3
"""Batch test campaign runner — PERMANENT infrastructure (D-mission Phase 3).

Discovers the battery targets from miniandroid/Makefile (TEST_CORE/HOSTILE/LAW),
builds ONE test binary at a time (full-core link ≈ 115 MB cannot coexist 67×),
runs it with its own timeout, records independent exit status + log per test,
deletes only the binary owned by the just-finished batch slot, verifies the
deletion, and checkpoints every result into the campaign ledger so an
interrupted campaign resumes without repeating successful tests.

CLI:
  python3 scripts/batch_test_runner.py [--jobs 1] [--stop-after N]
      [--timeout 180] [--reserve-gb 2] [--ledger PATH] [--only name,name2]
"""
import json, os, re, subprocess, sys, time, argparse

REPO = "/home/z/my-project"
MAKEDIR = os.path.join(REPO, "miniandroid")
LEDGER_DEFAULT = os.path.join(REPO, "docs", "project-intelligence",
                              "TEST_CAMPAIGN_LEDGER.json")
LOGDIR = os.path.join(REPO, "t282_work", "campaign_logs")
sys.path.insert(0, os.path.join(REPO, "scripts"))
from disk_budget import free_gb, log_action  # noqa: E402

FIXTURE_ARGV_TESTS = {"m3_arsc_style_law_test", "s106_drawables_law_test",
                      "c013_arsc_probe"}  # exit 2 = usage, per Makefile law


def discover_targets():
    """Parse TEST_CORE/TEST_HOSTILE/TEST_LAW out of the Makefile (continuation-aware)."""
    text = open(os.path.join(MAKEDIR, "Makefile")).read()
    targets, order = {}, []
    for var in ("TEST_CORE", "TEST_HOSTILE", "TEST_LAW"):
        m = re.search(rf"^{var}\s*=\s*((?:.*\\\n)*.*)$", text, re.M)
        names = m.group(1).replace("\\", "").split()
        targets[var] = names
        order += names
    return targets, order


def load_ledger(path):
    if os.path.exists(path):
        return json.load(open(path))
    return {"started": time.strftime("%Y-%m-%dT%H:%M:%S"), "tests": {},
            "peak": {"min_free_gb": None}, "reserve_gb": None, "binary_sha": None}


def save_ledger(path, led):
    led["updated"] = time.strftime("%Y-%m-%dT%H:%M:%S")
    tmp = path + ".tmp"
    json.dump(led, open(tmp, "w"), indent=1)
    os.replace(tmp, path)


def build_one(name, timeout=900):
    """make build/tests/<name>; returns (ok, logtext, seconds)."""
    t0 = time.time()
    r = subprocess.run(["make", f"build/tests/{name}"], cwd=MAKEDIR,
                       capture_output=True, text=True, timeout=timeout)
    log = (r.stdout[-4000:] + r.stderr[-4000:]) if (r.stdout or r.stderr) else ""
    return r.returncode == 0, log, time.time() - t0


def run_one(name, timeout):
    exe = os.path.join(MAKEDIR, "build", "tests", name)
    t0 = time.time()
    try:
        # cwd law: every law test resolves repo files (VERSION, CHANGELOG.md,
        # build/generated/miniandroid_version.h) relative to miniandroid/ —
        # the campaign's s254 FAIL was exactly a cwd bug (README from root
        # passed while miniandroid/-only files failed). Never inherit cwd.
        r = subprocess.run([exe], capture_output=True, text=True, timeout=timeout,
                           cwd=MAKEDIR)
        return r.returncode, (r.stdout or "")[-8000:], (r.stderr or "")[-4000:], time.time() - t0
    except subprocess.TimeoutExpired as e:
        return -9, (e.stdout or b"").decode(errors="replace")[-4000:], "TIMEOUT", time.time() - t0


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--jobs", type=int, default=1)
    ap.add_argument("--stop-after", type=int, default=0, help="process at most N pending tests this invocation")
    ap.add_argument("--timeout", type=int, default=180, help="per-test run timeout seconds")
    ap.add_argument("--reserve-gb", type=float, default=2.0)
    ap.add_argument("--ledger", default=LEDGER_DEFAULT)
    ap.add_argument("--only", default="", help="comma list to restrict")
    ap.add_argument("--retry-failed", action="store_true", help="re-run FAIL/TIMEOUT/BUILD_FAIL once")
    a = ap.parse_args()

    groups, order = discover_targets()
    if a.only:
        want = set(a.only.split(","))
        order = [t for t in order if t in want]
    led = load_ledger(a.ledger)
    led["reserve_gb"] = a.reserve_gb
    os.makedirs(LOGDIR, exist_ok=True)
    lock = os.path.join(REPO, "t282_work", "lock")
    if os.path.exists(lock):
        print("REFUSING: run lock present from a previous crashed run; "
              "remove t282_work/lock after verifying no test is active")
        sys.exit(3)
    open(lock, "w").write(str(os.getpid()))

    # peak-disk tracker
    f0 = free_gb()
    led["peak"]["min_free_gb"] = min(led["peak"]["min_free_gb"] or f0, f0)

    processed = 0
    results_seen = []
    try:
        for name in order:
            prev = led["tests"].get(name)
            if prev and prev["status"] in ("PASS", "NEEDS_FIXTURE"):
                continue  # resume law: never repeat a proven-successful test
            if prev and prev["status"] in ("FAIL", "TIMEOUT", "BUILD_FAIL") \
                    and (prev.get("attempt", 1) >= 2 or not a.retry_failed):
                continue
            if a.stop_after and processed >= a.stop_after:
                print(f"stop-after {a.stop_after} reached — checkpoint saved")
                break
            processed += 1
            rec = {"attempt": (prev.get("attempt", 1) + 1) if prev else 1,
                   "group": next(g for g, ns in groups.items() if name in ns)}
            # Phase 2 law: pre-build disk check (objects ~0.2G + one binary ~0.12G + margin)
            need = 0.45
            if free_gb() - a.reserve_gb < need:
                print(f"[{name}] DISK-BLOCK: free {free_gb():.2f}G < reserve "
                      f"{a.reserve_gb:.2f}G + need {need:.2f}G — stopping safely")
                rec["status"] = "DISK_BLOCKED"
                led["tests"][name] = rec
                save_ledger(a.ledger, led)
                break
            ok, blog, bsec = build_one(name)
            if not ok:
                rec.update(status="BUILD_FAIL", exit=None, build_log=blog[-1500:],
                           seconds=round(bsec, 1))
                print(f"[{name}] BUILD_FAIL ({bsec:.0f}s)")
                led["tests"][name] = rec; save_ledger(a.ledger, led)
                continue
            code, out, err, rsec = run_one(name, a.timeout)
            if code == 0:
                status = "PASS"
            elif name in FIXTURE_ARGV_TESTS or code == 2:
                status = "NEEDS_FIXTURE" if name in FIXTURE_ARGV_TESTS else "FAIL"
            elif code == -9:
                status = "TIMEOUT"
            else:
                status = "FAIL"
            rec.update(status=status, exit=code, seconds=round(rsec, 1),
                       tail=out[-600:] if status != "PASS" else "")
            led["tests"][name] = rec
            with open(os.path.join(LOGDIR, f"{name}.log"), "w") as fh:
                fh.write(f"exit={code} seconds={rsec:.1f} attempt={rec['attempt']}\n"
                         f"=== stdout ===\n{out}\n=== stderr ===\n{err}\n=== build tail ===\n{blog[-1200:]}\n")
            # cleanup: delete ONLY this batch's binary, verify
            exe = os.path.join(MAKEDIR, "build", "tests", name)
            if os.path.exists(exe):
                sz = os.path.getsize(exe)
                os.remove(exe)
                log_action("delete", exe, sz, f"batch cleanup {name}")
                if os.path.exists(exe):
                    rec["cleanup"] = "FAILED"
            f = free_gb()
            led["peak"]["min_free_gb"] = min(led["peak"]["min_free_gb"] or f, f)
            results_seen.append(f"{name}:{status}({code})")
            print(f"[{name}] {status} exit={code} run={rsec:.1f}s free={f:.2f}G")
            save_ledger(a.ledger, led)  # checkpoint EVERY test (recycle-safe)
    finally:
        os.remove(lock)

    # machine-readable summary
    counts = {}
    for t, r in led["tests"].items():
        counts[r["status"]] = counts.get(r["status"], 0) + 1
    led["summary"] = {"counts": counts, "total_discovered": len(order),
                      "battery_groups": {g: len(ns) for g, ns in groups.items()}}
    save_ledger(a.ledger, led)
    print("── session:", " ".join(results_seen[-12:]))
    print("── counts:", json.dumps(counts), f"min_free {led['peak']['min_free_gb']:.2f}G")


if __name__ == "__main__":
    main()
