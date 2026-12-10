# MiniAndroid Execution Report

## Application

- **APK:** `/home/z/my-project/research/anothermonitor.apk`
- **Package:** `org.anothermonitor`
- **Status:** SUCCESS (process-level) — see the §D Verification Checklist below

## Reproducibility

| Identity | Value |
|----------|-------|
| APK SHA-256 | `95fa902b33221488b3a76950bbe402cd4fe503727dcd54a5d3fa38b988c3bfb3` |
| Runtime version | 0.0.7.1 |
| Runtime commit | `d33d9e359d1230ac08ccfac1776682876511d891` |
| Command line | `/home/z/my-project/lane_int/miniandroid/build/miniandroid run --trace-live --dump-view-tree -o /home/z/my-project/lane_int/miniandroid/evidence/coder06/v071_s38/regress_anothermon --max-seconds 45 /home/z/my-project/research/anothermonitor.apk` |
| Evidence quality | process-level (see §D Verification Checklist) |

## Execution Stages

| # | Stage | State | Detail |
|---|-------|-------|--------|
| 1 | `APK_DISCOVERY` | PASSED |  |
| 2 | `ZIP_INSPECTION` | PASSED |  |
| 3 | `MANIFEST_DECODE` | PASSED | org.anothermonitor |
| 4 | `RESOURCE_TABLE_DECODE` | PASSED | resources.arsc parsed (359268 bytes) |
| 5 | `DEX_PARSE` | PASSED | 1 DEX file(s) |
| 6 | `CLASS_LOADING` | PASSED |  |
| 7 | `APP_INSTANTIATION` | PASSED | application bound (R341-APP law; 848 instructions executed) |
| 8 | `APP_INITIALIZATION` | PASSED | application <init>/attach/onCreate executed |
| 9 | `ACTIVITY_RESOLUTION` | PASSED | org.anothermonitor.ActivityMain |
| 10 | `ACTIVITY_CONSTRUCTION` | PASSED | activity <init> + attachBaseContext (performLaunchActivity law) |
| 11 | `ACTIVITY_LIFECYCLE` | PASSED | onCreate/onStart/onResume executed as DEX bytecode (entry-time provenance) |
| 12 | `VIEW_CONSTRUCTION` | PASSED | content view tree built from DEX execution |
| 13 | `VIEW_MEASUREMENT` | PASSED | census: measure pass ran |
| 14 | `VIEW_LAYOUT` | PASSED | census: layout pass ran |
| 15 | `WINDOW_ATTACHMENT` | PASSED | census: authoritative window root resolved |
| 16 | `FIRST_RENDER` | PASSED | census: draw walk ran, app_draw_ops=19 |
| 17 | `FIRST_VISIBLE_FRAME` | PASSED | frame analysis: REAL_APP_CONTENT |
| 18 | `INTERACTION` | BLOCKED | not requested (no --click-test/--tap/--frames/... flags) |

## §D Verification Checklist

| Item | Verdict | Basis |
|------|---------|-------|
| Process started | PROVEN | session `EXP-001-20261210-200036-6283` started (this report exists) |
| Reached expected screen | PROVEN | frame analysis: REAL_APP_CONTENT |
| Interaction completed | NOT_PROVEN | no interaction stage requested/ran |
| Expected visual produced | PROVEN | frame analysis: real app pixels painted |
| Exited normally | PROVEN | final status token: SUCCESS |

## Resource Provenance (DECODED is not RENDERED)

The resource pipeline stages are counted separately — a successful decode never implies successful rendering:

| Pipeline stage (chain bit) | Images reaching it |
|----------------------------|--------------------|
| ASSET_FOUND | 22 |
| RESOURCE_RESOLVED | 22 |
| DECODED | 22 |
| BITMAP_CREATED | 22 |
| VIEW_RECEIVED | 22 |
| DRAW_CALLED | 11 |

**First divergences** (the stage where each non-rendered image stopped):

- `DRAW_CALLED`: 11 image(s)

- **Fully rendered (whole applicable chain passed):** 11 / 22 images

## Metrics

| Metric | Value |
|--------|-------|
| Engine-stage trace records | 1477 |
| App-level API calls | see `api_calls.json` (authoritative inventory) |
| Frames Rendered | 3 |
| Execution Time | 706ms |
| Memory Peak | 94.92 MB |
| Errors | 0 |
| Warnings | 0 |

## API Trace Summary (engine-stage records by class)

| Class | Calls |
|-------|-------|
| `DalvikEngine` | 3 |
| `ExecutionEngine` | 1471 |
| `TraceEngine` | 3 |

## Top Method Calls

| Method | Calls |
|--------|-------|
| `ExecutionEngine.stage_load_classes` | 1396 |
| `ExecutionEngine.stage_render_frame` | 22 |
| `ExecutionEngine.phase_b_click` | 19 |
| `ExecutionEngine.stage_capture_output` | 8 |
| `ExecutionEngine.trace_files` | 5 |
| `DalvikEngine.execute_apk` | 3 |
| `ExecutionEngine.stage_initialize_runtime` | 3 |
| `ExecutionEngine.create_view_from_dalvik_result` | 2 |
| `TraceEngine.log_screenshot` | 2 |
| `ExecutionEngine.trace_export` | 2 |
| `ExecutionEngine.stage_execute_application_real_dalvik` | 2 |
| `ExecutionEngine.stage_load_apk` | 2 |
| `ExecutionEngine.stage_parse_dex` | 2 |
| `ExecutionEngine.stage_generate_reports` | 1 |
| `TraceEngine.start_session` | 1 |
| `ExecutionEngine.validation` | 1 |
| `ExecutionEngine.stage_execute_application` | 1 |
| `ExecutionEngine.stage_drain_to_deadline` | 1 |
| `ExecutionEngine.lifecycle_verified` | 1 |
| `ExecutionEngine.lifecycle_source` | 1 |

## Screenshots

### Output Frame

- **File:** `/home/z/my-project/lane_int/miniandroid/evidence/coder06/v071_s38/regress_anothermon/screenshot.png`
- **Resolution:** 1080x1920
- **Size:** 16.64 KB

![Screenshot](/home/z/my-project/lane_int/miniandroid/evidence/coder06/v071_s38/regress_anothermon/screenshot.png)

## Session Info

- **Session ID:** `EXP-001-20261210-200036-6283`
- **Generated:** 2026-12-10 20:00:36 UTC
