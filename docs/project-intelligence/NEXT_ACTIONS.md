# NEXT_ACTIONS.md — prioritized global integration queue

Impact-ranked per LAW 7 (runtime correctness > multi-app > API compat > shared infra > app-specific).
Updated 2026-11-29 after the LANDING WAVE (C10): G-0 unblocked, B-1/B-3p1/B-5/B-6h1 LANDED, B-4 retired.

## Gate

- **G-0 — RESOLVED**: fresh Contents:R+W PAT installed in the repo-local credential helper (2026-11-29); push + issue comments working (API 5000/5000). Standing law repeated: any PAT that has touched a session log stays revoked; rotate on sight.

## Queue

0. **CPU Stats gate (P0, in flight)** — the registerCallback→RCL hop debug (one session), then 3×66 battery + 5-state screenshots + taps on ac7b72b3c lineage; report comment 7258630937. ALSO P0: port the W21 engine.cpp hunks into the live split TUs (DALVIK_SPLIT dead-code debt).
1. **B-3 remainder (P0) — the 574-site boolean-arg REJECTION sweep** (#636): phase 1 is on main (`DalvikValue::as_bool()` contract + `s646_boolean_arg_law_test` 15/15; the mechanical aliasing sweep was attempted and honestly REVERTED — the union NSDMI makes make_bool values alias deterministically here, so the sweep must be per-site semantic). Convert `args[N].type == INT32` → `is_integral()`/`as_bool()` ONLY at setter-decode sites where the property is boolean-typed; run s235/s238/s646 after each file.
2. **B-2 (P0) — push the two fast-forward-ready green lines**: (a) #599 cpustats input-truth lineage `69ebc96c..a4503e4e` (F-NEW-689..693/724; pure FF — the objects exist only in the coder sandbox, owner-side push or re-post as patches); (b) #718/#719 layout-geometry convergence merge `bf6b9a7a` (84/84 law battery; merge-base `fd160507`) — reconstruct via `MERGE_RESOLUTION.patch` (sha256 `abf2d311…`, applies clean on `4efb0f21`) if the coder sandbox is gone.
3. **B-6 remainder (P1) — S206 assetfd/dpi stack** (#521; `effective_density_dpi` 0 hits): the 10-part receipted stack on-issue; apply-check + land like the W21 wave (parts reassembly + semantic validation; expect drift vs current main).
4. **CONT-133 (P1, coder-side precondition)** — dooz distinct-count law `49f0b649` (patch sha16 `960f98d7af04d630`) targets the S240 tip `0dae5fb8` (s241 lane lineage, not on remote): the base must be reconstructed (or the patch re-based onto current main) before landing.
5. **A-4 (P1)** — #441 Mindustry AATLS atlas fix `3b334198` verify (~1000s run) + regression A/B + RSS watch — unchanged.
6. **A-6 (P2)** — register `s248_color_parse_law_test` (38 models, patch on #618) into TEST_LAW — still absent.
7. **A-7 (P3)** — #354 empty-view-tree family (≈43 tickets shared root) — unchanged.
8. **Q7 feedback loop (LAW 5)** — DONE for this wave: #717 batch-2 convergence (issuecomment-7256609874) + #717 follow-up + landing receipts #575/#619/#599/#636. Remaining verdict requests: #579 (R14/R21), #575 (F-C4-720 ON-state NC record + the 638b re-merge against the `bundle:` convention), #599 (B-2 FF push ack).
9. **Q1/Q2/Q4/Q5/Q6/Q8** — unchanged (wave10 fixes; s236 re-port; m16-litehtml decision; compose host design; monolith fate; #597 span-payload).

## Completed / retired

- **B-1 — DONE (C10)**: W21 17/17 gated stack landed (receipt on #575); one real W21 regression found by the battery and fixed (F-C4-638b duplicate getExtras arm vs F-NEW-642); `MINIANDROID_F720_LAW` DEFAULT-OFF; F-C4-696..721 chains on main.
- **B-3 phase 1 — DONE (C10)**: as_bool contract + s646 15/15 (see B-3 remainder for the sweep half).
- **B-4 — RETIRED**: A-R4 landed `b24e1765` (S215 verdict); A-R5 landed `39b7ab69` (#584 GP receipt; r25_dispatch_matrix/setLength/nCopies present on main) — batch-2's #581 verdict row corrected in the ledger.
- **B-5 — DONE (C10)**: G3 sysfs virtual8 law landed (F-NEW-646c family, env opt-in).
- **B-6 first half — DONE (C10)**: F-NEW-673/674 landed CLEAN (#619 receipt); 675 = R36 record.
- Q3 TableLayout column law — DONE (`2c36ac34f`); #577 interpreter residue — LANDED (`b24e1765`/`73a238ce`); A-R3 R2/R4 — LANDED (`f34a4b12`); F-NEW-685 — LANDED (`96878de8`).

## Blocked / parked

- cont24/skeleton-light (534 commits) — catalog-only until a review wave.
- #618/#619/#620/#623 app campaigns — CLOSED (deliverables landed or recorded per receipt).
- #441 Mindustry deeper waves — blocked on A-4 verification cycle (2-core host, ~1000s run).
