# IMPLEMENTATION QUEUE — 2026-12-06f

Ordered issue-first queue (P = priority; status = evidence label).

## A. Ready for implementation
1. **P1 — ObjectMap array-op probe + fix** (#475/#9/#10): interpreter-level aput/aput-object trace on the keyTable path; then the array-model fix. THE tictactoe UI blocker. PENDING (probe scripted next session).
2. **P1 — reflection family**: `Class.getMethod`/`Method.invoke`/`Boolean.valueOf(Z)` boundary arms (the tictactoe preserveEGLContextOnPause chain + reflection-heavy apps). PENDING.
3. **P1 — System.getProperty(String) arm**: real os.name/os.arch values (SharedLibraryLoader ×9 per libgdx app). PENDING.
4. **P1 — System.loadLibrary honest law**: try the APK lib/<abi> path; AOSP UnsatisfiedLinkError when absent. PENDING.
5. **P2 — link-color render seam** (#757): needs the ClickableSpan run renderer. PENDING.
6. **P2 — remaining MG currency upgrades** (#324/#330 + family): real-APK evidence rows. PENDING.

## B. Requires investigation or missing evidence
7. **P2 — compose frontier** (#350): LocalDensity fixed; the broader visual frontier needs a compose app fixture.
8. **P2 — lrceditor last-frame variance**: the documented loader-timing variance — needs a deterministic loader fence design.

## C. Blocked by artifacts
9. **#105 vitosha blackjack** — re-acquire APK → then the constraint-layout/coordinatorlayout families.
10. **#395 FreeKlondike** — re-acquire APK.
11. **#66 raumballer** — re-acquire APK → the jgame platform family.
12. **#346 babydots** — re-acquire APK → the material-speeddial family (#12 fan-out).

## Completed this pass (for the record)
- #705 BOOLEAN-ARG law — IMPLEMENTED + TESTED + REGRESSION VERIFIED (commit 3870fe36e).
- #757 hint-color follow-up — IMPLEMENTED + TESTED (f2fcbea39).
- #349/#352 registry closure — IMPLEMENTED (f2fcbea39).
- #475 root-cause map + Locale + Throwable laws — PARTIALLY_IMPLEMENTED (i18n blocker removed; ObjectMap frontier remains).

## The ≥50 actionable backlog rule
The queue above + docs/API_NEED_LEDGER.md's PARTIAL/FAIL titles (the ledger's 6c0d8f5f-era census) + the MG family (#234-333) + the closed-batch registry hygiene rows = >50 actionable items; queue-A items 1-4 = the highest fan-out (libgdx apps: tictactoe/klooni/halma + all natives-dependent titles).

## MISSION-3 update (2026-12-06g) — the #475 frontier moves to the task machine
- FIXED + fence-verified: the gdx-freetype natives layer (the JNIBridge REAL initFreeTypeJni + the 68-native shim + the BufferUtils direct-buffer arms). Measured: the bridge-satisfied load; SYNTH-EXC 4→3.
- NEXT (A.1, precise): the FreetypeFontLoader.getDependencies → injectDependencies path NEVER runs (0 arraycopy rows) — the .ttf generator dependency never enters the queue. Probe: dump FreetypeFontLoader.getDependencies from the APK, trace its return, verify the injectDependencies branch; then handleSyncLoader's `dependenciesLoaded` boolean-state law.
- The ObjectiveMap/hash layer = exonerated (the probe evidence in the #475 comment 7459758584).
