# MiniAndroid Execution Report

## Application

- **APK:** `/tmp/my-project/apk_cache/org.anothermonitor_10.apk`
- **Package:** `org.anothermonitor`
- **Status:** SUCCESS (process-level) — see the §D Verification Checklist below

## Reproducibility

| Identity | Value |
|----------|-------|
| APK SHA-256 | `95fa902b33221488b3a76950bbe402cd4fe503727dcd54a5d3fa38b988c3bfb3` |
| Runtime version | 0.0.7.1 |
| Runtime commit | `933b895bcccdd97a8c25107afc83dd683e75aa11` |
| Command line | `/home/z/m47repo/miniandroid/build/miniandroid run /tmp/my-project/apk_cache/org.anothermonitor_10.apk --width 1080 --height 1920 --frames 40 --max-seconds 60 -o /tmp/my-project/run/m47/am06/frames40` |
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
| 7 | `APP_INSTANTIATION` | PASSED | application bound (R341-APP law; 1042 instructions executed) |
| 8 | `APP_INITIALIZATION` | PASSED | application <init>/attach/onCreate executed |
| 9 | `ACTIVITY_RESOLUTION` | PASSED | org.anothermonitor.ActivityMain |
| 10 | `ACTIVITY_CONSTRUCTION` | PASSED | activity <init> + attachBaseContext (performLaunchActivity law) |
| 11 | `ACTIVITY_LIFECYCLE` | PASSED | onCreate/onStart/onResume executed as DEX bytecode (entry-time provenance) |
| 12 | `VIEW_CONSTRUCTION` | PASSED | content view tree built from DEX execution |
| 13 | `VIEW_MEASUREMENT` | PASSED | census: measure pass ran |
| 14 | `VIEW_LAYOUT` | PASSED | census: layout pass ran |
| 15 | `WINDOW_ATTACHMENT` | PASSED | census: authoritative window root resolved |
| 16 | `FIRST_RENDER` | PASSED | census: draw walk ran, app_draw_ops=16 |
| 17 | `FIRST_VISIBLE_FRAME` | PASSED | frame analysis: REAL_APP_CONTENT |
| 18 | `INTERACTION` | PARTIAL | interaction stages ran — see trace.jsonl interaction rows and frames/manifest.json for the per-gesture outcomes |

## §D Verification Checklist

| Item | Verdict | Basis |
|------|---------|-------|
| Process started | PROVEN | session `EXP-001-20261222-130946-3706` started (this report exists) |
| Reached expected screen | PROVEN | frame analysis: REAL_APP_CONTENT |
| Interaction completed | PROVEN | interaction stages ran (see trace.jsonl + frames/manifest.json) |
| Expected visual produced | PROVEN | frame analysis: real app pixels painted |
| Exited normally | PROVEN | final status token: SUCCESS |

## Metrics

| Metric | Value |
|--------|-------|
| Engine-stage trace records | 1695 |
| App-level API calls | see `api_calls.json` (authoritative inventory) |
| Frames Rendered | 41 |
| Execution Time | 14035ms |
| Memory Peak | 238.11 MB |
| Errors | 0 |
| Warnings | 0 |

## API Trace Summary (engine-stage records by class)

| Class | Calls |
|-------|-------|
| `DalvikEngine` | 3 |
| `ExecutionEngine` | 1689 |
| `TraceEngine` | 3 |

## Top Method Calls

| Method | Calls |
|--------|-------|
| `ExecutionEngine.stage_load_classes` | 1396 |
| `ExecutionEngine.stage_render_frame` | 259 |
| `ExecutionEngine.stage_capture_output` | 6 |
| `ExecutionEngine.trace_files` | 5 |
| `ExecutionEngine.stage_execute_application_real_dalvik` | 3 |
| `DalvikEngine.execute_apk` | 3 |
| `ExecutionEngine.stage_initialize_runtime` | 3 |
| `ExecutionEngine.create_view_from_dalvik_result` | 2 |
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

## Screenshots

### Output Frame

- **File:** `/tmp/my-project/run/m47/am06/frames40/screenshot.png`
- **Resolution:** 1080x1920
- **Size:** 119.26 KB

![Screenshot](/tmp/my-project/run/m47/am06/frames40/screenshot.png)

## Session Info

- **Session ID:** `EXP-001-20261222-130946-3706`
- **Generated:** 2026-12-22 13:10:00 UTC
