**IMPLEMENTED — commit `c1d1a20ec` (pushed to main).** All nine gaps from this issue's table are landed and tested:

| Contract | Arm | Seam | Evidence |
|---|---|---|---|
| `View.performClick()` | engine invoke-layer (the F-NEW-752g seam) | reuses `dispatch_click(view_object_id)` — the SAME channel the G02 gesture walk uses; returns the dispatch boolean per AOSP ("returns whether the OnClickListener was invoked") | shadow-layer answers not_handled by design (the layering contract asserted in s263); the runtime path = the np/droidtop walls |
| `EditText.setError(CharSequence)` + `setError(null)` clear + `getError()` | shadow setter (Kind::OBJECT null-clear law) | ViewNode.error_text/error_set | s263: getError round-trip + null clear |
| `TextView.setPaintFlags(int)` + `getPaintFlags()` | shadow setter | **draw-time law**: STRIKE_THRU (0x10) bar at ~half ascent above baseline, UNDERLINE (0x8) below it, per wrapped line, both shaped and bitmap-fallback branches, F-NEW-421 L1 child-bounds clip | s263: 0x18 round-trip |
| `View.setClipChildren(boolean)` / `getClipChildren()` | shadow setter | AOSP default true | s263: default + false round-trip |
| `setHintTextColor(int)` / `setLinkTextColor(int)` | shadow setters | ViewNode color states (0=unset) | s263: 0xFF00FF00/0xFF0000FF stored |
| `TextView.setAllCaps(boolean)` | shadow setter | **draw-time law** in ViewRenderer::draw_text_into — the STORED text stays original (getText unchanged), the uppercase applies per AOSP AllCapsTransformationMethod at draw | s263: true/false stores |
| `EditText.setImeOptions(int)` / `getImeOptions()` | shadow setter | ViewNode.ime_options | s263: IME_ACTION_SEARCH=3 round-trip |
| `View.setTextAlignment(int)` / `getTextAlignment()` | shadow setter | AOSP unset = -1 | s263: default -1 + CENTER=4 round-trip |
| `View.setSaveEnabled(boolean)` / `getSaveEnabled()` | shadow setter | AOSP default true | s263: default + false round-trip |

**Test:** `tests/s263_small_api_gaps_test.cpp` — 16/16 PASS (registered in TEST_LAW; drives the REAL dispatch the DEX call reaches).

**Regression on the new binary (labels: REGRESSION VERIFIED):** S261 11/11, S262 15/15, G06-G08 hostile 16/16; runtime wall byte-exact — notepad pin `894a69b0d4f16baa` + `[C102-ADAPTER] count=5 materialized=5` + 752H×14; DroidTop 752G×24 / 752H×81 / 752I×1 + count=0 + `5a37bb07e302a09e`. The nine arms changed NOTHING in existing behavior (the pins reproduce bit-for-bit).

**Status: IMPLEMENTED + TESTED.** The remaining follow-up = wiring the stored hint/link colors into the state-list color resolution seam (recorded, not blocking).