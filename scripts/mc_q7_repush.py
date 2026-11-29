#!/usr/bin/env python3
"""Main Coder — Q7: LAW-5 re-push requests for never-pushed claimed commits."""
import sys

sys.path.insert(0, "scripts")
from mc_law5_feedback import comment  # noqa: E402

RE_PUSH_714 = """### Mainline Integration Audit — the L-005 commit disposition

- **Original contribution:** LAYOUT-GEOMETRY-001 mission work beyond the MeasureSpec law battery that IS already in main (`miniandroid/tests/f714_measurespec_law_test.cpp`, 9/9 green — verified in the T282 gate).
- **Claimed commits:** `8426390c` (the pre-fix binary A/B evidence) and the `F-NEW-714e` fix — per the correction comment (2026-11-28T16:47).
- **Technical evaluation (Main Coder ledger session, 2026-11-28):** content + ancestry audit against remote main — **neither commit exists in any remote branch, any local branch, or the issue's own history**. The `git checkout HEAD~1 -- <file>` index-pollution incident described in the correction comment is consistent with an unpushed, later-discarded-or-never-created state.
- **Current main status:** the MeasureSpec law battery is MAIN-INTEGRATED; `F-NEW-714e` itself is NOT in main.
- **Final disposition:** NOT INTEGRATED — the work is LOST unless re-pushed.
- **Next action (blocked on the author):** please re-push the branch containing `8426390c`/`F-NEW-714e` (any name; the ledger will adopt it), or restate the F-NEW-714e finding inline in this issue so the Main Coder can re-implement it under the current tree. Without the commit or the finding text, re-implementation would be guesswork — the ledger cannot adopt what it cannot see.

No INTEGRATED INTO MAIN claim is made for these two commits.
"""

RE_PUSH_627 = """### Mainline Integration Audit — the S256 local-only commits

- **Original contribution:** the S256 wave — exotic-define memory fixes + SurfaceView frame-budget law + uploaded-image-reference evidence handling.
- **Claimed commits:** `c6a7291c` (memory: S256 exotic-define + SurfaceView frame-budget) and `3f3df30b` (evidence: record uploaded image references + patch fix) — per the corrected commit list.
- **Technical evaluation (Main Coder ledger session, 2026-11-28):** content + ancestry audit against remote main — **neither commit exists in any remote or local branch**. They were LOCAL ONLY and never pushed.
- **Partially recovered through another route:** ONE sub-patch of this wave (the removal of one unnecessary direct `android_shadows.h` include from `dalvik_engine_tail.cpp`, header fan-out 18→17) reached main via the wave10 verified-patch route (ledger L-002 → SUPERSEDED-IN-MAIN). The rest — exotic-define memory law, SurfaceView frame budget, evidence-reference fixes — is NOT in main.
- **Current main status:** PARTIALLY-INTEGRATED (one include fix); the remainder LOST.
- **Final disposition:** NOT INTEGRATED (except the recovered include fix).
- **Next action (blocked on the author):** please re-push the local branch holding `c6a7291c`/`3f3df30b` (any name works; the ledger will record and integrate it under the current split-TU tree), or restate the two laws (exotic-define contract + frame-budget numbers) inline in this issue.

No INTEGRATED INTO MAIN claim is made for the two lost commits.
"""

if __name__ == "__main__":
    comment(714, RE_PUSH_714)
    comment(627, RE_PUSH_627)
