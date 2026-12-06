# TECHNICAL DEBT MAP — 2026-12-06f (master-mission-2 pass)

Per-subsystem state verified against the tree at `f2fcbea39`. Labels: OK (implemented + fenced) / PARTIAL / OPEN / BLOCKED_ARTIFACT.

## Verified this pass (runtime evidence)
| Area | State | Evidence |
|---|---|---|
| Animation.setFillAfter | OK (closed F7) | #753 closed; the arm + state store live (dalvik_engine.cpp:66053, ui_graphics:6104) |
| DeviceMetrics host size | OK (closed F6) | #752 closed |
| GL composite | OK (closed) | #751 closed (alternate-frame bug fixed) |
| Small-API setters (#757) | OK | s263 17/17; hint-color law landed `f2fcbea39` |
| BOOLEAN-ARG handling (#705) | OK | dual-payload+remap law; s646 15/15 |
| Locale identity family | OK (new) | the i18n fallback loop works at runtime (tictactoe chain advanced) |
| Throwable <init> super-call | OK (new) | THROW759-CTOR fired ×4 live |
| ActivityShadow channel | OK | DroidTop 752G×24 receipts per run |
| ViewStub.inflate | OK | android_shadows.cpp:9135 |

## OPEN frontiers (ranked)
1. **P1 — libgdx ObjectMap aput/aput-object layer (#475/#9/#10)**: the font-asset task's `ObjectMap.put/get` asymmetry. Map instance + table consistent (obj#196/197 traced); the miss is INSIDE the table array ops. Probe owed: interpreter-level array-op trace (the M3 field-trace only wraps one iget site). This is THE last recorded blocker before tictactoe reaches its UI.
2. **P1 — reflection family**: `Class.getMethod`/`Method.invoke`/`Boolean.valueOf` REC-MISS chain (AndroidGraphics.preserveEGLContextOnPause) — benign this run (caught) but blocks reflection-heavy apps.
3. **P1 — `SharedLibraryLoader` chain**: `System.getProperty`×9 + `System.loadLibrary` + the dlopen path (`libm.so: invalid ELF header` on the extracted arm lib — the x86_64/armeabi mismatch in GATEA-NATIVE). Benign for tictactoe (caught), fatal for natives-dependent apps.
4. **P2 — MG micro-gap family** (#324/#330 + #234-251): TESTED/E2 synthetic-fixture scope; real-APK upgrade path recorded.
5. **P2 — compose frontier** (#350): honest partial.

## BLOCKED_ARTIFACT (re-acquisition owed)
#105 (vitosha blackjack), #395 (FreeKlondike), #66 (raumballer), #346 (babydots) — absent from the current canonical set (18 APKs); last-known signatures in docs/API_NEED_LEDGER.md.

## Walls (byte-exact fences)
- notepad `894a69b0d4f16baa` + count=5 materialized=5 + 752H×14
- DroidTop `5a37bb07e302a09e` + 752G×24/H×81/I×1 + count=0
- dmfs `37fd7449` + Tasks + 4×752H
- Fences: s263 17/17, s646 15/15, S261 11/11, S262 15/15, G06-G08 ALL PASS
