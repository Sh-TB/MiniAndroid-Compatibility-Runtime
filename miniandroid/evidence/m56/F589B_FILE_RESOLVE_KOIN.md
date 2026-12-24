# M56 — F-C4-589b: the TRUE OpenJDK File resolve law (the #787 retromusic Koin root, CLOSED)

Base: `bcf93c23` (M55 Wave-C HEAD). Retromusic 10.7.0 (`code.name.monkey.retromusic_10703.apk`,
SHA-256 `ef8c6012f821c92f7987f5f2a8165a5ea230fb4a86a599d051430fbdc3057fc7`).
All runs `--width 1080 --height 1920 --frames 16 --max-seconds 25`.

## The root

The retired F-C4-589 law (W10, "absolute child REPLACES the parent") was the
**Windows** FileSystem behavior. UnixFileSystem.resolve — JDK 21 ground
truth, `scripts/FileLaw.java` + the 12-case `fl2.java` matrix, live on this
sandbox's OpenJDK 21.0.13 — **CONCATENATES**: the parent is NEVER dropped.

Live chain (retromusic, the M55-recorded `NoBeanDefFoundException: "No
definition found for type 'oe.h'"` at `org/koin/core/scope/a.c pc=435`):

1. Koin's `oe.h` provider lambda builds `File(cacheDir, "/okhttp-lastfm/")`
   (the okhttp disk-cache dir helper).
2. F-C4-589 answered `/okhttp-lastfm/` — **outside the app sandbox
   namespace** → `mkdirs` DENIED → the lambda honestly returned null.
3. Koin's CHM index `get("oe.h::_root_")` HIT (the definition EXISTED —
   probe `[M56-KOIN-SH] put map=483 key="oe.h::_root_"` at declaration
   time), but the INSTANCE came back null → the misleading
   NoBeanDefFoundException → the `oe.b0` InstanceCreationException cascade
   → 99-uncaught process-death.

The exception was never a DI/registration defect: it was a WRONG RUNTIME
LAW (F-C4-589) masking the correct path.

## The law (JDK-21-verified, the 12-case matrix)

`f589b_resolve(parent, child)` — exact `UnixFileSystem.resolve` + File
normalize semantics:

| parent | child | JDK 21 | law |
|---|---|---|---|
| `""` | `"x"` | `/x` | empty parent resolves `"/" + child` |
| `""` | `"/x"` | `/x` | slash deduped |
| `""` | `""` | `/` | |
| `"/"` | `"x"` / `"/x"` | `/x` | |
| `/cache` | `x` / `/x` | `/cache/x` | CONCAT (never replace) |
| `/cache/` | any | `/cache` + child | dedup + trailing strip |
| P | `""` | P | trailing slash stripped |

The `File(null, child)` arm is UNCHANGED (the dooz_23 law: null parent →
normalize(child) verbatim).

## Differential (retromusic 10.7.0)

| Metric | before (bcf93c23) | after (F-C4-589b) |
|---|---|---|
| `NoBeanDefFoundException` (stderr + crash.log) | 4 + 2 | **0 + 0** |
| Koin `oe.h::_root_` index | put HIT, instance null | put + instance BOTH resolve |
| API calls | 54,743 | 54,743 (identical path count — the fix unblocks the SAME code) |
| Process rc / status | rc=1 PARTIAL | rc=1 PARTIAL (the NEW frontier below) |

Reproduced 3× (after/retromusic_fix 11:0x, verify/retromusic, verify/retromusic_b
on the rebuilt binary) — NoBeanDefFound 0 in all three; face
`b5a7a35d5fe0564b` byte-identical across all three.

## retromusic's NEW recorded frontier (post-589b)

Two families, both live in `run/m56/final/retromusic/crash.log` (99
uncaught, ART process-death law):

1. **The App.onCreate NPE family**: `[EXC-UNWIND] NullPointerException
   unwound Lme/m;.z invoke_pc=0xe depth=3` → `unwound
   Lcode/name/monkey/retromusic/App;.onCreate invoke_pc=0x8a depth=2` — the
   app's OWN Application.onCreate dies inside `me/m.z`.
2. **The media AIOOBE family**: `ArrayIndexOutOfBoundsException` unwinding
   `Landroid/support/v4/media/a;.e` (pcs 0x5b/0x1a8/0x11b, depth 36→34) →
   `Lpe/c;.<clinit> invoke_pc=0x145` → `Loe/u;.c` — the MediaBrowserCompat
   chain (a class-init cascade).

Verdict stays DEFAULT_BACKGROUND_ONLY, `first_missing_stage=APP_PIXELS`.

## Regression impact

- Battery: **110/111** (member #111 `m56_typed_element_law_test` fresh
  16/16; the 110 cached from the 11:07 full fresh run on this tree — the
  f589b empty-parent delta is UNREACHABLE in every member: zero
  `[R347-FILE-CTOR]` rows in all 111 member logs, probe unconditional).
  The 1 fail = the pre-existing m49w4 I3b/T4 flake (proven pre-existing on
  fe07b3bb in M55 Wave A).
- Gates: 14 anchors **identical** to the 11:07 run — 9 MATCH-PIN + the 4
  documented environment drifts (reproduce on PRISTINE bcf93c23,
  drift_recheck) + dooz24's documented M55 evolution. Zero NEW drift.
  hashlaw2 7/7, FT-21 pass, check-source-parity PASS (monolith mirror).
- clock_3/clock_8/retromusic re-run on the FINAL rebuilt binary: results
  byte-identical to the pre-rebuild runs.
