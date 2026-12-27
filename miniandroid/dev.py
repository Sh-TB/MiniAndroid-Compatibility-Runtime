#!/usr/bin/env python3
"""ISSUE-790 — dev.py: focused developer feedback driver (Phase 7, rebuilt).

The original ISSUE-612 WAVE-2 surface is preserved:

  python3 dev.py build module <name>          # -O0 objects of ONE src module
  python3 dev.py test component <name>        # component test (mutf8)
  python3 dev.py test module <name>           # the module's semantic families
  python3 dev.py test affected [--dry-run] [--link-mode static|support-so]
                                              [<path>...]
                                              # REAL focused selector (issue #790)
  python3 dev.py run-apk <apk> [args...]      # build (prod profile) + run APK
  python3 dev.py test regression              # FULL battery via the safe
                                              # sequential runner (parity gate
                                              # -> one-test-at-a-time build/
                                              # run/cleanup -> durable ledger;
                                              # #790 M61, #612 section 6)
  python3 dev.py timings                      # acceptance-table probes

`test affected` (issue #790, audit defects #2-#13):
  * no args → gathers the COMPLETE changed set itself (git staged + unstaged
    + untracked, run from the repo root); explicit paths still accepted;
  * a changed .cpp maps to its object; a changed .h maps to its REVERSE
    dependency closure parsed from the generated build*/**/*.d files (with a
    conservative fallback when the build tree has no .d files yet);
  * semantic families (miniandroid/tests/selection_map.json) map the closure
    to battery tests — each selected test prints WHY it was selected;
  * no dedicated test → explicit "no dedicated test; selected <conservative
    fallback>" (module subsystem group or the FULL LAW tier);
  * --dry-run prints what it WOULD build/run without building anything;
  * --link-mode static (DEFAULT, unchanged): every test binary links the
    full core closure (the DEV=1 -O0 object tree);
  * --link-mode support-so (opt-in, #790 P0-C): build/reuse ONE PIC
    libminiandroid_runtime.so, then each SELECTED test links ONLY its own
    TU against it and runs standalone ($ORIGIN rpath, LD_LIBRARY_PATH
    removed). The link mode changes the test-link TOPOLOGY ONLY -- selected
    test IDs, reasons and fallbacks are identical to the static mode (one
    selector, one selection_map.json); the full regression route
    (`test regression`) always stays Static.

Process hygiene (audit #11/#12/#13): subprocess output is streamed LIVE
line-by-line while still captured (tail printed on failure); every
subprocess runs under a timeout that is converted into a durable status
line + the distinct exit code 124 (never a traceback); `timings` returns
nonzero when any probe failed.

Every command prints wall-clock duration; DEV=1 loops use -O0 -g0.
Focused mode SUPPLEMENTS the full regression (`test regression`) — it never
replaces it.
"""
from __future__ import annotations

import hashlib
import json
import os
import select
import subprocess
import sys
import time

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import selection  # noqa: E402  (sibling module: miniandroid/selection.py)

ROOT = selection.ROOT                      # .../miniandroid
MAKE = ["make", "--no-print-directory"]

EXIT_OK = selection.EXIT_OK                # 0
EXIT_FAIL = selection.EXIT_FAIL            # 1
EXIT_USAGE = selection.EXIT_USAGE          # 2
EXIT_TIMEOUT = selection.EXIT_TIMEOUT      # 124 (GNU-timeout convention)

COMPONENT_TESTS = {"mutf8": "mutf8_component"}   # the one L0 component test

# Probe/build timeouts (seconds). These bound every subprocess this driver
# starts; on expiry the run() helper prints a durable status line and returns
# EXIT_TIMEOUT instead of raising.
T_OBJECT_BUILD = 1800      # one focused object compile batch (-O0)
T_TEST_BUILD = 2400        # test binary link (pulls the core closure once)
T_REGRESSION = 14400       # full battery via the sequential runner (each of
                           # the 122 members: build + run + log + cleanup)
T_PARITY = 300             # make check-source-parity
T_TIMINGS = 900
T_SO_BUILD = 2400           # shared support-so Runtime: cold PIC build ~19 min

# I790 M60 (#790): the opt-in shared-Runtime link mode (--link-mode
# support-so). Paths are ROOT-relative (make runs with cwd=ROOT).
LINK_MODES = ("static", "support-so")
SUPPORT_SO_DIR = "build_support_so"
SUPPORT_SO_LIB = SUPPORT_SO_DIR + "/libminiandroid_runtime.so"
SUPPORT_SO_LOG_DIR = SUPPORT_SO_DIR + "/logs"


# ── live-streaming subprocess runner (audit #11 + #12) ───────────────────────
def run(cmd, timeout=900, echo=True, cwd=None, env=None,
        timeout_hint=None, log_file=None):
    """Run `cmd`, streaming stdout+stderr LIVE line-by-line while capturing.

    Returns (rc, elapsed_seconds). On timeout: kills the process, prints a
    durable status line (elapsed + command + `timeout_hint`, the resume
    instruction) and returns (EXIT_TIMEOUT, elapsed) — never raises, never
    tracebacks (audit #11 + #12).

    `log_file` (optional, absolute path): every captured line is ALSO
    written there as it streams (durable per-test log even on timeout).
    """
    cmd = [str(c) for c in cmd]
    print(f"$ {' '.join(cmd)}"
          + (f"   (timeout {timeout:.0f}s)" if timeout_hint else ""))
    t0 = time.monotonic()
    try:
        p = subprocess.Popen(cmd, stdout=subprocess.PIPE,
                             stderr=subprocess.STDOUT, cwd=cwd or ROOT,
                             env=env)
    except FileNotFoundError:
        print(f"  ! command not found: {cmd[0]}")
        return EXIT_FAIL, 0.0

    lines: list[str] = []
    buf = bytearray()
    fd = p.stdout.fileno()
    deadline = t0 + timeout
    timed_out = False
    log_fh = None
    if log_file:
        os.makedirs(os.path.dirname(log_file) or ".", exist_ok=True)
        log_fh = open(log_file, "w", encoding="utf-8")

    def consume(chunk: bytes) -> None:
        buf.extend(chunk)
        while b"\n" in buf:
            raw, _, buf[:] = buf.partition(b"\n")
            text = raw.decode("utf-8", errors="replace").rstrip("\r")
            lines.append(text)
            if log_fh is not None:
                log_fh.write(text + "\n")
                log_fh.flush()
            if echo:
                print("  |", text)

    while True:
        if p.poll() is not None:
            while True:                      # drain to EOF, then stop
                try:
                    chunk = os.read(fd, 65536)
                except OSError:
                    break
                if not chunk:
                    break
                consume(chunk)
            break
        remaining = deadline - time.monotonic()
        if remaining <= 0:
            timed_out = True
            break
        try:
            ready, _, _ = select.select([fd], [], [], min(remaining, 0.25))
        except InterruptedError:
            continue
        if not ready:
            continue
        chunk = os.read(fd, 65536)
        if chunk:
            consume(chunk)

    if buf:                                  # trailing partial line
        text = bytes(buf).decode("utf-8", errors="replace").rstrip("\r")
        if text:
            lines.append(text)
            if log_fh is not None:
                log_fh.write(text + "\n")
                log_fh.flush()
            if echo:
                print("  |", text)

    dt = time.monotonic() - t0
    if timed_out:
        try:
            p.kill()
        except OSError:
            pass
        p.wait()
        try:
            p.stdout.close()
        except OSError:
            pass
        if log_fh is not None:
            log_fh.close()
        print(f"  ! TIMEOUT after {dt:.0f}s (limit {timeout:.0f}s): "
              f"{' '.join(cmd)}")
        print("  ! durable state: subprocess killed; partial artifacts are "
              "not trusted (make .DELETE_ON_ERROR); rc=124 (TIMEOUT)")
        if timeout_hint:
            print(f"  ! resume: {timeout_hint}")
        else:
            print("  ! resume: re-run the same command")
        return EXIT_TIMEOUT, dt

    rc = p.wait()
    try:
        p.stdout.close()
    except OSError:
        pass
    if log_fh is not None:
        log_fh.close()
    if rc != 0:
        print(f"  ! rc={rc} — output tail:")
        for line in lines[-12:]:
            print("  !", line)
    return rc, dt


def git_root_or_none():
    return selection.find_git_root(ROOT)


def load_context():
    """Makefile battery lists + selection map + .d index (validated)."""
    lists = selection.load_makefile_lists()
    selmap = selection.load_selection_map(makefile_lists=lists)
    index = selection.DepIndex.load(ROOT)
    return lists, selmap, index


# ── commands ─────────────────────────────────────────────────────────────────
def cmd_build_module(module):
    if not os.path.isdir(os.path.join(ROOT, "src", module)):
        mods = sorted(d for d in os.listdir(os.path.join(ROOT, "src"))
                      if os.path.isdir(os.path.join(ROOT, "src", d)))
        print(f"no src module named {module!r}; known: {mods}")
        return EXIT_USAGE
    print(f"[build module {module}] DEV=1 (-O0 -g0)")
    rc, dt = run(MAKE + ["DEV=1", "module", f"MODULE={module}", "-j2"],
                 timeout=T_OBJECT_BUILD)
    print(f"  => rc={rc}  {dt:.2f}s")
    return rc


def cmd_test_component(name):
    tgt = COMPONENT_TESTS.get(name)
    if not tgt:
        print(f"no component test named {name!r}; "
              f"known: {sorted(COMPONENT_TESTS)}")
        return EXIT_USAGE
    print(f"[test component {name}] (minimal closure, DEV=1)")
    rc, dt = run(MAKE + ["DEV=1", tgt, "-j2"], timeout=T_TEST_BUILD)
    print(f"  => rc={rc}  {dt:.2f}s")
    return rc


def cmd_test_module(module, dry_run=False):
    if not os.path.isdir(os.path.join(ROOT, "src", module)):
        mods = sorted(d for d in os.listdir(os.path.join(ROOT, "src"))
                      if os.path.isdir(os.path.join(ROOT, "src", d)))
        print(f"no src module named {module!r}; known: {mods}")
        return EXIT_USAGE
    lists, selmap, _index = load_context()
    timeout = lists["timeout"]
    group = selmap.module_groups.get(module)
    print(f"[test module {module}]")
    if group:
        print(f"  module '{module}' → semantic subsystem group: {group}")
        tests = {}
        for fam_name in group:
            fam = selmap.families[fam_name]
            for entry in fam.tests:
                tests.setdefault(entry["name"], []).append(
                    f"module '{module}' subsystem group → family "
                    f"'{fam_name}': {entry['reason']}")
    else:
        print(f"  no dedicated test mapped for module '{module}'; selected "
              f"the FULL LAW tier (conservative fallback — the module has no "
              f"curated subsystem group)")
        tests = {t: [f"no dedicated test for module '{module}'; selected the "
                     f"FULL LAW tier (conservative fallback)"]
                 for t in lists["lists"]["TEST_LAW"]}
    if dry_run:
        print()
        for name in sorted(tests):
            print(f"  {name}")
            for r in sorted(tests[name]):
                print(f"      reason: {r}")
        print()
        print("Would run:   " + " ".join(
            f"make DEV=1 build_dev/tests/{n}" for n in sorted(tests)))
        print("Reminder: focused mode SUPPLEMENTS the full regression — "
              "`python3 dev.py test regression` (the safe sequential runner).")
        return EXIT_OK
    return _run_focused(dict(sorted(tests.items())), timeout,
                        objects=[], header=module)


def _gather_changed(explicit):
    """The changed set: explicit paths if given, else the complete git set.

    Returns the list of paths, or None when nothing can be gathered."""
    if explicit:
        return explicit
    root = git_root_or_none()
    if not root:
        print("  ! not a git work tree (and no explicit paths given) — "
              "nothing to select; pass explicit paths: "
              "`python3 dev.py test affected <path>...`")
        return None
    try:
        staged = selection.gather_changed_paths(root)
    except selection.SelectionError as e:
        print(f"  ! {e}")
        return None
    print(f"  changed set gathered from git ({root}): {len(staged)} path(s)")
    for p in staged:
        print(f"    {p}")
    return staged


def cmd_test_affected(args):
    """`test affected [--dry-run] [--link-mode MODE] [path...]` — the
    focused selector. The link mode changes the TEST-LINK TOPOLOGY only;
    selection (tests, reasons, fallbacks) is identical in both modes."""
    dry_run = False
    link_mode = "static"
    explicit = []
    i = 0
    while i < len(args):
        a = args[i]
        if a == "--dry-run":
            dry_run = True
        elif a == "--link-mode" or a.startswith("--link-mode="):
            if a == "--link-mode":
                i += 1
                if i >= len(args):
                    print("flag --link-mode requires a value "
                          f"(one of: {', '.join(LINK_MODES)})")
                    return EXIT_USAGE
                val = args[i]
            else:
                val = a.split("=", 1)[1]
            if val not in LINK_MODES:
                print(f"unknown link mode {val!r} "
                      f"(known: {', '.join(LINK_MODES)})")
                return EXIT_USAGE
            link_mode = val
        elif a.startswith("-"):
            print(f"unknown flag {a!r} (known: --dry-run, "
                  f"--link-mode {'|'.join(LINK_MODES)})")
            return EXIT_USAGE
        else:
            explicit.append(a)
        i += 1

    paths = _gather_changed(explicit)
    if paths is None:
        return EXIT_USAGE
    if not paths:
        print("  no changes detected (staged + unstaged + untracked empty) "
              "and no explicit paths given — nothing to do")
        return EXIT_OK

    try:
        lists, selmap, index = load_context()
    except selection.SelectionError as e:
        print(f"  ! selection context invalid: {e}")
        return EXIT_FAIL
    timeout = lists["timeout"]

    git_root = git_root_or_none()
    changed = [selection.classify_repo_path(p, git_root) for p in paths]
    plan = selection.build_plan(changed, selmap, lists, index)

    label = "test affected --dry-run" if dry_run else "test affected"
    if link_mode != "static":
        label += f" --link-mode {link_mode}"
    print(f"[{label}] {len(paths)} changed path(s):")
    for cp in changed:
        print(f"    {cp.status:12s} {cp.raw}")
    print()
    print(selection.render_plan(plan, lists, timeout, dry_run=dry_run,
                                link_mode=link_mode))
    if dry_run:
        return EXIT_OK
    if not plan.tests and not plan.objects:
        print("\nnothing to build or run — see the notes above")
        return EXIT_OK
    print()
    if link_mode == "static":
        print("NOTE: each test binary links the full core closure (Makefile "
              "pattern rule) — the first focused run pays one full -O0 build.")
    else:
        print("NOTE: support-so lane — each test binary links ONLY its own TU "
              "against the shared Runtime; a fresh worktree pays the one-time "
              "PIC library build (measured ~19 min cold on the 2-vCPU host) "
              "before the first focused run.")
    return _run_plan(plan, timeout, link_mode)


def _run_plan(plan, timeout, link_mode="static"):
    if link_mode == "support-so":
        return _run_focused_support_so(
            {name: sel.reasons for name, sel in plan.tests.items()},
            timeout, objects=plan.objects, header="affected")
    rc = _run_focused({name: sel.reasons for name, sel in plan.tests.items()},
                      timeout, objects=plan.objects, header="affected")
    return rc


def _run_focused(tests, timeout, objects, header):
    """Compile the affected objects, then build+run each selected test.

    Live output throughout; per-test results; TIMEOUT → durable line + 124;
    any failure → exit 1. Prints the full-regression reminder at the end.
    """
    failed = []
    if objects:
        print(f"[{header}] compiling {len(objects)} affected object(s) (DEV=1)")
        rc, dt = run(MAKE + ["DEV=1", *objects, "-j2"],
                     timeout=T_OBJECT_BUILD)
        print(f"  objects rc={rc}  {dt:.2f}s")
        if rc != EXIT_OK:
            print("  ! affected objects failed to compile — not running tests")
            return EXIT_TIMEOUT if rc == EXIT_TIMEOUT else EXIT_FAIL

    env = os.environ.copy()
    env["MINIANDROID_VERSION_HEADER"] = "build_dev/generated/miniandroid_version.h"

    for name in sorted(tests):
        print(f"\n[{header}] test {name}")
        for r in sorted(tests[name]):
            print(f"    reason: {r}")
        rc, dt = run(MAKE + ["DEV=1", f"build_dev/tests/{name}", "-j2"],
                     timeout=T_TEST_BUILD)
        if rc != EXIT_OK:
            print(f"  BUILD FAILED for {name} ({dt:.1f}s)")
            failed.append((name, rc))
            if rc == EXIT_TIMEOUT:
                return EXIT_TIMEOUT
            continue
        rc = _run_test_binary(name, env, timeout)
        if rc != EXIT_OK:
            failed.append((name, rc))
            if rc == EXIT_TIMEOUT:
                return EXIT_TIMEOUT

    print()
    total = len(tests)
    ok = total - len(failed)
    print(f"FOCUSED SUMMARY ({header}): {ok}/{total} passed"
          + (f", failed: {[n for n, _ in failed]}" if failed else ""))
    print("Reminder: focused mode SUPPLEMENTS the full regression — run "
          "`python3 dev.py test regression` (the safe sequential runner) before merge.")
    return EXIT_FAIL if failed else EXIT_OK


def _run_test_binary(name, env, timeout):
    """Run one built test binary the way RUN_BATTERY does (env + timeout),
    through the shared live-streaming run() helper."""
    rc, _dt = run([f"./build_dev/tests/{name}"], timeout=timeout, env=env,
                  timeout_hint=f"`./build_dev/tests/{name}` or "
                               f"`make DEV=1 run-battery TESTS=\"{name}\"`")
    return rc


# ── I790 M60 (#790): the support-so focused lane ─────────────────────────────
def _so_fingerprint():
    """(size, mtime_ns) of the shared Runtime, or None when absent — the
    cheap reuse/rebuild detector (any relink rewrites mtime; hashing the
    ~226 MB library twice per run would cost seconds against 0.16 s test
    links). The sha16 identity is hashed ONCE per run, after phase 1."""
    try:
        st = os.stat(os.path.join(ROOT, SUPPORT_SO_LIB))
    except OSError:
        return None
    return (st.st_size, st.st_mtime_ns)


def _sha16_file(path):
    """First 16 hex of sha256 — the shared-lib identity printed in every
    support-so run so its results can never be mistaken for static ones."""
    h = hashlib.sha256()
    with open(os.path.join(ROOT, path), "rb") as fh:
        for blk in iter(lambda: fh.read(1 << 20), b""):
            h.update(blk)
    return h.hexdigest()[:16]


def _run_focused_support_so(tests, timeout, objects, header):
    """support-so focused lane: build/reuse the ONE shared Runtime, link
    ONLY each selected test TU against it, run each test individually.

    Topology-safety contract (#790):
      * production profile ONLY (no DEV=1 — a -O0 object must never mix
        into the shared PIC library; the PIC tree mirrors the production
        per-TU contracts);
      * execution is STANDALONE: LD_LIBRARY_PATH is REMOVED from the
        environment — the $ORIGIN/.. RUNPATH resolves the .so;
      * every label, log path and summary carries 'support-so' + the
        shared-lib sha16, so Static binaries/PASS records can never be
        mistaken for support-so results (and vice versa);
      * per-test logs land in build_support_so/logs/<name>.log; per-phase
        durations (shared runtime / link / run) are printed separately.
    """
    failed = []
    so_before = _so_fingerprint()
    print(f"[{header}/support-so] phase 1/2: shared test-support Runtime "
          "(make support-so — production profile, NEVER DEV=1)")
    rc, dt = run(MAKE + ["version-header", "support-so", "-j2"],
                 timeout=T_SO_BUILD,
                 timeout_hint="`make support-so -j2` (the PIC tree resumes "
                              "incrementally; see #790)")
    print(f"  shared runtime rc={rc}  {dt:.2f}s")
    if rc != EXIT_OK:
        print("  ! shared Runtime build failed — not linking tests")
        return EXIT_TIMEOUT if rc == EXIT_TIMEOUT else EXIT_FAIL
    so_after = _so_fingerprint()
    so_sha16 = _sha16_file(SUPPORT_SO_LIB)
    decision = ("REUSED (up to date)" if so_before == so_after
                else "REBUILT/RELINKED")
    print(f"  shared runtime: {decision} — {SUPPORT_SO_LIB} sha16={so_sha16}")
    if not tests:
        if objects:
            print(f"  no tests selected; {len(objects)} runtime TU(s) in the "
                  "selection were compiled/linked into the shared library")
        print()
        print(f"FOCUSED SUMMARY ({header}/support-so): 0/0 passed"
              f"  [link-mode=support-so, shared-lib sha16={so_sha16}]")
        print("Reminder: focused mode SUPPLEMENTS the full regression — run "
              "`python3 dev.py test regression` (the safe sequential runner) before "
              "merge.")
        return EXIT_OK

    env = os.environ.copy()
    # Standalone by construction: the .so is resolved through the binary's
    # own $ORIGIN/.. RUNPATH — never through an inherited library path.
    if "LD_LIBRARY_PATH" in env:
        print("  (LD_LIBRARY_PATH present in the environment — REMOVED for "
              "standalone $ORIGIN rpath execution)")
    env.pop("LD_LIBRARY_PATH", None)
    env["MINIANDROID_VERSION_HEADER"] = "build/generated/miniandroid_version.h"

    for name in sorted(tests):
        print(f"\n[{header}/support-so] test {name}")
        for r in sorted(tests[name]):
            print(f"    reason: {r}")
        rc, dt = run(MAKE + [f"SUPPORT_SO_TESTS={name}",
                             "support-so-build-tests", "-j2"],
                     timeout=T_TEST_BUILD)
        print(f"  link rc={rc}  {dt:.2f}s (own TU + -lminiandroid_runtime)")
        if rc != EXIT_OK:
            print(f"  LINK/BUILD FAILED for {name} ({dt:.1f}s)")
            failed.append((name, rc))
            if rc == EXIT_TIMEOUT:
                return EXIT_TIMEOUT
            continue
        rc, dt = run([f"./{SUPPORT_SO_DIR}/tests/{name}"], timeout=timeout,
                     env=env,
                     timeout_hint=f"`./{SUPPORT_SO_DIR}/tests/{name}` or "
                                  f"`make support-so-test "
                                  f"SUPPORT_SO_TESTS=\"{name}\"`",
                     log_file=os.path.join(ROOT, SUPPORT_SO_LOG_DIR,
                                           f"{name}.log"))
        print(f"  run rc={rc}  {dt:.2f}s")
        if rc != EXIT_OK:
            failed.append((name, rc))
            if rc == EXIT_TIMEOUT:
                return EXIT_TIMEOUT

    print()
    total = len(tests)
    ok = total - len(failed)
    print(f"FOCUSED SUMMARY ({header}/support-so): {ok}/{total} passed"
          + (f", failed: {[n for n, _ in failed]}" if failed else "")
          + f"  [link-mode=support-so, shared-lib sha16={so_sha16}]")
    print("Reminder: focused mode SUPPLEMENTS the full regression — run "
          "`python3 dev.py test regression` (the safe sequential runner) before merge.")
    return EXIT_FAIL if failed else EXIT_OK


def cmd_run_apk(apk, *args):
    print("[run-apk] production profile build (required for L3 fidelity)")
    # M62 (#612 audit #4C): the build is PINNED to the production profile.
    # The old call inherited the environment: an exported DEV=1/UBSAN=1
    # made `make all` populate build_dev/build_ubsan while this command
    # then executed the STALE ./build/miniandroid — a profile/binary
    # mismatch. Command-line DEV=/UBSAN= (empty) override the environment
    # and match the executed binary's resolved BUILDDIR (build/).
    rc, dt = run(MAKE + ["DEV=", "UBSAN=", "all", "-j2"], timeout=2400)
    print(f"  build rc={rc}  {dt:.1f}s")
    if rc:
        return EXIT_TIMEOUT if rc == EXIT_TIMEOUT else EXIT_FAIL
    if not os.path.isfile("./build/miniandroid"):
        print("  ! production binary ./build/miniandroid missing after build")
        return EXIT_FAIL
    rc, dt = run(["./build/miniandroid", "run", apk, "--max-seconds", "70",
                  "--frames", "3", "--frame-delay", "400",
                  "--dump-view-tree", *args], timeout=600)
    print(f"  run rc={rc}  {dt:.1f}s")
    return rc


# I790 M61 (#612 section 6): the canonical regression route. The old route
# (`make test-all -j1`) pre-linked ALL battery executables as prerequisites
# before the first test ran — every ~112 MB binary held on disk together
# (~13.7-13.9 GB projected for 122 comparable members), exactly the
# page-cache/disk-pressure trap the M59 battery recorded. The #790 batch
# runner already implements the safe contract (one test built, run, logged,
# cleaned at a time; per-test fingerprints; resume after interruption). The
# canonical command now dispatches through it instead. Membership stays the
# Makefile's TEST_CORE/TEST_HOSTILE/TEST_LAW (the runner parses them — the
# single source of truth; no second battery implementation), the parity gate
# runs first exactly as `make test-all` does, and the profile is PINNED to
# the production build tree (a DEV=1/UBSAN=1 env var cannot silently
# redirect the canonical regression into a non-production tree; run the
# runner directly with --builddir for a non-production battery).
REGRESSION_PROFILE = "build"
REGRESSION_WORKDIR = ("t282_work", "canonical_regression")


def cmd_test_regression():
    print("[test regression] FULL battery, production profile — sequential "
          "durable runner (#790)")
    print("  (the focused `test affected` selector SUPPLEMENTS this — it "
          "never replaces the full regression)")
    # 1. Source-parity gate — the same gate `make test-all` runs first.
    rc, dt = run(MAKE + ["check-source-parity"], timeout=T_PARITY)
    print(f"  parity: rc={rc}  {dt:.1f}s")
    if rc != EXIT_OK:
        return rc
    # 2. The runner: discovers exactly the Makefile battery, builds ONE test
    #    at a time, runs it with its own timeout, persists its complete log
    #    + result, cleans only the verified disposable binary, checkpoints
    #    every result, and resumes safely after interruption.
    repo_root = os.path.dirname(ROOT)
    work = os.path.join(repo_root, *REGRESSION_WORKDIR)
    cmd = [sys.executable,
           os.path.join(repo_root, "scripts", "batch_test_runner.py"),
           "--root", repo_root,
           "--builddir", REGRESSION_PROFILE,
           "--timeout", "300",            # = Makefile TEST_TIMEOUT
           # A prior run killed by an interruption/sandbox recycle leaves a
           # stale lock; --recover-lock removes ONLY verified-stale locks
           # (dead/recycled PID via the runner's starttime check) so the
           # canonical command resumes instead of deadlocking. A LIVE
           # runner always keeps its lock.
           "--recover-lock",
           "--ledger", os.path.join(work, "ledger.json"),
           "--logdir", os.path.join(work, "logs"),
           "--lifecycle", os.path.join(work, "lifecycle.jsonl")]
    rc, dt = run(cmd, timeout=T_REGRESSION,
                 timeout_hint="re-run the SAME command to resume — completed "
                              "tests whose fingerprints match are reused, "
                              "nothing proven is repeated")
    # 3. Gate verdict from the ledger over the FULL discovered set (the
    #    runner exits 0 on process health; the battery verdict is computed
    #    here). Every discovered member must be PASS.
    ledger_path = os.path.join(work, "ledger.json")
    try:
        with open(ledger_path, encoding="utf-8") as fh:
            led = json.load(fh)
        rows = led.get("tests", {})
        counts: dict[str, int] = {}
        for rec in rows.values():
            st = rec.get("status", "?")
            counts[st] = counts.get(st, 0) + 1
        total = led.get("summary", {}).get("total_discovered", len(rows))
        print(f"  battery ledger: discovered={total} " +
              " ".join(f"{k}={v}" for k, v in sorted(counts.items())))
        not_pass = {k: v for k, v in counts.items() if k != "PASS"}
        gate_ok = (rc == EXIT_OK and total > 0 and not not_pass
                   and sum(counts.values()) == total)
        if not gate_ok:
            print(f"  => REGRESSION GATE: FAIL (rc={rc}, non-PASS: "
                  f"{not_pass or 'incomplete sweep'})")
            return rc if rc != EXIT_OK else EXIT_FAIL
        print(f"  => REGRESSION GATE: PASS ({total}/{total} PASS)  {dt:.1f}s")
        return EXIT_OK
    except (OSError, ValueError) as e:
        print(f"  ! cannot read the battery ledger for the gate verdict: {e}")
        return rc if rc != EXIT_OK else EXIT_FAIL


def cmd_timings():
    """Acceptance probes; returns nonzero when ANY probe failed (audit #13)."""
    print("[timings] acceptance probes (median of 3 where cheap)")
    failures = []
    ts = []
    for _ in range(3):
        rc, dt = run(MAKE + ["module", "MODULE=resources"],
                     timeout=T_TIMINGS)
        if rc != EXIT_OK:
            failures.append(f"no-change module build (rc={rc})")
        ts.append(dt)
    ts.sort()
    print(f"  no-change module build: median {ts[len(ts) // 2]:.2f}s "
          f"(target < 15s)")
    rc, dt = run(MAKE + ["DEV=1", "mutf8_component"], timeout=T_TIMINGS)
    print(f"  mutf8 component test (warm): {dt:.2f}s (target < 5s) rc={rc}")
    if rc != EXIT_OK:
        failures.append(f"mutf8 component test (rc={rc})")
    if failures:
        print(f"  ! TIMINGS FAILED: {failures}")
        return EXIT_FAIL
    return EXIT_OK


USAGE = __doc__


def usage():
    print(USAGE)
    return EXIT_USAGE


def main(argv):
    if len(argv) < 2:
        return usage()
    cmd = argv[1]
    try:
        if cmd == "build":
            if len(argv) < 4 or argv[2] != "module":
                return usage()
            return cmd_build_module(argv[3])
        if cmd == "test":
            if len(argv) < 3:
                return usage()
            sub = argv[2]
            if sub == "component":
                if len(argv) < 4:
                    return usage()
                return cmd_test_component(argv[3])
            if sub == "module":
                if len(argv) < 4:
                    return usage()
                rest = argv[3:]
                dry = "--dry-run" in rest
                rest = [a for a in rest if a != "--dry-run"]
                if len(rest) != 1:
                    return usage()
                return cmd_test_module(rest[0], dry_run=dry)
            if sub == "affected":
                return cmd_test_affected(argv[3:])
            if sub == "regression":
                return cmd_test_regression()
            return usage()
        if cmd == "run-apk":
            if len(argv) < 3:
                return usage()
            return cmd_run_apk(argv[2], *argv[3:])
        if cmd == "timings":
            return cmd_timings()
        return usage()
    except KeyboardInterrupt:
        print("\n! interrupted")
        return 130
    except selection.SelectionError as e:
        print(f"! selection error: {e}")
        return EXIT_FAIL
    except Exception as e:  # never crash with a traceback mid-loop (#12 spirit)
        print(f"! unexpected error: {type(e).__name__}: {e}")
        return EXIT_FAIL


if __name__ == "__main__":
    os.chdir(ROOT)          # dev.py is always invoked from miniandroid/
    sys.exit(main(sys.argv))
