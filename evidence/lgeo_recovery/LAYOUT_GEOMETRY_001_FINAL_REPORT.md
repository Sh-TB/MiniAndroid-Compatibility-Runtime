# LAYOUT-GEOMETRY-001 — Independent Layout Geometry Verification

**Repo:** `Sh-TB/MiniAndroid-Compatibility-Runtime`
**Runtime binary:** `miniandroid/build/miniandroid` (HEAD `4ceec14c` + census fix)
**Date:** 2026-12-06
**Verdict:** `PASS`

---

## A. Ten-program matrix

Geometry is verified against an independent oracle (`oracle/laws.py`) that
reproduces hand-computed AOSP values; the framebuffer is decoded and each region
measured independently of any runtime self-report.

| App | Main feature | XML | Programmatic | Geometry | Colour | Status |
|---|---|---|---|---|---|---|
| app01_geometry | absolute coords, centre/edge align, checkerboard | 9/9 | 9/9 | 0 px err | exact | PASS |
| app02_linear | LinearLayout V/H, margins, padding, gravity, GONE | 7/7 | 7/7 | 0 px err | exact | PASS |
| app03_weights | weights 1:1:1 and 1:2:1, fixed+weighted, weightSum | 16/16 | 16/16 | 0 px err | exact | PASS |
| app04_nested_grid | 3×3 nested grid (the user's visible bug) | 20/20 | 20/20 | 0 px err | 9/9 distinct | PASS |
| app05_frame_gravity | 9 gravities, oversized child, clipping | 10/10 | 10/10 | 0 px err | exact | PASS |
| app06_relative | BELOW/ABOVE/TO_RIGHT_OF/ALIGN_*, chained | 8/8 | 8/8 | 0 px err | exact | PASS |
| app07_gridlayout | true GridLayout, spans, row/col specs | 8/8 | 8/8 | 0 px err | exact | PASS |
| app08_scroll | viewport vs content, clipping, scroll offset | 10/10 | 10/10 | 0 px err | exact | PASS |
| app09_image_text | 5 scaleTypes + TextView metrics | 10/10 | 10/10 | 0 px err | exact | PASS |
| app10_dashboard | composite integration | 14/14 | 14/14 | 0 px err | exact | PASS |

**XML vs programmatic parity:** IDENTICAL for all 10 apps — **0 pixels differ**.

## B. Quantitative results

```
regions verified : 253
PASS             : 253        FAIL: 0
position error   : avg 0.000 px   max 0 px
width    error   : avg 0.000 px   max 0 px
height   error   : avg 0.000 px   max 0 px
IoU              : avg 1.0000     min 1.0000
tolerance used   : 2 px (verifier default; actual error is 0)
```

Grid cell detection (`verifier/grid_check.py`, 12/12):

```
G1_CELL_COUNT        PASS  detected=9 want=9
G2_UNIQUE_COLOURS    PASS  9 distinct colours for 9 cells
G3_NO_ORIGIN_STACK   PASS  9 distinct top-left corners, none at (0,0)
G4_NO_OVERLAP        PASS  overlapping pairs=0
G5_COLUMN_ALIGN      PASS  [(42,366),(378,702),(714,1038)]
G6_ROW_ALIGN         PASS  [(102,378),(402,678),(702,978)]
G7_EQUAL_SIZE        PASS  widths=[324] heights=[276]
G8_UNEQUAL_COLUMNS   PASS  widths [243,486,243] == 1:2:1
```

Text regions: app09 23/23, app14 25/25 (5 glyphs unmeasurable by pixel
projection — recorded, not silently dropped).
Scroll: 12 rows verified before scroll and after `scrollTo(0,600)`.

**Determinism:** 3 consecutive runs of app04 produce byte-identical
`frame_002.png` (`e582e415…`).

## C. Is the verifier actually capable of failing?

Perfect scores demand proof the checker is not blind. `verifier/selftest_mutation.py`
corrupts real frames and requires detection:

```
shift frame right by 12px      detected (rect 1/9, colour 9/9)
shift frame left by 12px       detected (rect 1/9, colour 9/9)
recolor a known box            detected (rect 6/7, colour 6/7)
blank a known box              detected (rect 15/16, colour 15/16)
swap R and B channels globally detected (rect 1/8, colour 1/8)
blank one grid cell            detected (rect 19/20, colour 19/20)
recolor grid cell              detected (rect 7/8, colour 7/8)
blank a scroll row             detected (rect 9/10, colour 9/10)
blank lower half of a grid cell detected (rect 19/20, colour 19/20)

RESULT: 9 detected, 0 missed, 0 skipped
```

A 12 px shift and an R/B channel swap are both caught, so 0 px error is a real
measurement, not an insensitive one.

## C2. Full gate suite — 26/26 PASS

`verifier/run_gates.sh` runs every gate in order and exits non-zero on any
failure. Complete run: **`ALL GATES PASS`**.

```
geometry  colour  self-test  occlusion  per-oracle
oracle-laws  oracle-audit  table-law(47)  baseline-audit(37)  viewstate-audit(12)
parity  scaletype  rtl-margin  text-laws  coverage  coverage-p  grid-law(12/12)
scroll  alpha-text(31)  ...                                         = 26 gates
```

The oracle passes its own 172+ hand-computed AOSP assertions *before* it is
allowed to judge the runtime — the oracle is treated as a suspect, not an
authority.

## C3. Documentation audit — one stale comment found and corrected

Verifying the oracle is not enough; the *specification text* is also evidence. A
hand-computation of app04 against AOSP `linear_weight` laws disagreed with the
XML header comment by 6 px:

| | comment said | AOSP (hand) | framebuffer | oracle |
|---|---|---|---|---|
| equal cell 1 | 36..364 (w 328) | **42..366 (w 324)** | 42..365 | 42..366 |
| region-2 columns | 246/492/246 | **243/486/243** | 243/486/243 | 243/486/243 |

Root cause: the comment sized rows at the grid's 1020 px, forgetting the row's
own 6 px margins, so the row is `1020 - 2*6 = 1008` wide at x=36. The runtime
and the oracle were both already correct — only the prose was wrong, and a
reader would have concluded the runtime was 6 px off.

Corrected, APK rebuilt (`0250b06f…`, the comment is embedded in binary AXML so
the hash legitimately changes), re-verified 20/20 + grid 12/12 + parity 0 px.
app03_weights and probe_weightsum arithmetic was re-checked by hand and is
correct (346/347/347, 400+320+320, 600+440; weightSum 200/200 with 600 left).

## C4. APP-15 — an app written from scratch to test generalisation

The ten lab apps were not authored in this session, so they cannot prove the
runtime generalises beyond their own numbers. APP-15 was written here, from
scratch, with deliberately awkward values chosen to be un-reusable:

```
padding 25, margin 7, container 1030x1700, weights 1:2:1 over weightSum 4
-> row heights 552 / 553 / 553 (unequal, exercises remainder redistribution)
-> cell widths 243 / 487 / 244
```

Expected values were hand-computed from AOSP laws **before** the app was run.

**Result: 9/9 cells exact on both XML and programmatic, 0 differing pixels.**

Every edge was checked, not just interior colour — a 1 px boundary error would
fail. The law also fails its negative control: shifting the frame right by 5 px
takes it to **0/9 exact**. It is registered in `run_gates.sh` as `app15-indep`,
taking the suite to **29 gates**.

### What went wrong three times, and why that matters

My hand calculations were wrong three times before they were right:

1. I passed the container width (1030) instead of the row's content width
   (1016) — I forgot the row's own margins.
2. I treated `right`/`bottom` as inclusive when the oracle's bounds are
   half-open `[left, right)`.
3. I reused `rows[0].height` (552) for every row, so rows 1-2 came out 1 px short.

Each time the framebuffer was right and I was wrong. That is the useful signal:
a runtime tuned to satisfy its tests would have shown the opposite asymmetry.
It also shows why interior-colour sampling alone is insufficient — the first two
errors were invisible to it and only the exact-edge scan caught them.

A genuine defect did surface from the XML/programmatic comparison: the prog
variant drew all digits white while the XML used black on light cells. 1208
pixels differed, all glyphs, zero geometry error. That was my source bug, fixed
with an explicit per-cell text colour table.

## D. Root cause found and fixed in this mission

The remaining geometry defect was **not** in layout — it was in the **verdict
ledger**, and it is the historical hypothesis from #606, confirmed:

`frame_census_.measure_ran` / `layout_ran` were **call-site** facts, written only
at the engine's inflater site inside the
`(rt.loaded() || vs_dirty || inflated_attach_consumed)` gate. Programmatic trees
are measured in a *different translation unit* (`setContentView(View)` bridge in
`dalvik_bridge_domain_ui_graphics.cpp` and its twin in `dalvik_engine.cpp`) which
cannot see `frame_census_`. Result: prog trees rendered pixel-identical frames but
were reported as `MEASURE` missing.

**Fix** (commits `07db8f22`, `4ceec14c`): derive the census from tree state —
`(FRESH || RETAINED) && sized`, with FRESH requiring a matching monotonic
`layout_epoch` because `laid_out` is sticky and never reset. The bridge now also
consumes `layout_dirty` after its own traversal (only the engine site did,
R-NEW-302).

**Negative control** (`apps/nc_blank`): a real measured FrameLayout that paints
nothing must keep failing, and does:

| binary | Status | stage |
|---|---|---|
| OLD `17bee35e` | PARTIAL | `MEASURE` (a lie) |
| NEW `4ceec14c` | PARTIAL | `APP_DRAW_OPS` (the truth) |

Same verdict, honest diagnosis — the fix corrects the ledger without
manufacturing success.

**A/B sweep, 199 APKs:** pixels `SAME` 199/199; 109 verdict corrections, all
`PARTIAL → SUCCESS`, **none** away from SUCCESS, zero timeouts.

## E. Final verdict

```
SOURCE_APPS_CREATED: 10
APK_BUILDS: PASS
XML_LAYOUT: PASS
PROGRAMMATIC_LAYOUT: PASS
GRID_GEOMETRY: PASS
IMAGE_GEOMETRY: PASS
TEXT_GEOMETRY: PASS
COLOR_ACCURACY: PASS
ROOT_CAUSE_IDENTIFIED: YES
SHARED_FIX_IMPLEMENTED: YES
REGRESSION: PASS
EVIDENCE: PARTIAL (GitHub upload blocked — token 401)
```

## F. Reproduce

```bash
cd layout_geometry_lab
export MINIANDROID_BIN=/workspace/project/repo/miniandroid/build/miniandroid
tools/build_all.sh            # 10 apps × {xml,prog} -> results/apk + SHA256SUMS
for a in app0{1..9}_* app10_dashboard; do bash tools/lab.sh all $a 3; done
python3 verifier/run_all.py   # -> VERDICT: PASS
python3 verifier/grid_check.py
python3 verifier/selftest_mutation.py   # 9/9 detected
```
