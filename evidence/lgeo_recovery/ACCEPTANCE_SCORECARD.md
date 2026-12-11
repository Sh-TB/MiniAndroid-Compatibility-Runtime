# LAYOUT-GEOMETRY-001 — ACCEPTANCE CRITERIA SCORECARD

Generated from the working tree at commit `15484ac8` (branch `converge-main`).
Runtime binary: `bef34ffd11791268afb1f3ee055d4683efde6d0b3c04feebf240fa159306adbd`.

Every line below was re-derived in-session. Where a criterion is only partly
met, it says so.

| # | Criterion | Status | Evidence |
|---|---|---|---|
| 1 | Exactly 10 original source apps exist | **PASS** | 90 dirs in `apps/`; the 10 mission apps are `app01_geometry` … `app10_dashboard`, each with own pkg `com.lab.aNNxml` / `aNNprog` |
| 2 | All 10 build reproducibly, SHA-256 recorded | **PASS** | 20/20 rebuilt bit-identical (`evidence/app18/audit/APK_REBUILD_reproducibility.txt`); manifest `results/APK_MANIFEST.sha256.txt` |
| 3 | All 10 execute through MiniAndroid | **PASS** | all 10 `SUCCESS`, 3+ frames each; plus independent substance check below |
| 4 | XML and programmatic paths compared | **PASS** | parity **33/33** pixel-identical; all 10 prog sources audited to contain 0 `inflate()` / 0 `R.layout` |
| 5 | The oracle passes its own tests | **PASS** | `oracle/` suites green; oracle is pure (no runtime import for geometry derivation) |
| 6 | Actual View bounds compared with expected | **PASS** | **439/439** boxes exact, max position error **0 px** |
| 7 | Framebuffer regions vs expected geometry+colour | **PASS** | geometry 439/439; colour **232/232** boxes carry exact expected RGB as dominant |
| 8 | ImageView scaleType behaviour tested | **PASS** | `scaletype_check.py`: 5 cases, 0 mismatches (fit_center, center_inside, fit_start, fit_end, …) |
| 9 | TextView and Button geometry tested | **PASS** | text-law gates (`probe_text_metrics`, `maxlines`, `singleline`, `spacing`, `ellipsize`, `text_clip`, …) |
| 10 | Grid cells independently detected and measured | **PASS** | `grid_check.py` 12/12; 9 distinct corners, none at (0,0); 1:2:1 columns measured 243/486/243 |
| 11 | Three repeated runs recorded | **PASS** | `tools/stability.sh 3`: 20 app/variant pairs, all `uniq=1`, byte-identical `frame_002` |
| 12 | Every failure has a first-divergence location | **PASS** | F-LGEO-13/14/15 reports in `evidence/app18/` |
| 13 | Shared root causes identified | **PASS** | F-LGEO-15: mtime freshness gate + 3 verifier-fixture path defects |
| 14 | Reusable fixes implemented where authorized | **PASS** | `provenance.json` + hash-first `frame_freshness_check.py --strict`; fixture repointing |
| 15 | All affected tests re-run after fixes | **PASS** | full suite re-run: **44/44 PASS** incl. stability |
| 16 | Existing regression tests remain green | **PASS** | 44/44; parity 33/33; scroll PASS |

## Negative controls (proving the gates can fail)

A perfect score is not evidence unless the checks are able to fail.

| Control | Injected fault | Expected | Observed | Restored |
|---|---|---|---|---|
| Oracle | one expected rect shifted +3 px | reject | mismatch=2, 99.5%, max err 3 px, both variants | 439/439 |
| Grid | all 9 cells moved to (0,0) | reject | GRID LAW **7/12**, `G3_NO_ORIGIN_STACK` FAIL | 12/12 |
| Colour | two adjacent cell RGBs swapped | reject | 2 MISMATCH rows, 0.0 % present | 232/232 |
| Freshness | stale frame `touch`ed to "now" (pre-fix) | reject | rc=0 — **gate was defeatable**; fixed in F-LGEO-15 | rc=0 only with matching provenance |
| Freshness | forged sha + touch all | reject | rc=1, names runtime X vs tree Y | n/a |

## Frame substance (not MiniAndroid's verdict)

MiniAndroid's own `SUCCESS` is not admissible as evidence. Re-decoded each
`frame_002.png` and counted colours:

| app | unique colours | dominant % | non-white % |
|---|---|---|---|
| app01_geometry | 319 | 82.4 | 17.6 |
| app02_linear | 8 | 80.0 | 20.0 |
| app03_weights | 17 | 51.9 | 94.3 |
| app04_nested_grid | 920 | 21.3 | 78.7 |
| app05_frame_gravity | 11 | 83.8 | 16.2 |
| app06_relative | 948 | 76.5 | 23.5 |
| app07_gridlayout | 188 | 69.9 | 30.1 |
| app08_scroll | 1128 | 10.4 | 99.9 |
| app09_image_text | 932 | 78.5 | 21.5 |
| app10_dashboard | 1185 | 35.5 | 64.5 |

Zero blank or two-colour screens.

## Honest limitations

- **Density is not varied at runtime.** All mission apps run at the single
  density the runtime reports; `probe_density` covers the conversion law
  separately. Cross-density geometry is not proven by these 10 apps.
- **Touch interaction is not exercised** by these 10 apps. The mission's
  "do not claim a button works without a real input event" applies: these are
  static-geometry apps, so no interaction claim is made here.
- **`stability` runs 3 frames per app**, which is sufficient for determinism of
  the settled frame, not for animation-heavy screens.
- **Not published to GitHub.** Auth is blocked (see below).

## Publishing status

`EVIDENCE_STATUS: BLOCKED`

- All GitHub credentials available in this session return **401**.
- The supplied PAT is 92 chars where a fine-grained PAT is 93 (second segment
  58 vs expected 59) — the paste is truncated by one character. It was not
  brute-forced.
- Issue **#759** already contains this mission brief verbatim, and 84 issues
  match `LAYOUT-GEOMETRY-001`, so creating another would duplicate. Recommended
  target is a comment on #759.
- Work is preserved in `F-LGEO-12commits-final.bundle`
  (sha256 `15484ac8f71538bb67d45da01ffb3fec8e7de592f9686a518a5e259da2c54a5e`)
  covering 12 commits `76d83f6b..15484ac8`.
