# MiniAndroid Execution Report

## Application

- **APK:** `/home/z/my-project/research/anothermonitor.apk`
- **Package:** `org.anothermonitor`
- **Status:** **SUCCESS (process-level)** ✅ — see the §D Verification Checklist below

## Metrics

| Metric | Value |
|--------|-------|
| Engine-stage trace records | 1478 |
| App-level API calls | see api_calls.json (authoritative inventory) |
| Frames Rendered | 3 |
| Execution Time | 0ms |
| Memory Peak | 0.00 B |
| Errors | 0 |
| Warnings | 0 |

## API Trace Summary (engine-stage records by class)

| Class | Calls |
|-------|-------|
| `DalvikEngine` | 3 |
| `ExecutionEngine` | 1472 |
| `TraceEngine` | 3 |

## Top Method Calls

| Method | Calls |
|--------|-------|
| `ExecutionEngine.stage_load_classes` | 1396 |
| `ExecutionEngine.stage_render_frame` | 22 |
| `ExecutionEngine.phase_b_click` | 19 |
| `ExecutionEngine.stage_capture_output` | 8 |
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
| `ExecutionEngine.stage_execute_application` | 1 |
| `ExecutionEngine.stage_drain_to_deadline` | 1 |
| `ExecutionEngine.lifecycle_verified` | 1 |
| `ExecutionEngine.lifecycle_source` | 1 |

## Screenshots

### Output Frame

- **File:** `evidence/coder06/v071_s35/regress_anothermon/screenshot.png`
- **Resolution:** 1080x1920
- **Size:** 16.64 KB

![Screenshot](evidence/coder06/v071_s35/regress_anothermon/screenshot.png)

## §D Verification Checklist

| §D item | Verdict | Evidence basis |
|---------|---------|----------------|
| Process started | PROVEN | engine stage records in this session |
| Reached expected screen | PROVEN | frames rendered = 3 |
| Interaction completed | PROVEN | interaction stage records (tap/click/ime/frames/drain) |
| Expected visual produced | PARTIAL | a frame was captured; the app's PURPOSE-DATA content is not derivable from process signals — inspect view_tree.json text rows (NOT_PROVEN until verified there) |
| Exited normally | PROVEN | caller-reported process status = SUCCESS |

## Session Info

- **Session ID:** `EXP-001-20261210-170051-5707`
- **Generated:** 2026-12-10 17:00:52 UTC
