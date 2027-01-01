# #835 Slice 1 (remainder) + Slice 2 — execution-truth evidence bundle

**Source:** branch `m835/execution-truth-s2` from main `6237ef5f84ac60731081460c5823d113665a5616`.
**Baseline clean split build (pre-patch, pristine 6237ef5f8):** exit 0, binary SHA-256 `d82c2205050792cd821fe84eba9d90e5627ad951adf08a6c2f2f6e93a924c63d`.
**Patched build:** exit 0, binary SHA-256 `125f1afb699e101d7d1bb37b3b8c532e7c3b95a26250ae1d66c003dea112516c`.
**core_sources.manifest SHA-256:** `1852acf528b2ddaf4382c294460c591776f42438a3378c4ce69ca60ffef7b1bd`.
**Compiler:** g++ (Debian 14.2.0-19) 14.2.0, `-std=c++17 -Wall -Wextra -g -O2`, DALVIK_SPLIT=1 (default).

## P0 — split-TU closure proof (dispatch_surface_view_lifecycle)

- `nm -C build/dex/dalvik_engine_invoke.o` → `T DalvikExecutionEngine::dispatch_surface_view_lifecycle(unsigned int, int, int, bool*)` — the ONE active definition, in the split TU that IS in `core_sources.manifest` and on the link line.
- `nm -C build/miniandroid` → the same symbol `T` at 0x29d260 (final binary).
- `nm -C build/runtime/execution_engine.o` → `U` (the two call sites resolve against the split-TU definition).
- The dormant monolith `src/dex/dalvik_engine.cpp` is NOT on the link line (DORMANT_SOURCES per the #770 freeze-and-document decision).

## fixtures/ — engine-level event truth (API8 profile, 320x480, density 160)

Crafted by `tests/m835_ingress_truth_law_test.cpp` (A-family) and `tests/m835_dex_truth_law_test.cpp` (B-family) — deterministic, reproducible from the committed test source alone.

| fixture | run | canonical events observed |
|---|---|---|
| a7 (valid, no launcher, dummy DEX) | rc=1 | `MANIFEST_PARSED` CONFIRMED → `DEX_FAILURE` (the 8-byte dummy DEX fails the gate honestly; downstream stops) |
| a11 (attribute-count overrun) | rc=1 | `MANIFEST_PARTIAL` PENDING — the attribute loss is retained through the engine |
| b1 (classes.dex + classes2.dex unique class + classes3.dex garbage) | rc=1 | `MANIFEST_PARSED` CONFIRMED → `DEX_PARSED` PENDING "entries=3 … PARTIAL: classes3.dex: Data too small for DEX header" → 3× `DEX_ENTRY_ACCEPTED` (name+bytes+sha256) → `CLASSES_DISCOVERED` → `CLASS_INITIALIZED` (0 receipts — no app code ran) → `NO_LAUNCH_COMPONENT` |
| b3 (classes2.dex present but EMPTY) | rc=1 | `DEX_ENTRY_SKIPPED` FAILURE "classes2.dex: entry discovered but extracted 0 bytes — NOT supplied to the engine" (the old code dropped this silently) + the rest of the chain |
| b2 (no DEX entries) | rc=1 | `NO_DEX_ENTRIES` SKIPPED → `NO_CLASS_DEFINITIONS` SKIPPED → `CLASS_INITIALIZED` PENDING (0 receipts) → `NO_LAUNCH_COMPONENT` |

## trio/ — the M76 three apps (same pinned APKs, API8 profile, --max-seconds 15)

| app | APK SHA-256 (prefix) | rc | verdict | CLASS_INITIALIZED receipts |
|---|---|---|---|---|
| Frozen Bubble | fababf48… | 0 | REAL_APP_CONTENT (F-M76-902 after-state reproduced on this binary) | 28 |
| SolitaireCG 3.4.1 | d4afb74d… | 0 | REAL_APP_CONTENT | 39 |
| OpenSudoku 2.5.2 | a874f3c9… | 1 | REAL_APP_CONTENT (standing exception-honesty failure class) | 9 |

## walls/ — regression walls (default profile, fresh data-root)

cpustats_26 / mancala_12 / notepad_122 / basicsnakegame_1 — all rc=0, verdict REAL_APP_CONTENT, matching the recorded F-M76-902-era baseline. com.better.alarm_31504 — rc=1 REAL_APP_CONTENT (its own standing F-016 exception-honesty class, unchanged from the F-902 record).

## Battery

`make run-battery TESTS="m835_ingress_truth_law_test m835_dex_truth_law_test m27_multidex_ordering_law_test s20_report_honesty_law_test s20_stage_lifecycle_law_test mutf8_string_pool_test"` →
m835 ingress 87/87 (89/89 with `M835_REAL_APK`), m835 dex 54/54, m835 f902 scheduler (NEW, follow-up commit) 32/32, m27 31/31, s20 honesty 29/29, s20 lifecycle 25/25, mutf8 14/14 — 272/272 total.

## F-M76-902 scheduler-law fixtures (follow-up commit)

`tests/m835_f902_scheduler_law_test.cpp` — deterministic host-side laws for the merged PR #863 semantics: park/resume ordering (earliest wake, deterministic ties), due-gating probes, the F-BG unpark law, the COMPLETE skip-condition matrix (sleep-first dominates; no-loop-head ⇒ skip — the FB pc=0-restart family; recorded loop head ⇒ NO skip — the anuto/cpustats head-resume family), sticky shape classification, the pc=0 sentinel law (documented as equivalent semantics for entry loops), and the skip-token identity protocol (stale tokens never skip an unrelated body; exactly-once consumption; second sleep parks fresh; parks don't consume tokens). The known continuation limitation is recorded in the test header: the model RESTARTS the body (fields survive, locals do not) — not a suspended-frame continuation.
