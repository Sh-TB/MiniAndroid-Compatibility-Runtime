# MiniAndroid Execution Report

## Application

- **APK:** `/tmp/my-project/apk_cache/io.github.yamin8000.dooz_24.apk`
- **Package:** `io.github.yamin8000.dooz`
- **Status:** SUCCESS (process-level) — see the §D Verification Checklist below

## Reproducibility

| Identity | Value |
|----------|-------|
| APK SHA-256 | `7ed504cfefd5b5fd84f6002efd93553bbac1e56e3308009d47ed455e7385ab80` |
| Runtime version | 0.0.7.1 |
| Runtime commit | `c2bdde00edeed8acb87871950e0f73f4614ee113` |
| Command line | `/home/z/m49repo/miniandroid/build/miniandroid run /tmp/my-project/apk_cache/io.github.yamin8000.dooz_24.apk --width 1080 --height 1920 --frames 16 --max-seconds 25 -o /tmp/my-project/run/m49/census_w3/io.github.yamin8000.dooz_24` |
| Evidence quality | process-level (see §D Verification Checklist) |

## Execution Stages

| # | Stage | State | Detail |
|---|-------|-------|--------|
| 1 | `APK_DISCOVERY` | PASSED |  |
| 2 | `ZIP_INSPECTION` | PASSED |  |
| 3 | `MANIFEST_DECODE` | PASSED | io.github.yamin8000.dooz |
| 4 | `RESOURCE_TABLE_DECODE` | PASSED | resources.arsc parsed (128780 bytes) |
| 5 | `DEX_PARSE` | PASSED | 1 DEX file(s) |
| 6 | `CLASS_LOADING` | PASSED |  |
| 7 | `APP_INSTANTIATION` | PASSED | application bound (R341-APP law; 448143 instructions executed) |
| 8 | `APP_INITIALIZATION` | PASSED | application <init>/attach/onCreate executed |
| 9 | `ACTIVITY_RESOLUTION` | PASSED | io.github.yamin8000.dooz.ui.MainActivity |
| 10 | `ACTIVITY_CONSTRUCTION` | PASSED | activity <init> + attachBaseContext (performLaunchActivity law) |
| 11 | `ACTIVITY_LIFECYCLE` | PASSED | onCreate/onStart/onResume executed as DEX bytecode (entry-time provenance) |
| 12 | `VIEW_CONSTRUCTION` | PASSED | content view tree built from DEX execution |
| 13 | `VIEW_MEASUREMENT` | PASSED | census: measure pass ran |
| 14 | `VIEW_LAYOUT` | PASSED | census: layout pass ran |
| 15 | `WINDOW_ATTACHMENT` | PASSED | census: authoritative window root resolved |
| 16 | `FIRST_RENDER` | PASSED | census: draw walk ran, app_draw_ops=931 |
| 17 | `FIRST_VISIBLE_FRAME` | PASSED | settled-frame upgrade: final analysis REAL_APP_CONTENT (the launch frame was provisional — F-NEW-232) |
| 18 | `INTERACTION` | PARTIAL | interaction stages ran — see trace.jsonl interaction rows and frames/manifest.json for the per-gesture outcomes |

## §D Verification Checklist

| Item | Verdict | Basis |
|------|---------|-------|
| Process started | PROVEN | session `EXP-001-20261223-140349-6870` started (this report exists) |
| Reached expected screen | PROVEN | frame analysis: REAL_APP_CONTENT |
| Interaction completed | PROVEN | interaction stages ran (see trace.jsonl + frames/manifest.json) |
| Expected visual produced | PROVEN | frame analysis: real app pixels painted |
| Exited normally | PROVEN | final status token: SUCCESS |

## Metrics

| Metric | Value |
|--------|-------|
| Engine-stage trace records | 3136 |
| App-level API calls | see `api_calls.json` (authoritative inventory) |
| Frames Rendered | 17 |
| Execution Time | 162463ms |
| Memory Peak | 241.15 MB |
| Errors | 6 |
| Warnings | 1 |

## API Trace Summary (engine-stage records by class)

| Class | Calls |
|-------|-------|
| `DalvikEngine` | 3 |
| `ExecutionEngine` | 3124 |
| `TraceEngine` | 3 |
| `Unknown` | 6 |

## Top Method Calls

| Method | Calls |
|--------|-------|
| `ExecutionEngine.stage_load_classes` | 3053 |
| `ExecutionEngine.stage_render_frame` | 34 |
| `ExecutionEngine.stage_capture_output` | 8 |
| `Unknown.Unknown` | 6 |
| `ExecutionEngine.trace_files` | 5 |
| `ExecutionEngine.stage_execute_application_real_dalvik` | 3 |
| `DalvikEngine.execute_apk` | 3 |
| `ExecutionEngine.stage_initialize_runtime` | 3 |
| `TraceEngine.log_screenshot` | 2 |
| `ExecutionEngine.trace_export` | 2 |
| `ExecutionEngine.stage_parse_dex` | 2 |
| `ExecutionEngine.stage_load_apk` | 2 |
| `ExecutionEngine.stage_frame_sequence` | 1 |
| `TraceEngine.start_session` | 1 |
| `ExecutionEngine.validation` | 1 |
| `ExecutionEngine.stage_generate_reports` | 1 |
| `ExecutionEngine.stage_execute_application` | 1 |
| `ExecutionEngine.phase_b_click` | 1 |
| `ExecutionEngine.lifecycle_verified` | 1 |
| `ExecutionEngine.lifecycle_source` | 1 |

## Errors & Issues

### EXC-UNCAUGHT-TOP

- **Message:** [EXC-UNWIND] La; unwound Lzs;.m invoke_pc=0x4a depth=17
- **Location:** `.`
- **Fatal:** No

### EXC-UNCAUGHT-TOP

- **Message:** [EXC-UNWIND] La; unwound Lte1;.f invoke_pc=0x4 depth=16
- **Location:** `.`
- **Fatal:** No

### EXC-UNCAUGHT-TOP

- **Message:** [EXC-UNWIND] La; unwound Lse1;.s invoke_pc=0x89 depth=15
- **Location:** `.`
- **Fatal:** No

### EXC-UNCAUGHT-TOP

- **Message:** [EXC-UNWIND] La; unwound Lg;.q invoke_pc=0x747 depth=13
- **Location:** `.`
- **Fatal:** No

### EXC-UNCAUGHT-TOP

- **Message:** [EXC-UNWIND] La; unwound Lg;.h invoke_pc=0x14c depth=12
- **Location:** `.`
- **Fatal:** No

### EXC-UNCAUGHT-TOP

- **Message:** [EXC-UNWIND] La; unwound Lat;.a invoke_pc=0x93 depth=10
- **Location:** `.`
- **Fatal:** No

## Screenshots

### Output Frame

- **File:** `/tmp/my-project/run/m49/census_w3/io.github.yamin8000.dooz_24/screenshot.png`
- **Resolution:** 1080x1920
- **Size:** 15.78 KB

![Screenshot](/tmp/my-project/run/m49/census_w3/io.github.yamin8000.dooz_24/screenshot.png)

## Session Info

- **Session ID:** `EXP-001-20261223-140349-6870`
- **Generated:** 2026-12-23 14:06:32 UTC
