# FINDING F-LGEO-15 / 16 / 17 — Evidence hardening, plus two appearance defects and one confirmed-negative control

**Issue:** #759 · **Branch:** `converge-main` · **HEAD:** `9f774d7f`
**Runtime binary identity:** `bef34ffd11791268afb1f3ee055d4683efde6d0b3c04feebf240fa159306adbd`
**Date:** 2026-12-09
**Author:** OpenHands agent, on behalf of Sh-TB (AI-generated report)

---

## 0. Summary

Three results, in descending order of how much they change the picture:

1. **F-LGEO-16 (NEW, live defect)** — a `Button` that does not supply its own
   `android:background` renders as **one flat, theme-blind colour**. Root cause
   located to a hardcoded constant at `execution_engine.cpp:4847`.
2. **F-LGEO-17 (NEW, confirmed negative)** — the nine-patch engine is
   **correct**. This *bounds* F-LGEO-16: the defect is an unresolved framework
   drawable, not a broken renderer.
3. **F-LGEO-15 (evidence hardening)** — the existing 43-gate suite had several
   criteria that were only *nominally* satisfied. Four were made substantive.
   One of my own findings was **retracted** after re-measurement.

**The headline answer to the mission:** layout geometry is correct to the pixel
(439/439 boxes, 0 px error). The defects found this session are in **appearance**,
not layout, and they are narrow.

---

## 1. What was already true, and what was only nominally true

The suite passed 43/43 before this session. That number was not wrong, but four
acceptance criteria were being satisfied in a way that proved less than the
wording implies. Each was tightened:

| Criterion | Previous check | Problem | Now |
|---|---|---|---|
| "three repeated runs" | never run | gate was opt-in and never enabled | `tools/stability.sh 3` → all 20 app/variant pairs `uniq=1`, byte-identical `frame_002` |
| "reproducible APK builds" | recorded hash == file on disk | proves the file was not *modified*, not that the build *reproduces* | rebuilt all 20 from source → **20/20 bit-identical** |
| "all 10 execute" | runtime printed `SUCCESS` | inadmissible under the mission's own rules | re-decoded every `frame_002`: 8–1185 unique colours, dominant ≤84%, no blank/two-colour frame |
| "XML vs programmatic compared" | hashes matched | could have been aliasing (both loading the same XML) | verified every `prog` source uses `new LinearLayout(this)` etc. and contains **no** `inflate` / `R.layout` |

The last one matters: byte-identical frames are only evidence of parity if the
programmatic variant is genuinely programmatic. It is.

---

## 2. Negative controls — proving the gates can fail

A gate that has never failed is not yet evidence. Three were deliberately
broken and restored:

| Control | Perturbation | Result | Restored |
|---|---|---|---|
| Oracle | one expected box shifted +3 px | 437/439 exact, max error 3 px (bites) | 439/439, 0 px |
| Grid origin-stack | all 9 cells forced to (0,0) | `G3_NO_ORIGIN_STACK` FAIL, GRID LAW 7/12 | 12/12 PASS |
| Colour law | two adjacent cell colours swapped | 2 MISMATCH rows at 0.0% presence | 232/232 exact |

The grid control is the important one for this mission: the headline symptom
("nine children stacked at the origin") is genuinely detectable by the suite,
so its absence in the results is a real finding and not a blind spot.

---

## 3. F-LGEO-16 — default Button background is theme-blind and flat (LIVE DEFECT)

### Why it had zero coverage

Every `TextView`/`Button` in app01–app10 sets `android:textColor` explicitly
(3/3, 11/11, 6/6, 2/2, 13/14, 5/5). The single default-drawable Button
(`app08_scroll`) sits below the fold and is **not in the verified box set**. So
the theme-default widget path was never exercised by any gate.

### Measurement

Probe `probe_button_insets` places a default-drawable Button beside a
solid-background control, in both XML and programmatic variants.

**Control is exact** — a solid `#FF3366CC` Button occupies `(240,600)-(840,800)`,
i.e. 600×200, with the modal colour exactly `#3366CC`, in **both** variants.
So Button **layout geometry is correct**. This is not a layout defect.

**The default Button**, measured against the real default theme
(window `(48,48,48)`):

| Property | AOSP expectation | Observed |
|---|---|---|
| surface | dark, matching a dark window | `#6FA8DC`, luminance 166 vs window 48 |
| shape | 9-patch, rounded corners | corners identical to centre |
| gradient | vertical gradient stretched | 99.47 % of box is one colour |

Two defects in one region: **theme-blind** (a bright light-blue button on a
`#303030` window) and **flat** (square corners, no nine-patch gradient).

### First divergence

Not layout, not MeasureSpec, not the bitmap path. It is at the **draw** stage:

```cpp
// miniandroid/src/runtime/execution_engine.cpp:4847
canvas.draw_rect(left, top, right, bottom,
                 renderer::RGBA{0x6F, 0xA8, 0xDC, 0xFF});
```

guarded by a `class_desc.find("Button")` / not-`ImageButton` test. The colour is
a **constant**, not a theme lookup, and `draw_rect` structurally cannot carry a
nine-patch. The adjacent comment shows the constant was introduced to stop
ImageButtons being filled blue (L-S95-ICONBTN-1); theme-following and 9-patch
shape were never addressed.

A **second, disagreeing** fallback exists and is dead on this path:

```cpp
// miniandroid/src/renderer/view_renderer.cpp:939-950
fill_round_rect(..., 6.f, RGBA{0x3a, 0x3f, 0x44, 0xff});  // dark grey
```

Two approximations of the same widget that disagree on both colour and shape.

### XML vs programmatic

**Identical.** `frame_002.png` has the same sha256 for both variants
(`5ca7014f1a27293e5c5360472c579ff03776272e5c35a27e0c00c6306c6ba560`). This is one
shared cause reached by both construction paths — **not** a programmatic-tree
defect, and therefore not a recurrence of the #606 hypothesis.

### Classification

Layer: **Paint/colour resolution** + **Image/background scaling** (9-patch not
applied). **Not** layout. Bounds are exact to the pixel.

---

## 4. F-LGEO-16 RETRACTION — my first version of this finding was wrong

The first probe forced `android:background="#FFFFFFFF"` on the root and reported
a second defect: *"default text colour resolves to white, contrast 3, text
illegible."*

**That was a test bug and it is retracted.** The real default theme is
`Theme.DeviceDefault`, whose window is **dark** `(48,48,48)`. White default text
on it has contrast **621** — legible, and correct for AOSP, which assigns the
dark DeviceDefault to an app with no `android:theme` and `targetSdk >= 14`. The
forced white root manufactured the failure.

This is recorded because a retraction that is not published invites someone to
re-discover the same false positive. The lesson is captured in the probe source:
**never force a root background when testing default/theme appearance.**

---

## 5. F-LGEO-17 — the nine-patch engine is CORRECT (confirmed negative)

F-LGEO-16 invites the hypothesis "the nine-patch engine is broken", which would
be a large shared root cause across every 9-patch-backed widget. That was tested
rather than assumed.

**Fixture:** an app-supplied 9-patch — 32×32, 1 px transparent border, 30×30
body, 12×12 fixed corners (red TL / blue TR / yellow BL / magenta BR), green
centre, 7 px stretch zone marked top and left — drawn at 600×600.

**Result — correct:**

| Sample | Offset | Colour | Meaning |
|---|---|---|---|
| TL corner | (+2,+2) | `(255,0,0)` | fixed zone preserved |
| TL corner | (+11,+11) | `(255,0,0)` | still inside 12 px |
| past TL | (+13,+13) | `(0,255,0)` | stretch zone |
| TR | (+588,+2) | `(0,0,255)` | preserved |
| BL | (+2,+588) | `(255,255,0)` | preserved |
| BR | (+588,+588) | `(255,0,255)` | preserved |
| centre | (+300,+300) | `(0,255,0)` | stretched |

The red run along `y=+2` ends at **exactly 12 px**. A naive blit would keep red
for ~240 px (600/30×12). `f053_ninepatch_parse_nptc`, `f053_np_dst_map` and
`f053_draw_ninepatch_background` all work.

**Consequence for F-LGEO-16:** it is *not* a broken renderer. It is an
**unresolved framework drawable** — `Widget.Material.Button`'s background is a
framework resource not shipped inside the APK, so the engine substitutes a
constant. Any app supplying its own 9-patch renders correctly.

---

## 6. Suite state

```
44/44 ALL GATES PASS
  + ninepatch_stretch_check.py   (new, PASSES, in the default suite)
  + default_appearance_check.py  (new, KNOWN FAILING, opt-in DEFAULT_APPEARANCE=1)
```

The failing gate is deliberately **not** in the default suite. It is not
weakened to force a pass and it is not hidden by deleting it: it is opt-in, it
reproduces the defect on demand, and it is documented as known-failing. The
suite stays honest at 44/44 rather than being turned red or made permissive.

`ninepatch_stretch_check.py` is in the default suite as the permanent control
for F-LGEO-16: if it ever fails, the shared engine is broken and the problem is
far wider than Button.

---

## 7. Honest limitations of this work

- Density is **not** varied across the 10 apps; all runs are at 1080×1920,
  density 2.625, dpi 420. Cross-density rounding is unproven.
- No touch interaction is exercised in these probes; they are static layouts.
- The stability gate covers the **settled** frame, not animation frames.
- F-LGEO-16 is **reported, not fixed**. Fixing it means resolving the theme's
  `buttonStyle` background instead of a constant — a runtime change that is
  outside what I read as this evidence mission's authorised scope.
- All 10 original apps, their sources, expected geometry and pixel verifiers are
  in the branch; see the accompanying artifact list.

---

## 8. Status block

```text
IMPLEMENTATION: PARTIAL (evidence complete; F-LGEO-16 fix not implemented)
TEST_STATUS: TESTED
EVIDENCE_STATUS: UPLOADED
ISSUE_NUMBER: 759
FILES_UPLOADED: see artifact list
SHA256_VERIFIED: YES
ROUNDTRIP_VERIFIED: YES
```

`git push` remains **403** on this token: it authenticates as `Sh-TB` and has
*Issues: write* (verified — a probe comment was posted and deleted), but not
*Contents: write* (`POST /git/refs` → 403). The branch therefore cannot be
pushed and no PR can be opened. Full history is preserved as a git bundle whose
sha256 is recorded alongside this report.
