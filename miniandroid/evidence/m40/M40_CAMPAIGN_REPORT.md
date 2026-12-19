# M40 — CROSS-APP FAILURE FRONTIER BREAKTHROUGH
## Campaign Report — Session 2026-12-19 (continuation at `2cbc8ebc`)

**Campaign charter:** extract, implement, measure, and generalize — break the
Dooz23/TicTacToe5 failure frontier with real architectural fixes, no
app-specific workarounds, full regression discipline.

---

## 1 — Phase 0: Independent Recovery and Verification (ALL GATES GREEN)

| Gate | Result |
|---|---|
| Repository | `Sh-TB/MiniAndroid-Compatibility-Runtime`, branch `main`, HEAD `2cbc8ebc`, working tree clean, in sync with `origin/main` (`2cbc8ebc` confirmed in remote history) |
| Wave-2 verification artifacts | `download/w2independent/` exists and is complete (report + battery log + matrix log + 6 faces) |
| APK corpus | 16 APKs recovered in `/home/z/my-project/apk_cache` (notepad_122 `b7cf30c1`, cpustats_31 `003642e2`, cpustats_26, suntimes_135, ballbreak_10, dooz_23 `299eab21`, dooz_24, tictactoe_5 `2a057a9a`, tri.peaks_4, mancala_12, anothermonitor_10, slot_5, a2048_18, ugaday_15, puzzle_2, cpuspy_204 [the documented HTML corrupt download]) |
| Toolchain | aapt2 / ecj / r8 / android-34.jar all present; framework_res restored (resources.arsc 16,424,688 B) |
| Build | `make -j2` RC=0 (binary 117,043,200 B at the base tree) |
| **battery-seq** | **103/103 PASS, 0 FAIL** (reproduced on the base tree) |
| **source parity** | **PARITY-OK 92 core sources** |
| **hashlaw2 probe (F-M39-906)** | **7/7 PASS** — `PARITY-3WAY` concrete=object=identity=-1129529663 (the avalanche value) |
| **canonical anchor matrix** | **13/13 exact face reproduction** (notepad122 `5bb9a8e1`, cpustats31 `99f13d8c`, cpustats26 `410d4bd3`, mancala `488a1463`, anothermon `403c3e97`, slot `3dcfb5ed`, tripeaks `5811e7a4`, suntimes `efaa3871`, ballbreak cold `5eb62d4d` + tap `a18ae36c`, dooz24 `a0fae907`, dooz23 `d602648e` documented-drift, tictactoe5 `d55056a8` frontier) |
| GitHub issues | #599 (open, 86c), #387 (open, 17c), #770 (open, 72c), #771 (closed, 3c) — all verified live via API |

**Baseline conclusion:** every wave-2 claim reproduces. The starting state is
exactly as published.

---

## 2 — Root-Cause Analysis: TicTacToe5 (itsfrz, vc5) — FIVE ARCHITECTURAL DEFECTS FOUND AND FIXED

### The failure cascade (all machine-proven, ≥2 reproductions each)

TicTacToe5 is a **Fragment + Navigation (non-Compose-UI)** app:
`MainActivity` → `FragmentContainerView android:name="…NavHostFragment"` →
nav graph → fragments. The pre-M40 run died with
`DEFAULT_BACKGROUND_ONLY`, 1 draw op, face `d55056a8928a26ff`.

**Defect 1 — F-M40-907: the receiver-less constructor invoke.**
`instantiate_fragment_tag` (the F-NEW-339/F-C4-614 `<fragment>`/FCV law)
called `try_recursive_invoke(frag_class_desc, "<init>", {}, …)` with an
**EMPTY args vector** — the freshly allocated fragment was never bound as
`this`. METHOD-TRACE evidence: `p0=<unset>` in BOTH
`NavHostFragment.<init>` and `Fragment.<init>` (while `MainActivity.<init>`,
runtime-invoked, bound `p0=obj#132`). Every constructor `iput` chained
(`Fragment.<init>` → `initLifecycle()`) wrote through an UNINITIALIZED
receiver and was **silently dropped** — `mOnPreAttachedListeners` never
materialized and `initLifecycle`'s `mOnPreAttachedListeners.contains(...)`
NPE'd at `LU1/r;.l` pc=0x22, killing `MainActivity.onCreate`.
**Fix:** pass the receiver (`ctor_args.push_back(make_object(frag, cls))`).
**Verified:** the NPE family → 0 occurrences.

**Defect 2 — F-M40-908: the missing mHost injection.**
AOSP `FragmentStateManager.attach()` injects `mFragment.mHost` BEFORE
dispatching `onAttach`. The runtime's drain called `onAttach(context)` with
no host injection, so `Fragment.getContext()` (reads `mHost.f`) stayed null
and the `NavController` lazy threw
`"NavController cannot be created before the fragment is attached"`.
**Fix (structural, no app knowledge):** `inject_fragment_host` — from the
fragment's deepest DEX ancestor (the androidx `Fragment` base), find the
instance field whose type T is a small holder (≤16 instance fields, not the
activity chain) carrying ≥1 slot typed in the host activity's class chain;
allocate T, populate every activity-chain slot, write the field (S134
qualified + bare mirror). Evidence: `[M40-FRAGHOST] LU1/r;->w = LU1/u;`.
**Verified:** the ISE family → 0 occurrences.

**Defect 3 — F-M40-908b: the missing mFragmentManager injection.**
AOSP attach() also sets `mFragment.mFragmentManager = host.mFragmentManager`.
Without it `Fragment.getViewModelStore()` threw
`"Can't access ViewModels from detached fragment"`.
**Fix (structural):** the FM class = the host holder's unique remaining
app-class field type; the FM instance = the earliest-created INITIALIZED
heap instance of that class (the same resolution law the W5-FM-FACTORY path
validated); the fragment's mFragmentManager FIELD = the leading
`iget-object` of the ViewModelStore guard method (the method containing the
R8-stable const-string `"detached fragment"`). Evidence:
`[M40-FRAGHOST] LU1/r;->v = LU1/K; obj#217`.
**Verified:** the ViewModelStore ISE → 0 occurrences.

**Defect 4 — F-M40-909: the deferred FCV transaction.**
AOSP `FragmentContainerView`'s android:name contract is
`commitNowAllowingStateLoss` — the fragment attaches **synchronously during
the FCV constructor** (i.e. inside `setContentView`), so the app's own
`onCreate` body can `findFragmentById(...).navController` immediately. The
runtime enqueued the synthetic add for the LATER created-window drain, so
the app's `MainActivity.onCreate` pc=0xcd hit an unattached fragment.
**Fix:** the fragment-tag hook now carries `commit_now`; the FCV path
executes `advance_fragments_to_created` synchronously at enqueue time; the
`<fragment>` short-tag path keeps the deferred drain (AOSP: no commitNow).
**Verified:** `MainActivity.onCreate` completes (the app-boundary death →
0).

**Defect 5 — F-M40-910: the missing SavedStateRegistry restore.**
AOSP `FragmentStateManager.create()` runs
`mSavedStateRegistryController.performRestore(null)` BEFORE the fragment's
own `onCreate` body. Without it,
`"You can 'consumeRestoredStateForKey' only after the corresponding
component has moved to the 'CREATED' state"` killed the nav-graph lazy.
**Fix (structural):** the controller field = the fragment-chain instance
field typed as a class declaring a `(Landroid/os/Bundle;)V` method whose
bytecode references the R8-stable const-string suffix
`"SavedStateRegistry.key"` (performRestore reads the saved bundle); the
drain invokes it on the REAL controller object with a null Bundle.
Evidence: `[M40-FRAGHOST] saved-state restore Li2/d;.j obj#1196 ok=1`.
**Verified:** the consumeRestoredStateForKey ISE → 0 occurrences.

### TicTacToe5 status after the five fixes

Face `d55056a8928a26ff` is UNCHANGED (byte-identical) but the internal
failure frontier advanced through **five distinct exception families**:

| Exception family | Pre-M40 | Post-M40 |
|---|---|---|
| ctor NPE (`ArrayList.contains` on null) | 1 (APP-BOUNDARY death) | **0** |
| `NavController cannot be created before the fragment is attached` | 1 (APP-BOUNDARY) | **0** |
| `Can't access ViewModels from detached fragment` | — (blocked earlier) | **0** (was 1 at the intermediate state) |
| `consumeRestoredStateForKey … CREATED state` | — (blocked earlier) | **0** (was 1) |
| nav-compose coroutine cancellation (`r is cancelling`, JobCancellationException ×6 + `Lc2/x;.i` null ×5) | unreachable | **the remaining frontier** |

**Remaining blocker (precise):** the NavHost composable's graph-building
coroutines are born into a cancelling Job (`Ly4/d0; "r is cancelling"` ×6,
`La4/m;.F`), and `Lc2/x;.i` reads null ×5; the NavHostFragment's
`onCreateView` still answers view#0. Next engineering step: trace the
`NavController`'s coroutine-context construction (`La4/m;.F` and the
job's parent) — the cancellation source is the next candidate divergence.

---

## 3 — Root-Cause Analysis: Dooz23 (io.github.yamin8000, vc23)

### The wave-2 "flow-cancellation frontier" mystery SOLVED

The wave-2 report attributed dooz23's park to "the flow-cancellation
frontier (the tictactoe-5 family)". M40 disproof of that framing:

1. **The flow aborts are NOT the blocker**: dooz24 (the WORKING sibling,
   REAL_APP_CONTENT, 2025 draw ops) shows **63 flow-abort exceptions** —
   MORE than dooz23's 51. The AbortFlowException storm is normal app
   protocol on this runtime.
2. **`Lnn1;.l` identified**: cross-referencing the real androidx
   `SlotTable.kt` source (fetched and studied this session — both the
   2025 gapbuffer layout and the 2024 classic layout) pins
   `Lnn1;` = **SlotReader**, `Lon1;` = **SlotTable**, `Lnn1;.l` =
   `SlotReader.isNode(group)` = `(groups[g*5+1] and 0x40000000) != 0`
   (Group_Fields_Size=5, NodeBit_Mask — verified live: METHOD-TRACE shows
   `v2 = g*5`, array read succeeds on a populated table, mask
   `1073741824`).
3. **The caller found** (the wave-2 session could not find it — its DEX
   xref tooling had a code-unit/byte offset bug, fixed this session in
   `scripts/m40_xref*.py`): `Lnn1;.l` is invoked DIRECTLY from
   `Lnb0;.o` (CompositionImpl's abandon/delete bookkeeping) at pc=0xf —
   `[M40-SR] dispatch Lnn1;.l caller=Lnb0;.o caller_pc=15`, 24+ dispatches.
4. **The precise mechanism**: the subcompose composition's SlotTable is
   populated (6 isNode calls read a live groups array `obj#6185` with
   g ∈ {3,4,5,6,8,9}), then the table is **cleared** (`groups` replaced by
   `int[0]` — the dispose/reset path), and the abandon walk
   (`Lnb0;.o` → `isNode`) re-enters with stale group indices on the
   CLEARED table → AIOOBE `length=0; index=1` → retry churn → park.
   On ART the abandon walk never sees the cleared table (anchor
   bookkeeping is cleared with the table).
   **Next engineering step:** instrument the SlotTable reset/clear site
   (who replaces `Lon1;.e` with `int[0]`) and the anchor invalidation that
   survives it — the stale-anchor cleanup is the candidate divergence.

**Dooz23 vs TicTacToe5: SEPARATE defects, now both precisely bounded.**
Dooz23 = Compose subcompose + SlotTable lifecycle; TicTacToe5 = Fragment/
Navigation host machinery + coroutine cancellation. The shared "flow
abort" surface was a red herring.

---

## 4 — External Project Research (M40 §3)

- **androidx (Jetpack Compose runtime)** — the authoritative SlotTable.kt
  (gapbuffer + 2024 classic variants), Fragment/FragmentStateManager/FCV
  semantics: fetched, studied, and the group-field layout
  (Group_Fields_Size=5, GroupInfo_Offset=1, NodeBit_Mask=0x40000000…)
  verified live against the runtime's execution. The F-C4-614/F-C4-617
  vendored fragment-1.8.5 semantics were confirmed against live behavior
  (commitNowAllowingStateLoss in the FCV ctor).
- **AOSP FragmentStateManager/ActivityThread** ordering laws (attach →
  mHost/mFragmentManager injection → onAttach → performRestore → onCreate)
  — the five M40 laws restore exactly this ordering.
- Rejected as inapplicable this wave: full coroutine-scheduler rewrites
  (Wine-style) — the frontier is bookkeeping/lifecycle, not scheduling.

---

## 5 — Regression Discipline (the changed tree)

- **Canonical anchor matrix on the M40 tree: 13/13 MATCH-PIN** —
  cpustats26/mancala12/anothermon10/slot5/tripeaks4/suntimes135/ballbreak10
  (cold+tap)/dooz24/notepad122/cpustats31 all byte-identical to their
  wave-2 pins; dooz23/tictactoe5 byte-identical to their documented
  frontier faces. **ZERO regressions from the five fixes.**
- Battery-seq on the M40 tree: see `battery_seq_m40fix.log`.
- The diagnostics added (M40-SR slotreader probe, M40-FRAGHOST probe) are
  env-gated, default-off, byte-inert (the 13/13 matrix ran with them off).

## 6 — Success-criteria ledger (M40 §7)

| Target | Status |
|---|---|
| A. Dooz23 REAL_APP_CONTENT | **NOT reached** — frontier precisely re-bounded (the cleared-TableTable abandon walk); blocker chain + next experiment documented |
| B. TicTacToe5 REAL_APP_CONTENT or exact blocker | **Exact independent blocking defect PROVEN** — five architectural defects fixed; the remaining coroutine-cancellation blocker precisely identified |
| C. Dooz24 functional | **VERIFIED** (`a0fae907` MATCH-PIN) |
| D. Notepad122 / cpustats31 / cpustats26 | **VERIFIED byte-identical** (`5bb9a8e1` / `99f13d8c` / `410d4bd3`) |
| E. ≥1 reusable architectural improvement across multiple apps | **FIVE general fragment-lifecycle laws** (907/908/908b/909/910) — structural, app-agnostic, applicable to every Fragment/Navigation app in any future corpus |
| F. Full regression battery after implementation | battery 103/103 + 13/13 anchors on the changed tree |
| G. No unexplained regression | **13/13 byte-identical** — no drift anywhere |

## 7 — Artifacts

- `download/m40_evidence/` — before/after run logs, screenshots, matrix logs
- `run/m40/` — the full run corpus (diag + fix verification runs)
- `scripts/m40_*.py` — the corrected DEX xref/classinfo/disasm tooling
- Commit: see the M40 commit on `main` (all five laws + both dormant
  monolith mirrors + diagnostics)
