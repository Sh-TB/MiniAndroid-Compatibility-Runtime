# S18m — Phase-5 real-application/game stress tests (2026-12-10, wave-3 binary)

Binary: `build/miniandroid` @ `e8cd615b` (SHA-256
`ce742ab6677adf4d8469d6a617a75972f21df27f656eebfec88ad066d86cd948`).
Methodology: the pinned 4-APK matrix's — `run -o <out> --dump-view-tree
--max-seconds N` (+ `MINIANDROID_EXEC_TRACE=1`), rc + exception-trace
signature + view tree + screenshot, artifacts in `stress5/`. Candidates
chosen from the EXISTING queue issues (the no-duplicate law), two of them
NOT known-working (Loop, Markor, SPD are first runs on this runtime).

## A. Loop Habit Tracker 1.8.9 (#674) — first run, PARTIAL

- APK: `loop-1.8.9-release.apk` SHA-256
  `32abcbda3bdde040f2ea935130f77b2920bc317182e54a6dc87b45b575a395aa`
  (the XML-era tag per the issue).
- rc=1, **24 events** (10 ATHROW + 8 PROPAGATE + 6 SYNTH_DEFERRED).
- Dominant chain: `Timestamp.<init> pc=46 IAE` ×4 →
  `HabitCardListCache$RefreshTask.doInBackground pc=40/144 IAE` ×4
  (the background list refresh dies on the timestamp model) →
  `ListHabitsActivity.onCreate pc=108 NPE` ×2; plus
  `Repository.getFieldColumnPairs` / `SQLiteHabitList.getFiltered` /
  `ReminderScheduler.scheduleAll` NPEs (the Room/SQLite family), the
  benign `HabitsApplication.isTestMode` CNFE (reflection on a test
  class), `ViewUtils.makeOptionalFitsSystemWindows` NoSuchMethod, and a
  `HintView.dismiss` NPE.
- Subsystems exercised: java.time-style timestamp math, Room/SQLite,
  background tasks, reminders, RecyclerView-era list UI.

## B. Markor v2026.10.0 (#655) — first run, PARTIAL

- APK: `net.gsantner.markor-v164-2026.10.0-flavorDefault-release.apk`
  SHA-256 `c105bf5cc9530f7486b984323a185c17086b459a56ec936a5990ceb8da3d8440`.
- rc=1, **14 events**.
- Dominant chain: `NavigationBarView.setItemBackground pc=2 NPE` ×2 +
  `NavigationBarMenuView.createDefaultColorStateList pc=51 NPE`
  (the Material Components bottom-nav family) → `MainActivity.onCreate
  pc=28/109 NPE` + `SectionsPagerAdapter.<init> pc=30 AIOOBE` (pager
  count) + a Kotlin `Regex` synthetic IAE; the
  `AppLocalesMetadataHolderService.getServiceInfo`
  PackageManager$NameNotFoundException is the app's own locale lookup
  (recorded benign).
- Subsystems exercised: Material Design Components, ViewPager/adapter
  count math, file-browser UI, Kotlin stdlib regexes.

## C. Shattered Pixel Dungeon v4.0.3 (#671) — first run, PARTIAL

- APK: `ShatteredPD-v4.0.3-Android.apk` SHA-256
  `acfdc61aabd69ce02d75b21c5b07eb1519f6a001f1c65b13e876e6ce5ac2961d`
  (30.5 MB, libGDX).
- rc=1, **6 events** — the launcher chain:
  `AndroidLauncher.onCreate pc=96/283/287 NPE` + `g0.e pc=0 NPE` +
  `j0.<init> pc=72 NPE` (obfuscated libGDX application lifecycle) +
  `p.onResume pc=38 NPE`.
- Subsystems exercised: the libGDX AndroidApplication lifecycle
  (initialize/graphics/audio threads) at real scale — the same engine
  family the runtime knows from tictactoe_3, at 10× the surface.

## D. Minos (Tetris, #617) — regression re-run, ZERO DRIFT + refined root

- APK: `de.tcrass.minos_10004.apk` SHA-256
  `af76923388c4ee3a265f66ea1fdab80092ed72400123d7e23f38a886281228a0`
  (in-repo `download/batch614_624_evidence/`).
- rc=1, **2 events** — signature IDENTICAL to the batch617 baseline
  (same class/method/pc: `MazeFactory.createMaze pc=33` IAE
  "bound must be positive" → PROPAGATE; view tree 2 nodes, no text —
  baseline parity confirmed).
- **Refined root cause** (new this run, from the live log): the maze
  cell list arrives EMPTY because
  `[S27-W5-COPY-FALLTHROUGH] recv=o57 src=o56(Ljava/util/ArrayList;) —
  source is NOT model-backed; the receiver stays EMPTY` — the ArrayList
  copy-constructor falls through when the SOURCE list is not the
  `__al_n__`-model shape, so `List.size()` answers 0 and
  `Random.nextInt(0)` throws. The fix family: the S27-W5 copy law must
  handle not-model-backed sources (copy from ANY backing convention or
  the DEX-visible elements) — a bounded, generic queue item.

## Summary

| Candidate | Issue | rc | events | first run? | dominant family |
|---|---|---|---|---|---|
| Loop Habit Tracker | #674 | 1 | 24 | yes | timestamps + Room/SQLite + background refresh |
| Markor | #655 | 1 | 14 | yes | Material NavigationBar + pager |
| Shattered Pixel Dungeon | #671 | 1 | 6 | yes | libGDX launcher lifecycle |
| Minos Tetris | #617 | 1 | 2 | no (regression) | ArrayList copy-ctor fallthrough (refined) |

All four produce bounded, diagnosable signatures — each is a viable
next-wave mission with a clear first domino. No runtime changes were made
in this phase (evidence-only), per the one-wave-at-a-time discipline.
