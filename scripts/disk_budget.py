#!/usr/bin/env python3
"""Disk budget manager — PERMANENT infrastructure (D-mission Phase 2, issue #790 rebuild).

Laws:
  - Repo root is DISCOVERED from this script's location (or --root); no
    hard-coded paths anywhere. (#32/#46 companion fix)
  - Default reserve: 2 GB free. Configurable via --reserve / env DISK_RESERVE_GB.
  - Only explicitly classified REGENERABLE artifacts are ever deleted, and
    regenerable classification applies to BUILD TREES only. (#47)
  - Evidence roots are PROTECTED and never classified regenerable:
    miniandroid/evidence/**, docs/project-intelligence/**, any campaign_logs/
    directory, any *.ledger.json / battery_ledger* file, and the t282_work
    top-level audit logs (disk_budget.log, *.jsonl). (#47)
  - Tracked (git ls-files) files are PROTECTED no matter how they look.
  - UNKNOWN files are never auto-deleted; they are reported.
  - clean refuses to run while a campaign lock exists — the runner's lock is a
    REGULAR FILE (t282_work/lock); a legacy lock DIRECTORY is also honored. (#46)
  - Every cleanup action is logged (JSON lines) to t282_work/disk_budget.log.
  - No `git clean`, no broad rm -rf outside classified roots.

CLI:
  python3 scripts/disk_budget.py [--root DIR] status [--count 15]
  python3 scripts/disk_budget.py [--root DIR] check --needed-gb 0.4 [--reserve-gb 2]
  python3 scripts/disk_budget.py [--root DIR] top [--count 15]
  python3 scripts/disk_budget.py [--root DIR] clean --dry-run [--scope build|runs|all]
  python3 scripts/disk_budget.py [--root DIR] clean --apply  [--scope build|runs|all]
Exit codes: 0 ok, 2 insufficient space, 3 lock present/refused.
"""
import argparse
import fnmatch
import json
import os
import subprocess
import sys
import time

DEFAULT_RESERVE_GB = 2.0

# Explicit classification registry. REGENERABLE_DIRS are BUILD TREES ONLY —
# reproducible from tracked sources by a documented command (safe to delete).
# (#47: work/run dirs are no longer wholesale-regenerable; their evidence is
# protected and only non-evidence scratch inside them may be cleaned.)
REGENERABLE_DIRS = [
    "miniandroid/build",        # objects, binaries, test executables
    "miniandroid/build_dev",    # DEV=1 object tree
    "miniandroid/build_ubsan",  # UBSAN=1 sanitizer tree
    "miniandroid/build_dev_so", # dev-so PIC split tree
    "showcase_build",
]
# Work/run scratch dirs: REGENERABLE only for their non-evidence contents
# (evidence patterns are checked first and always win).
WORK_SCRATCH_DIRS = [
    "run_t282", "run_t282_os", ".t282_save", "t283_work",
    "t282_work",                # campaign scratch — campaign_logs/, ledgers and
                                # audit logs inside it are PROTECTED evidence
]
# Files (glob suffixes) regenerable wherever they appear OUTSIDE tracked paths.
REGENERABLE_SUFFIXES = [".o", ".d", ".so", ".a"]
PROTECTED_DIRS = [".git", "upload", "docs", "scripts", "miniandroid/src",
                  "miniandroid/tests", "miniandroid/Makefile",
                  "miniandroid/evidence", "miniandroid/tools"]
UNKNOWN_SAMPLE_MAX = 40


def find_repo_root(explicit=None, start=None):
    """Root = nearest ancestor of `start` containing miniandroid/Makefile."""
    if explicit:
        root = os.path.abspath(explicit)
        if not os.path.isfile(os.path.join(root, "miniandroid", "Makefile")):
            raise SystemExit(f"ERROR: --root {root} is not a MiniAndroid "
                             "repository root (miniandroid/Makefile not found)")
        return root
    d = os.path.abspath(start or os.path.dirname(__file__))
    while True:
        if os.path.isfile(os.path.join(d, "miniandroid", "Makefile")):
            return d
        parent = os.path.dirname(d)
        if parent == d:
            return None  # library use: caller must set_root() (batch runner does)
        d = parent


# Mutable so importing tools (batch_test_runner) can align it with THEIR root.
ROOT = find_repo_root()
LOG = os.path.join(ROOT, "t282_work", "disk_budget.log") if ROOT else None


def set_root(root):
    """Align this module with a specific repo root (used by
    batch_test_runner.py, which discovers the root independently)."""
    global ROOT, LOG
    ROOT = os.path.abspath(root)
    LOG = os.path.join(ROOT, "t282_work", "disk_budget.log")


def _require_root():
    if not ROOT:
        raise RuntimeError("disk_budget: repository root not set "
                           "(pass --root or call set_root())")


def free_gb():
    _require_root()
    st = os.statvfs(ROOT)
    return (st.f_bavail * st.f_frsize) / (1 << 30)


def total_gb():
    _require_root()
    st = os.statvfs(ROOT)
    return (st.f_blocks * st.f_frsize) / (1 << 30)


def _run(cmd):
    return subprocess.run(cmd, capture_output=True, text=True)


def tracked_set():
    r = _run(["git", "-C", ROOT, "ls-files"])
    return set(r.stdout.splitlines()) if r.returncode == 0 else set()


def is_evidence(rel):
    """Evidence law (#47): these paths are NEVER regenerable/disposable —
    historical campaign logs and ledgers are the project's proof record."""
    parts = rel.split(os.sep)
    base = parts[-1]
    if parts[:2] == ["miniandroid", "evidence"] or rel == "miniandroid/evidence":
        return True
    if parts[:2] == ["docs", "project-intelligence"]:
        return True
    for p in parts:
        if p == "campaign_logs" or fnmatch.fnmatch(p, "battery_ledger*"):
            return True
    if fnmatch.fnmatch(base, "*.ledger.json"):
        return True
    # t282_work top-level audit trail (append-only logs, lifecycle journal)
    if len(parts) == 2 and parts[0] == "t282_work" and \
            (base.endswith(".log") or base.endswith(".jsonl")):
        return True
    return False


def classify(path, tracked):
    """REGENERABLE / PROTECTED / UNKNOWN for an absolute project path.
    PROTECTED always wins: tracked files, evidence roots, protected dirs."""
    _require_root()
    rel = os.path.relpath(path, ROOT)
    if rel in tracked or any(rel.startswith(t + "/") for t in tracked):
        return "PROTECTED"  # anything git tracks is protected, always
    if is_evidence(rel):
        return "PROTECTED"  # evidence roots are never regenerable (#47)
    for d in PROTECTED_DIRS:
        if rel == d or rel.startswith(d + "/"):
            return "PROTECTED"
    for d in REGENERABLE_DIRS:
        if rel == d or rel.startswith(d + "/"):
            return "REGENERABLE"
    for d in WORK_SCRATCH_DIRS:
        if rel == d or rel.startswith(d + "/"):
            return "REGENERABLE"  # non-evidence scratch only (evidence checked above)
    if rel.endswith(tuple(REGENERABLE_SUFFIXES)):
        return "REGENERABLE"
    return "UNKNOWN"


def regenerable_candidates(scope="all"):
    """Yield (path, bytes, classification) of classifiable files under the
    roots selected by `scope` (build trees / work-run scratch / both)."""
    _require_root()
    tracked = tracked_set()
    roots = []
    if scope in ("build", "all"):
        roots += REGENERABLE_DIRS
    if scope in ("runs", "all"):
        roots += WORK_SCRATCH_DIRS
    for root in roots:
        base = os.path.join(ROOT, root)
        if not os.path.isdir(base):
            continue
        for dirpath, _dirs, files in os.walk(base):
            for f in files:
                p = os.path.join(dirpath, f)
                try:
                    yield p, os.path.getsize(p), classify(p, tracked)
                except OSError:
                    pass


def log_action(action, path, size, note=""):
    _require_root()
    os.makedirs(os.path.dirname(LOG), exist_ok=True)
    with open(LOG, "a") as fh:
        fh.write(json.dumps({"ts": time.strftime("%Y-%m-%dT%H:%M:%S"),
                             "action": action, "path": os.path.relpath(path, ROOT),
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
    _require_root()
    rows = []
    for name in os.listdir(ROOT):
        p = os.path.join(ROOT, name)
        if os.path.isdir(p):
            rows.append((dir_size(p), name + "/"))
        else:
            try:
                rows.append((os.path.getsize(p), name))
            except OSError:
                pass
    rows.sort(reverse=True)
    return rows[:count]


def lock_is_present():
    """The runner acquires t282_work/lock as a REGULAR FILE; a legacy campaign
    may have left a lock DIRECTORY. Both mean 'tests active' → refuse. (#46)"""
    lock = os.path.join(ROOT, "t282_work", "lock")
    if os.path.isdir(lock):
        return "dir"
    if os.path.isfile(lock):
        return "file"
    return None


def cmd_status(a):
    f, t = free_gb(), total_gb()
    print(f"root {ROOT}")
    print(f"fs total {t:.2f}G free {f:.2f}G reserve {a.reserve:.2f}G "
          f"→ usable {(f - a.reserve):+.2f}G "
          f"({'OK' if f >= a.reserve else 'BELOW-RESERVE'})")
    for s, n in top_consumers(a.count):
        print(f"  {s / (1 << 20):9.1f} MB  {n}")


def cmd_check(a):
    f = free_gb()
    ok = f - a.reserve >= a.needed_gb
    print(f"free {f:.2f}G reserve {a.reserve:.2f}G needed {a.needed_gb:.2f}G → "
          f"{'OK' if ok else 'INSUFFICIENT'}")
    sys.exit(0 if ok else 2)


def cmd_clean(a):
    tracked = tracked_set()
    victims, unknown = [], []
    for p, size, cls in regenerable_candidates(a.scope):
        (victims if cls == "REGENERABLE" else unknown).append((p, size, cls))
    reclaimed = sum(s for _p, s, _c in victims)
    print(f"root {ROOT} scope={a.scope} candidates {len(victims)} files, "
          f"{reclaimed / (1 << 30):.2f} GB reclaimable")
    if unknown:
        print(f"UNKNOWN (never touched, sample {min(len(unknown), UNKNOWN_SAMPLE_MAX)}):")
        for p, s, _c in unknown[:UNKNOWN_SAMPLE_MAX]:
            print(f"  {s / (1 << 20):9.1f} MB  {os.path.relpath(p, ROOT)}")
    if a.dry_run:
        print("dry-run: nothing deleted")
        return
    kind = lock_is_present()  # #46: file (current runner) OR dir (legacy)
    if kind:
        print(f"REFUSING: active run lock present (t282_work/lock, "
              f"{'directory' if kind == 'dir' else 'regular file'}) — stop tests first")
        sys.exit(3)
    freed = 0
    for p, s, _c in sorted(victims):
        try:
            os.remove(p)
            log_action("delete", p, s)
            freed += s
        except OSError as e:
            log_action("delete-failed", p, s, str(e))
    # prune now-empty classified dirs (build/tests etc.) — never a PROTECTED
    # (evidence) directory, never a scan root itself
    roots = (REGENERABLE_DIRS if a.scope == "build" else
             WORK_SCRATCH_DIRS if a.scope == "runs" else
             REGENERABLE_DIRS + WORK_SCRATCH_DIRS)
    for d in roots:
        base = os.path.join(ROOT, d)
        if not os.path.isdir(base):
            continue
        for dirpath, dirs, files in os.walk(base, topdown=False):
            if dirpath == base:
                continue
            if dirs or files:
                continue
            if classify(dirpath, tracked) == "PROTECTED":
                continue  # e.g. an (even empty) campaign_logs/ stays put
            try:
                os.rmdir(dirpath)
            except OSError:
                pass
    print(f"applied: {freed / (1 << 30):.2f} GB freed, free now {free_gb():.2f}G")


def main(argv=None):
    ap = argparse.ArgumentParser(
        prog="disk_budget.py", description="MiniAndroid disk budget manager")
    ap.add_argument("--root", default=None,
                    help="explicit repo root (default: discovered from this "
                         "script's location)")
    ap.add_argument("--reserve-gb", type=float, default=float(
        os.environ.get("DISK_RESERVE_GB", DEFAULT_RESERVE_GB)))
    sub = ap.add_subparsers(dest="cmd", required=True)
    s = sub.add_parser("status"); s.add_argument("--count", type=int, default=15)
    s = sub.add_parser("check"); s.add_argument("--needed-gb", type=float, required=True)
    s = sub.add_parser("top"); s.add_argument("--count", type=int, default=15)
    s = sub.add_parser("clean"); s.add_argument("--scope", choices=["build", "runs", "all"], default="all")
    # --dry-run/--apply belong to `clean` (the documented CLI is
    # `disk_budget.py clean --dry-run`); they are ALSO accepted before the
    # subcommand for backwards compatibility.
    s.add_argument("--dry-run", action="store_true"); s.add_argument("--apply", action="store_true")
    ap.add_argument("--dry-run", action="store_true"); ap.add_argument("--apply", action="store_true")
    a = ap.parse_args(argv)
    root = find_repo_root(a.root) or ROOT  # validate --root / re-derive
    if not root:
        ap.error("cannot locate the repository root (no miniandroid/Makefile in "
                 "any ancestor of this script); pass --root /path/to/repo")
    set_root(root)
    a.reserve = a.reserve_gb
    {"status": cmd_status, "check": cmd_check, "top": cmd_status,
     "clean": cmd_clean}[a.cmd](a)


if __name__ == "__main__":
    main()
