# M49 — FINAL EVIDENCE LEDGER

**Mission:** comparative runtime breakthrough — white-screen apps to
REAL_APP_CONTENT via reference-driven execution; generic fixes only.
**Session:** 2026-12-23 (M49) · **Repo:** `Sh-TB/MiniAndroid-Compatibility-Runtime`
**Base:** origin/main `0b104aa8` (the M48 ledger) — verified live before work.
**Outcome:** the geometry-mutator family law (F-NEW-938, battery member #108,
22/22) + the A1-lab rescue-law recovery (F-NEW-934/935 adopted; F937
implemented→A/B-tested→REJECTED; F936 not-needed); 3 new REAL_APP_CONTENT
titles (chess_336, fish.rings_6, fossify.calendar_25); the white-family
first-divergence table recorded; the dooz_24 anchor pin intact.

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

## The remaining frontier (next entry points)

1. **The fossify fragment-host check** — `IllegalStateException "Must be
   called from main thread of fragment host"` (V1/H;.x pc=85, the app's own
   androidx DEX) uncaught at SplashActivity.onCreate. Decompile V1/H to find
   the state our engine answers wrong (thread/Looper or host identity).
2. **The Kotlin reflection bootstrap** — `ReflectionFactoryImpl` CNF kills
   asteroids_revenge + composeStopwatch (and libretorrent's frontier).
3. **The appcompat theme resolution chain** — `PackageManager$NameNotFoundException`
   via androidx.appcompat.app.z (memory_34; netguard's deeper frontier).
4. **Flutter** (blockblast_83): `getFlutterShellArgs` NoSuchMethod + f141 NPE.
5. **#573 dooz ladder / #759-704 layout geometry** — unchanged frontiers.
6. **The 4 host-pins** (anothermon10/diceroller1/slot5/tripeaks4) need
   re-baselining on THIS host class before the next MATCH-PIN gate.

## Recovery map for the next session

- Repo: fresh clone at origin/main (this session's exit); working copy
  `/home/z/m49repo` (rootfs — may be wiped; everything durable is pushed).
- Durable archive: `/tmp/my-project` (PolarFS) — corpus 42 APKs, run/m49
  evidence, scripts in `/home/z/my-project/scripts`.
- Token: `/home/z/my-project/.github_token` (never printed/committed).
- The A1-lab technique ledger now lives in this report (§ technique-transfer).
