# M65 — build-time campaign record (Main Coder)

**Campaign**: M65 PHASE 0–2, assigned via #790 against the M64 handoff.
**Role**: Main Coder (integration decisions; `i790/main` lane).
**Base**: `df033603` (= `origin/i790/main` after PHASE 0), itself:
`f7729276` (M63) + `fc01b703` (PR #792 rebase-merged by owner) + `df033603`
(M65 PHASE 0 date normalization). Protected `main` (`04bc25ea`) untouched.
**Host (re-measured, not assumed)**: 2 vCPU, 4,041 MiB RAM (4 GiB cgroup
cap), no swap, Debian 13 trixie, GCC 14.2.0 (Debian 14.2.0-19), GNU Make
4.4.1, 6.4 GB free disk. Matches the M62/M63 historical environment.

## PHASE 0 — closeout (already published before this commit)

PR #792 reviewed and ACCEPTED (verdict comment `8098809486`), rebase-merged
as `fc01b703`; the five M64 date labels normalized to UTC in `df033603`
(the published commit `483fbd98` untouched); readback comments posted on
#790 and #612. PR #792 closed. Nothing in this commit rewrites any of it.

## PHASE 1 — baseline (matrix A)

Clean `make -j2 all` in a fresh worktree of `df033603`, default invocation
(no command-line variables): **406.683 s wall** (user 584.8 s), rc=0,
production exe **48,206,488 B** (reproduces M62's documented 48.2 MB
exactly), min free memory during build 1,290,296 KiB.
Historical context: 396.8 s (M63) / 398.1 s (M62) — this run is within the
documented ~2–3 % host variance.

**Method note (why A needed a rerun)**: the first attempt passed
`CXXFLAGS=... BUILDDIR=build_A` on the make command line — a byte-identical
CXXFLAGS string — and produced an 81.7 MB exe: the per-TU `-g0` contracts
had silently vanished. That accident became finding F-65-1 (below); its
raw log was overwritten by the valid rerun (same filename), so the invalid
run survives as a `measurements.csv` row (A1_INVALID) plus the durable
`logs/fix_verification.txt` T2-prefix reproduction on the stock tree.

## PHASE 2 — the approved experiment matrix

All configs: fresh worktrees of the same commit, `rm -rf build`, plain
`make -j2 all`, config injected by a one-line Makefile line-5 edit
(command-line CXXFLAGS is now known-corrupting — see F-65-1), full logs in
`logs/`, per-config memory samplers in `logs/mem_*.txt`.

| Config | Wall s | Δ vs A | User s | Exe B | Δ size | Verdict |
|---|---|---|---|---|---|---|
| A stock `-O2 -g` | 406.7 | — | 584.8 | 48,206,488 | — | baseline |
| B `-Os` | **312.1** | **−23.3 %** | 446.9 | 32,729,744 | −32.1 % | adoptable opt-in |
| C `-O2 -ffunction-sections -Wl,--gc-sections` | 401.4 | −1.3 % | 577.4 | 48,131,472 | −0.2 % | negative (noise) |
| D `-Os` + C's flags | 313.9 | −22.8 % | 450.1 | 32,676,760 | −32.2 % | no synergy over B |
| E2 stock + `FASTPROFILE=1` (`-g1`) | 392.7 | −3.4 % | 566.0 | 21,616,616 | −55.2 % | weak now (see below) |
| E `-Os` + `-g1` | **305.7** | **−24.9 %** | 436.3 | 15,251,912 | −68.4 % | best clean-build profile |
| J3 stock at `-j3` | 433.1 | +6.5 % | 623.4 | 48,206,488 | 0 | negative (see below) |

Findings:

- **B (-Os) is the dominant clean-build lever on this host**: −94.6 s
  (−23.3 %) wall and −23.6 % user CPU — a genuine compiler-work reduction,
  not scheduling luck. It also shrinks the exe −32.1 %.
- **C/D: `--gc-sections` is dead weight here** (−1.3 % / noise; size
  −0.2 %): a dispatch runtime that reaches handlers through
  registries/`-rdynamic` exports keeps essentially every section reachable.
  Not recommended; recorded as an honest negative.
- **E2: FASTPROFILE's −18 % (historical) has decayed to −3.4 %** at
  `df033603` — the M62 per-TU `-g0` expansion already removed the expensive
  DWARF generation from the heavy TUs. Its remaining value is exe/battery
  disk (48.2 → 21.6 MB), not build time.
- **J3: `-j3` no longer OOM-kills** (the M62 `-g0` expansion relieved the
  cc1plus memory pressure that killed `-j3` historically) **but it is
  6.5 % slower than `-j2`** on the 2-vCPU quota: oversubscription buys
  only context switches. `-j2` stays optimal for this host class. The
  `-j3` exe is **byte-identical** to the `-j2` exe (sha256 `5190d5cd…`),
  a parallelism-reproducibility proof.

### Gates run on the -Os tree (B/E codegen; .text identical by the -g1 law)

- CORE battery **4/4**: simple_test, s130_laws_test (55/55 checks),
  gp582_engine_probe_test, w15_dalvik_lit_from16_law_test — all rc=0
  (`logs/gates_B_*.log`).
- LAW spots **4/4**: linear_layout (24 checks, 0 failures),
  input_pipeline (ALL PASS), lifecycle (ALL PASS), t280_rectf_choreo
  (18 passed, 0 failed) — rc=0.
- Deterministic cross-check: `t9_anim_exec_test` outputs **byte-identical**
  between the -O2 and -Os builds (sha16 `43f01733a7e37b67`, 3 runs each).
- **Runtime cost, measured honestly**: asteroids_revenge 150-frame pump
  (`--frames 150 --output`), 3 interleaved runs per exe: -O2 median
  26.05 s vs -Os median **27.78 s (+6.6 %)**. The 164-file output trees are
  run-nondeterministic (same-binary reruns differ; known behavior class),
  so byte-gating on that workload is not possible — rc and stdout verdicts
  are identical (rc=1 DEFAULT_BACKGROUND_ONLY both, same frame count).

**Adoption decision (Main Coder)**: -Os does NOT become the production
default — runtime execution is the product, and a measured +6.6 % runtime
cost is a real regression. It lands as the new **`OPTSIZE=1` opt-in**
(documented measured tradeoff in the Makefile), composable with the
existing `FASTPROFILE=1` for the measured 305.7 s / 15.3 MB profile
(−24.9 % clean build, −68 % exe).

## F-65-1 — command-line CXXFLAGS silently drops per-TU flag contracts

**Defect**: GNU make gives command-line variables precedence over ALL
makefile assignments — including target-specific `CXXFLAGS +=` appends.
`make CXXFLAGS=...` (a standard idiom: adding a define or include path)
therefore silently removed the 14-TU `M62_G0_TUS` `-g0` contract (and the
`W24_*` `-O1` rules share the same hazard class). Reproduced isolated:
command-line CXXFLAGS identical to the production string → `-g0` gone from
all 14 TUs (`logs/fix_iso_T2.txt`); BUILDDIR alone is innocent
(`logs/fix_iso_T1.txt`). Consequences measured: objects regrew to the
pre-M62 profile, exe 48.2 → 81.7 MB, build +3 s — **and the config-stamp
system could not see it** (the stamp hashes the global `$(CXXFLAGS)`,
which was byte-identical; the per-TU appends live outside its
fingerprint).

**Fix**: the per-TU `-g0` moves into the generic pattern rule's RECIPE —
`$(if $(filter $*,$(M62_G0_STEMS)),-g0 )` — expanded at recipe time from
the pattern stem. Recipe-literal flags are immune to command-line
CXXFLAGS/BUILDDIR (the older per-TU rules with literal `-g0` in their
recipes were always immune; the eval-based M62 addition was the outlier).
The `$(eval)` binding is retired with an explanatory comment.

**Fix gates**:
- Static: all 102 compile/link commands of the default `make -n -B -j2 all`
  plan **byte-identical** before/after the fix (`logs/plan_full_*`).
- Override scenarios: `-g0` now present under BUILDDIR override,
  CXXFLAGS override, and both together (`logs/fix_verification.txt`);
  `OPTSIZE=1` applies `-Os` everywhere while keeping the `-g0` contract;
  default plan contains no `-Os`.
- Live: `manifest_reader.o` (a -g0 TU) **byte-identical** (sha256
  `a82bb300…`) between stock and fixed trees; `apk_parser.o` (a `-g` TU)
  `.text` **byte-identical** (the whole-object sha differs only by the
  embedded build-path comp_dir — inherent to different worktree paths).

**Known residual (documented, not fixed — smallest-justified-change)**:
the `W24_TIER*_COLD … CXXFLAGS += -O1` target-specific rules (support-so
PIC lane) still carry the same command-line-override hazard; they are
behind the PIC lane's own mode system and were not part of this defect's
blast radius. Recorded for the next campaign.

## GCC 16 / clang availability (owner question: "does GCC 16 affect build speed?")

- **GCC 16 is not installable on this host within the session budget**: the
  system is Debian 13 (trixie) with GCC 14.2.0; no `gcc-15`/`gcc-16`
  packages exist in the configured repositories (checked `apt-cache
  policy`/`apt-cache search`). A source bootstrap of GCC 16 far exceeds
  the campaign's per-item time budget. The GCC 14.4/15.3/16.2 comparison
  stays on the standing queue exactly as the handoff says: "when
  installable".
- **clang 19 is packaged** (`clang 1:19.0-63`) but not installed; the
  documented two source blockers (M62 record,
  `evidence/i790/m62/logs/clang_ab_summary.txt`) mean a clean full build
  would fail without the clang-portability campaign's patches, so a
  build-speed comparison there would not be honest data. Deferred to that
  campaign.

## Auxiliary build-acceleration tools (owner question #3)

Delivered as a separate comprehensive report to the owner (Persian,
alongside this commit). In-repo summary of what the evidence supports:

1. **ccache** — already the measured champion for the *repeated*-build
   scenario (BP-05: warm cache rebuilds the FULL tree in **18 s**, 19.3x;
   cold +7.5 %). Zero codegen change. Best fit for the battery/campaign
   workflow and CI; useless for first-ever clean builds.
2. **`OPTSIZE=1` + `FASTPROFILE=1`** (this commit) — 406.7 → 305.7 s
   (−24.9 %) for any single clean build, no tooling needed. -Os variant
   trades +6.6 % runtime; -g1 alone is codegen-neutral but only −3.4 % now.
3. **mold / lld** — not installable-relevant here (link is ~5 % of the
   build; the win would be battery-link-time, a separate campaign lane).
4. **ninja / CMake** — the CMake graph exists and its duplicate-compile
   defect was fixed in M61; generator swap alone buys nothing on 2 vCPU
   (J3 proves the CPU quota is the binding constraint).
5. **distcc / icecc / sccache** — no second host exists; inapplicable.
6. **PCH** — probed and rejected in-repo (W23-P2: no benefit, the heavy
   TUs' cost is their own 94K lines).

## What landed (this commit)

1. `miniandroid/Makefile` — F-65-1 fix (recipe-literal per-TU `-g0`) +
   `OPTSIZE=1` opt-in with the measured tradeoff documented inline.
2. `miniandroid/evidence/i790/m65/` — this record, `measurements.csv`,
   raw logs (`build_*.log`, `gates_B_*.log`, `fix_*`, `plan_full_*`,
   `perf_*`, mem samplers).
3. Issues #790 / #612 updated by comment (readback, facts only).

## Honest negatives and non-claims

- C/D not adopted (no effect); J3 not adopted (slower); -Os NOT made
  default (runtime cost); GCC 16 not tested (not installable); the
  122-member battery was NOT rerun in M65 (10-minute per-item budget;
  CORE 4/4 + LAW 4/4 + determinism spot-checks stand in for the -Os gate;
  the fix itself is proven by byte-identical plans/objects, which is a
  stronger equivalence than a battery rerun).
- No claim that the 312 s / 306 s figures transfer to other hosts; they
  are 2-vCPU/4-GiB measurements with full logs for reproduction.
