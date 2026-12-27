#!/usr/bin/env python3
"""Self-tests for scripts/batch_test_runner.py + scripts/disk_budget.py (issue #790).

NO C++ builds, NO network: everything runs against a MOCK harness — a temp
directory shaped like a repo root (miniandroid/Makefile with TEST_CORE /
TEST_HOSTILE / TEST_LAW, a fake `make` on PATH that can succeed / fail /
sleep-past-timeout, and fake test executables that exit 0/1/2, print long
output, or sleep).

Run either way:
  python3 scripts/tests/test_runner.py
  python3 -m unittest discover -s scripts/tests -p "test_runner.py"
"""
import json
import os
import shutil
import subprocess
import sys
import tempfile
import unittest
import importlib.util

HERE = os.path.dirname(os.path.abspath(__file__))
SCRIPTS = os.path.dirname(HERE)                       # <repo>/scripts
REAL_RUNNER = os.path.join(SCRIPTS, "batch_test_runner.py")
REAL_DISK = os.path.join(SCRIPTS, "disk_budget.py")

sys.path.insert(0, SCRIPTS)                           # for module-level imports
import batch_test_runner as btr                       # noqa: E402  (real module)

MOCK_TEST_NAMES = [
    "alpha_ok_test",            # TEST_CORE, exits 0
    "golf_ok_test",             # TEST_CORE, exits 0 (reuse/fingerprint target)
    "bravo_fail_test",          # TEST_HOSTILE, exits 1
    "m3_arsc_style_law_test",   # TEST_LAW, fixture-argument probe
    "charlie_buildfail_test",   # TEST_LAW, make fails
    "delta_longout_test",       # TEST_LAW, prints 2000 lines
    "echo_slowbuild_test",      # TEST_LAW, make sleeps (BUILD_TIMEOUT target)
    "foxtrot_runsleep_test",    # TEST_LAW, exe sleeps (RUN_TIMEOUT target)
]

MOCK_MAKEFILE = """\
# mock MiniAndroid Makefile — battery discovery contract only
TEST_CORE = alpha_ok_test golf_ok_test
TEST_HOSTILE = bravo_fail_test
TEST_LAW = m3_arsc_style_law_test charlie_buildfail_test \\
        delta_longout_test echo_slowbuild_test foxtrot_runsleep_test
"""

# The fake `make` (python). Dispatches on the target name; honors
# FAKE_MAKE_MODE=fail|sleep globally. Writes the test binary + .d files so the
# runner's cleanup/ownership and fingerprint-dep-closure code paths are real.
FAKE_MAKE = r'''#!/usr/bin/env python3
import os, sys, time

FAKE_EXE = """#!/bin/sh
n="$(basename "$0")"
case "$n" in
  m3_arsc_style_law_test|s106_drawables_law_test|c013_arsc_probe)
      if [ "$#" -ge 1 ]; then echo "fixture=$1"; exit 0; fi
      echo "usage: $0 <fixture>"; exit 2 ;;
  *sleep*)  echo "run-started-partial-line"; sleep 60 ;;
  *fail*)   echo "mock-assertion-failed"; exit 1 ;;
  *longout*) i=0; while [ $i -lt 2000 ]; do echo "line-$i-abcdefghij"; i=$((i+1)); done ;;
  *)        echo "generic-ok"; exit 0 ;;
esac
"""

def parse(argv):
    builddir, target = "build", None
    for a in argv:
        if a.startswith("BUILDDIR="):
            builddir = a.split("=", 1)[1]
        elif "/" in a:
            target = a
    return builddir, target

def main():
    argv = sys.argv[1:]
    if "-n" in argv:  # dry-run for the fingerprint's effective-flags probe
        builddir, target = parse(argv)
        name = (target or "tests/mock").rsplit("/", 1)[-1]
        print("g++ -std=c++17 -O2 -Isrc -o %s/tests/%s tests/%s.cpp "
              "core1.o core2.o -lfoo -lbar" % (builddir, name, name))
        return 0
    builddir, target = parse(argv)
    name = target.rsplit("/", 1)[-1] if target else "unknown"
    print("make: building %s in %s" % (name, builddir))
    print("g++ -c core1.cpp -o %s/objects/core1.o" % builddir)
    print("g++ -c core2.cpp -o %s/objects/core2.o" % builddir)
    sys.stdout.flush()
    mode = os.environ.get("FAKE_MAKE_MODE", "")
    if mode == "sleep" or "slowbuild" in name:
        print("linking %s (slow link)..." % name)
        sys.stdout.flush()
        time.sleep(float(os.environ.get("FAKE_MAKE_SLEEP_S", "60")))
    if mode == "fail" or "buildfail" in name:
        sys.stderr.write("make: *** [%s] Error 1\n" % target)
        sys.stderr.write("mock compile error detail line for %s\n" % name)
        return 1
    tests = os.path.join(os.getcwd(), builddir, "tests")
    objs = os.path.join(os.getcwd(), builddir, "objects")
    os.makedirs(tests, exist_ok=True)
    os.makedirs(objs, exist_ok=True)
    exe = os.path.join(tests, name)
    try:
        os.remove(exe)  # guarantee a FRESH inode for ownership checks
    except FileNotFoundError:
        pass
    with open(exe, "w") as f:
        f.write(FAKE_EXE)
    os.chmod(exe, 0o755)
    # M62 persistent test objects: the test .d is emitted beside the
    # OBJECT at <builddir>/tests/obj/<name>.d (the real Makefile's object
    # rule compiles with -MMD -MP and -o tests/obj/<name>.o).
    testobjdir = os.path.join(tests, "obj")
    os.makedirs(testobjdir, exist_ok=True)
    with open(os.path.join(testobjdir, name + ".d"), "w") as f:
        f.write("%s.o: tests/%s.cpp src/core1.h\n" % (name, name))
    for o in ("core1", "core2"):
        with open(os.path.join(objs, o + ".d"), "w") as f:
            f.write("%s.o: src/%s.cpp src/%s.h\n" % (o, o, o))
    print("Linking %s" % name)
    return 0

if __name__ == "__main__":
    sys.exit(main())
'''


def sh(cmd, **kw):
    return subprocess.run(cmd, capture_output=True, text=True, **kw)


class MockRepo:
    """Temp directory shaped like the repo root + fake make on PATH."""

    def __init__(self, git=False):
        self.tmp = tempfile.mkdtemp(prefix="i790_mock_")
        self.root = os.path.join(self.tmp, "repo")
        self.bin = os.path.join(self.tmp, "bin")
        os.makedirs(os.path.join(self.root, "miniandroid", "tests"))
        os.makedirs(os.path.join(self.root, "scripts"))
        os.makedirs(os.path.join(self.root, "docs", "project-intelligence"))
        os.makedirs(self.bin)
        with open(os.path.join(self.root, "miniandroid", "Makefile"), "w") as f:
            f.write(MOCK_MAKEFILE)
        for n in MOCK_TEST_NAMES:
            with open(os.path.join(self.root, "miniandroid", "tests", n + ".cpp"),
                      "w") as f:
                f.write("// mock test source %s\n" % n)
        shutil.copy2(REAL_RUNNER, os.path.join(self.root, "scripts",
                                               "batch_test_runner.py"))
        shutil.copy2(REAL_DISK, os.path.join(self.root, "scripts",
                                             "disk_budget.py"))
        mk = os.path.join(self.bin, "make")
        with open(mk, "w") as f:
            f.write(FAKE_MAKE)
        os.chmod(mk, 0o755)
        if git:
            r = sh(["git", "init", "-q"], cwd=self.root)
            assert r.returncode == 0, r.stderr
            sh(["git", "add", "-A"], cwd=self.root)
            r = sh(["git", "-c", "user.name=t", "-c", "user.email=t@t", "commit",
                    "-qm", "mock init"], cwd=self.root)
            assert r.returncode == 0, r.stderr
        # arbitrary cwd (NOT the repo) — proves cwd-independence everywhere
        self.elsewhere = os.path.join(self.tmp, "elsewhere")
        os.makedirs(self.elsewhere, exist_ok=True)

    # -- runner invocation ---------------------------------------------------
    def run(self, *args, env_extra=None, timeout=180, cwd=None):
        cmd = [sys.executable,
               os.path.join(self.root, "scripts", "batch_test_runner.py")]
        cmd += [str(x) for x in args]
        env = os.environ.copy()
        env["PATH"] = self.bin + os.pathsep + env.get("PATH", "")
        env.pop("DEV", None)
        env.pop("UBSAN", None)
        env.pop("FAKE_MAKE_MODE", None)
        env.pop("FAKE_MAKE_SLEEP_S", None)
        if env_extra:
            env.update(env_extra)
        return subprocess.run(cmd, cwd=cwd or self.elsewhere, env=env,
                              capture_output=True, text=True, timeout=timeout)

    def disk(self, *args, timeout=60):
        cmd = [sys.executable,
               os.path.join(self.root, "scripts", "disk_budget.py")] + list(args)
        env = os.environ.copy()
        env["PATH"] = self.bin + os.pathsep + env.get("PATH", "")
        return subprocess.run(cmd, cwd=self.elsewhere, env=env,
                              capture_output=True, text=True, timeout=timeout)

    # -- helpers -------------------------------------------------------------
    @property
    def ledger_path(self):
        return os.path.join(self.root, "docs", "project-intelligence",
                            "TEST_CAMPAIGN_LEDGER.json")

    @property
    def logdir(self):
        return os.path.join(self.root, "t282_work", "campaign_logs")

    @property
    def lifecycle_path(self):
        return os.path.join(self.root, "t282_work", "campaign_lifecycle.jsonl")

    def ledger(self):
        with open(self.ledger_path) as f:
            return json.load(f)

    def save_ledger(self, led):
        with open(self.ledger_path, "w") as f:
            json.dump(led, f, indent=1)

    def events(self):
        out = []
        with open(self.lifecycle_path) as f:
            for line in f:
                line = line.strip()
                if line:
                    out.append(json.loads(line))
        return out

    def exe_path(self, name, builddir="build"):
        return os.path.join(self.root, "miniandroid", builddir, "tests", name)

    def cleanup(self):
        shutil.rmtree(self.tmp, ignore_errors=True)


class MockRepoTest(unittest.TestCase):
    def setUp(self):
        self.repo = MockRepo(git=True)   # fingerprints need a git repo
        self.addCleanup(self.repo.cleanup)


# ─────────────────────────── tests ───────────────────────────────────────────

class TestRootDiscovery(MockRepoTest):

    def test_discovers_root_from_script_location_arbitrary_cwd(self):
        r = self.repo.run("--only", "alpha_ok_test")
        self.assertEqual(r.returncode, 0, r.stdout + r.stderr)
        led = self.repo.ledger()
        self.assertEqual(led["tests"]["alpha_ok_test"]["status"], "PASS")
        self.assertTrue(os.path.isfile(self.repo.ledger_path))

    def test_explicit_root_option_works_and_is_validated(self):
        # real script + --root <mock repo> + arbitrary cwd
        env = os.environ.copy()
        env["PATH"] = self.repo.bin + os.pathsep + env.get("PATH", "")
        r = subprocess.run(
            [sys.executable, REAL_RUNNER, "--root", self.repo.root,
             "--only", "alpha_ok_test"],
            cwd=self.repo.elsewhere, env=env, capture_output=True, text=True,
            timeout=180)
        self.assertEqual(r.returncode, 0, r.stdout + r.stderr)
        self.assertEqual(self.repo.ledger()["tests"]["alpha_ok_test"]["status"],
                         "PASS")
        # invalid root is refused with a clear message
        bogus = os.path.join(self.repo.tmp, "not_a_repo")
        os.makedirs(bogus, exist_ok=True)
        r = subprocess.run(
            [sys.executable, REAL_RUNNER, "--root", bogus],
            cwd=self.repo.elsewhere, env=env, capture_output=True, text=True,
            timeout=60)
        self.assertNotEqual(r.returncode, 0)
        self.assertIn("miniandroid/Makefile", r.stdout + r.stderr)


class TestJobs(unittest.TestCase):
    def setUp(self):
        self.repo = MockRepo()
        self.addCleanup(self.repo.cleanup)

    def test_jobs_2_rejected_with_explicit_message(self):
        r = self.repo.run("--jobs", "2", "--only", "alpha_ok_test")
        self.assertEqual(r.returncode, 2)
        msg = r.stdout + r.stderr
        self.assertIn("parallel", msg.lower())
        self.assertIn("not safe", msg.lower())
        # nothing ran:
        self.assertFalse(os.path.exists(self.repo.ledger_path))

    def test_jobs_1_accepted(self):
        r = self.repo.run("--jobs", "1", "--only", "alpha_ok_test")
        self.assertEqual(r.returncode, 0, r.stdout + r.stderr)
        self.assertEqual(self.repo.ledger()["tests"]["alpha_ok_test"]["status"],
                         "PASS")


class TestTimeouts(MockRepoTest):

    def test_build_timeout_durable_with_partial_output(self):
        r = self.repo.run("--only", "echo_slowbuild_test",
                          "--build-timeout", "2", "--heartbeat-interval", "1")
        self.assertEqual(r.returncode, 0, r.stdout + r.stderr)
        led = self.repo.ledger()
        rec = led["tests"]["echo_slowbuild_test"]
        self.assertEqual(rec["status"], "BUILD_TIMEOUT")
        self.assertIsNone(rec["exit"])
        self.assertTrue(rec["timed_out"])
        self.assertGreaterEqual(rec["build_seconds"], 1.9)
        # partial build output captured, complete in the raw log:
        with open(os.path.join(self.repo.logdir,
                               "echo_slowbuild_test.build.raw.log")) as f:
            raw_txt = f.read()
        self.assertIn("linking echo_slowbuild_test", raw_txt)  # pre-sleep line
        self.assertIn("make: building", raw_txt)
        # canonical log also exists and references everything
        with open(os.path.join(self.repo.logdir, "echo_slowbuild_test.log")) as f:
            canon = f.read()
        self.assertIn("status=BUILD_TIMEOUT", canon)
        self.assertIn("linking echo_slowbuild_test", canon)
        # heartbeats were emitted during the slow build
        hb = [e for e in self.repo.events()
              if e["event"] == "BUILD_HEARTBEAT"
              and e.get("test") == "echo_slowbuild_test"]
        self.assertGreaterEqual(len(hb), 1)
        self.assertEqual(hb[0]["v"], 1)
        self.assertIn("stage", hb[0])
        # binary never appeared → nothing to clean
        self.assertEqual(rec["cleanup"], "none")

    def test_run_timeout_recorded_as_run_timeout_with_partial_output(self):
        r = self.repo.run("--only", "foxtrot_runsleep_test",
                          "--timeout", "2", "--heartbeat-interval", "1")
        self.assertEqual(r.returncode, 0, r.stdout + r.stderr)
        led = self.repo.ledger()
        rec = led["tests"]["foxtrot_runsleep_test"]
        self.assertEqual(rec["status"], "RUN_TIMEOUT")   # not generic TIMEOUT
        self.assertIsNone(rec["exit"])
        self.assertTrue(rec["timed_out"])
        with open(os.path.join(self.repo.logdir,
                               "foxtrot_runsleep_test.run.raw.log")) as f:
            raw = f.read()
        self.assertIn("run-started-partial-line", raw)    # partial output kept
        hb = [e for e in self.repo.events()
              if e["event"] == "RUN_HEARTBEAT"
              and e.get("test") == "foxtrot_runsleep_test"]
        self.assertGreaterEqual(len(hb), 1)
        # the binary WAS created by this run → safely deleted after the log
        self.assertFalse(os.path.exists(self.repo.exe_path("foxtrot_runsleep_test")))
        self.assertEqual(rec["cleanup"], "deleted")

    def test_build_fail_keeps_full_log_and_distinguishes_from_timeout(self):
        r = self.repo.run("--only", "charlie_buildfail_test")
        self.assertEqual(r.returncode, 0, r.stdout + r.stderr)
        rec = self.repo.ledger()["tests"]["charlie_buildfail_test"]
        self.assertEqual(rec["status"], "BUILD_FAIL")
        self.assertEqual(rec["exit"], 1)
        with open(os.path.join(self.repo.logdir,
                               "charlie_buildfail_test.build.raw.log")) as f:
            raw = f.read()
        self.assertIn("mock compile error detail line", raw)
        self.assertIn("*** [", raw)


class TestLifecycleSchema(MockRepoTest):

    def test_event_schema_and_ordering_and_cleanup(self):
        r = self.repo.run("--only", "alpha_ok_test")
        self.assertEqual(r.returncode, 0, r.stdout + r.stderr)
        evs = self.repo.events()
        self.assertTrue(evs)
        run_ids = {e["run_id"] for e in evs}
        self.assertEqual(len(run_ids), 1)
        for e in evs:
            self.assertEqual(e["v"], 1)
            self.assertIn(e["event"], btr.Lifecycle.EVENTS)
            self.assertIn("ts", e)
        idx = {}
        for e in evs:
            if e.get("test") == "alpha_ok_test" and e["event"] not in idx:
                idx[e["event"]] = evs.index(e)
        self.assertIn("DISCOVERED", idx)
        self.assertLess(idx["BUILD_START"], idx["BUILD_DONE"])
        self.assertLess(idx["BUILD_DONE"], idx["RUN_START"])
        self.assertLess(idx["RUN_START"], idx["RUN_DONE"])
        self.assertLess(idx["RUN_DONE"], idx["CLEANUP_DONE"])
        cleanup = [e for e in evs if e["event"] == "CLEANUP_DONE"][0]
        self.assertEqual(cleanup["action"], "deleted")
        # created binary deleted AFTER the durable log exists
        self.assertFalse(os.path.exists(self.repo.exe_path("alpha_ok_test")))
        self.assertTrue(os.path.getsize(
            os.path.join(self.repo.logdir, "alpha_ok_test.log")) > 0)


class TestFingerprintReuse(MockRepoTest):

    def test_pass_reused_when_fingerprint_matches(self):
        r1 = self.repo.run("--only", "golf_ok_test")
        self.assertEqual(r1.returncode, 0, r1.stdout + r1.stderr)
        rec1 = self.repo.ledger()["tests"]["golf_ok_test"]
        self.assertEqual(rec1["status"], "PASS")
        self.assertTrue(rec1["fingerprint"])
        r2 = self.repo.run("--only", "golf_ok_test")
        self.assertEqual(r2.returncode, 0, r2.stdout + r2.stderr)
        led2 = self.repo.ledger()
        self.assertEqual(led2["summary"]["processed"], 0)
        self.assertEqual(led2["summary"]["reused"], 1)
        self.assertEqual(led2["tests"]["golf_ok_test"]["attempt"], 1)

    def test_tampered_fingerprint_invalidates_and_reruns(self):
        self.repo.run("--only", "golf_ok_test")
        led = self.repo.ledger()
        led["tests"]["golf_ok_test"]["fingerprint"] = "0" * 64
        self.repo.save_ledger(led)
        r = self.repo.run("--only", "golf_ok_test")
        self.assertEqual(r.returncode, 0, r.stdout + r.stderr)
        self.assertIn("INVALIDATED", r.stdout)
        led2 = self.repo.ledger()
        rec = led2["tests"]["golf_ok_test"]
        self.assertEqual(rec["status"], "PASS")           # re-ran and passed
        self.assertEqual(rec["attempt"], 2)
        self.assertEqual(rec["history"][0]["status"], "PASS")
        self.assertEqual(len(led2["invalidations"]), 1)
        self.assertIn("fingerprint", led2["invalidations"][0]["reason"])

    def test_source_change_invalidates_and_reruns(self):
        self.repo.run("--only", "golf_ok_test")
        src = os.path.join(self.repo.root, "miniandroid", "tests",
                           "golf_ok_test.cpp")
        with open(src, "a") as f:
            f.write("// source mutation for fingerprint test\n")
        r = self.repo.run("--only", "golf_ok_test")
        self.assertEqual(r.returncode, 0, r.stdout + r.stderr)
        led = self.repo.ledger()
        self.assertEqual(led["summary"]["processed"], 1)
        self.assertEqual(led["tests"]["golf_ok_test"]["attempt"], 2)
        self.assertEqual(len(led["invalidations"]), 1)

    def test_undeterminable_fingerprint_never_reuses(self):
        self.repo.run("--only", "golf_ok_test")
        # break git → fingerprint components undeterminable → INVALIDATED
        shutil.rmtree(os.path.join(self.repo.root, ".git"))
        r = self.repo.run("--only", "golf_ok_test")
        self.assertEqual(r.returncode, 0, r.stdout + r.stderr)
        led = self.repo.ledger()
        self.assertEqual(led["summary"]["processed"], 1)
        self.assertIn("fingerprint-undeterminable",
                      led["invalidations"][0]["reason"])
        rec = led["tests"]["golf_ok_test"]
        self.assertIn("git-head", rec.get("fingerprint_missing", []))

    def test_prior_pass_not_invalidated_by_later_test_builds(self):
        # regression (i790 retry): the dep closure must be PER-TEST. A
        # builddir-wide closure let every later test's build (its own new .d /
        # objects appearing in the tree) invalidate every earlier PASS row —
        # a resumed 122-test campaign would have re-run everything.
        r1 = self.repo.run("--only", "alpha_ok_test,golf_ok_test")
        self.assertEqual(r1.returncode, 0, r1.stdout + r1.stderr)
        led1 = self.repo.ledger()
        self.assertEqual(led1["summary"]["processed"], 2)
        r2 = self.repo.run("--only", "alpha_ok_test,golf_ok_test")
        self.assertEqual(r2.returncode, 0, r2.stdout + r2.stderr)
        led2 = self.repo.ledger()
        self.assertEqual(led2["summary"]["reused"], 2,
                         led2.get("invalidations"))
        self.assertEqual(led2["summary"]["processed"], 0)
        self.assertEqual(led2["invalidations"], [])
        # and the reverse order keeps both stable too
        r3 = self.repo.run("--only", "golf_ok_test,alpha_ok_test")
        led3 = self.repo.ledger()
        self.assertEqual(led3["summary"]["reused"], 2)
        self.assertEqual(led3["invalidations"], [])

    def test_dependency_content_change_invalidates(self):
        # the fake make's .d lists src/core1.h as a dependency of every test;
        # the header is UNTRACKED (not in the mock git commit), so only the
        # per-test dep closure can see it appear/change.
        self.repo.run("--only", "alpha_ok_test")
        led1 = self.repo.ledger()
        self.assertEqual(led1["tests"]["alpha_ok_test"]["status"], "PASS")
        rec1 = led1["tests"]["alpha_ok_test"]
        # the closure recorded the header as MISSING at build time
        self.assertTrue(rec1["fingerprint"])
        hdr = os.path.join(self.repo.root, "miniandroid", "src", "core1.h")
        os.makedirs(os.path.dirname(hdr), exist_ok=True)
        with open(hdr, "w") as f:
            f.write("// header appears after the first run\n")
        r = self.repo.run("--only", "alpha_ok_test")
        self.assertEqual(r.returncode, 0, r.stdout + r.stderr)
        led2 = self.repo.ledger()
        self.assertEqual(led2["summary"]["processed"], 1)
        self.assertEqual(len(led2["invalidations"]), 1,
                         led2["invalidations"])
        self.assertEqual(led2["tests"]["alpha_ok_test"]["status"], "PASS")
        # …and mutating its content invalidates again
        with open(hdr, "a") as f:
            f.write("// mutated\n")
        self.repo.run("--only", "alpha_ok_test")
        led3 = self.repo.ledger()
        self.assertEqual(len(led3["invalidations"]), 2)


class TestNeedsFixture(MockRepoTest):

    def test_needs_fixture_never_pass_and_retried_when_fixture_appears(self):
        # run 1: no fixture → NEEDS_FIXTURE, never PASS
        r1 = self.repo.run("--only", "m3_arsc_style_law_test")
        self.assertEqual(r1.returncode, 0, r1.stdout + r1.stderr)
        led = self.repo.ledger()
        rec = led["tests"]["m3_arsc_style_law_test"]
        self.assertEqual(rec["status"], "NEEDS_FIXTURE")
        self.assertIsNone(led["summary"]["counts"].get("PASS"))
        # run 2: still no fixture → NOT reused as success, NOT retried
        self.repo.run("--only", "m3_arsc_style_law_test")
        led2 = self.repo.ledger()
        self.assertEqual(led2["summary"]["processed"], 0)
        self.assertEqual(led2["tests"]["m3_arsc_style_law_test"]["status"],
                         "NEEDS_FIXTURE")
        self.assertEqual(led2["summary"]["counts"]["NEEDS_FIXTURE"], 1)
        # run 3: fixture appears → re-evaluated, run WITH the fixture → PASS
        fx = os.path.join(self.repo.root, "t282_work", "fixtures",
                          "m3_arsc_style_law_test")
        os.makedirs(fx, exist_ok=True)
        with open(os.path.join(fx, "fixture.apk"), "wb") as f:
            f.write(b"MOCK-FIXTURE-CONTENT")
        r3 = self.repo.run("--only", "m3_arsc_style_law_test")
        self.assertEqual(r3.returncode, 0, r3.stdout + r3.stderr)
        led3 = self.repo.ledger()
        rec3 = led3["tests"]["m3_arsc_style_law_test"]
        self.assertEqual(rec3["status"], "PASS")
        self.assertEqual(led3["summary"]["processed"], 1)
        self.assertTrue(rec3["fixture"].endswith("fixture.apk"))
        with open(os.path.join(self.repo.logdir, "m3_arsc_style_law_test.log")) as f:
            self.assertIn("fixture=", f.read())  # argv actually received it
        # run 4: PASS with matching fingerprint (incl. fixture hash) → reused
        self.repo.run("--only", "m3_arsc_style_law_test")
        led4 = self.repo.ledger()
        self.assertEqual(led4["summary"]["reused"], 1)
        self.assertEqual(led4["summary"]["processed"], 0)


    def test_fixture_cli_override(self):
        fx = os.path.join(self.repo.tmp, "custom_fixture.arsc")
        with open(fx, "wb") as f:
            f.write(b"CUSTOM-FIXTURE")
        r = self.repo.run("--only", "m3_arsc_style_law_test",
                          "--fixture", f"m3_arsc_style_law_test={fx}")
        self.assertEqual(r.returncode, 0, r.stdout + r.stderr)
        rec = self.repo.ledger()["tests"]["m3_arsc_style_law_test"]
        self.assertEqual(rec["status"], "PASS")
        self.assertTrue(rec["fixture"].endswith("custom_fixture.arsc"))
        # a --fixture path that does not exist stays NEEDS_FIXTURE
        r2 = self.repo.run("--only", "m3_arsc_style_law_test",
                           "--fixture", "m3_arsc_style_law_test=/nonexistent/x.apk")
        self.assertEqual(r2.returncode, 0, r2.stdout + r2.stderr)
        rec2 = self.repo.ledger()["tests"]["m3_arsc_style_law_test"]
        self.assertEqual(rec2["status"], "NEEDS_FIXTURE")


class TestCleanupSafety(MockRepoTest):

    def test_preexisting_binary_never_deleted(self):
        exe = self.repo.exe_path("golf_ok_test")
        os.makedirs(os.path.dirname(exe), exist_ok=True)
        with open(exe, "w") as f:
            f.write("#!/bin/sh\necho preexisting\n")
        os.chmod(exe, 0o755)
        r = self.repo.run("--only", "golf_ok_test")
        self.assertEqual(r.returncode, 0, r.stdout + r.stderr)
        rec = self.repo.ledger()["tests"]["golf_ok_test"]
        self.assertEqual(rec["status"], "PASS")
        self.assertEqual(rec["cleanup"], "kept-preexisting")
        self.assertTrue(os.path.exists(exe))  # NOT deleted
        cleanup = [e for e in self.repo.events()
                   if e["event"] == "CLEANUP_DONE"
                   and e.get("test") == "golf_ok_test"][0]
        self.assertEqual(cleanup["action"], "kept-preexisting")

    def test_created_binary_deleted_only_after_durable_log(self):
        r = self.repo.run("--only", "alpha_ok_test")
        self.assertEqual(r.returncode, 0, r.stdout + r.stderr)
        self.assertFalse(os.path.exists(self.repo.exe_path("alpha_ok_test")))
        logp = os.path.join(self.repo.logdir, "alpha_ok_test.log")
        self.assertTrue(os.path.getsize(logp) > 0)
        # logs/ledgers are never touched by cleanup:
        self.assertTrue(os.path.isfile(self.repo.ledger_path))
        self.assertTrue(os.path.isfile(
            os.path.join(self.repo.logdir, "alpha_ok_test.build.raw.log")))
        self.assertTrue(os.path.isfile(
            os.path.join(self.repo.logdir, "alpha_ok_test.run.raw.log")))


class TestLocks(MockRepoTest):

    def _write_lock(self, payload):
        lockdir = os.path.join(self.repo.root, "t282_work")
        os.makedirs(lockdir, exist_ok=True)
        with open(os.path.join(lockdir, "lock"), "w") as f:
            json.dump(payload, f)

    def test_stale_lock_dead_pid_offered_then_recovered(self):
        p = subprocess.Popen(["true"])
        p.wait()
        dead = p.pid
        self._write_lock({"runner": "batch_test_runner.py", "pid": dead,
                          "pgid": dead, "starttime": "1", "run_id": "deadbeef",
                          "ts": "2026-01-01T00:00:00"})
        r = self.repo.run("--only", "alpha_ok_test")
        self.assertEqual(r.returncode, 4)
        self.assertIn("--recover-lock", r.stdout + r.stderr)
        # no campaign ran:
        self.assertFalse(os.path.exists(self.repo.ledger_path))
        # with --recover-lock the stale lock is removed and the run proceeds
        r2 = self.repo.run("--recover-lock", "--only", "alpha_ok_test")
        self.assertEqual(r2.returncode, 0, r2.stdout + r2.stderr)
        self.assertEqual(self.repo.ledger()["tests"]["alpha_ok_test"]["status"],
                         "PASS")
        # lock released at the end
        self.assertFalse(os.path.exists(
            os.path.join(self.repo.root, "t282_work", "lock")))

    def test_recycled_pid_treated_as_stale(self):
        sleeper = subprocess.Popen(
            [sys.executable, "-c", "import time; time.sleep(60)"])
        try:
            self._write_lock({"runner": "batch_test_runner.py",
                              "pid": sleeper.pid, "pgid": sleeper.pid,
                              "starttime": "999999",  # wrong starttime
                              "run_id": "oldrun", "ts": "2026-01-01T00:00:00"})
            r = self.repo.run("--only", "alpha_ok_test")
            self.assertEqual(r.returncode, 4)
            self.assertIn("recycled", r.stdout + r.stderr)
        finally:
            sleeper.kill()
            sleeper.wait()

    def test_live_runner_lock_refused(self):
        hold = os.path.join(self.repo.tmp, "batch_test_runner_hold.py")
        with open(hold, "w") as f:
            f.write("import time; time.sleep(60)\n")
        sleeper = subprocess.Popen([sys.executable, hold])
        try:
            self._write_lock({"runner": "batch_test_runner.py",
                              "pid": sleeper.pid, "pgid": sleeper.pid,
                              "starttime": btr.proc_starttime(sleeper.pid),
                              "run_id": "liverun", "ts": "2026-01-01T00:00:00"})
            r = self.repo.run("--only", "alpha_ok_test")
            self.assertEqual(r.returncode, 3)
            msg = r.stdout + r.stderr
            self.assertIn("active", msg.lower())
            # --recover-lock must NOT bypass a live runner
            r2 = self.repo.run("--recover-lock", "--only", "alpha_ok_test")
            self.assertEqual(r2.returncode, 3)
            # lock untouched, nothing ran
            self.assertTrue(os.path.exists(
                os.path.join(self.repo.root, "t282_work", "lock")))
            self.assertFalse(os.path.exists(self.repo.ledger_path))
        finally:
            sleeper.kill()
            sleeper.wait()

    def test_live_foreign_pid_refused_with_instructions(self):
        sleeper = subprocess.Popen(["sleep", "60"])
        try:
            self._write_lock({"runner": "batch_test_runner.py",
                              "pid": sleeper.pid, "pgid": sleeper.pid,
                              "starttime": btr.proc_starttime(sleeper.pid),
                              "run_id": "weird", "ts": "2026-01-01T00:00:00"})
            r = self.repo.run("--only", "alpha_ok_test")
            self.assertEqual(r.returncode, 3)
            msg = r.stdout + r.stderr
            self.assertIn("NOT the batch test runner", msg)
            self.assertIn("/proc/", msg)
        finally:
            sleeper.kill()
            sleeper.wait()


class TestBuilddir(unittest.TestCase):
    def setUp(self):
        self.repo = MockRepo()
        self.addCleanup(self.repo.cleanup)

    def test_builddir_override_honored(self):
        r = self.repo.run("--only", "alpha_ok_test", "--builddir", "build_dev")
        self.assertEqual(r.returncode, 0, r.stdout + r.stderr)
        self.assertEqual(self.repo.ledger()["tests"]["alpha_ok_test"]["status"],
                         "PASS")
        # artifacts (minus the deleted binary) live in the build_dev tree:
        self.assertTrue(os.path.isdir(
            os.path.join(self.repo.root, "miniandroid", "build_dev", "tests")))
        self.assertTrue(os.path.isfile(os.path.join(
            self.repo.root, "miniandroid", "build_dev", "tests", "obj",
            "alpha_ok_test.d")))
        self.assertFalse(os.path.exists(self.repo.exe_path("alpha_ok_test",
                                                           "build_dev")))
        # default tree untouched:
        self.assertFalse(os.path.exists(
            os.path.join(self.repo.root, "miniandroid", "build")))

    def test_dev_env_profile_maps_to_build_dev(self):
        r = self.repo.run("--only", "golf_ok_test", env_extra={"DEV": "1"})
        self.assertEqual(r.returncode, 0, r.stdout + r.stderr)
        led = self.repo.ledger()
        self.assertEqual(led["summary"]["builddir"], "build_dev")
        self.assertTrue(os.path.isdir(
            os.path.join(self.repo.root, "miniandroid", "build_dev", "tests")))
        rec = led["tests"]["golf_ok_test"]
        # the fake make reports the builddir it was told to build into:
        with open(os.path.join(self.repo.logdir,
                               "golf_ok_test.build.raw.log")) as f:
            self.assertIn("in build_dev", f.read())

    def test_default_profile_is_build(self):
        r = self.repo.run("--only", "alpha_ok_test")
        self.assertEqual(r.returncode, 0, r.stdout + r.stderr)
        self.assertTrue(os.path.isdir(
            os.path.join(self.repo.root, "miniandroid", "build", "tests")))


class TestStreamingFullLogs(MockRepoTest):

    def test_full_log_written_console_streams_live(self):
        r = self.repo.run("--only", "delta_longout_test")
        self.assertEqual(r.returncode, 0, r.stdout + r.stderr)
        rec = self.repo.ledger()["tests"]["delta_longout_test"]
        self.assertEqual(rec["status"], "PASS")
        # canonical log: COMPLETE (old code truncated stdout to 8000 chars)
        with open(os.path.join(self.repo.logdir, "delta_longout_test.log")) as f:
            canon = f.read()
        self.assertIn("line-0-abcdefghij", canon)
        self.assertIn("line-1999-abcdefghij", canon)
        self.assertGreater(len(canon), 22000)
        # raw run log: complete too
        with open(os.path.join(self.repo.logdir,
                               "delta_longout_test.run.raw.log")) as f:
            raw = f.read()
        self.assertIn("line-1999-abcdefghij", raw)
        self.assertGreater(len(raw), 22000)
        # ledger tail is a SHORT summary only
        self.assertTrue(rec["tail"] == "" or len(rec["tail"]) <= 600)
        # live console streaming carried the output while it was produced
        self.assertIn("line-0-abcdefghij", r.stdout)
        self.assertIn("line-1999-abcdefghij", r.stdout)
        # build log complete as well (old code truncated to 4000-char tails)
        with open(os.path.join(self.repo.logdir,
                               "delta_longout_test.build.raw.log")) as f:
            braw = f.read()
        self.assertIn("Linking delta_longout_test", braw)
        self.assertIn("g++ -c core1.cpp", braw)


class TestStatuses(MockRepoTest):

    def test_skip_and_not_run(self):
        r = self.repo.run("--only", "alpha_ok_test,bravo_fail_test",
                          "--skip", "alpha_ok_test")
        self.assertEqual(r.returncode, 0, r.stdout + r.stderr)
        led = self.repo.ledger()
        self.assertEqual(led["tests"]["alpha_ok_test"]["status"], "SKIPPED")
        # bravo attempted (FAIL), everything else discovered-not-run:
        self.assertEqual(led["tests"]["bravo_fail_test"]["status"], "FAIL")
        self.assertEqual(led["tests"]["golf_ok_test"]["status"], "NOT_RUN")
        self.assertEqual(led["tests"]["m3_arsc_style_law_test"]["status"],
                         "NOT_RUN")
        counts = led["summary"]["counts"]
        self.assertEqual(counts["SKIPPED"], 1)
        self.assertEqual(counts["NOT_RUN"], 6)
        # a later invocation retries SKIPPED and NOT_RUN tests
        r2 = self.repo.run("--only", "alpha_ok_test,golf_ok_test")
        led2 = self.repo.ledger()
        self.assertEqual(led2["tests"]["alpha_ok_test"]["status"], "PASS")
        self.assertEqual(led2["tests"]["golf_ok_test"]["status"], "PASS")

    def test_retry_failed_policy(self):
        self.repo.run("--only", "bravo_fail_test")
        led = self.repo.ledger()
        self.assertEqual(led["tests"]["bravo_fail_test"]["status"], "FAIL")
        self.assertEqual(led["tests"]["bravo_fail_test"]["attempt"], 1)
        # no --retry-failed → not re-attempted
        self.repo.run("--only", "bravo_fail_test")
        self.assertEqual(self.repo.ledger()["summary"]["processed"], 0)
        # --retry-failed → one more attempt
        self.repo.run("--retry-failed", "--only", "bravo_fail_test")
        led3 = self.repo.ledger()
        self.assertEqual(led3["summary"]["processed"], 1)
        self.assertEqual(led3["tests"]["bravo_fail_test"]["attempt"], 2)
        self.assertEqual(led3["tests"]["bravo_fail_test"]["status"], "FAIL")
        # attempt cap: never a third
        self.repo.run("--retry-failed", "--only", "bravo_fail_test")
        self.assertEqual(self.repo.ledger()["summary"]["processed"], 0)


class TestDiskBudget(unittest.TestCase):
    def setUp(self):
        self.repo = MockRepo(git=True)
        self.addCleanup(self.repo.cleanup)
        # populate evidence + scratch + build artifacts
        paths = {
            "miniandroid/evidence/m60/PROOF.md": "evidence",
            "docs/project-intelligence/foo.ledger.json": "{}",
            "t282_work/campaign_logs/alpha_ok_test.log": "log",
            "t282_work/battery_ledger_m58.json": "{}",
            "t282_work/battery_ledger_m58/inner.json": "{}",
            "t282_work/disk_budget.log": "{}\n",
            "t282_work/campaign_lifecycle.jsonl": "{}\n",
            "t282_work/scratch.tmp": "scratch",
            "miniandroid/build_dev/tests/x.o": "obj",
            "miniandroid/build/tests/y.o": "obj",
            "miniandroid/tests/keep_me.cpp": "src",
        }
        for rel, content in paths.items():
            p = os.path.join(self.repo.root, rel)
            os.makedirs(os.path.dirname(p), exist_ok=True)
            with open(p, "w") as f:
                f.write(content)

    def _load_disk(self):
        spec = importlib.util.spec_from_file_location(
            "disk_budget_under_test",
            os.path.join(self.repo.root, "scripts", "disk_budget.py"))
        mod = importlib.util.module_from_spec(spec)
        spec.loader.exec_module(mod)
        return mod

    def test_evidence_never_regenerable(self):
        db = self._load_disk()
        self.assertEqual(db.ROOT, self.repo.root)  # root discovered from location
        tracked = db.tracked_set()
        protected = [
            "miniandroid/evidence/m60/PROOF.md",
            "docs/project-intelligence/foo.ledger.json",
            "t282_work/campaign_logs/alpha_ok_test.log",
            "t282_work/battery_ledger_m58.json",
            "t282_work/battery_ledger_m58/inner.json",
            "t282_work/disk_budget.log",
            "t282_work/campaign_lifecycle.jsonl",
        ]
        for rel in protected:
            self.assertEqual(
                db.classify(os.path.join(self.repo.root, rel), tracked),
                "PROTECTED", rel)
        self.assertEqual(
            db.classify(os.path.join(self.repo.root, "t282_work/scratch.tmp"),
                        tracked), "REGENERABLE")
        self.assertEqual(
            db.classify(os.path.join(self.repo.root,
                                     "miniandroid/build_dev/tests/x.o"),
                        tracked), "REGENERABLE")

    def test_clean_refuses_on_runner_file_lock_and_legacy_dir_lock(self):
        # current runner lock = REGULAR FILE (#46: old code checked isdir only)
        lock = os.path.join(self.repo.root, "t282_work", "lock")
        with open(lock, "w") as f:
            f.write('{"pid": 1}')
        r = self.repo.disk("clean", "--apply", "--scope", "all")
        self.assertEqual(r.returncode, 3)
        self.assertIn("regular file", r.stdout + r.stderr)
        # legacy lock = directory also refuses
        os.remove(lock)
        os.makedirs(lock)
        r2 = self.repo.disk("clean", "--apply", "--scope", "all")
        self.assertEqual(r2.returncode, 3)
        self.assertIn("directory", r2.stdout + r2.stderr)

    def test_clean_applies_only_to_regenerable_and_logs_actions(self):
        r = self.repo.disk("clean", "--apply", "--scope", "all")
        self.assertEqual(r.returncode, 0, r.stdout + r.stderr)
        self.assertFalse(os.path.exists(
            os.path.join(self.repo.root, "t282_work/scratch.tmp")))
        self.assertFalse(os.path.exists(
            os.path.join(self.repo.root, "miniandroid/build_dev/tests/x.o")))
        for keep in [
            "miniandroid/evidence/m60/PROOF.md",
            "docs/project-intelligence/foo.ledger.json",
            "t282_work/campaign_logs/alpha_ok_test.log",
            "t282_work/battery_ledger_m58.json",
            "t282_work/battery_ledger_m58/inner.json",
            "t282_work/disk_budget.log",
            "t282_work/campaign_lifecycle.jsonl",
        ]:
            self.assertTrue(os.path.exists(os.path.join(self.repo.root, keep)),
                            keep)
        with open(os.path.join(self.repo.root, "t282_work/disk_budget.log")) as f:
            actions = [json.loads(x) for x in f if x.strip()]
        self.assertTrue(any(a.get("action") == "delete"
                            and a["path"].endswith("scratch.tmp")
                            for a in actions))

    def test_dry_run_deletes_nothing(self):
        r = self.repo.disk("clean", "--dry-run", "--scope", "all")
        self.assertEqual(r.returncode, 0, r.stdout + r.stderr)
        self.assertIn("dry-run", r.stdout)
        self.assertTrue(os.path.exists(
            os.path.join(self.repo.root, "t282_work/scratch.tmp")))

    def test_root_option(self):
        r = self.repo.disk("--root", self.repo.root, "status")
        self.assertEqual(r.returncode, 0, r.stdout + r.stderr)
        self.assertIn(self.repo.root, r.stdout)
        bogus = os.path.join(self.repo.tmp, "not_a_repo")
        os.makedirs(bogus, exist_ok=True)
        r2 = self.repo.disk("--root", bogus, "status")
        self.assertNotEqual(r2.returncode, 0)
        self.assertIn("miniandroid/Makefile", r2.stdout + r2.stderr)

    def test_check_subcommand_works(self):
        # regression: the pre-#790 code crashed with AttributeError
        # (a.needed vs the --needed-gb dest)
        r = self.repo.disk("check", "--needed-gb", "0.0001")
        self.assertIn(r.returncode, (0, 2))
        self.assertIn("free", r.stdout)
        self.assertIn("needed 0.00G", r.stdout)


class TestPyCompile(unittest.TestCase):
    def test_both_scripts_compile(self):
        for f in (REAL_RUNNER, REAL_DISK):
            with self.subTest(script=f):
                r = sh([sys.executable, "-m", "py_compile", f])
                self.assertEqual(r.returncode, 0, r.stderr)


if __name__ == "__main__":
    unittest.main(verbosity=2)
