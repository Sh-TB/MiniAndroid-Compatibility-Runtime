# I790 M60 — The focused support-so loop is REAL: `dev.py test affected --link-mode support-so`

Branch `i790/main` (base: `04bc25ea` = origin/main; protected main untouched).
Host: 2 vCPU, ~4 GB RAM, g++ 14.2.0, 4.2-4.5 GB free disk during the run.
The M59 battery stays PARTIAL exactly as checkpointed (79 PASS / 2
STALE_ARTIFACT_CANDIDATE / 1 BUILD_INTERRUPTED / 36 PENDING) — nothing in
this mission restarted or modified it.

## 1. What was implemented

The measured P0-C shared Runtime (the ten-test A/B gate, `97264509`) is now
wired into the actual focused developer command as an explicit opt-in:

```
python3 dev.py test affected --link-mode support-so [changed-paths...]
python3 dev.py test affected --link-mode static     [changed-paths...]   # explicit
python3 dev.py test affected [changed-paths...]                          # DEFAULT = static
```

Changed paths (4 files, build/test infrastructure only — zero C++ runtime
source changes):

| file | change |
|---|---|
| `miniandroid/Makefile` | +`support-so-build-tests` (build-only companion: the shared Runtime + ONLY the exes named in `SUPPORT_SO_TESTS`; no batch execution). 8 added lines; `make -n all` transcript hash UNCHANGED (`5e9b38c1…`). |
| `miniandroid/dev.py` | `--link-mode {static,support-so}` parsing (both `M` and `=M` spellings; invalid → usage rc=2); mode-aware `_run_plan` routing; `_run_focused_support_so` (phase 1 build/reuse the .so — production profile, NEVER DEV=1; per-test link via `SUPPORT_SO_TESTS=<selector result> support-so-build-tests`; per-test standalone execution with LD_LIBRARY_PATH REMOVED, `$ORIGIN/..` rpath, per-test logs `build_support_so/logs/`, separate shared-runtime/link/run durations, topology-labeled summaries carrying the .so sha16); `run()` gained an optional `log_file` (streamed, durable on timeout) + subprocess-stdout close hygiene. |
| `miniandroid/selection.py` | `render_plan(..., link_mode="static")` — presentation-only parameter; the static rendering is byte-identical (default param, existing 68 tests untouched and green). |
| `miniandroid/tests/test_dev_cli.py` | NEW: 16 targeted tests (parsing, byte-stability, selection identity across modes, routing, log streaming, make -n integration incl. static-rule-unchanged). |

**Selector correctness preserved (§3.1):** ONE selector, ONE
`selection_map.json`, zero second selection policy. The exact same selected
test IDs + reasons + fallbacks in both modes — asserted by
`test_selection_identical_across_modes` (byte-comparison of the
`Selected tests (N):` block). The default static dry-run output is
BYTE-IDENTICAL to the pre-change golden (sha256 `adbf3139…` before == after;
also asserted by test). Full regression (`test regression`) remains the
static `make test-all -j1` gate, untouched.

**No result caching introduced** — every focused run builds and executes
afresh; the shared-library identity (sha16) is printed in every support-so
run header and summary so results can never be confused across topologies.

## 2. Real end-to-end validation (the representative input)

Input: `src/dex/dalvik_bridge_domain_jdk.cpp` (the mission's suggested edit).

Selector output (both modes, identical): **3 tests** — `s239_wave_stack_audit_test`, `s652_arrayadapter_addall_store_law_test`, `t9_list_indexed_add_test` — all `[FAMILY]` via `jdk_bridge_collections`, each with its full reason string (log: `e2e_supportso_run1.txt`).

The real run (`--link-mode support-so`):

| phase | evidence |
|---|---|
| shared Runtime | `make version-header support-so -j2` → **REUSED (up to date)**, 0.10 s, `libminiandroid_runtime.so` sha16 `41bed5388131be52` (the A/B-verified library, fingerprint-checked by make's stamp+timestamp graph before reuse) |
| exact test-link command (make-echoed) | `g++ -std=c++17 …-o build_support_so/tests/s239_wave_stack_audit_test tests/s239_wave_stack_audit_test.cpp -Lbuild_support_so -lminiandroid_runtime -Wl,-rpath,'$ORIGIN/..' -lz -ljpeg -lstdc++ … -lwebp -lfreetype …` |
| s239 | link rc=0 6.57 s (TU -O2 compile + ~0.16 s link) → run rc=0 0.01 s — `7 passed / 0 failed` |
| s652 | link rc=0 7.04 s → run rc=0 0.01 s — `65 checks, 0 failed` |
| t9 | link rc=0 0.06 s → run rc=0 0.00 s — `14/14 PASS` |
| summary | `FOCUSED SUMMARY (affected/support-so): 3/3 passed [link-mode=support-so, shared-lib sha16=41bed5388131be52]` |

Binary sizes: s239 6.20 MB, s652 7.05 MB, t9 0.17 MB (vs 28.3 MB each at
-O0 static, 112.4 MB at -O2 static). ELF facts (`elf_facts_m60.txt`): test
exes DT_NEEDED = `libminiandroid_runtime.so` + system libs, RUNPATH
`$ORIGIN/..`; the .so carries SONAME + 16 system DT_NEEDED.

**Standalone execution proven**: s239 run from `/tmp` with
`LD_LIBRARY_PATH` unset → rc=0 (`standalone_s239_from_tmp.txt`); t9 with a
hostile `LD_LIBRARY_PATH=/nonexistent_dir` → rc=0 (rpath wins; the lane
never depends on an inherited library path — dev.py REMOVES the variable).

**Cross-lane output equivalence**: all three tests' stdout is
BYTE-IDENTICAL between `build_dev/tests/<t>` (static, -O0) and
`build_support_so/tests/<t>` (support-so, -O2) on this tree — 3/3.

**Static default unchanged (proof)**: pre-change golden dry-run ==
post-change default dry-run (byte-identical); default == explicit
`--link-mode static`; `make -n all` transcript hash identical before/after
the Makefile change; the static pattern rule still links the full closure
(asserted by `test_static_pattern_rule_still_full_closure`).

**Automated tests**: NEW `tests/test_dev_cli.py` 16/16 OK; existing
`tests.test_selector` 68/68 OK (retained, rerun); Helper A
`scripts/tests/test_runner.py` 35/35 OK.

## 3. The honest workflow measurement (§6) — `measurements.csv`

Same tree, host, selection (jdk.cpp → 3 tests):

| scenario | static (default, -O0) | support-so (-O2) |
|---|---|---|
| cold init on this tree (empty `build_dev`) | **213.4 s** | .so already built (A/B); fresh-worktree cost = ~19 min PIC (historical) |
| warm edit cycle (touch jdk.cpp) | **11.1 s** (8.3 obj + 3×(TU+full-closure link)) | **51.8 s** (34.5 PIC recompile + 1.86 .so relink + 3×(TU -O2 + 0.16 s link)) |
| no-edit rerun | 0.50 s | 0.59 s |
| pure test link (A/B, historical) | 917 ms | **156 ms (5.9×)** |
| per-test binary | 28.3 MB (-O0) / 112.4 MB (-O2) | **0.17–7.0 MB** |
| shared artifact | — | one 226 MB .so per worktree |

**The honest verdict — when each lane wins:**

- For a SMALL warm focused loop (the 3-test selection), **Static is FASTER**
  (11.1 s vs 51.8 s): the -O0 recompile of the edited TU (8.3 s) and the
  -O0 test-TU compiles dominate, and the per-test full-closure link is only
  ~1.7 s warm-cache. The 5.9× pure-link gain does NOT make the whole cycle
  5.9× faster — the compile is the cost, exactly as the mission warned.
- support-so's measured advantages are real but situational: (a) the pure
  link is 5.9× cheaper and IMMUNE to the static lane's link-time degradation
  under page-cache/memory pressure (the M59 battery measured 3.5+ min per
  member for production static links — the #790 motivating scenario); (b)
  per-test binaries are 4–660× smaller (the ~10 GB disk law; battery-seq
  exists because static batteries fill the container); (c) the focused loop
  runs against PRODUCTION -O2 codegen (what the regression actually ships)
  instead of -O0 — the price is the one-time ~19 min PIC build and the
  higher per-edit PIC recompile.
- Cold: a fresh worktree pays ~19 min for the PIC library vs ~3.5 min for
  the -O0 static tree — static wins cold too on this host class.

This is why the default stays static and support-so is opt-in: the
measurement says small warm loops belong to Static; support-so is the lane
for production-parity focused feedback, large selections (the FULL LAW
fallback tier), and disk/memory-constrained battery-class runs.

## 4. Known limitations

- The support-so lane compiles test TUs and PIC objects at the PRODUCTION
  profile (-O2 -g) — by design (config-stamp integrity; a -O0 object must
  never mix into the shared library). There is no -O0 support-so mode.
- Every .so relink invalidates ALL support-so test exes (mtime dependency)
  → each selected test recompiles its TU on the next link. For big test TUs
  (~7 s at -O2) this is the dominant per-test cost in the lane.
- The PIC rule does not mirror the CONT-37 per-TU `-g0` debug-info
  reduction for the heaviest Dalvik TUs (the production static rule does);
  the .so carries full -g debug info (226 MB). Codegen is unaffected
  (same -O2); only debug sections differ. Left untouched deliberately —
  changing it would invalidate the proven PIC tree for a size-only win.
- `.d`-based header-reverse-closure selection requires an existing build
  tree (unchanged selector behavior; conservative FULL LAW fallback
  otherwise — and that fallback on support-so would link 114 exes, ~0.4 GB
  total, within the disk law).

## 5. Exact next action

The lane is usable end-to-end today for focused loops. The next decision
point (owner's call, not silently done): whether the FULL LAW fallback tier
and/or the batch battery runner (`scripts/batch_test_runner.py`, Helper A)
should grow a `--link-mode support-so` route — the M59 battery's
memory-pressure link times are the strongest candidate, but that is a
battery-class experiment, explicitly out of this mission's scope.

Raw logs: `evidence/i790/m60/` (e2e run, warm cycle, static cold, reruns,
production-static probe, ELF facts, standalone proof) +
`measurements.csv`.
