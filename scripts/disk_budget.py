#!/usr/bin/env python3
"""Disk budget manager — PERMANENT infrastructure (D-mission Phase 2).

Laws:
  - Default reserve: 2 GB free. Configurable via --reserve / env DISK_RESERVE_GB.
  - Only explicitly classified REGENERABLE artifacts are ever deleted.
  - Tracked (git ls-files) files are PROTECTED no matter how they look.
  - UNKNOWN files are never auto-deleted; they are reported.
  - Every cleanup action is logged (JSON lines) to t282_work/disk_budget.log.
  - No `git clean`, no broad rm -rf outside classified roots.

CLI:
  python3 scripts/disk_budget.py status
  python3 scripts/disk_budget.py check --needed-gb 0.4 [--reserve-gb 2]
  python3 scripts/disk_budget.py top [--count 15]
  python3 scripts/disk_budget.py clean --dry-run [--scope build|runs|all]
  python3 scripts/disk_budget.py clean --apply  [--scope build|runs|all]
Exit codes: 0 ok, 2 insufficient space.
"""
import json, os, subprocess, sys, time, argparse

REPO = "/home/z/my-project"
LOG = os.path.join(REPO, "t282_work", "disk_budget.log")
DEFAULT_RESERVE_GB = 2.0

# Explicit classification registry. Directories listed here are REGENERABLE
# build/run artifacts (safe to delete; reproducible from tracked sources).
REGENERABLE_DIRS = [
    "miniandroid/build",        # objects, binaries, test executables, logs
    "t282_work",                # campaign run dirs, gates, logs, ledger scratch
    "showcase_build",
    "run_t282", "run_t282_os", ".t282_save", "t283_work",
]
# Files (glob suffixes) regenerable wherever they appear OUTSIDE tracked paths.
REGENERABLE_SUFFIXES = [".o", ".d", ".so", ".a"]
PROTECTED_DIRS = [".git", "upload", "docs", "scripts", "miniandroid/src",
                  "miniandroid/tests", "miniandroid/Makefile"]
UNKNOWN_SAMPLE_MAX = 40


def free_gb():
    st = os.statvfs(REPO)
    return (st.f_bavail * st.f_frsize) / (1 << 30)


def total_gb():
    st = os.statvfs(REPO)
    return (st.f_blocks * st.f_frsize) / (1 << 30)


def _run(cmd):
    return subprocess.run(cmd, capture_output=True, text=True)


def tracked_set():
    r = _run(["git", "-C", REPO, "ls-files"])
    return set(r.stdout.splitlines()) if r.returncode == 0 else set()


def classify(path, tracked):
    """REGENERABLE / PROTECTED / UNKNOWN for an absolute project path."""
    rel = os.path.relpath(path, REPO)
    if rel in tracked or any(rel.startswith(t + "/") for t in tracked):
        return "PROTECTED"  # anything git tracks is protected, always
    for d in PROTECTED_DIRS:
        if rel == d or rel.startswith(d + "/"):
            return "PROTECTED"
    for d in REGENERABLE_DIRS:
        if rel == d or rel.startswith(d + "/"):
            return "REGENERABLE"
    if rel.endswith(tuple(REGENERABLE_SUFFIXES)):
        return "REGENERABLE"
    return "UNKNOWN"


def regenerable_candidates(scope="all"):
    """Yield (path, bytes) of classified regenerable files/dirs (files only)."""
    tracked = tracked_set()
    roots = []
    if scope in ("build", "all"):
        roots.append(os.path.join(REPO, "miniandroid", "build"))
    if scope in ("runs", "all"):
        roots += [os.path.join(REPO, d) for d in REGENERABLE_DIRS[1:]]
    for root in roots:
        if not os.path.isdir(root):
            continue
        for dirpath, _dirs, files in os.walk(root):
            for f in files:
                p = os.path.join(dirpath, f)
                try:
                    yield p, os.path.getsize(p), classify(p, tracked)
                except OSError:
                    pass


def log_action(action, path, size, note=""):
    os.makedirs(os.path.dirname(LOG), exist_ok=True)
    with open(LOG, "a") as fh:
        fh.write(json.dumps({"ts": time.strftime("%Y-%m-%dT%H:%M:%S"),
                             "action": action, "path": os.path.relpath(path, REPO),
                             "bytes": size, "note": note}) + "\n")


def dir_size(path):
    total = 0
    for dirpath, _d, files in os.walk(path):
        for f in files:
            try:
                total += os.path.getsize(os.path.join(dirpath, f))
            except OSError:
                pass
    return total


def top_consumers(count=15):
    rows = []
    for name in os.listdir(REPO):
        p = os.path.join(REPO, name)
        if os.path.isdir(p):
            rows.append((dir_size(p), name + "/"))
        else:
            try:
                rows.append((os.path.getsize(p), name))
            except OSError:
                pass
    rows.sort(reverse=True)
    return rows[:count]


def cmd_status(a):
    f, t = free_gb(), total_gb()
    print(f"fs total {t:.2f}G free {f:.2f}G reserve {a.reserve:.2f}G "
          f"→ usable {(f - a.reserve):+.2f}G "
          f"({'OK' if f >= a.reserve else 'BELOW-RESERVE'})")
    for s, n in top_consumers(a.count):
        print(f"  {s / (1 << 20):9.1f} MB  {n}")


def cmd_check(a):
    f = free_gb()
    ok = f - a.reserve >= a.needed
    print(f"free {f:.2f}G reserve {a.reserve:.2f}G needed {a.needed:.2f}G → "
          f"{'OK' if ok else 'INSUFFICIENT'}")
    sys.exit(0 if ok else 2)


def cmd_clean(a):
    tracked = tracked_set()
    victims, unknown = [], []
    for p, size, cls in regenerable_candidates(a.scope):
        (victims if cls == "REGENERABLE" else unknown).append((p, size, cls))
    reclaimed = sum(s for _p, s, _c in victims)
    print(f"scope={a.scope} candidates {len(victims)} files, "
          f"{reclaimed / (1 << 30):.2f} GB reclaimable")
    if unknown:
        print(f"UNKNOWN (never touched, sample {min(len(unknown), UNKNOWN_SAMPLE_MAX)}):")
        for p, s, _c in unknown[:UNKNOWN_SAMPLE_MAX]:
            print(f"  {s / (1 << 20):9.1f} MB  {os.path.relpath(p, REPO)}")
    if a.dry_run:
        print("dry-run: nothing deleted")
        return
    if os.path.isdir(os.path.join(REPO, "t282_work", "lock")):
        print("REFUSING: active run lock present (t282_work/lock) — stop tests first")
        sys.exit(3)
    freed = 0
    for p, s, _c in sorted(victims):
        try:
            os.remove(p)
            log_action("delete", p, s)
            freed += s
        except OSError as e:
            log_action("delete-failed", p, s, str(e))
    # prune now-empty regenerable dirs (build/tests etc.)
    for d in REGENERABLE_DIRS:
        root = os.path.join(REPO, d)
        if a.scope == "build" and d != "miniandroid/build":
            continue
        if os.path.isdir(root):
            for dirpath, dirs, files in os.walk(root, topdown=False):
                if not dirs and not files and dirpath != root:
                    os.rmdir(dirpath)
    print(f"applied: {freed / (1 << 30):.2f} GB freed, free now {free_gb():.2f}G")


if __name__ == "__main__":
    ap = argparse.ArgumentParser()
    ap.add_argument("--reserve-gb", type=float, default=float(
        os.environ.get("DISK_RESERVE_GB", DEFAULT_RESERVE_GB)))
    sub = ap.add_subparsers(dest="cmd", required=True)
    s = sub.add_parser("status"); s.add_argument("--count", type=int, default=15)
    s = sub.add_parser("check"); s.add_argument("--needed-gb", type=float, required=True)
    s = sub.add_parser("top"); s.add_argument("--count", type=int, default=15)
    s = sub.add_parser("clean"); s.add_argument("--scope", choices=["build", "runs", "all"], default="all")
    s.add_argument("--dry-run", action="store_true"); s.add_argument("--apply", action="store_true")
    a = ap.parse_args()
    a.reserve = a.reserve_gb
    {"status": cmd_status, "check": cmd_check, "top": cmd_status,
     "clean": cmd_clean}[a.cmd](a)
