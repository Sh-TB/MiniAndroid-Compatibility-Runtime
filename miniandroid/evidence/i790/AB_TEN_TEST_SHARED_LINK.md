# I790 — The ten-test shared-link A/B (P0-C feasibility gate) — MEASURED, PASSED

Branch `i790/main` (base `04bc25ea` = origin/main). Host
`5.10.134-013.15.kangaroo.al8.x86_64`, 2 vCPU, ~4 GB RAM, g++ 14.2.0.
Source tree: `i790/main` @ `3af28636` (zero C++ runtime-source changes vs
base — build/test infrastructure only, so the Runtime binary contract is
the base contract).

## The three topologies

- **A — static (the default, full-regression gate, UNCHANGED):** each test
  executable compiles its TU and links the full closure — 92 CORE_OBJECTS +
  5 QuickJS + native thunk — into a ~112–114 MB standalone binary.
- **B — dev-so (the existing Wave-8/9 shared-Dalvik path):** each test links
  its TU + the ~76-object STATIC stable core + `-lminiandroid_dalvik`.
- **C — support-so (the NEW P0-C lane):** ONE PIC library
  `build_support_so/libminiandroid_runtime.so` (sha16 `41bed5388131be52`,
  226 MB with -g debug info, SONAME pinned, all system libs DT_NEEDED,
  RUNPATH `$ORIGIN`) carries the ENTIRE test-link closure; each test
  executable links ONLY its own TU + `-lminiandroid_runtime` (+ system libs:
  a test TU may call e.g. libz `adler32` directly — fixed in `3af28636`).
  Test exes are 0.17–7 MB. Rollback: `make support-so-clean`.

## Ten representative LAW tests (real Makefile members; JDK, io_lang,
String, Collections, arrays, stream/storage, dual-store, adapter, sqlite, prefs)

`s239_wave_stack_audit_test, t9_list_indexed_add_test,
s878_keyset_dual_store_law_test, m28_array_type_law_test,
f590_primitive_array_law_test, mutf8_string_pool_test,
s237_append_bounded_law_test, s248_sqlite_cursor_contract_test,
s98_prefs_law_test, s652_arrayadapter_addall_store_law_test`

## Result 1 — end-to-end arm runs (TU compile + link + run; 10/10 rc=0 every arm)

| arm | link+compile ms (min–max) | run ms | binary bytes | notes |
|---|---|---|---|---|
| A static | 1425–7935 | 6–12 | 112.3–114.6 MB | shas match the prior rep1/rep2 sessions on the 8 deterministic tests |
| B dev-so | 1286–8250 | 7–14 | 107.1–109.1 MB | ~same wall time as A — the static stable core still dominates every link |
| C support-so | 488–6999 | 4–11 | 0.17–7.05 MB | the residual time is the test TU's own -O2 compile; the LINK is no longer the cost |

Full CSVs: `run/i790/static_arm3/summary.csv`, `run/i790/devso_arm/summary.csv`,
`run/i790/supportso_arm/summary.csv` (+ per-test build/run logs).

## Result 2 — PURE LINK decomposition (TU precompiled to .o; only the link timed;
each arm's EXACT `make -n` link line)

| test | A static ms | B dev-so ms | C support-so ms |
|---|---|---|---|
| s239_wave_stack_audit_test | 870 | 876 | 158 |
| t9_list_indexed_add_test | 872 | 829 | 74 |
| s878_keyset_dual_store_law_test | 903 | 900 | 181 |
| m28_array_type_law_test | 938 | 913 | 173 |
| f590_primitive_array_law_test | 943 | 900 | 174 |
| mutf8_string_pool_test | 917 | 892 | 148 |
| s237_append_bounded_law_test | 936 | 918 | 179 |
| s248_sqlite_cursor_contract_test | 990 | 924 | 151 |
| s98_prefs_law_test | 921 | 863 | 138 |
| s652_arrayadapter_addall_store_law_test | 878 | 909 | 181 |
| **mean** | **917** | **892 (−2.7%)** | **156 (−83%, 5.9×)** |

**The B arm proves the #790 analysis**: widening dev-so to LAW tests alone
removes NO repeated stable-core link (892 ms vs 917 ms — noise). **The C arm
removes it**: 5.9× faster per-link, and each test binary drops from
~112–114 MB to 0.17–7 MB (~34 MB for all ten + one 226 MB shared lib, vs
~1.13 GB for ten static test binaries — decisive under the ~10 GB disk law).

## Result 3 — warm edit cycle (the loop P0-C exists for)

Touch `src/dex/dalvik_bridge_domain_io_lang.cpp` (a real S637-class edit):

- **C lane**: 1 PIC recompile (~41.4 s at -O2, the same order as the static
  lane's compile of that TU) + **.so relink 1.87 s** (measured, all 98 PIC
  objects present) + **0.16 s per test link**.
- **A lane**: 1 recompile (~same) + **0.92 s per test link** (× every battery
  member the run rebuilds).

Break-even ≈ 3–4 focused tests; at the full 114-member LAW battery the C lane
saves ~85 s of pure link time per pass plus ~12 GB of transient test-binary
disk. One-time PIC build cost (cold, this host, -j2): **~19 min** for the
98 PIC objects + .so (measured: build ran 17:12→17:31); the static tree build
is ~8–9 min for comparison. The PIC cost is paid ONCE per worktree, not per
edit.

## Result 4 — equivalence and safety validation (all MEASURED)

1. **Exact result equivalence**: 8/10 tests' stdout sha256 is byte-identical
   across ALL THREE arms AND across sessions (rep1/rep2/arm3). The other two
   (`m28_array_type_law_test`, `f590_primitive_array_law_test`) print
   run-varying values even between repeated runs of the SAME static arm
   (three different shas in three static runs) — inherent output
   non-determinism, not a lane difference; both PASS (rc=0) in every arm.
2. **Standalone execution**: every C-arm run executed from cwd `/tmp` with
   `LD_LIBRARY_PATH` unset — rpath `$ORIGIN/..` resolves the .so; 10/10 rc=0.
3. **Process isolation**: `t9` + `s98` launched CONCURRENTLY as separate
   processes — both rc=0, outputs byte-identical to their sequential runs
   (`1e865adce5c9e1a8`, `c28d98b2d653d267`).
4. **ELF facts** (`run/i790/supportso_arm/elf_facts.txt`): SONAME
   `libminiandroid_runtime.so`; RUNPATH `$ORIGIN`; 16 direct DT_NEEDED system
   libs (z, jpeg, stdc++, sqlite3, ssl, crypto, mpg123, sndfile, webp,
   freetype, harfbuzz, fribidi, png, m, gcc_s, c); test exes DT_NEEDED =
   the .so + system libs only. No circular DSO reference (single .so).
5. **Static path unchanged**: arm A ran on the SAME tree at the SAME commit
   and reproduced rep1/rep2 results; `make -n all` default-path transcript
   unchanged by the lane (the lane is purely additive; `support-so-clean`
   removes `build_support_so/` entirely).

## The one defect found and fixed during the A/B (`3af28636`)

`mutf8_string_pool_test` LINK_FAILED in the first C-arm pass: its TU calls
libz `adler32` DIRECTLY, and a test executable's direct call is NOT resolved
from the .so's transitive DT_NEEDED set ("DSO missing from command line").
Fix: the support-so test rule keeps `$(LIBS) $(FONTS_LIBS)` on the link line.
After the fix: 10/10.

## Decision recorded

The ten-test gate PASSED with a real, measured gain (5.9× link, −83%; test
binaries −94…−99.8%). Per the #790 time-box, expansion beyond the ten-test
gate (wiring `SUPPORT_SO_TESTS` into the focused loop / `dev.py`, or the full
LAW battery on the C lane) is the owner's next decision, not silently done
here. The STATIC path remains the default and the full-regression gate.

Evidence: `run/i790/{static_arm3,devso_arm,supportso_arm,pure_link}/`
(scripts: `scripts/i790_static_arm3.sh`, `i790_devso_arm.sh`,
`i790_supportso_arm.sh`, `i790_pure_link.sh` in the campaign scripts dir).
