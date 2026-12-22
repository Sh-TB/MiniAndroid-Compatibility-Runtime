# MiniAndroid Execution Report

## Application

- **APK:** `/tmp/my-project/apk_cache/org.proninyaroslav.libretorrent_9000354.apk`
- **Package:** `org.proninyaroslav.libretorrent`
- **Status:** PARTIAL SUCCESS (process-level) — see the §D Verification Checklist below

## Reproducibility

| Identity | Value |
|----------|-------|
| APK SHA-256 | `5276cc6abd6bb28f7fb22b81b8db8c6ad459b08380c97ddd252f4662f848b774` |
| Runtime version | 0.0.7.1 |
| Runtime commit | `933b895bcccdd97a8c25107afc83dd683e75aa11` |
| Command line | `/home/z/m47repo/miniandroid/build/miniandroid run /tmp/my-project/apk_cache/org.proninyaroslav.libretorrent_9000354.apk --execution-mode real-dalvik --width 1080 --height 1920 --frames 16 --max-seconds 25 -o /tmp/my-project/run/m47/targets/libretorrent_4_1_1` |
| Evidence quality | process-level (see §D Verification Checklist) |

## Execution Stages

| # | Stage | State | Detail |
|---|-------|-------|--------|
| 1 | `APK_DISCOVERY` | PASSED |  |
| 2 | `ZIP_INSPECTION` | PASSED |  |
| 3 | `MANIFEST_DECODE` | PASSED | org.proninyaroslav.libretorrent |
| 4 | `RESOURCE_TABLE_DECODE` | PASSED | resources.arsc parsed (2803048 bytes) |
| 5 | `DEX_PARSE` | PASSED | 2 DEX file(s) |
| 6 | `CLASS_LOADING` | PASSED |  |
| 7 | `APP_INSTANTIATION` | PASSED | application bound (R341-APP law; 24346 instructions executed) |
| 8 | `APP_INITIALIZATION` | PASSED | application <init>/attach/onCreate executed |
| 9 | `ACTIVITY_RESOLUTION` | PASSED | org.proninyaroslav.libretorrent.MainActivity |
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
| Process started | PROVEN | session `EXP-001-20261222-132611-4928` started (this report exists) |
| Reached expected screen | NOT_PROVEN | frame analysis: DEFAULT_BACKGROUND_ONLY |
| Interaction completed | PROVEN | interaction stages ran (see trace.jsonl + frames/manifest.json) |
| Expected visual produced | NOT_PROVEN | frame analysis did not prove real app content |
| Exited normally | NOT_PROVEN | final status token: PARTIAL SUCCESS |

## Metrics

| Metric | Value |
|--------|-------|
| Engine-stage trace records | 4605 |
| App-level API calls | see `api_calls.json` (authoritative inventory) |
| Frames Rendered | 17 |
| Execution Time | 7908ms |
| Memory Peak | 371.21 MB |
| Errors | 17 |
| Warnings | 1 |

## API Trace Summary (engine-stage records by class)

| Class | Calls |
|-------|-------|
| `DalvikEngine` | 3 |
| `ExecutionEngine` | 4582 |
| `TraceEngine` | 3 |
| `Unknown` | 17 |

## Top Method Calls

| Method | Calls |
|--------|-------|
| `ExecutionEngine.stage_load_classes` | 4512 |
| `ExecutionEngine.stage_render_frame` | 34 |
| `Unknown.Unknown` | 17 |
| `ExecutionEngine.stage_capture_output` | 7 |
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

- **Message:** [EXC-UNWIND] Ljava/lang/NullPointerException; unwound Lorg/acra/config/MailSenderConfiguration;.<init> invoke_pc=0x1c depth=3
- **Location:** `.`
- **Fatal:** No

### EXC-UNCAUGHT-TOP

- **Message:** [EXC-UNWIND] Ljava/lang/NullPointerException; unwound Lorg/proninyaroslav/libretorrent/MainApplication;.onCreate invoke_pc=0xb8 depth=2
- **Location:** `.`
- **Fatal:** No

### EXC-UNCAUGHT-TOP

- **Message:** [EXC-UNCAUGHT-TOP] Ljava/lang/NullPointerException; escaped the app boundary at <unknown>.<unknown> invoke_pc=0x0 depth=1 [APP-BOUNDARY]
- **Location:** `.`
- **Fatal:** No

### EXC-UNCAUGHT-TOP

- **Message:** [EXC-UNCAUGHT-TOP] Ljava/lang/NullPointerException; escaped the app boundary at Lorg/proninyaroslav/libretorrent/MainActivity;.onCreate invoke_pc=0x29 depth=1 [APP-BOUNDARY]
- **Location:** `.`
- **Fatal:** No

### EXC-UNCAUGHT-TOP

- **Message:** [EXC-UNWIND] Ljava/lang/ArrayIndexOutOfBoundsException; unwound Lorg/libtorrent4j/alerts/AlertType;.<clinit> invoke_pc=0x661 depth=13
- **Location:** `.`
- **Fatal:** No

### EXC-UNCAUGHT-TOP

- **Message:** [EXC-UNWIND] Ljava/lang/ArrayIndexOutOfBoundsException; unwound Lorg/libtorrent4j/SessionManager;.<clinit> invoke_pc=0x0 depth=12
- **Location:** `.`
- **Fatal:** No

### EXC-UNCAUGHT-TOP

- **Message:** [EXC-UNWIND] Ljava/lang/ArrayIndexOutOfBoundsException; unwound Lorg/proninyaroslav/libretorrent/core/model/TorrentEngine;.<init> invoke_pc=0x53 depth=11
- **Location:** `.`
- **Fatal:** No

### EXC-UNCAUGHT-TOP

- **Message:** [EXC-UNWIND] Ljava/lang/NullPointerException; unwound Lorg/proninyaroslav/libretorrent/core/settings/SettingsRepositoryImpl;.encryptInConnectionsMode invoke_pc=0xc depth=13
- **Location:** `.`
- **Fatal:** No

### EXC-UNCAUGHT-TOP

- **Message:** [EXC-UNWIND] Ljava/lang/IllegalStateException; unwound Landroidx/fragment/app/Fragment;.getViewModelStore invoke_pc=0x2f depth=6
- **Location:** `.`
- **Fatal:** No

### EXC-UNCAUGHT-TOP

- **Message:** [EXC-UNWIND] Ljava/lang/IllegalStateException; unwound Landroidx/room/RoomDatabase$$ExternalSyntheticLambda4;.invoke invoke_pc=0x128 depth=5
- **Location:** `.`
- **Fatal:** No

### EXC-UNCAUGHT-TOP

- **Message:** [EXC-UNWIND] Ljava/lang/IllegalStateException; unwound Landroidx/navigation/fragment/NavHostFragment;.getNavHostController$navigation_fragment_release invoke_pc=0x2 depth=3
- **Location:** `.`
- **Fatal:** No

### EXC-UNCAUGHT-TOP

- **Message:** [EXC-UNWIND] Ljava/lang/IllegalStateException; unwound Landroidx/navigation/fragment/NavHostFragment;.onCreate invoke_pc=0x0 depth=2
- **Location:** `.`
- **Fatal:** No

### EXC-UNCAUGHT-TOP

- **Message:** [EXC-UNCAUGHT-TOP] Ljava/lang/IllegalStateException; escaped the app boundary at Lorg/proninyaroslav/libretorrent/MainActivity;.onCreate invoke_pc=0x78 depth=1 [APP-BOUNDARY]
- **Location:** `.`
- **Fatal:** No

### EXC-UNCAUGHT-TOP

- **Message:** [EXC-UNWIND] Ljava/lang/IllegalStateException; unwound Landroidx/fragment/app/Fragment;.getViewModelStore invoke_pc=0x2f depth=5
- **Location:** `.`
- **Fatal:** No

### EXC-UNCAUGHT-TOP

- **Message:** [EXC-UNWIND] Ljava/lang/IllegalStateException; unwound Landroidx/room/RoomDatabase$$ExternalSyntheticLambda4;.invoke invoke_pc=0x128 depth=4
- **Location:** `.`
- **Fatal:** No

### EXC-UNCAUGHT-TOP

- **Message:** [EXC-UNWIND] Ljava/lang/IllegalStateException; unwound Landroidx/navigation/fragment/NavHostFragment;.getNavHostController$navigation_fragment_release invoke_pc=0x2 depth=2
- **Location:** `.`
- **Fatal:** No

### EXC-UNCAUGHT-TOP

- **Message:** [EXC-UNCAUGHT-TOP] Ljava/lang/IllegalStateException; escaped the app boundary at Lorg/proninyaroslav/libretorrent/MainActivity;.onCreate invoke_pc=0x8c depth=1 [APP-BOUNDARY]
- **Location:** `.`
- **Fatal:** No

## Screenshots

### Output Frame

- **File:** `/tmp/my-project/run/m47/targets/libretorrent_4_1_1/screenshot.png`
- **Resolution:** 1080x1920
- **Size:** 10.11 KB

![Screenshot](/tmp/my-project/run/m47/targets/libretorrent_4_1_1/screenshot.png)

## Session Info

- **Session ID:** `EXP-001-20261222-132611-4928`
- **Generated:** 2026-12-22 13:26:20 UTC
