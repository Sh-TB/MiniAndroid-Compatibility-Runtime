# M57 Wave 1 — F-NEW-957 (the copy-ctor toArray law) + F-NEW-958 (the vsync-tick halt gate): dooz_23 AND dooz_24 RECOVERED to REAL_APP_CONTENT (the #573 anchor pin `a0fae907` restored); F-NEW-959 (the ringtone-title laws): clock_3's #783 alarm-alert NPE family closed, rc 1→0

Base: `b1c52b2a` (the M56 frontier-2 handoff). Binary SHA-16 `6cd7475fc7245b81`
(after F-957+F-958; F-959 verified on the same tree). All runs
`--width 1080 --height 1920 --frames 16 --max-seconds 25` (the #787 harness law).

## The recovery chain (both dooz apps, one shared root each layer)

The M56 handoff recorded dooz_24's terminal as the "kotlinx Flow-cancellation
family" (`"Flow was aborted, no more elements needed"`, `a7.m pc=32` /
`se1.m pc=24`, handler NOT_FOUND). The M57 re-derivation showed the AbortFlow
unwinds are properly handled end-to-end (the exact-type handler at `Llo;.B
pc=0x51` catches them — kotlinx's own collector protocol); the recorded
terminal NPE had TWO deeper engine roots:

### 1. F-NEW-957 — the copy-ctor TOARRAY law (`dalvik_bridge_domain_jdk.cpp`)

- **Live defect**: `cx0.r pc=0x14` — `iget Lvw0;->f` on a null receiver
  (the current NavBackStackEntry). The producer: `jk.Q(list)` = kotlin
  `last()` = `list.get(size-1)` answered **null** on a NON-empty list.
- **Root**: the F-NEW-947 copy-ctor arm materialized the APP-defined source's
  backing-array field — dooz's back stack is kotlin `ArrayDeque` (obfuscated
  `Lad; extends Lc0; extends AbstractList implements List` — a CIRCULAR
  buffer: head `e`, tail `g`, capacity `f.length`). The arm copied the raw
  array's full **CAPACITY (10)** as the element count → the receiver carried
  phantom tail-nulls → `get(9)` = null → the NPE. (The M55 Wave-C note
  calling `Lad;` "an AppInfo-style data holder, not a List" was a class
  misidentification — `Lad;` IS a List; the F947c guard correctly passes it.)
- **LAW (AOSP)**: `new ArrayList(Collection c)` copies `c.toArray()` — for a
  DEX-defined collection the toArray() that answers is the APP'S OWN OVERRIDE
  (ArrayDeque's toArray builds the live head→tail window, size = the deque's
  own count). When the copy-ctor source (or a DEX ancestor) declares
  `toArray()[Ljava/lang/Object;`, RUN IT (receiver-preserving recursive
  invoke) and copy the RESULT array. Fall through to the raw field-scan only
  when no DEX toArray exists.
- **Live after**: `[F957-TOARRAY] src=o4105(Lad;) toArray -> o4650 n=2` —
  the app's own toArray answered the LIVE 2 entries (not the phantom 10);
  the `cx0.r` NPE is GONE; the chain advanced into the composition.

### 2. F-NEW-958 — the vsync-tick halt gate (`dalvik_interpreter.cpp` + the #770 monolith mirror)

- **Live defect (the NEW terminal after F-957)**: `Lpv0;.b pc=4` —
  `iget Lpv0;->a` on a null receiver, inside the composition's SlotTable
  reader, during the frame pump. The M57 RECV-WATCH instruction-boundary probe
  pinned the EXACT flip: the frame's `return v9` opcode at pc=0x37 executed
  (v9 = the receiver — legal: R8 clobbers `this` with the move-result scratch
  AFTER its last use), then the **vsync keepalive tick fired in the SAME
  instruction epilogue**, the tick's nested pump
  (`pump_compose_frames → try_recursive_invoke`) **CLEARed `halted_` at its
  F-084 tail**, and the interpreter loop's `while (!halted_ …)` re-check saw a
  LIVE frame — execution fell PAST the return into the R8 dead-code path
  (`0x38..0x3c → goto 0x4`) and re-ran the loop-body iget on the clobbered
  v9 (INT32-0) → the fabricated NPE → the whole 59-frame recomposition chain
  unwound → DEFAULT_BACKGROUND_ONLY.
- **PROOF**: `MINIANDROID_VSYNC_KEEPALIVE=0` on the pre-fix binary → the NPE
  disappears and dooz_24 renders REAL_APP_CONTENT (the isolation A/B).
- **LAW (ART)**: a return completes its frame ATOMICALLY — nothing may run
  between the halt and the loop exit. The tick is now gated on
  `!halted_ && !soft_stopped_no_return_` (the accumulator keeps counting, so
  the 256K cadence is unchanged; the pump fires at the next live boundary).

### Differential (dooz_23 + dooz_24 — 3 cold runs each, byte-identical)

| Metric | before (`b1c52b2a`) | after (F-957 + F-958) |
|---|---|---|
| dooz_24 verdict | DEFAULT_BACKGROUND_ONLY | **REAL_APP_CONTENT** |
| dooz_24 face | `d602648e8e401895` (the white evolution) | **`a0fae9072313e2d1` (the #573 anchor pin RESTORED)** |
| dooz_24 pixels | 1 color, 0% nonbg | **121 colors, 11.18% nonbg** (== the M49 Wave-3 census record — the true board face) |
| dooz_23 verdict | DEFAULT_BACKGROUND_ONLY (pin `d602648e` — the white face) | **REAL_APP_CONTENT, face `a0fae9072313e2d1`** |
| `cx0.r` NPE / `pv0.b` NPE | 1 uncaught each | **0 / 0** |
| Process (dooz_24) | rc=1 | **report: SUCCESS (process-level); §D checklist PROVEN incl. real app pixels** |

The gates script's dooz23 pin (`d602648e`) is STALE — it recorded the white
face; the current-main true face is `a0fae907` (the same face as dooz_24 —
the two versions of the same game). Re-baseline candidate, exactly the M55
scope-freeze instruction ("supersede older S168 pins where the current main
face has legitimately evolved").

### Interaction (L5 evidence, first Dooz datum)

`--tap 540,960@6`: the touch was DISPATCHED and CONSUMED by the Compose host
(`[UI-EVENT] TOUCH action=0/1 view=Lt4; consumed=true`); the post-tap run
draws real "New game" content (`[F-NEW-297] Layout.draw text="New game"`).
The post-tap recomposition does not settle within the budget (the F084
wall-clock halt fires; the rebate chain extends past 120s) — the
**recomposition-loop family is the recorded NEXT Dooz frontier** (honest
record: input reception + state change PROVEN; settled post-tap frame NOT
proven).

## 3. F-NEW-959 — the ringtone-title laws (`dalvik_bridge_domain_app_runtime_p1.cpp`)

- **Live defect (clock_3, the recorded #783 post-F-953 frontier)**:
  `RingtoneManager.getRingtone` had NO bridge arm → S186I NULL → the app's
  own `ringtone.getTitle(context)` at `c/b.f pc=0xd` → the f141 NPE
  ("'Landroid/media/Ringtone;.getTitle' on a null object reference") —
  1 uncaught (the alarm-alert family).
- **LAW (AOSP)**: `getRingtone(Context, Uri)` NEVER null (a Ringtone bound to
  the uri); `Ringtone.getTitle(Context)` answers a NON-NULL display title —
  the uri's last path segment (the settings-default display fallback;
  "alarm_alert" for the default alarm). Corpus demand: 4 apps (clock_3,
  clock_8, suntimes ×10 sites) + getTitle in 2.
- **Differential (clock_3)**: NPE 1→**0**; **rc 1→0 SUCCESS**; face
  `c77b1d5630a99384` IDENTICAL (pin-neutral); `[F959-RINGTONE]` fires 4×.
- **Regression (the family)**: clock_8 face `c77b1d56` rc=0 ✓ unchanged;
  fossify.clock_10 face `54fc770c` ✓ unchanged; suntimes135 face
  `efaa38717b0808ae` ✓ MATCH-PIN (0 fires — its sites are on other screens).

## retromusic (#787) — the media-AIOOBE frontier REFINED (root-caused to the okio/Wire decode, not closed)

The current uncaught census (32 EXC-UNCAUGHT-TOP): the dominant family is 3×
`ArrayIndexOutOfBoundsException` unwinding `Landroid/support/v4/media/a;.e`
— the AIOOBE is `Lokio/ByteString;.i pc=2` (`getByte(index)` =
`data[index]`) reading **index=2 on a length-2 ByteString** from the
`sparse-switch List<ByteString>` protocol codec (a Wire/okio-style parse —
`a.e` reads `ArrayList.get(i)` items cast to ByteString, `.d()` size, `.i()`
byte reads). The ByteString under-length points at the okio buffer/parse
chain (the producer), NOT at media/a itself. Koin `InstanceCreationException`
rows are the CAUGHT lazy singletons (non-blocking, unchanged). NEW recorded
frontiers visible now that MusicService runs: NPEs in
`MusicService.onCreate/h/G/E/A` and an ISE at `m5/j;.onCreate` +
`NavHostFragment.onAttach`. Next probe:
`MINIANDROID_METHOD_TRACE=Lokio/Buffer;` + the ByteString producer walk.

## Regression

- **Gates (14 anchors + hashlaw2 + FT-21)**: dooz24 MATCH-PIN restored
  (`a0fae907`), dooz23 evolved to the true face, ALL 12 other anchors
  byte-identical to the M56 gates run (the same 4 environment drifts with the
  same faces — zero new drift). hashlaw2 7/7, FT-21 ✓.
- **Battery (fresh, no cache)**: run/m57/battery — see the session ledger for
  the final count (the m49w4 flake is the known pre-existing one).
- F-959 unreachability in battery members: zero `Ringtone`/`F959` rows in any
  member log (the grep receipt is in the session ledger).

## Reproduction

```
./miniandroid/build/miniandroid run apk_cache/io.github.yamin8000.dooz_24.apk --width 1080 --height 1920 --frames 16 --max-seconds 25
./miniandroid/build/miniandroid run apk_corpus/com.simplemobiletools.clock_3.apk --width 1080 --height 1920 --frames 16 --max-seconds 25
```
Evidence: `run/m57/f958/` (the dooz 3-run differentials), `run/m57/f959/`
(the clock family), `run/m57/gates_f958.log`, `run/m57/battery/`.
