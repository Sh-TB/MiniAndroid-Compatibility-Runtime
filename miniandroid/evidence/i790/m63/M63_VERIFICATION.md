# M63 — Main-Coder reconciliation & independent verification of M62 (PR #791)

**Date**: 2026-12-26 (verification runs 04:57–05:41; closeout published later the same day after a session interruption).
**Role**: Main Coder (integration owner). Ordinary-contributor restrictions from M62 do not apply to the *merge* itself; the M62 work was still delivered as PR #791 and reviewed before merging.
**Subject**: PR #791 (`m62/build-optimization` → `i790/main`) — body reconciliation, merge, and an independent re-verification of the M62 claims from raw reproduction logs.
**Verified tree**: `9e615fbe274ae3e3b83bad7f6cd814debcf6341b` — the *identical* tree object of both the PR head `dc8473c4` and the post-merge `i790/main` tip `2b439b110fd9` (checked via the GitHub API), so every verification below applies verbatim to the merged integration branch.
**Protected refs**: `main` stays `04bc25ea` — untouched by M59–M63.

> **M64 correction record (commit `483fbd98`, 2026-12-26T16:24:16Z UTC)** — this document was corrected by the
> M64 evidence-integrity task (ordinary-contributor branch
> `m64/handoff-integrity`, delivered as a PR against `i790/main`, NOT merged
> by its author): §7 handoff refreshed (tip `f7729276`, 26/0 — the M63 text
> still pointed at the merge tip `2b439b11` and "25 ahead"); S8 reclassified
> **PARTIAL** (the real probe's link exited unsuccessfully — invalid `LIBS`
> replacement; the 0-recompile/1-relink observation stands); S6 explicitly
> labeled a dry-run planning proof; §2 annotated as merge-time state;
> `MANIFEST.md` regenerated with full 64-hex SHA-256 checksums. No raw log
> was modified. The M63 evidence commit `f7729276` was published directly
> to `i790/main`; per the owner's contributor policy that branch is
> Main-Coder-only, and that direct publication is recorded as a process
> violation (history left intact, nothing rewritten).
>
> **Date-convention correction (M65 PHASE 0, follow-up commit on `i790/main`)** —
> the M64 date labels in this document, `../m62/M62_CAMPAIGN.md` and
> `MANIFEST.md` originally read "2026-12-27": a UTC+8 local-calendar convention
> (the canonical M64 commit timestamp `2026-12-26T16:24:16Z` UTC equals
> `2026-12-27T00:24:16+08:00`). They are normalized here to the canonical UTC
> timestamp. PR #792 was rebase-merged into `i790/main` (integrated copy
> `fc01b703`; the published branch commit `483fbd98` is untouched — not amended,
> not rewritten); `MANIFEST.md`'s checksum/size entry for this file is
> regenerated to match this edit. Evidence timestamps use UTC from here on.


## 1. Phase 1.1 — PR #791 body reconciliation (executed, read-back verified)

The delivered branch carries **4 commits** (`68b548c6` P0-A persistent test objects, `29910a33` P0-D 14-TU `-g0`, `6ed02e7e` P0-E defect fixes, `dc8473c4` evidence), but the PR body said "5 commits". Root cause: the count reflected the five M62 *work packages* (P0-A, P0-B dependency-proof matrix, P0-C stale-ABI probe, P0-D, P0-E); P0-B and P0-C were verification-only and required no source changes, so they were folded into the P0-A commit and the evidence commit. The body was corrected to "4 commits" with an inline reconciliation note (visible on the PR). Read-back verified the edit landed.

## 2. Merge record

PR #791 merged (rebase) into `i790/main` at 2026-12-26T05:27:13Z. Post-merge `i790/main` tip = `2b439b110fd9`, tree `9e615fbe` (identical content to the PR head), **25 commits ahead** of protected `main` (`04bc25ea`), 0 behind. *(Merge-time state. The branch advanced afterwards — the M63 evidence commit `f7729276` made it 26/0; §7 carries the current values.)* Merged commits on `i790/main`: `46648141` (P0-A), `b79c0255` (P0-D), `791638ec` (P0-E), `2b439b11` (evidence).

## 3. Phase 1.2 — dependency-graph matrix, independently reproduced

All runs on the checkout of the merged content. Raw logs: `depgraph/` in this directory. Real runs for S1–S4 and the S8 probe (whose link exited unsuccessfully — see its row); dry-run plan proofs for S5–S9 and the ABI probe.

| # | Scenario | Method | Reproduced result | Verdict |
|---|----------|--------|-------------------|---------|
| S1 | Leaf source edit (`src/dex/mutf8.cpp`, comment) | real `make -j2 build/tests/t9_anim_exec_test` | exactly **1 object compile** (`build/dex/mutf8.o`), **0 test-TU compiles**, 1 relink | PASS |
| S2 | Unrelated edit (`src/gles/pgl_backend.cpp`) + full `make -j2 all` | real | **1 object compile** in the whole tree; `t9_anim_exec_test` SHA-256 `2ae2d7a5…b3ec` **byte-identical** before/after | PASS |
| S3 | Test-private header (`src/dex/anim_exec_law.h`) | real | exactly **1 test-object compile** (`build/tests/obj/t9_anim_exec_test.o`) + **1 link** | PASS |
| S4 | Runtime edit → 3 reference tests | real | **1 core compile, 0 test-TU compiles, exactly 3 relinks** (`t9`, `s652`, `s239`) — the M62 headline, independently confirmed | PASS |
| S5 | Shared-header dependents (dry) | `make -n` | **20 core + 2 test-TU** dependents planned; `.d` reverse closure = 20 | PASS |
| S6 | Compiler identity → `CXX=g++-13` (dry) | `make -n` | **93 planned compiles** (92 core + 1 test TU) = **full invalidation**; `clang++` extension probe: 93 planned compiles, same shape | PASS * |
| S7 | `DEV=1` isolation (dry) | `make -n` | **0 references** to production `build/` paths in the DEV plan | PASS |
| S8 | `LIBS`-only change | dry plan + real probe | **0 recompile commands** observed before the link; the link itself **exited unsuccessfully** (probe's invalid `LIBS`, see below); relink-only plan corroborated by `s8_t9_v2.dry` | **PARTIAL** * |
| S9 | Fresh `BUILDDIR` (dry) | `make -n` | **0 references** to the default `build/` | PASS |
| ABI | Member-add to `DalvikExecutionEngine` (`dalvik_engine_impl.h`) (dry) | `make -n` | **93 planned compiles = every dependent TU** in the target closure (92 core + 1 test TU) recompiles → stale member offsets impossible (the M42 stale-ABI class cannot recur); tree restored and rebuilt clean afterwards (`abi_restore.log`) | PASS |

\* S6 and S8 initially *looked* like failures. Both were **counting/method artifacts of this verification probe itself, not build defects** — the postmortem matters for the next verifier:

- **S6 artifact**: the probe's counter matched `^g\+\+ ` (with a trailing space), which does not match `g++-13 …`. The raw plan (`s6_t9.dry`) contains 93 `g++-13 … -c -o …` lines plus 1 link — full invalidation, as required. Lesson: match the compiler *command prefix*, not a literal `g++ `. S6 is a **dry-run planning proof only — no alternative compiler was ever executed** (`make -n` prints the plan; it does not run `g++-13` or `clang++`).
- **S8 artifact**: the S6 step's cleanup ran `rm -f build/.config/cxx_*.stamp` against the *real* tree, and a dry run cannot recreate the stamp. Every object therefore looked stale to the *next* dry plan (`s8_t9.dry` → 93 spurious compiles). The follow-up **real** probe (`s8_real.log`) establishes the dependency-graph observation: **zero compile commands — make proceeds straight to the single relink**. That relink, however, **exited unsuccessfully** (`make` Error 2; `ld` undefined references `WebPGetInfo` / `WebPDecodeRGBA` / `WebPFree`): the probe's `LIBS` replacement omitted `-lwebp -lwebpdemux` while `MINIANDROID_HAVE_WEBP` is defined — an invalid library list (the default `LIBS`, visible in `s4_restore.log`, includes both). **Honest classification (set by M64): the invalidation behavior is OBSERVED (0 recompiles, 1 relink); successful completion of the test-executable link was NOT demonstrated by this probe — the probe was incomplete because its library replacement was invalid.** The restored-tree dry plan (`s8_t9_v2.dry`) corroborates the relink-only plan (0 compiles, 1 link). The raw log is preserved unchanged.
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
- **M63 did NOT rerun the complete 122-member regression battery** — the 121/122 figure is M62's campaign run (evidence in `../m62/`); M63 verified dependency-graph, clean-build and selector behavior only.
- **M64 (commit `483fbd98`, 2026-12-26T16:24:16Z UTC) corrections to this document** (ordinary-contributor PR, evidence-only): §7 handoff values refreshed to the freshly verified remote state (`f7729276`, 26/0); S8 reclassified PARTIAL with the link failure stated plainly; S6 relabeled a dry-run planning proof and S3 kept explicit (1 compile + 1 link, not two links); §2 annotated as merge-time state; `MANIFEST.md` regenerated with full 64-hex SHA-256 (the original stored 12-hex abbreviations mislabeled as SHA-256). All raw logs and verdict files are byte-identical to the M63 commit.
- Not verified here (unchanged from M62's own evidence, not re-run): the full 122-member regression battery (M62 ran it: 121 PASS / 1 pre-existing documented flake `m49_wave4_fragment_pipeline_law_test`), the ccache/linker A/B numbers, and the clang 84/101-object portability result. Those remain recorded in `evidence/i790/m62/`.
- The two probe artifacts (S6/S8) are documented above *because* an incomplete read of the verdict files would have mis-reported them as build defects. The verdict `.txt` files are preserved unmodified; this document supersedes their two anomalous lines with the raw-log analysis.

## 7. NEXT CODER START HERE (M63 record, corrected by M64 — the authoritative handoff)

> M64 (commit `483fbd98`, 2026-12-26T16:24:16Z UTC) corrected this section: the M63 original pointed at the
> merge tip `2b439b11` and "25 commits ahead", both stale the moment the M63
> evidence commit landed. Values below reflect the freshly verified remote
> state at M64 start. **Always re-fetch and re-verify before starting.**

- **Branch / ref to check out**: `i790/main`. At M64 start its tip is
  **`f7729276`** — the M63 evidence commit itself — **26 commits ahead** of
  protected `main` (`04bc25ea`), 0 behind. If the M64 correction PR (head
  `m64/handoff-integrity`, linked from the #790 M64 follow-up comment) has
  merged by the time you read this, the tip has advanced again — use the
  freshly fetched tip.
- **Key SHAs, kept distinct**:
  - `2b439b11` — the M62 **merge tip** (PR #791; tree `9e615fbe` = PR head
    `dc8473c4`). A historical anchor, not the current tip.
  - `f7729276` — the **M63 evidence commit**, published directly to
    `i790/main` (recorded as a contributor-policy violation in the M64
    correction PR; the commit itself is preserved — never rewritten or
    discarded).
- **M62 is merged**: PR #791 (merged 2026-12-26). The feature branch
  `m62/build-optimization` is merged history — **never resume or build on
  it**.
- **First verification commands** (VERIFIED by M64 as a dry-run plan on a
  fresh checkout — `make -n` exit 0, full dependency graph planned; M64
  executed no real build):
  `cd miniandroid && make -j2 build/tests/s130_laws_test && ./build/tests/s130_laws_test`
  then `git log --oneline -7` — you should see the M63 evidence commit
  (`f7729276`) on top of the m62 merge block (`2b439b11` … `46648141`) on
  top of the M61 block (`4641ebef` …).
  S1 sanity check: edit a comment in `src/dex/mutf8.cpp`, rebuild
  `build/tests/t9_anim_exec_test` — exactly 1 compile + 1 link on a **warm**
  tree (a fresh checkout is cold; last measured clean build 396.8 s,
  `logs/m63_clean_build.log`).
- **Clean/dirty state**: the integration-branch history is clean, and build
  trees are **not tracked by git** — a fresh checkout has **no** `build/`,
  `build_dev/` or `build_sd/`; the first build is cold. (The warm-directory
  claims in the original M63 text applied only to the M63 session's
  workspace, which was destroyed after the campaign.)
- **Known failures / honest signatures**: the battery gate reads **121/122**
  — `m49_wave4_fragment_pipeline_law_test` FAIL (I3b+T4) is the documented
  pre-existing flake; do not "fix" it inside a build campaign. That IS the
  honest green. **M63 did not rerun the 122-member battery** — 121/122 is
  M62's run (`../m62/`).
- **Relevant issues**: #790 (integration ledger — M62 delivery, M63
  closeout, M64 correction), #612 (performance ledger — M62 results, M63
  replication, M64 S8 cross-reference), #554 (tier policy — UNCHANGED by
  M62–M64), #728/KT-001 (knowledge-transfer constitution), #770
  (rejected-experiment rules).
- **Evidence locations**: `miniandroid/evidence/i790/m63/` (this document,
  `depgraph/`, `selector/`, `logs/`, `MANIFEST.md` with full SHA-256) and
  `../m62/` (campaign record, finding ledger, measurements, size rankings,
  g0 gate).
- **Next actions** (the owner-assigned queue; the Main Coder decides which
  campaign proceeds): split-DWARF battery lane on a host WITH gdb;
  `-Os`/`-ffunction-sections` behind full APK/golden gates; the clang
  portability campaign (2 known source blockers, one patch proven in
  `../m62/logs/clang_ab_summary.txt`); batched make-plan runner
  optimization; GCC 14.4/15.3/16.2 comparison when packages become
  installable.
- **Restrictions**: no PCH/Unity/Ninja/inline-budget revivals without a new
  falsifiable hypothesis; no Dalvik-monolith revival; no Windows builds;
  **never push to `main` (protected) or to `i790/main`** — ordinary
  contributors open PRs against `i790/main` and the Main Coder merges (the
  M63 direct push is the recorded violation not to repeat); do not adopt
  lld/mold/ccache/split-DWARF as defaults on this campaign's numbers alone;
  never delete or "clean up" evidence directories.

## 8. File manifest

See `MANIFEST.md` (regenerated by M64: every preserved verification artifact with **full 64-hex SHA-256 checksums**, exact byte sizes and relative paths, plus a `sha256sum -c`-compatible verification block and documented exclusions).
