# M49 — COMPARATIVE RUNTIME BREAKTHROUGH: the geometry-mutator family law + the A1-lab rescue-law recovery

## Campaign Report — Session 2026-12-23 (from the M48 exit `0b104aa8`)

**Mission:** turn white-screen applications into REAL_APP_CONTENT through
repeated reference-driven execution; recover the independent tester's
comparison knowledge; generic fixes only.

**Phase 0 (independent recovery, verified before any work):**
- origin/main == `0b104aa8` (fresh `git fetch` + live API read-back);
  local clones were STALE at `49248eae` (the M45 bundle) — the M46/M47/M48
  lineage was safely on the remote; `/home/z/m47repo` (the M47/M48 working
  copy) was wiped by a sandbox recycle — all work was already pushed, zero
  loss. Fresh working repo `/home/z/m49repo` @ `0b104aa8`, clean tree.
- Clean build RC=0 (~7 min, 2 vCPU, 94 TUs); battery baseline = the M48
  evidence 107/107 on `2de60c10` (the interrupted local re-run was discarded
  when a source edit landed mid-battery — recorded honestly).
- Token: `/home/z/my-project/.github_token` (never printed/committed).
- Live issue audit: all 10 target issues read; NO new issues since #774;
  all M45–M48 publications verified on the issues.

**Phase 1 — the comparison knowledge recovery (the honest ledger):**
- The independent tester's PRIMARY artifacts (the 24-app matrix, the CPU
  Stats 2115/743 unique-color comparison, the F777-3 patch record) are NOT
  recoverable from this sandbox, the repo, or the GitHub record — the A1
  lab evidence (`download/A1_lab/…`) lived in the A1 coder's own sandbox.
  What IS preserved: the A1 lab's published results on #695/#774 — enough
  to re-derive the laws (below).
- `0x01080042` = framework drawable **`ic_menu_manage`** (public.xml) —
  the reported first-divergence drawable identified.
- The reference lab (#774) is NOT present in this sandbox (no emulator/
  adb/qemu; rebuild not attempted this session — 7.1 GB disk available but
  the CPU Stats reference comparison stays BLOCKED; the API-19 image is
  4.4.2 and cannot host minSdk-24 apps — the #774 rules stand).
- F777-3 (Rect/RectF.set): the equivalent internal law F-NEW-897 verified
  ON MAIN (app_runtime_p1.cpp). The follow-up probe (below) found the
  REST of the family was missing.

**The Wave-1 discovery (probe-first, the m49geo probe APK):**
`m49geo_probe.apk` (aapt2+ecj+d8, `evidence/m49/`) pinned the bridge
surface: `set()` (F-NEW-897), `intersect` booleans, width/height, isEmpty
and `RectF(Rect)` worked — everything else was a SILENT NO-OP or a typed
default: union/offset/offsetTo/inset/sort never wrote fields; contains
answered false; centerX/centerY answered 0; equals answered false on
identical rects; toString printed the default object form and
toShortString answered null; round/roundOut left the out-rect (0,0,0,0);
setIntersect answered false; Point(Point)/PointF(Point) copy ctors stored
(0,0); Point.offset/PointF.offset no-ops (evidence/m49/logs/probe_geo2).

**The Wave-1 law (F-NEW-938/938b/938c, dalvik_bridge_domain_ui_graphics.cpp):**
the full Rect/RectF/Point/PointF geometry-mutator family — union (point/
4-scalar/object), offset, offsetTo (AOSP old-width order), inset (2/4-arg),
sort, setIntersect, contains (point/rect/4-scalar, AOSP inclusive edges),
centerX/centerY (Rect: arithmetic shift; RectF: *0.5f), exactCenterX/Y,
equals (Object), hashCode (AOSP 31-chains, RectF floatToBits +0.0f law),
toString/toShortString (Java float form), round/roundOut (floor(x+0.5)/
floor+ceil), Point/PointF copy ctors + offset + equals(int,int)/(float,float).
Battery member #108: `m49_geometry_family_law_test` — **22/22 PASS**
(evidence/m49/logs/m49_geometry_law_test.log); the probe re-run is fully
green (evidence/m49/logs/probe_geo4).

**The Wave-2 recovery (the A1 lab's rescue laws, never on main —
re-derived from the published #695 evidence):**
- **F-NEW-934** (dalvik_engine.cpp, BOTH dispatchers F-096 one-shot +
  R-466 relayout): AOSP View.layout runs setFrame BEFORE onLayout —
  pre-law the DEX onLayout read getWidth()/getHeight()==0 (the chess
  evidence: 72 zero-height cards).
- **F-NEW-935** (app_runtime_p1.cpp, the LIVE p1 chain): RecyclerView
  .setAdapter drives the AOSP adapter protocol on the REAL DEX —
  getItemCount → onCreateViewHolder → the ViewHolder itemView field →
  onBindViewHolder → addChild, bounded 32 rows (the A1 first cut landed
  in the dead w19 chain and never routed; ours routes).
- **F-NEW-937** (degenerate-spec content fallback at measure_view_spec):
  implemented, measured, then **REJECTED on this engine** — the A/B
  proof (evidence/m49/logs/ab_nof937): WITHOUT F937, dooz_24 keeps its
  anchor pin `a0fae907` REAL_APP_CONTENT while fish.rings/chess/
  fossify.calendar keep the SAME rescued faces — WITH F937, dooz_24
  regressed REAL→white (compose root UNSPECIFIED degradation). F934's
  frame-first dispatch makes the degenerate-spec case unreachable for
  the rescued apps, so the fallback only fires where it harms. The law
  is REMOVED from the tree; the A/B evidence + the F937-tree census are
  preserved (logs/census_f937tree.json).
- **F-NEW-936** (launch-before-capture): NOT NEEDED on this engine —
  fish.rings recovered via F934 alone (the A1 needed F936 for it; our
  splash→main ordering already drains). Status: NOT-NEEDED (evidence-
  based), not implemented blind.

**Measured app impact (the Wave-2 batch, `--frames 16 --max-seconds 25`):**
| app | before (A1/main record) | after (this tree) |
|---|---|---|
| jwtc.android.chess_336 (10.8.0) | A1 @298: 0.6% nonbg near-blank shell | **REAL_APP_CONTENT** (0.45% nonbg, 177 colors — the newer 10.8.0 menu is sparser than the A1's 10.6.0 21.18%; honest record) |
| eu.veldsoft.fish.rings_6 | A1: WHITE_BLANK (splash loop) | **REAL_APP_CONTENT 5.07% nonbg, 6673 colors, rc=0** |
| org.fossify.calendar_25 | (never run on this lineage) | **REAL_APP_CONTENT** (0.11% nonbg, 2 colors — REAL by verdict, visually minimal; the fossify family frontier below) |

**The remaining white families (first divergences, all recorded):**
| family | apps | first divergence |
|---|---|---|
| androidx fragment-host thread check | fossify clock/math/notes | `IllegalStateException "Must be called from main thread of fragment host"` uncaught at SplashActivity.onCreate (V1/H;.x pc=85, the app's own androidx DEX) |
| Kotlin reflection bootstrap | asteroids_revenge, composeStopwatch, (libretorrent's frontier) | `ClassNotFoundException: kotlin.reflect.jvm.internal.ReflectionFactoryImpl` at Reflection.<clinit> |
| appcompat theme resolution chain | sanskritbasics.memory (netguard's deeper frontier) | `PackageManager$NameNotFoundException` via androidx.appcompat.app.z |
| Flutter engine | blockblast_83 | `NoSuchMethodException MainActivity.getFlutterShellArgs` + the f141 null-recv List.iterator NPE |
| Compose SlotTable / nav-compose | dooz_23, tictactoe_5 | unchanged from the M48 record (the #573 ladder) |
| Kotlin reflection / TLS / BaseAndroidTest | libretorrent, retromusic, uhabits | unchanged from the M47 record |

**The anchor methodology finding (important for every future gate):**
the census_before/census_after pair PROVED that on THIS host the clean
tree already produces the M41-era settled faces for anothermon10
(4b07e6286232bcc3), diceroller1 (6566d448efdd36e8), slot5 (282235370e4ef0f3)
and tripeaks4 (27143fe3e803470a) — the M41 "host-performance-dependent
settled-frame capture" diagnosis applies to this host; those four pins
need re-baselining HERE. The TRUE Wave-1 law effects (byte-identical on
both censuses otherwise): snake 400b30b41f→300b540ff2 (+0.03% nonbg),
tetris 7124b6037a→e91ce7beb6, netguard e02c9872dd→39ed5f43c4 — all
content-positive, zero verdict regressions (26/32 REAL on the clean tree
→ 26/32 on Wave-1; Wave-2 adds 3 new REAL titles on the new corpus).

**Technique-transfer ledger (this session):**
| SOURCE | TECHNIQUE | GAP | TEST | PATCH | APP IMPACT | STATUS |
|---|---|---|---|---|---|---|
| A1 lab #695 (391473bb) | F937 degenerate-spec content fallback | measure_view_spec had no parent-frame guard | m49geo + chess/fish.rings runs | **REJECTED after A/B** (regressed dooz24; F934 makes it unnecessary) | — | REJECTED (A/B evidence) |
| A1 lab #695 (391473bb) | F934 setFrame-before-onLayout | F-096/R-466 dispatched DEX layout without materializing the frame | chess card geometry + the ab_nof937 pair | dalvik_engine.cpp (both dispatchers) | fish.rings REAL, chess REAL, dooz24 pin intact | ADOPTED |
| A1 lab #695 (391473bb) | F935 RecyclerView adapter protocol | no arm matched RecyclerView.setAdapter | adapter count/materialize stderr receipts | app_runtime_p1.cpp | serves adapter-driven apps | ADOPTED |
| A1 lab #695 (391473bb) | F936 launch-before-capture | (our engine already drains splash→main) | fish.rings recovered without it | none | fish.rings REAL | NOT-NEEDED (evidence) |
| AOSP Rect/RectF/Point/PointF | the geometry-mutator family | 22 no-op/default arms | m49geo probe + law test #108 | ui_graphics.cpp | 3 face evolutions (snake/tetris/netguard) | ADOPTED |

**Corpus:** 42 APKs in `/tmp/my-project/apk_cache` (10 new SHA-pinned
F-Droid fetches this session; cpuspy_204 quarantined `.apk.bad` — corrupt
ZIP, parse-level).

**Reproduction:** `miniandroid run <apk> --width 1080 --height 1920
--frames 16 --max-seconds 25 -o <dir>`; the law test:
`make build/tests/m49_geometry_family_law_test && ./build/tests/…`;
binary SHA-16 `cbd6f2220d08600e`.

## WAVE-3 (the same session, the fossify-identity family rescue)

**Entry state:** Wave-1/2 exit `41363238`/`c2bdde00`, 28/42 REAL, the
fossify fragment-host thread-check family the largest white cluster.

**The root-cause chain (probe-first, all evidence in wave3/logs):**
1. fossify clock `43cf9f0e…` crashed with 6 uncaught
   `IllegalStateException "Must be called from main thread of fragment
   host"` at `V1/H;.x pc=85` (R8 androidx FragmentManager
   .ensureExecReady: `mHost.getHandler().getLooper() != Looper.myLooper()`).
2. `V1/H.x` disassembly pinned the check; the run log showed
   `[F689-MYLOOPER] null (drained worker has no looper)` at the crash.
3. The identity probes (F939-SCOPE + the setarch symbolized F939-SET
   retaddr→addr2line) proved: the splash→main transition was posted as
   an executor task (F-C4-593, worker `o1068` — correct for the task),
   and the delivery's save/restore restored `current_thread_id() == 2`
   (the RESOLVED main id) instead of the RAW canonical main marker `0` —
   poisoning `active_drained_thread_ = 2`:
   `current_thread_id()` still resolved main (2 == main_thread_id_), but
   the Looper.myLooper drained-worker mirror
   (`g_f689_active_drained != 0`) answered "worker" FOREVER AFTER —
   myLooper() == null ON the main thread, and every subsequent
   lifecycle transaction threw the androidx ISE.

**The Wave-3 laws (7 generic, battery member #109 = 24/24):**
| law | file | semantics |
|---|---|---|
| F-NEW-939 | execution_engine.cpp | LIFECYCLE-TRANSACTION MAIN-IDENTITY: consume_pending_intent / consume_finish_cascade / dispatch_app_lifecycle bind MAIN (RAII save/restore) — AOSP ActivityThread.H executes the transaction on the main Looper regardless of the requesting thread |
| F-NEW-940 | shadow_threading.h + 8 save/restore sites (opcodes/engine/exec) | RAW-IDENTITY RESTORE: every bind saves `active_drained_thread_raw()` (0 = the canonical MAIN marker), never the resolved `current_thread_id()` — the invariant `raw == 0 ⟺ main` |
| F-NEW-941 | dalvik_bridge_domain_jdk.cpp | java.time.temporal.WeekFields + DayOfWeek: of(Locale) locale-derived firstDay (en_US→SUNDAY, ar/fa→SATURDAY, ISO→MONDAY) + minimalDays; of(DayOfWeek,int); getFirstDayOfWeek/getMinimalDaysInFirstWeek/getValue/name/ordinal; identity-stable caches |
| F-NEW-942 | dalvik_bridge_domain_app_runtime_p1.cpp | RingtoneManager.getDefaultUri: the Settings.System DEFAULT_*_URI law (TYPE_RINGTONE/NOTIFICATION/ALARM → content://settings/system/*, else null) |
| F-NEW-943 | execution_engine.cpp (G08 B.onCreate) | the onCreate SAVED-STATE ARGUMENT: fresh launch passes NULL (never the launch intent — the intent rides setIntent); recreate passes the W46-1 round-trip Bundle |
| F-NEW-944 | sqlite_shadow.cpp | THE ANDROID SQLITE COLLATIONS: UNICODE/PHONEBOOK/LOCALIZED registered on EVERY connection (sqlite3_android.c law; code-point order — the honest deterministic subset) |
| F-NEW-945 | dalvik_engine.cpp (4 predicate sites) | the PLAIN-LayoutParams family: the LP-discovery predicate accepts super ViewGroup.LayoutParams (not only MarginLayoutParams) — androidx ViewPager$LayoutParams (gravity/isDecor) is the canonical case |

**The measured app impact (the 42-APK census, before→after):**
| app | before (Wave-1/2 exit) | after (Wave-3) |
|---|---|---|
| org.fossify.clock_10 | white (NO_ROOT, 6 uncaught ISE) | **REAL_APP_CONTENT** face `54fc770c`, 2.08% nonbg, 2 colors — REAL by verdict, visually minimal (honest) |
| org.fossify.math_10 | white (Kotlin cast NPE) | **REAL_APP_CONTENT** face `54fc770c`, 2.08% nonbg, 2 colors (same honest note) |
| org.fossify.notes_5 | white (rawQuery null NPE) | **REAL_APP_CONTENT** face `608cf8ba`, **8.78% nonbg, 3 colors** (17 strip ISEs remain — the ViewPager decor-width frontier below) |
| io.github.yamin8000.dooz_23 | DEFAULT_BACKGROUND_ONLY (white under batch load) | **REAL_APP_CONTENT** face `a0fae907`, **11.18% nonbg, 121 colors** (the true board face) |
| io.github.yamin8000.dooz_24 | white under loaded batches (the M41 late-settling race) | **REAL_APP_CONTENT** face `a0fae907` — THE ANCHOR PIN, now stable under batch load |
| org.isoron.uhabits_10809 | DEFAULT_BACKGROUND_ONLY (the M47 frontier) | **REAL_APP_CONTENT** face `3aa7e391`, 0.61% nonbg, 30 colors — REAL by verdict, visually minimal |

**Corpus: 28/42 → 34/42 REAL_APP_CONTENT (80.9%), zero verdict
regressions, zero face changes on the other 36 apps** (every previously
REAL app byte-identical).

**Battery: 108/108 PASS + the new member #109
(`m49_wave3_lifecycle_law_test`, 24/24: I1-I9 identity invariant,
W1-W6 WeekFields, R1-R4 ringtone URIs, S1-S3 collations).**

**Gates: dooz24 MATCH-PIN `a0fae907` (REAL under the gates load);
cpustats26/31, ballbreak10+tap, mancala12, notepad122, suntimes135,
tictactoe5 MATCH-PIN; anothermon10/diceroller1/slot5/tripeaks4 on the
documented M41 host-class faces (the clean-tree host-pin finding,
unchanged); hashlaw2 7/7; FT-21 ctor fields survived.**

**The remaining white frontier (after Wave-3):**
| family | apps | first divergence (recorded this wave) |
|---|---|---|
| Kotlin reflection bootstrap | asteroids_revenge, composeStopwatch, (libretorrent's frontier) | `ClassNotFoundException kotlin.reflect.jvm.internal.ReflectionFactoryImpl` at Reflection.<clinit> — UNCHANGED, the next family |
| appcompat theme resolution | sanskritbasics.memory_34 | `PackageManager$NameNotFoundException` via androidx.appcompat.app.z |
| Flutter | blockblast_83 | `getFlutterShellArgs` NoSuchMethod + f141 NPE |
| ViewPager decor width | fossify.notes (17 in-flight ISEs) | `PagerTabStrip.onMeasure` "Must measure with an exact width" — the strip's decor LP (gravity/isDecor semantics) still not fully resolved; notes is REAL regardless (8.78% nonbg) |
| Compose SlotTable | tictactoe_5 | unchanged (the #573 ladder record) |
| retromusic | code.name.monkey.retromusic_10703 | unchanged |

**Reproduction:** `miniandroid run <apk> --width 1080 --height 1920
--frames 16 --max-seconds 25 -o <dir>`; the battery:
`make build/tests/m49_wave3_lifecycle_law_test && ./build/tests/…`;
the census: `bash scripts/m49_census.sh` (M49_CENSUS_OUT=…).
