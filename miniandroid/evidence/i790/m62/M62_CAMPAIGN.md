# M62 CAMPAIGN — exhaustive Linux build optimization, artifact-size reduction and knowledge transfer

Branch: `m62/build-optimization` (base `i790/main` @ `4641ebef`, the M61 tip;
21 commits ahead / 0 behind protected `main` @ `04bc25ea` — re-verified by
fetch before any edit). Ordinary-contributor lane: no push to `main` or
`i790/main`; PR at the end. Linux x86_64 ONLY. Host: 2 vCPU, 3.9 GB RAM,
no swap, g++ 14.2.0, GNU Make 4.4.1, GNU ld 2.44, overlay filesystem.

## 0. What this document is

The measured record of the M62 campaign: what was found, fixed, measured,
rejected and left open — with evidence paths for every claim. The finding
dispositions (IMPLEMENTED/TESTED/MEASURED/OBSERVED/PARTIAL/BLOCKED/PENDING/
REJECTED) live in `FINDING_LEDGER.md`; the raw numbers live in
`measurements.csv` and `logs/`.

## 1. Continuity (what M59/M60/M61 delivered — preserved, not repeated)

- M59: the S637/S638 implementation wave + the preserved PARTIAL 118-member
  battery checkpoint (79 PASS / 2 STALE_ARTIFACT_CANDIDATE / 1
  BUILD_INTERRUPTED / 36 PENDING — identity preserved; NEVER merge or
  re-count it as the current battery).
- M60: the support-so shared-Runtime lane (opt-in), the focused selector
  (`dev.py test affected`), the safe sequential runner (one test built/
  run/logged/cleaned at a time; fingerprints; resume), PATCH-20/BP-05
  recovery, the config-stamp wiring. Static stays the DEFAULT.
- M61: anchor output-tracking (11 GCC links per no-op `make all` → 0),
  Static test depfile inclusion, C depfiles for QuickJS + the C shims,
  Make parse-time shell consolidation (no-op 1.081 s → 0.103 s), source
  parity single-pass, CMake duplicate-object elimination, the 4-TU -g0
  contract, runner phase instrumentation, the canonical regression route
  through the runner. M61's battery: 121/122 with the one known
  `m49_wave4_fragment_pipeline_law_test` failure (preserved signature).
- NONE of M59–M61 is on protected `main` — all of it lives on `i790/main`
  (branch-only). M62 continues on the same integration line.

## 2. P0 — persistent per-test objects (the headline fix)

DEFECT: the ordinary Static battery rule compiled `tests/%.cpp` directly
into the final link command — ANY Runtime object change that staled a test
executable RECOMPILED its unchanged test TU.

FIX (commit 68b548c6): `$(BUILDDIR)/tests/obj/<name>.o` persistent objects
(own .d from -MMD -MP, CXX_CONF_STAMP, VERSION_HEADER order-only); the
executable links object + the exact Runtime/QuickJS/thunk closure +
LINK_CONF_STAMP. Test object FIRST on the link line (old object order).

MEASURED A/B (same tree, same host, same 3 tests, same Runtime leaf edit):
- BEFORE: 16.3 s wall, 3 test-TU recompiles (test .cpp on every g++ link
  line), maxrss 696 MB
- AFTER: 2.6 s wall (6.3x), 0 test-TU recompiles (pure links), maxrss 137 MB

GNU MAKE SUBTLETY (found and fixed during adoption): pattern-built objects
that appear only as prerequisites of other pattern rules are INTERMEDIATE
and are DELETED after the link. A pattern `.SECONDARY` does NOT suppress
this on GNU Make 4.4.1; the EXPLICIT enumeration over `tests/*.cpp` does.

## 3. P0 — the dependency-graph proof matrix (all nine scenarios)

See `logs/depgraph/`. S1 leaf edit (exactly 1 object); S2 unrelated edit
(zero unrelated rebuilds, t9 byte-identical); S3 test-private header
(exactly 1 test object + 1 link); S4 Runtime edit (0 test-TU compiles —
the A/B above); S5 shared header (18 core + both test consumers rebuild;
non-consumer t9 relinks only); S6 compiler identity (full 93-object
invalidation); S7 DEV profile isolation (0 production-tree references);
S8 LIBS-only change (0 recompiles + 1 relink); S9 fresh BUILDDIR (0
cross-references). ABI probe: a REAL member-add to DalvikExecutionEngine
planned every dependent for recompile (the M42 stale-ABI failure class
cannot recur through this graph), reverted immediately, rebuilt clean.

Known -n artifact (documented, not a defect): `make -n` over-approximates
the FORCE-driven version-header chain (plans main.o + relink that a real
no-op does not perform). Real no-op `make all`: 3 runs 0.129/0.096/0.096 s,
ZERO external commands.

## 4. P0 — artifact-size reduction (section-level, whole active tree)

Profile (`object_size_ranking.json`): 105 objects, 226.7 MB total, 112 MB
`.debug_*`, 16 objects >5 MB. Production exe was 81.7 MB (67.3 MB debug
sections; .text 9.66 MB).

M62 -g0 EXTENSION (commit 29910a33): the fourteen next-tier >5 MB objects
(the M61-named eight PLUS the next measured tier: manifest_reader,
software_renderer, bitmap_shadow, dialog_shadow, gl_surface_shadow,
arsc_parser). GATE: 14/14 .text/.rodata/.data/.eh_frame BYTE-EQUALITY
(identical codegen). RESULTS: 14-TU compile 112.3→74.5 s (-34%); objects
105.5→4.8 MB; production exe 81.7→48.2 MB (-41%); battery test binaries
~78→47-51 MB each; CORE battery 4/4 + LAW spots 4/4 PASS after adoption.

Deliberately NOT taken: -g0 on the two >5 MB TEST objects (their debug
lands in exactly one binary each — not the battery-wide lever — and test
debuggability stays intact). Next honest headroom: ~75 objects still carry
~58 MB debug (all <5 MB each).

SPLIT-DWARF A/B (opt-in `SPLITDWARF=1`, commit 6ed02e7e): exe 40.2 MB +
53.2 MB .dwo sidecars (93 files) vs 48.2 MB embedded — report BOTH sides:
one exe tree gets smaller, total debug bytes move rather than vanish; the
real win would be BATTERY disk (debug stored once in .dwo instead of 122x
embedded). Kept OPT-IN: gdb is not installed on this host, so end-to-end
.dwo debug usability could not be PROVEN here (the DWARF skeleton
references were verified with readelf: DW_AT_dwo_name present).
Accidental first probe (recorded): `-gsplit-dwarf` WITHOUT `-g` produces
NO debug at all — an all-TU no-debug build links a 14.3 MB exe (the -O2
code-size floor).

## 5. Other build-system defects found and fixed (commit 6ed02e7e)

- Config-stamp parallel write race (4 stamps, fixed `$@.tmp`) — the M61
  comment recorded it as latent; closed with `$@.tmp.$$PPID`.
- M61 PIC-lane "overriding recipe" warnings ×3 — unified into the
  target-specific-CXXFLAGS mechanism (byte-identical object proven,
  `logs/pic_g0_unify_proof.txt`).
- dev.py run-apk: inherited DEV=1/UBSAN=1 could build build_dev but then
  EXECUTE the stale production `./build/miniandroid` — pinned + existence
  check.
- CMake battery parse: missing group / missing test source / duplicate
  names now FATAL_ERROR (was warn+dedupe = silent CTest shrink);
  `CMAKE_CONFIGURE_DEPENDS` on the Makefile (membership edit → automatic
  reconfigure, 123→124 proven); version header always-run write-if-changed
  target (stale-HEAD hazard closed).
- Stale `make test-all -j1` hints (4 sites) → the safe sequential runner.

## 6. Toolchain experiments (P1) — measured, with verdicts

LINKER (pure link, same objects, 3 runs): GNU ld 0.50 s median / lld-19
0.13 s / mold 0.13 s (3.8x); s130_laws_test output BYTE-IDENTICAL from
all three; mold +1.37 MB and lld +0.27 MB per exe. VERDICT: GNU ld KEPT —
the alternatives are not installed on shared hosts, warm links are already
~0.5 s after the size work, and both enlarge binaries. Full data:
`logs/linker_ab_summary.txt`.

CCACHE (BP-05 validation, ccache 4.11.2, cache 27 MB): no-cache clean
418.1 s → cold 411.3 s (fill overhead ≈ neutral) → warm FULL rebuild
17.6 s (23.7x) → second fresh worktree with the same cache 17.5 s
(cross-worktree reuse PROVEN). Stays opt-in exactly as BP-05 documents:
single-TU incremental edits gain NOTHING (the depgraph matrix proves the
.d graph already gates them). Note: ccache 4.11's `--show-stats`
counters here read oddly (2x the real call count); the build logs are the
authoritative record (93 compiles per clean build, verified by object
count).

COMPILER: GCC 14.2 baseline 418.05 s clean. GCC 14.4/15.3/16.2: BLOCKED —
no packages in the configured Debian trixie repos, no root. clang 19.1.7:
PARTIAL — 84/101 objects built, then TWO source-level GCC extensions
block the tree (`constexpr std::log` in scroller_shadow.h:49 — proven
literal patch `2.3582018154259448`; qualified forward declaration
`struct WebViewEngine::Impl;` in webview_engine.cpp:6841 — needs a
definition restructure). Matched-object data: clang objects -56.8% total
(16.7 vs 38.7 MB — mostly DWARF compactness), execution_engine.o +23% at
-g0 (clang -O2 codegen larger on the interpreter TU). VERDICT: GCC 14.2
stays pinned (identity already in every stamp/fingerprint); clang
adoption is a runtime-source portability campaign, not a flag switch.
`logs/clang_ab_summary.txt`.

JOB COUNT: -j2 clean build tree-peak RSS 2.30 GB (safe on 3.9 GB).
-j3 PROBE: cc1plus OOM-KILLED (dmesg: anon-rss 1048 MB, global_oom) with
three concurrent heavy TUs. -j2 remains the default; -j3 is unsafe on
this host class. `logs/j3_probe_*`.

## 7. Workflow measurements (focused + regression)

`python3 dev.py test affected` (Static, DEV profile, warm build_dev tree):
- 1 selected test (test-source edit): 2.1 s (object compile + link + run)
- 3 selected tests (jdk.cpp Runtime edit): 12.6 s — phase split: selector
  ~0.4 s, affected-TU -O0 recompile 8.1 s (dominates; the TU itself),
  3 links + 3 runs ~4.1 s
- 10 selected tests (10 test-source edits): 33.9 s, 10/10 PASS
- cold first run (pays the one-time full -O0 DEV closure): 209.8 s, 3/3
support-so lane: unchanged this campaign (M60 measured 51.8 s warm vs
Static 11.1 s for the 3-test cycle; Static stays the default — the M62
numbers above confirm the same ordering).

FULL REGRESSION (campaign gate): see `logs/battery_full.log` +
`t282_work/canonical_regression/` — the result and its honest
classification are recorded in Section 9.

## 8. Final clean build + fresh CMake build (the required matrix cases)

FINAL CLEAN `make -j2 all` on the final tree (code state = 6ed02e7e;
later commits touch only evidence/docs, no build input): **398.1 s wall**
(user 576.5 s, sys 17.3 s, maxrss 1.27 GB, 102 compiler invocations, exe
48,206,488 B byte-stable). Baseline at campaign start: 418.05 s — the
-20 s delta is the 14-TU -g0 set's compile savings (their sequential
probe saved 37.8 s; at -j2 with link overlap the wall gain is ~20 s).
This CLOSES the M61 open item ("no post-Phase-D end-to-end clean-build
measurement"). The no-op anchor note: this campaign's 3-run no-op mean
0.107 s confirms the M61 CSV mean (0.103 s) — the 0.083 s narrative
number was not reproducible; use the CSV mean.

FRESH CMAKE BUILD (cmake 4.5.1, Release): 380.1 s, exit 0, exe 13.0 MB
(CMake Release carries no -g by design — PATCH-20's -O2 parity holds;
the M62 g0 source-properties are no-ops there and active on the Make
side). CTest membership at BUILD_TESTS=ON: 123 (122 battery + smoke) —
parity intact. The new always-run version-header check: ran during the
build, and a no-op `cmake --build` = 0.1 s with ZERO recompiles (the
write-if-changed contract holds on the CMake side too).

## 8b. Battery impact of the M62 graph (measured during the run)

Each battery member now pays: ONE test-object compile (once per test,
persistent — reused on every later battery/resume with matching
fingerprint) + one 48 MB link (vs the M61 one-step 78 MB compile+link).
The runner's fingerprints incorporate the new make plans — the first
post-M62 battery re-runs members whose plans changed (correct
invalidation), and resumed runs reuse PASS rows exactly as before.

## 9. Regression battery result (the campaign gate run — EXECUTED)

`python3 dev.py test regression` on the final tree: **discovered 122,
121 PASS / 1 FAIL** — the single failure is
`m49_wave4_fragment_pipeline_law_test` with the EXACT documented
pre-existing signature (I3b `getContext answers the CLONED context —
handled=0` + T4 `int-family slots unchanged`), preserved unfixed per the
directive (its root cause was not independently fixed this campaign).

Wall 1157.9 s total; build phase 1143.0 s — which INCLUDES the one-time
541 s full-core rebuild (config-identity transition after the ccache
experiments switched the tree's CXX stamp back to plain g++; not an M62
regression). Excluding that transition: ~602 s for 122
object-compile+link cycles (median 6.0 s per test; binaries 48 MB vs the
M61 78 MB; slowest genuine test build 10 s). execution 1.0 s total;
fingerprint_plan 12.1 s (the known per-test `make -n -B` cost);
min_free disk 3.18 GB (the 48 MB binaries + per-test cleanup left ample
headroom — the M59 9.9 GB-overlay disk-pressure trap did not recur).
M61 comparison (their session): 739 s total / 656.8 s build phase for
one-step 78 MB binaries — same order; both numbers are session-measured,
different trees/hosts states, listed for context only.

Every prior-session PASS row was invalidated correctly (the M62 graph
changed every make plan) — zero stale reuse, zero skipped members.

## 10. What must NOT be repeated (see also #770 / KT-001)

- PCH / Unity builds / Ninja migration / inline-budget experiments —
  rejected by measurement (see #612 history); no new hypothesis here.
- The frozen Dalvik monolith (DALVIK_SPLIT=0) stays known-broken.
- Windows builds — out of scope (blocked platform; zero work done).
- Do not re-run the M59 118-member checkpoint or merge it into the
  current battery identity.
- Do not adopt lld/mold by default on the strength of the pure-link 3.8x
  alone (see the verdict criteria in Section 6).
- Do not -g0 test TUs (reasoning in Section 4).

## 11. Next falsifiable experiments (priority order)

1. Split-DWARF as the BATTERY lane (SPLITDWARF=1 + runner): measure 122
   test binaries' disk (projection ~2.1 GB vs 5.8 GB) and prove .dwo
   debug usability on a host WITH gdb — the one gate this host could not
   run.
2. The -Os / -ffunction-sections + --gc-sections size experiment behind
   the full APK/golden + startup + memory gates (codegen changes; the
   .text byte-equality gate does not apply).
3. The clang portability campaign (2 known source blockers, 1 patch
   proven) — then the full compiler A/B on a complete clang build.
4. The batched make-plan runner optimization (~9.6 s per battery).
5. GCC 14.4/15.3/16.2 comparison when packages become installable.

## NEXT CODER START HERE

> **[M63 update 2026-12-26; reconciled by M64 commit `483fbd98` @ 2026-12-26T16:24:16Z UTC]** PR #791 was
> MERGED into `i790/main` (merge tip `2b439b11`, same tree as this branch's
> head `dc8473c4`) and the M62 claims were independently re-verified. The
> integration branch has since advanced past that merge tip (M63 evidence
> commit `f7729276`; at M64 start `i790/main` stood 26 commits ahead of
> protected `main` `04bc25ea`) — always re-fetch and use the **latest tip**.
> This section is superseded by `../m63/M63_VERIFICATION.md` §7, the
> **authoritative current handoff** — check out `i790/main` at its latest
> tip, never this merged feature branch.

- **Branch / ref to check out**: `m62/build-optimization` (origin, after
  this campaign's push), base `i790/main` @ `4641ebef` (the M61 tip —
  re-fetch and verify before starting; protected `main` stays `04bc25ea`
  and is NOT touched by M59–M62).
- **First verification command** (proves the whole graph in ~30 s):
  `cd miniandroid && make build/tests/s130_laws_test && ./build/tests/s130_laws_test`
  then `git log --oneline -4` — you should see the M62 commits
  (persistent test objects / 14-TU -g0 / defect fixes / evidence).
- **Clean/dirty state**: the delivered branch is CLEAN (everything
  committed; the working tree has no source modifications). Build trees:
  `build/` is fully built at the final tree; `build_dev/` is warm (-O0).
- **Known failures / honest signatures**:
  - `m49_wave4_fragment_pipeline_law_test` FAIL (I3b+T4) — the documented
    pre-existing flake; do NOT "fix" it inside a build campaign.
  - The battery gate line reads 121/122 — that IS the honest green.
- **Relevant issues**: #790 (integration + the two M62 owner work orders,
  comments 8076231985 / 8076237146), #612 (the performance ledger — M62
  results cross-posted), #554 (tier policy — UNCHANGED by M62; no update
  needed), #728/KT-001 (constitution), #770 (rejected-experiment rules).
- **Evidence locations**: `miniandroid/evidence/i790/m62/` —
  M62_CAMPAIGN.md (this file), FINDING_LEDGER.md, measurements.csv,
  object_size_ranking.json, g0_gate_results.json, logs/ (raw build logs,
  A/B logs, depgraph proof matrix, linker/ccache/clang/j3 experiments).
- **Next actions** (priority order — see Section 11): the split-DWARF
  battery lane on a host WITH gdb; the -Os/-ffunction-sections experiment
  behind the full APK/golden gates; the clang portability campaign (2
  known source blockers, 1 patch proven in
  logs/clang_ab_summary.txt); the batched make-plan runner optimization.
- **Restrictions**: no PCH/Unity/Ninja/inline-budget revivals without a
  new falsifiable hypothesis; no Dalvik-monolith revival; no Windows
  builds; do not push to `main` or `i790/main` (PR only — the Main Coder
  owns integration); do not merge the M59 118-member checkpoint into the
  current battery identity; do not adopt lld/mold/ccache/split-dwarf as
  defaults on the strength of this campaign's numbers alone.
