# NEXT_ACTIONS.md — prioritized global integration queue

Impact-ranked per LAW 7 (runtime correctness > multi-app > API compat > shared infra > app-specific).
Updated 2026-11-29 after BATCH 2 deep-read + git-verified reconciliation (HEAD `42992d2a9`).

## Gate (owner decision — unblocks everything below)

- **G-0 (BLOCKING): push credential.** Every lane hits the same wall (proven in #570: fine-grained PAT has Issues:write, lacks Contents:write — `POST /git/refs` → 403 across 6 owned repos; hit by #573/#575/#599/#718/#719). The PAT stored in this sandbox's credential helper is additionally **DEAD (401 Bad credentials)** as of 2026-11-29. Provide a PAT with Contents:R+W (or run the B-2 pushes owner-side). Until then all landing work below stays LOCAL-COMMIT-ONLY.

## Queue

1. **B-1 (P0) — land the W21/W20/W17 gated stack** (#575 + #574 + #566): 17/17 cumulative diff sha256-verified (`w21_cumulative_src.diff`); carries F-C4-696..721 (NC Dagger 136/136) behind `MINIANDROID_F720_LAW` **DEFAULT-OFF** (dooz `a0fae907` byte-exact under OFF; ON = exact W20 record). Biggest single runtime unlock currently stuck as an issue comment. (`MINIANDROID_F720_LAW` 0 hits on main — grep-verified today.)
2. **B-2 (P0) — push the two fast-forward-ready green lines** (needs G-0): (a) #599 cpustats input-truth lineage `69ebc96c..a4503e4e` (F-NEW-689..693/724; pure FF, owner-side push per #599 C24–C28); (b) #718/#719 layout-geometry convergence merge `bf6b9a7a` (84/84 law battery; merge-base `fd160507`) — reconstruct via `MERGE_RESOLUTION.patch` (sha256 `abf2d311…`, applies clean on `4efb0f21`) if the coder sandbox is gone.
3. **B-3 (P0) — A-1 boolean-arg law** (#636 systemic; re-verified NOT landed today): `DalvikValue::as_bool` reader + sweep the 574 `args[N].type == INT32` sites in `src/dex/` (1 bridge + 5 domain files); law test text on #636 artifacts 51–54.
4. **B-4 (P1) — A-R5 Collections/R23 face** (#581): patch sha16 `35e0c189b6d21746`, base `14c4bf4e` — lands the 16 `java.util.Collections` algorithmic methods + R24/R25/R27.
5. **B-5 (P1) — #599 G3 sysfs virtual8 law** (F-NEW-646c): `MINIANDROID_SYSFS_MODEL` 0 hits on main; make virtual8 default or emit `[SYSFS-MODEL]` boot line (CS-8 lesson: silent dead 0% renders).
6. **B-6 (P1) — legacy intake, re-verified absent today**: F-NEW-673/674/675 (#619; `rl_wrap_w`/`btn_inset` 0 hits); S206 assetfd/dpi stack (#521; `effective_density_dpi` 0 hits).
7. **A-4 (P1)** — #441 Mindustry AATLS atlas fix `3b334198` verify (~1000s run) + regression A/B + RSS watch — unchanged.
8. **A-6 (P2)** — register `s248_color_parse_law_test` (38 models, patch on #618) into TEST_LAW — re-verified absent today (only the unrelated `s248_sqlite_cursor_contract_test` exists).
9. **Q7 feedback loop (LAW 5)** — post integration-audit comments: #717 (batch-2 convergence report — text prepared in `download/issue717_convergence_comment.md`), #719 §6 (push-credential status), #575 (W21 verdict request), #599 (B-2 ack), #581 (R23/R24/R25 verdicts), #579 (R14/R21 verdicts).
10. **Q1/Q2/Q4/Q5/Q6/Q8** — unchanged (wave10 fixes; s236 re-port; m16-litehtml decision; compose host design; monolith fate; #597 span-payload).

## Completed / retired

- **Q3 TableLayout column law — DONE** (`2c36ac34f` pushed; ancestor-verified today; t283 battery 22/0; AOSP findLargestCells comments present at `layout_inflater.cpp:3902/:4834`).
- #577 interpreter residue — LANDED via `b24e1765`/`73a238ce` (ancestry-verified today); A-R3 R2/R4 — LANDED via `f34a4b12`; F-NEW-685 — LANDED via `96878de8`.

## Blocked / parked

- cont24/skeleton-light (534 commits) — catalog-only until a review wave.
- #618/#619/#620/#623 app campaigns — CLOSED; F-NEW-673/674/675 individually verified ABSENT from main (batch 1 + today).
- #441 Mindustry deeper waves — blocked on A-4 verification cycle (2-core host, ~1000s run).
