# M37 SESSION LEDGER (live)

## Phase 0 — Recovery & independent verification (COMPLETE)
- Sandbox recycled again (the repo dir GONE — `download/`, `run/`, `scripts/`,
  `build_logs/`, `.github_token` survived). NOTE: this session found the M36
  session had ALREADY COMPLETED (the stale continuation summary said "not
  started"; the filesystem + the API proved otherwise — remote main `a3be6785`
  == the M36 receipt, the #573 comment 7834889006 readback sha-matched).
  Recovered per the law: fresh clone (`a3be6785`, clean tree) +
  `download/m36_mission_bundle.bundle` verified (contains a3be6785, requires
  3906e2e2 — satisfied). Token API-verified as `Sh-TB` (never printed).
- Toolchain bootstrapped; framework_res restored by the S168 law
  (16,424,688 B). dooz APK pin `299eab21` byte-exact. No other-coder activity
  since the M36 close (0 commits; latest issue update = the M36 publication).

## Phase 1 — M36 evidence + issue governance (COMPLETE)
- Read the M36 ledgers, the #573 M36 payload (comment 7834889006), the M36
  evidence chain, and the snap-probe raw logs. The 20% older lane: the #582
  GameBoard source record + the S215/S216 draw-window decode lineage (the
  CONT-130b/132 law chain) — the direct ancestry of this session's root cause.

## Phase 2 — the snapshot system trace (COMPLETE)
- DEX decode tooling UPGRADED: the old dump_method_bytecode.py size/name
  tables were WRONG in the 0x24-0x2b range (missing filled-new-array/range
  0x25 — 0x26/0x27 shifted: "0x26 throw / 0x27 goto" is actually "0x26
  fill-array-data / 0x27 THROW / 0x28 goto") and check-cast was 3-unit —
  every disassembly since M33 was misaligned after any check-cast. New
  precise decoder (scripts/m37_snap_decode2.py, androguard-4.1.4
  cross-validated) + the raw-word verification pins the REAL bytecode.
- The compose snapshot chain fully decoded: Lho1;.h currentSnapshot
  (`threadSnapshot.get() ?: globalSnapshot`), .s readable (walk → locked
  second walk → .q error()), .r the record walk, .q the ISE thrower ("Reading
  a state that was created after the snapshot was taken..."), Lkc;
  SnapshotThreadLocal (fast-path + probe table), Lc41;
  SnapshotMutableStateImpl.getValue (`readable(g).c` — field c is the VALUE,
  not "the next pointer" as M36 recorded).
- NEW PROBES (env-gated default-off byte-inert, MINIANDROID_SNAP2_TRACE):
  M37-RET (the return values of the snapshot-chain methods), M37-SGET (the
  Lho1;.j/.b/.c static reads), M37-THROW (throws in the family), M37-EXIT
  (abnormal frame exits of the family with soft_stop/halted state).
- LIVE RESULTS: the snapshot system is HEALTHY (see Phase 3) — the M36
  taxonomy class is RETIRED.

## Phase 3 — root-cause classification (COMPLETE)
- THE M36 HYPOTHESIS FALSIFIED: currentSnapshot never null (81,685 returns,
  zero null), .r finds records, .s returns non-null records 55,139x, .q never
  invoked. The M36-SNAP null-iget events are the CONSUMPTION of CONT-132
  polymorphic-zero nulls delivered when the .s FRAME was soft-stopped
  mid-execution ([M37-EXIT] Lho1;.s soft_stop=1 — frames exiting at pcs
  13/20/25/65, i.e. mid-walk and even AT the return instruction).
- THE REAL ROOT CAUSE: the S154 AWAIT-UP gate's per-tap marker
  `awaitup_deadline_hit_` is cleared ONLY at the next gate_begin — after the
  by-design single fire, the fetch loops' 4096-pass sampler kept soft-stopping
  EVERY frame for the REST OF THE RUN (493 abnormal family exits; events
  continue to the last frames). Timeline (one run): tap@350686 → gate
  fire@385077 → first NPE@385153 → "Parent job is Cancelling"@385185 → first
  M36-SNAP@385638 → first ISE@386975 → NPE 10295 + ISE 15702 → collapse.
- CLASS: not A-E of the mission taxonomy (not a size producer/consumer
  defect) — an ENGINE budget-artifact defect (the stale gate marker) whose
  CONT-132 null channel poisoned the measure chain. Cross-checks: gate=0 →
  the entire storm vanishes (NPE 0/ISE 0 — pure artifact); gate=1ms → the
  storm is as bad (any mid-render interruption poisons).

## Phase 4 — the minimal fix (COMPLETE)
- 2 sites (the twin fetch loops, dalvik_interpreter.cpp +
  dalvik_engine.cpp): the 4096-sampled soft-stop now requires
  `awaitup_deadline_active_` (the window flag). The by-design gate behavior
  (the pressed-render unwind, the hard backstop, abort_reset) unchanged.
- POST-FIX: NPE 0, ISE 0, M36-SNAP 0, M37-EXIT 2 (the by-design unwind
  only), all 16 frames complete, the UP dispatches and consumes, the game
  STARTS (the board's ScatterMap data + the LazyGrid measure internals
  execute). Default face byte-identical 43b1ef7b (tap-path-only fix).

## Phase 5 — real application verification (COMPLETE within the honest boundary)
- Screenshots + SHA256: download/m37_dooz_evidence/screens/ (the default
  43b1ef7b pre+post fix — the inertness proof; the pre-fix post-tap collapse
  1f32735a; the post-fix post-tap final face 43b1ef7b — the storm is dead,
  the chrome survives honestly).
- THE HONEST BOUNDARY: the board band STILL NOT CLAIMED. Post-fix the chain
  is clean but the board does not present: (a) the DRAW-PHASE TEXT LOOP —
  the same "New game" Layout.draw text op re-recorded ~3456x/frame (61,269
  in a 700s-rebate run) eats the budget; (b) the board's first
  compose+measure ≈ 250M+ instructions (~550s) — beyond the frame-sequence
  wall rebate. NOTE: the post-tap face is NOT run-to-run stable on this
  host (timing-dependent collapse point) — the M36 1f32735a tap pin was
  host-timing-fragile; the DEFAULT face (43b1ef7b) is the stable anchor.

## Phase 6 — regression matrix vs the M36 baseline (COMPLETE)
- battery-seq: **103/103 PASS, 0 FAIL** (8m45s).
- #757 law: **20/20**. check-source-parity: **92/92**.
- Anchors: cpustats `d200915c` MATCH-PIN / mancala `488a1463` MATCH-PIN /
  dooz `43b1ef7b` == the M36 re-baseline (byte-exact) / anothermonitor
  `403c3e97` + slot `3dcfb5ed` + tripeaks `5811e7a4` byte-equal to the
  M36-recorded machine faces / droidtop MISSING-APK. Every difference
  investigated: all equal to M36's recorded faces (the script's dooz pin
  string is the pre-M36 f3a1bfa3 — M36 also recorded the same MISMATCH line
  against it; the re-baseline lives in the ledger).
- Clean build: rc=0 **429s** (M31 436 / M33 427 / M34 422 / M35 416 / M36 423 /
  M37 429 — the +6s = this session's 3 probes + 2 guards). Binary
  129e5171b262117d... (note: the binary hash is NOT build-reproducible on
  this host — 4def6279 incremental vs 129e5171 clean, same source; the
  FACE pins are the stability anchors, as every session since M33 has
  relied on).

## Phase 7 — public delivery (COMPLETE)
- Commit `1b7a9910` (the m37 session receipt: the fix + the probes + the
  payloads) + the publication-records commit (this push). Pushed (fast-forward,
  non-destructive); remote main API-verified.
- #573 payload PUBLISHED: comment **7838682728** (2026-12-18T11:13:23Z), body sha256
  `cd3d12c88ecbd0998ef834fb07993db2004f848363defbe1ad3d6cbbcd271033`,
  readback byte-match; #573 stays OPEN (the board band NOT claimed).
- Mission bundle: download/m37_mission_bundle.bundle (a3be6785..main).
- Evidence: download/m37_dooz_evidence/.

## FINAL STATUS
- The M36 snapshot-readable question: ANSWERED (the snapshot system healthy;
  the hypothesis retired with direct return-value evidence).
- A real engine defect root-caused and FIXED (the stale gate marker's
  CONT-132 null cascade): NPE 10295→0, ISE 15702→0, the collapse mechanism
  dead, the tap chain clean end-to-end.
- The board band: NOT claimed. The M38 lane, precisely scoped with evidence:
  (a) the draw-phase text loop (61,269 re-recordings of one text op — the
  draw walk re-visiting one node thousands of times), (b) the compose/
  measure throughput wall (~250M+ instructions for the first board frame).
- Unfinished work (explicit): the board's visual materialization (M38); the
  draw-loop root cause; the interpreter throughput (#612).
