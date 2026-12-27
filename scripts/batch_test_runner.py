#!/usr/bin/env python3
"""Batch test campaign runner — PERMANENT infrastructure (D-mission Phase 3, rebuilt for issue #790).

Discovers the battery targets from miniandroid/Makefile (TEST_CORE/HOSTILE/LAW),
builds ONE test binary at a time (full-core link ≈ 115 MB cannot coexist 67×),
runs it with its own timeout, records independent exit status + COMPLETE logs per
test, deletes only a binary this run demonstrably created (after its log is
durably written), and checkpoints every result into the campaign ledger so an
interrupted campaign resumes without repeating proven tests — but only when the
recorded FINGERPRINT still matches (source HEAD + dirty tree + test source +
dependency closure + compiler + effective build flags + run contract + fixtures).

Issue #790 fixes implemented here (audit IDs):
  #31 --jobs is now ENFORCED (only 1; parallel is explicitly refused)
  #32 repo root discovered from this script's location (+ --root), no hard-codes
  #34/#36 build+run output streamed live AND kept complete on disk (no tails)
  #35 build timeouts caught → durable BUILD_TIMEOUT rows (+ partial output)
  #37 run timeouts recorded as RUN_TIMEOUT (not generic TIMEOUT/-9)
  #38/#39 PASS reuse requires a matching fingerprint (git HEAD + dirty diff
      + test source + PER-TEST dep closure from the test's own .d + compiler
      + make -n plan + env/run contract + fixtures); NEEDS_FIXTURE is never
      treated as PASS and is retried as soon as a fixture file appears
  #40 build_seconds persisted separately from run seconds
  #41 versioned JSONL lifecycle events with heartbeats (BUILD/RUN_HEARTBEAT)
  #42/#43 atomic O_CREAT|O_EXCL lock with PID+starttime verification
  #44 cleanup only deletes binaries created by THIS run (pre-run stat recorded)
  #45 all build/run/cleanup paths derive from the active BUILDDIR profile

CLI:
  python3 scripts/batch_test_runner.py [options]
    --root DIR             explicit repo root (must contain miniandroid/Makefile;
                           default: discovered by walking up from this script)
    --builddir NAME        build tree to use (default: build_ubsan if UBSAN=1,
                           build_dev if DEV=1, else build)
    --jobs N               MUST be 1 (default 1) — parallel scheduling refused
    --stop-after N         process at most N pending tests this invocation
    --timeout S            per-test RUN timeout seconds (default 180)
    --build-timeout S      per-test BUILD timeout seconds (default 900)
    --heartbeat-interval S lifecycle heartbeat cadence seconds (default 10)
    --reserve-gb G         disk reserve (default 2)
    --ledger PATH          checkpoint file (default docs/project-intelligence/
                           TEST_CAMPAIGN_LEDGER.json under the root)
    --logdir PATH          per-test logs (default t282_work/campaign_logs)
    --lifecycle PATH       JSONL lifecycle event log (default
                           t282_work/campaign_lifecycle.jsonl)
    --only a,b,c           restrict to named tests
    --skip a,b,c           mark named tests SKIPPED this invocation
    --retry-failed         re-run FAIL/BUILD_FAIL/BUILD_TIMEOUT/RUN_TIMEOUT once
    --recover-lock         remove a verified-stale lock (dead/recycled PID) and
                           continue; live runner/foreign locks are always refused
    --fixture NAME=PATH    explicit fixture path for a fixture-argument test
                           (repeatable)
    --no-console-stream    do not echo build/run output live to the console

Statuses: PASS, FAIL, BUILD_FAIL, BUILD_TIMEOUT, RUN_TIMEOUT, NEEDS_FIXTURE,
SKIPPED, NOT_RUN, INVALIDATED (+ DISK_BLOCKED for the pre-build disk gate).
"""
import argparse
import codecs
import hashlib
import json
import os
import re
import selectors
import signal
import subprocess
import sys
import time
import uuid

# Bump whenever runner behavior that can change results changes; part of the
# result fingerprint, so old rows invalidate instead of being silently reused.
# 2.1: dep closure made PER-TEST (a builddir-wide closure let every later
# test's build invalidate all prior PASS rows — resume regressed to re-runs).
RUNNER_VERSION = "i790-2.1"

# M61 (#612 section 10) — phase-timing instrumentation: additive
# measurement of where the runner spends wall time. Changes NO result,
# path, persistence, or reuse decision (hence no RUNNER_VERSION bump:
# nothing that feeds a fingerprint is affected).
TIMINGS = {}
TIMING_COUNTS = {}
PHASE_ORDER = ("discovery", "fingerprint_plan", "deps_hashing", "build",
               "execution", "lifecycle_persistence", "ledger_writes",
               "log_persistence", "cleanup_disk")


def _phase_timed(phase):
    """Decorator accumulating wall time per phase across the campaign."""
    def deco(fn):
        def wrapper(*a, **k):
            t0 = time.time()
            try:
                return fn(*a, **k)
            finally:
                TIMINGS[phase] = TIMINGS.get(phase, 0.0) + (time.time() - t0)
                TIMING_COUNTS[phase] = TIMING_COUNTS.get(phase, 0) + 1
        return wrapper
    return deco

SCHEMA_V = 1  # JSONL lifecycle event schema version (field "v")

# Import the sibling disk_budget module (same directory as THIS file, not the
# discovered root — the two always ship together).
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import disk_budget  # noqa: E402

# Fixture-argument probes (Makefile law: exit 2 = usage; they take a fixture
# path as argv and run in dedicated waves, not the zero-arg battery).
FIXTURE_ARGV_TESTS = {"m3_arsc_style_law_test", "s106_drawables_law_test",
                      "c013_arsc_probe"}
# Known-good fixture locations (relative to the repo root), first hit wins.
FIXTURE_REGISTRY = {
    "m3_arsc_style_law_test": [
        "miniandroid/tests/fixtures/m3_style_weight/m3_style_weight.apk",
        "miniandroid/tests/fixtures/m3_style_weight/resources.arsc",
    ],
    "s106_drawables_law_test": [
        "miniandroid/tests/fixtures/s106_drawables/s106_drawables.apk",
    ],
    "c013_arsc_probe": [
        "miniandroid/tests/fixtures/c013/c013.apk",
        "miniandroid/tests/fixtures/c013/resources.arsc",
    ],
}
GENERIC_FIXTURE_BASES = ("t282_work/fixtures", "miniandroid/tests/fixtures")
GENERIC_FIXTURE_SUFFIXES = ("fixture.apk", "{name}.apk", "resources.arsc")

STATUSES = ("PASS", "FAIL", "BUILD_FAIL", "BUILD_TIMEOUT", "RUN_TIMEOUT",
            "NEEDS_FIXTURE", "SKIPPED", "NOT_RUN", "INVALIDATED", "DISK_BLOCKED")
# Statuses that are re-attempted on a later invocation (policy permitting):
ATTEMPT_SET = ("FAIL", "BUILD_FAIL", "BUILD_TIMEOUT", "RUN_TIMEOUT",
               "INVALIDATED", "SKIPPED", "NOT_RUN", "DISK_BLOCKED")
RETRYABLE = ("FAIL", "BUILD_FAIL", "BUILD_TIMEOUT", "RUN_TIMEOUT")  # need --retry-failed
MAX_ATTEMPTS = 3
DISK_NEED_GB = 0.45  # objects ~0.2G + one binary ~0.12G + margin, per slot
TAIL_LEN = 600       # console/ledger summary tail ONLY (never the log files)


def now_iso():
    return time.strftime("%Y-%m-%dT%H:%M:%S")


# ─────────────────────────── root / profile discovery ───────────────────────

def find_repo_root(explicit=None, start=None):
    """Repository root = nearest ancestor of `start` containing miniandroid/Makefile.

    Works no matter the cwd (the runner can be invoked from anywhere); an
    explicit --root is validated the same way. (#32)
    """
    if explicit:
        root = os.path.abspath(explicit)
        if not os.path.isfile(os.path.join(root, "miniandroid", "Makefile")):
            raise SystemExit(f"ERROR: --root {root} is not a MiniAndroid repository "
                             "root (miniandroid/Makefile not found)")
        return root
    d = os.path.abspath(start or os.path.dirname(__file__))
    while True:
        if os.path.isfile(os.path.join(d, "miniandroid", "Makefile")):
            return d
        parent = os.path.dirname(d)
        if parent == d:
            raise SystemExit("ERROR: cannot locate the repository root (no "
                             "miniandroid/Makefile in any ancestor of "
                             f"{os.path.dirname(os.path.abspath(__file__))}); "
                             "pass --root /path/to/repo explicitly")
        d = parent


def resolve_builddir(explicit=None, env=None):
    """Active build tree: --builddir > env profile (UBSAN=1 > DEV=1 > build). (#45)

    Mirrors the Makefile's own override order so runner paths and make's
    BUILDDIR always agree.
    """
    env = os.environ if env is None else env
    profile = "build"
    if env.get("DEV") == "1":
        profile = "build_dev"
    if env.get("UBSAN") == "1":
        profile = "build_ubsan"
    if explicit:
        if explicit != profile and profile != "build":
            print(f"WARNING: --builddir {explicit} overrides the env profile tree "
                  f"({profile}); make will build into {explicit} but the "
                  f"{'DEV' if profile == 'build_dev' else 'UBSAN'}=1 flags still apply",
                  file=sys.stderr)
        return explicit
    return profile


# ─────────────────────────── /proc helpers (#43) ─────────────────────────────

def proc_starttime(pid):
    """/proc/<pid>/stat field 22 (starttime, jiffies since boot) or None."""
    try:
        with open(f"/proc/{pid}/stat", "rb") as fh:
            data = fh.read().decode("utf-8", "replace")
    except OSError:
        return None
    try:
        rest = data[data.rindex(")") + 2:].split()  # fields 3.. after "pid (comm)"
        return rest[19]  # field 22 == index 19 after comm
    except (ValueError, IndexError):
        return None


def proc_cmdline(pid):
    try:
        with open(f"/proc/{pid}/cmdline", "rb") as fh:
            return fh.read().decode("utf-8", "replace").replace("\0", " ").strip()
    except OSError:
        return ""


def pid_alive(pid):
    if os.path.exists(f"/proc/{pid}"):
        return True
    try:
        os.kill(pid, 0)
        return True
    except ProcessLookupError:
        return False
    except PermissionError:
        return True
    except OSError:
        return False


# ─────────────────────────── run lock (#42/#43) ──────────────────────────────

class RunLock:
    """Atomic campaign lock: O_CREAT|O_EXCL file holding PID+pgid+starttime+
    run_id+ts. An existing lock is only recoverable when the recorded process
    is verifiably dead (or its PID was recycled); a live runner — or a live
    foreign process — is always refused."""

    def __init__(self, path):
        self.path = path
        self.acquired = False

    def payload(self, run_id, root, builddir):
        return {"runner": "batch_test_runner.py", "version": RUNNER_VERSION,
                "pid": os.getpid(), "pgid": os.getpgid(0),
                "starttime": proc_starttime(os.getpid()),
                "run_id": run_id, "ts": now_iso(),
                "root": root, "builddir": builddir}

    def acquire(self, run_id, root, builddir):
        os.makedirs(os.path.dirname(self.path) or ".", exist_ok=True)
        data = json.dumps(self.payload(run_id, root, builddir), sort_keys=True)
        try:
            fd = os.open(self.path, os.O_CREAT | os.O_EXCL | os.O_WRONLY, 0o644)
        except FileExistsError:
            return False
        with os.fdopen(fd, "w") as fh:
            fh.write(data)
            fh.flush()
            os.fsync(fh.fileno())
        self.acquired = True
        return True

    def read(self):
        try:
            with open(self.path) as fh:
                info = json.load(fh)
            return info if isinstance(info, dict) else None
        except (OSError, ValueError):
            return None

    def classify_existing(self):
        """('stale-dead'|'stale-recycled'|'live-runner'|'live-foreign'|'unknown', info)"""
        info = self.read()
        if info is None:
            return "unknown", None
        pid = info.get("pid")
        if not isinstance(pid, int) or pid <= 0:
            return "unknown", info
        if not pid_alive(pid):
            return "stale-dead", info
        rec_st, cur_st = info.get("starttime"), proc_starttime(pid)
        if rec_st is not None and cur_st is not None and str(rec_st) != str(cur_st):
            return "stale-recycled", info  # PID was recycled; the holder is gone
        if "batch_test_runner" in proc_cmdline(pid):
            return "live-runner", info
        return "live-foreign", info

    def release(self):
        if self.acquired:
            try:
                os.remove(self.path)
            except OSError:
                pass
            self.acquired = False


# ─────────────────────────── JSONL lifecycle (#41) ───────────────────────────

class Lifecycle:
    """Append-only JSONL lifecycle log, schema-versioned ("v": 1).

    Events: DISCOVERED, BUILD_START, BUILD_HEARTBEAT, BUILD_DONE, RUN_START,
    RUN_HEARTBEAT, RUN_DONE, CLEANUP_DONE. Every line is fsynced so an
    interrupted campaign leaves a durable trail.
    """
    EVENTS = ("DISCOVERED", "BUILD_START", "BUILD_HEARTBEAT", "BUILD_DONE",
              "RUN_START", "RUN_HEARTBEAT", "RUN_DONE", "CLEANUP_DONE")

    def __init__(self, path, run_id):
        os.makedirs(os.path.dirname(path) or ".", exist_ok=True)
        self.fh = open(path, "a", buffering=1)
        self.run_id = run_id

    @_phase_timed("lifecycle_persistence")
    def emit(self, event, **fields):
        if event not in self.EVENTS:
            raise ValueError(f"unknown lifecycle event {event!r}")
        rec = {"v": SCHEMA_V, "run_id": self.run_id, "ts": now_iso(), "event": event}
        rec.update(fields)
        self.fh.write(json.dumps(rec, sort_keys=True) + "\n")
        self.fh.flush()
        os.fsync(self.fh.fileno())

    def close(self):
        try:
            self.fh.close()
        except OSError:
            pass


# ─────────────────────────── hashing / fingerprint (#38) ─────────────────────

def _sha(data):
    return hashlib.sha256(data).hexdigest()


def _sha_file(path):
    try:
        h = hashlib.sha256()
        with open(path, "rb") as fh:
            for chunk in iter(lambda: fh.read(1 << 16), b""):
                h.update(chunk)
        return h.hexdigest()
    except OSError:
        return None


def _run_quiet(cmd, cwd=None, timeout=60):
    try:
        r = subprocess.run(cmd, cwd=cwd, capture_output=True, text=True,
                           timeout=timeout)
        return r.returncode, r.stdout, r.stderr
    except (subprocess.TimeoutExpired, OSError):
        return None, "", ""


_FP_CACHE = {}


def _cached(key, fn):
    if key not in _FP_CACHE:
        _FP_CACHE[key] = fn()
    return _FP_CACHE[key]


def git_head(root):
    def _f():
        rc, out, _ = _run_quiet(["git", "-C", root, "rev-parse", "HEAD"])
        return out.strip() if rc == 0 and out.strip() else None
    return _cached(("head", root), _f)


def git_dirty_hash(root):
    """sha256 of `git diff HEAD -- miniandroid`: every TRACKED modification to
    runtime/test sources + Makefile. Deliberately excludes the ledger/log trees
    (docs/, t282_work/) so checkpoint writes never invalidate results."""
    def _f():
        rc, out, _ = _run_quiet(["git", "-C", root, "diff", "HEAD", "--",
                                 "miniandroid"], timeout=120)
        return _sha(out.encode()) if rc == 0 else None
    return _cached(("dirty", root), _f)


def compiler_id():
    def _f():
        rc, out, _ = _run_quiet(["g++", "-dumpfullversion"])
        if rc != 0 or not out.strip():
            rc, out, _ = _run_quiet(["g++", "-dumpversion"])
        return out.strip() if rc == 0 and out.strip() else None
    return _cached(("compiler",), _f)


# M61 (#612 section 10): `make -n -B` is a FULL graph replay (measured
# 0.105s per test on the 2-vCPU host) and was spawned once per test per
# fingerprint computation. Within ONE campaign process the plan can only
# change when the Makefile content changes — env is fixed for the process
# lifetime — so the hash is memoized on (Makefile CONTENT sha256, builddir,
# name). An edit mid-campaign changes the sha (miss -> recompute); a killed
# process starts with an empty cache (nothing durable to go stale).
_PLAN_CACHE = {}


@_phase_timed("fingerprint_plan")
def make_plan_hash(makedir, builddir, name):
    """sha256 of `make -n -B BUILDDIR=… <builddir>/tests/<name>`: the effective
    compile flags + link libs contract, independent of tree state (-B replays
    the full command graph even when everything is up to date)."""
    key = None
    try:
        with open(os.path.join(makedir, "Makefile"), "rb") as fh:
            mk_sha = _sha(fh.read())
        key = (mk_sha, builddir, name)
    except OSError:
        pass
    if key is not None and key in _PLAN_CACHE:
        return _PLAN_CACHE[key]
    cmd = ["make", "-n", "-B", f"BUILDDIR={builddir}", f"{builddir}/tests/{name}"]
    rc, out, err = _run_quiet(cmd, cwd=makedir, timeout=180)
    if rc != 0:
        return None
    h = _sha(("\n".join(cmd) + "\n--stdout--\n" + out + "--stderr--\n" + err).encode())
    if key is not None:
        _PLAN_CACHE[key] = h
    return h


def parse_make_deps(text):
    """Dependency paths listed in a gcc -MMD/-MP style .d file. Backslash
    continuations are joined first; -MP phony header rules (`foo.h:`) carry no
    dependencies and contribute nothing."""
    deps = set()
    for line in text.replace("\\\n", " ").splitlines():
        line = line.strip()
        if not line or ":" not in line:
            continue
        _target, _sep, rest = line.partition(":")
        for tok in rest.split():
            deps.add(tok)
    return sorted(deps)


# M61 (#612 section 10): per-file content hashes memoized on
# (path, size, mtime_ns) — the closure lists mostly SHARED core
# sources/headers that were re-read for every test; a file that changes
# mid-campaign changes its stat (miss -> rehash). In-memory only.
_FILE_HASH_CACHE = {}


def _sha_file_stat(path):
    try:
        st = os.stat(path)
        key = (path, st.st_size, st.st_mtime_ns)
    except OSError:
        return None
    if key in _FILE_HASH_CACHE:
        return _FILE_HASH_CACHE[key]
    h = _sha_file(path)
    _FILE_HASH_CACHE[key] = h
    return h


@_phase_timed("deps_hashing")
def deps_digest(makedir, builddir, name, max_deps=256):
    """(test .d content hash, PER-TEST dependency-closure hash); (None, None)
    when the .d has not been produced yet ("if present").

    The closure is the content hash of every file the TEST'S OWN .d lists as a
    dependency (missing files hash as MISSING, so a dep appearing/disappearing
    changes the fingerprint). It is deliberately NOT builddir-wide: another
    test's build adds its own .d/objects to the tree, and a campaign-scoped
    closure would invalidate every prior PASS row on every resume — the
    122-test battery would re-run from scratch each invocation. Cross-test
    inputs (core TUs, headers, Makefile flags) are covered by the git
    HEAD + dirty-diff + make-plan components instead."""
    d_path = os.path.join(makedir, builddir, "tests", "obj", name + ".d")
    test_d = _sha_file(d_path)
    if test_d is None:
        return None, None
    try:
        with open(d_path) as fh:
            text = fh.read()
    except OSError:
        return test_d, None
    entries = []
    for dep in parse_make_deps(text)[:max_deps]:
        p = dep if os.path.isabs(dep) else os.path.join(makedir, dep)
        h = _sha_file_stat(p)
        entries.append(os.path.normpath(p) + ":" + (h if h else "MISSING"))
    entries.sort()
    closure = _sha(("\n".join(entries) + "\n").encode())
    return test_d, closure


def compute_fingerprint(root, makedir, builddir, name, fixture_rel, run_timeout):
    """Result fingerprint (#38). sha256 over a canonical JSON of every input
    that can change a test outcome. Returns (fingerprint_or_None, components,
    missing-list) — a None fingerprint means prior PASS rows must be
    INVALIDATED (re-run), never reused."""
    missing = []
    head = git_head(root)
    if head is None:
        missing.append("git-head")
    dirty = git_dirty_hash(root)
    if dirty is None:
        missing.append("git-dirty-diff")
    src_hash = _sha_file(os.path.join(makedir, "tests", name + ".cpp"))
    if src_hash is None:
        missing.append("test-source")
    comp = compiler_id()
    if comp is None:
        missing.append("compiler-version")
    plan = make_plan_hash(makedir, builddir, name)
    if plan is None:
        missing.append("make-plan")
    test_d, closure = deps_digest(makedir, builddir, name)

    fixtures = []
    if name in FIXTURE_ARGV_TESTS:
        if fixture_rel:
            fh = _sha_file(os.path.join(root, fixture_rel))
            if fh is None:
                missing.append("fixture-hash")
            fixtures = [[fixture_rel, fh]]
        # absent fixture → "[]" (a NEEDS_FIXTURE row); when the fixture later
        # appears the fingerprint changes, which is exactly the retry signal.

    components = {
        "schema": 1,
        "runner_version": RUNNER_VERSION,
        "head": head,
        "dirty": dirty,
        "test_src": [f"tests/{name}.cpp", src_hash],
        "deps": {"test_d": test_d, "closure": closure},
        "compiler": comp,
        "build_cmd": plan,
        "env": {"DEV": os.environ.get("DEV", ""), "UBSAN": os.environ.get("UBSAN", ""),
                "BUILDDIR": builddir},
        "run": {"argv": [f"{builddir}/tests/{name}"] + ([fixture_rel] if fixture_rel else []),
                "cwd": "miniandroid", "timeout": run_timeout},
        "fixtures": fixtures,
    }
    fp = None if missing else _sha(json.dumps(components, sort_keys=True,
                                              separators=(",", ":")).encode())
    return fp, components, missing


# ─────────────────────────── target discovery ────────────────────────────────

@_phase_timed("discovery")
def discover_targets(makedir):
    """Parse TEST_CORE/TEST_HOSTILE/TEST_LAW out of the Makefile
    (continuation-aware); never hard-coded."""
    path = os.path.join(makedir, "Makefile")
    try:
        with open(path) as fh:
            text = fh.read()
    except OSError as e:
        raise SystemExit(f"ERROR: cannot read {path}: {e}")
    targets, order = {}, []
    for var in ("TEST_CORE", "TEST_HOSTILE", "TEST_LAW"):
        m = re.search(rf"^{var}\s*=\s*((?:.*\\\n)*.*)$", text, re.M)
        if not m:
            raise SystemExit(f"ERROR: {var} is not defined in {path}")
        names = m.group(1).replace("\\", "").split()
        targets[var] = names
        order += names
    return targets, order


# ─────────────────────────── ledger ──────────────────────────────────────────

def load_ledger(path):
    if not os.path.exists(path):
        return {"schema": "i790/2", "started": now_iso(), "tests": {},
                "peak": {"min_free_gb": None}, "reserve_gb": None}
    try:
        with open(path) as fh:
            led = json.load(fh)
    except ValueError as e:
        raise SystemExit(f"ERROR: ledger {path} is not valid JSON ({e}); "
                         "inspect/fix it manually — refusing to clobber it")
    if not isinstance(led, dict) or not isinstance(led.get("tests", {}), dict):
        raise SystemExit(f"ERROR: ledger {path} has an unexpected shape; "
                         "inspect it manually — refusing to clobber it")
    led.setdefault("tests", {})
    led.setdefault("peak", {"min_free_gb": None})
    led["schema"] = "i790/2"
    return led


@_phase_timed("ledger_writes")
def save_ledger(path, led):
    led["updated"] = now_iso()
    os.makedirs(os.path.dirname(path) or ".", exist_ok=True)
    tmp = path + ".tmp"
    with open(tmp, "w") as fh:
        json.dump(led, fh, indent=1, sort_keys=True)
        fh.flush()
        os.fsync(fh.fileno())
    os.replace(tmp, path)
    try:
        dfd = os.open(os.path.dirname(path) or ".", os.O_RDONLY)
        try:
            os.fsync(dfd)
        finally:
            os.close(dfd)
    except OSError:
        pass


@_phase_timed("log_persistence")
def write_durable(path, text):
    """Write + fsync + verify (receipts must survive a crash before any
    cleanup decision is acted on)."""
    os.makedirs(os.path.dirname(path) or ".", exist_ok=True)
    with open(path, "w") as fh:
        fh.write(text)
        fh.flush()
        os.fsync(fh.fileno())
    with open(path, "rb") as fh:
        if len(fh.read()) != len(text.encode()):
            raise OSError(f"write-then-verify failed for {path}")
    return True


# ─────────────────────────── streaming subprocess (#34/#35/#36/#41) ──────────

def stream_command(cmd, *, cwd, timeout, raw_path, lifecycle=None, test=None,
                   stage=None, heartbeat_interval=10.0, progress=None,
                   console=True, env=None):
    """Run cmd with a hard per-stage deadline, streaming stdout+stderr live to
    the console WHILE writing the complete raw interleaved output to raw_path
    (never truncated). Heartbeats (<stage>_HEARTBEAT) are emitted at least
    every `heartbeat_interval` seconds. TimeoutExpired conditions are handled
    here explicitly: the whole process group is SIGKILLed and the partial
    output captured so far is kept (durable BUILD_TIMEOUT / RUN_TIMEOUT rows).

    Returns {"rc", "timed_out", "stdout", "stderr", "seconds", "launch_error"}.
    """
    t0 = time.monotonic()
    deadline = t0 + timeout
    out_chunks, err_chunks = [], []
    decoders = {"stdout": codecs.getincrementaldecoder("utf-8")("replace"),
                "stderr": codecs.getincrementaldecoder("utf-8")("replace")}
    pending = {"stdout": "", "stderr": ""}
    last_hb = t0

    def console_emit(tag, data):
        if not console:
            return
        pending[tag] += decoders[tag].decode(data)
        lines = pending[tag].split("\n")
        pending[tag] = lines.pop()
        for ln in lines:
            sys.stdout.write(f"  | {ln}\n")
        sys.stdout.flush()

    def maybe_heartbeat(now, pid):
        nonlocal last_hb
        if not heartbeat_interval or now - last_hb < heartbeat_interval:
            return
        fields = {"stage": stage.lower(), "elapsed": round(now - t0, 1), "pid": pid}
        if progress:
            fields.update(progress)
        if lifecycle:
            lifecycle.emit(f"{stage}_HEARTBEAT", test=test, **fields)
        last_hb = now

    try:
        p = subprocess.Popen(cmd, cwd=cwd, stdout=subprocess.PIPE,
                             stderr=subprocess.PIPE, env=env,
                             start_new_session=True)
    except OSError as e:
        return {"rc": None, "timed_out": False, "stdout": "",
                "stderr": f"launch failed: {e}\n", "seconds": time.monotonic() - t0,
                "launch_error": str(e)}

    timed_out = False
    rc = None
    sel = selectors.DefaultSelector()
    with open(raw_path, "wb", buffering=0) as raw:
        try:
            sel.register(p.stdout, selectors.EVENT_READ, "stdout")
            sel.register(p.stderr, selectors.EVENT_READ, "stderr")
            open_count = 2

            def pump(events):
                nonlocal open_count
                for key, _mask in events:
                    try:
                        data = os.read(key.fd, 65536)
                    except OSError:
                        data = b""
                    if not data:
                        sel.unregister(key.fileobj)
                        key.fileobj.close()
                        open_count -= 1
                        continue
                    tag = key.data
                    (out_chunks if tag == "stdout" else err_chunks).append(data)
                    raw.write(data)
                    console_emit(tag, data)

            while open_count > 0:
                now = time.monotonic()
                if now >= deadline:
                    timed_out = True
                    break
                pump(sel.select(timeout=min(deadline - now, 0.25)))
                maybe_heartbeat(time.monotonic(), p.pid)

            if timed_out:
                # kill the whole process group (start_new_session ⇒ pgid == pid)
                try:
                    os.killpg(os.getpgid(p.pid), signal.SIGKILL)
                except OSError:
                    try:
                        p.kill()
                    except OSError:
                        pass
                # drain whatever the dying child still had in the pipes
                grace = time.monotonic() + 5.0
                while open_count > 0 and time.monotonic() < grace:
                    pump(sel.select(timeout=0.2))
            try:
                rc = p.wait(timeout=15)
            except subprocess.TimeoutExpired:  # defensive: never hang the campaign
                try:
                    os.killpg(os.getpgid(p.pid), signal.SIGKILL)
                except OSError:
                    pass
                rc = p.wait()
                timed_out = True
        finally:
            sel.close()
            raw.flush()
            os.fsync(raw.fileno())
            for tag in ("stdout", "stderr"):
                if pending[tag]:
                    if console:
                        sys.stdout.write(f"  | {pending[tag]}\n")
                    pending[tag] = ""
    if timed_out:
        rc = None
    for tag in ("stdout", "stderr"):  # flush decoder tails
        tail_txt = decoders[tag].decode(b"", final=True)
        if tail_txt and console:
            sys.stdout.write(f"  | {tail_txt}\n")
    stdout = b"".join(out_chunks).decode("utf-8", "replace")
    stderr = b"".join(err_chunks).decode("utf-8", "replace")
    return {"rc": rc, "timed_out": timed_out, "stdout": stdout, "stderr": stderr,
            "seconds": time.monotonic() - t0, "launch_error": None}


# ─────────────────────────── fixtures (#39) ──────────────────────────────────

def resolve_fixture(root, name, cli_fixtures):
    """Absolute path to an existing fixture file for a fixture-argument test,
    or None (⇒ NEEDS_FIXTURE; retried automatically when one appears)."""
    if name in cli_fixtures:
        p = os.path.abspath(cli_fixtures[name])
        return p if os.path.isfile(p) else None
    cands = list(FIXTURE_REGISTRY.get(name, []))
    for base in GENERIC_FIXTURE_BASES:
        for suffix in GENERIC_FIXTURE_SUFFIXES:
            cands.append(f"{base}/{name}/{suffix.format(name=name)}")
    for c in cands:
        p = os.path.join(root, c)
        if os.path.isfile(p):
            return p
    return None


# ─────────────────────────── cleanup safety (#44) ────────────────────────────

def stat_or_none(path):
    try:
        return os.stat(path)
    except OSError:
        return None


@_phase_timed("cleanup_disk")
def safe_cleanup(exe, pre, post, build_t0, lifecycle, name):
    """Delete the test binary ONLY if THIS run demonstrably created it:
    the path must not have existed before this run's build (pre is None), and
    the current inode/mtime/size must still match what the build produced.
    Caller must have durably written the log/receipt BEFORE calling this.
    Never touches logs, ledgers or evidence."""
    cur = stat_or_none(exe)
    if pre is not None:
        action = "kept-preexisting"
    elif cur is None or post is None:
        action = "none"
    elif (cur.st_ino, cur.st_mtime_ns, cur.st_size) != \
            (post.st_ino, post.st_mtime_ns, post.st_size):
        action = "kept-changed"
    elif cur.st_mtime < build_t0:
        action = "none"
    else:
        try:
            sz = cur.st_size
            os.remove(exe)
            disk_budget.log_action("delete", exe, sz, f"batch cleanup {name}")
            action = "deleted" if not os.path.exists(exe) else "delete-failed"
        except OSError as e:
            disk_budget.log_action("delete-failed", exe, cur.st_size, str(e))
            action = "delete-failed"
    lifecycle.emit("CLEANUP_DONE", test=name, action=action,
                   path=os.path.basename(exe))
    return action


# ─────────────────────────── main ────────────────────────────────────────────

def build_arg_parser():
    ap = argparse.ArgumentParser(
        prog="batch_test_runner.py",
        description="Sequential MiniAndroid battery campaign runner (issue #790 rebuild)")
    ap.add_argument("--root", default=None,
                    help="explicit repo root (default: discovered from this script's location)")
    ap.add_argument("--builddir", default=None,
                    help="build tree (default: build_ubsan if UBSAN=1, build_dev if DEV=1, else build)")
    ap.add_argument("--jobs", type=int, default=1,
                    help="parallelism — MUST be 1 (default 1)")
    ap.add_argument("--stop-after", type=int, default=0,
                    help="process at most N pending tests this invocation")
    ap.add_argument("--timeout", type=int, default=180,
                    help="per-test RUN timeout seconds (default 180)")
    ap.add_argument("--build-timeout", type=int, default=900,
                    help="per-test BUILD timeout seconds (default 900)")
    ap.add_argument("--heartbeat-interval", type=float, default=10.0,
                    help="lifecycle heartbeat cadence in seconds (default 10)")
    ap.add_argument("--reserve-gb", type=float, default=2.0)
    ap.add_argument("--ledger", default=None)
    ap.add_argument("--logdir", default=None)
    ap.add_argument("--lifecycle", default=None)
    ap.add_argument("--only", default="", help="comma list to restrict")
    ap.add_argument("--skip", default="", help="comma list to mark SKIPPED this invocation")
    ap.add_argument("--retry-failed", action="store_true",
                    help="re-run FAIL/BUILD_FAIL/BUILD_TIMEOUT/RUN_TIMEOUT once")
    ap.add_argument("--recover-lock", action="store_true",
                    help="recover a verified-stale lock (dead or recycled PID)")
    ap.add_argument("--fixture", action="append", default=[], metavar="NAME=PATH",
                    help="explicit fixture path for a fixture-argument test (repeatable)")
    ap.add_argument("--no-console-stream", action="store_true",
                    help="do not echo build/run output live to the console")
    return ap


def main():
    ap = build_arg_parser()
    a = ap.parse_args()

    # #31: --jobs must never silently pretend parallel scheduling exists.
    if a.jobs != 1:
        ap.error(f"--jobs must be 1 (got {a.jobs}): parallel scheduling is NOT "
                 "implemented and NOT safe on these constrained hosts "
                 "(2 vCPU / 4 GB RAM / ~10 GB disk; every test statically links "
                 "~110 MB of objects, parallel links OOM the box) until a "
                 "memory/disk-aware scheduler is proven. The runner refuses to "
                 "pretend to run parallel.")

    if a.heartbeat_interval <= 0:
        ap.error("--heartbeat-interval must be > 0 (heartbeats are required)")

    root = find_repo_root(a.root)
    builddir = resolve_builddir(a.builddir)
    makedir = os.path.join(root, "miniandroid")
    ledger_path = a.ledger or os.path.join(
        root, "docs", "project-intelligence", "TEST_CAMPAIGN_LEDGER.json")
    logdir = a.logdir or os.path.join(root, "t282_work", "campaign_logs")
    lifecycle_path = a.lifecycle or os.path.join(
        root, "t282_work", "campaign_lifecycle.jsonl")
    run_id = uuid.uuid4().hex[:12]

    disk_budget.set_root(root)  # free_gb()/log_action() target the discovered root

    cli_fixtures = {}
    for spec in a.fixture:
        if "=" not in spec:
            ap.error(f"--fixture expects NAME=PATH (got {spec!r})")
        n, p = spec.split("=", 1)
        cli_fixtures[n] = p

    groups, order = discover_targets(makedir)
    all_discovered = list(order)  # full battery (NOT_RUN sweep + summary)
    if a.only:
        want = set(x for x in a.only.split(",") if x)
        order = [t for t in order if t in want]
    skip_set = set(x for x in a.skip.split(",") if x)

    led = load_ledger(ledger_path)
    led["reserve_gb"] = a.reserve_gb
    led["runner_version"] = RUNNER_VERSION
    led.setdefault("run_ids", [])
    if run_id not in led["run_ids"]:
        led["run_ids"].append(run_id)
    led.setdefault("invalidations", [])

    os.makedirs(logdir, exist_ok=True)

    # ── lock (#42/#43): atomic + PID/starttime/cmdline-verified ──
    lock = RunLock(os.path.join(root, "t282_work", "lock"))
    if not lock.acquire(run_id, root, builddir):
        verdict, info = lock.classify_existing()
        if verdict in ("stale-dead", "stale-recycled"):
            why = ("recorded PID %s is no longer alive" % info.get("pid")
                   if verdict == "stale-dead" else
                   "PID %s was recycled (recorded starttime no longer matches)" % info.get("pid"))
            if not a.recover_lock:
                print(f"REFUSING: stale campaign lock {lock.path} ({why}; run "
                      f"{info.get('run_id')!r} of {info.get('ts')}). No live runner "
                      "holds it. Re-run with --recover-lock to remove it and "
                      "continue, or delete it manually after verifying no test "
                      "is active.")
                sys.exit(4)
            try:
                os.remove(lock.path)
            except OSError as e:
                print(f"ERROR: could not remove stale lock {lock.path}: {e}")
                sys.exit(3)
            print(f"recovered stale lock ({why}) — re-acquiring")
            if not lock.acquire(run_id, root, builddir):
                print("ERROR: lost the re-acquire race for the lock — another "
                      "runner just started; aborting")
                sys.exit(3)
        elif verdict == "live-runner":
            print(f"REFUSING: an active batch_test_runner (PID {info.get('pid')}, "
                  f"run {info.get('run_id')!r}, started {info.get('ts')}) holds "
                  f"{lock.path}. Stop it first — no two campaigns share a build dir.")
            sys.exit(3)
        elif verdict == "live-foreign":
            print(f"REFUSING: {lock.path} records PID {info.get('pid')} which is "
                  "alive but is NOT the batch test runner (cmdline mismatch). "
                  "It may be an unrelated process that recycled the PID or a "
                  "manually-created lock. Inspect /proc/"
                  f"{info.get('pid')}/cmdline and the lock JSON, then remove the "
                  "lock manually if you are certain no campaign is active.")
            sys.exit(3)
        else:
            print(f"REFUSING: {lock.path} exists but cannot be verified (missing/"
                  f"corrupt JSON: {info!r}). Inspect it manually and remove it only "
                  "after verifying no test is active.")
            sys.exit(3)

    lifecycle = Lifecycle(lifecycle_path, run_id)
    lifecycle.emit("DISCOVERED", test=None, total=len(all_discovered),
                   groups={g: len(ns) for g, ns in groups.items()},
                   root=root, builddir=builddir, runner_version=RUNNER_VERSION,
                   jobs=1)
    for name in all_discovered:
        group = next(g for g, ns in groups.items() if name in ns)
        lifecycle.emit("DISCOVERED", test=name, group=group)

    # peak-disk tracker
    f0 = disk_budget.free_gb()
    led["peak"]["min_free_gb"] = min(led["peak"]["min_free_gb"] or f0, f0)

    processed = reused = 0
    results_seen = []
    progress = {"completed": 0, "remaining": 0}
    console = not a.no_console_stream
    group_of = {n: g for g, ns in groups.items() for n in ns}

    def rel(p):
        return os.path.relpath(p, root)

    def canonical_log_text(name, rec, build, run):
        b_out, b_err = build.get("stdout", ""), build.get("stderr", "")
        r_out, r_err = run.get("stdout", ""), run.get("stderr", "")
        return (f"=== batch_test_runner record ({RUNNER_VERSION}) ===\n"
                f"test={name} group={rec.get('group')} status={rec['status']} "
                f"exit={rec.get('exit')} timed_out={bool(rec.get('timed_out'))}\n"
                f"attempt={rec.get('attempt')} run_id={run_id} ts={rec.get('ts')}\n"
                f"build_seconds={rec.get('build_seconds')} "
                f"run_seconds={rec.get('run_seconds')}\n"
                f"fingerprint={rec.get('fingerprint') or 'NONE'}"
                f"{(' missing=' + ','.join(rec['fingerprint_missing'])) if rec.get('fingerprint_missing') else ''}\n"
                f"fixture={rec.get('fixture') or 'none'} builddir={builddir}\n"
                f"=== build stdout (complete) ===\n{b_out}"
                f"=== build stderr (complete) ===\n{b_err}"
                f"=== run stdout (complete) ===\n{r_out}"
                f"=== run stderr (complete) ===\n{r_err}")

    def invalidate(name, prev, reason):
        """Mark a prior row INVALIDATED (checkpointed durably) before re-run."""
        hist = list(prev.get("history", []))[-4:]
        hist.append({k: prev.get(k) for k in ("status", "fingerprint", "attempt", "ts")})
        rec = dict(prev)
        rec.update({"status": "INVALIDATED", "invalidated_reason": reason,
                    "history": hist, "run_id": run_id, "ts": now_iso()})
        led["tests"][name] = rec
        led["invalidations"].append({"test": name, "from": prev.get("status"),
                                     "reason": reason, "run_id": run_id,
                                     "ts": rec["ts"]})
        save_ledger(ledger_path, led)
        print(f"[{name}] prior {prev.get('status')} INVALIDATED ({reason}) — re-running")

    try:
        for idx, name in enumerate(order):
            progress["completed"] = processed
            progress["remaining"] = len(order) - idx - 1
            prev = led["tests"].get(name)

            if name in skip_set:
                rec = {"status": "SKIPPED", "group": group_of.get(name),
                       "reason": "--skip", "ts": now_iso(),
                       "attempt": (prev or {}).get("attempt", 1)}
                led["tests"][name] = rec
                save_ledger(ledger_path, led)
                print(f"[{name}] SKIPPED (--skip)")
                continue

            if prev:
                st = prev.get("status")
                if st == "PASS":
                    # #38: reuse ONLY on a matching fingerprint.
                    fixture = resolve_fixture(root, name, cli_fixtures) \
                        if name in FIXTURE_ARGV_TESTS else None
                    fixture_rel = rel(fixture) if fixture else None
                    fp, _comp, missing = compute_fingerprint(
                        root, makedir, builddir, name, fixture_rel, a.timeout)
                    prev_fp = prev.get("fingerprint")
                    if fp is not None and prev_fp == fp:
                        reused += 1
                        print(f"[{name}] PASS (reused — fingerprint matches)")
                        continue
                    reason = ("fingerprint-mismatch" if fp is not None
                              else "fingerprint-undeterminable:"
                                   + ",".join(missing))
                    if prev_fp is None:
                        reason = "no-fingerprint-recorded:" + reason
                    invalidate(name, prev, reason)
                    prev = led["tests"][name]
                elif st == "NEEDS_FIXTURE":
                    # #39: NEEDS_FIXTURE is NEVER a success; retried only when
                    # a fixture file has appeared.
                    if resolve_fixture(root, name, cli_fixtures) is None:
                        continue
                    print(f"[{name}] fixture now available — re-evaluating NEEDS_FIXTURE")
                elif st in RETRYABLE:
                    if (prev.get("attempt", 1) >= 2 or not a.retry_failed):
                        continue
                elif st in ("INVALIDATED", "SKIPPED", "NOT_RUN", "DISK_BLOCKED"):
                    if prev.get("attempt", 1) >= MAX_ATTEMPTS:
                        print(f"[{name}] {st} with attempt>={MAX_ATTEMPTS} — leaving as-is")
                        continue
                # any other/unknown status → attempt

            if a.stop_after and processed >= a.stop_after:
                print(f"stop-after {a.stop_after} reached — checkpoint saved")
                break
            processed += 1
            progress["completed"] = processed

            rec = {"attempt": (prev.get("attempt", 0) + 1) if prev else 1,
                   "group": group_of.get(name), "run_id": run_id, "ts": now_iso()}
            if prev and prev.get("history"):
                rec["history"] = prev["history"]
            if prev and prev.get("invalidated_reason"):
                rec["invalidated_reason"] = prev["invalidated_reason"]

            # Phase 2 law: pre-build disk check
            free = disk_budget.free_gb()
            if free - a.reserve_gb < DISK_NEED_GB:
                print(f"[{name}] DISK-BLOCK: free {free:.2f}G < reserve "
                      f"{a.reserve_gb:.2f}G + need {DISK_NEED_GB:.2f}G — stopping safely")
                rec.update(status="DISK_BLOCKED", ts=now_iso())
                led["tests"][name] = rec
                save_ledger(ledger_path, led)
                break

            # fixture-argument tests without a fixture never build (#39)
            fixture = None
            if name in FIXTURE_ARGV_TESTS:
                fixture = resolve_fixture(root, name, cli_fixtures)
                if fixture is None:
                    rec.update(status="NEEDS_FIXTURE", exit=None,
                               build_seconds=None, run_seconds=None,
                               fixture=None,
                               note="no fixture file found; retried automatically "
                                    "when a fixture appears")
                    led["tests"][name] = rec
                    write_durable(os.path.join(logdir, f"{name}.log"),
                                  canonical_log_text(name, rec, {}, {}))
                    save_ledger(ledger_path, led)
                    print(f"[{name}] NEEDS_FIXTURE (no fixture file present)")
                    results_seen.append(f"{name}:NEEDS_FIXTURE")
                    continue

            exe = os.path.join(makedir, builddir, "tests", name)
            build_raw = os.path.join(logdir, f"{name}.build.raw.log")
            run_raw = os.path.join(logdir, f"{name}.run.raw.log")
            build_cmd = ["make", f"BUILDDIR={builddir}", f"{builddir}/tests/{name}"]

            pre = stat_or_none(exe)  # #44: pre-run existence snapshot
            build_t0 = time.time()

            lifecycle.emit("BUILD_START", test=name, stage="build",
                           cmd=build_cmd, timeout=a.build_timeout)
            br = stream_command(build_cmd, cwd=makedir, timeout=a.build_timeout,
                                raw_path=build_raw, lifecycle=lifecycle, test=name,
                                stage="BUILD", heartbeat_interval=a.heartbeat_interval,
                                progress=progress, console=console)
            TIMINGS["build"] = TIMINGS.get("build", 0.0) + br["seconds"]
            TIMING_COUNTS["build"] = TIMING_COUNTS.get("build", 0) + 1
            post = stat_or_none(exe)
            lifecycle.emit("BUILD_DONE", test=name, stage="build",
                           ok=(br["rc"] == 0 and not br["timed_out"]),
                           timed_out=br["timed_out"], exit=br["rc"],
                           seconds=round(br["seconds"], 1))
            rec["build_seconds"] = round(br["seconds"], 1)  # #40

            if br["timed_out"] or br["rc"] != 0:
                status = "BUILD_TIMEOUT" if br["timed_out"] else "BUILD_FAIL"
                rec.update(status=status, exit=None if br["timed_out"] else br["rc"],
                           timed_out=br["timed_out"], run_seconds=None, seconds=None,
                           tail=(br["stdout"] + br["stderr"])[-TAIL_LEN:],
                           log=rel(os.path.join(logdir, f"{name}.log")),
                           build_log=rel(build_raw))
                write_durable(os.path.join(logdir, f"{name}.log"),
                              canonical_log_text(name, rec, br, {}))
                rec["cleanup"] = safe_cleanup(exe, pre, post, build_t0,
                                              lifecycle, name)
                led["tests"][name] = rec
                save_ledger(ledger_path, led)
                print(f"[{name}] {status} ({br['seconds']:.0f}s)")
                results_seen.append(f"{name}:{status}")
                continue

            # ── run ──
            argv = [exe] + ([fixture] if fixture else [])
            lifecycle.emit("RUN_START", test=name, stage="run",
                           argv=[rel(x) for x in argv], timeout=a.timeout)
            rr = stream_command(argv, cwd=makedir, timeout=a.timeout,
                                raw_path=run_raw, lifecycle=lifecycle, test=name,
                                stage="RUN", heartbeat_interval=a.heartbeat_interval,
                                progress=progress, console=console)
            TIMINGS["execution"] = TIMINGS.get("execution", 0.0) + rr["seconds"]
            TIMING_COUNTS["execution"] = TIMING_COUNTS.get("execution", 0) + 1
            if rr["timed_out"]:
                status = "RUN_TIMEOUT"  # #37
            elif rr["rc"] == 0:
                status = "PASS"
            elif rr["rc"] == 2 and name in FIXTURE_ARGV_TESTS:
                status = "NEEDS_FIXTURE"  # usage exit even with a fixture → unusable fixture
            else:
                status = "FAIL"
            lifecycle.emit("RUN_DONE", test=name, stage="run", exit=rr["rc"],
                           timed_out=rr["timed_out"],
                           seconds=round(rr["seconds"], 1), status=status)

            fixture_rel = rel(fixture) if fixture else None
            fp, comp, missing = compute_fingerprint(
                root, makedir, builddir, name, fixture_rel, a.timeout)
            rec.update(status=status, exit=rr["rc"], timed_out=rr["timed_out"],
                       run_seconds=round(rr["seconds"], 1),
                       seconds=round(rr["seconds"], 1),
                       tail="" if status == "PASS" else (rr["stdout"] + rr["stderr"])[-TAIL_LEN:],
                       fixture=fixture_rel,
                       fingerprint=fp,
                       log=rel(os.path.join(logdir, f"{name}.log")),
                       build_log=rel(build_raw), run_log=rel(run_raw))
            if missing:
                rec["fingerprint_missing"] = missing
            rec["fp_components"] = comp

            # canonical per-test log: complete stdout+stderr+build output (#34/#36)
            write_durable(os.path.join(logdir, f"{name}.log"),
                          canonical_log_text(name, rec, br, rr))
            # #44: cleanup only AFTER the receipt is durably written
            rec["cleanup"] = safe_cleanup(exe, pre, post, build_t0, lifecycle, name)

            f = disk_budget.free_gb()
            led["peak"]["min_free_gb"] = min(led["peak"]["min_free_gb"] or f, f)
            led["tests"][name] = rec
            results_seen.append(f"{name}:{status}({rr['rc']})")
            tail_note = f" tail={rec['tail'][:80]!r}" if rec["tail"] else ""
            print(f"[{name}] {status} exit={rr['rc']} build={br['seconds']:.1f}s "
                  f"run={rr['seconds']:.1f}s free={f:.2f}G{tail_note}")
            save_ledger(ledger_path, led)  # checkpoint EVERY test (recycle-safe)
    except KeyboardInterrupt:
        print("INTERRUPTED — checkpoint saved; re-run resumes safely")
        save_ledger(ledger_path, led)
        sys.exit(130)
    finally:
        lifecycle.close()
        lock.release()

    # discovered-but-never-attempted battery members get an explicit NOT_RUN row
    # (full battery, not the --only-filtered selection — coverage is per-campaign)
    for name in all_discovered:
        if name not in led["tests"]:
            led["tests"][name] = {"status": "NOT_RUN", "group": group_of.get(name),
                                  "ts": now_iso(),
                                  "note": "discovered but not attempted "
                                          "(filtered/stop-after/disk-block)"}

    counts = {}
    for r in led["tests"].values():
        counts[r["status"]] = counts.get(r["status"], 0) + 1
    led["summary"] = {"counts": counts, "total_discovered": len(all_discovered),
                      "battery_groups": {g: len(ns) for g, ns in groups.items()},
                      "run_id": run_id, "processed": processed, "reused": reused,
                      "runner_version": RUNNER_VERSION, "builddir": builddir}
    save_ledger(ledger_path, led)
    # M61 (#612 section 10): the phase-timing breakdown of THIS session
    # (per-test averages over the phases that ran once per test).
    breakdown = {k: round(TIMINGS.get(k, 0.0), 3) for k in PHASE_ORDER}
    counts_n = {k: TIMING_COUNTS.get(k, 0) for k in PHASE_ORDER}
    try:
        write_durable(ledger_path + ".timings.json",
                      json.dumps({"phases": breakdown, "calls": counts_n,
                                  "run_id": run_id, "processed": processed,
                                  "reused": reused,
                                  "runner_version": RUNNER_VERSION},
                                 indent=1, sort_keys=True))
    except OSError:
        pass
    print("── session:", " ".join(results_seen[-12:]) or "(nothing to run)")
    print(f"── counts: {json.dumps(counts, sort_keys=True)} processed={processed} "
          f"reused={reused} min_free {led['peak']['min_free_gb']:.2f}G")
    print("── phase timings: " + " ".join(
        f"{k}={breakdown[k]}s" for k in PHASE_ORDER))
    print("── phase calls:   " + " ".join(
        f"{k}={counts_n[k]}" for k in PHASE_ORDER))


if __name__ == "__main__":
    main()
