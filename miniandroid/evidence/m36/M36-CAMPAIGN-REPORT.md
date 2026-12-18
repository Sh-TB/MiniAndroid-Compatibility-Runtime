# M36 Campaign Report — Runtime Intelligence, Blind-Spot Resolution & MiniAndroid Improvements

Session: 2026-12-18 (UTC) · Runtime under study: MiniAndroid 0.0.7.1
Baseline HEAD `3906e2e` → campaign HEAD **`cfc16fc`** (local commit; push BLOCKED — the stored
credential authenticates for issue comments but is denied `git push`, same as M35).
Sandbox: 2 vCPU, 3.9 GB RAM, no swap, Debian trixie, no KVM/Android SDK.

Companion evidence: `download/m36_evidence/` (9 artifacts, SHA-256 in the table below).
GitHub: comment `7837624254` on #284, comment `7837624821` on #570 (both byte-verified readback).

---

## A. Phase 0 — recovery and baseline (all reproduced fresh this session)

- Repo `Sh-TB/MiniAndroid-Compatibility-Runtime`, `main` @ `3906e2e`, clean tree; prebuilt
  `build/miniandroid` current (no stale objects).
- APK corpus (SHA-256 unchanged from M35): cpustats_26 `56e91654…`, anothermonitor `95fa902b…`,
  droidtop_v112 `b9877c08…`, cpuspy_204 `1e5f68da…`, a2048 `e7bf6cb6…`.
- M35 claims re-verified independently:
  - cpustats_26 default run: SUCCESS, census 5612/233 — **reproduced byte-stable**.
  - The M35 method_trace ×4 RelativeSizeSpan invocations — **reproduced** (`method_trace.json`,
    `REAL_DALVIK_INTERPRETER`, `invocation_type: virtual`).
  - The M35 "api_calls=0 for the class" — **root-caused and CORRECTED** (see B1): the engine ring
    had all 4 records; the M35 analysis read the wrong artifact (`api_trace.json` = engine-stage
    events) and the default run never wrote `api_calls.json` at all.

## B. Findings → fixes (the campaign's core conversion)

### B1. The tracker blind spot — root cause + correction (F-M36-01/02/03) — IMPLEMENTED

Evidence chain: default run SUCCESS message cites `api_calls.json`; the file was gated behind
`--dump-api-trace`; with the flag the per-call truth DID contain 4 × RelativeSizeSpan `<init>`
STUBBED records; the "API Calls: 0" metric counted a dead counter (TraceEngine category `API`,
never emitted). Fixes (commit `cfc16fc`):
1. `dump_api_trace` default **true** — the cited artifact always exists now;
2. `metrics.api_calls_count` = the live dalvik status census → cpustats prints **5845** (was 0);
3. both artifacts coexist and are unambiguous (`api_calls.json` = app dispatch; `api_trace.json`
   = engine stage events).

### B2. RelativeSizeSpan real behavior (#284/MG-079) — IMPLEMENTED + SCREENSHOT_VERIFIED

DEX ground truth (androguard, `PreviewActivity.A`): `const 1061997773` = `0x3F4CCCCD` = **0.8f**
(80% — M35's 0.3 estimate corrected), two spans per string (`  [Core N: P%]`, ` (min - max)`),
flags 33. Root cause: DEX-absent class → constructor to the unclaimed bridge tail → `mProportion`
never stored → `setSpan` honest no-op → flat render. Laws (4, commit `cfc16fc`):
span-constructor field law (5 span classes); `SPAN_REL_SIZE` kind + `rel` + wire scale field;
product fold in `split_styled_runs`; paint at `size × rel`.
- Unit: 6 new rows, **41/41 pass** (`tests/s44_styled_span_law_test.cpp`).
- Live: `SSB.setSpan → kind=5` ×4; census 5612/233 → 5616/229 (ctors STUBBED→IMPLEMENTED).
- Visual: flat render text bands both 33 px; law renders the spanned line at **26 px ≈ 0.8×33**
  (`m36_rss_before_after.png`).

### B3. /proc-zero values — root-caused with real file traces (F-M36-04..07) — IMPLEMENTED + OBSERVED

- `MINIANDROID_FILE_IO` JSONL: all sysfs reads **FAILURE — FileInputStream.open (DENIED: outside
  app namespace)** — the route-gated CS-1 face (`resolve_android_path` denies `/sys/devices/system/cpu*`
  without `MINIANDROID_SYSFS_MODEL`).
- With the model on: FIS streams open `present=1`; `readLine` serves real kHz (1400000/300000/2000000);
  per-core rows render **"Core1: 0%\n 300 MHz [0%]\n (300 MHz - 2.0 GHz)"**.
- Latent gap fixed en route: the io_lang `BufferedReader.readLine` lazy loader had **no `file:` arm**
  (host-backed streams were looked up in the APK asset table → null → `parseInt` threw → the app's
  catch-all returned 0). The arm now serves REAL host bytes through `cached_asset_bytes`.
- Default face **byte-identical** pre/post change (screenshot SHA `0dfb217d…` both runs).
- Remaining frontier (documented): preview-row refresh = F-871 dynamic governor
  (`MINIANDROID_CPUFREQ_DYNAMIC`); per-span MEASURE (line box) stays base-size by design.

## C. Regression corpus (after all changes, final binary)

| APK | Status | Census | M35 baseline |
|---|---|---|---|
| cpustats_26 | SUCCESS | 5616/229 (span ctors moved) | 5612/233 — only intended delta |
| droidtop_v112 | SUCCESS | 17499/313 | identical |
| anothermonitor | PARTIAL (F-016) | 1328/81 | identical |
| cpuspy_204 | SUCCESS | 103/2 | identical |
| a2048 | SUCCESS | 420/5 | (not in M35 run set) |

Default-face screenshot SHA-256 pre/post = `0dfb217d…` (byte-stable).

## D. External tool usage this session (Part 3 of the mission)

- **androguard** (pip): DEX ground truth for `PreviewActivity.A` (span sites + the 0.8 constant) and
  `LB/g;->e0` (the FileInputStream→BufferedReader read chain) — the exact inputs the fixes were
  designed against; `RelativeSizeSpan` absence in the MiniAndroid source confirmed by grep.
- In-repo instruments: `MINIANDROID_FILE_IO` JSONL tracer, `--dump-api-trace`, the F-NEW-200 stub
  census, EXP031 method_trace — all used as the differential surfaces.
- External runtimes from the M35 inventory (RustyDroid, Dalvik Universal, NekoDroid built; apklayer/ACL
  BLOCKED) — statuses unchanged this session; the campaign focused on converting M35's discoveries
  into MiniAndroid code (60% root-cause/implementation allocation per PART 12).

## E. Evidence bundle (SHA-256)

| File | Meaning |
|---|---|
| `m36_cpustats_before_flat.png` / `..._after_relsize.png` / `m36_rss_before_after.png` | the span law's visual proof |
| `m36_cpustats_api_calls.json` | per-call truth, default-dumped, 4 × RelativeSizeSpan IMPLEMENTED |
| `m36_cpustats_stderr.log` | the after-run trace (kind=5 records, census) |
| `m36_cpustats_file_io_trace.jsonl` | the DENIED sysfs read trace (root cause B3) |
| `m36_cpustats_sysfs_model_real_values.png` + `..._sysfs_stderr.log` | real-value render with the model on |
| `m36_cpustats_default_face_stable.png` | default face unchanged (SHA = after-run SHA) |

## F. GitHub governance

- #284: comment `7837624254` — MG-079 IMPLEMENTED evidence (posted, byte-verified).
- #570: comment `7837624821` — M36 campaign disposition + the M35 blind-spot correction (posted,
  byte-verified).
- No new issues (duplicate avoidance). Push to `origin/main`: **BLOCKED** (fine-grained token without
  Contents:write; commit `cfc16fc` retained locally with full evidence in the message).

## G. Honest status ledger

IMPLEMENTED + TESTED: the four RelativeSizeSpan laws (41/41 unit rows), api_calls.json default dump,
live API-calls metric, readLine `file:` arm. SCREENSHOT_VERIFIED: flat→0.8-scaled render, real-value
render under the sysfs model. OBSERVED: route-gate DENIED face, F-871 preview-row frontier.
BLOCKED: git push. NOT_ATTEMPTED this session (recorded for M37): fresh external-runtime builds —
the M35 inventory stands; priorities per PART 12 (60% MiniAndroid work) were honored.
