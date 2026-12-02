# RENDER-100 complete — 100% render coverage of the CPU Stats surface map (visual + interactive verification included)

**Binary:** `cd9095e787e1e610` (lane `render100` @ `fde32f70`, main @ W25-B `ea189e2f`) · **APK:** jp.takke.cpustats v2.2.2 [26] (sha256 56e91654…) · platform-26 framework_res arsc 6e11f97a (6892 entries) · virtual8 sysfs model

## 1. Render identity — every archive golden reproduced byte-exact

The full golden map from `cpu-stats-full-evidence` (w33→w39) defines 7 render surfaces beyond the previously-confirmed main/config/toggle set. `r6_surface_wall.py` replays each surface with the archive's exact choreography, **2 passes**, on the current binary — **24/24 pinned frames MATCH per pass, 0 MISMATCH** (`R6_SURFACE_WALL_PASS`):

| Surface | Journey | Face (sha16) |
|---|---|---|
| main settled / min | launch | `59c1c1c6fcd684e0` / `65ebe061d70cb0d3` |
| config (Settings) | tap 940,74 | `84bc01df002e6f6c` (w38 one-copy) |
| about | menu→About (885,346) | `100b1c3e506cc32a` |
| menu (overflow) | tap 1027,74 | `e65ccba86da79f3f` |
| hide notification | menu→Hide (885,220) | `62593a0c30cda2b2` |
| exit | menu→Exit (885,472) | `5212a530bb1f5808` |
| about-back revival | back@5 | menu→about→`59c1c1c6` |

about / menu / hide / exit / about-back were reproduced byte-exact on the lane **for the first time** — that closes the last uncovered surfaces: **coverage = 100% of the archive's golden map.**

## 2. Visual confirmation (human-verified + self-verified)

A 10-face labeled sheet was built from the fresh runs and inspected by eye (`download/render100_visual_check/render_sheet.png`): real CPU Stats UI — toolbar with the stacked-bar icon, `2.0 GHz [Core 4: 69%]` summary card, Core1..8 rows with red/yellow/green bars, Settings with On Boot visibly flipping CHECKED→UNCHECKED after the tap, About `Version 2.2.2 [26] © Hirasawa TANEUCHI`, the overflow menu (Hide Notification / About / Exit), and the revival after back. Native-resolution crops confirm pixel-sharp text and bars. The cold-start pre-icon frame and the unpinned settling frames (f001/f002) were identified and documented — transient, not defects.

## 3. Interactive verification — `R7_INTERACTIVE_PASS`, 16/16 checks

Independently re-verified end-to-end (`r7_interactive.py`, fresh runs, same binary):

- **menu load**: tap (1027,74) → `e65ccba8` loads and holds f002..f005 — PASS
- **menu items respond**: About item → `100b1c3e`; Hide item → `62593a0c` (+ notification receipts); Exit item → `5212a530` — three items, three distinct render responses — PASS
- **navigation stack**: back@5 from About → main revival `59c1c1c6` at f005/f006/f008 — PASS
- **toggle**: `84bc01df` → `7ee8a1f0` + CHECKED_CHANGED ×30 (exactly the archived era's receipt count) + `[PREFS] Saved … (2 entries, atomic, escaped)` persistence receipt — PASS
- **law gates on the same binary**: s703 3/3 · s647 17/17 · f714 9 passed, 0 failed — PASS
- 0 uncaught exceptions, 0 nonzero-rc across all runs

## 4. Bug found & fixed during the extension

The back event must be a **single CLI token** (`--back@5`); the two-token form (`--back back@5`) mis-parsed, the back never fired and the About face stuck through f008 (rc=1). Fixed to the archive's construction; both passes now byte-exact. A delivery-level staleness bug (saved aboutback faces carrying bug-era bytes) was also caught by the re-check and refreshed from the fresh run dirs.

## 5. Audit chain behind this (W24/W25)

Three sandbox recycles were fully re-recovered mechanically via the persisted chain (`r100_recover.sh` + `r4_recover2.sh` + `r4c_extract_and_run.py` + `r5_stage1/2/3.sh`), zero manual source edits; journeys byte-exact ×5 across recoveries; corpus 18/18 canonical apps DETERMINISTIC; battery 67/67 PASS; golden diff 11 MATCH + 3 pixel-identical faces; stage-7 repro from the bundle: fresh clone → build rc=0 → all gates → main f003 byte-exact.

## 6. Delivery

`download/render100_delivery/` — **181 files, 181/181 SHA256 verify OK** (faces, surfaces, visual_check sheet+crops, harness, logs, manifests, honest LOST rows). `download/render100_r6_surfaces/` (45 faces + README + results).

## 7. What was pushed

- `main` → `ea189e2f` (**W25-B**): W24 (RENDER-100 final landing: three-recycle scripted recovery + full audit chain, 179 files) + W25 (surface wall, 100% coverage) + W25-B (visual confirmation pass + staleness fix). The old remote tip was preserved at `archive/w23-d-lineage-20261119` before the update — nothing discarded.
- `render100-lane-r3-final` → the lane commits (object-store insurance).

**Labels: RENDER-100 COMPLETE; COVERAGE 100%; VISUAL CHECK PASS (human-verified); INTERACTIVE PASS 16/16; GATES PASS; DELIVERY 181/181.**
