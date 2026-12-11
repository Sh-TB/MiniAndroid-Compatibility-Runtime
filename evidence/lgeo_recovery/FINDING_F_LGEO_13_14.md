# FINDING F-LGEO-13/14 — Two false-green classes in the layout gate battery

**Issue:** #759 · **Branch:** `converge-main` · **Commits:** `326b1a7d` (F-LGEO-13), `c20cf2f2` (F-LGEO-14)
**Runtime binary:** `miniandroid/build/miniandroid`, mtime 2026-12-07 18:06
**Date:** 2026-12-08

---

## 0. Summary

Two separate defects, both in the *verification* layer rather than the runtime:

1. **F-LGEO-13 — stale fixtures.** 20 of 42 frame directories read by gates
   predated the binary under test. A gate asserting against the output of a
   binary that no longer exists prints PASS either way. Now gated.
2. **F-LGEO-14 — a gate bound to a directory no tool writes.** The ScrollView
   gate read `results/run/probe_scroll_offset`, while every producer writes
   `probe_scroll_offset_{xml,prog}`. On a clean checkout the gate does not pass
   wrongly — it dies with exit 2. Either way it never measured ScrollView.

A third item is recorded because it was nearly misfiled as a runtime bug:
**ScrollView scroll offset was correct all along.** Evidence in §3.

No runtime layout or drawing source was changed. The runtime was exonerated,
not patched.

---

## 1. F-LGEO-13 — 20 of 42 fixtures were older than the binary

`run_gates.sh` replays stored PNGs; it does not re-capture most fixtures
(`capture_all.sh` covers only the 10 main apps). So fixture age drifts silently
away from binary age.

Measured on first run:

```
consumed by verifiers: 42 (fresh 21, stale 20, no frame 1)
```

Worst offenders:

| fixture | frame mtime | age vs binary |
|---|---|---|
| `probe_scaletype` | 2026-11-24 | 13 days |
| `app11_rtl` | 2026-11-27 | 10 days |
| `probe_alpha_*` | 2026-11-26 | 11 days |

**Fix.** `verifier/frame_freshness_check.py` extracts, from the verifier
sources, every fixture directory they read and fails when any frame predates
`build/miniandroid`. Registered in `run_gates.sh` as `frame-fresh`.

The detector took three attempts, all recorded because the wrong versions were
seductive:

| version | rule | outcome |
|---|---|---|
| v1 | `results/run/<name>` prefix match, `frame_001.png` only | flagged `probe_alpha` because `probe_alpha_double_xml` exists (substring collision); missed stale `frame_002` |
| v2 | path must end in `/frames` | dropped **19 real** fixtures reached via f-strings and `os.path.join` |
| v3 | directory holds frames **and** is mentioned as a token | 34 fixtures, 0 false positives |

v3 also checks *every* frame, not just `frame_001`, because verifiers settle on
different frames (`parity.py` uses `frame_002`, `app15_indep_law.py` uses
`frame_002`).

Result after correction and recapture:

```
consumed by verifiers: 34 (fresh 34, stale 0, no frame 0)
PASS: every frame read by a verifier postdates the binary
```

---

## 2. F-LGEO-14 — the ScrollView gate was bound to a phantom directory

`check_scroll_offset.py` read `results/run/probe_scroll_offset`. No tool writes
that path:

- `lab.sh run probe_scroll_offset xml` → `results/run/probe_scroll_offset_xml`
- `lab.sh run probe_scroll_offset prog` → `results/run/probe_scroll_offset_prog`

The bare directory existed only because frames had been copied in by hand.
`run_all.py:484` carried the same path.

**Fix.**
- `check_scroll_offset.py` picks the newest `_xml`/`_prog` fixture by mtime;
  an explicit argv directory still overrides.
- `run_gates.sh` now captures the fixture before asserting
  (`scroll-capture`), and resolves `JAVA_HOME` itself so it runs from a plain
  shell — verified with `env -u JAVA_HOME`.

**Negative control (the gate must be able to fail).** A frozen directory of
four copies of `frame_000` — zero scroll:

```
changed pixels across the scroll: 0
SCROLL OFFSET: FAIL ... scroll did not visibly move the content
NEG_EXIT=1
```

All 12 row assertions flipped to FAIL. The gate detects the absence of scroll.

---

## 3. ScrollView was correct — the earlier reading was a fixture mismatch

Recorded explicitly because it was one step from being filed as a runtime
regression.

`probe_scroll_offset`'s two variants had **silently diverged into different
programs**:

| | XML (`src/`) | prog (`prog/`) |
|---|---|---|
| row height | 200 px | 150 px |
| header | 120 px band | none |
| scroll target | `scrollTo(0, 600)` | `scrollTo(0, 450)` |
| viewport | full screen | 600 px |
| palette[9] | `0xFFFF6E00` | `0xFFFF4500` |

Feeding the 450/150 variant to a verifier hardcoded for the 600/200 spec
produces "scroll is ignored" — with a perfectly correct runtime underneath.

Proof the runtime is correct, from raw pixels. With `scrollTo(0,600)`,
`row = y / 200 + 3` must hold at the viewport top:

```
y=  75  colour=(67, 99, 216)  palette[3]  expect palette[3]  OK
y= 225  colour=(245, 130, 49) palette[4]  expect palette[4]  OK
y= 375  colour=(145, 30, 180) palette[5]  expect palette[5]  OK
y= 525  colour=(70, 240, 240) palette[6]  expect palette[6]  OK
```

Runtime trace for the same run: `[UI-EVENT] event=SCROLL_CHANGED
view_object=16 (0,0)->(0,600)`, `[FRAME-SEQ] frame_3: diff_px=2072658`.

**Fix (in the fixtures, per mission §4).** The `prog` variant was rewritten as a
literal programmatic twin of the XML spec. Both now emit the **same settled
frame hash `9e4714d6347e`**, and `lab.sh` gained an app-root manifest fallback
so `run <app> xml` addresses root-manifest probes that keep no `xml/` subdir.

Parity went **32/33 → 33/33** — the drift had been invisible only because the
`_prog` run never existed to compare against.

---

## 4. Verification

| check | result |
|---|---|
| `run_gates.sh` | **43/43 ALL PASS** (was 37) |
| `frame_freshness_check.py` | 34/34 fresh, exit 0 |
| `parity.py` | 33/33 pixel-identical |
| scroll negative control | FAIL as required, exit 1 |
| grid-rtl gate | 7/7 laws, negative control fails |
| ScrollView runtime | correct at HEAD (pixels + trace) |

**Regression: PASS.**

---

## 5. Status

```
IMPLEMENTATION: IMPLEMENTED
TEST_STATUS: TESTED
EVIDENCE_STATUS: (see artifact upload)
COMMIT_SHA: 326b1a7d, c20cf2f2
```
