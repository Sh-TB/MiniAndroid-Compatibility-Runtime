# MiniAndroid Execution Report

## Application

- **APK:** `/home/z/my-project/run/m49/probes/m49geo_probe.apk`
- **Package:** `com.example.m49geo`
- **Status:** PARTIAL SUCCESS (process-level) — see the §D Verification Checklist below

## Reproducibility

| Identity | Value |
|----------|-------|
| APK SHA-256 | `d942870cd3805d70d55a157193fc32af8bf93f868a88063a443152e3cb18004a` |
| Runtime version | 0.0.7.1 |
| Runtime commit | `0b104aa81add6618d69c90fd087ecf9229b045c0` |
| Command line | `/home/z/m49repo/miniandroid/build/miniandroid run /home/z/my-project/run/m49/probes/m49geo_probe.apk --width 1080 --height 1920 --frames 8 --max-seconds 15 -o /home/z/my-project/run/m49/probe_geo2` |
| Evidence quality | process-level (see §D Verification Checklist) |

## Execution Stages

| # | Stage | State | Detail |
|---|-------|-------|--------|
| 1 | `APK_DISCOVERY` | PASSED |  |
| 2 | `ZIP_INSPECTION` | PASSED |  |
| 3 | `MANIFEST_DECODE` | PASSED | com.example.m49geo |
| 4 | `RESOURCE_TABLE_DECODE` | PASSED | resources.arsc parsed (564 bytes) |
| 5 | `DEX_PARSE` | PASSED | 1 DEX file(s) |
| 6 | `CLASS_LOADING` | PASSED |  |
| 7 | `APP_INSTANTIATION` | PASSED | application bound (R341-APP law; 971 instructions executed) |
| 8 | `APP_INITIALIZATION` | PASSED | application <init>/attach/onCreate executed |
| 9 | `ACTIVITY_RESOLUTION` | PASSED | com.example.m49geo.GeoActivity |
| 10 | `ACTIVITY_CONSTRUCTION` | PASSED | activity <init> + attachBaseContext (performLaunchActivity law) |
| 11 | `ACTIVITY_LIFECYCLE` | PASSED | onCreate/onStart/onResume executed as DEX bytecode (entry-time provenance) |
| 12 | `VIEW_CONSTRUCTION` | PASSED | content view tree built from DEX execution |
| 13 | `VIEW_MEASUREMENT` | PARTIAL | content view exists; no measure pass recorded (census) |
| 14 | `VIEW_LAYOUT` | PARTIAL | content view exists; no layout pass recorded (census) |
| 15 | `WINDOW_ATTACHMENT` | PARTIAL | content view present; authoritative root not resolved |
| 16 | `FIRST_RENDER` | PARTIAL | render stage passed; census recorded no draw walk |
| 17 | `FIRST_VISIBLE_FRAME` | PARTIAL | frame analysis: NO_ROOT |
| 18 | `INTERACTION` | PARTIAL | interaction stages ran — see trace.jsonl interaction rows and frames/manifest.json for the per-gesture outcomes |

## §D Verification Checklist

| Item | Verdict | Basis |
|------|---------|-------|
| Process started | PROVEN | session `EXP-001-20261223-111417-0058` started (this report exists) |
| Reached expected screen | NOT_PROVEN | frame analysis: NO_ROOT |
| Interaction completed | PROVEN | interaction stages ran (see trace.jsonl + frames/manifest.json) |
| Expected visual produced | NOT_PROVEN | frame analysis did not prove real app content |
| Exited normally | NOT_PROVEN | final status token: PARTIAL SUCCESS |

## Metrics

| Metric | Value |
|--------|-------|
| Engine-stage trace records | 62 |
| App-level API calls | see `api_calls.json` (authoritative inventory) |
| Frames Rendered | 9 |
| Execution Time | 2071ms |
| Memory Peak | 63.47 MB |
| Errors | 0 |
| Warnings | 10 |

## API Trace Summary (engine-stage records by class)

| Class | Calls |
|-------|-------|
| `DalvikEngine` | 3 |
| `ExecutionEngine` | 56 |
| `TraceEngine` | 3 |

## Top Method Calls

| Method | Calls |
|--------|-------|
| `ExecutionEngine.stage_render_frame` | 18 |
| `ExecutionEngine.stage_capture_output` | 7 |
| `ExecutionEngine.trace_files` | 5 |
| `ExecutionEngine.stage_load_classes` | 4 |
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

- **File:** `/home/z/my-project/run/m49/probe_geo2/screenshot.png`
- **Resolution:** 1080x1920
- **Size:** 10.11 KB

![Screenshot](/home/z/my-project/run/m49/probe_geo2/screenshot.png)

## Session Info

- **Session ID:** `EXP-001-20261223-111417-0058`
- **Generated:** 2026-12-23 11:14:19 UTC
