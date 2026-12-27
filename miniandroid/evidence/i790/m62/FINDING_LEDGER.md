# M62 FINDING LEDGER — every active-path audit disposition

Legend: IMPLEMENTED / TESTED / MEASURED / OBSERVED / PARTIAL / BLOCKED / PENDING / REJECTED.
Scope: 100% of the ACTIVE Linux build paths (Part 1 §1 list). Windows: out of
scope per directive (blocked platform, script frozen as-is, zero work performed).

## A. Findings FIXED in this campaign (with evidence)

| # | Finding | Status | Fix | Evidence |
|---|---|---|---|---|
| A1 | Static test rule recompiled unchanged test TUs on every Runtime-object-driven relink (the headline P0) | IMPLEMENTED + TESTED + MEASURED | persistent `build*/tests/obj/<name>.o` + own .d + CXX stamp; link-only relink (commit 68b548c6) | 16.3s→2.6s for a 3-test cycle; 0 test-TU compiles after Runtime edit |
| A2 | Test depfiles at the old location after the object split; runner + selector paths | IMPLEMENTED + TESTED | include/runner/selection/mocks all moved to `tests/obj/<name>.d` (68b548c6) | 35/35 runner, 69/69 selector (+1 new M62-shape test), 16/16 CLI |
| A3 | GNU Make deleted the pattern-built test objects as INTERMEDIATE files after linking | IMPLEMENTED + TESTED | `.SECONDARY` explicit enumeration over tests/*.cpp (pattern .SECONDARY does NOT work on GNU Make 4.4.1 — verified both ways) | `make -n` before/after; depgraph logs |
| A4 | M61 leftover: 3× "overriding recipe" warnings in the support-so PIC lane | IMPLEMENTED + TESTED | unified target-specific CXXFLAGS mechanism; byte-identical object proven | logs/pic_g0_unify_proof.txt |
| A5 | Config-stamp parallel write race (4 stamps, fixed `$@.tmp` name) | IMPLEMENTED | unique `$@.tmp.$$PPID` (6ed02e7e) | same fix class as M61's anchor stamp |
| A6 | dev.py run-apk inherited DEV/UBSAN env → could execute stale `./build/miniandroid` after building build_dev | IMPLEMENTED + TESTED | pinned `DEV= UBSAN=` command-line overrides + existence check | dev.py (68b548c6) |
| A7 | CMake: missing TEST_* group / missing test source / duplicate names only warned + deduped (silent CTest battery shrink) | IMPLEMENTED + TESTED | FATAL_ERROR on all three; negative tests exercised | CMakeLists (68b548c6); neg-test logs |
| A8 | CMake: Makefile battery edits did not re-configure an existing tree (file(READ) invisible to the scanner) | IMPLEMENTED + TESTED | `CMAKE_CONFIGURE_DEPENDS`; 123→124 member auto-reconfigure proven | session log + CMakeLists |
| A9 | CMake: version header could keep a STALE git HEAD across commit switches in a reused binary dir | IMPLEMENTED + TESTED | always-run write-if-changed target (BYPRODUCTS) | CMakeLists (68b548c6) |
| A10 | Stale user hints telling coders to run `make test-all -j1` (pre-links all 122 binaries) | IMPLEMENTED + TESTED | 4 sites updated to name the safe sequential runner | dev.py/selection.py (6ed02e7e) |
| A11 | Object/binary debug mass: 14 more objects >5MB carried ~54 MB of debug into EVERY static link | IMPLEMENTED + TESTED + MEASURED | M61-precedent -g0 contract, 14/14 .text byte-equality gate (29910a33) | exe 81.7→48.2 MB; battery binaries 78→~48 MB |
| A12 | First split-DWARF attempt trap: `-gsplit-dwarf` is a MODE, not a level (substituting it for `-g` silently produced NO debug) | OBSERVED + FIXED in hook | keep `-g`, add the mode (6ed02e7e) | logs/splitdwarf_build.* (empty 208B .dwo files) |

## B. Measured experiments — verdicts

| # | Experiment | Result | Verdict |
|---|---|---|---|
| B1 | Linker A/B (bfd vs lld-19 vs mold; same objects, 3 runs) | bfd 0.50s / lld 0.13s / mold 0.13s median; s130 output BYTE-IDENTICAL all three; mold +1.37MB, lld +0.27MB per exe | MEASURED; GNU ld KEPT as default (tools not on shared hosts; warm links already 0.5s post-size-work; bigger binaries). Revisit if battery link time re-dominatees |
| B2 | ccache cold/warm/cross-worktree (BP-05 validation) | cold 411.3s (≈ no-cache 418.1s) / warm full rebuild 17.6s (23.7×) / 2nd worktree 17.5s; cache 27MB | MEASURED; opt-in as BP-05 documents (single-TU edits gain nothing — depfiles gate them, proven in depgraph matrix) |
| B3 | SPLITDWARF=1 opt-in build | exe 40.2MB + 53.2MB .dwo sidecars (vs 48.2MB embedded); tree 161.9MB; battery-disk candidate | MEASURED; kept OPT-IN only (gdb not available on this host to prove .dwo debug usability end-to-end) |
| B4 | All-no-debug floor (accidental probe) | exe 14.3MB, tree 46.2MB | OBSERVED (the -O2 code-size floor; not a workflow) |
| B5 | -j3 concurrency | cc1plus OOM-KILLED (dmesg: anon-rss 1048MB, global_oom) at 3 concurrent heavy TUs | MEASURED; -j2 stays the default (peak 2.30GB tree RSS at -j2 on 3.9GB host) |
| B6 | Compiler versions GCC 14.4 / 15.3 / 16.2 | not installable (no packages in the configured Debian trixie repos; no root to build from source) | BLOCKED (exact reason recorded; clang-19 measured instead) |

## C. Verified-correct paths (audit dispositions, no defect)

| # | Path | Disposition |
|---|---|---|
| C1 | Make production all/clean/no-op/incremental (incl. alternate BUILDDIR, DEV/UBSAN) | VERIFIED (S1/S2/S6/S7/S8/S9 probes + no-op 3×0.10s) |
| C2 | Direct Make test targets (CORE/HOSTILE/LAW + s225m special rule + standalone probes) | VERIFIED (test-core 4/4; s225m built; battery-seq path unchanged) |
| C3 | dev.py test affected (selector + compile + both link modes) | VERIFIED via self-tests (16/16 + 69/69) + the new .d shape mappings; focused timing matrix in M62_CAMPAIGN.md |
| C4 | dev.py test regression (parity → sequential runner → ledger verdict) | VERIFIED: full battery executed this campaign (see M62_CAMPAIGN.md) |
| C5 | CMake default runtime + BUILD_TESTS=ON + CTest membership | VERIFIED (configure + membership 123; hard-fails + auto-reconfigure proven) |
| C6 | support-so / dev-so lanes (cold cost, reuse, invalidation, standalone) | VERIFIED unchanged (M60/M61 contracts intact; PIC -g0 mirror unified A4) |
| C7 | Compiler/linker config stamps, generated headers, anchors, shims, QuickJS, manifest parity, depfiles | VERIFIED (stamps race-fixed; anchors M61 output-tracked; parity single-pass M61) |
| C8 | Windows cross-build script | OUT OF SCOPE (blocked platform per owner; no work performed; script untouched) |

## D. Remaining headroom (honest, NOT taken this campaign)

| # | Candidate | Why not taken |
|---|---|---|
| D1 | Next -g0 tier (~75 objects still carry ~58MB debug; all <5MB each) | diminishing per-object returns; the split-DWARF lane covers the debug-preserving variant |
| D2 | -Os / -ffunction-sections + --gc-sections / ICF / LTO | CHANGES CODEGEN (fails the .text byte-equality gate by definition); requires the full APK/golden + startup + memory gates; not a build-graph fix. Recorded as the next falsifiable size experiment with exact guardrails |
| D3 | Batched make plan in the runner (~9.6s/battery fingerprint_plan) | M61 documented; runner contract change needs its own campaign |
| D4 | GCC 14.4/15.3/16.2 comparison | BLOCKED (packages unavailable; see B6) |

## E. End-of-campaign gate results

| Gate | Result |
|---|---|
| Full regression (122, sequential runner) | 121 PASS / 1 FAIL (m49_wave4 — the documented pre-existing I3b+T4 signature, preserved) |
| Final clean make -j2 all | 398.1 s, exit 0, exe 48,206,488 B (baseline at campaign start: 418.05 s / 81.7 MB) |
| Fresh CMake Release build | 380.1 s, exit 0, exe 13.0 MB; CTest membership 123 (BUILD_TESTS=ON) |
| CMake no-op rebuild | 0.1 s, zero recompiles, version check runs (write-if-changed) |
| Focused workflows (warm DEV tree) | 1 test 2.1 s / 3 tests 12.6 s / 10 tests 33.9 s — all PASS |
| Infrastructure self-tests | CLI 16/16, selector 69/69 (+1 new M62 test), runner 35/35 |
| Dependency-graph matrix | 9/9 scenarios + ABI probe PASS (logs/depgraph/) |
| -g0 extension gate | 14/14 .text byte-equality; CORE 4/4 + LAW spots 4/4 after adoption |

## F. Honest scope statement

100% of the ACTIVE Linux build paths in the Part 1 §1 list have an explicit
disposition (Section C). This is NOT a claim that all conceivable defects
are absent: the split-DWARF debug-usability gate could not run (no gdb on
this host), the GCC 14.4/15.3/16.2 comparison is BLOCKED (packages), the
clang build is PARTIAL (2 source-level blockers), and the -Os/codegen
size tier is deliberately deferred behind the full APK/golden gates.
