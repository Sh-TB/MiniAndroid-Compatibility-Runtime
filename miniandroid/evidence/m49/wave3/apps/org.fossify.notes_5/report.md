# MiniAndroid Execution Report

## Application

- **APK:** `/tmp/my-project/apk_cache/org.fossify.notes_5.apk`
- **Package:** `org.fossify.notes`
- **Status:** SUCCESS (process-level) — see the §D Verification Checklist below

## Reproducibility

| Identity | Value |
|----------|-------|
| APK SHA-256 | `1297ee7e890bcb2b40ae41585a4f7e41b8d1812c5d93ac18b7a87640d6c7fdcd` |
| Runtime version | 0.0.7.1 |
| Runtime commit | `c2bdde00edeed8acb87871950e0f73f4614ee113` |
| Command line | `/home/z/m49repo/miniandroid/build/miniandroid run /tmp/my-project/apk_cache/org.fossify.notes_5.apk --width 1080 --height 1920 --frames 16 --max-seconds 25 -o /tmp/my-project/run/m49/census_w3/org.fossify.notes_5` |
| Evidence quality | process-level (see §D Verification Checklist) |

## Execution Stages

| # | Stage | State | Detail |
|---|-------|-------|--------|
| 1 | `APK_DISCOVERY` | PASSED |  |
| 2 | `ZIP_INSPECTION` | PASSED |  |
| 3 | `MANIFEST_DECODE` | PASSED | org.fossify.notes |
| 4 | `RESOURCE_TABLE_DECODE` | PASSED | resources.arsc parsed (5133064 bytes) |
| 5 | `DEX_PARSE` | PASSED | 1 DEX file(s) |
| 6 | `CLASS_LOADING` | PASSED |  |
| 7 | `APP_INSTANTIATION` | PASSED | application bound (R341-APP law; 15006 instructions executed) |
| 8 | `APP_INITIALIZATION` | PASSED | application <init>/attach/onCreate executed |
| 9 | `ACTIVITY_RESOLUTION` | PASSED | org.fossify.notes.activities.SplashActivity |
| 10 | `ACTIVITY_CONSTRUCTION` | PASSED | activity <init> + attachBaseContext (performLaunchActivity law) |
| 11 | `ACTIVITY_LIFECYCLE` | PASSED | onCreate/onStart/onResume executed as DEX bytecode (entry-time provenance) |
| 12 | `VIEW_CONSTRUCTION` | PASSED | content view tree built from DEX execution |
| 13 | `VIEW_MEASUREMENT` | PARTIAL | content view exists; no measure pass recorded (census) |
| 14 | `VIEW_LAYOUT` | PARTIAL | content view exists; no layout pass recorded (census) |
| 15 | `WINDOW_ATTACHMENT` | PARTIAL | content view present; authoritative root not resolved |
| 16 | `FIRST_RENDER` | PARTIAL | render stage passed; census recorded no draw walk |
| 17 | `FIRST_VISIBLE_FRAME` | PASSED | settled-frame upgrade: final analysis REAL_APP_CONTENT (the launch frame was provisional — F-NEW-232) |
| 18 | `INTERACTION` | PARTIAL | interaction stages ran — see trace.jsonl interaction rows and frames/manifest.json for the per-gesture outcomes |

## §D Verification Checklist

| Item | Verdict | Basis |
|------|---------|-------|
| Process started | PROVEN | session `EXP-001-20261223-140854-5047` started (this report exists) |
| Reached expected screen | PROVEN | frame analysis: REAL_APP_CONTENT |
| Interaction completed | PROVEN | interaction stages ran (see trace.jsonl + frames/manifest.json) |
| Expected visual produced | PROVEN | frame analysis: real app pixels painted |
| Exited normally | PROVEN | final status token: SUCCESS |

## Metrics

| Metric | Value |
|--------|-------|
| Engine-stage trace records | 5019 |
| App-level API calls | see `api_calls.json` (authoritative inventory) |
| Frames Rendered | 17 |
| Execution Time | 7867ms |
| Memory Peak | 205.01 MB |
| Errors | 0 |
| Warnings | 2 |

## API Trace Summary (engine-stage records by class)

| Class | Calls |
|-------|-------|
| `DalvikEngine` | 3 |
| `ExecutionEngine` | 5013 |
| `TraceEngine` | 3 |

## Top Method Calls

| Method | Calls |
|--------|-------|
| `ExecutionEngine.stage_load_classes` | 4944 |
| `ExecutionEngine.stage_render_frame` | 34 |
| `ExecutionEngine.stage_capture_output` | 8 |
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

- **File:** `/tmp/my-project/run/m49/census_w3/org.fossify.notes_5/screenshot.png`
- **Resolution:** 1080x1920
- **Size:** 10.11 KB

![Screenshot](/tmp/my-project/run/m49/census_w3/org.fossify.notes_5/screenshot.png)

## Session Info

- **Session ID:** `EXP-001-20261223-140854-5047`
- **Generated:** 2026-12-23 14:09:02 UTC
