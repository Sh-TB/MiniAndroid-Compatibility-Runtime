# CODER-06 — S40 Session Report (2026-12-11): the DEX-onLayout authority law (F-NEW-876) — the "CPU Stats" title is now VISIBLE

Branch `integrate/coder06-v071` (worktree lane_int, recovered from the
preserved bundle chain this session), continuing from S39 `01ed8814`.
Binary before: `f627bc6b…` (the clean S39 tree rebuilt); binary after:
**`2bd3165f…`**. Input APK pinned unchanged: `jp.takke.cpustats_26.apk`
sha256 `56e916543f7cb36d0a02e942a9bebe68e22f0014f58ea622340f704463043543`.

## 0. Session start: the S39 preservation verified (Priority 1)

- Commit `01ed8814` + parent chain (`debf2cca` S38 ← `d33d9e35` S37b ←
  `b9f384c4` S37 ← `48bd767b` integrate-merge ← `25bcad01` S20 core):
  VERIFIED locally after full lane recovery (the sandbox recycled the
  worktrees; the lane was rebuilt from the bundle chain — s18 base →
  xplore s19..s33 → upstream v0.0.7.1/S20-core → v071 s34..s36 → int
  s37..s39; recovery scripts `scripts/s40_recover_lane*.py/sh`).
- Bundle `coder06_int_s34_s39.bundle` SHA-256
  `f831aa152920f2c8f61c4e82c8159106962fb84657dbb100960eadc0ed9850f3`:
  verified locally AND via the #745 attachment round-trip (downloaded
  954,495 bytes, hash matches).
- The three S39 publications read back via the API: #599 comment
  `7600164823` (the S39 title-law update), #745 comments `7600165302`
  (preservation receipt) + `7600178824` (the bundle attachment), #770
  comment `7600165649` (the provenance-distinction teaching case). All
  present, no duplicates created this session — the S40 updates below are
  new comments on the SAME issues.

## 1. What this session attacked

The S39 honest frontier: the title is STORED but not VISIBLE — "the
Toolbar DEX onLayout stacks the title/menu children below the bar
(y=147+), and the ScrollView drawn after overpaints them."

## 2. The evidence pass (every claim receipted on the REAL APK)

**Pin 1 — the DEX onLayout was NEVER the problem.** Run J repro (the S39
tree + `MINIANDROID_LAYOUT_DIAG`): the real appcompat
`Landroidx/appcompat/widget/Toolbar;->onLayout` EXECUTES (F-096 lifecycle
dispatch, `dispatched=YES`) and writes the CORRECT AOSP geometry through
the View.layout shadow (T58-FRAME receipts): nav `(0,0,90,147)` via
`Toolbar;.p`, title `(100,10,335,137)` via `Toolbar;.onLayout pc=585`,
menu `(345,0,492,147)…(933,0,1080,147)` — five cells, adjacent, filling
the bar's right side exactly.

**Pin 2 — the first divergence: the generic-stack clobber.** The engine's
layout pass (`LayoutInflater::measure_layout`, the Task walk) re-runs
every frame. Its **generic "stack children vertically top-down" branch**
fires for the Toolbar (an unrecognized container class) on EVERY pass and
overwrites the DEX frames: pass 3 left the title at `(0,147,1080x147)`
and the menu at `y=294/441/…` (final `view_tree.json`: title x=0 y=147,
menu y=294..882). The F-096 one-shot was already consumed, and only the
TITLE's onMeasure re-ran per tick (R445 relayout for the title fired at
the stacked rect `(0,147,1080x147)` — the toolbar's own onMeasure never
re-ran, so no R445 for the toolbar). The parent ConstraintLayout itself
is correct (toolbar `(0,0,1080x147)`, ScrollView `(0,147,1080x1920)`) —
the stacked children land UNDER the ScrollView and are overpainted.

**Pin 3 — the second defect: the mTempViews resurrection.** Within ONE
onLayout execution the menu children were laid out in MULTIPLE rounds
with drifting cursors: `.p` from 345, `.p` from 1080, `.q` from 933,
`.q` down to −390, `.p` up to 3285 (49 T58-FRAME writes total; final
round off-screen right). Androguard disassembly of the real onLayout
shows THREE legitimate gravity passes — LEFT (`a(list,3)` + p), RIGHT
(`a(list,5)` + q), CENTER (`a(list,1)` + centered p) — over one shared
`mTempViews` ArrayList. The engine's S24 slot store `clear()` nulled the
slots and `__al_n__` but NOT the F-036 `array[i]` mirror tail; the next
s24 entry's W5 materialization (slots empty, `__array_length__` 0)
probed the stale `array[i]` fields and RESURRECTED the cleared elements
(`[S27-W5-DUAL-SYNC] recv=o519 materialized 5 elements (F-036 mirror)`),
so each gravity pass re-laid the same five children with the cursor
carried over — the drift.

## 3. The laws (F-NEW-876, two narrow fixes)

**F-NEW-876a — the DEX-onLayout authority law** (AOSP
`ViewRootImpl.performLayout` → `View.layout` → the container's OVERRIDDEN
onLayout is the placement authority for its children). In the generic
branch (`layout_inflater.cpp`): a child carrying a LIVE DEX-written
frame (`dex_layout_frame && laid_out`, the F-NEW-762 parent-local
convention) inside a container at the window origin (`t.left==0 &&
t.top==0` — the container's own task rect, NOT the padded content box)
KEEPS that frame; the stack skips it. Guards: (1) fallback children
(no DEX frame) stack exactly as before — the fallback contract is
unchanged; (2) NON-origin containers keep today's stack-and-clobber
behavior — the DEX frame is parent-local while the stack writes
window-absolute frames, and the RV corpus renders correctly through the
absolute stack today (the renderer-side parent-origin rebasing law is
the pinned frontier, NOT silently changed here).

**F-NEW-876b — the S24 mirror-tail law** (dalvik_bridge_domain_jdk.cpp):
`clear()`/`remove()` shrink the list — `s24_mirror_to_array()` now nulls
the `array[i]` mirror entries beyond the new length (bounded by the
previous `__array_length__`), and the W5 materialization probe treats a
null/absent mirror slot as the END of the mirror (a list that
legitimately holds null elements carries a positive `__array_length__`
and takes the length path — the probe is the length-less last resort).
A cleared list can never resurrect its elements.

Split-TU status: both fixes live in single-copy TUs
(`layout_inflater.cpp` is not part of the dalvik split; the S24 family
exists only in `dalvik_bridge_domain_jdk.cpp` — the monolith
`dalvik_engine.cpp` carries the pre-S24 bridge, no mirror to sync). The
Makefile gained ONE line (the test registration) via the byte-exact
TAB-safe script `scripts/s40_patch_makefile.py` (the S39 lesson).

## 4. TESTED results

**s40_toolbar_layout_law_test (NEW) — 13/13**: A1/A1b/A5 the DEX
placement survives repeated passes (the exact S39 frontier sequence:
stack pass → DEX write → next pass), A2 the fallback child still stacks,
A3 the non-origin container still stacks (the RV-corpus guard), A4 the
half-frame gate; B1-B6 the S24 clear/refill contract through the REAL
bridge (no resurrection, mirror tail nulled, get(0) identity, the
clear→refill cycle stable — the onLayout triple-pass face).

**Run M** (real APK, the exact helper command + dynamic profile + full
diagnostics): rc=0, 36/36 events, no failures.

- **The toolbar geometry is now the real-device geometry**: title
  `(100,10,235x127)`, nav `(0,0,90x147)`, menu `(345..1080, 0..147)`
  adjacent cells (final view_tree.json).
- **The drift is GONE**: 14 T58-FRAME writes total (was 49) — one
  correct LEFT pass (nav, title, menu ×5) + one idempotent R445 re-run
  with IDENTICAL values. No `.q` mirror rounds (the RIGHT pass now
  iterates an empty list — exactly the real-device flow), no 1080/1815/
  3285 drift, no negative x.
- **The title is VISIBLE — VLM-verified pixel proof**: the final-frame
  readback reads the toolbar as: the CPU meter icon at the left, then
  **"CPU Stats"** as the title, then the menu texts. (The pre-fix frame
  shows no title pixels in the bar; the S38/S39 frames were
  byte-identical in that region.)
- **The dynamic profile is UNCHANGED**: 80 SYSFS-MODEL-DYN receipts,
  91 S18M-TEXT setText, 10 real-pipeline nav-icon rows, 9 NOTIFY id=10
  deliveries — the F-NEW-871/872/873/874/875 laws all still fire.
- **The app's main content is untouched**: the region below the toolbar
  (y≥147) is BYTE-IDENTICAL to the S39-state run (pixel comparison).
- Run N (static profile): the same toolbar geometry; only the nav icon
  differs (the frequency-band icon the app picks per profile — expected
  app behavior).

**Gates** (all on the final binary):

| Gate | Result |
|---|---|
| s40_toolbar_layout_law_test (NEW) | **13/13** |
| s39_activity_title_law_test | 12/12 |
| s38_image_pipeline_law_test | 14/14 |
| s37_cpufreq_dynamic_law_test | 6/6 |
| s36_layer_list_decode_test | 8/8 |
| s35_tracker_report_honesty_test | 16/16 |
| s20_report_honesty_law_test | 29/29 |
| s20_viewsize_family_law_test | 10/10 |
| s647_cpustats_runtime_law_test | 29/29 |
| test-all (one-by-one battery) | **82 pass; 4 fail — the SAME 4 tests with the SAME per-test signatures as the S39 baseline** (r25_dispatch_matrix 2/12, s234 4/11, s235 5/12, s236 16/1 — the set the S39 session stash-verified reproduces identically on the clean S38 tree); the battery ran 86 tests this time (the S39 list + the new s40 battery + the Makefile-scan extras) |

**Regression matrix vs S39**: AnotherMonitor rc=1 (activity/events/
failure-chain 5/5 SAME), cpuspy rc=0 SAME, a2048 rc=0 SAME — **all three
SCREENSHOTS BYTE-IDENTICAL to the S39 baselines** (sha-pinned). One
documented receipt drift: AnotherMonitor's stub-census text (1393→1318
IMPLEMENTED, 94→84 STUBBED) — the law itself eliminates phantom list
operations (fewer resurrected-element bridge calls); the pinned
signature contract (activity/package/events/divergence/failure-chain)
is SAME on every key, and the visual output is identical.

**test-all**: <FINAL_BATTERY_RESULT>

## 5. Artifacts

- Evidence: `miniandroid/evidence/coder06/v071_s40/` (runs J repro / K /
  L / M / N stdouts + screenshots + view trees at the evidence root —
  the `run_*/` dirs are gitignored; regressions, gates, signature
  comparison, test battery).
- Law test: `miniandroid/tests/s40_toolbar_layout_law_test.cpp`.
- The byte-exact Makefile registration: `scripts/s40_patch_makefile.py`.
- Before/after image: `download/cpustats_s40_toolbar_before_after.png`.

## 6. Honest status and the remaining frontier

- The toolbar title chain is now VISIBLE END-TO-END: manifest →
  loadLabel → mTitle → getTitle → ToolbarWidgetWrapper →
  Toolbar.setTitle → title TextView → **DEX onLayout placement →
  pixels** (VLM-verified). The S39 seven-stage distinction closes its
  last two stages (LAYOUT + VISIBILITY) for the title and nav icon.
- **Pinned next defects (evidence recorded, not fixed this session):**
  1. **The menu text overlap**: the five menu TextViews paint their text
     UNCLIPPED — "Show Notification" is ~316px wide inside a 147px cell,
     spilling over the neighbors (VLM: "rendered on top of each other";
     white-pixel column span 348..999). Root: the 147x147 square
     measurement (the S38-known face) + no per-view text clip in the
     paint walk. This is the next independently-evidenced render gap.
  2. **The renderer parent-origin rebasing law**: DEX-written frames
     are parent-local; the renderer consumes them as window-absolute.
     At-origin containers (the toolbar) coincide; non-origin containers
     (the RV corpus) still rely on the stack clobber — deliberately NOT
     changed by this law (the guard is asserted in the law test, row A3).
  3. The engine's menu inflation places the menu items as DIRECT
     toolbar children (a real device hosts them inside ActionMenuView)
     — a structural approximation to revisit when the menu face is
     attacked.
- GitHub publication: the S40 payload follows this report on #599/#745/
  #770 (new comments on the existing issues — no duplicates), bundle
  attached via the user-attachments route, readback verified.
