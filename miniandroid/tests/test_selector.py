#!/usr/bin/env python3
"""test_selector.py — self-tests for the focused-test selector (issue #790,
Helper B).

Covers: Makefile battery-list parsing, selection-map validation, .d parsing
(continuations, escaped spaces, ./ prefixes, phony rules), the reverse
dependency closure, changed-set gathering (against a real temp git repo),
the fallback tiers, reason-string emission, and the CLI dry-run surface.

Run from miniandroid/:
    python3 -m unittest tests.test_selector -v
"""
from __future__ import annotations

import os
import subprocess
import sys
import tempfile
import unittest

HERE = os.path.dirname(os.path.abspath(__file__))          # .../miniandroid/tests
MINIANDROID = os.path.dirname(HERE)                        # .../miniandroid
if MINIANDROID not in sys.path:
    sys.path.insert(0, MINIANDROID)

import selection  # noqa: E402


def _rmtree(path):
    import shutil
    shutil.rmtree(path, ignore_errors=True)


# ── Makefile battery-list parsing ────────────────────────────────────────────
class TestMakefileParsing(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        with open(selection.MAKEFILE_PATH, "r", encoding="utf-8",
                  errors="replace") as fh:
            cls.parsed = selection.parse_makefile_lists(fh.read())

    def test_all_three_lists_present(self):
        for name in ("TEST_CORE", "TEST_HOSTILE", "TEST_LAW"):
            self.assertIn(name, self.parsed["lists"])
            self.assertTrue(self.parsed["lists"][name],
                            f"{name} must not be empty")

    def test_timeout_parsed(self):
        self.assertEqual(self.parsed["timeout"], 300)

    def test_anchor_tests_are_battery_members(self):
        law = set(self.parsed["lists"]["TEST_LAW"])
        anchors = [
            "t9_list_indexed_add_test", "s652_arrayadapter_addall_store_law_test",
            "s239_wave_stack_audit_test", "mutf8_string_pool_test",
            "s237_append_bounded_law_test", "m47_decimalformat_law_test",
            "s878_keyset_dual_store_law_test", "m28_array_type_law_test",
            "f590_primitive_array_law_test", "s248_sqlite_cursor_contract_test",
            "s18_sql_shadow_laws_test", "s98_prefs_law_test",
            "s250_dialog_lifecycle_contract_test", "s261_array_adapter_store_test",
        ]
        for t in anchors:
            self.assertIn(t, law, f"anchor {t} missing from TEST_LAW")

    def test_no_duplicate_battery_membership(self):
        lists = self.parsed["lists"]
        union = [t for name in lists for t in lists[name]]
        self.assertEqual(len(union), len(set(union)),
                         "a test appears in two battery lists")

    def test_continuation_joining(self):
        text = ("TEST_CORE = a \\\n"
                "  b\n"
                "TEST_HOSTILE = c\n"
                "TEST_LAW = d \\\n"
                "\te \\\n"
                "  f\n"
                "TEST_TIMEOUT = 42\n")
        got = selection.parse_makefile_lists(text)
        self.assertEqual(got["lists"]["TEST_CORE"], ["a", "b"])
        self.assertEqual(got["lists"]["TEST_LAW"], ["d", "e", "f"])
        self.assertEqual(got["timeout"], 42)


# ── selection map validation ─────────────────────────────────────────────────
class TestSelectionMap(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.lists = selection.load_makefile_lists()
        cls.map = selection.load_selection_map(makefile_lists=cls.lists)

    def test_every_mapped_test_exists_on_disk(self):
        for fam in self.map.families.values():
            for entry in fam.tests:
                path = os.path.join(MINIANDROID, "tests", entry["name"] + ".cpp")
                self.assertTrue(os.path.isfile(path), f"missing {path}")

    def test_every_mapped_test_is_a_battery_member(self):
        battery = set(selection.battery_tests(self.lists))
        for fam in self.map.families.values():
            for entry in fam.tests:
                self.assertIn(entry["name"], battery,
                              f"{entry['name']} ({fam.name}) is not a battery member")

    def test_every_entry_has_a_reason(self):
        for fam in self.map.families.values():
            for entry in fam.tests:
                self.assertTrue(entry.get("reason", "").strip(),
                                f"{fam.name}/{entry['name']} has no reason")

    def test_required_families_exist(self):
        required = {"jdk_bridge_collections", "io_lang_streams_stack",
                    "string_format", "collections_dual_store", "arrays",
                    "storage_sqlite_prefs", "ui_graphics_bridge",
                    "dialog_framework_shadows"}
        self.assertEqual(required - set(self.map.families), set())

    def test_module_groups_reference_real_families(self):
        for module, group in self.map.module_groups.items():
            for fam in group:
                self.assertIn(fam, self.map.families)

    def test_missing_contracts_reference_real_families(self):
        for gap in self.map.missing_contracts:
            self.assertIn(gap["family"], self.map.families)
            self.assertTrue(gap["contract"].strip() and gap["detail"].strip())

    def test_gaps_are_declared_for_bytebuffer_and_skip(self):
        contracts = " ".join(g["contract"] for g in self.map.missing_contracts)
        self.assertIn("ByteBuffer", contracts)
        self.assertIn("skip", contracts)

    def test_map_rejects_unknown_test(self):
        with tempfile.TemporaryDirectory() as tmp:
            bad = os.path.join(tmp, "bad.json")
            with open(selection.SELECTION_MAP_PATH, "r", encoding="utf-8") as fh:
                raw = fh.read().replace("t9_list_indexed_add_test",
                                        "no_such_test_at_all_test", 1)
            with open(bad, "w", encoding="utf-8") as fh:
                fh.write(raw)
            with self.assertRaises(selection.SelectionError):
                selection.load_selection_map(bad, makefile_lists=self.lists)

    def test_map_rejects_non_battery_test(self):
        # a real file on disk but NOT a battery member must be rejected
        with tempfile.TemporaryDirectory() as tmp:
            bad = os.path.join(tmp, "bad.json")
            with open(selection.SELECTION_MAP_PATH, "r", encoding="utf-8") as fh:
                raw = fh.read().replace("t9_list_indexed_add_test",
                                        "semantic_pass3_bridge_test", 1)
            with open(bad, "w", encoding="utf-8") as fh:
                fh.write(raw)
            with self.assertRaises(selection.SelectionError):
                selection.load_selection_map(bad, makefile_lists=self.lists)


# ── .d parsing ───────────────────────────────────────────────────────────────
SAMPLE_DEP_TEXT = (
    "build/dex/a.o: src/dex/a.cpp src/dex/my\\ header.h \\\n"
    "  ./src/framework/android_shadows.h \\\n"
    "  tests/../src/storage/sqlite_shadow.h\n"
    "\n"
    "src/dex/my\\ header.h:\n"
    "src/framework/android_shadows.h:\n"
    "build_dev/dex/b.o: src/dex/b.cpp src/dex/my\\ header.h\n"
    "build/tests/s248_sqlite_cursor_contract_test: "
    "tests/s248_sqlite_cursor_contract_test.cpp "
    "tests/../src/storage/sqlite_shadow.h\n"
    "build/tests/obj/s239_wave_stack_audit_test.o: "
    "tests/s239_wave_stack_audit_test.cpp src/dex/dalvik_engine_impl.h\n"
)


class TestDepParsing(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.rules = {r.target: r for r in selection.parse_dep_text(SAMPLE_DEP_TEXT)}

    def test_rules_parsed(self):
        self.assertIn("build/dex/a.o", self.rules)
        self.assertIn("build_dev/dex/b.o", self.rules)
        self.assertIn("build/tests/s248_sqlite_cursor_contract_test", self.rules)

    def test_escaped_space_filename(self):
        deps = self.rules["build/dex/a.o"].deps
        self.assertIn("src/dex/my header.h", deps)

    def test_dot_slash_prefix_normalized(self):
        deps = self.rules["build/dex/a.o"].deps
        self.assertIn("src/framework/android_shadows.h", deps)

    def test_dotdot_form_normalized(self):
        deps = self.rules["build/tests/s248_sqlite_cursor_contract_test"].deps
        self.assertIn("src/storage/sqlite_shadow.h", deps)

    def test_phony_header_rules_recorded_without_deps(self):
        self.assertEqual(self.rules["src/dex/my header.h"].deps, [])

    def test_continuation_lines(self):
        # the a.o rule spans three physical lines; all deps must be present
        deps = self.rules["build/dex/a.o"].deps
        self.assertEqual(deps, sorted(["src/dex/a.cpp", "src/dex/my header.h",
                                       "src/framework/android_shadows.h",
                                       "src/storage/sqlite_shadow.h"]))

    def test_duplicate_rules_merge(self):
        text = ("x.o: a.h\nx.o: b.h\n")
        rules = {r.target: r for r in selection.parse_dep_text(text)}
        self.assertEqual(rules["x.o"].deps, ["a.h", "b.h"])

    def test_object_to_tu(self):
        self.assertEqual(selection.object_to_tu("build/dex/mutf8.o"),
                         "src/dex/mutf8.cpp")
        self.assertEqual(selection.object_to_tu("build_dev/dex/mutf8.o"),
                         "src/dex/mutf8.cpp")
        self.assertIsNone(selection.object_to_tu("src/dex/mutf8.h"))
        self.assertIsNone(selection.object_to_tu("build/tests/foo"))
        # M62 persistent test objects are TEST translation units — never
        # mapped to a (nonexistent) src/tests/obj/*.cpp core TU.
        self.assertIsNone(selection.object_to_tu(
            "build/tests/obj/s248_sqlite_cursor_contract_test.o"))
        self.assertIsNone(selection.object_to_tu(
            "build_dev/tests/obj/t9_anim_exec_test.o"))

    def test_test_target_name(self):
        self.assertEqual(
            selection.test_target_name("build/tests/s248_sqlite_cursor_contract_test"),
            "s248_sqlite_cursor_contract_test")
        self.assertIsNone(selection.test_target_name("build/dex/mutf8.o"))
        # M62: the persistent test OBJECT's .d target resolves to the test
        # name (a changed header now reaches the test through the object's
        # depfile, not the old binary-shape depfile).
        self.assertEqual(
            selection.test_target_name(
                "build/tests/obj/s248_sqlite_cursor_contract_test.o"),
            "s248_sqlite_cursor_contract_test")
        self.assertEqual(
            selection.test_target_name(
                "build_dev/tests/obj/t9_anim_exec_test.o"),
            "t9_anim_exec_test")


class TestReverseClosure(unittest.TestCase):
    def _index(self):
        rules = selection.parse_dep_text(SAMPLE_DEP_TEXT)
        return selection.DepIndex(rules, scanned_files=3, roots=["build"])

    def test_header_closure_spans_modules_and_tests(self):
        idx = self._index()
        closure = selection.reverse_closure("src/dex/my header.h", idx)
        # consumers: build/dex/a.o (build tree) + build_dev/dex/b.o (dev tree)
        self.assertEqual(closure.tus, ["src/dex/a.cpp", "src/dex/b.cpp"])
        self.assertEqual(closure.targets,
                         ["build/dex/a.o", "build_dev/dex/b.o"])

    def test_closure_picks_up_direct_test_binary_consumer(self):
        idx = self._index()
        closure = selection.reverse_closure("src/storage/sqlite_shadow.h", idx)
        self.assertIn("src/dex/a.cpp", closure.tus)
        self.assertIn("s248_sqlite_cursor_contract_test", closure.tests)

    def test_m62_persistent_test_object_depfile_reaches_the_test(self):
        # M62: the test TU's header dependencies are recorded by the
        # persistent test OBJECT's depfile (build/tests/obj/<name>.d) — a
        # changed header must reach the test through that shape.
        idx = self._index()
        closure = selection.reverse_closure("src/dex/dalvik_engine_impl.h", idx)
        self.assertIn("s239_wave_stack_audit_test", closure.tests)
        self.assertNotIn("src/tests/obj/s239_wave_stack_audit_test.cpp",
                         closure.tus)  # never a fabricated src/tests/ path

    def test_unknown_header_has_no_consumers(self):
        idx = self._index()
        closure = selection.reverse_closure("src/framework/nothing.h", idx)
        self.assertEqual(closure.targets, [])

    def test_dep_index_load_from_disk(self):
        with tempfile.TemporaryDirectory() as tmp:
            os.makedirs(os.path.join(tmp, "build", "dex"))
            with open(os.path.join(tmp, "build", "dex", "a.d"), "w") as fh:
                fh.write(SAMPLE_DEP_TEXT)
            idx = selection.DepIndex.load(root=tmp)
            self.assertEqual(len(idx), 1)
            closure = selection.reverse_closure("src/dex/my header.h", idx)
            self.assertIn("src/dex/a.cpp", closure.tus)

    def test_dep_index_empty_when_no_build_tree(self):
        with tempfile.TemporaryDirectory() as tmp:
            idx = selection.DepIndex.load(root=tmp)
            self.assertTrue(idx.empty)


# ── changed-set gathering (real temp git repo) ───────────────────────────────
class TestGatherChangedPaths(unittest.TestCase):
    def _git(self, root, *args):
        r = subprocess.run(
            ["git", "-c", "user.email=t@example.com", "-c", "user.name=T",
             "-C", root, *args],
            capture_output=True, text=True, timeout=60)
        self.assertEqual(r.returncode, 0, r.stderr)
        return r.stdout

    def test_staged_unstaged_untracked_union(self):
        with tempfile.TemporaryDirectory() as tmp:
            self._git(tmp, "init", "-q")
            tracked = os.path.join(tmp, "tracked.txt")
            with open(tracked, "w") as fh:
                fh.write("base\n")
            self._git(tmp, "add", "tracked.txt")
            self._git(tmp, "commit", "-q", "-m", "base")
            # staged: new file b.txt
            with open(os.path.join(tmp, "b.txt"), "w") as fh:
                fh.write("staged\n")
            self._git(tmp, "add", "b.txt")
            # unstaged: modify tracked.txt
            with open(tracked, "a") as fh:
                fh.write("more\n")
            # untracked: c.txt
            with open(os.path.join(tmp, "c.txt"), "w") as fh:
                fh.write("untracked\n")
            got = selection.gather_changed_paths(tmp)
            self.assertEqual(sorted(got),
                             ["b.txt", "c.txt", "tracked.txt"])

    def test_dedup_and_order(self):
        with tempfile.TemporaryDirectory() as tmp:
            self._git(tmp, "init", "-q")
            with open(os.path.join(tmp, "a.txt"), "w") as fh:
                fh.write("x\n")
            self._git(tmp, "add", "a.txt")
            self._git(tmp, "commit", "-q", "-m", "base")
            with open(os.path.join(tmp, "a.txt"), "a") as fh:
                fh.write("y\n")          # now staged+unstaged at once
            self._git(tmp, "add", "a.txt")
            with open(os.path.join(tmp, "a.txt"), "a") as fh:
                fh.write("z\n")
            got = selection.gather_changed_paths(tmp)
            self.assertEqual(got, ["a.txt"])   # exactly once

    def test_clean_tree_yields_nothing(self):
        with tempfile.TemporaryDirectory() as tmp:
            self._git(tmp, "init", "-q")
            with open(os.path.join(tmp, "a.txt"), "w") as fh:
                fh.write("x\n")
            self._git(tmp, "add", "a.txt")
            self._git(tmp, "commit", "-q", "-m", "base")
            self.assertEqual(selection.gather_changed_paths(tmp), [])

    def test_not_a_repo_raises_selection_error(self):
        with tempfile.TemporaryDirectory() as tmp:
            with self.assertRaises(selection.SelectionError):
                selection.gather_changed_paths(tmp)


# ── path classification ──────────────────────────────────────────────────────
class TestClassifyPaths(unittest.TestCase):
    def test_miniandroid_prefixed_repo_path(self):
        cp = selection.classify_repo_path("miniandroid/src/dex/mutf8.cpp",
                                          git_root="/repo")
        self.assertEqual((cp.status, cp.rel), ("src", "src/dex/mutf8.cpp"))

    def test_bare_relative_path(self):
        cp = selection.classify_repo_path("src/dex/mutf8.cpp")
        self.assertEqual((cp.status, cp.rel), ("src", "src/dex/mutf8.cpp"))

    def test_absolute_path_under_miniandroid(self):
        p = os.path.join(MINIANDROID, "src", "dex", "mutf8.cpp")
        cp = selection.classify_repo_path(p)
        self.assertEqual((cp.status, cp.rel), ("src", "src/dex/mutf8.cpp"))

    def test_nonexistent_source_is_deleted_status(self):
        cp = selection.classify_repo_path("src/dex/gone.cpp")
        self.assertEqual(cp.status, "deleted")

    def _make_repo_with_root_file(self):
        """A real temp git repo whose ROOT carries a file outside miniandroid/."""
        import tempfile
        tmp = tempfile.mkdtemp()
        self.addCleanup(lambda: _rmtree(tmp))
        subprocess.run(["git", "-C", tmp, "init", "-q"], check=True,
                       capture_output=True, timeout=60)
        os.makedirs(os.path.join(tmp, "other"))
        with open(os.path.join(tmp, "other", "thing.md"), "w") as fh:
            fh.write("x\n")
        return tmp

    def test_outside_miniandroid_is_external(self):
        tmp = self._make_repo_with_root_file()
        cp = selection.classify_repo_path("other/thing.md", git_root=tmp)
        self.assertEqual(cp.status, "external")
        self.assertIn("outside the miniandroid", cp.note)

    def test_docs_path_is_docs(self):
        cp = selection.classify_repo_path("docs/x.md")
        self.assertEqual(cp.status, "docs")
        self.assertIn("non-build", cp.note)

    def test_config_files(self):
        for p in ("Makefile", "CMakeLists.txt", "core_sources.manifest"):
            cp = selection.classify_repo_path(p)
            self.assertEqual(cp.status, "config", p)

    def test_python_tool_files(self):
        for p in ("dev.py", "selection.py", "tests/selection_map.json",
                  "tests/test_selector.py"):
            cp = selection.classify_repo_path(p)
            self.assertEqual(cp.status, "pytool", p)

    def test_header_is_src(self):
        cp = selection.classify_repo_path("src/framework/android_shadows.h")
        self.assertEqual(cp.status, "src")

    def test_test_source(self):
        cp = selection.classify_repo_path("tests/s248_sqlite_cursor_contract_test.cpp")
        self.assertEqual(cp.status, "test-source")


# ── the plan: scenarios (a)-(d) + fallbacks + reasons ────────────────────────
class PlanTestBase(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.lists = selection.load_makefile_lists()
        cls.selmap = selection.load_selection_map(makefile_lists=cls.lists)
        cls.manifest = selection.load_manifest_sources()
        cls.battery = set(selection.battery_tests(cls.lists))

    def plan_for(self, *raw_paths, dep_index=None, git_root=None):
        changed = [selection.classify_repo_path(p, git_root) for p in raw_paths]
        idx = dep_index or selection.DepIndex([], 0, [])
        return selection.build_plan(changed, self.selmap, self.lists, idx,
                                    manifest=self.manifest)

    def reasons_for(self, plan, test):
        return " ".join(plan.tests[test].reasons)


class TestPlanScenarios(PlanTestBase):
    def test_a_jdk_bridge_change_selects_jdk_families_not_mutf8_only(self):
        plan = self.plan_for("src/dex/dalvik_bridge_domain_jdk.cpp")
        selected = set(plan.selected())
        # the three anchored JDK-family tests…
        self.assertEqual(selected, {"t9_list_indexed_add_test",
                                    "s652_arrayadapter_addall_store_law_test",
                                    "s239_wave_stack_audit_test"})
        # …and explicitly NOT the old defect #2/#3 collapse-to-mutf8 behaviour
        self.assertNotIn("mutf8_string_pool_test", selected)
        # the reasons name the changed TU and the family
        for name in selected:
            r = self.reasons_for(plan, name)
            self.assertIn("dalvik_bridge_domain_jdk.cpp", r)
            self.assertIn("family", r)
        # its object is compiled
        self.assertEqual(plan.objects,
                         ["build_dev/dex/dalvik_bridge_domain_jdk.o"])

    def test_b_io_lang_change_selects_stream_stack_string_families(self):
        plan = self.plan_for("src/dex/dalvik_bridge_domain_io_lang.cpp")
        selected = set(plan.selected())
        self.assertEqual(selected, {"s239_wave_stack_audit_test",
                                    "mutf8_string_pool_test",
                                    "s237_append_bounded_law_test"})
        self.assertNotIn("t9_list_indexed_add_test", selected)
        self.assertIn("io_lang_streams_stack",
                      self.reasons_for(plan, "mutf8_string_pool_test"))

    def test_c1_header_change_with_no_dotd_falls_back_to_law_tier(self):
        plan = self.plan_for("src/framework/android_shadows.h")
        self.assertTrue(plan.notes)
        self.assertTrue(any("NO .d files" in n for n in plan.notes),
                        plan.notes)
        selected = set(plan.selected())
        self.assertEqual(selected, set(self.lists["lists"]["TEST_LAW"]))
        self.assertIn("FULL LAW tier",
                      self.reasons_for(plan, next(iter(selected))))
        self.assertIn("no dedicated test",
                      self.reasons_for(plan, next(iter(selected))))

    def test_c2_header_change_with_dotd_closure(self):
        dep_text = (
            "build/dex/dalvik_bridge_domain_jdk.o: "
            "src/dex/dalvik_bridge_domain_jdk.cpp "
            "src/framework/android_shadows.h\n"
            "build/storage/sqlite_shadow.o: src/storage/sqlite_shadow.cpp "
            "src/framework/android_shadows.h\n"
            "build/tests/s652_arrayadapter_addall_store_law_test: "
            "tests/s652_arrayadapter_addall_store_law_test.cpp "
            "src/framework/android_shadows.h\n"
        )
        idx = selection.DepIndex(selection.parse_dep_text(dep_text), 3,
                                 ["build"])
        plan = self.plan_for("src/framework/android_shadows.h", dep_index=idx)
        selected = set(plan.selected())
        # the jdk-bridge TU pulls its families; the storage TU pulls the
        # sqlite family; the direct test consumer is selected directly
        self.assertIn("t9_list_indexed_add_test", selected)      # jdk family
        self.assertIn("s248_sqlite_cursor_contract_test", selected)  # storage
        self.assertIn("s652_arrayadapter_addall_store_law_test", selected)
        self.assertIn(".d reverse closure",
                      " ".join(plan.notes))
        # consumers' objects are compiled (cross-module: #8)
        self.assertIn("build_dev/dex/dalvik_bridge_domain_jdk.o", plan.objects)
        self.assertIn("build_dev/storage/sqlite_shadow.o", plan.objects)

    def test_d_docs_change_selects_no_tests_with_explanation(self):
        plan = self.plan_for("docs/x.md")
        self.assertEqual(plan.selected(), [])
        self.assertTrue(any("no tests selected" in n for n in plan.notes),
                        plan.notes)

    def test_d2_external_change_selects_no_tests_with_explanation(self):
        import tempfile
        tmp = tempfile.mkdtemp()
        self.addCleanup(lambda: _rmtree(tmp))
        subprocess.run(["git", "-C", tmp, "init", "-q"], check=True,
                       capture_output=True, timeout=60)
        os.makedirs(os.path.join(tmp, "other"))
        with open(os.path.join(tmp, "other", "thing.md"), "w") as fh:
            fh.write("x\n")
        plan = self.plan_for("other/thing.md", git_root=tmp)
        self.assertEqual(plan.selected(), [])
        self.assertTrue(any("outside the miniandroid" in n for n in plan.notes))

    def test_changed_test_source_selects_itself(self):
        plan = self.plan_for("tests/s248_sqlite_cursor_contract_test.cpp")
        self.assertEqual(set(plan.selected()),
                         {"s248_sqlite_cursor_contract_test"})
        self.assertIn("selected directly",
                      self.reasons_for(plan, "s248_sqlite_cursor_contract_test"))

    def test_unmapped_dex_tu_uses_module_subsystem_group(self):
        # dex_parser.cpp has no family glob of its own → the dex module group
        plan = self.plan_for("src/dex/dex_parser.cpp")
        selected = set(plan.selected())
        expected = set()
        for fam in ("jdk_bridge_collections", "io_lang_streams_stack",
                    "string_format", "collections_dual_store", "arrays"):
            expected |= {e["name"] for e in self.selmap.families[fam].tests}
        self.assertEqual(selected, expected)
        r = self.reasons_for(plan, "mutf8_string_pool_test")
        self.assertIn("no dedicated test", r)
        self.assertIn("subsystem group", r)

    def test_unmapped_module_without_group_falls_back_to_law_tier(self):
        plan = self.plan_for("src/resources/string_pool.cpp")
        selected = set(plan.selected())
        self.assertEqual(selected, set(self.lists["lists"]["TEST_LAW"]))
        self.assertIn("FULL LAW tier",
                      self.reasons_for(plan, "mutf8_string_pool_test"))
        self.assertIn("no dedicated test",
                      self.reasons_for(plan, "mutf8_string_pool_test"))

    def test_off_manifest_source_notes_no_object(self):
        plan = self.plan_for("src/exp002_main.cpp")
        self.assertTrue(any("core_sources.manifest" in n for n in plan.notes))
        self.assertEqual(plan.objects, [])

    def test_storage_header_with_dotd_selects_storage_family(self):
        dep_text = (
            "build/storage/sqlite_shadow.o: src/storage/sqlite_shadow.cpp "
            "src/storage/sqlite_shadow.h\n"
        )
        idx = selection.DepIndex(selection.parse_dep_text(dep_text), 1,
                                 ["build"])
        plan = self.plan_for("src/storage/sqlite_shadow.h", dep_index=idx)
        selected = set(plan.selected())
        self.assertEqual(selected, {"s248_sqlite_cursor_contract_test",
                                    "s18_sql_shadow_laws_test",
                                    "s98_prefs_law_test"})

    def test_ui_graphics_change_reports_bytebuffer_and_skip_gaps(self):
        plan = self.plan_for("src/dex/dalvik_bridge_domain_ui_graphics.cpp")
        selected = set(plan.selected())
        self.assertIn("s239_wave_stack_audit_test", selected)
        self.assertIn("s652_arrayadapter_addall_store_law_test", selected)
        self.assertIn("m47_decimalformat_law_test", selected)
        contracts = " ".join(g["contract"] for g in plan.gaps)
        self.assertIn("ByteBuffer", contracts)
        self.assertIn("skip", contracts)

    def test_every_selected_test_has_a_reason(self):
        plan = self.plan_for("src/dex/dalvik_bridge_domain_jdk.cpp",
                             "src/storage/sqlite_shadow.cpp",
                             "docs/x.md")
        self.assertTrue(plan.tests)
        for sel in plan.tests.values():
            self.assertTrue(sel.reasons, sel.name)
            for r in sel.reasons:
                self.assertGreater(len(r), 20)

    def test_objects_deduplicated(self):
        dep_text = (
            "build/dex/mutf8.o: src/dex/mutf8.cpp src/dex/mutf8.h\n"
            "build/dex/dex_parser.o: src/dex/dex_parser.cpp src/dex/mutf8.h\n"
        )
        idx = selection.DepIndex(selection.parse_dep_text(dep_text), 2,
                                 ["build"])
        plan = self.plan_for("src/dex/mutf8.cpp", "src/dex/mutf8.h",
                             dep_index=idx)
        self.assertEqual(plan.objects.count("build_dev/dex/mutf8.o"), 1)
        # the header closure pulls in the second consumer too
        self.assertIn("build_dev/dex/dex_parser.o", plan.objects)

    def test_multiple_changes_union(self):
        plan = self.plan_for("src/dex/dalvik_bridge_domain_jdk.cpp",
                             "src/storage/sqlite_shadow.cpp")
        selected = set(plan.selected())
        self.assertIn("t9_list_indexed_add_test", selected)
        self.assertIn("s248_sqlite_cursor_contract_test", selected)


# ── render + CLI ─────────────────────────────────────────────────────────────
class TestRenderAndCLI(PlanTestBase):
    def test_render_mentions_reasons_and_reminder(self):
        plan = self.plan_for("src/dex/dalvik_bridge_domain_jdk.cpp")
        text = selection.render_plan(plan, self.lists, 300, dry_run=True)
        self.assertIn("reason:", text)
        self.assertIn("Would run:", text)
        self.assertIn("Would build:", text)
        self.assertIn("test regression", text)
        self.assertIn("test regression", text)  # the canonical full-battery route

    def _dev_py(self, *args):
        return subprocess.run(
            [sys.executable, "dev.py", *args], cwd=MINIANDROID,
            capture_output=True, text=True, timeout=120)

    def test_cli_dry_run_jdk_scenario(self):
        r = self._dev_py("test", "affected", "--dry-run",
                         "src/dex/dalvik_bridge_domain_jdk.cpp")
        self.assertEqual(r.returncode, 0, r.stdout + r.stderr)
        for t in ("t9_list_indexed_add_test",
                  "s652_arrayadapter_addall_store_law_test",
                  "s239_wave_stack_audit_test"):
            self.assertIn(t, r.stdout)
        self.assertNotIn("mutf8_string_pool_test", r.stdout)
        self.assertIn("Would run:", r.stdout)
        self.assertIn("test regression", r.stdout)

    def test_cli_dry_run_docs_scenario(self):
        r = self._dev_py("test", "affected", "--dry-run", "docs/x.md")
        self.assertEqual(r.returncode, 0, r.stdout + r.stderr)
        self.assertIn("no tests selected", r.stdout)

    def test_cli_usage_without_args(self):
        r = self._dev_py()
        self.assertEqual(r.returncode, 2)
        self.assertIn("test affected", r.stdout)

    def test_cli_unknown_component(self):
        r = self._dev_py("test", "component", "nope")
        self.assertEqual(r.returncode, 2)

    def test_cli_unknown_module(self):
        r = self._dev_py("test", "module", "nope")
        self.assertEqual(r.returncode, 2)


# ── dev.py run() helper: live streaming + durable timeout (#11/#12) ─────────
class TestRunHelper(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        import dev  # noqa: F401  (import side effects are chdir-free)
        cls.dev = dev

    def test_run_streams_and_captures(self):
        rc, _dt = self.dev.run(
            [sys.executable, "-c", "print('hello'); print('world')"],
            timeout=30)
        self.assertEqual(rc, 0)

    def test_run_nonzero_rc(self):
        rc, _dt = self.dev.run(
            [sys.executable, "-c", "import sys; print('boom'); sys.exit(3)"],
            timeout=30)
        self.assertEqual(rc, 3)

    def test_run_timeout_returns_durable_124(self):
        rc, dt = self.dev.run(
            [sys.executable, "-c", "import time; time.sleep(30)"], timeout=1)
        self.assertEqual(rc, self.dev.EXIT_TIMEOUT)     # 124, not a traceback
        self.assertLess(dt, 10)

    def test_run_missing_command(self):
        rc, _dt = self.dev.run(["definitely-not-a-command-xyz"], timeout=5)
        self.assertEqual(rc, self.dev.EXIT_FAIL)


class TestGitTimeoutConversion(unittest.TestCase):
    def test_git_timeout_becomes_selection_error(self):
        from unittest import mock
        with mock.patch.object(
                selection.subprocess, "run",
                side_effect=subprocess.TimeoutExpired(cmd=["git"], timeout=5)):
            with self.assertRaises(selection.SelectionError) as cm:
                selection.git_output("/repo", "status")
        self.assertIn("timed out", str(cm.exception))


if __name__ == "__main__":
    unittest.main()
