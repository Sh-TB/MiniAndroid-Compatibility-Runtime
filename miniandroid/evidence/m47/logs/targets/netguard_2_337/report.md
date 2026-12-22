# MiniAndroid Execution Report

## Application

- **APK:** `/tmp/my-project/apk_cache/eu.faircode.netguard_2026080101.apk`
- **Package:** `eu.faircode.netguard`
- **Status:** SUCCESS (process-level) — see the §D Verification Checklist below

## Reproducibility

| Identity | Value |
|----------|-------|
| APK SHA-256 | `158b4308da0006298d22ed557adbff24b282fddeb1bc0b3468829a60f405a8c4` |
| Runtime version | 0.0.7.1 |
| Runtime commit | `933b895bcccdd97a8c25107afc83dd683e75aa11` |
| Command line | `/home/z/m47repo/miniandroid/build/miniandroid run /tmp/my-project/apk_cache/eu.faircode.netguard_2026080101.apk --execution-mode real-dalvik --width 1080 --height 1920 --frames 16 --max-seconds 25 -o /tmp/my-project/run/m47/targets/netguard_2_337` |
| Evidence quality | process-level (see §D Verification Checklist) |

## Execution Stages

| # | Stage | State | Detail |
|---|-------|-------|--------|
| 1 | `APK_DISCOVERY` | PASSED |  |
| 2 | `ZIP_INSPECTION` | PASSED |  |
| 3 | `MANIFEST_DECODE` | PASSED | eu.faircode.netguard |
| 4 | `RESOURCE_TABLE_DECODE` | PASSED | resources.arsc parsed (1401144 bytes) |
| 5 | `DEX_PARSE` | PASSED | 1 DEX file(s) |
| 6 | `CLASS_LOADING` | PASSED |  |
| 7 | `APP_INSTANTIATION` | PASSED | application bound (R341-APP law; 14788 instructions executed) |
| 8 | `APP_INITIALIZATION` | PASSED | application <init>/attach/onCreate executed |
| 9 | `ACTIVITY_RESOLUTION` | PASSED | eu.faircode.netguard.ActivityMain |
| 10 | `ACTIVITY_CONSTRUCTION` | PASSED | activity <init> + attachBaseContext (performLaunchActivity law) |
| 11 | `ACTIVITY_LIFECYCLE` | PASSED | onCreate/onStart/onResume executed as DEX bytecode (entry-time provenance) |
| 12 | `VIEW_CONSTRUCTION` | PASSED | content view tree built from DEX execution |
| 13 | `VIEW_MEASUREMENT` | PASSED | census: measure pass ran |
| 14 | `VIEW_LAYOUT` | PASSED | census: layout pass ran |
| 15 | `WINDOW_ATTACHMENT` | PASSED | census: authoritative window root resolved |
| 16 | `FIRST_RENDER` | PASSED | census: draw walk ran, app_draw_ops=5 |
| 17 | `FIRST_VISIBLE_FRAME` | PASSED | frame analysis: REAL_APP_CONTENT |
| 18 | `INTERACTION` | PARTIAL | interaction stages ran — see trace.jsonl interaction rows and frames/manifest.json for the per-gesture outcomes |

## §D Verification Checklist

| Item | Verdict | Basis |
|------|---------|-------|
| Process started | PROVEN | session `EXP-001-20261222-132620-0905` started (this report exists) |
| Reached expected screen | PROVEN | frame analysis: REAL_APP_CONTENT |
| Interaction completed | PROVEN | interaction stages ran (see trace.jsonl + frames/manifest.json) |
| Expected visual produced | PROVEN | frame analysis: real app pixels painted |
| Exited normally | PROVEN | final status token: SUCCESS |

## Metrics

| Metric | Value |
|--------|-------|
| Engine-stage trace records | 2044 |
| App-level API calls | see `api_calls.json` (authoritative inventory) |
| Frames Rendered | 17 |
| Execution Time | 8171ms |
| Memory Peak | 258.26 MB |
| Errors | 11 |
| Warnings | 0 |

## API Trace Summary (engine-stage records by class)

| Class | Calls |
|-------|-------|
| `DalvikEngine` | 3 |
| `ExecutionEngine` | 2027 |
| `TraceEngine` | 3 |
| `Unknown` | 11 |

## Top Method Calls

| Method | Calls |
|--------|-------|
| `ExecutionEngine.stage_load_classes` | 1941 |
| `ExecutionEngine.stage_render_frame` | 51 |
| `Unknown.Unknown` | 11 |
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

## Errors & Issues

### EXC-UNCAUGHT-TOP

- **Message:** [EXC-UNWIND] Ljava/lang/NullPointerException; unwound Landroidx/swiperefreshlayout/widget/SwipeRefreshLayout;.setEnabled invoke_pc=0x5 depth=5
- **Location:** `.`
- **Fatal:** No

### EXC-UNCAUGHT-TOP

- **Message:** [EXC-UNWIND] Ljava/lang/NullPointerException; unwound Landroidx/swiperefreshlayout/widget/SwipeRefreshLayout;.<init> invoke_pc=0xc6 depth=4
- **Location:** `.`
- **Fatal:** No

### EXC-UNCAUGHT-TOP

- **Message:** [EXC-UNWIND] Ljava/lang/NullPointerException; unwound Landroidx/appcompat/app/S;.z invoke_pc=0x17 depth=3
- **Location:** `.`
- **Fatal:** No

### EXC-UNCAUGHT-TOP

- **Message:** [EXC-UNWIND] Ljava/lang/NullPointerException; unwound Leu/faircode/netguard/ServiceSinkhole;.onCreate invoke_pc=0x9 depth=5
- **Location:** `.`
- **Fatal:** No

### EXC-UNCAUGHT-TOP

- **Message:** [EXC-UNWIND] Ljava/lang/NullPointerException; unwound Landroidx/core/content/c;.b invoke_pc=0x0 depth=4
- **Location:** `.`
- **Fatal:** No

### EXC-UNCAUGHT-TOP

- **Message:** [EXC-UNWIND] Ljava/lang/NullPointerException; unwound Leu/faircode/netguard/ServiceSinkhole;.onStartCommand invoke_pc=0x44 depth=5
- **Location:** `.`
- **Fatal:** No

### EXC-UNCAUGHT-TOP

- **Message:** [EXC-UNWIND] Ljava/lang/NullPointerException; unwound Landroidx/core/content/c;.b invoke_pc=0x0 depth=4
- **Location:** `.`
- **Fatal:** No

### EXC-UNCAUGHT-TOP

- **Message:** [EXC-UNWIND] Ljava/lang/NullPointerException; unwound Landroidx/core/content/e;.f invoke_pc=0x6 depth=3
- **Location:** `.`
- **Fatal:** No

### EXC-UNCAUGHT-TOP

- **Message:** [EXC-UNWIND] Ljava/lang/NullPointerException; unwound Landroidx/appcompat/widget/SwitchCompat;.<init> invoke_pc=0x29 depth=3
- **Location:** `.`
- **Fatal:** No

### EXC-UNCAUGHT-TOP

- **Message:** [EXC-UNWIND] Ljava/lang/NullPointerException; unwound Landroidx/appcompat/widget/SwitchCompat;.<init> invoke_pc=0x3 depth=2
- **Location:** `.`
- **Fatal:** No

### EXC-UNCAUGHT-TOP

- **Message:** [EXC-UNCAUGHT-TOP] Ljava/lang/NullPointerException; escaped the app boundary at Leu/faircode/netguard/ActivityMain;.onCreate invoke_pc=0x83 depth=1 [APP-BOUNDARY]
- **Location:** `.`
- **Fatal:** No

## Screenshots

### Output Frame

- **File:** `/tmp/my-project/run/m47/targets/netguard_2_337/screenshot.png`
- **Resolution:** 1080x1920
- **Size:** 38.85 KB

![Screenshot](/tmp/my-project/run/m47/targets/netguard_2_337/screenshot.png)

## Session Info

- **Session ID:** `EXP-001-20261222-132620-0905`
- **Generated:** 2026-12-22 13:26:28 UTC
