# [MAIN-CODER][#702 / #738 / #721] M29-landed laws — verified on main, close payloads (PUBLICATION_PENDING)

> Targets: #702 (View.setAlpha paint law), #738 (F614 --type / Guess, cc #614), #721 (Tetris #642 title-ownership). Status: PUBLICATION_PENDING.

---

[MAIN-CODER][2026-12-17] M31 audit verdict: **the M29 law commits are on remote main and verified; the issues are completion-blocked only by publication (no Issues:write token in the M31 sandbox). Close all three when the token exists.**

## #702 — THE VIEW-ALPHA PAINT LAW (F-NEW-776e) — LANDED `c977d27e`
- The defect (the 2026-12-06 verdict, re-verified on 6da022e1 in M29): setAlpha stored (S130) but the ACTIVE draw walk (stage_render_frame) had ZERO n->alpha readers — a setAlpha(0.5f) view painted at 100%.
- The law: the ancestor-chain alpha product at each node's paint, applied at the canvas level (SoftwareCanvas::set_global_alpha) across every primitive family. Alpha 0 = paints-nothing; 255 default = inert by construction.
- Test m29_canvas_alpha_law_test 5/5 (real framebuffer pixels, pre-fix red rows).
- M29 gates: battery-seq 98/98, 7-anchor zero-drift byte-identical (census: no corpus app calls setAlpha in the pinned windows).
- M31 re-verification: the anchor matrix on pristine 3f1acec8 re-confirms the zero-drift faces (see the m31 ledger).

## #738 / #614 — F614 THE --type LAW — LANDED `1b79ff0f`
- coder-03's stranded contribution recovered from the published spec with attribution: `--type <text>` CLI flag + ExecutionEngine::stage_type — the EditText-family store through the REAL setText shadow channel (EXP-069), diff vs pre-type frame, type_input.json record. Config-gated: zero effect on existing run forms.
- LIVE verification: Guess 0.15 (ru.zxalexis.ugaday_15.apk, SHA-256 000ae2e5… byte-exact pin) — the complete gameplay journey on public main: boot rc=0; --type 50 → "Undershoot!"; binary search 75 "Overshoot!" / 74 "At the point!" with "Play again"; winning run face b05afb3d07be61a7 byte-identical across 2 runs.
- M29 gates: battery 97/97, 7-anchor byte-identical.

## #721 / #642 — F-NEW-776 THE HANDLER-MESSAGE + POINT + CANVAS-SIZING LAWS — LANDED `f83b1116`
- coder-A's stranded Tetris contribution recovered with attribution (the branch fix/f776-tetris-handler-message-gravity was never pushed, 403-blocked).
- Three generic laws, all defects re-verified live on public main 6da022e1 BEFORE the fix: (a) the Handler message family (the real AOSP enqueueMessage law at both layers + the drain law routing handleMessage on the target's actual class); (b) the Point/PointF geometry law (the rollback-guard root); (c) the canvas-sizing order law (set_canvas_size precedes dispatch_custom_view_draw at all three sites).
- Test m29_f776_handler_point_law_test 11/11 (PRE-FIX EXECUTED DEMONSTRATION on the pristine tree 10/11 FAIL).
- M29 gates: battery-seq 97/97, 7-anchor byte-identical, check-source-parity 92/92.

All three carry the M29 session's complete verification receipts in their commit messages; the M31 session adds the fresh-clone anchor re-verification. Close #702, #738, #721 (and note the completion on #614, #642 respectively).

## Publication record (M33 session, token returned)
- Published to #702: https://github.com/Sh-TB/MiniAndroid-Compatibility-Runtime/issues/702#issuecomment-7814362852 (comment 7814362852, 2026-12-17T17:18:44Z)
- Published to #738: https://github.com/Sh-TB/MiniAndroid-Compatibility-Runtime/issues/738#issuecomment-7814363626 (comment 7814363626, 2026-12-17T17:18:45Z)
- Published to #721: https://github.com/Sh-TB/MiniAndroid-Compatibility-Runtime/issues/721#issuecomment-7814364684 (comment 7814364684, 2026-12-17T17:18:47Z)
- Closed #722: remote state now closed
- Closed #39: remote state now closed
- Closed #702: remote state now closed
- Closed #738: remote state now closed
- Closed #721: remote state now closed
- Closed #767: remote state now closed
- Closed #768: remote state now closed
- Closed #757: remote state now closed
