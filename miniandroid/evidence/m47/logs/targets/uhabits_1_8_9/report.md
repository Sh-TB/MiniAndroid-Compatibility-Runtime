# MiniAndroid Execution Report

## Application

- **APK:** `/tmp/my-project/apk_cache/org.isoron.uhabits_10809.apk`
- **Package:** `org.isoron.uhabits`
- **Status:** PARTIAL SUCCESS (process-level) — see the §D Verification Checklist below

## Reproducibility

| Identity | Value |
|----------|-------|
| APK SHA-256 | `32abcbda3bdde040f2ea935130f77b2920bc317182e54a6dc87b45b575a395aa` |
| Runtime version | 0.0.7.1 |
| Runtime commit | `933b895bcccdd97a8c25107afc83dd683e75aa11` |
| Command line | `/home/z/m47repo/miniandroid/build/miniandroid run /tmp/my-project/apk_cache/org.isoron.uhabits_10809.apk --execution-mode real-dalvik --width 1080 --height 1920 --frames 16 --max-seconds 25 -o /tmp/my-project/run/m47/targets/uhabits_1_8_9` |
| Evidence quality | process-level (see §D Verification Checklist) |

## Execution Stages

| # | Stage | State | Detail |
|---|-------|-------|--------|
| 1 | `APK_DISCOVERY` | PASSED |  |
| 2 | `ZIP_INSPECTION` | PASSED |  |
| 3 | `MANIFEST_DECODE` | PASSED | org.isoron.uhabits |
| 4 | `RESOURCE_TABLE_DECODE` | PASSED | resources.arsc parsed (835920 bytes) |
| 5 | `DEX_PARSE` | PASSED | 1 DEX file(s) |
| 6 | `CLASS_LOADING` | PASSED |  |
| 7 | `APP_INSTANTIATION` | PASSED | application bound (R341-APP law; 9360 instructions executed) |
| 8 | `APP_INITIALIZATION` | PASSED | application <init>/attach/onCreate executed |
| 9 | `ACTIVITY_RESOLUTION` | PASSED | org.isoron.uhabits.activities.habits.list.ListHabitsActivity |
| 10 | `ACTIVITY_CONSTRUCTION` | PASSED | activity <init> + attachBaseContext (performLaunchActivity law) |
| 11 | `ACTIVITY_LIFECYCLE` | PASSED | onCreate/onStart/onResume executed as DEX bytecode (entry-time provenance) |
| 12 | `VIEW_CONSTRUCTION` | PASSED | content view tree built from DEX execution |
| 13 | `VIEW_MEASUREMENT` | PASSED | census: measure pass ran |
| 14 | `VIEW_LAYOUT` | PASSED | census: layout pass ran |
| 15 | `WINDOW_ATTACHMENT` | PASSED | census: authoritative window root resolved |
| 16 | `FIRST_RENDER` | PASSED | census: draw walk ran, app_draw_ops=0 |
| 17 | `FIRST_VISIBLE_FRAME` | PARTIAL | frame analysis: DEFAULT_BACKGROUND_ONLY |
| 18 | `INTERACTION` | PARTIAL | interaction stages ran — see trace.jsonl interaction rows and frames/manifest.json for the per-gesture outcomes |

## §D Verification Checklist

| Item | Verdict | Basis |
|------|---------|-------|
| Process started | PROVEN | session `EXP-001-20261222-132629-6389` started (this report exists) |
| Reached expected screen | NOT_PROVEN | frame analysis: DEFAULT_BACKGROUND_ONLY |
| Interaction completed | PROVEN | interaction stages ran (see trace.jsonl + frames/manifest.json) |
| Expected visual produced | NOT_PROVEN | frame analysis did not prove real app content |
| Exited normally | NOT_PROVEN | final status token: PARTIAL SUCCESS |

## Metrics

| Metric | Value |
|--------|-------|
| Engine-stage trace records | 3521 |
| App-level API calls | see `api_calls.json` (authoritative inventory) |
| Frames Rendered | 17 |
| Execution Time | 7031ms |
| Memory Peak | 281.79 MB |
| Errors | 13 |
| Warnings | 1 |

## API Trace Summary (engine-stage records by class)

| Class | Calls |
|-------|-------|
| `DalvikEngine` | 3 |
| `ExecutionEngine` | 3502 |
| `TraceEngine` | 3 |
| `Unknown` | 13 |

## Top Method Calls

| Method | Calls |
|--------|-------|
| `ExecutionEngine.stage_load_classes` | 3431 |
| `ExecutionEngine.stage_render_frame` | 34 |
| `Unknown.Unknown` | 13 |
| `ExecutionEngine.stage_capture_output` | 7 |
| `ExecutionEngine.trace_files` | 5 |
| `ExecutionEngine.stage_execute_application_real_dalvik` | 3 |
| `DalvikEngine.execute_apk` | 3 |
| `ExecutionEngine.stage_initialize_runtime` | 3 |
| `ExecutionEngine.create_view_from_dalvik_result` | 2 |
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

## Errors & Issues

### EXC-UNCAUGHT-TOP

- **Message:** [EXC-UNWIND] Ljava/lang/NullPointerException; unwound Lorg/isoron/uhabits/core/database/Repository;.getColumnNames invoke_pc=0x9 depth=12
- **Location:** `.`
- **Fatal:** No

### EXC-UNCAUGHT-TOP

- **Message:** [EXC-UNWIND] Ljava/lang/NullPointerException; unwound Lorg/isoron/uhabits/core/database/Repository;.buildSelectQuery invoke_pc=0x3 depth=11
- **Location:** `.`
- **Fatal:** No

### EXC-UNCAUGHT-TOP

- **Message:** [EXC-UNWIND] Ljava/lang/NullPointerException; unwound Lorg/isoron/uhabits/core/database/Repository;.findAll invoke_pc=0x7 depth=10
- **Location:** `.`
- **Fatal:** No

### EXC-UNCAUGHT-TOP

- **Message:** [EXC-UNWIND] Ljava/lang/NullPointerException; unwound Lorg/isoron/uhabits/core/models/sqlite/SQLiteHabitList;.loadRecords invoke_pc=0x14 depth=9
- **Location:** `.`
- **Fatal:** No

### EXC-UNCAUGHT-TOP

- **Message:** [EXC-UNWIND] Ljava/lang/NullPointerException; unwound Lorg/isoron/uhabits/HabitsApplication$onCreate$1;.doInBackground invoke_pc=0x6 depth=6
- **Location:** `.`
- **Fatal:** No

### EXC-UNCAUGHT-TOP

- **Message:** [EXC-UNWIND] Ljava/lang/NullPointerException; unwound Lorg/isoron/uhabits/tasks/AndroidTaskRunner$CustomAsyncTask;.doInBackground invoke_pc=0x8 depth=5
- **Location:** `.`
- **Fatal:** No

### EXC-UNCAUGHT-TOP

- **Message:** [EXC-UNWIND] Ljava/lang/NullPointerException; unwound Lorg/isoron/uhabits/tasks/AndroidTaskRunner$CustomAsyncTask;.doInBackground invoke_pc=0x2 depth=4
- **Location:** `.`
- **Fatal:** No

### EXC-UNCAUGHT-TOP

- **Message:** [EXC-UNWIND] Ljava/lang/NullPointerException; unwound Lorg/isoron/uhabits/tasks/AndroidTaskRunner;.execute invoke_pc=0xb depth=3
- **Location:** `.`
- **Fatal:** No

### EXC-UNCAUGHT-TOP

- **Message:** [EXC-UNWIND] Ljava/lang/IllegalArgumentException; unwound Lorg/isoron/uhabits/core/models/Timestamp;.plus invoke_pc=0xb depth=18
- **Location:** `.`
- **Fatal:** No

### EXC-UNCAUGHT-TOP

- **Message:** [EXC-UNWIND] Ljava/lang/IllegalArgumentException; unwound Lorg/isoron/uhabits/core/models/Timestamp;.minus invoke_pc=0x1 depth=17
- **Location:** `.`
- **Fatal:** No

### EXC-UNCAUGHT-TOP

- **Message:** [EXC-UNWIND] Ljava/lang/IllegalArgumentException; unwound Lorg/isoron/uhabits/tasks/AndroidTaskRunner$CustomAsyncTask;.doInBackground invoke_pc=0x8 depth=15
- **Location:** `.`
- **Fatal:** No

### EXC-UNCAUGHT-TOP

- **Message:** [EXC-UNWIND] Ljava/lang/IllegalArgumentException; unwound Lorg/isoron/uhabits/tasks/AndroidTaskRunner$CustomAsyncTask;.doInBackground invoke_pc=0x2 depth=14
- **Location:** `.`
- **Fatal:** No

### EXC-UNCAUGHT-TOP

- **Message:** [EXC-UNWIND] Ljava/lang/IllegalArgumentException; unwound Lorg/isoron/uhabits/tasks/AndroidTaskRunner;.execute invoke_pc=0xb depth=13
- **Location:** `.`
- **Fatal:** No

## Screenshots

### Output Frame

- **File:** `/tmp/my-project/run/m47/targets/uhabits_1_8_9/screenshot.png`
- **Resolution:** 1080x1920
- **Size:** 10.11 KB

![Screenshot](/tmp/my-project/run/m47/targets/uhabits_1_8_9/screenshot.png)

## Session Info

- **Session ID:** `EXP-001-20261222-132629-6389`
- **Generated:** 2026-12-22 13:26:36 UTC
