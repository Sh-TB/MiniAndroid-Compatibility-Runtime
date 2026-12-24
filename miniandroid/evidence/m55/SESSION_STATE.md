# M55 SESSION STATE — 2026-12-24 (session 1: Waves A/B/C landed)

## Delivered this session (ALL PUSHED to origin/main)

| Wave | Commit | Content | Verification |
|---|---|---|---|
| A | `ebc97567` | The six lost M53/M54 laws re-landed: F-NEW-946..951 | battery 109/110 (+pre-existing m49w4 flake, proven on clean fe07b3bb), 14/14 anchors byte-identical, hashlaw2 7/7, FT-21 |
| B | `5acab2a0` (+ledger `1471c63c`) | The W34 F-BG recovery (issue #775 artifact 1, sha16 05f9bc4a4dea5d4a, byte-verified) applied via git am | f_bg 33/33, battery 109/110, anchors byte-identical — pin-neutral |
| C | `455dc854` | F-NEW-947b (the F947 copy-order fix) + F-NEW-952 (getSavedStateRegistry ownership — the retromusic white-screen root) + F-NEW-947c (the List-family guard) | battery 109/110, 13/14 anchors + the DOCUMENTED dooz24 evolution (a0fae907→d602648e) |

Publication: 10 comments posted and byte-verified read-back (4/4 sampled):
#775/#778/#779/#780/#781/#782/#787/#582 (Wave A+B) + #783/#787 (Wave C).
Comment IDs: 8027051710, 8027052601, 8027053392, 8027054337, 8027055042,
8027055809, 8027056567, 8027057299 (A+B, sha16 79833ba77deac56a),
8027058087 + 8027058858 (C, sha16 25a879dcd9c459f8).

## Key discoveries (for the next session)

1. **dalvik_engine.cpp is the DORMANT monolith** (DALVIK_SPLIT=1 default; the
   #770 SOURCE MIRROR ONLY law). ALL law edits must go into the ACTIVE split
   TUs (dalvik_bridge.cpp, dalvik_opcodes.cpp, dalvik_engine_invoke.cpp, …)
   AND be mirrored into the monolith.
2. **The m49_wave4_fragment_pipeline_law_test I3b/T4 sub-fails are flaky AND
   pre-existing** on fe07b3bb (clean-worktree A/B proof in
   evidence/m55/wave_a). The M49 "16/16" ledger claim does not reproduce.
3. **The ARG-TRACE probe family** is the root-cause tool of choice:
   `MINIANDROID_ARG_TRACE=L` (universal), `MINIANDROID_RET_CALLER_TRACE=1`
   (every recursive invoke with caller pc), `MINIANDROID_METHOD_TRACE=<cls>`.

## The next frontiers (ordered, root-caused)

1. **#783 final root — the typed-zero path-array family (clock_3)**:
   `g.a`'s kotlin `trimEnd(String, char[])` (`h/m.a`) receives
   `p0 tag=1 I=0` — a typed-zero INT32 where the storage-path String belongs.
   The chain: `g.b(context)` — the storage-path getter with OTG handling
   (`"otg:/"` / `"otg://"` strings, calls `commons/c/o.a` whose answer is the
   typed-zero candidate, then `String.hashCode` switch) → the String[]
   element lands typed-zero → trimEnd's Intrinsics check throws the recorded
   IAE at `kotlin/d/b/f;.c pc=69`. Files: g.b disasm needed with a FIXED
   disassembler (the m46-based one drifts on const/switch payloads — use the
   engine's own dex parsing or fix r414_opcode_size-style strides).
   Probe: `MINIANDROID_ARG_TRACE=Lcom/simplemobiletools/commons/c/o`.
   **PINPOINTED (final probe this session)**: the trimEnd(String,[C) census
   is exactly 81 real-String (tag=5) + 81 typed-zero (tag=1 I=0) — TWO per
   config cycle: g.b's result carries [real-path, TYPED-ZERO]. F-NEW-385
   already zero-inits new-array with the component default ([L → NULL_REF,
   dalvik_interpreter.cpp:1251-1277), so the typed-zero does NOT come from
   new-array — check the SHADOW-MINTED array (the getExternalFilesDirs
   bridge answer's element materialization) and the F-238 toArray arm (does
   it write make_int(0) for a missing element?). The S27-W5-ITER-MINT shows
   `it=o402 src=o400 live_n=1` — the source has ONE live slot; the iteration
   still yields a second typed-zero element.
2. **retromusic — the Koin family**: `org.koin.core.scope.a.c pc=435
   NoBeanDefFoundException "No definition found for type 'oe.h'"` — the
   module-registration family (startKoin's module list never registered).
3. **dooz_24 — the kotlinx Flow-cancellation family**: `"Flow was aborted, no
   more elements needed"` (CancellationException handling) — the app's real
   path after the F947b copy lands; the dooz24 face evolved to d602648e
   (documented; the pin in scripts/m55_gates.sh should be updated when this
   family is fixed or accepted).

## Reproducibility

- Repo: /home/z/my-project/MiniAndroid-Compatibility-Runtime (build:
  `cd miniandroid && make -j2 all`; the binary at miniandroid/build/miniandroid
  is the Wave-C build).
- Battery: `bash /home/z/my-project/scripts/m55_battery.sh` (resumable via
  run/m55/battery/*.rc; deletes test binaries to save disk).
- Anchors: `bash /home/z/my-project/scripts/m55_gates.sh` (14 anchors +
  hashlaw2 + FT-21; probes reused from run/m45/probes).
- APKs: /home/z/my-project/apk_cache (the gates corpus) == apk_corpus (same
  hashes, verified for dooz_24).
- The W34 patch: /home/z/my-project/run/m55/w34/W34_FBG_RECOVERY_9ea717db.patch.
- Evidence: miniandroid/evidence/m55/{wave_a,wave_b,wave_c}/.
