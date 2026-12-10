# MiniAndroid Execution Report

## Application

- **APK:** `/home/z/my-project/research/cpuspy_204.apk`
- **Package:** `com.zoffcc.applications.cpuspy`
- **Status:** SUCCESS (process-level) — see the §D Verification Checklist below

## Reproducibility

| Identity | Value |
|----------|-------|
| APK SHA-256 | `1e5f68da205839d43228c6702f802b10bb22194f07fe6808700f4ad3bb32a2dd` |
| Runtime version | 0.0.7.1 |
| Runtime commit | `b9f384c429685676d8037d7416bd13ceb4598c09` |
| Command line | `/home/z/my-project/lane_int/miniandroid/build/miniandroid run --trace-live --dump-view-tree -o /home/z/my-project/lane_int/miniandroid/evidence/coder06/v071_s37/regress_cpuspy --max-seconds 30 /home/z/my-project/research/cpuspy_204.apk` |
| Evidence quality | process-level (see §D Verification Checklist) |

## Execution Stages

| # | Stage | State | Detail |
|---|-------|-------|--------|
| 1 | `APK_DISCOVERY` | PASSED |  |
| 2 | `ZIP_INSPECTION` | PASSED |  |
| 3 | `MANIFEST_DECODE` | PASSED | com.zoffcc.applications.cpuspy |
| 4 | `RESOURCE_TABLE_DECODE` | PASSED | resources.arsc parsed (2840 bytes) |
| 5 | `DEX_PARSE` | PASSED | 1 DEX file(s) |
| 6 | `CLASS_LOADING` | PASSED |  |
| 7 | `APP_INSTANTIATION` | PASSED | application bound (R341-APP law; 127 instructions executed) |
| 8 | `APP_INITIALIZATION` | PASSED | application <init>/attach/onCreate executed |
| 9 | `ACTIVITY_RESOLUTION` | PASSED | com.bvalosek.cpuspy.ui.HomeActivity |
| 10 | `ACTIVITY_CONSTRUCTION` | PASSED | activity <init> + attachBaseContext (performLaunchActivity law) |
| 11 | `ACTIVITY_LIFECYCLE` | PASSED | onCreate/onStart/onResume executed as DEX bytecode (entry-time provenance) |
| 12 | `VIEW_CONSTRUCTION` | PASSED | content view tree built from DEX execution |
| 13 | `VIEW_MEASUREMENT` | PASSED | census: measure pass ran |
| 14 | `VIEW_LAYOUT` | PASSED | census: layout pass ran |
| 15 | `WINDOW_ATTACHMENT` | PASSED | census: authoritative window root resolved |
| 16 | `FIRST_RENDER` | PASSED | census: draw walk ran, app_draw_ops=13 |
| 17 | `FIRST_VISIBLE_FRAME` | PASSED | frame analysis: REAL_APP_CONTENT |
| 18 | `INTERACTION` | BLOCKED | not requested (no --click-test/--tap/--frames/... flags) |

## §D Verification Checklist

| Item | Verdict | Basis |
|------|---------|-------|
| Process started | PROVEN | session `EXP-001-20261210-190926-7129` started (this report exists) |
| Reached expected screen | PROVEN | frame analysis: REAL_APP_CONTENT |
| Interaction completed | NOT_PROVEN | no interaction stage requested/ran |
| Expected visual produced | PROVEN | frame analysis: real app pixels painted |
| Exited normally | PROVEN | final status token: SUCCESS |

## Metrics

| Metric | Value |
|--------|-------|
| Engine-stage trace records | 61 |
| App-level API calls | see `api_calls.json` (authoritative inventory) |
| Frames Rendered | 2 |
| Execution Time | 535ms |
| Memory Peak | 66.75 MB |
| Errors | 0 |
| Warnings | 0 |

## API Trace Summary (engine-stage records by class)

| Class | Calls |
|-------|-------|
| `DalvikEngine` | 3 |
| `ExecutionEngine` | 55 |
| `TraceEngine` | 3 |

## Top Method Calls

| Method | Calls |
|--------|-------|
| `ExecutionEngine.stage_load_classes` | 18 |
| `ExecutionEngine.stage_capture_output` | 8 |
| `ExecutionEngine.trace_files` | 5 |
| `ExecutionEngine.stage_render_frame` | 4 |
| `DalvikEngine.execute_apk` | 3 |
| `ExecutionEngine.stage_initialize_runtime` | 3 |
| `TraceEngine.log_screenshot` | 2 |
| `ExecutionEngine.trace_export` | 2 |
| `ExecutionEngine.stage_parse_dex` | 2 |
| `ExecutionEngine.stage_execute_application_real_dalvik` | 2 |
| `ExecutionEngine.stage_load_apk` | 2 |
| `ExecutionEngine.stage_generate_reports` | 1 |
| `TraceEngine.start_session` | 1 |
| `ExecutionEngine.validation` | 1 |
| `ExecutionEngine.stage_execute_application` | 1 |
| `ExecutionEngine.phase_b_click` | 1 |
| `ExecutionEngine.lifecycle_verified` | 1 |
| `ExecutionEngine.lifecycle_source` | 1 |
| `ExecutionEngine.execution_source` | 1 |
| `ExecutionEngine.create_view_from_dalvik_result` | 1 |

## Screenshots

### Output Frame

- **File:** `/home/z/my-project/lane_int/miniandroid/evidence/coder06/v071_s37/regress_cpuspy/screenshot.png`
- **Resolution:** 1080x1920
- **Size:** 76.13 KB

![Screenshot](/home/z/my-project/lane_int/miniandroid/evidence/coder06/v071_s37/regress_cpuspy/screenshot.png)

## Session Info

- **Session ID:** `EXP-001-20261210-190926-7129`
- **Generated:** 2026-12-10 19:09:26 UTC
