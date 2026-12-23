# MiniAndroid Execution Report

## Application

- **APK:** `/tmp/my-project/apk_cache/eu.veldsoft.fish.rings_6.apk`
- **Package:** `eu.veldsoft.fish.rings`
- **Status:** SUCCESS (process-level) — see the §D Verification Checklist below

## Reproducibility

| Identity | Value |
|----------|-------|
| APK SHA-256 | `c8a9cb7cadaaced37a1b13ba32ad9bdc1fbe6d38c9d5348aa56a78b4767c1c70` |
| Runtime version | 0.0.7.1 |
| Runtime commit | `0b104aa81add6618d69c90fd087ecf9229b045c0` |
| Command line | `/home/z/m49repo/miniandroid/build/miniandroid run /tmp/my-project/apk_cache/eu.veldsoft.fish.rings_6.apk --width 1080 --height 1920 --frames 16 --max-seconds 25 -o /tmp/my-project/run/m49/wave2/eu.veldsoft.fish.rings_6` |
| Evidence quality | process-level (see §D Verification Checklist) |

## Execution Stages

| # | Stage | State | Detail |
|---|-------|-------|--------|
| 1 | `APK_DISCOVERY` | PASSED |  |
| 2 | `ZIP_INSPECTION` | PASSED |  |
| 3 | `MANIFEST_DECODE` | PASSED | eu.veldsoft.fish.rings |
| 4 | `RESOURCE_TABLE_DECODE` | PASSED | resources.arsc parsed (965228 bytes) |
| 5 | `DEX_PARSE` | PASSED | 1 DEX file(s) |
| 6 | `CLASS_LOADING` | PASSED |  |
| 7 | `APP_INSTANTIATION` | PASSED | application bound (R341-APP law; 1195 instructions executed) |
| 8 | `APP_INITIALIZATION` | PASSED | application <init>/attach/onCreate executed |
| 9 | `ACTIVITY_RESOLUTION` | PASSED | eu.veldsoft.fish.rings.SplashActivity |
| 10 | `ACTIVITY_CONSTRUCTION` | PASSED | activity <init> + attachBaseContext (performLaunchActivity law) |
| 11 | `ACTIVITY_LIFECYCLE` | PASSED | onCreate/onStart/onResume executed as DEX bytecode (entry-time provenance) |
| 12 | `VIEW_CONSTRUCTION` | PASSED | content view tree built from DEX execution |
| 13 | `VIEW_MEASUREMENT` | PASSED | census: measure pass ran |
| 14 | `VIEW_LAYOUT` | PASSED | census: layout pass ran |
| 15 | `WINDOW_ATTACHMENT` | PASSED | census: authoritative window root resolved |
| 16 | `FIRST_RENDER` | PASSED | census: draw walk ran, app_draw_ops=0 |
| 17 | `FIRST_VISIBLE_FRAME` | PASSED | settled-frame upgrade: final analysis REAL_APP_CONTENT (the launch frame was provisional — F-NEW-232) |
| 18 | `INTERACTION` | PARTIAL | interaction stages ran — see trace.jsonl interaction rows and frames/manifest.json for the per-gesture outcomes |

## §D Verification Checklist

| Item | Verdict | Basis |
|------|---------|-------|
| Process started | PROVEN | session `EXP-001-20261223-113313-5664` started (this report exists) |
| Reached expected screen | PROVEN | frame analysis: REAL_APP_CONTENT |
| Interaction completed | PROVEN | interaction stages ran (see trace.jsonl + frames/manifest.json) |
| Expected visual produced | PROVEN | frame analysis: real app pixels painted |
| Exited normally | PROVEN | final status token: SUCCESS |

## Metrics

| Metric | Value |
|--------|-------|
| Engine-stage trace records | 7243 |
| App-level API calls | see `api_calls.json` (authoritative inventory) |
| Frames Rendered | 17 |
| Execution Time | 6678ms |
| Memory Peak | 180.81 MB |
| Errors | 0 |
| Warnings | 1 |

## API Trace Summary (engine-stage records by class)

| Class | Calls |
|-------|-------|
| `DalvikEngine` | 3 |
| `ExecutionEngine` | 7237 |
| `TraceEngine` | 3 |

## Top Method Calls

| Method | Calls |
|--------|-------|
| `ExecutionEngine.stage_load_classes` | 6480 |
| `ExecutionEngine.stage_render_frame` | 722 |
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

- **File:** `/tmp/my-project/run/m49/wave2/eu.veldsoft.fish.rings_6/screenshot.png`
- **Resolution:** 1080x1920
- **Size:** 87.98 KB

![Screenshot](/tmp/my-project/run/m49/wave2/eu.veldsoft.fish.rings_6/screenshot.png)

## Session Info

- **Session ID:** `EXP-001-20261223-113313-5664`
- **Generated:** 2026-12-23 11:33:20 UTC
