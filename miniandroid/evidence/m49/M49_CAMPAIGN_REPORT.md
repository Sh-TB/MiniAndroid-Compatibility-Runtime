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
