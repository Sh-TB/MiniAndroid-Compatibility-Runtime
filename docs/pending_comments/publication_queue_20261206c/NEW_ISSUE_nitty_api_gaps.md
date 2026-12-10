# [NEW ISSUE DRAFT — publication pending] P2] Five small-API contract gaps found by the 2026-12-06b nitty sweep (silent no-ops, each with the verified fall-through evidence)

**Found by:** Main Coder nitty sweep 2026-12-06b, HEAD `2c491e75e` (post F-NEW-696 re-land). Method: the View/TextView/EditText setter-contract probe list (18 contracts) × `grep 'if (m == "<name>"'` across the shadow + bridge domains × the generic-arm fall-through check.

**Each gap = the invoke resolves, no dedicated arm exists, NO generic law claims it → the stub tail answers the typed default SILENTLY (the S186I-STUB failure mode).**

| # | Contract | AOSP semantics | Corpus-facing impact | Evidence |
|---|---|---|---|---|
| 1 | `View.performClick()` | Runs the click handler, returns whether it was consumed | apps calling performClick() programmatically (tests, settings shortcuts, accessibility actions) get a silent no-op — the engine's G02-GESTURE pipeline only dispatches its OWN synthetic taps | `grep 'if (m == "performClick"'` = 0 arms in android_shadows + all bridge domains; only the internal G02 walk references it (execution_engine.cpp:7575/9520) |
| 2 | `EditText.setError(CharSequence)` | Sets the error affordance (text + icon state) | login/registration forms lose the error UX entirely — silent void | `grep '"setError"'` = only the unrelated C++ `FileSandbox::setError` |
| 3 | `TextView.setPaintFlags(int)` | STRIKE_THRU_TEXT/UNDERLINE_TEXT flags → glyph paint | strikethrough/underline price-and-terms text renders as plain text | zero refs outside comments |
| 4 | `View.setClipChildren(boolean)` | Clipping behavior of the view group | layered/overflow layouts with clip=false mis-clamp | zero refs |
| 5 | `TextView.setHintTextColor(int)` + `setLinkTextColor(int)` | Hint/link color state | forms with themed hint/link colors fall back to the default text color | zero refs |

**Proposed owner:** CPU Coder (the same wave as the #702 F-NEW-646 landing). Each is a 1-3 line arm following the established setter-law pattern (get_or_create_node + the field store, or the paint-flag → glyph-law plumbing for #3).

**Acceptance:** per-contract fixture + battery stage, evidence language per the standing law (IMPLEMENTED/TESTED/OBSERVED separated).
