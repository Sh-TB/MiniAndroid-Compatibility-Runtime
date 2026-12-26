# M63 — Main-Coder reconciliation & independent verification of M62 (PR #791)

**Date**: 2026-12-26 (verification runs 04:57–05:41; closeout published later the same day after a session interruption).
**Role**: Main Coder (integration owner). Ordinary-contributor restrictions from M62 do not apply to the *merge* itself; the M62 work was still delivered as PR #791 and reviewed before merging.
**Subject**: PR #791 (`m62/build-optimization` → `i790/main`) — body reconciliation, merge, and an independent re-verification of the M62 claims from raw reproduction logs.
**Verified tree**: `9e615fbe274ae3e3b83bad7f6cd814debcf6341b` — the *identical* tree object of both the PR head `dc8473c4` and the post-merge `i790/main` tip `2b439b110fd9` (checked via the GitHub API), so every verification below applies verbatim to the merged integration branch.
**Protected refs**: `main` stays `04bc25ea` — untouched by M59–M63.

## 1. Phase 1.1 — PR #791 body reconciliation (executed, read-back verified)

The delivered branch carries **4 commits** (`68b548c6` P0-A persistent test objects, `29910a33` P0-D 14-TU `-g0`, `6ed02e7e` P0-E defect fixes, `dc8473c4` evidence), but the PR body said "5 commits". Root cause: the count reflected the five M62 *work packages* (P0-A, P0-B dependency-proof matrix, P0-C stale-ABI probe, P0-D, P0-E); P0-B and P0-C were verification-only and required no source changes, so they were folded into the P0-A commit and the evidence commit. The body was corrected to "4 commits" with an inline reconciliation note (visible on the PR). Read-back verified the edit landed.

## 2. Merge record

PR #791 merged (rebase) into `i790/main` at 2026-12-26T05:27:13Z. Post-merge `i790/main` tip = `2b439b110fd9`, tree `9e615fbe` (identical content to the PR head), **25 commits ahead** of protected `main` (`04bc25ea`), 0 behind. Merged commits on `i790/main`: `46648141` (P0-A), `b79c0255` (P0-D), `791638ec` (P0-E), `2b439b11` (evidence).

## 3. Phase 1.2 — dependency-graph matrix, independently reproduced

All runs on the checkout of the merged content. Raw logs: `depgraph/` in this directory. Real runs for S1–S4; dry-run plan proofs for S5–S9 and the ABI probe.

| # | Scenario | Method | Reproduced result | Verdict |
|---|----------|--------|-------------------|---------|
| S1 | Leaf source edit (`src/dex/mutf8.cpp`, comment) | real `make -j2 build/tests/t9_anim_exec_test` | exactly **1 object compile** (`build/dex/mutf8.o`), **0 test-TU compiles**, 1 relink | PASS |
| S2 | Unrelated edit (`src/gles/pgl_backend.cpp`) + full `make -j2 all` | real | **1 object compile** in the whole tree; `t9_anim_exec_test` SHA-256 `2ae2d7a5…b3ec` **byte-identical** before/after | PASS |
| S3 | Test-private header (`src/dex/anim_exec_law.h`) | real | exactly **1 test-object compile** (`build/tests/obj/t9_anim_exec_test.o`) + **1 link** | PASS |
| S4 | Runtime edit → 3 reference tests | real | **1 core compile, 0 test-TU compiles, exactly 3 relinks** (`t9`, `s652`, `s239`) — the M62 headline, independently confirmed | PASS |
| S5 | Shared-header dependents (dry) | `make -n` | **20 core + 2 test-TU** dependents planned; `.d` reverse closure = 20 | PASS |
| S6 | Compiler identity → `CXX=g++-13` (dry) | `make -n` | **93 planned compiles** (92 core + 1 test TU) = **full invalidation**; `clang++` extension probe: 93 planned compiles, same shape | PASS * |
| S7 | `DEV=1` isolation (dry) | `make -n` | **0 references** to production `build/` paths in the DEV plan | PASS |
| S8 | `LIBS`-only change | dry **and real** | real run: **0 recompiles**, straight to the single relink command | PASS * |
| S9 | Fresh `BUILDDIR` (dry) | `make -n` | **0 references** to the default `build/` | PASS |
| ABI | Member-add to `DalvikExecutionEngine` (`dalvik_engine_impl.h`) (dry) | `make -n` | **93 planned compiles = every dependent TU** in the target closure (92 core + 1 test TU) recompiles → stale member offsets impossible (the M42 stale-ABI class cannot recur); tree restored and rebuilt clean afterwards (`abi_restore.log`) | PASS |

\* S6 and S8 initially *looked* like failures. Both were **counting/method artifacts of this verification probe itself, not build defects** — the postmortem matters for the next verifier:

- **S6 artifact**: the probe's counter matched `^g\+\+ ` (with a trailing space), which does not match `g++-13 …`. The raw plan (`s6_t9.dry`) contains 93 `g++-13 … -c -o …` lines plus 1 link — full invalidation, as required. Lesson: match the compiler *command prefix*, not a literal `g++ `.
- **S8 artifact**: the S6 step's cleanup ran `rm -f build/.config/cxx_*.stamp` against the *real* tree, and a dry run cannot recreate the stamp. Every object therefore looked stale to the *next* dry plan (`s8_t9.dry` → 93 spurious compiles). The follow-up **real** run (`s8_real.log`) shows the truth: no compile commands at all — make goes straight to the relink. The `WebPGetInfo/WebPDecodeRGBA/WebPFree` undefined references in that log are the probe's own doing: its `LIBS` replacement omitted `-lwebp -lwebpdemux` while `MINIANDROID_HAVE_WEBP` is defined (the default LIBS, visible in `s4_restore.log`, does include them). Build-graph behavior — relink-only — is correct.
- Minor: the S3 verdict line said "links=2" because the loose link regex also matched the object-compile line; the raw log shows exactly 1 compile + 1 link.

## 4. Phase 2 — three clean-build verifications (merged tree `9e615fbe`)

Raw logs: `logs/` in this directory. Host: 2 vCPU, ~3.9 GB RAM, Debian trixie, g++ 14.2.0, GNU Make 4.4.1.

| Build | Wall | User / Sys | Peak RSS | Exit |
|-------|------|-----------|----------|------|
| Clean production `make -j2 all` | **396.8 s** | 572.9 s / 18.3 s (149% CPU) | 1,295,828 KB (~1.24 GB) | 0 |
| Fresh CMake (Release) | **420.4 s** | — | 1,297,044 KB | 0 |
| `SPLITDWARF=1` lane (`build_sd/`) | **398.2 s** | — | 1,296,804 KB | 0 |

The clean-build figure **replicates** M62's reported final clean build (398.1 s) within noise, on an independently cloned tree. The CMake build log shows the M62 audit-#4E version-header check line (`Checking version/commit header (regenerates on VERSION/HEAD change; M62 audit #4E)`), i.e. the merged M62 CMake fixes are present and working. The split-DWARF opt-in lane completes `Build complete: build_sd/miniandroid` — the lane builds clean end-to-end.

## 5. Phase 3.1 — focused-selector verification matrix (17 dry-run scenarios)

Raw logs: `selector/`. Every scenario ran `dev.py test affected --dry-run` and printed per-test selection reasons.

| Change | Selected | Behavior class |
|--------|----------|----------------|
| single Runtime TU (`dalvik_bridge_domain_jdk.cpp`) | **3** | semantic family (`s239_wave_stack_audit` [FAMILY jdk_bridge_collections — shared bridge-stack dispatch], `s652_arrayadapter_addall_store_law`, `t9_list_indexed_add`) |
| two Runtime TUs (+ `execution_engine.cpp`) | 114 | escalation to FULL LAW tier, per-test reasons |
| frequent shared header (`dalvik_engine_impl.h`) | 114 | `.d` reverse closure = 19 TUs + 2 direct test consumers; TUs without dedicated tests escalate to module families / FULL LAW, every selection carries a reason |
| layout-sensitive header (`shadow_view_types.h`) | 114 | conservative, reasoned |
| `Makefile` | 114 | conservative, reasoned |
| test-private header (`anim_exec_law.h`) | **1** | owning test only |
| test source single / multi | **1** / **2** | exact |
| staged / unstaged git change (`mutf8.cpp`) | 3 / 3 | git-state ingestion works, same selection either way |
| untracked new source / untracked test | 9 / 1 | exact |
| `s637` path patterns | 2 / 9 | pattern matching works |
| compiler stamp / link stamp / `selection.py` | **0** (+note) | build-config-only paths select no tests, note explains why |

Every dry run ends with the standing reminder that focused mode only *supplements* the full regression (`dev.py test regression`, 114 TEST_LAW members) which gates merges. No over-selection without a printed reason was observed anywhere in the matrix.

## 6. Honesty record — what this verification is and is not

- Every number above is taken from the raw logs in this directory; nothing was re-measured or invented during the closeout.
- The M63 session was **interrupted** after Phase 3.1 (2026-12-26 ~05:41): local verification was complete, but the evidence had not been committed and no GitHub record of the verification existed. This closeout (later on 2026-12-26) reconstructs the record from the preserved logs and publishes it. No further M63 phases existed or were executed.
- Not verified here (unchanged from M62's own evidence, not re-run): the full 122-member regression battery (M62 ran it: 121 PASS / 1 pre-existing documented flake `m49_wave4_fragment_pipeline_law_test`), the ccache/linker A/B numbers, and the clang 84/101-object portability result. Those remain recorded in `evidence/i790/m62/`.
- The two probe artifacts (S6/S8) are documented above *because* an incomplete read of the verdict files would have mis-reported them as build defects. The verdict `.txt` files are preserved unmodified; this document supersedes their two anomalous lines with the raw-log analysis.

## 7. NEXT CODER START HERE (M63 update — supersedes the M62 section below it in `../m62/M62_CAMPAIGN.md`)

- **Branch / ref to check out**: `i790/main` @ **`2b439b110fd9`** (contains all of M59–M63; 25 commits ahead of protected `main` @ `04bc25ea`, which stays untouched). The M62 branch `m62/build-optimization` is merged — do not build on it.
- **First verification commands** (~10 min cold, seconds warm):
  `cd miniandroid && make -j2 build/tests/s130_laws_test && ./build/tests/s130_laws_test` then
  `git log --oneline -6` — you should see the m62 merge block (`2b439b11` evidence … `46648141` P0-A) on top of the M61 block (`4641ebef` …).
  Fast dependency-graph sanity check (~30 s warm): edit a comment in `src/dex/mutf8.cpp`, `make -j2 build/tests/t9_anim_exec_test` — exactly 1 compile + 1 link (S1 in this document).
- **Clean/dirty state**: integration branch is clean; `build/` at the final M62 tree; `build_dev/` warm (`-O0`); `build_sd/` is the split-DWARF lane (opt-in, not default).
- **Known failures / honest signatures**: the battery gate reads **121/122** — `m49_wave4_fragment_pipeline_law_test` FAIL (I3b+T4) is the documented pre-existing flake; do not "fix" it inside a build campaign. That IS the honest green.
- **Relevant issues**: #790 (integration ledger — M62 delivery comment + this M63 closeout), #612 (performance ledger — M62 results + M63 replication), #554 (tier policy — UNCHANGED by M62/M63), #728/KT-001 (knowledge-transfer constitution), #770 (rejected-experiment rules).
- **Evidence locations**: `miniandroid/evidence/i790/m63/` (this document, `depgraph/`, `selector/`, `logs/`, `MANIFEST.md`) and `../m62/` (campaign record, finding ledger, measurements, size rankings, g0 gate).
- **Next actions** (unchanged from M62 §11, now on the integration branch): split-DWARF battery lane on a host WITH gdb; `-Os`/`-ffunction-sections` behind full APK/golden gates; the clang portability campaign (2 known source blockers, one patch proven in `../m62/logs/clang_ab_summary.txt`); batched make-plan runner optimization.
- **Restrictions**: no PCH/Unity/Ninja/inline-budget revivals without a new falsifiable hypothesis; no Dalvik-monolith revival; no Windows builds; **do not push to `main`** (protected); `i790/main` is Main-Coder-owned — ordinary contributors deliver PRs against it; do not adopt lld/mold/ccache/split-DWARF as defaults on this campaign's numbers alone; never delete or "clean up" evidence directories.

## 8. File manifest

See `MANIFEST.md` (generated at closeout; lists every preserved verification artifact with sizes).
