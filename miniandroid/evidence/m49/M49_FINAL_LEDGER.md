# M49 — FINAL EVIDENCE LEDGER

**Mission:** comparative runtime breakthrough — white-screen apps to
REAL_APP_CONTENT via reference-driven execution; generic fixes only.
**Session:** 2026-12-23 (M49) · **Repo:** `Sh-TB/MiniAndroid-Compatibility-Runtime`
**Base:** origin/main `0b104aa8` (the M48 ledger) — verified live before work.
**Outcome:** Waves 1-2: the geometry-mutator family law (F-NEW-938, battery
member #108, 22/22) + the A1-lab rescue-law recovery (F-NEW-934/935
adopted; F937 implemented→A/B-tested→REJECTED; F936 not-needed); 3 new
REAL_APP_CONTENT titles (chess_336, fish.rings_6, fossify.calendar_25).
**Wave 3 (same session): the lifecycle-identity family rescue — 7 generic
laws (F-NEW-939/940/941/942/943/944/945, battery member #109 = 24/24)
and 6 MORE REAL_APP_CONTENT titles (fossify clock/math/notes, dooz_23,
dooz_24 — the #573 anchor pin stable under load —, uhabits); corpus
28/42 → 34/42 REAL, zero regressions; battery 108/108; gates: dooz24
MATCH-PIN a0fae907.**

## The evidence ledger

| Item | Required evidence | Result | Class |
|---|---|---|---|
| Phase 0 recovery | origin/main == local HEAD, clean tree | `0b104aa8` fresh fetch + API; `/home/z/m47repo` wipe cost ZERO (all pushed); fresh `/home/z/m49repo` | OBSERVED |
| Clean build | RC=0 | ~7 min, 2 vCPU, 94 TUs, binary SHA-16 `cbd6f2220d08600e` (final tree) | TESTED |
| Geometry probe (red) | pre-law field census | probe_geo2: 20+ no-op/default arms pinned | OBSERVED |
| F-NEW-938 law | battery member #108 | `m49_geometry_family_law_test` **22/22 PASS** | TESTED |
| Geometry probe (green) | post-law | probe_geo4: every G-line AOSP-correct (incl. Point.equals(int,int)) | TESTED |
| A1 recovery laws | source + app proof | F934 (both dispatchers) + F935 (live p1 chain) ADOPTED; F937 REJECTED by A/B (dooz_24 pin intact without it, regressed with it — evidence/m49/logs/ab_nof937); F936 not-needed (fish.rings via F934) | IMPLEMENTED |
| chess_336 | REAL_APP_CONTENT | face `a1a5c2afcb8f1941`, 0.45% nonbg, 177 colors (the 10.8.0 menu is sparser than the A1's 10.6.0 — honest) | TESTED |
| fish.rings_6 | REAL_APP_CONTENT | face `a341e3ad9092f640`, **5.07% nonbg, 6673 colors, rc=0** (A1 record: WHITE_BLANK) | TESTED |
| fossify.calendar_25 | REAL_APP_CONTENT | face `e3d28ea931391cbe`, 0.11% nonbg, 2 colors — REAL by verdict, visually minimal (frontier below) | TESTED (PARTIAL) |
| Census before/after (Wave 1) | 32-app matrix ×2 | byte-identical except 3 law faces (snake/tetris/netguard); 26/32 REAL both | TESTED |
| Host-pin finding | census pair proof | anothermon10/diceroller1/slot5/tripeaks4 produce the M41-era faces on THIS host even on the CLEAN tree — re-baseline needed (M41 diagnosis applies) | OBSERVED |
| Battery (final tree) | 108/108 | **108/108 PASS, 0 FAIL** (member #108 included) — `logs/battery_final.log` | TESTED |
| Anchors (final tree) | MATCH-PIN census | MATCH-PIN: cpustats26/cpustats31/mancala/notepad/suntimes/ballbreak×2/dooz23/tictactoe5. Host-settled (M41 class, 3× consistent this session): anothermon10 `4b07e628`, diceroller1 `6566d448`, slot5 `2822353`, tripeaks4 `27143fe3`. dooz_24: pin `a0fae907` REAL in isolation 2/2, white under loaded batches (the M41 late-settling race — `logs/gates_final.log`) | TESTED |
| Corpus | SHA-pinned fetches | 42 APKs (10 new); cpuspy_204 quarantined (corrupt ZIP) | TESTED |
| Reference lab | emulator present | NOT present in this sandbox — the CPU Stats reference comparison stays BLOCKED (recorded; API-19 ≠ 4.4.4 rules stand) | BLOCKED |
| Remote publication | push + read-back | `0b104aa8..41363238 main→main`; origin/main == HEAD `41363238`; 6 comments posted + verified read-backs | TESTED |

## Wave-3 evidence (the same session, evidence/m49/wave3/)

| Item | Required evidence | Result | Class |
|---|---|---|---|
| Identity root cause | probe: who poisoned the identity | setarch symbolized retaddr → invoke_handler_runnable:9849 bind (o1068) / :9950 restore (oid=2, NOT 0) — the resolved-vs-raw save bug | OBSERVED |
| F-NEW-940 law | unit law rows I1-I9 | 24/24 battery member #109 (I/W/R/S rows) | TESTED |
| fossify clock A/B | before/after runs | before: NO_ROOT + 6 ISE "Must be called from main thread"; after: rc=0 REAL (0 ISE) | TESTED |
| fossify math | census | DEFAULT/white → REAL face 54fc770c (the saved-state-argument law F-NEW-943) | TESTED |
| fossify notes | census | white (rawQuery null NPE) → REAL face 608cf8ba 8.78% nonbg (the collations law F-NEW-944; 17 strip ISEs remain — the decor-LP frontier) | TESTED |
| dooz_23/24 | census + gates | both REAL face a0fae907 (the true board face; dooz24 MATCH-PIN under the gates load — the M41 late-settling race resolved by the identity laws) | TESTED |
| uhabits | census | DEFAULT_BACKGROUND_ONLY → REAL face 3aa7e391 (0.61% nonbg — REAL by verdict, visually minimal; the M47 frontier falls) | TESTED |
| Corpus census | 42-APK before/after | 28/42 → 34/42 REAL, zero regressions, 36 faces byte-identical | TESTED |
| Battery | 108/108 | all pass on the Wave-3 tree (+ member #109 separately 24/24) | TESTED |
| Gates | anchors | dooz24 MATCH-PIN; 8 more MATCH-PIN; the 4 host-pins on the documented clean-tree host faces; hashlaw2 7/7; FT-21 ok | TESTED |

## The remaining frontier (next entry points)

1. ~~The fossify fragment-host check~~ — RESOLVED by Wave-3 (F-NEW-939/940;
   the fossify family is REAL). Follow-on: the notes ViewPager decor-width
   ISEs (the strip's gravity/isDecor LP semantics) — notes is REAL
   regardless.
2. **The Kotlin reflection bootstrap** — `ReflectionFactoryImpl` CNF kills
   asteroids_revenge + composeStopwatch (and libretorrent's frontier).
3. **The appcompat theme resolution chain** — `PackageManager$NameNotFoundException`
   via androidx.appcompat.app.z (memory_34; netguard's deeper frontier).
4. **Flutter** (blockblast_83): `getFlutterShellArgs` NoSuchMethod + f141 NPE.
5. **#573 dooz ladder / #759-704 layout geometry** — unchanged frontiers.
6. **The 4 host-pins** (anothermon10/diceroller1/slot5/tripeaks4) — the
   Wave-3 gates reproduce the clean-tree host faces exactly (the M41
   host-class finding confirmed twice); re-baselining remains open.
7. **The #775 background-runtime branch** (`agent/background-runtime-
   independent`, 6 verified laws, base 0b104aa8) awaits integration —
   NOT merged this wave (mid-wave merge risk; the branch's laws are
   complementary: AlarmManager delivery/cancel, activity-result,
   ComponentName identity, foreign-receiver sandbox).

## Recovery map for the next session

- Repo: fresh clone at origin/main (this session's exit); working copy
  `/home/z/m49repo` (rootfs — may be wiped; everything durable is pushed).
- Durable archive: `/tmp/my-project` (PolarFS) — corpus 42 APKs, run/m49
  evidence, scripts in `/home/z/my-project/scripts`.
- Token: `/home/z/my-project/.github_token` (never printed/committed).
- The A1-lab technique ledger now lives in this report (§ technique-transfer).

## Wave-3 publication record (verified read-backs)

| Issue | Comment |
|---|---|
| #387 (cross-app loading-screen blockers — the fossify family rescue) | https://github.com/Sh-TB/MiniAndroid-Compatibility-Runtime/issues/387#issuecomment-7996351821 |
| #573 (the dooz render ladder — dooz_23/24 REAL, pin `a0fae907` stable) | https://github.com/Sh-TB/MiniAndroid-Compatibility-Runtime/issues/573#issuecomment-7996352291 |
| #695 (the execution program — corpus 28/42 → 34/42) | https://github.com/Sh-TB/MiniAndroid-Compatibility-Runtime/issues/695#issuecomment-7996352829 |
| #759 (LAYOUT-GEOMETRY — F-NEW-945 the plain-LP family) | https://github.com/Sh-TB/MiniAndroid-Compatibility-Runtime/issues/759#issuecomment-7996353260 |
| #770 (Session 15 — the Wave-3 technique-transfer ledger) | https://github.com/Sh-TB/MiniAndroid-Compatibility-Runtime/issues/770#issuecomment-7996353764 |

All five byte-verified by read-back (marker checks passed; the #387
marker discrepancy was a checker typo — `fossify.clock_10` vs
`fossify clock_10` — the comment itself is complete).
