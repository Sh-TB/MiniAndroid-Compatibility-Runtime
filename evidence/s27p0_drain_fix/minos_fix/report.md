# MiniAndroid Execution Report

## Application

- **APK:** `../download/apk_cache/de.tcrass.minos_10004.apk`
- **Package:** `de.tcrass.minos`
- **Status:** SUCCESS

## Reproducibility

| Identity | Value |
|----------|-------|
| APK SHA-256 | `af76923388c4ee3a265f66ea1fdab80092ed72400123d7e23f38a886281228a0` |
| Runtime version | 0.0.7.1 |
| Runtime commit | `2bdf6425dd42645932a80b00a084f8fb070b904c` |
| Command line | `./build/miniandroid run -o /tmp/minos_fix --data-root /tmp/minos_fix_d ../download/apk_cache/de.tcrass.minos_10004.apk` |
| Evidence quality | process-level (see §D Verification Checklist) |

## Execution Stages

| # | Stage | State | Detail |
|---|-------|-------|--------|
| 1 | `APK_DISCOVERY` | PASSED |  |
| 2 | `ZIP_INSPECTION` | PASSED |  |
| 3 | `MANIFEST_DECODE` | PASSED | de.tcrass.minos |
| 4 | `RESOURCE_TABLE_DECODE` | PASSED | resources.arsc parsed (4352 bytes) |
| 5 | `DEX_PARSE` | PASSED | 1 DEX file(s) |
| 6 | `CLASS_LOADING` | PASSED |  |
| 7 | `APP_INSTANTIATION` | PASSED | application bound (R341-APP law; 252 instructions executed) |
| 8 | `APP_INITIALIZATION` | PASSED | application <init>/attach/onCreate executed |
| 9 | `ACTIVITY_RESOLUTION` | PASSED | de.tcrass.minos.MainActivity |
| 10 | `ACTIVITY_CONSTRUCTION` | PASSED | activity <init> + attachBaseContext (performLaunchActivity law) |
| 11 | `ACTIVITY_LIFECYCLE` | PASSED | onCreate/onStart/onResume executed as DEX bytecode (entry-time provenance) |
| 12 | `VIEW_CONSTRUCTION` | PASSED | content view tree built from DEX execution |
| 13 | `VIEW_MEASUREMENT` | PASSED | census: measure pass ran |
| 14 | `VIEW_LAYOUT` | PASSED | census: layout pass ran |
| 15 | `WINDOW_ATTACHMENT` | PASSED | census: authoritative window root resolved |
| 16 | `FIRST_RENDER` | PASSED | census: draw walk ran, app_draw_ops=82 |
| 17 | `FIRST_VISIBLE_FRAME` | PASSED | frame analysis: REAL_APP_CONTENT |
| 18 | `INTERACTION` | BLOCKED | not requested (no --click-test/--tap/--frames/... flags) |

## §D Verification Checklist

| Item | Verdict | Basis |
|------|---------|-------|
| Process started | PROVEN | session `EXP-001-20261210-195026-4179` started (this report exists) |
| Reached expected screen | PROVEN | frame analysis: REAL_APP_CONTENT |
| Interaction completed | NOT_PROVEN | no interaction stage requested/ran |
| Expected visual produced | PROVEN | frame analysis: real app pixels painted |
| Exited normally | PROVEN | final status token: SUCCESS |

## Metrics

| Metric | Value |
|--------|-------|
| Engine-stage trace records | 136 |
| App-level API calls | see `api_calls.json` (authoritative inventory) |
| Frames Rendered | 2 |
| Execution Time | 469ms |
| Memory Peak | 65.84 MB |
| Errors | 0 |
| Warnings | 0 |

## API Trace Summary (engine-stage records by class)

| Class | Calls |
|-------|-------|
| `DalvikEngine` | 3 |
| `ExecutionEngine` | 130 |
| `TraceEngine` | 3 |

## Top Method Calls

| Method | Calls |
|--------|-------|
| `ExecutionEngine.stage_load_classes` | 95 |
| `ExecutionEngine.stage_capture_output` | 6 |
| `ExecutionEngine.trace_files` | 5 |
| `ExecutionEngine.stage_render_frame` | 4 |
| `DalvikEngine.execute_apk` | 3 |
| `ExecutionEngine.stage_initialize_runtime` | 3 |
| `ExecutionEngine.trace_export` | 2 |
| `ExecutionEngine.stage_parse_dex` | 2 |
| `ExecutionEngine.stage_execute_application_real_dalvik` | 2 |
| `ExecutionEngine.stage_load_apk` | 2 |
| `TraceEngine.start_session` | 1 |
| `TraceEngine.log_screenshot` | 1 |
| `TraceEngine.end_session` | 1 |
| `ExecutionEngine.validation` | 1 |
| `ExecutionEngine.stage_execute_application` | 1 |
| `ExecutionEngine.phase_b_click` | 1 |
| `ExecutionEngine.lifecycle_verified` | 1 |
| `ExecutionEngine.lifecycle_source` | 1 |
| `ExecutionEngine.execution_source` | 1 |
| `ExecutionEngine.drain_handler_queue` | 1 |

## Screenshots

### Output Frame

- **File:** `/tmp/minos_fix/screenshot.png`
- **Resolution:** 1080x1920
- **Size:** 10.23 KB

![Screenshot](/tmp/minos_fix/screenshot.png)

## Session Info

- **Session ID:** `EXP-001-20261210-195026-4179`
- **Generated:** 2026-12-10 19:50:26 UTC
