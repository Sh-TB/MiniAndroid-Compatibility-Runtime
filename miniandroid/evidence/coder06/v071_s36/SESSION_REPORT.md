# CODER-06 — S36 Session Report (2026-12-10/11): the #599 frequency-number card is LIVE

Branch `coder06/v071` (worktree lane_v071) @ v0.0.7.1 + S35 (`3e069176`) + this session.
Binary: clean `make -j2` build (398 s, rc=0), sha256 `360bd2c240954e61869f6d7ca4560e4ccff498a3b4f2e104599affc145506f26`.
Input APK: `jp.takke.cpustats_26.apk` SHA-256 `56e916543f7cb36d0a02e942a9bebe68e22f0014f58ea622340f704463043543` (the pinned identity, unchanged).

## 1. The user's finding (reproduced from the delivered S35 run D)

The S35 fix made the per-core bars live, but the FIRST CARD on the preview screen
(the frequency card: `activity_preview_freq`, `ImageView freqImage`) still rendered
as an EMPTY dark rounded box. The user's diagnosis (Persian, verbatim intent): "in
that empty card — if it read the digits, it should have written a number; the
display problem is solved but that remains, so it can't be said 100% loaded."
The REAL app shows the current frequency THERE AS A NUMBER IMAGE — the card should
display "1.9" for 1.9 GHz.

## 2. Root cause (THREE stacked gaps, all evidence-pinned)

**The card's icon is not a PNG.** `PreviewActivity.showCpuFrequency` sets it via
`imageView.setImageResource(ResourceUtil.getIconIdForCpuFreq(currentFreq))`, and
`getIconIdForCpuFreq(1.9 GHz)` returns the `freq_1` family — an XML **layer-list**
(`res/Yd1.xml`): item1 `@drawable/freq_bg` (a 92x98 dark plate PNG) + item2 digit
bitmap + item3 dot bitmap + item4 digit bitmap, each with `@dimen` left/top insets
and `gravity="left"` — i.e. the glyph composite "1" + "." + "9" = **"1.9"**.

- **Layer 1 — the decode law mis-classified layer-lists.** In
  `vector_decode.cpp`, `<layer-list>` shared the L-S95-STATELIST-1 branch with
  `<selector>`/`<level-list>`: "render the FIRST state-less `android:drawable`
  item only". A LayerDrawable is not a state machine — the decode returned ONLY
  the bottom plate (`res/Dj.png` 92x98) → the empty dark box. S88-IMG on the S35
  binary pinned it: `path=res/Yd1.xml dec=92x98` (= exactly the plate's size).
- **Layer 2 — `<bitmap>` children were unrepresentable.** Items whose drawable
  is a `<bitmap android:src="…" android:gravity="…"/>` CHILD (no
  `android:drawable` attr) were skipped entirely by the first-match loop.
- **Layer 3 — `@dimen` references collapsed to 0.** `android:left="@dimen/freq_left1"`
  compiles as a typed REFERENCE; the decode path had no dimen channel, so every
  inset became 0 px and the three glyphs stacked at the same origin (first fix
  attempt rendered ONE overlapping glyph — the "9" — before Layer 3 was fixed;
  VLM-pinned on the intermediate run).

## 3. THE FIX — F-NEW-870 (+870a), one law, three sites

- **F-NEW-870 — LAYER-LIST SRC-PATH COMPOSITING** (`decode_layer_list` in
  `vector_decode.cpp`; `<layer-list>` split out of the selector branch):
  ALL items compose bottom→top in document order (AOSP LayerDrawable.inflate);
  an item's drawable = `android:drawable` ref/literal color, or the first inline
  child — `<bitmap>` (src+gravity; AOSP Gravity.apply: FILL stretches,
  LEFT/START 0x3, RIGHT/END 0x5, TOP 0x30, BOTTOM 0x50, CENTER_* anchor at
  INTRINSIC size; an axis with no bits defaults to FILL — BitmapDrawable's own
  default), `<color>`, or an inline `<shape>` with `<solid>` (other shape
  features stay in the paint-path laws, skipped with a named counter, never
  silently). Intrinsic = max over pixel layers of (child intrinsic + insets);
  all-color lists raster at the 64px state-list convention. Source-over
  composite per pixel.
- **F-NEW-870a — the @dimen channel** (`VectorImageRef.is_dim/dim_value/dim_unit`
  + `image_ref_resolver()` resolving DIMENSION-typed ARSC values): the
  decode-path edition of the F-NEW-360 law. The engine resolver already lived
  where the ARSC lives; only the channel was missing. Inset units: px as-is,
  dip/sp × density/160, pt/in/mm by their physical ratios.
- The selector/level-list first-match law is UNCHANGED (regression row SEL1).

## 4. TESTED results (run E: the exact run A command on the fixed binary)

`MINIANDROID_SYSFS_MODEL=1 ./build/miniandroid run --trace-live --dump-view-tree --dump-api-trace -o <out> --max-seconds 45 <apk>` → **rc=0**.

- Sampler cadence unchanged from run D: 9 parked-body resumes at exactly 5000 ms
  (drain receipt `resumed=9, virtual 0→45000 ms`), 10× `GatherThread: start`
  (1+9), 9× `[F868-SKIP]`.
- The frequency card now displays **"1.9"**: the composite decode of
  `res/Yd1.xml` — gfx provenance records `layer-list->rgba 107x103
  DECODED=True DRAW_CALLED=True` (was: `state-list->palette→rgba` 92x98, the
  bottom plate only). VLM-verified on the full before/after composite
  (`download/cpustats_before_after_s36.png`): LEFT = empty rounded box; RIGHT =
  "1.9" in the box; all 8 core rows live in both; NO other pixel change
  (full-screen diff 0.42%, confined to the 189x189 card region).
- The honest /proc/stat position is unchanged (app-side SDK gate, `fallback[35]`).

## 5. Gates + regressions (all on the clean fixed binary)

| Gate | Result |
|---|---|
| s36_layer_list_decode_test (NEW, 8 rows) | 8/8 |
| s647_cpustats_runtime_law_test | 29/29 |
| s35_tracker_report_honesty_test | 16/16 |
| simple_test (core) | 4/4 |
| s130_laws_test | 51/51 |
| s646 / s98_prefs / s240 / s241 / gp582 | 15/15, 15/15, 4/4, 3/3, rc=0 |

Regression matrix (event signatures vs the S35 records, byte-compared):
AnotherMonitor #758 **zero-drift** (n=5, rc=1); cpuspy v2.04 **zero-drift**
(n=2, rc=0); a2048 **zero-drift** (n=1, rc=0).

## 6. Honest status after this session

- The frequency card displays the live number ("1.9") — the app's genuine
  preview-screen behavior at the runtime's Android-15 identity, updating every
  5 s sample (the icon re-picked per sample through `getIconIdForCpuFreq`).
- The per-tick value is deterministic on the modeled virtual8 profile (static
  freq per run) — unchanged device-profile property, documented in S35 §5.
- REMAINING (not regressions, honest backlog): the toolbar navigation-icon area
  of the preview screen is still visually empty (the app's `setActionBarLogo`
  path — no setNavigationIcon call was observed in the trace; needs its own
  evidence pass before any claim).

## 7. Artifacts

- Evidence: `evidence/coder06/v071_s36/{run_e_fixed,regress_anothermon,regress_cpuspy,regress_a2048}/`.
- Before/after composite: `download/cpustats_before_after_s36.png` (VLM-verified).
- Final frame: `download/cpustats_run_e_after_s36.png`.
- Fixture generator: `scripts/s36_gen_fixture.py` → `tests/s36_layer_decode_bytes.h`.
- Laws: F-NEW-870, F-NEW-870a (recorded in the code comments + this report).
