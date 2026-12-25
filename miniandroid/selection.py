#!/usr/bin/env python3
"""selection.py — the focused-test selection algorithm for `dev.py test affected`.

Issue #790 (Helper B): `test affected` used to reduce every change to the
top-level module and then to the single mutf8 component test (audit defects
#2/#3/#5/#6/#7/#8). This module implements the real selector:

    changed set (git staged + unstaged + untracked, or explicit paths)
      → translation-unit closure (changed .cpp = its object; changed .h =
        the REVERSE dependency closure parsed from the generated .d files)
      → semantic families (glob match on the TU path, from
        miniandroid/tests/selection_map.json)
      → battery tests, each carrying the REASON it was selected
      → conservative fallbacks (module subsystem group, else the FULL LAW
        tier) with an explicit "no dedicated test; selected <fallback>" line.

Pure functions only (no chdir side effects, no global mutation): dev.py and
tests/test_selector.py both import this module. The selection map is
VALIDATED on load: every referenced test must exist as tests/<name>.cpp and
be a member of the Makefile TEST_CORE/TEST_HOSTILE/TEST_LAW battery lists.
"""
from __future__ import annotations

import fnmatch
import json
import os
import re
import subprocess
from dataclasses import dataclass, field

# ── locations ────────────────────────────────────────────────────────────────
ROOT = os.path.dirname(os.path.abspath(__file__))          # .../miniandroid
TESTS_DIR = os.path.join(ROOT, "tests")
MAKEFILE_PATH = os.path.join(ROOT, "Makefile")
SELECTION_MAP_PATH = os.path.join(TESTS_DIR, "selection_map.json")
MANIFEST_PATH = os.path.join(ROOT, "core_sources.manifest")
BUILD_TREE_DIRS = ("build", "build_dev")                   # DEV=1 → build_dev

# Exit codes shared with dev.py.
EXIT_OK = 0
EXIT_FAIL = 1
EXIT_USAGE = 2
EXIT_TIMEOUT = 124                                        # GNU-timeout convention

LAW_TIER = "__LAW_TIER__"                                 # sentinel family id

# miniandroid-relative build/selection configuration surfaces: a change here
# affects every test build, so the conservative tier is selected.
CONFIG_FILES = ("Makefile", "CMakeLists.txt", "core_sources.manifest")
# Python-side driver surfaces: no C++ is affected — the honest action is a
# self-test rerun, not a battery selection.
PY_TOOL_FILES = ("dev.py", "selection.py", "tests/selection_map.json",
                 "tests/test_selector.py")


class SelectionError(Exception):
    """Raised when the map/Makefile contract is violated (never guess)."""


# ── Makefile battery-list parsing ────────────────────────────────────────────
def join_make_continuations(text: str) -> list[str]:
    """Join backslash-continuation lines the way make does (one logical line:
    backslash-newline plus following whitespace becomes a single space)."""
    logical: list[str] = []
    buf: str | None = None
    for raw in text.split("\n"):
        line = raw.rstrip("\r")
        buf = (buf + " " + line) if buf is not None else line
        if buf.endswith("\\"):
            buf = buf[:-1]
            continue
        logical.append(buf)
        buf = None
    if buf is not None:
        logical.append(buf)
    return logical


def parse_makefile_lists(makefile_text: str) -> dict:
    """Parse TEST_CORE/TEST_HOSTILE/TEST_LAW (and TEST_TIMEOUT) from the Makefile.

    Returns {"lists": {name: [tests...]}, "timeout": int}. Duplicate battery
    membership is an error (a test would run twice in test-all).
    """
    lists: dict[str, list[str]] = {}
    timeout = 300
    for line in join_make_continuations(makefile_text):
        m = re.match(r"^(TEST_CORE|TEST_HOSTILE|TEST_LAW)\s*[:?+]?=\s*(.*)$", line)
        if m:
            name, rhs = m.group(1), m.group(2)
            if name in lists:
                raise SelectionError(f"Makefile defines {name} twice")
            lists[name] = rhs.split()
            continue
        m = re.match(r"^TEST_TIMEOUT\s*[:?+]?=\s*(\d+)\s*$", line)
        if m:
            timeout = int(m.group(1))
    missing = {"TEST_CORE", "TEST_HOSTILE", "TEST_LAW"} - set(lists)
    if missing:
        raise SelectionError(f"Makefile is missing battery lists: {sorted(missing)}")
    seen: dict[str, str] = {}
    for name, tests in lists.items():
        for t in tests:
            if t in seen:
                raise SelectionError(
                    f"test {t} is a member of both {seen[t]} and {name} "
                    f"(would run twice in test-all)")
            seen[t] = name
    return {"lists": lists, "timeout": timeout}


def load_makefile_lists(path: str = MAKEFILE_PATH) -> dict:
    with open(path, "r", encoding="utf-8", errors="replace") as fh:
        return parse_makefile_lists(fh.read())


def battery_tests(makefile_lists: dict) -> list[str]:
    out: list[str] = []
    for name in ("TEST_CORE", "TEST_HOSTILE", "TEST_LAW"):
        out.extend(makefile_lists["lists"][name])
    return out


# ── selection map ────────────────────────────────────────────────────────────
@dataclass
class Family:
    name: str
    description: str
    source_globs: list[str]
    tests: list[dict]          # [{"name": ..., "reason": ...}]


@dataclass
class SelectionMap:
    families: dict[str, Family]
    module_groups: dict[str, list[str]]
    module_group_default: str
    missing_contracts: list[dict]

    def families_for_path(self, path: str) -> list[Family]:
        """Families whose source_globs match `path` (a miniandroid-relative path)."""
        return [fam for fam in self.families.values()
                if any(fnmatch.fnmatch(path, g) for g in fam.source_globs)]


def load_selection_map(path: str = SELECTION_MAP_PATH,
                       makefile_lists: dict | None = None) -> SelectionMap:
    """Load + VALIDATE the selection map.

    Validation contract (issue #790): every referenced test name must exist
    as miniandroid/tests/<name>.cpp AND be a member of a battery list; every
    module-group family must exist; a violation raises SelectionError rather
    than silently selecting a nonexistent/unwired test.
    """
    with open(path, "r", encoding="utf-8") as fh:
        raw = json.load(fh)
    if raw.get("version") != 1:
        raise SelectionError(
            f"selection map {path}: unsupported version {raw.get('version')!r}")
    if makefile_lists is None:
        makefile_lists = load_makefile_lists()
    battery = set(battery_tests(makefile_lists))

    families: dict[str, Family] = {}
    for name, spec in raw.get("families", {}).items():
        fam = Family(name=name, description=spec.get("description", ""),
                     source_globs=list(spec.get("source_globs", [])),
                     tests=list(spec.get("tests", [])))
        if not fam.tests:
            raise SelectionError(f"family {name!r} has no tests")
        for entry in fam.tests:
            tname = entry.get("name", "")
            src = os.path.join(TESTS_DIR, tname + ".cpp")
            if not os.path.isfile(src):
                raise SelectionError(
                    f"family {name!r} references {tname!r}: no such file {src}")
            if tname not in battery:
                raise SelectionError(
                    f"family {name!r} references {tname!r}: not a member of "
                    f"TEST_CORE/TEST_HOSTILE/TEST_LAW (a focused run must only "
                    f"select battery members)")
            if not entry.get("reason"):
                raise SelectionError(
                    f"family {name!r}: test {tname!r} has no reason string")
        families[name] = fam

    module_groups = dict(raw.get("module_groups", {}))
    for module, group in module_groups.items():
        for fam in group:
            if fam not in families:
                raise SelectionError(
                    f"module_groups[{module!r}] references unknown family {fam!r}")

    for gap in raw.get("missing_contracts", []):
        if gap.get("family") not in families:
            raise SelectionError(
                f"missing_contracts entry references unknown family "
                f"{gap.get('family')!r}")

    return SelectionMap(families=families, module_groups=module_groups,
                        module_group_default=raw.get("module_group_default", LAW_TIER),
                        missing_contracts=list(raw.get("missing_contracts", [])))


# ── .d (make dependency) parsing ─────────────────────────────────────────────
@dataclass
class DepRule:
    target: str                 # normalized target path (miniandroid-relative)
    deps: list[str]             # normalized dependency paths


def split_make_tokens(s: str) -> list[str]:
    """Split one side of a make rule into tokens, honouring backslash-escaped
    characters (escaped spaces in filenames, escaped '#'). Backslash-newline
    was already joined by join_make_continuations."""
    tokens, cur, esc = [], [], False
    for ch in s:
        if esc:
            cur.append(ch)
            esc = False
        elif ch == "\\":
            esc = True
        elif ch in " \t":
            if cur:
                tokens.append("".join(cur))
                cur = []
        else:
            cur.append(ch)
    if cur:
        tokens.append("".join(cur))
    return tokens


def _split_target(line: str) -> tuple[str | None, str]:
    """Split a rule at the FIRST unescaped ':' → (target_part, deps_part)."""
    esc = False
    for idx, ch in enumerate(line):
        if esc:
            esc = False
        elif ch == "\\":
            esc = True
        elif ch == ":":
            return line[:idx], line[idx + 1:]
    return None, ""


def normalize_dep_path(p: str, base_dir: str = ROOT) -> str:
    """Normalize one .d path: strip './', collapse 'a/../b' (so
    'tests/../src/x.h' → 'src/x.h'), and relativize absolute paths against
    the make working directory (miniandroid/)."""
    p = p.strip()
    if not p:
        return p
    q = os.path.normpath(p)
    if os.path.isabs(q):
        try:
            q = os.path.relpath(q, base_dir)
        except ValueError:      # different drive etc. — keep as-is
            pass
    return q


def parse_dep_text(text: str) -> list[DepRule]:
    """Parse GCC -MMD -MP output into DepRules.

    Handles: backslash line-continuations, escaped spaces in paths, './'
    prefixes, 'tests/../src/x.h' forms, and the -MP phony header rules
    (``foo.h:`` with an empty dep list — recorded but never an object).
    Multiple rules for the same target are merged (deps unioned).
    """
    rules: dict[str, set[str]] = {}
    for logical in join_make_continuations(text):
        if not logical.strip():
            continue
        target_part, deps_part = _split_target(logical)
        if target_part is None:
            continue
        targets = split_make_tokens(target_part)
        if not targets:
            continue
        deps = [normalize_dep_path(t) for t in split_make_tokens(deps_part)]
        deps = [d for d in deps if d]
        for tgt in targets:
            t = normalize_dep_path(tgt)
            if t:
                rules.setdefault(t, set()).update(d for d in deps if d != t)
    return [DepRule(target=t, deps=sorted(d)) for t, d in sorted(rules.items())]


def parse_dep_file(path: str) -> list[DepRule]:
    with open(path, "r", encoding="utf-8", errors="replace") as fh:
        return parse_dep_text(fh.read())


class DepIndex:
    """Reverse-dependency index over build/**/*.d (+ build_dev/**/*.d)."""

    def __init__(self, rules: list[DepRule], scanned_files: int, roots: list[str]):
        self.rules = rules
        self.scanned_files = scanned_files
        self.roots = roots
        self.by_dep: dict[str, set[str]] = {}
        for rule in rules:
            for dep in rule.deps:
                self.by_dep.setdefault(dep, set()).add(rule.target)

    def __len__(self) -> int:
        return self.scanned_files

    @property
    def empty(self) -> bool:
        return self.scanned_files == 0

    @staticmethod
    def load(root: str = ROOT, subdirs=BUILD_TREE_DIRS) -> "DepIndex":
        rules: list[DepRule] = []
        files = 0
        roots: list[str] = []
        for sub in subdirs:
            base = os.path.join(root, sub)
            if not os.path.isdir(base):
                continue
            roots.append(sub)
            for dirpath, _dirnames, filenames in os.walk(base):
                for fn in filenames:
                    if fn.endswith(".d"):
                        files += 1
                        try:
                            rules.extend(parse_dep_file(os.path.join(dirpath, fn)))
                        except OSError:
                            continue
        return DepIndex(rules, files, roots)


def object_to_tu(target: str) -> str | None:
    """build/dex/mutf8.o (or build_dev/...) → src/dex/mutf8.cpp.

    M62: test objects (build*/tests/obj/<name>.o) are deliberately NOT
    mapped here — they are test translation units, not core Runtime TUs;
    mapping them to src/tests/obj/... would fabricate a nonexistent source
    path. test_target_name() classifies them instead."""
    t = normalize_dep_path(target)
    for prefix in ("build/", "build_dev/"):
        if t.startswith(prefix):
            if not t.endswith(".o"):
                return None
            # test objects live under <prefix>tests/obj/ — not core TUs
            rest = t[len(prefix):]
            if rest.startswith("tests/"):
                return None
            return "src/" + rest[:-len(".o")] + ".cpp"
    return None


def test_target_name(target: str) -> str | None:
    """A test's .d target → the battery test name.

    M62 persistent test objects: build/tests/obj/foo_test.o → 'foo_test'
    (the object's .d lists the test TU's header dependencies — exactly what
    the reverse closure needs). The legacy one-step rule's shape
    (build/tests/foo_test, the binary itself as .d target) stays recognized
    so a tree with pre-M62 depfiles keeps resolving."""
    t = normalize_dep_path(target)
    for prefix in ("build/tests/", "build_dev/tests/"):
        if t.startswith(prefix):
            rest = t[len(prefix):]
            if rest.endswith(".o") and rest.startswith("obj/"):
                return rest[len("obj/"):-len(".o")]
            if not rest.endswith(".o") and "/" not in rest:
                return rest
    return None


@dataclass
class Closure:
    tus: list[str] = field(default_factory=list)        # src/... translation units
    tests: list[str] = field(default_factory=list)      # battery test binary names
    targets: list[str] = field(default_factory=list)    # raw .d targets


def reverse_closure(header: str, index: DepIndex) -> Closure:
    """Every .d target whose dependency set includes `header` (normalized),
    classified into translation units and directly-linked test binaries —
    the cross-module consumer set (audit defect #8)."""
    h = normalize_dep_path(header)
    consumers = sorted(index.by_dep.get(h, set()))
    out = Closure(targets=consumers)
    for tgt in consumers:
        tu = object_to_tu(tgt)
        if tu:
            out.tus.append(tu)
            continue
        tst = test_target_name(tgt)
        if tst:
            out.tests.append(tst)
    out.tus = sorted(set(out.tus))
    out.tests = sorted(set(out.tests))
    return out


# ── changed-set gathering (git) ───────────────────────────────────────────────
def git_output(root: str, *args: str, timeout: float = 60.0) -> str:
    """Run one git query under a hard timeout; TimeoutExpired is converted to
    a SelectionError (durable message, never a traceback — audit defect #12)."""
    cmd = ["git", "-C", root, *args]
    try:
        r = subprocess.run(cmd, capture_output=True, text=True, timeout=timeout)
    except subprocess.TimeoutExpired:
        raise SelectionError(
            f"git {' '.join(args)} timed out after {timeout:.0f}s "
            f"(command: {' '.join(cmd)}) — pass explicit paths to "
            f"`dev.py test affected <path>...` instead")
    except FileNotFoundError:
        raise SelectionError("git is not installed — pass explicit paths to "
                             "`dev.py test affected <path>...` instead")
    if r.returncode != 0:
        raise SelectionError(
            f"git {' '.join(args)} failed (rc={r.returncode}): "
            f"{(r.stderr or '').strip()[:200]}")
    return r.stdout


def gather_changed_paths(git_root: str) -> list[str]:
    """The COMPLETE changed set: staged + unstaged + untracked (repo-root
    relative), deduplicated in a stable order (audit defect #5)."""
    paths: list[str] = []
    seen: set[str] = set()
    for args in (("diff", "--cached", "--name-only"),               # staged
                 ("diff", "--name-only"),                           # unstaged
                 ("ls-files", "--others", "--exclude-standard")):   # untracked
        for line in git_output(git_root, *args).splitlines():
            line = line.strip()
            if line and line not in seen:
                seen.add(line)
                paths.append(line)
    return paths


def find_git_root(start: str = ROOT) -> str | None:
    try:
        out = git_output(start, "rev-parse", "--show-toplevel")
    except SelectionError:
        return None
    top = out.strip().splitlines()[-1] if out.strip() else ""
    return top or None


# ── path classification ──────────────────────────────────────────────────────
@dataclass
class ChangedPath:
    raw: str                    # as given / as git reported it
    rel: str                    # miniandroid-relative ("" when outside)
    status: str                 # src|test-source|config|pytool|docs|external|deleted
    note: str = ""


def _to_mini_rel(p: str, git_root: str | None) -> str | None:
    """Normalize one path (absolute, miniandroid-relative, or repo-root
    relative) to a miniandroid-relative path. Returns None when the path is
    outside the miniandroid/ source tree."""
    if os.path.isabs(p):
        try:
            rel_root = os.path.relpath(p, ROOT)
        except ValueError:
            return None
        if not rel_root.startswith(".."):
            return rel_root
        if git_root:
            try:
                rel_git = os.path.relpath(p, git_root)
            except ValueError:
                return None
            if not rel_git.startswith(".."):
                if rel_git == "miniandroid" or rel_git.startswith("miniandroid/"):
                    return rel_git[len("miniandroid/"):] or "."
                return None                    # inside the repo, outside miniandroid/
        return None
    if p == "miniandroid" or p.startswith("miniandroid/"):
        return p[len("miniandroid/"):] or "."
    if p.startswith("src/") or p.startswith("tests/") or p in CONFIG_FILES \
            or p.startswith("scripts/"):
        return p                                # already miniandroid-relative
    # A repo-root-relative path that exists on disk under the repo root but
    # NOT under miniandroid/ is external (e.g. docs/, run/, evidence at root).
    if git_root and os.path.exists(os.path.join(git_root, p)) \
            and not os.path.exists(os.path.join(ROOT, p)):
        return None
    # Otherwise (hypothetical or miniandroid-local non-source path, e.g.
    # docs/x.md): keep as-is; the classifier labels it by suffix/prefix.
    return p


def classify_repo_path(raw: str, git_root: str | None = None) -> ChangedPath:
    """Normalize + coarsely classify one changed path."""
    p = raw.strip()
    if not p:
        return ChangedPath(raw=raw, rel="", status="external", note="empty path")
    rel = _to_mini_rel(p, git_root)
    if rel is None:
        return ChangedPath(raw=raw, rel="", status="external",
                           note="outside the miniandroid/ source tree")
    if rel.startswith("src/"):
        if not os.path.exists(os.path.join(ROOT, rel)):
            return ChangedPath(raw=raw, rel=rel, status="deleted",
                               note="deleted/renamed-away source (not on disk)")
        return ChangedPath(raw=raw, rel=rel, status="src")
    if rel in CONFIG_FILES or rel in PY_TOOL_FILES or rel.startswith("scripts/"):
        if rel in PY_TOOL_FILES:
            return ChangedPath(raw=raw, rel=rel, status="pytool",
                               note="selection/driver Python surface")
        return ChangedPath(raw=raw, rel=rel, status="config",
                           note="build/selection configuration surface")
    if rel.startswith("tests/"):
        if not os.path.exists(os.path.join(ROOT, rel)):
            return ChangedPath(raw=raw, rel=rel, status="deleted",
                               note="deleted/renamed-away test support file")
        return ChangedPath(raw=raw, rel=rel, status="test-source")
    return ChangedPath(raw=raw, rel=rel, status="docs",
                       note="documentation/evidence/non-build path")


# ── the plan ─────────────────────────────────────────────────────────────────
@dataclass
class TestSelection:
    name: str
    reasons: list[str] = field(default_factory=list)
    kind: str = "family"        # family | direct | fallback-group | fallback-law

    def add(self, reason: str, kind: str) -> None:
        if reason not in self.reasons:
            self.reasons.append(reason)
        if kind == "fallback-law":
            self.kind = "fallback-law"
        elif kind == "fallback-group" and self.kind == "family":
            self.kind = "fallback-group"


@dataclass
class Plan:
    tests: dict[str, TestSelection] = field(default_factory=dict)
    objects: list[str] = field(default_factory=list)    # build_dev objects
    notes: list[str] = field(default_factory=list)
    gaps: list[dict] = field(default_factory=list)
    dep_index_size: int = 0
    dep_roots: list[str] = field(default_factory=list)
    changed: list[ChangedPath] = field(default_factory=list)

    def add_test(self, name: str, reason: str, kind: str = "family") -> None:
        sel = self.tests.get(name)
        if sel is None:
            sel = TestSelection(name=name)
            self.tests[name] = sel
        sel.add(reason, kind)

    def selected(self) -> list[str]:
        return list(self.tests.keys())


def module_of_path(path: str) -> str | None:
    """src/dex/mutf8.cpp (or .h) → 'dex'; src/main.cpp → None (top level)."""
    parts = path.split("/")
    if len(parts) >= 3 and parts[0] == "src":
        return parts[1]
    return None


def load_manifest_sources(path: str = MANIFEST_PATH) -> set[str]:
    try:
        with open(path, "r", encoding="utf-8") as fh:
            return {line.strip() for line in fh if line.strip()}
    except OSError:
        return set()


def tu_object(tu: str, builddir: str = "build_dev") -> str:
    """src/dex/mutf8.cpp → build_dev/dex/mutf8.o (the DEV=1 object tree)."""
    assert tu.startswith("src/") and tu.endswith(".cpp"), tu
    return builddir + "/" + tu[len("src/"):-len(".cpp")] + ".o"


def _fallback_tier(plan: Plan, selmap: SelectionMap, makefile_lists: dict,
                   module: str | None, why: str) -> None:
    """Conservative selection when no dedicated test exists (audit #9/#10):
    the module subsystem group if one is curated, else the FULL LAW tier —
    always with the explicit 'no dedicated test; selected <fallback>' reason."""
    group = selmap.module_groups.get(module or "")
    if group:
        for fam_name in group:
            fam = selmap.families[fam_name]
            for entry in fam.tests:
                plan.add_test(
                    entry["name"],
                    f"no dedicated test for {why}; selected the module subsystem "
                    f"group of '{module}' → family '{fam_name}' "
                    f"(conservative fallback)",
                    kind="fallback-group")
    else:
        where = f"module '{module}'" if module else "no single owning module"
        for t in makefile_lists["lists"]["TEST_LAW"]:
            plan.add_test(
                t,
                f"no dedicated test for {why}; selected the FULL LAW tier "
                f"({where} has no curated subsystem group — conservative "
                f"fallback)",
                kind="fallback-law")


def _families_into_plan(plan: Plan, fam: Family, why: str,
                        kind: str = "family") -> None:
    for entry in fam.tests:
        plan.add_test(entry["name"],
                      f"{why} → family '{fam.name}': {entry['reason']}",
                      kind=kind)


def _tu_into_plan(plan: Plan, tu: str, selmap: SelectionMap,
                  makefile_lists: dict, manifest: set[str]) -> None:
    """One translation unit → families (tier 1) or the conservative fallback."""
    matched = selmap.families_for_path(tu)
    if matched:
        for fam in matched:
            _families_into_plan(plan, fam, f"changed TU {tu}")
        return
    module = module_of_path(tu)
    if tu not in manifest:
        plan.notes.append(
            f"{tu}: not in core_sources.manifest (dormant/experimental "
            f"source) — no object to rebuild")
    _fallback_tier(plan, selmap, makefile_lists, module, f"translation unit {tu}")


def build_plan(changed: list[ChangedPath], selmap: SelectionMap,
               makefile_lists: dict, dep_index: DepIndex,
               manifest: set[str] | None = None) -> Plan:
    """changed set → TU closure → semantic families → tests (with reasons)."""
    if manifest is None:
        manifest = load_manifest_sources()
    plan = Plan(dep_index_size=len(dep_index), dep_roots=list(dep_index.roots),
                changed=list(changed))
    battery = set(battery_tests(makefile_lists))

    for cp in changed:
        if cp.status in ("external", "docs"):
            plan.notes.append(f"{cp.raw}: {cp.note} — no tests selected")
            continue
        if cp.status == "deleted":
            plan.notes.append(
                f"{cp.raw}: {cp.note} — no focused rebuild (the build graph "
                f"no longer references it)")
            continue
        if cp.status == "pytool":
            plan.notes.append(
                f"{cp.raw}: {cp.note} — no C++ battery member; rerun "
                f"`python3 -m unittest tests.test_selector` (from miniandroid/)")
            continue
        if cp.status == "config":
            plan.notes.append(f"{cp.raw}: {cp.note} — affects every test build")
            _fallback_tier(plan, selmap, makefile_lists, None,
                           f"configuration file {cp.rel}")
            continue
        if cp.status == "test-source":
            name = (os.path.basename(cp.rel)[:-len(".cpp")]
                    if cp.rel.endswith(".cpp") else "")
            if name and name in battery:
                plan.add_test(name,
                              f"changed test source {cp.rel} — the test itself "
                              f"is selected directly", kind="direct")
            else:
                plan.notes.append(
                    f"{cp.rel}: test support file (fixture/probe, not a "
                    f"battery member) — no automated mapping; "
                    f"fixture-argument probes run in their dedicated waves")
            continue

        # status == "src"
        rel = cp.rel
        if rel.endswith((".h", ".hpp", ".hxx")):
            if dep_index.empty:
                plan.notes.append(
                    f"{rel}: NO .d files under {list(BUILD_TREE_DIRS)} yet — "
                    f"cannot compute the header reverse closure; falling back "
                    f"conservatively")
                for fam in selmap.families_for_path(rel):
                    plan.notes.append(
                        f"{rel}: semantic hint — matches family '{fam.name}' "
                        f"globs directly (the selection below stays "
                        f"conservative)")
                _fallback_tier(plan, selmap, makefile_lists, module_of_path(rel),
                               f"header {rel} (no .d index)")
                continue
            closure = reverse_closure(rel, dep_index)
            if not closure.targets:
                plan.notes.append(
                    f"{rel}: no consumers recorded in the .d index "
                    f"({len(dep_index)} .d files scanned — possibly a partial "
                    f"build tree); falling back conservatively")
                _fallback_tier(plan, selmap, makefile_lists, module_of_path(rel),
                               f"header {rel} (no recorded consumers)")
                continue
            plan.notes.append(
                f"{rel}: .d reverse closure → {len(closure.tus)} translation "
                f"unit(s) + {len(closure.tests)} direct test-binary "
                f"consumer(s)")
            for tu in closure.tus:
                if tu in manifest:
                    plan.objects.append(tu_object(tu))
                else:
                    plan.notes.append(
                        f"{tu}: not in core_sources.manifest — nothing to "
                        f"rebuild for this consumer")
                _tu_into_plan(plan, tu, selmap, makefile_lists, manifest)
            for t in closure.tests:
                if t in battery:
                    plan.add_test(
                        t,
                        f"test binary build*/tests/{t} depends on header {rel} "
                        f"directly (.d reverse closure)", kind="direct")
                else:
                    plan.notes.append(
                        f"build/tests/{t} consumes {rel} but is not a battery "
                        f"member — noted, not selected")
            continue

        # a .cpp translation unit
        if rel in manifest:
            plan.objects.append(tu_object(rel))
        else:
            plan.notes.append(
                f"{rel}: not in core_sources.manifest (dormant/experimental "
                f"source) — no object to rebuild")
        _tu_into_plan(plan, rel, selmap, makefile_lists, manifest)

    # dedupe objects, keep first-seen order
    seen: set[str] = set()
    objs: list[str] = []
    for o in plan.objects:
        if o not in seen:
            seen.add(o)
            objs.append(o)
    plan.objects = objs

    # attach the honest gap records for every family that was actually
    # matched (glob) or consulted (fallback group) by this change set
    matched_names: set[str] = set()
    for cp in changed:
        if cp.status == "src":
            matched_names.update(f.name for f in selmap.families_for_path(cp.rel))
    for sel in plan.tests.values():
        for r in sel.reasons:
            m = re.search(r"family '([^']+)'", r)
            if m:
                matched_names.add(m.group(1))
    plan.gaps = [g for g in selmap.missing_contracts
                 if g["family"] in matched_names]
    return plan


def render_plan(plan: Plan, makefile_lists: dict, test_timeout: int,
                dry_run: bool, link_mode: str = "static") -> str:
    """Human-readable plan: closure → families → tests + reasons → builds.

    `link_mode` changes ONLY the presentation of the build/run steps
    (static DEV=1 closure links vs the support-so shared-Runtime lane);
    the SELECTED TESTS AND REASONS are identical in both modes — one
    selector, one selection policy (#790 M60)."""
    out: list[str] = []
    law_count = len(makefile_lists["lists"]["TEST_LAW"])
    if plan.dep_index_size:
        out.append(f".d reverse-dependency index: {plan.dep_index_size} file(s) "
                   f"scanned under {plan.dep_roots}")
    else:
        out.append(".d reverse-dependency index: EMPTY (no build/**/*.d yet — "
                   "header changes fall back conservatively)")
    out.append("")
    if plan.notes:
        out.append("Notes:")
        out.extend("  - " + n for n in plan.notes)
        out.append("")
    out.append(f"Selected tests ({len(plan.tests)}):")
    if not plan.tests:
        out.append("  (none — see the notes above for why)")
    for name in sorted(plan.tests):
        sel = plan.tests[name]
        tier = {"family": "FAMILY", "direct": "DIRECT",
                "fallback-group": "FALLBACK-GROUP",
                "fallback-law": "FALLBACK-LAW"}[sel.kind]
        out.append(f"  {name}  [{tier}]")
        for r in sel.reasons:
            out.append(f"      reason: {r}")
    if plan.gaps:
        out.append("")
        out.append("Honest gaps (families with NO battery anchor — the full "
                   "regression is the only net for them):")
        for g in plan.gaps:
            out.append(f"  - [{g['family']}] {g['contract']}")
            out.append(f"      {g['detail']}")
    if plan.objects:
        out.append("")
        if link_mode == "support-so":
            out.append("Runtime TUs in the selection (recompiled as PIC "
                       "objects inside the shared library ONLY when changed "
                       "— production profile, never DEV=1):")
            for o in plan.objects:
                tu = object_to_tu(o)
                out.append("  - " + (tu if tu else o))
        else:
            out.append("Objects to compile (DEV=1 → build_dev/):")
            out.extend("  - " + o for o in plan.objects)
    out.append("")
    if dry_run:
        if link_mode == "support-so":
            out.append("Would prepare: make support-so -j2   (build/reuse the "
                       "shared Runtime; cold ~19 min once per worktree, warm "
                       "= changed PIC objects + ~2 s .so relink)")
            for name in sorted(plan.tests):
                out.append(f"Would build:   make SUPPORT_SO_TESTS={name} "
                           f"support-so-build-tests -j2")
                out.append(f"Would run:     ./build_support_so/tests/{name}   "
                           f"(timeout {test_timeout}s, LD_LIBRARY_PATH unset "
                           f"— $ORIGIN rpath resolves the .so)")
            if not plan.objects and not plan.tests:
                out.append("Would run:     nothing (see notes)")
        else:
            if plan.objects:
                out.append("Would build: make DEV=1 " + " ".join(plan.objects) + " -j2")
            for name in sorted(plan.tests):
                out.append(f"Would run:   make DEV=1 build_dev/tests/{name} -j2  "
                           f"&&  ./build_dev/tests/{name}   "
                           f"(timeout {test_timeout}s)")
            if not plan.objects and not plan.tests:
                out.append("Would run:   nothing (see notes)")
    out.append(
        f"Reminder: focused mode SUPPLEMENTS the full regression — "
        f"`python3 dev.py test regression` (the safe sequential runner, "
        f"{law_count} TEST_LAW members) still gates every merge.")
    return "\n".join(out)
