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

## M3c update (2026-12-06h) — the #475 chain map (fresh probe evidence, fa7ca99e9)
- MEASURED (W18-FT-RI extended, the LIVE split-TU site): AsyncExecutor$2.call → AssetLoadingTask.call → the deps callable = ALL reach try_recursive_invoke; the .gen dependency DESCRIPTOR = CONSTRUCTED (the deps loop RAN); injectDependencies = RAN. The remaining drop = the load(ttf-generator) dispatch INSIDE injectDependencies' Array iteration — not even ATTEMPTED at try_recursive_invoke. Shape = the F-040 dropped-dispatch family. NEXT: the TRI-F040-style trace on injectDependencies/Array.next (one probe), then the law.
- TRAP DOCUMENTED: the WAVE-4 split-TU — dalvik_engine.cpp = the DEAD monolith (NOT compiled); the live TUs = dalvik_engine_core/invoke/tail + dalvik_opcodes_invoke + dalvik_bridge. All edits must target the split parts.
- Environment blockers: the GitHub API = rate-saturated (the shared IP, the rolling 48-min window — anonymous reads unavailable); the PAT = expired (401) — the pushes and the issue comments = deferred; all payloads = archived durably.

## M3c probe result (2026-12-06h, final this turn) — the chain map advanced one layer
- MEASURED (TRI-F040 on the AssetManager family): the app's 4 loads (depth-2) + **2 RECURSIVE loads at depth-3 from inside AssetManager.load = DISPATCHED** + injectDependencies (depth=11, from AssetLoadingTask.call) = DISPATCHED. The dependency queue-adds = WORKING.
- THE PRECISE REMAINING DROP: the .ttf task's handleSyncLoader direct-load (pc 19-30: `loader.load(...)` = invoke-virtual with the INTERFACE-TYPED receiver `SynchronousAssetLoader;->load`) never reaches try_recursive_invoke (the W18-FT-RI probe = zero entries for it). The next probe = the TRI gate on the SynchronousAssetLoader.load call sites inside dalvik_opcodes_invoke.cpp (the LIVE TU), then the law.
- The freetype shim + the BufferUtils arms = in place and waiting: the moment the .ttf task's sync-load dispatches, the REAL FT_Init_FreeType/FT_New_Memory_Face chain completes the generator ctor.

## M3c session (2026-12-06i, commits 31305bf8/67ac9a57) — the #475 chain: THREE layers broken
- F-NEW-814 (host-interface runtime-name dispatch): the declared-interface try served a STUB SUCCESS for host interfaces with DEX receivers — the injectDependencies iterator loop ran ZERO iterations. Law: host iface + DEX receiver = suppress the declared-try, dispatch the runtime class by NAME with the exact proto. MEASURED: injectDependency→isLoaded→addTask→Stack.push all dispatched.
- F-NEW-815 (java.util.Stack LIFO): the S24 list model served Stack.peek/pop as slot(0)=FIFO — the .ttf pushed on top was never pumped. MEASURED: handleSyncLoader→GeneratorLoader.getDependencies→load dispatched; "Asset not loaded" 3→0.
- F-NEW-816/817: the FT overload family descriptor-precise + the newFace direct-serve arm. MEASURED FRONTIER: both dormant — the Library.newFace = a REAL DEX method (try_recursive wins correctly); the death point = INSIDE the DEX path at copyStreamToByteArray's 171,656-element byte[] construction (the per-element array[i] field model → std::bad_alloc → SIGABRT).
- NEXT INDEPENDENT FRONTIER: the bulk-packed byte-array storage law + the aget/aput bulk fallback (one law, unlocks the whole font pipeline — the FT shim + the BufferUtils arms + the Face metrics are ALL in place and verified live: loadLibrary→GATEA bridge-satisfied→initFreeTypeJni→Pointer.address→Hinting clinit all executed).
