# MiniAndroid Execution Report

## Application

- **APK:** `/tmp/my-project/apk_cache/ch.blinkenlights.android.vanilla_13200.apk`
- **Package:** `ch.blinkenlights.android.vanilla`
- **Status:** SUCCESS (process-level) — see the §D Verification Checklist below

## Reproducibility

| Identity | Value |
|----------|-------|
| APK SHA-256 | `0150f08387032ed3d5a5952dbe13646bff2878f01c2c9267e6dc32ecb8747003` |
| Runtime version | 0.0.7.1 |
| Runtime commit | `49248eae8a888bfd82b148c799205253c848a1a1` |
| Command line | `/home/z/m46repo/miniandroid/build/miniandroid run /tmp/my-project/apk_cache/ch.blinkenlights.android.vanilla_13200.apk --execution-mode real-dalvik --width 1080 --height 1920 --frames 16 --max-seconds 25 -o /tmp/my-project/run/m46/targets/vanilla_music` |
| Evidence quality | process-level (see §D Verification Checklist) |

## Execution Stages

| # | Stage | State | Detail |
|---|-------|-------|--------|
| 1 | `APK_DISCOVERY` | PASSED |  |
| 2 | `ZIP_INSPECTION` | PASSED |  |
| 3 | `MANIFEST_DECODE` | PASSED | ch.blinkenlights.android.vanilla |
| 4 | `RESOURCE_TABLE_DECODE` | PASSED | resources.arsc parsed (1475008 bytes) |
| 5 | `DEX_PARSE` | PASSED | 1 DEX file(s) |
| 6 | `CLASS_LOADING` | PASSED |  |
| 7 | `APP_INSTANTIATION` | PASSED | application bound (R341-APP law; 2330 instructions executed) |
| 8 | `APP_INITIALIZATION` | PASSED | application <init>/attach/onCreate executed |
| 9 | `ACTIVITY_RESOLUTION` | PASSED | ch.blinkenlights.android.vanilla.LibraryActivity |
| 10 | `ACTIVITY_CONSTRUCTION` | PASSED | activity <init> + attachBaseContext (performLaunchActivity law) |
| 11 | `ACTIVITY_LIFECYCLE` | PASSED | onCreate/onStart/onResume executed as DEX bytecode (entry-time provenance) |
| 12 | `VIEW_CONSTRUCTION` | PASSED | content view tree built from DEX execution |
| 13 | `VIEW_MEASUREMENT` | PASSED | census: measure pass ran |
| 14 | `VIEW_LAYOUT` | PASSED | census: layout pass ran |
| 15 | `WINDOW_ATTACHMENT` | PASSED | census: authoritative window root resolved |
| 16 | `FIRST_RENDER` | PASSED | census: draw walk ran, app_draw_ops=11 |
| 17 | `FIRST_VISIBLE_FRAME` | PASSED | frame analysis: REAL_APP_CONTENT |
| 18 | `INTERACTION` | PARTIAL | interaction stages ran — see trace.jsonl interaction rows and frames/manifest.json for the per-gesture outcomes |

## §D Verification Checklist

| Item | Verdict | Basis |
|------|---------|-------|
| Process started | PROVEN | session `EXP-001-20261221-214202-3678` started (this report exists) |
| Reached expected screen | PROVEN | frame analysis: REAL_APP_CONTENT |
| Interaction completed | PROVEN | interaction stages ran (see trace.jsonl + frames/manifest.json) |
| Expected visual produced | PROVEN | frame analysis: real app pixels painted |
| Exited normally | PROVEN | final status token: SUCCESS |

## Metrics

| Metric | Value |
|--------|-------|
| Engine-stage trace records | 2700 |
| App-level API calls | see `api_calls.json` (authoritative inventory) |
| Frames Rendered | 17 |
| Execution Time | 5502ms |
| Memory Peak | 263.16 MB |
| Errors | 7 |
| Warnings | 0 |

## API Trace Summary (engine-stage records by class)

| Class | Calls |
|-------|-------|
| `DalvikEngine` | 3 |
| `ExecutionEngine` | 2687 |
| `TraceEngine` | 3 |
| `Unknown` | 7 |

## Top Method Calls

| Method | Calls |
|--------|-------|
| `ExecutionEngine.stage_load_classes` | 2534 |
| `ExecutionEngine.stage_render_frame` | 119 |
| `Unknown.Unknown` | 7 |
| `ExecutionEngine.stage_capture_output` | 6 |
| `ExecutionEngine.trace_files` | 5 |
| `ExecutionEngine.stage_execute_application_real_dalvik` | 3 |
| `DalvikEngine.execute_apk` | 3 |
| `ExecutionEngine.stage_initialize_runtime` | 3 |
| `ExecutionEngine.create_view_from_dalvik_result` | 2 |
| `TraceEngine.log_screenshot` | 2 |
| `ExecutionEngine.trace_export` | 2 |
| `ExecutionEngine.stage_load_apk` | 2 |
| `ExecutionEngine.stage_parse_dex` | 2 |
| `ExecutionEngine.stage_generate_reports` | 1 |
| `TraceEngine.start_session` | 1 |
| `ExecutionEngine.validation` | 1 |
| `ExecutionEngine.stage_frame_sequence` | 1 |
| `ExecutionEngine.stage_execute_application` | 1 |
| `ExecutionEngine.phase_b_click` | 1 |
| `ExecutionEngine.lifecycle_verified` | 1 |

## Errors & Issues

### EXC-UNCAUGHT-TOP

- **Message:** [EXC-UNCAUGHT-TOP] Ljava/lang/NullPointerException; escaped the app boundary at Lch/blinkenlights/android/vanilla/LibraryActivity;.onCreate invoke_pc=0x54 depth=1 [APP-BOUNDARY]
- **Location:** `.`
- **Fatal:** No

### EXC-UNCAUGHT-TOP

- **Message:** [EXC-UNCAUGHT-TOP] Ljava/lang/NullPointerException; escaped the app boundary at Lch/blinkenlights/android/vanilla/LibraryActivity;.onCreate invoke_pc=0x59 depth=1 [APP-BOUNDARY]
- **Location:** `.`
- **Fatal:** No

### EXC-UNCAUGHT-TOP

- **Message:** [EXC-UNWIND] Ljava/lang/NullPointerException; unwound Lch/blinkenlights/android/vanilla/PlaybackActivity;.onCreateOptionsMenu invoke_pc=0xe depth=5
- **Location:** `.`
- **Fatal:** No

### EXC-UNCAUGHT-TOP

- **Message:** [EXC-UNWIND] Ljava/lang/NullPointerException; unwound Lch/blinkenlights/android/vanilla/SlidingPlaybackActivity;.onCreateOptionsMenu invoke_pc=0x0 depth=4
- **Location:** `.`
- **Fatal:** No

### EXC-UNCAUGHT-TOP

- **Message:** [EXC-UNWIND] Ljava/lang/NullPointerException; unwound Lch/blinkenlights/android/vanilla/LibraryActivity;.onCreateOptionsMenu invoke_pc=0x0 depth=3
- **Location:** `.`
- **Fatal:** No

### EXC-UNCAUGHT-TOP

- **Message:** [EXC-UNWIND] Ljava/lang/NullPointerException; unwound Lch/blinkenlights/android/vanilla/BottomBarControls;.enableOptionsMenu invoke_pc=0x34 depth=2
- **Location:** `.`
- **Fatal:** No

### EXC-UNCAUGHT-TOP

- **Message:** [EXC-UNCAUGHT-TOP] Ljava/lang/NullPointerException; escaped the app boundary at Lch/blinkenlights/android/vanilla/LibraryActivity;.onCreate invoke_pc=0x5e depth=1 [APP-BOUNDARY]
- **Location:** `.`
- **Fatal:** No

## Screenshots

### Output Frame

- **File:** `/tmp/my-project/run/m46/targets/vanilla_music/screenshot.png`
- **Resolution:** 1080x1920
- **Size:** 23.21 KB

![Screenshot](/tmp/my-project/run/m46/targets/vanilla_music/screenshot.png)

## Session Info

- **Session ID:** `EXP-001-20261221-214202-3678`
- **Generated:** 2026-12-21 21:42:08 UTC
