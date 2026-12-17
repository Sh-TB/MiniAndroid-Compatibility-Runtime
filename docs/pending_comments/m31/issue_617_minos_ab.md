# [MAIN-CODER][#617] Minos — the pending A/B on the pinned APK, EXECUTED on the M31 tree (PUBLICATION_PENDING)

> Target: issue #617 (cc #33 the GestureDetector law already landed by mc16). Status: PUBLICATION_PENDING.

---

[MAIN-CODER][2026-12-17] The A/B test that was pending "on the pinned APK re-fetch after the view-size fix" is EXECUTED:

**Setup**: de.tcrass.minos_10004.apk, SHA-256 `af76923388c4ee3a265f66ea1fdab80092ed72400123d7e23f38a886281228a0` — **verified byte-exact against the issue pin this session** (local copy). Runtime: public main 3f1acec8 + the two M31 commits (S291 CSSOM style-method law, #768 types-split) — i.e. current main lineage. Invocation: `run <apk> --width 1080 --height 1920 --frames 16 --max-seconds 25`.

**Result (the B side — post-view-size-fix, the re-baseline the issue asked for)**:
- rc=0, `FIRST_VISIBLE_FRAME PASSED` with the settled-frame upgrade verdict `REAL_APP_CONTENT` (the F-NEW-232 law), 169 engine-stage records, INTERACTION stages ran.
- The full-canvas render: 2,073,600 / 2,073,600 non-white pixels (100.00%) — no blank/black frame.
- **Determinism: 3/3 byte-identical runs, face `19127e69716a3b5d`.**

**The A side (the recorded pre-fix face)**: `evidence/runtime_waves/batch614_624_evidence/batch617_minos_screenshot.png` = `b5a7a35d5fe0564b` — differs from the current face BY DESIGN: the S20 view-size-family fix (commit 25bcad01) changed the app's measured geometry ( getWidth/getHeight + getDimension now answer real values), which is exactly why the A/B was deferred until after the fix. Both faces are full-content; the current face is the post-fix baseline to pin going forward.

**Disposition**: the #617 campaign's remaining item is now done — the game renders fully and deterministically on current main (the complete drag-to-goal journey itself was already verified in the campaign: 28 corridor-legal gestures to FINISHED, disc blue→white, zero app-source changes). Recommend closing #617 with this receipt (or tagging verification-complete if the owner wants the full gesture script re-run too — the APK pin + invocation form above make that a one-command re-run).

## Publication record (M33 session, token returned)
- Published to #617: https://github.com/Sh-TB/MiniAndroid-Compatibility-Runtime/issues/617#issuecomment-7814367343 (comment 7814367343, 2026-12-17T17:18:52Z)
- Closed #722: remote state now closed
- Closed #39: remote state now closed
- Closed #702: remote state now closed
- Closed #738: remote state now closed
- Closed #721: remote state now closed
- Closed #767: remote state now closed
- Closed #768: remote state now closed
- Closed #757: remote state now closed
