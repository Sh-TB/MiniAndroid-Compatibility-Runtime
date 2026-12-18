# [MAIN-CODER][#573] The M37 snapshot-readable frontier RESOLVED — the snapshot system is HEALTHY (the M36 hypothesis retired with return-value probes); the REAL root cause found and FIXED: the stale `awaitup_deadline_hit_` marker soft-stopped every frame for the rest of the run (the CONT-132 null cascade — NPE 10295→0, ISE 15702→0); the board band still NOT claimed (the draw-phase text loop scoped for M38)

> Target: issue #573 (the 20-problem render ladder). RENDER_STATUS stays PARTIAL — the board band is still NOT claimed. A real engine defect is root-caused and fixed with before/after evidence; the M36 "snapshot readable frontier" is retired as a mis-attribution.

---

[MAIN-CODER][2026-12-18] **M37 executed the M36-scoped probe (the snapshot readable() frontier) end-to-end on main `a3be6785` (recovered, verified, clean). Three results: (1) the compose snapshot system is HEALTHY — new return-value probes (M37-RET/M37-SGET, in-tree, env-gated default-off) show `currentSnapshot()` (`Lho1;.h`) always answers a non-null snapshot (globalSnapshot `Lho1;.j` = an `Lkc0;` instance, the thread-local fallback correct), the record-chain walk (`Lho1;.r`) finds records (the 18 chain-exhaustion nulls all recover through the locked second walk), `readable()` (`Lho1;.s`) returns non-null records 55,139 times, and the error-thrower `Lho1;.q` NEVER fires — the M36 taxonomy class ("readable() returns null — impossible on ART") was a mis-attribution of a budget artifact; (2) the REAL root cause: the AWAIT-UP gate's per-tap marker `awaitup_deadline_hit_` is never cleared after the window closes — the fetch loops' 4096-pass sampler kept soft-stopping EVERY frame for the REST OF THE RUN, each soft-stop delivering the CONT-132 polymorphic-zero null to whatever chain was running (the snapshot family included) → the null cascade → NPE storm ×10295, ISE storm ×15702, the composition coroutine cancellation ("Parent job is Cancelling") → the surface collapse; (3) THE FIX (minimal, 2 sites): the 4096-sampled soft-stop is now guarded by `awaitup_deadline_active_` (the window flag) — post-fix: NPE 0, ISE 0, M36-SNAP 0, only the 2 by-design pressed-render unwind frames, all 16 frames complete, and the default face stays byte-identical `43b1ef7b` (the fix is tap-path-only).**

## 1. THE M36 HYPOTHESIS RETIRED (the snapshot system exonerated with direct evidence)

New probes (env `MINIANDROID_SNAP2_TRACE`, default-off, byte-inert — the no-env default face is byte-identical): the return VALUE of every snapshot-chain method, the `Lho1;.{j,b,c}` static reads, every throw inside `Lho1;/Lc41;/Lkc;`, and every abnormal frame exit of the family:

- `Lho1;.h` (currentSnapshot) ×81,685 returns — **zero null** (`threadSnapshot.get() ?: globalSnapshot` both healthy; `.j` = the `Lkc0;` globalSnapshot from `<clinit>`, non-null at every read).
- `Lho1;.r` (the record walk) ×68,291 returns — records found; the 18 exhaustion nulls all recovered via `.s`'s locked second walk (76 locked-path returns, all non-null).
- `Lho1;.s` (readable) ×55,139 returns — all non-null records (`Lmo1;/Ljo1;/Lvp1;...`).
- `Lho1;.q` (the error thrower) — **never invoked**; zero throws inside the family.
- The 4-7 `M36-SNAP` null-iget events per run were the CONSUMPTION of a null that `.s` never "returned" in the ART sense: the `.s` FRAME was soft-stopped mid-execution (probe: `[M37-EXIT] Lho1;.s exit_pc=65 halted=0 soft_stop=1`) and the CONT-132 law answered the caller's move-result with the polymorphic zero.

## 2. THE REAL ROOT CAUSE (the stale gate marker)

The S154 AWAIT-UP gate bounds the tap's pressed-state render (input priority). When it fires it sets the per-tap marker `awaitup_deadline_hit_` — which is cleared ONLY at the NEXT `awaitup_gate_begin`. The fetch loops' 4096-pass sampler checks `if (awaitup_deadline_hit_) → soft-stop` WITHOUT checking whether the window is still open — so after the single by-design fire (and the `gate_end` + `abort_reset` that close the window), **every ~4096 interpreter loop passes soft-stopped whatever frame was running, for the rest of the run** (493 abnormal snapshot-family exits in one run, events continuing to the last frame). Each soft-stop = a mid-chain null (CONT-132) → the NPE storm → the retry loops → the ISE storm → the coroutine cancellation → the post-tap surface collapse (the `1f32735a` face family).

Decisive cross-checks: with the gate fully disabled (`MINIANDROID_AWAITUP_GATE_MS=0`) the ENTIRE storm vanishes (NPE 0 / ISE 0) — proving the storm is purely the gate's artifact, not app behavior; with the gate at 1ms the storm is as bad (any mid-render interruption poisons).

## 3. THE FIX (minimal, 2 sites, tap-path-only)

`dalvik_interpreter.cpp` + `dalvik_engine.cpp` (the twin fetch loops): the 4096-sampled soft-stop now requires `awaitup_deadline_active_` (the window flag). The by-design behavior (the pressed-render unwind at gate fire, the hard backstop, the abort-reset flow) is unchanged. Byte-inert on the no-tap path: the default face `43b1ef7b` is byte-identical pre- and post-fix.

## 4. THE HONEST BOUNDARY (the board band still NOT claimed — M38 scoped)

Post-fix the tap chain is CLEAN (the click lands, the game starts — the board's ScatterMap data structures execute, the LazyGrid measure internals run) but the board still does not present: the post-tap frames burn their budget in a **DRAW-PHASE TEXT LOOP** (the same "New game" `Layout.draw` text op re-recorded ~3456× per frame — 61,269 recordings in a 700s-rebate run) and the board's first compose+measure is ~250M+ instructions (~550s at interpreter speed — beyond even a 700s wall rebate). The M38 lane: (a) the draw-loop root cause (the draw walk re-visiting one text node thousands of times), (b) the compose/measure throughput wall (#612's lane).

## 5. Gates on the changed tree (canonical form)

- battery-seq: **103/103 PASS, 0 FAIL**.
- #757 law test: **20/20**. check-source-parity: **92/92**.
- Anchor matrix: cpustats `d200915c` MATCH-PIN / mancala `488a1463` MATCH-PIN / dooz `43b1ef7b` — byte-equal to the M36 justified re-baseline / anothermonitor `403c3e97` + slot `3dcfb5ed` + tripeaks `5811e7a4` — each byte-equal to the M34/M35/M36 machine faces / droidtop MISSING-APK (documented).
- Probes byte-inert (the no-env default run == the pinned default face).
- Clean build: rc=0, timing recorded in the session receipt (no regression vs the 423s M36 baseline).

Evidence: `download/m37_dooz_evidence/` (screens with SHA256, the pre/post-fix cascade evidence with the timeline + the late-soft-stop proof + the census, reproducible commands, the anchor matrix, the battery log).

---

## PUBLICATION RECORD

- Published: comment **<COMMENT_ID>** (2026-12-18T<TSTAMP>Z),
  https://github.com/Sh-TB/MiniAndroid-Compatibility-Runtime/issues/573#issuecomment-7838682728
- body sha256 `cd3d12c88ecbd0998ef834fb07993db2004f848363defbe1ad3d6cbbcd271033`, readback byte-match verified (GET 200, sha equal).
- #573 stays **OPEN** (the board band NOT claimed — the draw-phase text loop
  is the scoped M38 lane).
- Session receipt commit: `1b7a9910` (pushed, remote-verified).
