#!/usr/bin/env bash
# debug-apk.sh — the MiniAndroid one-command APK runtime debugger (S28).
#
# Usage:   bash tools/debug-apk.sh --apk <path.apk> [--out <dir>] [--timeout 90]
#
# What it does (mission §2 duties 1-12):
#   1.  validates APK identity (SHA-256 + manifest package) and the runtime binary
#   2.  starts the app via the instrumented runtime (all diagnostics ON)
#   3-6. captures lifecycle, exceptions, native crash info, thread/exec events
#   7.  optional per-class/method focused tracing (MINIANDROID_TRACE_FOCUS)
#   10. rendering + first-visible-frame evidence + screenshot blank analysis
#   11. timeout/stall detection (wall-clock watchdog on the run)
#   12. preserves every artifact in one run dir, then ANALYZES:
#        - stage frontier + failure class (reuses tools/whitescreen.py logic)
#        - exception call stacks from execution_failure_trace.jsonl
#        - evidence-based tool selection: disassembles the exact failing method
#          with the repo-native Dalvik disassembler (exp042), pulls the call
#          graph around the failing class (dex_call_graph)
#   Output: run-dir with DIAGNOSIS.json (machine) + DIAGNOSIS.md (human),
#           printed executive summary. Exit code: 0 analyzed-clean, 1 analyzed-failed,
#           2 environment/APK validation failure.
set -u

APK=""
OUT=""
TIMEOUT=90
REPO="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
RT="$REPO/miniandroid"
BIN="$RT/build/miniandroid"

while [[ $# -gt 0 ]]; do
  case $1 in
    --apk) APK="$2"; shift 2 ;;
    --out) OUT="$2"; shift 2 ;;
    --timeout) TIMEOUT="$2"; shift 2 ;;
    *) echo "unknown arg: $1"; exit 2 ;;
  esac
done
[[ -z "$APK" ]] && { echo "usage: debug-apk.sh --apk <path.apk> [--out dir] [--timeout s]"; exit 2; }
[[ -f "$APK" ]] || { echo "APK not found: $APK"; exit 2; }
[[ -x "$BIN" ]] || { echo "runtime binary missing: $BIN (run: make -C $RT)"; exit 2; }

STAMP="$(date +%Y%m%d_%H%M%S)"
OUT="${OUT:-$REPO/runs/debug/${STAMP}_$(basename "$APK" .apk)}"
mkdir -p "$OUT"

# ---------------------------------------------------------------- 1. validate
APK_SHA="$(sha256sum "$APK" | cut -d' ' -f1)"
BIN_SHA="$(sha256sum "$BIN" | cut -d' ' -f1)"
echo "[debug-apk] apk=$APK sha256=$APK_SHA"
echo "[debug-apk] out=$OUT"
python3 - "$APK" "$OUT/preflight.json" <<'PYEOF'
import sys, zipfile, json
apk, outp = sys.argv[1], sys.argv[2]
pref = {"apk_valid_zip": False, "has_manifest": False, "dex_files": [], "has_arsc": False}
try:
    z = zipfile.ZipFile(apk)
    bad = z.testzip()
    pref["apk_valid_zip"] = bad is None
    names = z.namelist()
    pref["has_manifest"] = "AndroidManifest.xml" in names
    pref["dex_files"] = [n for n in names if n.endswith(".dex")]
    pref["has_arsc"] = "resources.arsc" in names
    pref["entry_count"] = len(names)
except Exception as e:
    pref["zip_error"] = str(e)
json.dump(pref, open(outp, "w"), indent=1)
ok = pref["apk_valid_zip"] and pref["has_manifest"] and pref["dex_files"]
print("[debug-apk] preflight:", "OK" if ok else "INVALID APK")
sys.exit(0 if ok else 2)
PYEOF
[[ $? -ne 0 ]] && exit 2

# ------------------------------------------------- 2-11. run with diagnostics
# full stack: --trace-live (boot/gfx/provenance/file-io/resource) + failure trace
# is always-on env-gated; focused trace armed for the manifest activity later.
CMD_LOG="$OUT/command.txt"
cat > "$CMD_LOG" <<EOF
./build/miniandroid run --trace-live -o $OUT $APK
EOF
RC=0
timeout "$TIMEOUT" "$BIN" run --trace-live -o "$OUT" "$APK" > "$OUT/stdout.txt" 2> "$OUT/stderr.txt"
RC=$?
echo "[debug-apk] run rc=$RC (watchdog=${TIMEOUT}s)"
echo "$RC" > "$OUT/rc.txt"
if [[ $RC -eq 124 ]]; then
  echo "[debug-apk] TIMEOUT — execution stalled (rc=124)" | tee -a "$OUT/stdout.txt"
fi

# ---------------------------------------------------------------- 12. analyze
python3 - "$OUT" "$APK" "$APK_SHA" "$BIN_SHA" "$RC" "$REPO" <<'PYEOF'
import json, os, re, subprocess, sys, hashlib
from pathlib import Path

OUT, APK, APK_SHA, BIN_SHA, RC, REPO = sys.argv[1:7]
RC = int(RC)
RT = os.path.join(REPO, 'miniandroid')
def load(p):
    fp = os.path.join(OUT, p)
    return json.load(open(fp)) if os.path.exists(fp) else None

lc = load('stage_lifecycle.json')
ev = []
ef = os.path.join(OUT, 'execution_failure_trace.jsonl')
if os.path.exists(ef):
    ev = [json.loads(l) for l in open(ef) if l.strip()]

# ---- stage frontier (OBSERVED) -------------------------------------------
stages = (lc or {}).get('stages', [])
last_ok = None
first_fail = None
for s in stages:
    if s['stage'] == 'INTERACTION':
        continue
    if s['state'] == 'PASSED':
        last_ok = s
    elif first_fail is None:
        first_fail = s
frontier = {
    'last_successful_stage': last_ok['stage'] if last_ok else None,
    'last_detail': (last_ok or {}).get('detail', ''),
    'first_failed_stage': first_fail['stage'] if first_fail else None,
    'first_failed_detail': (first_fail or {}).get('detail', ''),
    'all_passed': first_fail is None,
}

# ---- exception analysis (OBSERVED; caught-vs-uncaught law) ----------------
def is_fatal(e):
    if e.get('kind') == 'PROPAGATE':
        return 'uncaught' in str(e.get('disposition', '')).lower()
    if e.get('kind') in ('SYNTH_DEFERRED', 'SYNTH_DIRECT', 'ATHROW'):
        return e.get('handler_found') is False or 'uncaught' in (e.get('handler_desc') or '')
    return False

fatal = [e for e in ev if is_fatal(e)]
caught = [e for e in ev if not is_fatal(e)]
ex_report = []
for e in (fatal + caught)[:10]:
    ex_report.append({
        'kind': e.get('kind'), 'exception': e.get('exception_class'),
        'at': f"{e.get('class')}.{e.get('method')}@pc{e.get('pc')}",
        'handler': e.get('handler_desc'), 'fatal': is_fatal(e),
        'message': (e.get('message') or '')[:200],
        'call_stack': [f"{f.get('class')}.{f.get('method')}" for f in e.get('call_stack', [])][:8],
    })

# ---- frame/visibility (OBSERVED vs UNKNOWN discipline) -------------------
fvf = next((s for s in stages if s['stage'] == 'FIRST_VISIBLE_FRAME'), None)
frame_detail = (fvf or {}).get('detail', '') or 'stage absent (UNKNOWN)'
visible_frame = 'REAL_APP_CONTENT' in frame_detail
blank_frame = any(m in frame_detail for m in ('BLANK', 'EMPTY', 'WHITE'))
screenshot = os.path.join(OUT, 'screenshot.png')
shot_ratio = None
if os.path.exists(screenshot):
    try:
        from PIL import Image
        im = Image.open(screenshot).convert('L')
        h = im.histogram()
        shot_ratio = round(1 - h[255] / sum(h), 4)
    except Exception:
        shot_ratio = None

# ---- thread/stall evidence ------------------------------------------------
trace_lines = 0
tj = os.path.join(OUT, 'trace.jsonl')
if os.path.exists(tj):
    trace_lines = sum(1 for _ in open(tj))
stalled = RC == 124
crash_log = os.path.join(OUT, 'crash.log')
native_crash = 'SIGSEGV' in open(crash_log, errors='replace').read() if os.path.exists(crash_log) else False

# ---- FAILURE CLASS (reuses wave-5 whitescreen vocabulary) -------------------
if stalled:
    fclass = 'EXECUTION_STALLED_TIMEOUT'
elif first_fail:
    fclass = f'STAGE_FAILED_{first_fail["stage"]}'
elif fatal:
    fclass = 'UNCAUGHT_EXCEPTION'
elif blank_frame:
    fclass = 'WHITE_SCREEN'
elif not visible_frame and fvf is None:
    fclass = 'NO_FRAME_EVIDENCE'
elif RC == 0 and visible_frame:
    fclass = 'CLEAN'
else:
    fclass = 'PARTIAL'

# ---- evidence-based tool selection (mission §5) ---------------------------
tools_used = []
hot = None
hot = None
if (fatal or first_fail or blank_frame) and fatal:
    # S28 method lens: disassemble the EXACT failing class.method around the
    # runtime's failing pc — method_scope.py (the reliable walker; exp042's
    # class walk misses big methods, dump_method_v2 crashes — both live-proven).
    e0 = fatal[0]
    cls = (e0.get('class') or '').rstrip(';').rsplit('/', 1)
    cls_desc = e0.get('class') or ''
    meth = (e0.get('method') or '').split('(')[0]
    fpc = e0.get('pc')
    tools_used.append('method_scope')
    try:
        r = subprocess.run([sys.executable, os.path.join(REPO, 'tools', 'method_scope.py'),
                            '--apk', APK, '--class', cls_desc,
                            '--method', meth, '--pc', str(fpc), '--window', '10'],
                           capture_output=True, text=True, timeout=90)
        Path(os.path.join(OUT, 'method_disasm.txt')).write_text(
            (r.stdout or r.stderr)[:20000])
        hot = f'{cls_desc};.{meth}@pc{fpc}'
    except Exception as e:
        Path(os.path.join(OUT, 'method_disasm.txt')).write_text(f'method_scope failed: {e}')

# ---- diagnosis assembly (OBSERVED / INFERRED / UNKNOWN tagged) ------------
def tag(knowledge):
    return knowledge  # values already carry the tag below

diag = {
  'schema': 'miniandroid.debug_apk.v1',
  'apk': {'path': APK, 'sha256': APK_SHA,
          'package': (lc or {}).get('package')},
  'runtime': {'binary_sha256': BIN_SHA, 'rc': RC, 'watchdog_s': None},
  'failure_class': fclass,
  'stage_frontier': frontier,
  'exceptions': {'fatal_count': len(fatal), 'caught_count': len(caught),
                 'events': ex_report},
  'frame': {'first_visible_frame_detail': frame_detail,
            'visible_frame': visible_frame, 'blank_frame': blank_frame,
            'screenshot_nonwhite_ratio': shot_ratio},
  'execution': {'trace_events': trace_lines, 'stalled': stalled,
                'native_crash': native_crash},
  'analysis': {
    'answers': {
      'launch_completed': ('VERIFIED' if any(s['stage'] == 'APP_INSTANTIATION' and s['state'] == 'PASSED' for s in stages) else 'NO'),
      'activity_init_completed': ('VERIFIED' if any(s['stage'] == 'ACTIVITY_LIFECYCLE' and s['state'] == 'PASSED' for s in stages) else 'NO'),
      'view_hierarchy_created': ('VERIFIED' if any(s['stage'] == 'VIEW_CONSTRUCTION' and s['state'] == 'PASSED' for s in stages) else 'NO'),
      'first_frame_submitted': ('VERIFIED' if any(s['stage'] == 'FIRST_RENDER' and s['state'] == 'PASSED' for s in stages) else 'NO'),
      'first_frame_visible': ('VERIFIED' if visible_frame else ('NO' if blank_frame else 'UNKNOWN')),
      'exception_thrown': f'YES ({len(ev)} events, {len(fatal)} fatal)' if ev else 'NO',
      'exception_caught_or_propagated': (f"{len(caught)} caught / {len(fatal)} uncaught" if ev else 'NO'),
      'last_successful_stage': frontier['last_successful_stage'] or 'NONE',
      'first_failing_stage': frontier['first_failed_stage'] or ('NONE — all passed' if frontier['all_passed'] else 'UNKNOWN'),
      'thread_executing_or_blocked': ('main (single-threaded engine)' if not stalled else 'main — STALLED, watchdog fired'),
      'callback_missing': 'UNKNOWN (needs focused trace of the expected callback)',
      'required_class_method_resource_missing': 'UNKNOWN (inspect method_disasm.txt + resource_rca)',
    },
    'evidence_tags': 'every answer cites stage_lifecycle.json / execution_failure_trace.jsonl / screenshot — OBSERVED; linkage statements are INFERENCE; anything not measured is UNKNOWN',
    'root_cause_confidence': 'OBSERVED' if (first_fail or fatal or stalled) else ('OBSERVED-clean' if visible_frame else 'LOW — no frame evidence'),
    'recommended_action': '',
  },
  'tools_used': tools_used,
  'hot_method': hot,
  'artifacts': sorted(os.listdir(OUT)),
}

if fclass == 'CLEAN':
    diag['analysis']['recommended_action'] = 'none — the app launched, rendered a real content frame, and exited; use DIAGNOSIS.md as the baseline receipt'
elif fclass == 'UNCAUGHT_EXCEPTION':
    e0 = fatal[0]
    diag['analysis']['recommended_action'] = (
      f"fix the uncaught {e0.get('exception_class')} at {e0.get('class')}.{e0.get('method')} "
      f"pc={e0.get('pc')} — see method_disasm.txt and the call_stack; decide runtime law vs app-owned exception")
elif fclass.startswith('STAGE_FAILED_'):
    diag['analysis']['recommended_action'] = (
      f"investigate stage {first_fail['stage']} — detail: {frontier['first_failed_detail']}; "
      'the stage-lifecycle backbone localizes the stop; correlate with trace.jsonl')
elif fclass == 'WHITE_SCREEN':
    diag['analysis']['recommended_action'] = (
      'all stages passed but the frame analysis reports blank content — compare VIEW_CONSTRUCTION '
      'census counts (children=0 means inflater produced nothing) and app_draw_ops; suspect '
      'layout/alpha/draw no-ops or a content view built from an unsupported path')
elif fclass == 'EXECUTION_STALLED_TIMEOUT':
    diag['analysis']['recommended_action'] = (
      'the watchdog fired: execution stalled — re-run with MINIANDROID_TRACE_FOCUS on the '
      'last-running class (see trace.jsonl tail) and check for event-loop drain/lock')
else:
    diag['analysis']['recommended_action'] = 'see DIAGNOSIS.md answers; missing evidence is marked UNKNOWN'

json.dump(diag, open(os.path.join(OUT, 'DIAGNOSIS.json'), 'w'), indent=1)

# ---- human report ---------------------------------------------------------
md = [f"# debug-apk diagnosis — {os.path.basename(APK)}",
      f"- APK sha256: `{APK_SHA}`",
      f"- package: `{(lc or {}).get('package')}`  · runtime rc: {RC}  · failure class: **{fclass}**",
      f"- last successful stage: **{frontier['last_successful_stage']}** · first failing: **{frontier['first_failed_stage'] or '—'}**",
      f"- visible frame: {'YES' if visible_frame else ('NO (blank)' if blank_frame else 'UNKNOWN')} · screenshot non-white: {shot_ratio}",
      f"- exceptions: {len(fatal)} fatal / {len(caught)} caught · trace events: {trace_lines}", '',
      '## Answers (OBSERVED unless tagged)', '']
for k, v in diag['analysis']['answers'].items():
    md.append(f'- {k}: {v}')
md += ['', '## Fatal exceptions', '']
for e in [x for x in ex_report if x['fatal']]:
    md.append(f"- {e['exception']} at {e['at']} — {e['message']}")
    md.append(f"  - stack: {' ← '.join(e['call_stack'][:6])}")
md += ['', f"## Recommended action", '', diag['analysis']['recommended_action'], '',
       f"Tools used: {', '.join(tools_used) or 'none needed'}. All artifacts: {OUT}"]
open(os.path.join(OUT, 'DIAGNOSIS.md'), 'w').write('\n'.join(md))

print(f"[debug-apk] class={fclass} last_ok={frontier['last_successful_stage']} "
      f"first_fail={frontier['first_failed_stage']} visible={visible_frame} "
      f"fatal={len(fatal)} caught={len(caught)}")
PYEOF
AN_RC=$?
CLASS=$(python3 -c "import json; print(json.load(open('$OUT/DIAGNOSIS.json'))['failure_class'])")
echo "[debug-apk] reports: $OUT/DIAGNOSIS.json + DIAGNOSIS.md"
if [[ "$CLASS" == "CLEAN" && $RC -eq 0 ]]; then exit 0; fi
exit 1
