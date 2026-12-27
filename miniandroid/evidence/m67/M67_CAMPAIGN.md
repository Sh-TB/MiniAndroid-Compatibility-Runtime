# M67 — the D4 execution + the F-D landing: the campaign record

**Campaign**: M67 (protected-main D4 completion + GUI item-1 F-D), 2026-12-27.
**Role**: Main Coder. **Host**: 2 vCPU, 4041 MiB RAM, no swap, Debian 13
trixie, GCC 14.2.0, ~5.9 GB free disk at start.
**Entry point**: the M66 record §D backlog (issue #790), the owner's standing
directives (continue from the incomplete point; skip >10-minute items).

## 0. Repository state (fetch-verified first)

- Start: protected `main` = `a3db540a7` (the M66 evidence merge #796; the
  three integration PRs #793/#794/#795 + evidence all in).
- End: protected `main` = `76be76c26` (PR #797 — the F-D law, this campaign's
  landing). Every `main` change through branch → PR → review comment → merge.
- The M66 backlog consumed this session: **D4b** (16-anchor rerun on the
  integrated tree) **DONE**; **D4a** (battery) honest partial + a measured
  blocker; **GUI item-1 F-D** IMPLEMENTED + LANDED.

## 1. The integrated-tree production build (the D4 prerequisite)

The M66 exe (48,206,512 B) was the A1-era tree (pre-#795) — the FINAL tree
never had a production exe. This session:

- `make -j2` clean tree `a3db540a7`: **rc=0, 48,238,216 B, SHA-16
  `ec6851e4d1c64eb9`** (the +31,840 B delta vs 48,206,512 = the #795 m59-wave
  law code; honest sequence: the first build 48,238,352 B accidentally
  included the in-flight F-D patch — detected via the canvas_shadow.o mtime,
  reverted, rebuilt clean; both logs preserved: `build_integrated_1.log`,
  `build_integrated_clean.log`).
- 31 TUs rebuilt (the branch-checkout mtime churn), ~16 min, 2 vCPU.

## 2. D4b — the 16-gate anchor set on the integrated tree: DONE, zero new drift

Exe `ec6851e4d1c64eb9`, tree `a3db540a7` (clean), full run log
`gates_anchors.log`:

| Gate | Face | Verdict |
|---|---|---|
| cpustats26 | `410d4bd375a001d4` | **MATCH-PIN** |
| mancala12 | `488a1463c834801c` | **MATCH-PIN** |
| anothermon10 | `4b07e6286232bcc3` | DRIFT vs `9c6bdb72` — **byte-identical to the M49 host-class settled value** |
| slot5 | `282235370e4ef0f3` | DRIFT vs `3dcfb5ed` — **M49 host-class value** |
| tripeaks4 | `27143fe3e803470a` | DRIFT vs `5811e7a4` — **M49 host-class value** |
| suntimes135 | `efaa38717b0808ae` | **MATCH-PIN** |
| ballbreak10 | `5eb62d4d075a7bdf` | **MATCH-PIN** |
| notepad122 | `5bb9a8e1c66dd077` | **MATCH-PIN** |
| cpustats31 | `99f13d8c785aee1d` | **MATCH-PIN** |
| dooz24 | `a0fae9072313e2d1` | **MATCH-PIN** |
| dooz23 | `a0fae9072313e2d1` | DRIFT vs `d602648e` — **byte-identical to the branch-of-record face** (m59 gates.log, same value; deterministic 2/2 in isolation — `gates_dooz23_isolation.txt`; NOT the transient race) |
| tictactoe5 | `d55056a8928a26ff` | **MATCH-PIN** |
| ballbreak_tap | `a18ae36c59d13ccf` | **MATCH-PIN** |
| diceroller1 | `6566d448efdd36e8` | DRIFT vs `abdac12c` — **M49 host-class value** |
| hashlaw2 | 7 PASS lines | **7/7** |
| FT-21 | `list=true who=xmlprobe-ctor` | **OK** |

**Verdict: 9/14 script-pin MATCH-PIN; every one of the 5 DRIFT faces is
byte-identical to a documented prior observation (4 host-class + 1
branch-of-record). The #795 integration introduced ZERO face drift.** The
4 host-class pins remain the documented re-baseline candidates (M49 §
host-pin finding). The M59 §5 "16/16" branch-of-record claim is re-read
honestly: the m59 gates.log itself recorded dooz23 at `a0fae907` DRIFT.

## 3. D4a — the battery on the integrated tree: honest partial + the measured blocker

- **Static lane** (`scripts/batch_test_runner.py`, the M61 permanent infra,
  default `build/`): `simple_test` **PASS** (build=**313.8s** — the ~110 MB
  static link under real memory/page-cache pressure), s130 invalidated-pending
  when the owner's standing 10-minute rule ordered the stop. Projection:
  313.8s × 122 members ≈ **10.7 hours** on this host class. This MATCHES the
  Makefile's own documented motivation for the support-so lane ("3.5+ min
  per member under the M59 battery's real page-cache/memory pressure").
  Ledger state: 63 PASS carried + s130 invalidated (the live ledger diff is
  committed with this evidence). **No full-battery claim is made.**
- **Support-so lane** (the M61-documented fast path, 5.9× links): the PIC
  library **built on the integrated tree** — `libminiandroid_runtime.so`
  166,162,624 B, 101 PIC TUs + QuickJS + thunk, `make support-so` rc=0
  (`build_support_so.log`; includes the F-D fix — verified by the
  `drawRoundRect(RectF-unresolved)` string in the binary). The battery slice
  on this lane: **the m67 slice = 19/19 PASS, 0 FAIL** (budget-reached at
  1125s; ~59s/member — the test-TU compiles dominate; full 125-member
  projection ≈ 2h). Members: simple_test, s130_laws_test,
  m67_canvas_roundrect_overload_law_test (the F-D law PASSES on the
  support-so lane too — cross-lane verification), s637_ime_byteplane_law,
  s597_menu_subsystem_law, gp582_engine_probe, w15_dalvik_lit_from16,
  g04/g06g08/resource_hostile (TEST_HOSTILE), f_bg_alarm, input_pipeline,
  lifecycle, linear_layout, m3_laneb_index_bound, s261_array_adapter_store,
  s652_arrayadapter_addall_store. `.rc`-resumable via
  `scripts/m67_battery_so.sh` (`battery/so_slice_result.log`).
- **The M59 §5 resume procedure is superseded** by this measured reality:
  the branch battery was partial 81/118 at the owner-ordered stop; on the
  integrated tree the static lane is a ~10-hour job — the fast lane (or a
  long window) is required for any 122/122 claim.

## 4. GUI item-1 F-D — `drawRoundRect(RectF, rx, ry, Paint)`: IMPLEMENTED + LANDED

**PR #797** (`m67/fd-roundrect` @ `170159a97`) → review comment
`pulls/797#issuecomment-8122712652` → merge **`76be76c26`**.

- The fix: the same overload-dispatch law as `Path.addRoundRect` (the
  in-file precedent): `>=7` leading non-object args = float form (S67 pin,
  unchanged); else `read_rectf_fields` (l/t/r/b from the heap), rx/ry slots
  1/2, **Paint slot 3**; unresolved RectF = warn-noop; the S68 rotated bake
  path reads ry at `base+1` for both forms.
- Law test `m67_canvas_roundrect_overload_law_test` (new TEST_LAW member
  #123): **RED 1/5** (R2 degenerate op `x=0 y=8 w=8 h=-8`; R3 default-black;
  R4 degenerate op; R5 faces differ) → **GREEN 5/5** (R5 = byte-identical
  replay, 1068 painted pixels agree). Raw runs: `fd/red_run.txt`,
  `fd/green_run.txt`.
- Corpus reachability (the honest scope): method-ref scan of **46 APKs**
  (`(Landroid/graphics/RectF;FFLandroid/graphics/Paint;)V`): **0 apps
  currently reference the RectF form** — latent AOSP API fidelity, no
  current corpus face can change (consistent with §2's zero-drift verdict).
  Scan outputs: `fd/corpus_scan_*.txt` (the one ZIP-ERROR is the known
  corrupt uhabits APK, documented since M49).

## 5. Issue publications this campaign (all URLs read back)

| Issue | Comment | Content |
|---|---|---|
| #606 | `issues/606#issuecomment-8122744463` | the F-D landing: fix, red→green table, reachability scan, PR links |
| #790 | `issues/790#issuecomment-8122744747` | the m67 readback: D4b zero-new-drift verdict, D4a honest partial + the measured 10.7h static-lane blocker, the F-D landing, the standing backlog |

## 6. Standing backlog (the delta from M66 §D)

1. **#599 S42 F-NEW-880 + S43 F-NEW-883** — unchanged (reimplementation from spec).
2. **#597 remainder** (W38-D, W39-1/3/9/10, W40-5..8, W41-*, W45-2, W46-6) — unchanged.
3. **PR #626 wave-10 dev-so profiles port** — unchanged.
4. ~~16-anchor rerun~~ **DONE (§2)**. The 4 host-class pins remain re-baseline candidates.
5. GUI item-1: **F-D DONE (§4)**; next: F-E (WebView CSS colour: the `#rgb`
   branch, ARGB/AABBGGRR channel order, no `hsl()/hsla()`) and the solitaire
   first-divergence trace.
6. **The full battery** — the resumable follow-on: the support-so lane .so is
   built on `main` (`76be76c26` content); `scripts/m67_battery_so.sh` resumes
   the slice; a full 122/122 claim needs either that lane end-to-end or a
   ~11-hour static window.
7. s18/s20 lanes, xrun/, F778-11 — unchanged (BLOCKED/lost, per M66 §D).

## Honest non-claims

- The battery was NOT completed: static lane stopped by the 10-minute rule
  at 1 member PASS (measured 313.8s/member); the support-so slice is
  whatever `battery/so_slice*.log` records — no full-battery claim.
- No GUI law beyond F-D was implemented; D1/D2 solitaire root-cause, F-E,
  item-2/3 remain queued.
- The 4 host-class anchor pins were NOT re-baselined (documented candidates
  only — re-baselining needs an owner decision).
