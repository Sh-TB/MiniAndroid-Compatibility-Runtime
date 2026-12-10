**ROOT-CAUSE MAP + TWO LAWS LANDED — commit `f2fcbea39`.** The deepest divergence chain recorded for this title (and the #9/#10 GL families):

**Measured chain (FIELD-TRACE pass, 8-frame real-dalvik):**
1. libgdx `I18NBundle.getBundle` builds locale candidates via `new Locale("en","US")` / `new Locale("en")` + `Locale.equals`.
2. `Locale.<init>` was S186I-STUB (no state) and `equals` answered a typed default → the candidate list degenerated → **the ROOT-bundle fallback never matched** (`TicTacToe.properties` IS in the APK; only `_en_US`/`_en` are missing).
3. The i18n load task failed (`taskFailed` → removed from the task map) → the app's cleanup `AssetManager.unload` hit the **null AssetLoadingTask** (`AssetLoadingTask.assetDesc` iget-null-recv, unload pc=18) → **UNCAUGHT at AndroidLauncher.onCreate pc=37 → APP BOUNDARY unwind → rc=1** (the ledger's RTE×23/NPE×7 signature).

**LAWS LANDED (REGRESSION VERIFIED):**
- **Locale identity family** (ui_graphics): `<init>` stores normalized language/country/`__locale_tag__`; `equals` = case-insensitive tag compare; `toString` renders language[_country]. **Measured effect:** the fallback loop NOW WALKS CORRECTLY — the ROOT bundle loads, the i18n task completes, and the chain ADVANCED past the i18n blocker to the font asset (`fonts/Roboto-Medium.ttf.gen`).
- **Throwable-family <init> at the bridge top** (`THROW759-CTOR`, dalvik_bridge.cpp): `RuntimeException.<init>(String,Throwable)` super-calls now store message+cause (fired ×4 in the live run) — the AOSP exception-construction contract.

**Also verified this pass:** the GL pipeline itself WORKS — GLSurfaceView20 node created, GLPUMP pumps (renderer=37), `AndroidGraphics.onDrawFrame` commits `lastFrameTime`, the view tree renders 1080×1920.

**REMAINING frontier (the precise next target):** the font-asset task's `ObjectMap.put/get` asymmetry — the internal keyTable array aput/aput-object layer (the M3 field-trace probe is blind to the array-opcode path; an interpreter-level probe is owed). The map instance and its table object are consistent (obj#196/197 traced end-to-end); the miss is INSIDE the table array ops. This is the first divergence point of the remaining chain.

**Fences:** s263 17/17, s646 15/15, S261 11/11, S262 15/15, G06-G08 ALL PASS; wall byte-exact (np `894a69b0d4f16baa` + count=5; DroidTop `5a37bb07e302a09e`). Status: PARTIALLY_IMPLEMENTED (the i18n blocker REMOVED; the ObjectMap frontier remains) — the honest label per the ledger's FAIL record is now INVESTIGATED-TO-ROOT with the first blocker fixed.