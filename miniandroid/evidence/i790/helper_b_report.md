# i790 Helper B — `dev.py test affected` focused-test selector (delivery report)

- **Task ID:** 790-B (Helper B, ordinary coder)
- **Worktree / branch:** `/home/z/my-project/wt790b` on `i790/helper-b` (base `04bc25ea` = `origin/main`)
- **Commit:** `4ad07cf17db81b52eaf224da46ab6b0706a67766` (single commit, NOT pushed — KT-001)
- **Scope discipline:** build/test infrastructure only. No C++ runtime file touched, **Makefile untouched**, `scripts/batch_test_runner.py` / `scripts/disk_budget.py` untouched, nothing outside the worktree modified except this report. No GitHub issues/comments created.

## 1. New command surface

```
python3 dev.py build module <name>                 # unchanged semantics (now live-streamed, timeout-bounded)
python3 dev.py test component <name>               # unchanged (mutf8 → mutf8_component); unknown → rc 2
python3 dev.py test module <name> [--dry-run]      # module → semantic families (dex no longer collapses to mutf8)
python3 dev.py test affected [--dry-run] [<path>...]  # THE focused selector (issue #790)
python3 dev.py run-apk <apk> [args...]             # unchanged semantics (now live-streamed, timeout-bounded)
python3 dev.py test regression                     # STILL the full suite: make test-all -j1
python3 dev.py timings                             # now returns nonzero when any probe failed (#13)
```

`test affected` with **no path arguments** gathers the complete changed set itself
(`git diff --cached --name-only` + `git diff --name-only` + `git ls-files
--others --exclude-standard`, run via `git -C <toplevel>`), and still accepts
one or many explicit paths (miniandroid-relative, repo-relative, or absolute).

Exit codes: `0` ok · `1` failure · `2` usage · **`124` TIMEOUT** (GNU-timeout
convention; durable status line, never a traceback).

## 2. Selection algorithm (changed set → TU closure → semantic families → tests)

1. **Changed set** — explicit paths, or the union of git staged + unstaged +
   untracked (deduplicated, stable order). Each path is normalized
   (repo-root-relative → miniandroid-relative) and coarsely classified:
   `src` · `test-source` · `config` · `pytool` · `docs` · `external` · `deleted`.
2. **TU closure** —
   - changed `src/**/*.cpp` → its object `build_dev/<module>/<name>.o`
     (manifest-gated: dormant sources are noted, not built);
   - changed `src/**/*.h` → **reverse dependency closure**: every target in the
     parsed `build/**/*.d` + `build_dev/**/*.d` index whose dep set contains the
     header. The `.d` parser is a real make-syntax parser: backslash
     line-continuations, backslash-escaped spaces in filenames, `./` prefixes,
     `tests/../src/x.h` forms (verified against actual `g++ -MMD -MP` output),
     `-MP` phony header rules, duplicate-rule merging. Consumers split into
     **objects** (→ `src/<module>/<name>.cpp` TUs — the cross-module set, defect
     #8) and **directly-linked test binaries** (`build*/tests/<name>` targets →
     selected directly);
   - no `.d` files yet → **said explicitly** + conservative fallback (defect #7
     closed: the old code only *printed* "+ .d header reverse-deps").
3. **Semantic families** — each TU is glob-matched against the families in
   `miniandroid/tests/selection_map.json`; every matched family contributes its
   battery tests, each with a per-entry reason string (why this test guards
   this family — grep-verified against the test sources).
4. **Conservative fallbacks (defects #9/#10)** — a TU with no family match
   prints `no dedicated test for <TU>; selected …` and selects the module
   subsystem group (`dex`, `storage` curated) or, for ungrouped modules, the
   **FULL LAW tier** (all 114 TEST_LAW members). Never a silent build-only path.
5. **Non-source changes** — docs/evidence → "no tests selected" with the reason;
   outside miniandroid/ → external, explained; a changed battery test source →
   that test directly; Makefile/manifest/CMake → FULL LAW tier ("affects every
   test build"); dev.py/selection.py/map/self-tests → "rerun
   `python3 -m unittest tests.test_selector`" (no C++ battery member).

Execution (non-dry-run): compile the affected objects (`make DEV=1 <objs> -j2`),
then per selected test `make DEV=1 build_dev/tests/<t> -j2` + run the binary
with `MINIANDROID_VERSION_HEADER` and the Makefile's `TEST_TIMEOUT` (parsed,
300s). Every focused run ends with the reminder that focused mode **supplements**
the full regression (`python3 dev.py test regression` = `make test-all -j1`).

## 3. The selection map (miniandroid/tests/selection_map.json)

Validated on load by `miniandroid/selection.py`: every referenced test exists as
`miniandroid/tests/<name>.cpp` **and** is a member of the Makefile
`TEST_CORE`/`TEST_HOSTILE`/`TEST_LAW` lists; module groups reference real
families; every entry carries a reason. (Also enforced by self-tests.)

| family | source globs | tests (all battery members, reason per entry) |
|---|---|---|
| jdk_bridge_collections | `src/dex/dalvik_bridge_domain_jdk.cpp`, `src/dex/list_indexed_add_law.h` | `t9_list_indexed_add_test`, `s652_arrayadapter_addall_store_law_test`, `s239_wave_stack_audit_test` |
| io_lang_streams_stack | `src/dex/dalvik_bridge_domain_io_lang.cpp` | `s239_wave_stack_audit_test`, `mutf8_string_pool_test`, `s237_append_bounded_law_test` |
| string_format | `src/dex/mutf8.cpp`, `src/dex/mutf8.h` | `mutf8_string_pool_test`, `s237_append_bounded_law_test`, `m47_decimalformat_law_test` |
| collections_dual_store | (semantic; module groups + .d closure) | `s878_keyset_dual_store_law_test`, `t9_list_indexed_add_test` |
| arrays | (semantic; module groups + .d closure) | `m28_array_type_law_test`, `f590_primitive_array_law_test` |
| storage_sqlite_prefs | `src/storage/sqlite_shadow.{cpp,h}`, `src/api/shared_prefs.{cpp,h}` | `s248_sqlite_cursor_contract_test`, `s18_sql_shadow_laws_test`, `s98_prefs_law_test` |
| ui_graphics_bridge | `src/dex/dalvik_bridge_domain_ui_graphics.cpp`, `src/framework/shadow_view_types.h` | `s239_wave_stack_audit_test`, `s652_arrayadapter_addall_store_law_test`, `m47_decimalformat_law_test` |
| dialog_framework_shadows | `src/framework/dialog_shadow.{cpp,h}`, `src/framework/shadow_registry.cpp`, `src/framework/android_shadows.{cpp,h}` | `s250_dialog_lifecycle_contract_test`, `s261_array_adapter_store_test` |

Module subsystem groups (conservative fallback tier): `dex` → the 5 bridge
families (9 tests); `storage` → `storage_sqlite_prefs`; every other module →
FULL LAW tier.

Verification notes (grep-verified before shipping): all 16 anchor tests exist in
`miniandroid/tests/` and in the Makefile battery lists; `t9` drives
`src/dex/list_indexed_add_law.h` (included by the jdk bridge); `s652` exercises
`addAll`/`getItem`/`addTextChangedListener` (the IME/TextWatcher anchor,
tests/s652_*.cpp:304-308); `s239` drives the bridge wave-stack faces incl. the
ResourceBundle arm implemented in io_lang; `m47`'s DecimalFormat handler lives
in `dalvik_bridge_domain_ui_graphics.cpp` (L8458+); `s248`/`s18` drive the REAL
`DatabaseShadow`; `s98` drives the real `api::SharedPreferences`.

## 4. Honest gaps (missing contracts — recorded in the map, never invented)

1. **`java.nio.ByteBuffer` laws** (S108 ROOT-022, Telegram NativeByteBuffer,
   libgdx `newDisposableByteBuffer`): **no battery member exercises ByteBuffer**
   (grep of `miniandroid/tests/*.cpp` matches only a fixture Java source,
   `fixtures/fnew474_probe/MainActivity.java`, which the battery never
   executes). A ui_graphics ByteBuffer-law change has NO focused anchor — the
   full regression is the only net.
2. **`Ljava/io/InputStream; skip(n)` law**: no battery member calls `skip`.
   `semantic_pass3_bridge_test.cpp` exercises InputStream
   read/available/close but is a **manual diagnostic** (not in
   TEST_CORE/TEST_HOSTILE/TEST_LAW, not run by test-all) — recorded as context,
   not selected.

## 5. Self-tests — `miniandroid/tests/test_selector.py`

`python3 -m unittest tests.test_selector` → **68 tests, all OK** (1.4 s, no C++
builds, no network). Coverage: Makefile battery parsing (incl. continuations,
TEST_TIMEOUT, no duplicate membership) · map validation (existence + battery
membership + reasons + rejection of unknown/non-battery tests) · `.d` parsing
(continuations, escaped spaces, `./` and `tests/../` forms, phony rules,
merge) · reverse closure (cross-module objects + direct test-binary consumers,
on-disk `DepIndex.load`) · changed-set gathering (real temp git repos: staged +
unstaged + untracked, dedup, clean tree, non-repo error) · path classification ·
the four scenarios + fallback tiers + reason strings · the live-streaming
`run()` helper (streaming, rc propagation, **timeout → durable 124**) · git
TimeoutExpired conversion · CLI dry-run integration.

`python3 -m py_compile dev.py selection.py` → clean.

## 6. The four dry-run scenarios (exact `--dry-run` behaviour; no builds)

**(a) `src/dex/dalvik_bridge_domain_jdk.cpp` →** Selected tests (3):
`s652_arrayadapter_addall_store_law_test`, `s239_wave_stack_audit_test`,
`t9_list_indexed_add_test` — all `[FAMILY] jdk_bridge_collections`, reasons
name the changed TU; object `build_dev/dex/dalvik_bridge_domain_jdk.o`.
**NOT mutf8-only** (the #2/#3 defect regression: `mutf8_string_pool_test` is
absent from the selection).

**(b) `src/dex/dalvik_bridge_domain_io_lang.cpp` →** Selected tests (3):
`mutf8_string_pool_test`, `s237_append_bounded_law_test`,
`s239_wave_stack_audit_test` — `[FAMILY] io_lang_streams_stack` (stream/stack +
String families); object `build_dev/dex/dalvik_bridge_domain_io_lang.o`.

**(c) `src/framework/android_shadows.h` →** with no build tree (current
worktree state): "NO .d files under ['build','build_dev'] yet — cannot compute
the header reverse closure; falling back conservatively" + semantic hint
(dialog_framework_shadows glob) + **FULL LAW tier: 114 tests, every one
`[FALLBACK-LAW]`** with the reason "no dedicated test for header … (no .d
index); selected the FULL LAW tier (module 'framework' has no curated subsystem
group — conservative fallback)". With a `.d` index present (demonstrated with a
synthetic `build_dev` .d tree): closure → 3 cross-module TUs
(`…domain_jdk.cpp`, `…domain_io_lang.cpp`, `android_shadows.cpp`) + 1 direct
test-binary consumer (`s652…` via its `build_dev/tests/*.d`) → 7 family tests,
each with the consumer TU as reason; objects list covers all three consumers.

**(d) `docs/x.md` →** "documentation/evidence/non-build path — no tests
selected"; Selected tests (0); "Would run: nothing (see notes)".

Live no-arg demo on this worktree: `test affected --dry-run` gathered 4 paths
from git (modified `dev.py` + 3 untracked new files), classified all as
`pytool`, suggested the self-test rerun, selected 0 C++ tests.

`make -n` command-construction checks (no real builds):
`make -n DEV=1 build_dev/dex/dalvik_bridge_domain_jdk.o` resolves to the -O0
-g0 recipe; `make -n DEV=1 build_dev/tests/t9_list_indexed_add_test` resolves
to the 93-object core closure + link (the Makefile pattern rule — the first
focused run pays one full -O0 build; noted in the output).

## 7. Defect ledger (#790 audit IDs)

| # | defect | status |
|---|---|---|
| 2 | only one component test mapped | closed (8 semantic families; component cmd unchanged by design) |
| 3 | entire dex module → MUTF-8 test | closed (dex → 5 families / 9 tests; `test module dex --dry-run` proves it) |
| 4 | no JDK/io_lang/Collections/stream/storage/dual-store selector | closed (families + module groups + globs) |
| 5 | `test affected` consumed ONE positional path | closed (full git set, or many explicit paths) |
| 6 | selection reduces to top-level dir | closed (TU + header reverse closure + family globs) |
| 7 | ".d reverse-deps" printed but never computed | closed (real .d parser + reverse closure index) |
| 8 | cross-module header consumers omitted | closed (closure spans modules + test binaries) |
| 9 | non-dex affected only compiled | closed (fallback tiers run tests, never compile-only) |
| 10 | `test module` falls back to module build | closed (semantic families / FULL LAW tier) |
| 11 | build output hidden until completion | closed (live line-by-line streaming + captured tail) |
| 12 | TimeoutExpired crashes / no durable state | closed (durable line + exit 124, everywhere incl. git) |
| 13 | cmd_timings success despite failed probes | closed (nonzero on any probe failure) |

## 8. What I could NOT close (honest limits)

- **No C++ builds were run** (Main Coder owns the CPUs): the execution path
  (object compile → test build → run) is validated by construction + `make -n`
  dry-runs + unit tests of the driver helpers, not by a live focused run.
- **ByteBuffer / InputStream.skip anchors do not exist** in the battery —
  recorded as missing contracts rather than invented (see §4). Writing those
  tests is a C++-side deliverable, out of Helper B scope.
- **ui_graphics family breadth**: only 3 of its sub-families have anchors
  (bridge stack, IME/TextWatcher list, DecimalFormat); the rest (ByteBuffer,
  skip) fall to the FULL LAW tier via the module fallback when a
  non-glob-matched ui_graphics TU changes.
- The `.d` reverse closure is only as complete as the build tree: a partial
  build tree yields a partial closure — the selector says so ("N .d files
  scanned — possibly a partial build tree") and falls back conservatively.
