# P0 — Runtime Foundation Audit & White-Screen Root-Cause Campaign (M38 line)

Session: 2026-12-18 (UTC) · Runtime: MiniAndroid 0.0.7.1 · Repo `Sh-TB/MiniAndroid-Compatibility-Runtime`

## A. Recovery (Part 2) — every previous result reconciled

| Item | State found | Resolution |
|---|---|---|
| Local HEAD (repo/) | `fec4564` (M36 RelativeSizeSpan+tracker, **push-blocked** — the old token was denied `git push`) | recovered |
| Remote main | `a3be678` (the parallel m36-fontScale line) then advanced to `91a0e41` (m37) DURING this session (competing coder active) | integrated |
| M36 commits `cfc16fc`/`fec4564` | existed ONLY locally; never on the remote | rebased onto `91a0e41` and PUSHED as `28c4bd8`/`238f7b2` |
| M36 reproduction | — | cpustats_26 render **byte-identical** to `evidence/m36/m36_cpustats_after_relsize.png`; s44 span law 41/41 |
| `macr/` stale workspace | Nov-15 base + ~3,074 uncommitted lines (the #599 wave: F-NEW-646 sysfs (superseded by remote `cpufreq_model_law.h`/`proc_model_law.h`), **F-NEW-652 ActivityTitle, F-NEW-661a ProcessBuilder — NOT superseded, port pending**) | parked, triaged in FIX ledger |
| Remote lineage | contains macr's S241 base (compare API: `788149be...main` = ahead 331) | confirmed |

Unified baseline after rebase: battery **111/111** PASS, parity **92/92**, anchors stable.

## B. Cross-app failure census (Part 5) — 18 real APKs

Families: Views/XML (a2048, mancala, flip, puzzle, ugaday, memory, cpuspy, droidtop, cpustats26), Compose (cpustats31, dooz23/24, notepad, tictactoe), resource/monitor service (anothermonitor ×2), tri-peaks (Views+async), corrupt (diceroller).

**10 SUCCESS / 7 PARTIAL / 1 FAILURE** — full per-app profiles: `CROSS_APP_FAILURE_CENSUS.json`, per-run dirs under the session workspace.

The white-screen family (B: default-background-only) = cpustats31, tripeaks, notepad, tictactoe + C-family dooz chrome. **Grouped by common root cause, not by app:**

1. **COMPOSITION_LOCAL_GAPS** (cpustats31, x14/run `CompositionLocal LocalView not present` unwinding catch-all retry loops → composition never completes → app_draw_ops=0) — **FIXED this campaign: F-NEW-898.**
2. **SNAPSHOT_TRANSACTION_LAW** (notepad, x20/run ISE `committing a node that was not updated in the current transaction`) — OPEN.
3. **DEFERRED_UI_QUEUE** (tripeaks, F-NEW-232 queue_size=1 earliest_ready_at=0ms never drained) — OPEN.
4. **FLOW_CANCELLATION_ESCAPE** (tictactoe, `Flow was aborted, no more elements needed` escaping the framework catch) — OPEN.
5. **BACKGROUND_DATA_DELIVERY** (anothermonitor ×2, 0 exceptions, PARTIAL) — OPEN.

## C. The fix landed this campaign — F-NEW-898 (the LocalView provider law)

- **First divergence**: cpustats31 `Lv6;.a` (the R8 default factory) throws `CompositionLocal LocalView not present`; the S23-W1 provider family had arms for Context/Configuration/LifecycleOwner/LayoutDirection/HapticFeedback but **none for View**.
- **Ground truth** (the app's own bundled androidx, via androguard #570): `Lv6;` = AndroidCompositionLocals (5× `Ln10;` = CompositionLocal fields); the provider chain `Ldn;::g(...Lxx0;)→Ldm;::v(Lxx0;…)→Lrr1;::f(Lxx0;F F)` receives the **hosting view** and feeds it through the density/fontScale adjustment before providing it.
- **The law** (dalvik_interpreter.cpp, the provider family): answer the **compose host view** = the view-tree node carrying the F-108 compose-owner contract (non-framework class whose chain OVERRIDES `dispatchDraw`) — the same node whose `onAttachedToWindow` dispatch started the composition. Deterministic creation-order pick (sorted oid). App-agnostic (DEX hierarchy contract, zero class names).
- **Effect measured**: composition api calls ~5k → **1,243,609 IMPLEMENTED** (the composition now runs); census 199 STUBBED / 0 MISSING. Face still DEFAULT_BACKGROUND_ONLY — the NEXT rung is now exposed: **null `Object.getClass()` NPE ×60/run** (the Kotlin null-check idiom on a value the runtime returns null) — F-NEW-899 frontier.
- **Regression**: battery 111/111, parity 92/92; anchors: cpustats26 byte-identical (Views family untouched), **dooz = `43b1ef7b` pin match (unchanged)**, mancala/a2048 unchanged.

## D. Honest state of the white-screen families

The fix converts cpustats31's blocker from "composition never starts its body" to "composition runs and hits a data-null rung". The remaining four clusters each have a concrete first-divergence and no fabricated success anywhere (F-NEW-233 frame-truth verdicts kept honest: DEFAULT_BACKGROUND_ONLY is not claimed as content).

## E. Post-publication findings (same session)

**tripeaks RESOLVED-BY-DESIGN**: the "deferred-UI queue" was the app's own 5-second splash timer (queue earliest_ready_at=5000ms). `--frames 350` crosses it: **settled-frame upgrade fires (M17 law), verdict REAL_APP_CONTENT, SUCCESS, 2,060,682/2,073,600 non-white px, settled sha16 `27143fe3`**. Not a runtime defect — the launch-frame quiescence law + the provisional verdict + the settled-frame upgrade all worked as designed. The white-screen family shrinks to: the cpustats31 post-LocalView rung (F-NEW-899), notepad's snapshot transaction law, tictactoe's flow escape, anothermonitor's data delivery.

**F-NEW-899 scoped with hard diagnostics** (`MINIANDROID_F141_DIAG`, cpustats31): the NPE's failing invoke sits in `Lsn;.d` (an R8 `Function2`-style composable lambda, `d(Object, Object)`) with `p1/v0 = NULL` — the null-checked argument the caller supplied. The composition is executing real code at this point (1.24M api calls); the null's ORIGIN (which upstream runtime answer returned null where ART answers non-null) is the next session's lane. Known trap: androguard 4.1.4's instruction `get_length()` mixes byte/unit scales — remote pc mapping is unreliable; use the runtime-side trace.
