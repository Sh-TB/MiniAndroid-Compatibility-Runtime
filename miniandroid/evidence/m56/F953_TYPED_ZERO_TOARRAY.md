# M56 — F-NEW-953: the typed-element toArray law (the #783 typed-zero root, CLOSED)

Base: `bcf93c23` (M55 Wave-C HEAD). All runs `--width 1080 --height 1920 --frames 16 --max-seconds 25`.

## The root (three layers, the final layer this campaign)

1. F-NEW-947b (M55): the `<clinit>` copy-order root — FIXED in Wave C.
2. **F-NEW-953 (M56, this wave): the KIND-BLIND shadow-store loop in
   `CollectionShadow::toArray`** — `framework/android_shadows.cpp` (the
   shadow-store element path). The loop wrote `elements[i]` (an OBJECT ID)
   for every slot, but the parallel stores keep real STRING elements in
   `elem_strings` (kind 2, `elements[i]==0`) and INT elements in
   `elem_ints` (kind 3). Every kind-2 slot landed as **INT32-0** in the
   minted array — the typed-zero.

## The live chain (probe-verified, one run)

```
[M56-TZ-PROBE] CollectionShadow.toArray recv=o397 cls=Ljava/util/HashSet;
  n=1 kinds=[2] dst=o405 reuse_arg=0 a_len=0
```

`commons/c/g.b(Context)` (SMT getStoragePaths, clock_3 0x15c5dc) builds a
`HashSet<String>` with the internal-storage path and returns
`paths.toTypedArray()` → `Collection.toArray` → the kind-blind loop wrote
INT32-0 where ART answers `["/storage/emulated/0"]`. `g.a(Context)`'s loop
fed the element to kotlin `trimEnd` (`h/m.a`) →
`Intrinsics.checkParameterIsNotNull(INT32-0, "$receiver")` → the recorded
IAE at `kotlin/d/b/f;.c pc=69` — **81 throw traces per run** (the
`[EXCEPTION]`/`[M3-19-THROWTRACE]` lines, run/m56/clock3_repro.stderr,
verified again this session: 81/81/81 across clock3_repro, clock3_probe,
clock3_ti), and the 81+81 trimEnd arg census (81 real-String tag=5 + 81
typed-zero tag=1 per config cycle, the M55 ARG-TRACE probe record).

## The law (smallest ART-correct fix)

Dispatch the shadow-store loop on `elem_kinds`: kind 2 → the string ref
(`elem_strings[i]`), kind 3 → the int (`elem_ints[i]`), kind 4 → a TYPED
NULL_REF slot (the null-element law — NOT a lossy int 0), else the object
ref. The R360 copy-ctor legacy pushes `elements` WITHOUT kinds — an absent
kind IS a kind-1 object (backward compatible). No blanket zero→null
conversion: the elements are REAL strings; the loop just ignored the kind.

## Differential (clock_3)

| Metric | before (bcf93c23) | after (F-NEW-953) |
|---|---|---|
| trimEnd IAE (`kotlin/d/b/f;.c pc=69`) | 81 throw traces/run | **0** |
| trimEnd arg census (`h/m.a` p0) | 81× tag=5 + 81× tag=1 | **22× tag=5, 0× tag=1** |
| API calls / wall | 140,110 / 27.0s | 9,678 / 3.2s |
| Frame verdict | DEFAULT_BACKGROUND_ONLY | **REAL_APP_CONTENT (PROVEN)** |
| Screenshot face (sha256 png, 16) | `b5a7a35d5fe0564b` (3/3 runs: clock3_repro, clock3_probe, clock3_ti) | `c77b1d5630a99384` (3/3 runs: final/clock3, session-2 verify/clock3; == the clock_8 face — the storage-path config content now lands) |

## Differential (clock_8 — the same #783 frontier, per the M54 datum)

Pristine-HEAD A/B (stash-rebuild-run, this session):

| Metric | before (bcf93c23) | after (F-NEW-953) |
|---|---|---|
| `g.a $receiver` IAE | 1 uncaught (pc=63) | **0** |
| Process rc / status | rc=1 PARTIAL | **rc=0 SUCCESS** |
| Frame verdict | REAL_APP_CONTENT | REAL_APP_CONTENT |
| Screenshot face | `c77b1d5630a99384` | `c77b1d5630a99384` (stable — the killed thread was the background config-init; its work product is not in the launch face) |

## clock_3's NEW recorded frontier (post-953)

`SYNTH-EXC f141-null-recv (deferred): NullPointerException "Attempt to
invoke virtual method 'Landroid/media/Ringtone;.getTitle' on a null object
reference" method=Lcom/simplemobiletools/clock/c/b;.f pc=13` — the
alarm-alert ringtone title family (RingtoneManager.getRingtone answers
null; 1 uncaught, ART process-death law). Separate family, recorded.

## Regression impact

- Battery: **110/111** (member #111 `m56_typed_element_law_test` — the
  F-NEW-953 + F-C4-589b law pins, fresh 16/16; the other 110 from the
  full fresh run at 11:07 on this tree, cache-valid — see
  F589B_FILE_RESOLVE_KOIN.md for the reachability proof. The 1 fail = the
  pre-existing m49w4 I3b/T4 flake, proven pre-existing on fe07b3bb in M55
  Wave A).
- Gates: F-NEW-953 is pin-neutral on all anchors (the four drifted anchors
  — anothermon10/slot5/tripeaks4/diceroller1 — reproduce their NEW faces
  on PRISTINE bcf93c23 too: environment-induced by the sandbox recycle,
  NOT code-induced; see drift_recheck). hashlaw2 7/7, FT-21 pass.
- The FINAL rebuilt binary (post the f589b empty-parent refinement)
  re-verified: clock_3 and retromusic results byte-identical.
