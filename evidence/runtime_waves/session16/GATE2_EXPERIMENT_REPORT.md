# S16-F GATE 2 — THE CENTRAL EXPERIMENT: real failure → recovery

Date: 2026-12-10. The adaptive-icon failure traced to its first confirmed
failure boundary (BEFORE), fixed with the smallest Android-compatible
correction, and the SAME request recovered through the correct stages
(AFTER) — with byte-identical rendering (behavior neutrality proven).

## The experiment design

| | |
|---|---|
| APK | `corpus/droidtop-v1.12.apk`, SHA-256 `b9877c08009bd90abc80876fdf278209c281c5618773edd4230d02d9c235a3a1` (git-tracked, unchanged across both runs) |
| Command | `./build/miniandroid run --trace-live -o <out> ../corpus/droidtop-v1.12.apk` (identical both runs) |
| Toolchain | g++ (Debian) 14.2.0-19, `-j2`, 2 CPUs |
| Instrumentation | `MINIANDROID_RESOURCE_TRACE=1` (via `--trace-live`, which also enables BOOT/GFX/PROVENANCE/FILE-IO traces) |
| BEFORE binary | s16 @ `12a78bf1` (pre-fix), SHA-256 `09f0fcccb5ffec82d93486c940f50cff9d28cffb05c2debb2220c38a69f6dd0c` |
| AFTER binary | the fix applied (see commit), SHA-256 `4130619b1a356f6c55627d66f83f13a56894e9dd49f5e754fbee9a0105580ba4` |
| Evidence | `gate2_before/`, `gate2_after/` (this directory) |

## A. BEFORE the fix (raw: `gate2_before/resource_trace.jsonl`)

Request **id=1** (family=icon, resid `0x7f060000`, path `res/E4.xml`):

```
REQUEST → RESOLVE(res/E4.xml) → ENTRY(548 B) → READ → DECODE_START
        → DECODE_FAIL("adaptive-icon: layers reference app resources
                       but no resolver was provided")
```

- **Last confirmed successful stage**: READ (seq 4) — and DECODE_START
  (seq 5, entry into the decoder itself succeeded).
- **First confirmed failure stage**: DECODE (seq 6).
- **Exact failure reason** (verbatim): `adaptive-icon: layers reference
  app resources but no resolver was provided`.
- **Source location**: `src/renderer/vector_decode.cpp`,
  `decode_adaptive_icon()` — the `!resolver || !*resolver` guard; the call
  chain is the A7b icon identity chain
  (`src/runtime/execution_engine.cpp`, the application-icon block) →
  `renderer::decode_image_bytes` (`src/renderer/software_renderer.cpp`) →
  `decode_vector_drawable` → `decode_adaptive_icon`.
- **Diagnostic classification** (the six-valued law): all stages
  OBSERVED_SUCCESS up to DECODE_START; the failure is OBSERVED_FAILURE with
  the reason carried in the event — a missing event is NEVER interpreted
  as failure (see the RCA report `gate2_before/resource_rca.txt`:
  CONFIRMED_ROOT_CAUSE, HIGH confidence — the exact mechanism is named).
- Screenshot SHA-256 `07a40d9c…` (= the S15 reference; the app UI itself
  renders from view drawables, unaffected by the icon probe).

## B. The fix (smallest Android-compatible correction)

The failing layer references inside `res/E4.xml` are APP resources
(`background → @0x7f010002` = an app color; `foreground → @0x7f020001` →
`res/Wm.xml` — decoded from the APK, verified by the AFTER
LAYER_RESOLVE events). AOSP resolves adaptive-icon layers against the
application's own resources; the runtime's engine already OWNS exactly
that resolver (`ExecutionEngine::image_ref_resolver()`,
L-S95-ADAPTIVE-1) — the icon identity chain and both BitmapFactory
decode sites simply did not pass it.

1. **The A7b icon chain** now passes the engine resolver
   (`execution_engine.cpp`), wrapped so each layer resolution emits a
   `LAYER_RESOLVE` event on the SAME request id (the layer walk is
   observable, nested references included).
2. **Both BitmapFactory decode sites** (`bitmap_shadow.cpp`:
   `decode_and_register` + the decodeResource family) resolve AXML
   containers through a new engine-registered slot
   (`BitmapShadow::set_vector_ref_resolver`) — the same resolver law,
   adapted; non-AXML bytes pass none (PNG/JPEG/WebP/GIF paths unchanged).
3. **Preserved semantics**: an unresolvable layer is a NAMED failure
   ("no resolvable background/foreground"), the slot-cleared state stays
   an honest null (AI2c law), and no exception is swallowed anywhere.
4. **A REAL pre-existing bug found by the new AI4 regression law**: the
   vector decoder's cycle bound (`depth > 3`) was LOST across container
   transitions — `decode_image_bytes` had no depth parameter, so nested
   adaptive-icon/state-list references reset depth to 0 and a reference
   cycle recursed unboundedly (SIGSEGV, reproduced by the test before the
   fix). Fixed by threading `depth` through `decode_image_bytes` and
   passing `depth + 1` at both recursion sites; the nested failure reason
   now also propagates (the inner diagnosis is no longer swallowed by the
   outer "no resolvable layers" summary).
5. **Regression tests**: `tests/s16f_adaptive_icon_law_test.cpp` — 15
   laws, 15/15 PASS (AI0-AI4 adaptive-icon family incl. the cycle bound;
   FT0-FT4 font matrix: valid/missing/malformed/second-face).

## C. AFTER the fix (raw: `gate2_after/resource_trace.jsonl`)

**The SAME request (id=1, resid 0x7f060000, res/E4.xml) recovered:**

```
REQUEST → RESOLVE(res/E4.xml) → ENTRY(548 B) → READ → DECODE_START
        → LAYER_RESOLVE(@0x7f010002 → app color)
        → LAYER_RESOLVE(@0x7f020001 → res/Wm.xml)
        → DECODE_OK(189x189 adaptive-icon->rgba)
```

The `[A7b]` stderr line flipped from
`DECODE FAILED (… no resolver was provided) — honest miss` to
`DECODED 189x189 adaptive-icon->rgba rgba_bytes=142884
fnv1a=0x377f4f24b307621a`.

**And the run's OTHER requests prove the full consumer chain end-to-end**
(the same APK, same workflow — DroidTop's toolbar ImageButtons):

```
id=2: REQUEST(res/W8.xml) → DECODE_OK(63x63 vector->rgba)
      → CONSUMER_ASSIGNED(ImageView node=820) → DRAW_REACHED(fit 116x116 @568,26)
      → FRAME_PRESENTED(frame#1 walk non_white=1690880/2073600)
id=3..5: same chain (res/-c.xml, res/sc.xml, res/2w.xml)
```

**Consumer semantics (Gate 3, honest)**: the ICON request's terminal
stage is DECODE_OK — the runtime has NO launcher/icon view consumer, so
CONSUMER_ASSIGNED..FRAME_PRESENTED for the icon family are
NOT_APPLICABLE (documented in the RCA stage lattice, not fabricated).
The Bitmap-heap-object event is now OBJECT_CREATED (allocation), never
conflated with consumer assignment; real assignment is the
setImageResource event (correlated by resid) + the render-pass
CONSUMER_ASSIGNED (correlated by request id) → DRAW_REACHED →
FRAME_PRESENTED (exact per-request frame correlation, first 32/frame).

## Behavior neutrality (the render wall is unchanged)

- AFTER screenshot SHA-256 = **`07a40d9c…`** — BYTE-IDENTICAL to the S15
  AFTER reference AND to this session's BEFORE run (1,690,880 non-white
  pixels of 2,073,600, unchanged).
- Both runs rc=0; no new exceptions/OOM (see the runtime logs).

## Verdict

- [x] Real failure traced to its first confirmed failure (READ was the
      last confirmed success; DECODE the first confirmed failure, with
      the exact reason + source location).
- [x] The adaptive-icon failure FIXED and the SAME request recovered to
      DECODE_OK with its layers resolved against the app's ARSC.
- [x] Consumer assignment + draw + frame presentation proven on the same
      APK for the app-drawable family (exact request-id correlation);
      the icon family's consumer boundary documented as NOT_APPLICABLE.
- [x] Behavior neutrality: screenshot byte-identical before vs after.
- [x] Focused regression tests: 15/15 PASS
      (`tests/s16f_adaptive_icon_law_test.cpp`).
