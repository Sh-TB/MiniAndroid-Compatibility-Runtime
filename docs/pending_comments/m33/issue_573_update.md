# [MAIN-CODER][#573] Dooz board + interaction — the M33 evidence battery (PUBLICATION_PENDING)

> Target: issue #573 (the 20-problem render ladder). Status: PUBLICATION_PENDING. Publish when Issues:write token exists (M33 has one — publishing at session close).

---

[MAIN-CODER][2026-12-18] **M33 executed the full board + interaction investigation on main `b7dbb17a` (pushed + API-verified this session). RENDER_STATUS stays PARTIAL — the board band is still NOT claimed. The interaction pipeline is now mapped end-to-end with executed evidence, and two long-standing records are corrected.**

## 1. THE DOOZ PIN CORRECTION (the M32 "env-stale" finding resolved)

**The settled dooz face is `f3a1bfa3ab9181ce`** — proven this session by COMPLETED 16-frame runs (16/16 frames + manifest, REAL_APP_CONTENT, ~156-192s wall). The M32-recorded pin `d602648e8e401895` is the PRE-SETTLE LAUNCH FRAME (frame_000) captured by the M32 anchor form's `timeout 90` kill on a run that needs ~156s on this machine — a TIMEOUT ARTIFACT, not an environment drift. Evidence: base_1/2/3 frame_000 = d602648e, frames 001-015 = f3a1bfa3 (stable), final screenshot = f3a1bfa3. **The anchor form must budget dooz ≥400s wall** (the M33 matrix uses per-app budgets). The M28/M29/M30 records (rc=0, REAL_APP_CONTENT, f3a1bfa3) were completed runs — consistent.

## 2. THE FRAMEWORK-TABLE A/B (problem #1's fix, re-derived + proven face-neutral for dooz)

`miniandroid/framework_res/resources.arsc` was lost at every fresh-clone recovery (untracked, `.gitignore:258`) — the M31-M33 environments all ran with the S124 degradation. This session restored it by the repo's own law: `scripts/build/bootstrap_toolchain.sh` (Maven Central, robolectric android-all-14) → `unzip -j tools/android-34.jar resources.arsc` → **16,424,688 bytes == the S168 pin, size-exact**; `[S124-FWRES] framework-res table loaded ... types=22` fires.
**A/B result: FACE-NEUTRAL for dooz** — with-table ×3 = f3a1bfa3ab9181ce, without-table ×3 = f3a1bfa3ab9181ce (byte-identical across arms), round-trip control = f3a1bfa3. The current engine resolves dooz's theme from the generated attr-default table; the chrome's Material colors (#fef7ff/#eaddff family) render without the framework table on this line.

## 3. THE INTERACTION BATTERY (all executed, all deterministic)

| experiment (16 frames, 1080x1920, --max-seconds 25) | face | runs |
|---|---|---|
| cold baseline, no table | `f3a1bfa3ab9181ce` | 3/3 byte-identical |
| cold baseline, with table | `f3a1bfa3ab9181ce` | 3/3 byte-identical |
| control (table removed again) | `f3a1bfa3ab9181ce` | 1/1 |
| pristine binary (3f1acec8 build, `m31_bin_pristine`) | `f3a1bfa3ab9181ce` | 1/1 — patched≈pristine on the COMPLETED-run form |
| single tap @ (540,960) after frame 6 | `1f32735aefd28958` | 3/3 byte-identical |
| chained taps (540,960)@6 + (270,600)@9 + (810,1320)@12 | `1f32735aefd28958` | 2/2 (no-table + with-table) — SAME collapse face as the single tap |
| 48-frame long sequence, no taps | `f3a1bfa3ab9181ce` | 1/1, 48/48 frames + manifest |

Every run: rc=1 (an end-of-run F084 wall-budget VirtualMachineError at the last dispatchDraw — a budget artifact AFTER all frames and the manifest are produced; the completed-run report carries REAL_APP_CONTENT).

## 4. THE FAILURE BOUNDARY (where the interaction pipeline breaks)

Executed evidence, current line:
1. **Input dispatch WORKS**: the tap at (540,960) goes through the canonical TouchDispatcher pipeline — `[F117-TAP] frame 6 DOWN (540,960) target=1547` — the DOWN record shows `consumed=true, target_class=Lt4; (the ComposeView), touch_target_chain=[1547,1201]`, the T61 wall rebate applies, the pressed render runs, `drain_pending_compose_measure` fires, the UP dispatches (`[TOUCHWIN-ANSWER] Lt4;.isAttachedToWindow -> 1 caller=Lt4;.dispatchTouchEvent`), the posted-callback drain runs.
2. **The hit is the ComposeView ROOT, not a cell** — at the board zone there are NO cell nodes to hit: the app's board is a `LazyVerticalGrid` of `DoozItem` cells (source decoded: Box + clip(RoundedCornerShape) + clickable + AnimatedVisibility scaleIn(150ms)); ZERO cell nodes materialize, so the tap falls through to the ComposeView.
3. **State mutation + invalidation FIRE**: after the tap the face churns every frame (frames 6-14 all distinct — the AnimatedVisibility scaleIn window) — a real recomposition was triggered and partially executes.
4. **The post-tap recomposition DIES in the named frontier and the surface COLLAPSES**: the final state is a blank window background (#fafafa over the whole screen) with a fading #fef7ff remnant — VLM-verified: no text, no controls, no board, no X/O pieces. The LookaheadScope ISE count (40x) and the kotlinx Flow-abort storm (51x) are UNCHANGED pre/post tap.
5. **The board census** (MINIANDROID_CANVAS_OP_TRACE, 18,743 recorded ops): all content lives in the chrome bands (y<200 or y>1600; TEXT = "New game" ×12,859 + "Dooz" ×1,620); the board zone y∈[320,1500] receives only 102 icon-cache RECTs; ZERO text/shape/line/circle primitives; no CIRCLE or LINE op exists in the whole run. The APK v23 board draw path (the Canvas-block lambda `Lz6;.i` → `Ly3;.m` drawLine, decoded CONT-37-era) still has ZERO invocations — created during composition, never dispatched. The player-piece paint colors ARE set (`[F298-SETCOLOR] 0xffff0000 red X + 0xff0000ff blue O at Lg7;.g pc=8`) — the paints are configured, the draw never runs.

**Boundary statement**: input dispatch → coordinate mapping → view lookup → state mutation → invalidation all WORK; the break is at the POST-TAP RECOMPOSITION's measure/lookahead layer — the same F-NEW-277 family the M28-M30 records named (the LookaheadScope `el0.b0` attach chain + the Flow-abort storm). Not a renderer defect; no renderer change is warranted by this evidence.

## 5. Next engineering priority (the M34 candidate lane)

The post-tap recomposition: decode why the board subtree's measure/draw never completes — the LookaheadScope attach chain (`requestLookaheadRemeasure cannot be called on a node outside LookaheadScope` ISE, contained 40x/run, the app's own guard at `Log0;.b` — a 6-insn R8 exception factory with 127 call sites) and the kotlinx AbortFlowException storm (`Flow was aborted, no more elements needed` at `La7;.m`/`Lse1;.m`/`Let;.a`, 51x/run, handler=NOT_FOUND in-frame). Both counts are stable across all M33 runs and unaffected by the framework table and by taps.

## 6. M33 gates on this tree (Phase 6, same session)

- Build: full clean `make -j2` rc=0 **427s** (M31 baseline 436s, M32 425s — no regression); binary sha256 `fb7819e6b99d34bd...`.
- battery-seq: **103/103 PASS, 0 FAIL**, rc=0.
- #757 law test (20 rows): **20/20 passed**, rc=0.
- check-source-parity: rc=0, 92/92 core (2 documented-dormant rows).
- 7-anchor matrix (completed-run form, per-app wall budgets): **7/7 MATCH-PIN** — cpustats `d200915c` / mancala `488a1463` / anothermonitor `e66aa634` / droidtop `51f4b2e1` / **dooz `f3a1bfa3ab9181ce` (the corrected form; the M32 form got 6/7)** / slot `282235370e4ef0f3` / tripeaks `27143fe3e803470a`.
- Durable restore: the S168 framework-table law is now hard-wired into `scripts/build/bootstrap_toolchain.sh` (extracts `resources.arsc` from the restored `android-34.jar` on every bootstrap — the fresh-clone loss can never recur silently).

## Publication record (M33, token available)
- Published to #573: https://github.com/Sh-TB/MiniAndroid-Compatibility-Runtime/issues/573#issuecomment-7816701063 (comment 7816701063, 2026-12-17T18:36:47Z)
- Readback verified: body sha256 byte-match; issue state open (by design — the board band is NOT claimed).
