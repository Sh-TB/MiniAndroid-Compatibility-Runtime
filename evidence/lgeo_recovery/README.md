# LAYOUT-GEOMETRY-001 — the recovered artifact record (#759 / #699)

Recovered by the Main Coder lane, S21 (2026-12-11), from the issue-artifact
bodies on #759 (the artifacts listing API carries each artifact's full
content inline; every file below was extracted and hash-verified).

## Integrity (proven, not assumed)

| File | Bytes | SHA-256 |
|---|---|---|
| `F-LGEO-17commits.patch` | 559,710 | `283f73ad6abd06a97c524e7ed676db7c83de8c8ac5f1c348bd9f5ddcd385c3cc` |

The patch's hash matches the companion `F-LGEO-17commits.patch.sha256`
artifact byte for byte. The patch carries all 17 commits (`Subject: [PATCH
01/17]` … `[PATCH 17/17]`) in `git am` format.

## Honest status — RECOVERED, NOT APPLICABLE, NOT APPLIED

The patch **cannot be applied to any current tree**:

- It modifies 186 files, ALL inside `layout_geometry_lab/` (never published
  to GitHub in its base form) and `.openhands/` (the authoring agent's
  private memory).
- Its authoring base commit `76d83f6b` and the entire `converge-main` chain
  (`326b1a7d` … `9f774d7f`, `15484ac8`) exist ONLY in the recycled OpenHands
  sandbox — `git fetch` answers "not our ref" for every id.
- The author's own verification (RECOVERY.md: `git am` on a clean worktree
  at `76d83f6b`, 17/17 applied, tree `f0dc267da6315ef9e9579e5ba8be4e74e43f457f`)
  cannot be re-performed without that base. The tree-hash proof is recorded
  by the author and preserved here; it is not independently re-provable.

## What the campaign concluded (the knowledge that matters)

- **Layout geometry is correct to the pixel** on the runtime tested
  (`4ceec14c`+census-fix, then `converge-main` @ `15484ac8`): 439/439 boxes
  exact, max position error 0 px, IoU 1.0000; XML vs programmatic parity
  33/33 pixel-identical; 20/20 APK rebuilds bit-identical; 3-run stability
  byte-identical. See `LAYOUT_GEOMETRY_001_FINAL_REPORT.md` and
  `ACCEPTANCE_SCORECARD.md`.
- **F-LGEO-16 (live runtime defect, NOT yet fixed on main)**: a `Button`
  without its own `android:background` renders one flat theme-blind colour
  — a hardcoded constant in the engine's Button default-fill fallback
  (`src/runtime/execution_engine.cpp`, the `0x6F/0xA8/0xDC` face). Queued
  as the S21 runtime mission.
- **F-LGEO-17 (confirmed negative)**: the nine-patch engine is correct —
  this bounds F-LGEO-16 to an unresolved framework drawable, not a broken
  renderer.
- F-LGEO-13/14/15 were defects in the LAB's own gates/verifier (mtime
  freshness, fixture paths), fixed inside the lost lab tree; their findings
  are preserved here.

## Why the lab source is not reconstructible

The 10 probe apps (`app01_geometry` … `app10_dashboard`, `com.lab.aNN*`)
and the oracle/verifier suite were authored in the OpenHands sandbox and
published only as (a) this 17-commit patch — which MODIFIES lab files whose
base content was never uploaded — and (b) the report artifacts above. The
`BUNDLE.sha256` artifact records a bundle hash, but the bundle itself was
never attached. Re-authoring the lab from scratch against current main is
the only remaining path if the apps are ever needed again; the geometry
VERDICT (the mission's actual deliverable) does not need them.

Preserved here: the patch (provenance record), the recovery notes, and the
five key reports, so the campaign's evidence survives independently of the
GitHub artifact API.
