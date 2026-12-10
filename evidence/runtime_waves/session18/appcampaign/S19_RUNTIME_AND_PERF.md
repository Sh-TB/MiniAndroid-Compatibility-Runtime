# S19 §G — runtime work + measured performance record (2026-12-10)

Status labels: **IMPLEMENTED / TESTED / OBSERVED / PARTIAL / BLOCKED / PENDING**
per the mandatory vocabulary. Every number below was measured this session on
this machine (2 cores, g++ 14.2.0, Linux x86_64); commands included.

## 1. The S27-W5 wave-4 fix — F-W4-COPY (IMPLEMENTED + TESTED)

**Change:** `miniandroid/src/dex/dalvik_bridge_domain_jdk.cpp`, the
`ArrayList(Collection)` copy-ctor arm. AOSP law: `new ArrayList(c)` copies
`c.toArray()` — the copy must never silently mint an empty list when the
source's elements live in the OTHER two conventions of the same list (the
CollectionShadow store; the F-036 heap array-mirror). The fix materializes the
SOURCE through the same three-convention doctrine as the s24 entry arm
(shadow → array-mirror length → slot probe; never overwrites live slot data)
BEFORE copying; the S27-W5 fallthrough receipt now honestly says
"shadow/mirror empty too".

**Regression proof (TESTED):** the 4-APK matrix, re-run on the fixed build:

| App | Baseline (v0.0.7.1 release evidence) | This build (2026-12-10) | Verdict |
|---|---|---|---|
| Mancala #766 | 3 events | 3 events | ZERO DRIFT |
| CPU Stats #599 | 3 events | 3 events | ZERO DRIFT |
| AnotherMonitor #758 | 4 events | 4 events (3 SYNTH_DEFERRED + 1 PROPAGATE; first = FileNotFoundException ServiceReader.read pc=663) | ZERO DRIFT |
| DroidTop #748 | 13 events | 13 events (4 SYNTH + 3 ATHROW + 6 PROPAGATE; first = ClassNotFoundException ReflectionFactoryImpl) | ZERO DRIFT |

Zero `[F-W4-COPY-SOURCE-SYNC]` receipts fired in the 4 runs → the law is
behaviorally inert where no non-model-backed copy occurs (conservative by
construction, as the arm requires).

**Minos A/B (OBSERVED — the honest deeper finding):** before = rc=1,
2 events (`Random.nextInt(0)` IAE at `MazeFactory.createMaze pc=33`); after =
rc=1, IDENTICAL signature, identical wall time (0.383 s both). The copy law did
NOT fix Minos because the copied source list is LEGITIMATELY empty: the live
log chain shows the deeper root —
`Display.getWidth` (×3, DisplayUtils.getDisplaySize) + `Resources.getDimension`
→ S186I-STUB answered 0 → GameMetrics' display math computed a 0-sized maze →
`createCells(0)` never runs its Cell loop (zero Cell allocations in the trace)
→ `Maze.<init>(0,0,[])` passes its size check → `createMaze` copies the empty
list → `next(0)` IAE. **The S27-W5-COPY-FALLTHROUGH root recorded in the
stress-5 report was therefore INCOMPLETE; the refined root is the VIEW-SIZE
family (the same wave-4 "pc=1778 view layer" family).** Tracker record
TR-617-2 updated with this chain.

## 2. Measured performance (measured before changing, per the mandate)

**Build (this session):** incremental single-TU (`dalvik_bridge_domain_jdk.o`)
+ full link = **22.8 s** (`time make -j2 all`, one TU edited); no-op check and
clean build were recorded by the release evidence (402 s clean @ -j2,
g++ 14.2.0, build-id cc298201) and are not re-claimed here.

**Per-app run wall time + RSS** (`MINIANDROID_SYSFS_MODEL=1`, `--max-seconds
30`, 2 cores; `time ./build/miniandroid run -o <out> <apk>`):

| App | wall | stages (ms): parse_dex / init_runtime / load_classes / execute_app / render_frame / capture_output | peak RSS |
|---|---|---|---|
| Mancala | 0.693 s | 35 / 69 / 72 / 229 / 299 / 441 | 97.3 MB |
| CPU Stats | 0.806 s | 31 / 61 / 64 / 239 / 320 / 481 | 94.4 MB |
| AnotherMonitor | 0.650 s | 54 / 81 / 86 / 172 / 243 / 390 | 93.3 MB |
| DroidTop | 0.773 s | 6 / 29 / 30 / 282 / 374 / 541 | 74.2 MB |
| Minos (A/B) | 0.383 s both | (identical before/after) | 64.5 MB |

**Hot stages (measured, shared across all four apps):** `capture_output`
(390–541 ms; PNG encode + report serialization) ≥ `render_frame` (243–374 ms) ≥
`execute_application` (172–282 ms) ≫ the load stages (6–86 ms). The DEX/APK
load path is NOT the bottleneck; the tail is.

**Build-profile corpus (pre-existing w23 measurements, unchanged this wave):**
prod profile op A (no-change rebuild) = 1.04–1.07 s wall; the full-build op G
343 s baseline vs 1.04 s fastprofile incremental (evidence/runtime_waves/w23).

## 3. Prioritized optimization backlog (measured targets, shared paths)

1. **P0 — the view-size family (correctness first, unblocks Minos + the
   wave-4 queue):** `Display.getWidth/getHeight` + `View.getWidth/getHeight`
   + `Resources.getDimension` must answer the laid-out/window geometry, not
   the 0 stub (measured domino above; same family as the recorded
   AnotherMonitor pc=1778 view-field layer). Expected effect: Minos #617
   0-sized maze → real maze → playable chain.
2. **P1 — capture_output tail (390–541 ms, the measured hottest stage):**
   screenshot PNG encode (zlib default level; the ppm→png path) + report
   serialization; candidate = streamed/lower-level PNG encode + skipping the
   ppm twin when not requested. Multi-app by construction (every run pays
   it). Measure: per-stage `ms=` fields, before/after on the same 4-APK set.
3. **P2 — render_frame (243–374 ms):** profile the first-frame software
   raster path (the known TEXTURE bytesum work is in the render evidence);
   candidate = font-cache warmup and the framebuffer copy path. Needs a
   per-frame breakdown probe first (PENDING — no change without a profile).
4. **P3 — RSS plateau (74–97 MB):** the ~64 MB engine baseline dominates;
   candidate = arena trim after load_classes. PENDING measurement of the
   per-stage RSS curve.

No speculative micro-optimization was made from source inspection alone; the
one source change this wave (F-W4-COPY) is a correctness law with a
zero-drift matrix proof, not a performance claim.
