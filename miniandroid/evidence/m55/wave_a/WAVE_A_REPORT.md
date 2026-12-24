# M55 Wave A — the six lost M53/M54 laws re-landed on current main (fe07b3bb)

## Mission context

M55 (the integration & differential validation campaign) Phase 0 recovered the
repository truth: `main` HEAD `fe07b3bb` == `origin/main` (0 ahead, 0 behind);
the M49 Wave-4 commits `c0d6d6db` + `fe07b3bb` are pushed and present. The M53
(M50/M51-recovery) and M54 (F-NEW-951) laws — recorded as issues #778..#782 and
#787 and implemented on the M53 recovery branch (commits `5f2a56e8`,
`03f0df73`, `c04da3bb` — none ever pushed, branch lost in the M52 recycle) —
were NOT in main. This wave re-lands them, law-for-law, on `fe07b3bb`.

## Adoption matrix (Phase 0 output)

| Law | Issue | Claim | M55 disposition | Evidence |
|---|---|---|---|---|
| F-NEW-946 | #778 | Map-class receiver `get` → null-on-miss | RE-LANDED (android_shadows.cpp CollectionShadow 'get' arm: receiver-class branch before any range law) | wave_a clock_3: the WeakHashMap IndexOOB chain gone; battery-neutral |
| F-NEW-947 | #778→#779 | APP-defined List copy-ctor reads the app's backing-array field | RE-LANDED (dalvik_bridge_domain_jdk.cpp F947 arm: first `[L`-typed instance field → source slot store) | `[F947-COPY] src=o391(Lkotlin/a/a;) field="a" len=21 copied` |
| F-NEW-948 | #780 | subList validates/reads the AUTHORITATIVE size mirror | RE-LANDED (android_shadows.cpp subList arm: slot store first, elements vector fallback) | battery-neutral; subList(4,11) no longer throws on dual-store lists |
| F-NEW-949 | #781 | toArray on a subList VIEW answers the parent's window | RE-LANDED (dalvik_bridge_domain_io_lang.cpp F-238 cascade) | battery-neutral |
| F-NEW-950 | #782 | guarded bare-name field fallback on qualified iget miss | RE-LANDED (dalvik_opcodes.cpp int+object arms + dalvik_engine.cpp recursive-invoke arm; guard: real reference values only) | 12+ live `[F-NEW-950]` hits in clock_3 (g/m/r fields) |
| F-NEW-951 | #787 | getLifecycle ownership (ActivityShadow answers the DEX-assigned LifecycleRegistry) | RE-LANDED (android_shadows.cpp ActivityShadow::dispatch: scan receiver fields for the Landroidx/lifecycle/* value with the most fields) | 12 live hits in retromusic 10.7.0 (`recv=970 -> a0; o986 (18 fields)`); the q4.a NPE gone |

Stranded-branch reconciliation: the M49 Wave-4 comment on #775 confirmed
`agent/background-runtime-independent` is GONE from the remote; the W34
transport artifact (issue #775 artifact 1, sha16 05f9bc4a4dea5d4a) was
retrieved this session and applies CLEAN on the Wave-A tree — landed next as
Wave B.

## Verification (all on the Wave-A build, binary built 2026-12-24T06:18Z)

- **Battery: 108/110 PASS** (m49_wave4_fragment_pipeline_law_test 7/9 — the 2
  sub-fails I3b+T4 are PRE-EXISTING on fe07b3bb, proven by a clean-worktree
  A/B at /tmp/m55_clean: identical 7 pass / 2 fail; the M49 ledger's "16/16
  zero-fail" does not reproduce on its own pushed commit — recorded as an
  M49 ledger discrepancy, not a Wave-A regression).
- **Anchors: 14/14 byte-identical to the M49 Wave-4 session faces**
  (9 MATCH-PIN against the script pins + the 4 documented M49 drifts
  anothermon10/slot5/tripeaks4/diceroller1 + dooz23's documented evolved
  face — every one byte-equal to run/m49/wave4/gates, zero new drift).
- **hashlaw2: 7/7. FT-21: ctor fields survived (list=true who=xmlprobe-ctor).**
- **clock_3 differential**: baseline (clean fe07b3bb) dies at the OLD
  collections frontier (`Landroid/support/v4/app/o;.a` "No activity", 523
  app-init instructions); Wave-A advances to the DOCUMENTED SIXTH FRONTIER
  (#783: `Lkotlin/d/b/f;.c pc=69` Intrinsics IAE, 1047 app-init instructions)
  — exactly the M53/M54 recorded post-law position.
- **retromusic differential**: F-951 fires 12×; the frontier advanced PAST
  the M54 record (`c/k.<init> pc=0x9f`) to a NEW position:
  `Lsd/f;.m pc=22 UninitializedPropertyAccessException: lateinit property
  binding has not been initialized` (frame chain m5/j.Z → sd/f.m from
  MainActivity.onCreate) — new frontier data for the record.

## Known follow-ups (tracked)

- The F-NEW-947 re-land has a COPY-ORDER DEFECT discovered this wave: the F947
  materialization sets `src_n` AFTER the slot-copy block, so the receiver
  stays EMPTY (live signature: `[F947-COPY] len=21 copied` followed by
  `[S27-W5-COPY-FALLTHROUGH] receiver stays EMPTY`) — this is the #783
  sixth-frontier root; the fix (F-NEW-947b) lands as Wave C.
- dooz23/dooz24 rc=1 with REAL_APP_CONTENT faces — the recorded M49 state.

Evidence: `evidence/m55/wave_a/` (gates.txt, battery.txt, the gzipped
baseline/wave stderr logs, the clock_3 baseline/wave screenshots).
