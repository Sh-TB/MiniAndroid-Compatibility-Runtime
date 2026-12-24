# M55 Wave C — F-NEW-947b (the #783 copy-order root) + F-NEW-952 (the retromusic white-screen root) + F-NEW-947c (the List-family guard)

## The laws

### F-NEW-947b (#783, partial)
The M55 Wave-A re-land placed the F947 materialization AFTER the slot-copy
block in the ArrayList copy-ctor arm — the F947 arm materialized the
app-defined source's backing-array elements into the source's slot store and
refreshed `src_n`, but nothing re-checked it, so the RECEIVER stayed EMPTY
(live signature: `[F947-COPY] len=21 copied` followed by
`[S27-W5-COPY-FALLTHROUGH] receiver stays EMPTY`). The fix runs the ONE
slot-copy pass after the F947 arm; the S27-W5 instrument then only fires when
ALL THREE materialization paths failed. Live: `[F947-COPY-TO-RECV] recv=o390
src=o391 copied=21` — clock_3's `commons/c/g.<clinit>` copy now lands; the
F-NEW-238 sanitize chain (subList window → toArray, 7 elements) also now
completes.

### F-NEW-947c (the dooz24 guard)
Without a guard, F947 fired on ANY DEX-defined source with a `[L`-typed
instance field. The ART law: `new ArrayList(Collection c)` copies a
COLLECTION — the copy-ctor path only applies to List/Collection
implementations. GUARD: the source class (or a DEX-parsed ancestor, 12-hop
cap) must declare `Ljava/util/List;` or `Ljava/util/Collection;` among its
interfaces. (dooz_24's `Lad;` — an AbstractList subclass via `Lc0;` — passes
legitimately; the 10-element copy that lands there is ART-correct.)

### F-NEW-952 (the retromusic 10.7.0 white-screen ROOT; #787 remaining #1)
Root-caused with the RET-CALLER probe (`MINIANDROID_RET_CALLER_TRACE=1`) and
the universal ARG-TRACE (`MINIANDROID_ARG_TRACE=L`):

1. `Context.getSavedStateRegistry` walked the ancestry to the S186I
   typed-default stub → **null**.
2. androidx `SavedStateRegistryController.performAttach` (obfuscated `y.d`)
   invoked the registry's performAttach (`p4/d.b`) on the null → a
   **FABRICATED NPE inside ComponentActivity's `<init>`** (`c/k`).
3. The uncaught unwind then skipped every enclosing frame's post-super body —
   CORRECT ART unwind semantics, wrong exception (no NPE exists on ART there)
   — so FragmentActivity's (`h0`) `<init>` field initializers never ran
   (`[F274-CTORGATE] h0.E … honest null`), a second NPE fired at
   `h0.onCreate pc=3`, and the whole onCreate chain died before
   `AbsSlidingMusicPanelActivity`'s (`m5/j`) layout inflate — the `binding`
   lateinit was never assigned, `MainActivity.Z`'s read threw
   `UninitializedPropertyAccessException` → WHITE SCREEN.

LAW: `getSavedStateRegistry` answers the receiver's REAL registry — the
class-exact value (declared return type parsed from the call-site method
reference: the DEX's own `()Lp4/d;` — R8 renames the class per-app, only the
call site carries the name) found at depth 1, else depth 2 (the controller
holds the registry its `<init>` constructed). Implemented at the ACTIVE
`dalvik_bridge.cpp` bridge head; mirrored in the dormant monolith per the
#770 SOURCE MIRROR ONLY law. Live: `[F-NEW-952] getSavedStateRegistry
recv=o970 -> Lp4/d; o1000` ×3; the binding-exception count drops 1 → **0**;
the whole onCreate chain now completes.

## The differentials

- **retromusic 10.7.0**: the ViewBinding chain FIXED (binding assigned; the
  `sd/f.m` UninitializedPropertyAccessException gone). NEW frontier (recorded):
  Koin dependency injection — `org.koin.core.scope.a.c pc=435
  NoBeanDefFoundException: "No definition found for type 'oe.h'"`.
- **clock_3**: the `<clinit>` collections copy FIXED (21 elements land). The
  #783 IAE PERSISTS through a NOW-FULLY-ROOT-CAUSED second path: the universal
  ARG-TRACE shows `g.a`'s kotlin `trimEnd(String, char[])` helper (`h/m.a`)
  receiving **p0 tag=1 I=0 — a typed-zero INT32 where the storage-path String
  belongs** — from `g.b`'s `getExternalFilesDirs`-derived path-array family
  (`S27-W5-ITER-MINT live_n=1` iterator walk). On ART the same call receives
  a real path string. NEXT LAW: the getExternalFilesDirs path-array
  materialization family (a typed-zero/null element where ART answers a
  value).
- **dooz_24**: F947b lands a legitimate 10-element copy on `Lad;` (an
  AbstractList subclass via `Lc0;`) — ART-correct (the old pin `a0fae907` was
  recorded with the copy silently broken). The app now proceeds down its REAL
  path, which currently dies at the kotlinx.coroutines Flow-cancellation
  family (`"Flow was aborted, no more elements needed"` — CancellationException
  handling) → the face evolves `a0fae907` (REAL_APP_CONTENT) → `d602648e`
  (white, the dooz23-family face). DOCUMENTED EVOLUTION (the M49 anothermon10
  precedent: a law that populates real behavior legitimately moves the pin);
  the Flow-cancellation family is the recorded next frontier for dooz_24.
- **dooz_23**: unchanged (MATCH-PIN `d602648e`).

## Verification

- Full 110-member battery: 109 PASS + the pre-existing
  m49_wave4_fragment_pipeline_law_test flake (I3b/T4 — identical on clean
  fe07b3bb; flaky across runs).
- Anchors: 13/14 byte-identical + the documented dooz24 evolution above.
- hashlaw2 7/7, FT-21 present.

Evidence: `evidence/m55/wave_c/` — the RET-CALLER probe stderr (the
frame-by-frame super-chain truncation proof), the ARG-TRACE probes (the
typed-zero decode), the three differential stderrs, the battery/gates logs.
