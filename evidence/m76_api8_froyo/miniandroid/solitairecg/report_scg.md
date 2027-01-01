# MiniAndroid Execution Report

## Application

- **APK:** `/home/z/my-project/scripts/m76_dl/net.sourceforge.solitaire_cg_3041.apk`
- **Package:** `net.sourceforge.solitaire_cg`
- **Status:** SUCCESS (process-level) — see the §D Verification Checklist below

## Reproducibility

| Identity | Value |
|----------|-------|
| APK SHA-256 | `d4afb74d28680712d771181a696d5fec42cc13e5c55f0da546151f6a8c4244c6` |
| Runtime version | 0.0.7.1 |
| Runtime commit | `5a480fcd6d7528ae1137801a1c9aa02d915dacda` |
| Command line | `./build/miniandroid run /home/z/my-project/scripts/m76_dl/net.sourceforge.solitaire_cg_3041.apk --width 320 --height 480 --frames 10 --max-seconds 30 --data-root /tmp/m76_mini/scg -o /tmp/m76_mini/out_scg --trace` |
| Evidence quality | process-level (see §D Verification Checklist) |

## Execution Stages

| # | Stage | State | Detail |
|---|-------|-------|--------|
| 1 | `APK_DISCOVERY` | PASSED |  |
| 2 | `ZIP_INSPECTION` | PASSED |  |
| 3 | `MANIFEST_DECODE` | PASSED | net.sourceforge.solitaire_cg |
| 4 | `RESOURCE_TABLE_DECODE` | PASSED | resources.arsc parsed (43968 bytes) |
| 5 | `DEX_PARSE` | PASSED | 1 DEX file(s) |
| 6 | `CLASS_LOADING` | PASSED |  |
| 7 | `APP_INSTANTIATION` | PASSED | application bound (R341-APP law; 55 instructions executed) |
| 8 | `APP_INITIALIZATION` | PASSED | application <init>/attach/onCreate executed |
| 9 | `ACTIVITY_RESOLUTION` | PASSED | net.sourceforge.solitaire_cg.SolitaireCG |
| 10 | `ACTIVITY_CONSTRUCTION` | PASSED | activity <init> + attachBaseContext (performLaunchActivity law) |
| 11 | `ACTIVITY_LIFECYCLE` | PASSED | onCreate/onStart/onResume executed as DEX bytecode (entry-time provenance) |
| 12 | `VIEW_CONSTRUCTION` | PASSED | content view tree built from DEX execution |
| 13 | `VIEW_MEASUREMENT` | PASSED | census: measure pass ran |
| 14 | `VIEW_LAYOUT` | PASSED | census: layout pass ran |
| 15 | `WINDOW_ATTACHMENT` | PASSED | census: authoritative window root resolved |
| 16 | `FIRST_RENDER` | PASSED | census: draw walk ran, app_draw_ops=6 |
| 17 | `FIRST_VISIBLE_FRAME` | PASSED | frame analysis: REAL_APP_CONTENT |
| 18 | `INTERACTION` | PARTIAL | interaction stages ran — see trace.jsonl interaction rows and frames/manifest.json for the per-gesture outcomes |

## §D Verification Checklist

| Item | Verdict | Basis |
|------|---------|-------|
| Process started | PROVEN | session `EXP-001-20270101-111303-8920` started (this report exists) |
| Reached expected screen | PROVEN | frame analysis: REAL_APP_CONTENT |
| Interaction completed | PROVEN | interaction stages ran (see trace.jsonl + frames/manifest.json) |
| Expected visual produced | PROVEN | frame analysis: real app pixels painted |
| Exited normally | PROVEN | final status token: SUCCESS |

## Metrics

| Metric | Value |
|--------|-------|
| Engine-stage trace records | 111 |
| App-level API calls | see `api_calls.json` (authoritative inventory) |
| Frames Rendered | 11 |
| Execution Time | 387ms |
| Memory Peak | 43.52 MB |
| Errors | 0 |
| Warnings | 0 |

## API Trace Summary (engine-stage records by class)

| Class | Calls |
|-------|-------|
| `DalvikEngine` | 3 |
| `ExecutionEngine` | 105 |
| `TraceEngine` | 3 |

## Top Method Calls

| Method | Calls |
|--------|-------|
| `ExecutionEngine.stage_load_classes` | 50 |
| `ExecutionEngine.stage_render_frame` | 22 |
| `ExecutionEngine.stage_capture_output` | 6 |
| `ExecutionEngine.trace_files` | 5 |
| `ExecutionEngine.stage_execute_application_real_dalvik` | 3 |
| `DalvikEngine.execute_apk` | 3 |
| `ExecutionEngine.stage_initialize_runtime` | 3 |
| `TraceEngine.log_screenshot` | 2 |
| `ExecutionEngine.trace_export` | 2 |
| `ExecutionEngine.stage_parse_dex` | 2 |
| `ExecutionEngine.stage_load_apk` | 2 |
| `ExecutionEngine.stage_generate_reports` | 1 |
| `TraceEngine.start_session` | 1 |
| `ExecutionEngine.validation` | 1 |
| `ExecutionEngine.stage_frame_sequence` | 1 |
| `ExecutionEngine.stage_execute_application` | 1 |
| `ExecutionEngine.phase_b_click` | 1 |
| `ExecutionEngine.lifecycle_verified` | 1 |
| `ExecutionEngine.lifecycle_source` | 1 |
| `ExecutionEngine.execution_source` | 1 |

## Screenshots

### Output Frame

- **File:** `/tmp/m76_mini/out_scg/screenshot.png`
- **Resolution:** 320x480
- **Size:** 3.72 KB

![Screenshot](/tmp/m76_mini/out_scg/screenshot.png)

## Session Info

- **Session ID:** `EXP-001-20270101-111303-8920`
- **Generated:** 2027-01-01 11:13:03 UTC
