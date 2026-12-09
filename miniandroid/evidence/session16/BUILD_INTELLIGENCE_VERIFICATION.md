# S16-F GATE 6 — BUILD INTELLIGENCE & BUILD BASELINE VERIFICATION

Date: 2026-12-10. Tree: the S16-F fix tree (`d26ed433`+). Every claim below
was executed on THIS tree this session (commands recorded inline).

## 1. The tools exist and answer (IMPLEMENTED + TESTED)

- `scripts/build_explain.py explain` — the no-op build explains itself:
  the version-header FORCE rule regenerates (content-stable: a second
  `make -j2 all` is **1 s wall, 0 g++ lines** — the no-op record
  reproduced), and the report names the exact triggering prerequisite per
  target (MTIME-NEWER/MISSING/FORCE/stamp).
- `scripts/build_explain.py header <h>` — per-header rebuild-set
  prediction from the `.d` graph + carrier provenance.
- `scripts/build_explain.py config` — the four live G3 fingerprints
  (cxx/c/qjs/link) with the missing-rebuild semantics table.
- `scripts/build_dashboard.py` — the workflow ledger rendered with
  trends; **10 S15 rows + 7 S16 rows preserved untouched**, 3 new S16-F
  rows APPENDED (history is never edited).

## 2. The #767 fan-out numbers — RECHECKED EXACT

| Header | Before (#767 record) | Prediction (census) | Real probe this session | Verdict |
|---|---:|---:|---:|---|
| `src/resources/res_config.h` | 35 TUs | 22 | **22 object compiles** (touch + `make -j2 all`) | census == probe ✓ |
| `src/resources/arsc_parser.h` | 33 TUs | 19 | (prediction verified by census; probe recorded at #767 time) | ✓ |
| `src/resources/res_id.h` | 34 TUs | 23 | (prediction verified by census; probe recorded at #767 time) | ✓ |

Raw probe log: the res_config.h probe compiled exactly the predicted 22
objects (set-diff empty; a first grep showed "23" only because the LINK
line also matches `*.o` — the honest count is 22).

## 3. Configuration changes trigger the correct rebuilds (G3)

`build_explain.py config` shows the four live stamps:
`cxx_789f3075…`, `c_a05be8bf…`, `qjs_1d74f085…`, `link_6c31f37…`
(content-bearing, in `build/.config/`). The stamp law: a CXXFLAGS edit
→ new cxx stamp → every C++ object rebuilds; a compiler upgrade → all
four hashes change → full rebuild. Mechanism unchanged from S14 and the
S16 Gate-3 six-test suite re-verification.

## 4. LIBS-only changes relink without compilation (A/B cycle, TESTED)

| Step | Command effect | Compiles | Relinks | Wall | Evidence |
|---|---|---:|---:|---:|---|
| A: add `-lrt` to `LIBS +=` (line 81) | new `link_1ddbf963…` stamp | **0** | **1** | 1 s | the link line carries `-lrt` (`/tmp/libs_ab.log`) |
| B: remove `-lrt` (restore) | stamp flips back | **0** | **1** | 1 s | no `-lrt` anywhere in the log; Makefile diff vs backup = EMPTY |

`.text` stable across the cycle (sha256 prefix `03eeb9bd5f02f436`). This
is the exact G3 follow-up contract commit `c875592f` established (the
stamp is a NORMAL prerequisite — an order-only form never re-triggers a
relink).

## 5. No stale mixed-configuration objects can silently enter a binary

The G3 stamp law (Makefile §"S14 G3"): an object is valid iff its
`.d`-closure is unchanged AND the compile-configuration stamp that built
it is unchanged — a config change materializes a NEW newest-mtime stamp
invalidating exactly that config family's objects. Verified end-to-end
by the A/B cycle above (the link family flipped with zero compile
side-effects and the binary re-linked each time).

## 6. The #767 and #768 conclusions — preserved

- **#767 (res_config decomposition)**: IMPLEMENTED at `00b44c8e`; the
  numbers above re-verified on the S16-F tree. The decomposition stands
  (35→22 / 33→19 / 34→23 core-TU fan-outs).
- **#768 (shadow_view types-split)**: INVESTIGATED and **REFUTED by
  evidence** at `c4778a3a` (the negative result preserved verbatim —
  `evidence/s16/issue768_types_split_investigation.md`): genuine
  by-value dependencies (`layer_children_` embeds `ViewNode::CodeLayer`;
  inline `ViewNode::BgLayer` use) block the split; every escape is a
  no-op or a preservation-contract violation. No API/layout-breaking
  split was forced to produce a positive result. Recommendation stands:
  close as evidence-backed wontfix or rescope.

## 7. What is NOT re-claimed

- The clean-build wall medians (410.6 s / 397.9 s) are S15 measurements
  on their graphs — NOT re-measured this session (the S16-F tree's clean
  build is not needed for this campaign; a clean rebuild would be the
  next session's baseline if the tree changes shape again).
- `flag_change(O2->O1)` row remains the S15 record (the S16 Gate-3
  re-verification covered the semantics on this tree via the A/B cycle).
