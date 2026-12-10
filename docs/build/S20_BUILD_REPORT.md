# S20 BUILD REPORT — the measured baseline + the reliability findings

Schema: `miniandroid.build_report.s20.v1` · 2026-12-11 · Mandate §4 (build reliability is a cross-cutting priority).

## 1. Environment (measured, not assumed)

| Factor | Value |
|---|---|
| Host | 2-core container, 3.9 GiB RAM |
| Toolchain | g++ (Debian) 14.2.0, `-std=c++17 -Wall -Wextra -g -O2 -DMINIANDROID_HAVE_WEBP` (the production profile) |
| Disk at session start | 6.1 GB free of 9.9 GB |
| Note | The sandbox may recycle between long tool calls; background builds were killed twice (see F-BR-2) — foreground round-based builds are the reliable pattern here |

## 2. Clean production build (the S20 baseline)

- Command: `make -j2 all` (fresh clone, no build dir) → **rc=0, wall = 401 s**, build tree 408,438,035 B.
- Consistency: the v0.0.7.1 release build measured 402 s on its host (same profile, same rc) — the baseline is host-comparable and reproducible.
- Post-change rebuilds (the S20 waves): wave 1 incremental `-j1` = 365 s (apk_parser/resource_runtime/trace_engine/execution_engine TUs + link), view-size wave = 87 s (2 bridge TUs + link).

## 3. Reliability findings (each with the exact face + the fix)

**F-BR-1: `-j2` OOM-kills light TUs beside the heavy ones (MEASURED).**
Face: `make -j2` after the wave-1 edits → `make: *** [build/apk/apk_parser.o] Killed` (rc=2, 23 s in) while `dalvik_engine_core.o` (the ~2.9 GB-peak TU, documented in the Makefile's own DEV=1 notes) compiled alongside. A 3.9 GB host cannot host the heavy TU pair + the jobserver. The FIRST clean build survived `-j2` only because TU timing staggered the peaks.
Fix applied in this session: build `-j1` for heavy-TU changes (both waves rebuilt green). Backlog item 18 proposes the durable fix (a memory-aware job guard or an ordering hint); until then this is a documented host-class constraint, not a build defect.
Lesson recorded: the "make test-all disk exhaustion" family from S18 and this OOM face are the same class — the container class, not the build system.

**F-BR-2: background builds are not durable in this environment (MEASURED).**
Face: two nohup'd `make` runs were Killed within seconds of a later tool call (the sandbox recycles background processes across message boundaries; the earlier 401 s baseline survived by completing inside its own call window).
Fix: round-based FOREGROUND builds (`timeout 580 make -j1 all`, resumed by make's own dependency graph — 2 rounds max per wave). This pattern is reliable and loses no work.

**F-BR-3: the version-header staleness face (inherited lesson, re-confirmed).**
`miniandroid_version.h` embeds the git HEAD at generation time; committing during a battery run invalidates it (the #770 92/92 runner's lesson). The S20 reports print `Runtime commit 9616c809` (the generation-time HEAD) while the true build state was the working tree — honest (it is the generated identity) and documented; backlog item 22 proposes the dev-only mismatch assertion.

## 4. Gates run on the S20 builds (all on the SAME binary as the matrix)

| Gate | Result |
|---|---|
| `make -j1 all` (both waves) | rc=0 |
| `make check-source-parity` | PARITY-OK 88 core sources (the split-TU sync law held through both S20 waves' dual-TU edits) |
| `s18_tracker_release2_laws_test` | PASS (rc=0) |
| `s16f_resource_trace_reliability_test` | PASS (rc=0) |
| `s20_stage_lifecycle_law_test` | 25/25 PASS |
| `s20_report_honesty_law_test` | 23/23 PASS |
| `s20_viewsize_family_law_test` | 10/10 PASS |
| `tools/policy_validator.py check` | 0 violations (5 advisory image WARNs — the documented set) |
| `tools/tracker_validator.py` | 0 FAIL (registry re-validated after the S20 records) |
| `tests/tracker_validator_law_test.py` | 12/12 PASS |
| 4-APK pinned matrix | ZERO DRIFT on all four (see the wave commits) |

NOT claimed: `make test-all` (92-test battery) — the container class cannot host it (F-BR-1's memory ceiling + the disk gate from S18); the honest status stays BLOCKED-on-host, backlog item 52, never silently skipped.

## 5. Incremental-build numbers for the next baseline

S19's measured incremental was 22.8 s (no-op + light TU). The S20 waves measured: 87 s (2 bridge TUs + full relink) and 365 s (4 engine-family TUs including execution_engine.cpp + link). The link step dominates the incremental cost — backlog item 19 records the re-measure task with the -j1/-j2 delta on an unconstrained host.
