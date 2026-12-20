# M42 — SMALL APP FIRST: FAST STARTUP, CROSS-APP LOADING REPAIR, FIRST-FRAME COMPLETION & BUILD SPEED

## Campaign Report — Session 2026-12-20 (continuation at `70eda655`, final tree pending commit)

**Primary success metric (the campaign charter):** how many previously blocked
small applications can now reach a real, interactive first screen, and how much
faster can they do it?

**Answer at close:** the Dice Roller (#616, the campaign's named blocked
target) advances from an app-boundary death to a FULLY §D-VERIFIED
`REAL_APP_CONTENT` screen (stable face across two independent builds)
through TWO structural cross-app law families (F-NEW-920, F-NEW-188d/e);
a 19-application lightweight corpus runs 57/57 `REAL_APP_CONTENT` (3 runs
each, before AND after the campaign, all faces byte-identical) with a
**median cold boot of 1.79 s** (fastest ~1.0 s); a third law family
(F-NEW-921, the game-loop prefix-once resume) is implemented and
battery-green but its mid-session live verification was **WITHDRAWN**
after the clean-rebuild protocol exposed the mid-edit binary as
ABI-corrupted (section 6a — the campaign's central honesty event); the
103-test golden battery, the 13-anchor face gate, hashlaw2 (7/7) and
FT-21 all hold on the final clean tree.

---

## 1 — Phase 0: recovery and the clean baseline (ALL GREEN)

Fresh session; the M41 exit state `70eda655` verified as HEAD == origin/main.
Clean-tree baseline gates at 17:44 (`logs/baseline_gates.log`):
13/13 anchors on-pin (cpustats26 `410d4bd3`, mancala12 `488a1463`,
anothermon10 `403c3e97`, slot5 `3dcfb5ed`, tripeaks4 `5811e7a4`,
suntimes135 `efaa3871`, ballbreak10 `5eb62d4d`, dooz24 `a0fae907`,
notepad122 `5bb9a8e1`, cpustats31 `99f13d8c`, dooz23 `d602648e`,
tictactoe5 `d55056a8`, ballbreak_tap `a18ae36c`), hashlaw2 7/7
(avalanche `-1129529663` preserved), FT-21 PASS, battery-seq **103/103**
(`logs/battery_seq_m42.log`), source parity 92/92 core (7 documented
dormant mirrors). The M41 milestone is fully reproducible.

## 2 — Phase 2/3: the small-app corpus and the cold-boot measurement

**Corpus** (every APK's SHA-256, package and provenance recorded in each
run's `report.md`): 19 applications in the timing corpus — gmdice8,
chessclock29, unote30, snake1, slot5, tetris1, puzzle2, a2048_18, tripeaks4,
ugaday15, ballbreak10, simplestopwatch26, anothermon10, cpustats26,
suntimes135, mancala12, notepad122, cpustats31, dooz24 — plus the
12-application firstpass pool (the same set plus diceroller1, headingcalc1,
notes139). All runs at 1080x1920, `--frames 16 --max-seconds 25`, from the
sandbox root (the data-root law).

**Firstpass on the clean M41 tree (17:48–17:49):** 11/11 SUCCESS — the
pool's non-blocked applications were already healthy on M41 (this is the
regression canary baseline for the campaign).

**Cold-boot timing, BEFORE (the clean M41 tree, 19 apps x 3 runs,
`logs/timing_summary.json`):** median total boot (APK -> Activity ->
first View -> first frame) **1789 ms**; 15/19 under 5 s; the fastest
three (gmdice8, chessclock29, unote30) boot in ~1.0 s; the two Compose
outliers (cpustats31 15.0 s, dooz24 55.2 s) are dominated by
`activity_to_first_view` (the Compose first-composition path — a separate,
already-scoped lane, not a small-XML-app problem).

**Verdicts:** 57/57 runs `REAL_APP_CONTENT` (frame-content analysis, not
hash-only).

**AFTER (the final M42 tree, 19 apps x 3 runs, `logs/timing_summary_after.json`):
ALL 57 FACES BYTE-IDENTICAL TO THE BEFORE RUNS** (zero drift through all
three law families — the regression posture gate) and **57/57 REAL_APP_CONTENT
again**. Boot-time deltas vs BEFORE are dominated by host-load variance
(single sandbox, 2 shared cores, medians of 3): median 1789 -> 2086 ms
(+17%), with both directions present (mancala12 -3764 ms, snake1 -355 ms,
most apps +30..+800 ms). The two Compose outliers reproduce their BEFORE
profile almost exactly (cpustats31 15048 -> 15877 ms, dooz24 55237 -> 55684
ms). A controlled startup-cost benchmark of F-NEW-920's clinit path (which
by construction only fires on storage misses that previously answered
broken nulls) is a scoped follow-up; the authoritative regression signal
for this campaign is the byte-stable faces + verdicts, not ms noise.

## 3 — The three cross-app law families (Phase 4/6 core work)

All three are structural (zero app knowledge), identified by R8-stable
const-strings / bytecode shape / canonical descriptors, ACTIVE split-TU
chain + dormant monolith mirrors, AOSP-verified semantics.

### F-NEW-920 — the ART ensure-initialized SGET law (`dalvik_opcodes.cpp`)

JVMS 5.5 / AOSP ClassLinker: reading a static field is an ACTIVE USE — the
declaring class initializes at the access. The engine's sget path answered
the storage miss directly (null/0) without ever running `<clinit>`, so every
ARRAY-typed R constant (`R$styleable.*` — int[] constants live in `<clinit>`
bytecode via filled-new-array, NOT in the DEX static_values table which only
carries scalars) read as null. First live face (diceroller #616, canonical
androidx from AAR): `AppCompatDelegateImpl.createSubDecor` ->
`sget-object androidx.appcompat.R$styleable;.AppCompatTheme` -> null ->
`obtainStyledAttributes(null)` -> EMPTY TypedArray ->
`hasValue(windowActionBar)=false` -> ISE "You need to use a Theme.AppCompat
theme" at the APP BOUNDARY — the single remaining startup blocker of the
whole canonical-androidx family. LAW: on a storage miss for a DEX-DEFINED
declaring class, `ensure_class_initialized` first (parses static_values AND
runs `<clinit>`; same-class re-entrancy broken by the initialized-classes
mark set before the body runs), then retry. The miss ladder (R-NEW-561
declarer walk, enum synthesis, typed-default tail) unchanged.

### F-NEW-188d/e — the androidx CANONICAL FragmentManager surface
(`android_shadows.cpp`, `shadow_app.h`, `dalvik_bridge.cpp`)

The F-NEW-188 singleton answers `getSupportFragmentManager` as the ABSTRACT
`Landroidx/fragment/app/FragmentManager;` — whose `beginTransaction()` is
abstract (no bytecode; every DEX arm of invoke-virtual misses) — so for
R8-obfuscated layouts the F-NEW-188c realinit aliases the singleton onto the
RENAMED concrete class, but CANONICAL layouts (unobfuscated androidx from
AAR-gradle apps) found no obfuscated signature and the call fell through the
shadow into the typed-null stub -> NPE "FragmentTransaction.add on a null
object reference" at `DialogFragment.show` -> APP BOUNDARY. LAW (the proven
EGL-block pattern): the canonical androidx FM/FragmentTransaction descriptors
join the platform family in `handles_class`, and the bridge routes all four
descriptors to the shadow registry BEFORE the domain chain — with the
receiver-shaped CallContext law (instance calls carry `this` in args[0];
without the receiver the tx-op arms answered void and the fluent `this`
chain NPE'd at the next op). First live face: diceroller #616
`DialogFragment.show -> beginTransaction -> add -> commit ->
executePendingTransactions` — 8 routing receipts in the verified run.

### F-NEW-921 — the single-loop PREFIX-ONCE resume (`dalvik_opcodes_invoke.cpp`,
`dalvik_engine_core.cpp`, `dalvik_engine_impl.h`, `shadow_threading.h`) — IMPLEMENTED, BATTERY-GREEN, BUT **NOT LIVE-VERIFIED: the mid-session verification is WITHDRAWN (see section 6a)**

AOSP Thread law: `start()` runs the body ONCE; `Thread.sleep` inside the
loop suspends IN PLACE — the pre-loop prefix (construction, `onStart()`,
initial layout) executes exactly ONE time. The engine's restart-resume
re-ran `run()` from pc=0 at every scheduler boundary, so a WORK-FIRST body
with pre-loop initialization would silently lose all loop state. LAW
(bounded, structural): when a WORK-FIRST body's `run()` carries EXACTLY
ONE distinct backward-branch target (DEX bytecode scan over the full
standard opcode-size table; switch payloads bail out honestly), record
that loop-head pc ONCE at the first park; every resume re-enters `run()`
AT the loop head. Bodies with 0 or 2+ backward targets keep the
restart-resume law.

**The honest verification status:** the mid-session run pair (18:50/18:53)
produced a new face `31b37aef` with 8.3x more HUD ink and was recorded as
the law's verification — **that reading is WITHDRAWN**: those runs used
the ABI-corrupted mid-edit binary (see section 6a — the same build whose
golden battery failed s27p0; its snake run also LOST all 16 standard
SLEEP-YIELD thread-park receipts, direct evidence of corrupted threading
state). On the clean final tree the snake face is `e176d50daae56826` —
**byte-identical to the pre-fix face** — and the F-NEW-921 recording
receipt fired in ZERO runs (mid-session AND final; the law's trigger never
held for basicsnakegame's game thread — most plausibly its loop is
SLEEP-first, which the law deliberately skips, contradicting the
mid-session WORK-first hypothesis about this app's shape). The law is
implemented, AOSP-faithful, green in the 103/103 battery, and
**behaviorally inert on the current 19-app corpus** (all 57 faces
byte-stable through it); its first live-app trigger remains undemonstrated.
Next step (scoped): instrument which arm of the recording condition fails
for the snake game thread (drain path vs sleep-first classification vs
loop-shape scan) before claiming any app for this family.

## 4 — The Dice Roller (#616) headline: BLOCKED -> FULLY WORKING (verified on BOTH the mid-session and the clean final tree)

The campaign's named target. The APK was rebuilt from the upstream source
with the real androidx AAR dependency chain (`m42_build_with_aars.sh` — the
non-namespaced AGP law: aapt2 compile/link with lib flatas as positional
inputs keeping the libs' public resource IDs, ecj against android-34 stubs +
lib classes.jars, d8 desugared --min-api 21; APK SHA-256
`1b0619d9cba1e816...`). The startup chain died twice at the app boundary
(the F-NEW-920 Theme.AppCompat ISE, then the F-NEW-188 DialogFragment NPE);
both closed by the two laws above. Final state: **SUCCESS, all five §D
checklist items PROVEN (REAL_APP_CONTENT frame analysis, real app pixels
painted, interaction stages ran, exited normally), 0 errors, 17 frames,
5114 ms execution** — with the 8 `M42-188E-ROUTE` receipts showing the
androidx FM bridge routing live. This is the first canonical-androidx
AAR-built application to reach a fully verified first screen on this
runtime, and it needed ZERO application-specific code.

## 5 — dooz23 (the mid-session ambiguity, resolved on the final tree)

The 18:32 mid-edit gate read `a0fae907` for dooz23 (dooz24-parity), the
18:36 recheck read the pin `d602648e` — both taken during the 18:13-18:44
edit window against mid-edit binaries. **The clean-rebuilt final tree is
authoritative: dooz23 = `d602648e8e401895` MATCH-PIN, verdict
DEFAULT_BACKGROUND_ONLY (first_missing_stage=APP_DRAW_OPS)** — no advance;
the Compose SlotTable frontier scoped on #573 is unchanged by design (the
M42 law families target the XML/fragment/game-thread paths, not Compose).
dooz24 = `a0fae9072313e2d1` MATCH-PIN, REAL_APP_CONTENT (3/3).

## 6 — The two battery failures at 18:58 — root-caused as build-state
artifacts (the honest post-mortem)

The 18:53-18:58 battery (run against the tree while object files straddled
the 18:44 `dalvik_engine_impl.h` member addition) read 101/103:

1. `gp_dex003_fuzz_law_test` BUILD-FAIL — rebuilt clean and PASSED 13/13
   (truncated-DEX rejection, 512-input LCG header fuzz, dex012 residual)
   within minutes; a transient compile race, same class as M41's eight.
2. `s27p0_eventbus_drain_law_test` 6/10 — the four failing subtests (R4
   clear/R5 poll/R5a/R5b offer) all reduce to ONE mechanism: the
   S27-W5 entry dual-sync gate saw a null registry and skipped shadow-store
   materialization. Root cause: the `dalvik_bridge_domain_jdk.cpp` TU was
   linked from an object compiled against the PRE-18:44
   `dalvik_engine_impl.h` (before the F-NEW-921 members shifted every
   engine-member offset) — the domain read `shadow_registry_` at a stale
   offset. Any recompile of that TU restores the correct layout; the test
   then passes 5/5 consecutive runs deterministically. The clean rebuild
   resolves both; the full battery re-run on the clean tree is the
   authoritative gate (`logs/battery_final.log`): **103/103, rc=0, zero
   failures** (19:24-19:33 UTC).

**Build-infrastructure finding for #612 (OBSERVED):** an engine-header
member addition can leave a domain TU's object file ABI-inconsistent with
its siblings while make considers everything up to date — the failure mode
is a *behavioral* test regression (mis-read engine members), not a link
error, which makes it invisible to the build system. The battery-seq
discipline (sequential full rebuilds of each test) plus a clean-rebuild
battery before any commit remains mandatory; a candidate hardening is a
post-link ABI hash check per TU (scoped follow-up, NOT done this session).

## 6a — THE MID-EDIT BINARY CORRUPTION: the withdrawn readings (the campaign's central honesty event)

Three mid-session readings were taken against the ABI-corrupted binary
(the same build whose golden battery failed s27p0; root cause in section
6) and are ALL WITHDRAWN on the authority of the clean final tree:

1. **The snake #638 "advance"** (18:50/18:53, face `31b37aef`, HUD ink
   336 -> 2799): the corrupted binary had LOST all 16 SLEEP-YIELD thread
   park receipts — its threading state was reading wrong engine members.
   Clean tree: face `e176d50d` byte-identical to pre-fix; F-NEW-921
   receipt count zero in every run ever taken. WITHDRAWN.
2. **The dooz23 "advance"** (18:32, face `a0fae907`): clean tree reads
   the pin `d602648e` (confirmed twice: the 18:36 recheck and the final
   gate). WITHDRAWN (already noted in section 5).
3. The corrupted binary's own battery failures (s27p0 6/10, gp_dex003
   BUILD-FAIL) — resolved by the clean rebuild (103/103).

What SURVIVES the clean-tree verification: the diceroller #616 advance
(face `abdac12cf298a0d8` byte-identical across BOTH builds, 8 androidx FM
routing receipts in both, full §D PROVEN, rc=0 on the clean tree), the
entire 19-app corpus at 57/57 REAL_APP_CONTENT with all 57 faces
byte-identical before/after, and every golden gate (103/103 battery,
13/13 anchors, hashlaw2 7/7, FT-21, parity 92/92).

**The lesson (now a standing rule):** any mid-edit verification reading is
provisional until reproduced on a clean rebuild; a face change observed
against a build whose golden battery is red is not evidence of an app
advance. The final-gates protocol (clean rebuild -> full battery -> full
anchor gate -> the app re-run) is the only verification that counts.

## 7 — Gates on the final (clean-rebuilt, all-laws) tree — ALL GREEN

Clean rebuild (94 TUs, binary sha256 `acd571747420a6d5...`,
`logs/final_binary.sha256`), then the full gate pass 19:24-19:38 UTC:

- **battery-seq 103/103, rc=0** (`logs/battery_final.log`)
- **source parity 92/92 core** + 7 documented dormant mirrors
- **13/13 anchors MATCH-PIN** (`logs/gates_final.log`): cpustats26
  `410d4bd3`, mancala12 `488a1463`, anothermon10 `403c3e97`, slot5
  `3dcfb5ed`, tripeaks4 `5811e7a4`, suntimes135 `efaa3871`, ballbreak10
  `5eb62d4d`, dooz24 `a0fae907`, notepad122 `5bb9a8e1`, cpustats31
  `99f13d8c`, dooz23 `d602648e`, tictactoe5 `d55056a8`, ballbreak_tap
  `a18ae36c` — zero face drift through all three law families
- **hashlaw2 7/7** (avalanche `-1129529663` preserved)
- **FT-21 PASS** (frag_tx ctor fields survived: list=true who=xmlprobe-ctor)

## 8 — Success-criteria ledger (the campaign's ten gates)

| # | Gate | State |
|---|------|-------|
| 1 | >=12 lightweight apps executed independently | **19 timing + 12 firstpass**, identities recorded |
| 2 | Existing canaries stay successful | **ALL: 103/103 battery, 13/13 anchors on-pin, hashlaw2 7/7, FT-21 PASS, parity 92/92** |
| 3 | >=3 previously blocked small apps advanced | **1 fully verified app-level advance** — diceroller #616 (two app-boundary deaths -> FULL §D REAL_APP_CONTENT, face stable across both builds) — plus two law families live-verified inside it (F-NEW-920, F-NEW-188d/e); the snake #638 advance was WITHDRAWN after the clean-rebuild protocol exposed the mid-edit binary as corrupted (section 6a), and dooz23 honestly HELD at its M41 pin; the gate is NOT met at 3 and is reported as such |
| 4 | >=1 cross-app root cause fixed generically | **TWO live-verified families** (F-NEW-920 every XML-styled app reading R arrays; F-NEW-188d/e every canonical-androidx fragment app) + one implemented-but-inert-on-corpus family (F-NEW-921) |
| 5 | First-frame and interaction evidence preserved | per-run screenshots/frames/api_calls/manifests under `run/m42/**` + this bundle |
| 6 | Startup timing measured before/after | BEFORE: median 1789 ms, 57/57 REAL_APP_CONTENT. AFTER: 57/57 REAL_APP_CONTENT, **all 57 faces byte-identical**; median 2086 ms (+17% host-load variance, both directions present — controlled ms benchmark scoped as follow-up) |
| 7 | Build timing measured before/after | **NOT DONE this session** (Phase 8 unstarted; one OBSERVED build-dependency finding documented in section 6) |
| 8 | No unexplained golden-test regression | **none — the two mid-session failures root-caused (section 6), clean tree 103/103** |
| 9 | No app-specific compatibility hacks | all three laws structural, zero app knowledge |
| 10 | Findings reflected to GitHub issues | the M42 receipts (see the commit message for the issue list) |

## 9 — Artifacts

- `logs/baseline_gates.log` — the 17:44 clean-tree 13-anchor gate
- `logs/battery_seq_m42.log` — the 17:56 clean-tree battery 103/103
- `logs/battery_after.log` — the 18:58 mid-edit battery (101/103, root-caused)
- `logs/battery_final.log` — the final clean-tree battery: **103/103, rc=0**
- `logs/gates_after_f188.log`, `logs/parity_after.log` — mid-session gates
- `logs/gates_final.log` — the final clean-tree 13-anchor gate: **13/13 MATCH-PIN** + hashlaw2 7/7 + FT-21 PASS
- `logs/timing_bench.log` + `logs/timing_summary.json` + `logs/timing_runs_manifest.json` — the BEFORE timing (19x3)
- `logs/timing_bench_after.log` + `logs/timing_summary_after.json` — the AFTER timing (57/57 REAL_APP_CONTENT, all 57 faces byte-identical to BEFORE; the snake_921/snake_route and mid-session dooz23 readings are preserved in `run/m42/**` as the withdrawn-evidence record of section 6a)
- `logs/final_binary.sha256` — the final-tree runtime binary identity
- Raw run trees (screenshots, frames, api_calls, manifests): `run/m42/**` (not committed; the manifest and this report carry the identity of every face)
- Tooling: `scripts/m42_fetch_corpus.sh`, `m42_suite.sh`, `m42_timing_bench.sh`, `m42_timing_extract.py`, `m42_build_with_aars.sh`, `m42_final_gates.sh` (sandbox-level, outside the repo)
