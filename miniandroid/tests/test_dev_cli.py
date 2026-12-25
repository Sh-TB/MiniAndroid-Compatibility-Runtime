"""I790 M60 (#790) — targeted tests for the focused-driver link-mode option.

Covers the M60 acceptance surface:
  * --link-mode parsing: default static; `--link-mode M` and `--link-mode=M`;
    invalid mode / missing value -> EXIT_USAGE;
  * default/static dry-run byte-stability (the existing command is unchanged);
  * mode routing: the SAME selector result (selected tests + reasons) in both
    modes — the link mode changes the test-link TOPOLOGY only, never the
    selection (no second selection policy);
  * support-so routing: prepare/build/run lines point at the shared-Runtime
    lane (make support-so, SUPPORT_SO_TESTS=..., ./build_support_so/tests/)
    and never at build_dev/;
  * run() log_file streaming (the support-so per-test durable logs);
  * Make integration (make -n, state-free): support-so-build-tests links ONLY
    the named tests against -lminiandroid_runtime with the $ORIGIN/.. rpath,
    executes NOTHING (build-only), builds no test exes with an empty list,
    and the ordinary static pattern rule still links the FULL static closure
    (QuickJS objects + system libs, no -lminiandroid_runtime).
"""
from __future__ import annotations

import io
import os
import subprocess
import sys
import tempfile
import unittest
from contextlib import redirect_stdout

sys.path.insert(0, os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
import dev          # noqa: E402  (miniandroid/dev.py)
import selection    # noqa: E402  (miniandroid/selection.py)

ROOT = dev.ROOT
JDK_TU = "src/dex/dalvik_bridge_domain_jdk.cpp"    # the representative input
EXPECTED_TRIO = ("s239_wave_stack_audit_test",
                 "s652_arrayadapter_addall_store_law_test",
                 "t9_list_indexed_add_test")


def _main_capture(argv):
    """Run dev.main(argv) capturing stdout; returns (rc, output)."""
    buf = io.StringIO()
    with redirect_stdout(buf):
        rc = dev.main(argv)
    return rc, buf.getvalue()


def _dry_run(extra):
    return _main_capture(["dev.py", "test", "affected", "--dry-run", *extra,
                          JDK_TU])


def _selection_block(text):
    """The 'Selected tests (N):' block — the selection contract itself."""
    lines = text.splitlines()
    start = None
    for i, ln in enumerate(lines):
        if ln.startswith("Selected tests ("):
            start = i
            break
    if start is None:
        raise AssertionError("no 'Selected tests (' block in output")
    end = start + 1
    while end < len(lines) and lines[end].strip() != "":
        end += 1
    return "\n".join(lines[start:end])


class TestLinkModeParsing(unittest.TestCase):
    def test_default_is_static_and_byte_stable(self):
        rc_def, out_def = _dry_run([])
        rc_exp, out_exp = _dry_run(["--link-mode", "static"])
        self.assertEqual(rc_def, 0)
        self.assertEqual(rc_exp, 0)
        self.assertEqual(out_def, out_exp,
                         "default must equal explicit --link-mode static")
        # static routing: build_dev pattern + full-closure note
        self.assertIn("make DEV=1 build_dev/tests/", out_def)
        self.assertIn("./build_dev/tests/", out_def)
        self.assertNotIn("support-so", out_def)

    def test_equals_spelling_matches_space_spelling(self):
        rc_a, out_a = _dry_run(["--link-mode", "support-so"])
        rc_b, out_b = _dry_run(["--link-mode=support-so"])
        self.assertEqual(rc_a, 0)
        self.assertEqual(rc_b, 0)
        self.assertEqual(out_a, out_b)

    def test_invalid_mode_is_usage_error(self):
        rc, out = _main_capture(["dev.py", "test", "affected",
                                 "--link-mode", "bogus", JDK_TU])
        self.assertEqual(rc, dev.EXIT_USAGE)
        self.assertIn("unknown link mode 'bogus'", out)
        self.assertIn("static, support-so", out)

    def test_missing_value_is_usage_error(self):
        rc, out = _main_capture(["dev.py", "test", "affected", "--link-mode"])
        self.assertEqual(rc, dev.EXIT_USAGE)
        self.assertIn("requires a value", out)

    def test_unknown_flag_still_usage_error(self):
        rc, out = _main_capture(["dev.py", "test", "affected", "--nope", JDK_TU])
        self.assertEqual(rc, dev.EXIT_USAGE)
        self.assertIn("unknown flag '--nope'", out)


class TestModeRouting(unittest.TestCase):
    def test_selection_identical_across_modes(self):
        """One selector, one policy: tests + reasons byte-identical."""
        _, out_static = _dry_run(["--link-mode", "static"])
        _, out_so = _dry_run(["--link-mode", "support-so"])
        self.assertEqual(_selection_block(out_static),
                         _selection_block(out_so))
        # the .d index line (environmental) is also shared
        idx_s = [l for l in out_static.splitlines()
                 if l.startswith(".d reverse-dependency index")]
        idx_o = [l for l in out_so.splitlines()
                 if l.startswith(".d reverse-dependency index")]
        self.assertEqual(idx_s, idx_o)

    def test_expected_trio_selected(self):
        _, out = _dry_run(["--link-mode", "support-so"])
        for name in EXPECTED_TRIO:
            self.assertIn(name, out)
        self.assertIn("Selected tests (3):", out)

    def test_support_so_dry_run_routes_to_shared_lane(self):
        rc, out = _dry_run(["--link-mode", "support-so"])
        self.assertEqual(rc, 0)
        self.assertIn("Would prepare: make support-so -j2", out)
        for name in EXPECTED_TRIO:
            self.assertIn(f"make SUPPORT_SO_TESTS={name} "
                          "support-so-build-tests -j2", out)
            self.assertIn(f"./build_support_so/tests/{name}", out)
        self.assertIn("LD_LIBRARY_PATH unset", out)
        self.assertNotIn("build_dev/tests/", out)     # never the static lane
        self.assertNotIn("make DEV=1", out)

    def test_support_so_shows_runtime_tus_not_dev_objects(self):
        _, out = _dry_run(["--link-mode", "support-so"])
        self.assertIn("Runtime TUs in the selection", out)
        self.assertIn(JDK_TU, out)
        self.assertNotIn("Objects to compile (DEV=1", out)
        _, out_static = _dry_run(["--link-mode", "static"])
        self.assertIn("Objects to compile (DEV=1", out_static)


class TestRunLogFile(unittest.TestCase):
    def test_log_file_receives_streamed_lines(self):
        with tempfile.TemporaryDirectory() as td:
            log = os.path.join(td, "sub", "t.log")   # dir auto-created
            rc, _dt = dev.run(
                [sys.executable, "-c",
                 "print('log-line-1'); print('log-line-2')"],
                echo=False, timeout=60, log_file=log)
            self.assertEqual(rc, 0)
            with open(log, "r", encoding="utf-8") as fh:
                self.assertEqual(fh.read(), "log-line-1\nlog-line-2\n")


class TestMakeIntegration(unittest.TestCase):
    """make -n probes — state-free (no build, no artifact mutation)."""

    def _make_n(self, *args):
        out = subprocess.run(
            ["make", "--no-print-directory", "-n", "-B", *args],
            cwd=ROOT, capture_output=True, text=True, timeout=300)
        self.assertEqual(out.returncode, 0, out.stderr[-500:])
        return out.stdout

    def test_support_so_build_tests_links_only_named_tests(self):
        out = self._make_n("SUPPORT_SO_TESTS=s239_wave_stack_audit_test",
                           "support-so-build-tests")
        self.assertIn("-o build_support_so/tests/s239_wave_stack_audit_test",
                      out)
        self.assertIn("-Lbuild_support_so -lminiandroid_runtime", out)
        self.assertIn("-Wl,-rpath,'$ORIGIN/..'", out)
        # ONLY the named test: the other A/B-era tests are not on the line
        self.assertNotIn("s652_arrayadapter_addall_store_law_test", out)
        self.assertNotIn("t9_list_indexed_add_test", out)

    def test_support_so_build_tests_is_build_only(self):
        out = self._make_n("SUPPORT_SO_TESTS=s239_wave_stack_audit_test",
                           "support-so-build-tests")
        self.assertNotIn("timeout", out,
                         "build-only target must never execute a test batch")

    def test_empty_list_builds_no_test_exes(self):
        out = self._make_n("support-so-build-tests")
        self.assertNotIn("build_support_so/tests/", out)

    def test_static_pattern_rule_still_full_closure(self):
        out = self._make_n("build/tests/t9_list_indexed_add_test")
        self.assertIn("-o build/tests/t9_list_indexed_add_test", out)
        self.assertIn("build/quickjs/quickjs.o", out)   # the static closure
        self.assertIn("-lz", out)                        # system libs inline
        self.assertNotIn("-lminiandroid_runtime", out)  # NOT the shared lane


class TestRenderPlanModes(unittest.TestCase):
    def _plan(self):
        lists = selection.load_makefile_lists()
        selmap = selection.load_selection_map(makefile_lists=lists)
        index = selection.DepIndex.load(ROOT)
        changed = [selection.classify_repo_path(JDK_TU, None)]
        plan = selection.build_plan(changed, selmap, lists, index)
        return plan, lists

    def test_static_default_param_backward_compatible(self):
        plan, lists = self._plan()
        legacy = selection.render_plan(plan, lists, 300, dry_run=True)
        explicit = selection.render_plan(plan, lists, 300, dry_run=True,
                                         link_mode="static")
        self.assertEqual(legacy, explicit)

    def test_support_so_render_differs_only_in_build_presentation(self):
        plan, lists = self._plan()
        st = selection.render_plan(plan, lists, 300, dry_run=True,
                                   link_mode="static")
        so = selection.render_plan(plan, lists, 300, dry_run=True,
                                   link_mode="support-so")
        # identical selection contract...
        self.assertEqual(_selection_block(st), _selection_block(so))
        # ...different build/run presentation
        self.assertIn("Would prepare: make support-so -j2", so)
        self.assertIn("SUPPORT_SO_TESTS=", so)
        self.assertNotIn("SUPPORT_SO_TESTS=", st)


if __name__ == "__main__":
    unittest.main(verbosity=2)
