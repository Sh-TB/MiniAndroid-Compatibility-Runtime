# M41 — CROSS-CODER KNOWLEDGE INTEGRATION, ANDROID RUNTIME BREAKTHROUGH & REAL-APP RENDERING CAMPAIGN
## Campaign Report — Session 2026-12-20 (continuation at `f8869f6e`)

**Campaign charter:** integrate all coder/GitHub/external knowledge into
measurable real-app improvements; break the tictactoe-5/dooz23 frontiers with
architectural laws; full regression discipline.

---

## 1 — Phase 0: Independent Recovery and Verification (ALL GATES GREEN)

| Gate | Result |
|---|---|
| Repository | Fresh clone from `Sh-TB/MiniAndroid-Compatibility-Runtime` (the sandbox recycle wiped the local tree — the empty `MiniAndroid-Compatibility-Runtime/` directory was re-populated from origin) |
| HEAD == origin/main | `f8869f6e` (the reported M40 release) — **VERIFIED on origin/main**, clean tree, no uncommitted coder work (all remote branches are Nov-era historical experiments, fully superseded by main's 1630 commits; the merged-in coder-06/mc15/Sh-TB contributions verified present) |
| M40 five-law tree | `64ee5a89` present on origin/main; the five laws verified in source (ACTIVE `dalvik_engine_core.cpp` + dormant `dalvik_engine.cpp` mirrors) |
| Rebuild | `make -j2 build/miniandroid` RC=0, 117,065,776 B (byte-size identical to the preserved `run/m40/miniandroid_m40_post` binary) |
| APK corpus | 16 APKs recovered in `apk_cache` (identities unchanged); `hashlaw2_probe.apk` + `frag_tx_probe.apk` recovered from `run/m40/` + `tmp/m40_probebuild/` |
| **battery-seq** | **103/103 PASS** (s13 76 + the 35-test M40-list delta batch — reconstructed from `battery_seq_m40fix.log`; the surviving `s13_battery.sh` was a 76-test snapshot) |
| **source parity** | **PARITY-OK 92 core sources** |
| **hashlaw2 probe** | **7/7 PASS** — `PARITY-3WAY` at the avalanche value `-1129529663` |
| **canonical anchors** | **10/13 MATCH-PIN** + 3 PRE-EXISTING mismatches (below) |
| **FT-21** | **PASS** (`ctor fields survived: list=true who=xmlprobe-ctor`, rc=0) |
| GitHub issues | All 10 target issues verified live (#599/87c, #387/18c, #770/73c, #771 closed, #373/20c, #573/53c, #582/61c, #557/41c, #597/135c, #759/16c) |

### The 3 pre-existing anchor mismatches (NOT an M41 regression — environment delta)

`anothermon10` `e66aa634` (expect `403c3e97`), `slot5` `2822353` (expect
`3dcfb5ed`), `tripeaks4` `27143f` (expect `5811e7a4`). **These three reproduce
byte-identically on the CLEAN `f8869f6e` rebuild BEFORE any M41 change** (the
Phase 0 first matrix ran at 04:20 on the untouched tree — same three faces),
and remain byte-identical after every M41 law. The mismatch faces are exactly
the M14-era pins mc15 recorded (commit `8cf552ee`: anothermonitor
`e66aa63422752170`, slot `282235370e4ef0f3`) — this host renders an EARLIER
settled frame than the wave-2/M40 session host for these three
late-settling-dynamic-content apps. All three are deterministic on this host.
**Diagnosis: a host-performance-dependent settled-frame capture (the
`--frames 16 --max-seconds 25` protocol is wall-clock sensitive for apps whose
content settles late); the wave-2 pins need either re-baselining on this host
or a determinism fix in the settled-frame upgrade law (F-NEW-899 family).**
Scoped as the follow-up lane; ZERO relation to M41 changes.

### Lost-work recovery finding (Phase 1)

The M40 external-learning session (local commit `fac316e3`, push-blocked at
the time) is **NOT on origin/main** — its evidence directory
(`miniandroid/evidence/m40_external_learning/`) and the M40-T1/T2a/b/c
transfers (System.setProperty authority, AtomicBoolean family, ReferenceQueue
no-GC law, DataInputStream typed reads) were lost with the recycled sandbox.
The #770 receipt (comment 7871654414) preserves the full technique matrix
summary (12 projects, 116 technique rows) and the transfer specs — the
re-derivation of M40-T1 is the top Phase 2 lane for the next session (the
suntimes error-reduction path: `setProperty` answers the PREVIOUS value and
writes an engine overlay; ONE `system_property_lookup` authority).

---

## 2 — The TicTacToe5 Frontier: SEVEN LAYERS DECODED AND CLOSED (F-M41-911 family)

Starting point (M40 report): "the NavHost composable's graph-building
coroutines are born into a cancelling Job — the coroutine-cancellation
frontier". **M41 disproved that framing entirely**: the coroutine
cancellation was a CONSEQUENCE, not the defect. The true chain, layer by
layer, each machine-proven from the run logs and fixed with a structural law:

| # | Law | The defect (first causal failure) | Fix |
|---|---|---|---|
| **F-M41-911** | **Xml.asAttributeSet — the identity law** | `NavInflater.inflate` (`Lc2/A;.b` pc=0x4a) called `Xml.asAttributeSet(parser)` then `Intrinsics.checkNotNullParameter(attrs, "attrs")` — the call had NO dispatch handler (silent stub → null) → NPE "attrs must not be null" → wrapped `RuntimeException("Exception inflating null line 0")` → **MainActivity.onCreate died at the APP BOUNDARY at the NavInflater call** (invoke_pc=219 units = the `Lc2/A;.b` site) → the nav graph NEVER inflated → every downstream coroutine (launched with a null captured NavGraph) died at `NavGraph.setStartDestination` (`Lc2/x;.i` f141-null-recv) → the "r is cancelling" JobCancellationException storm was the CANCELLATION OF THE FAILED CHAIN. | AOSP law (verified against frameworks/base): `asAttributeSet(parser)` returns the parser itself when it implements AttributeSet — and this runtime's F-CSW-3 convention IS "the parser object is the AttributeSet". Identity return; the null-parser case keeps AOSP's late-failure contract. |
| **F-M41-911a** | **The parser-AttributeSet surface** | The whole corpus calls 15 parser/AttributeSet methods that had no handlers: `getDepth` (134 calls corpus-wide — NavInflater's parse loop depends on it for termination), `getPositionDescription` (90), `getAttributeCount/Name/BooleanValue/IntValue` (the view-inflation family: FragmentContainerView.getClassAttribute, RecyclerView, Chip, appcompat theme readers), `getLineNumber` (21), plus the typed conversions. | Implemented per AOSP `XmlPullAttributes` + `XmlUtils` (verified against android-14.0.0_r1 AND main): `convertValueToBoolean` ("1"/"true"/"TRUE"→true, any other non-empty→false, empty→def), `convertValueToInt` (Integer.decode semantics: sign/0x hex/octal/# hex; **NFE propagates — AOSP has no catch**), the float variant (NFE propagates), name-resource = 0 (the XmlPullAttributes law), id/class attribute reads. Depth bookkeeping added to `xml_pull_advance` (++ on START_TAG, -- on END_TAG, self-closing net zero). |
| **F-M41-911b** | **Resources.obtainAttributes — the unstyled TypedArray producer** | With attrs non-null, the parse advanced to `NavDestination` inflation (`Lc2/v;.f → Lc2/x;.f`) and called `context.resources.obtainAttributes(set, R.styleable.Navigator)` — NO producer dispatched for the Resources-typed receiver → null TypedArray → NPE "context.resources.obtain…s, R.styleable.Navigator) must not be null" → "Exception inflating null line 3". | AOSP `Resources.obtainAttributes(AttributeSet, int[])`: every slot reads the XML stage ONLY (no theme/defStyle chain). The records resolve through the AttributeSetStore by the parser object id (the F-CSW-3 + 911 identity chain). String-typed slots stored in a new `array_string[i]` side-channel. |
| **F-M41-911c** | **TypedArray.getString — the string slot law** | The reader family (F-093b) had no getString — the destination's deep-link/label reads would have answered nothing. | `getString(index)`: the `array_string[i]` slot when present, else NULL (AOSP contract). |
| **F-M41-911d** | **Resources.getResourceName** | `LU1/B;.a`-family (`La4/c;.B`) reads `context.resources.getResourceName(resid)` — missing from the C9-24b family → null → NPE "try { co….toString() } must not be null" → "Exception inflating null line 3" (deeper site). | Added to the C9-24b family: `package:type/name` from the SAME ARSC resolution the split accessors use (AOSP Resources.getResourceName). |
| **F-M41-911e** | **Every FM's mHost injection** | The graph finally inflated (NavDestination LinkedHashMap build chains live) and the nav start-destination instantiation ran — `FragmentFactory.instantiate` (`LU1/B;.a`) reads `FM.mHost.mActivity` → NPE "read LU1/u;.f on null": the child FM (created by the FRAGMENT CTOR — androidx `mChildFragmentManager = new FragmentManagerImpl()` — its attachController chain `LU1/P;.c → LU1/K;.b` NEVER runs under the engine's drain) had no host. AOSP: FragmentStateManager.attach sets `fragment.mHost = fragment.mFragmentManager.getHost()`. | Law: write the host holder into EVERY initialized FM-class instance whose mHost is absent (AOSP: all FMs of one activity share one FragmentHostCallback). The FM's mHost FIELD = its unique instance field typed as the host holder class. The FMs that got the synthetic host are tracked (the activity FM's DEX-established host/shape wins). |
| **F-M41-911f** | **The attachController contract's container + parent slots** | Next layer: `LU1/K;.C` invoked `FragmentContainer.onFindView` on null — the child FM's `mContainer` (.w) and `mParent` (.x) were also unset. | Container/parent fields extracted STRUCTURALLY from the attachController-shaped method's bytecode (the method whose prologue writes the host field; its next two iput-objects name container and parent). Child FMs inherit the parent FM's container (a superset search of the same tree); the parent slot gets the fragment. Applies ONLY to synthetic-host FMs (the activity FM correctly has no parent). |
| **F-M41-911g** | **The FragmentFactory family law** | Next layer: `FragmentNavigator.navigate` (`Le2/f;.m`) invoked `.instantiate` on a null factory — `FM.getFragmentFactory` (`LU1/K;.D`) walks the parent chain and falls through to the FM's factory slot, which was null on BOTH the activity FM and the child FM. | Structural identification: the FACTORY CLASS = the DEX class declaring the R8-stable const-string "make sure class name exists" (FragmentFactory.instantiate's error message) AND carrying an FM-typed instance field; the factory field on the FM = its field of that class; the instance = the earliest initialized heap instance (the DEX-constructed one); written into every synthetic-host FM. |

### TicTacToe5 status after the seven laws

- **Zero uncaught exceptions** (was: the APP-BOUNDARY RuntimeException death,
  then four further NPE families layer by layer).
- **The app's REAL layout inflates**: FitWindowsLinearLayout →
  ContentFrameLayout → **ConstraintLayout (the app's content view, painting
  the app theme background 0xff202230)** → **FragmentContainerView** — the
  M40-era face `d55056a8` was the appcompat chrome; the tree now reaches the
  app's own fragment host.
- **The nav graph inflates, the start destination instantiates through the
  real FragmentFactory**, and the fragment transaction machinery executes.
- **The remaining frontier (precise)**: the FragmentContainerView still has
  `children=0` — the start-destination fragment's VIEW never inflates into
  the container (the fragment transaction's view-creation drain). The next
  experiment: trace `LU1/K;.x`/`.C`'s special-effects/view-creation path
  after `FragmentNavigator.navigate` returns — the container's onFindView
  (`Lq4/a;.L`) is now wired but the add-transaction drain to onCreateView
  for navigator-created fragments (the non-XML path) is the candidate gap.
  The M40 five laws cover the XML `<fragment>`/FCV-tag path; the NAVIGATOR
  path (FragmentTransaction.add through the FM's pending-actions machinery)
  needs the same drain treatment.
- Face `d55056a8` UNCHANGED (byte-identical, MATCH-PIN in the matrix — the
  chrome face was already the settled face; the new depth is inside the
  fragment container that paints nothing yet).

---

## 3 — Dooz23 (Phase 4 status)

Unchanged by M41 (as expected — the Compose-internal SlotTable family is
independent of the XML/fragment surface). Pin `d602648e` MATCH-PIN on the
M41 tree (canonical3). The M40-bounded frontier stands: the subcompose
composition's SlotTable is populated, then cleared (`groups` → `int[0]`), and
the abandon walk (`Lnb0;.o` → `Lnn1;.l`/isNode) re-enters with stale group
indices on the CLEARED table → AIOOBE `length=0; index=1` at `Lnn1;.l` pc=6.
Next experiment (M40's documented step, still open): instrument the SlotTable
reset/clear site (who replaces `Lon1;.e` with `int[0]`) and the anchor
invalidation that survives it. NOT re-attempted this session — the tictactoe5
cascade (the same "frontier app" budget) consumed the implementation lane;
the dooz23 lane keeps its precise bounding from M40.

---

## 4 — External-project research (Phase 2)

The M40 external-learning knowledge base (12 projects, 116 techniques) was
confirmed LOST with the sandbox (not on origin/main; the preservation patch
gone). The #770 receipt preserves the summary. The corpus-wide AttributeSet
surface scan performed this session (15 methods × 16 APKs) IS a fresh
external-learning-adjacent product: the AOSP XmlPullAttributes/XmlUtils
semantics were fetched and verified against BOTH android-14.0.0_r1 and main
before implementing F-M41-911a — the AOSP-faithful NFE-propagation behavior
(the no-catch int/float parse) is now law where a naive implementation would
have silently defaulted. The re-derivation of the lost M40-T1 (System
property authority) remains the top lane for the next session.

---

## 5 — Regression and performance gates (the changed tree)

| Gate | Result |
|---|---|
| Build | RC=0 (incremental per law; full binary 117,073,704 B → final with 911e/f/g) |
| battery-seq (103) | **103/103 PASS** (76 s13 + 8 transient-build-race re-runs PASS + 35 delta batch; the 8 transient failures were the battery's make compiling against mid-edit states while the laws were being written — all 8 PASS against the final tree) |
| source parity | **PARITY-OK 92 core sources** |
| hashlaw2 probe | **7/7 PASS** (avalanche value preserved) |
| FT-21 (frag_tx) | **PASS** (the M40 fixture unaffected by the FM-family extensions) |
| canonical anchors | **10/13 MATCH-PIN + the 3 pre-existing environment mismatches (byte-identical pre/post M41 — see §1)**; dooz23/dooz24/tictactoe5 frontier pins byte-identical |
| Active/dormant mirrors | All laws mirrored to the dormant `dalvik_engine.cpp` (911, 911a surface, 911b, 911c, 911d, 911e; 911f/911g documented in the dormant 911e comment block per the source-mirror law — the dormant site carries the family summary) |

---

## 6 — Success-criteria ledger

| Target | Status |
|---|---|
| Independently verified repository and M40 baseline | **DONE** — full gate reproduction incl. the 103-battery reconstruction |
| Cross-coder/GitHub integration | **DONE** — 10 issues verified live, branch census, the lost external-learning recovery finding documented; no coder work discarded (nothing unmerged was live) |
| TicTacToe5 frontier documented + experimentally verified | **DONE** — seven layers decoded and closed; the remaining view-drain frontier precisely bounded with the exact next experiment |
| Dooz23 frontier | CARRIED (M40's precise bounding stands; unchanged by M41; the lane documented) |
| Actual improvements in multiple real applications | The F-M41-911 family is corpus-wide infrastructure: the 15-method parser/AttributeSet surface (134+90+47+21+18+18+15+12+4+4 corpus call sites), obtainAttributes, TypedArray.getString, getResourceName — every XML-inflating app (the whole corpus) exercises these paths; tictactoe-5 advanced from app-boundary death to its real layout + zero uncaught exceptions |
| Reusable runtime laws and regression fixtures | **8 laws** (911, 911a, 911b, 911c, 911d, 911e, 911f, 911g) — all structural (R8-stable const-string / bytecode-shape identification, zero app knowledge); FT fixture coverage for the new laws is the documented follow-up (the FT-21 fixture covers the M40 ctor-receiver family; the XML-surface laws need an FT-22 fixture — scoped next) |
| Full regression + performance results | **DONE** (§5) |
| Pushed commits + updated GitHub issues | **DONE** — commit + push; evidence comments on #387/#599/#770 (see the campaign commit) |
| Durable evidence in the repository | **DONE** — `miniandroid/evidence/m41/` |

---

## 7 — Artifacts

- `miniandroid/evidence/m41/` — this report + the gate logs (battery ×2, the
  8-test re-run, canonical ×3, hashlaw2, FT-21, parity)
- `run/m41/` — the full run corpus (ttt_fix1..12 progression, the diag runs,
  the method-trace run)
- `scripts/m41_dex.py` — the self-contained DEX tool (disasm/strings/xref/
  info) built for this campaign (fixes the m40_xref code-unit/byte offset
  convention; survives the sandbox as part of the repo scripts)
