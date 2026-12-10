#!/usr/bin/env bash
# s38_validation_battery.sh — the F-NEW-872/F-NEW-873 validation battery
# (CODER-06 S38, on the integrate/coder06-v071 tree + the S38 laws:
#  F-NEW-872 raster-drawable bitmap-binding + F-NEW-873 image-view
#  ancestry — the #599 toolbar navigation-icon pipeline).
#
# Produces under evidence/coder06/v071_s38/:
#   run_h_dynamic/  — the S38 proof run (dynamic profile): the nav-icon
#                     setImageDrawable chain routes the REAL pipeline
#                     (was: BLOCKED every tick) + the numbers still move.
#   run_i_static/   — the static validation face on the S38 binary: the
#                     event structure vs the S37 run_f_static baseline,
#                     delta = the nav-icon rows only (documented).
#   regress_*/      — the pinned regression matrix vs the S37 baselines.
#   gates.txt       — the focused law-test gates incl. the new s38 battery.
set -u
M=/home/z/my-project/lane_int/miniandroid
BIN=$M/build/miniandroid
EV=$M/evidence/coder06/v071_s38
BASE=$M/evidence/coder06/v071_s37   # the integrated-tree S37 baselines (committed)
R=/home/z/my-project/research
mkdir -p "$EV"
cd "$M"

echo "=== binary identity ==="
sha256sum "$BIN" | tee "$EV/binary.sha256"

run_case() {  # name, extra_env..., -- command...
  local name=$1; shift
  echo "=== RUN $name ==="
  env "$@" "$BIN" run --trace-live --dump-view-tree --dump-api-trace \
      -o "$EV/$name" --max-seconds 45 "$R/cpustats_26.apk" \
      > "$EV/$name.stdout" 2>&1
  echo "$name rc=$?" | tee -a "$EV/runs.rc"
}

# H: the S38 dynamic proof (the nav icon + the moving numbers, together)
run_case run_h_dynamic MINIANDROID_SYSFS_MODEL=1 MINIANDROID_CPUFREQ_DYNAMIC=1
# I: the static face (the S37 run-F validation face on the S38 binary)
run_case run_i_static MINIANDROID_SYSFS_MODEL=1

echo "=== nav-icon pipeline deltas (F-NEW-872/873) ==="
{
for f in run_h_dynamic run_i_static; do
  echo "--- $f (S38) vs the S37 baseline face"
  echo "  P1-2-IMAGE-BLOCKED view=728 (S37: every tick): $(grep -c 'P1-2-IMAGE-BLOCKED] setImageDrawable view=728' "$EV/$f.stdout")"
  echo "  P1-2-IMAGE real-pipeline view=728 (NEW):   $(grep -c 'P1-2-IMAGE] setImageDrawable view=728 . real pipeline' "$EV/$f.stdout")"
  echo "  nav-button measure rows (R347, NEW 90x147): $(grep -c 'R347-MEASURE] view=728' "$EV/$f.stdout")"
  echo "  real-pipeline evidence rows:"
  grep 'P1-2-IMAGE] setImageDrawable view=728 . real pipeline' "$EV/$f.stdout" | sort | uniq -c | sed 's/^/    /'
  echo "  any remaining BLOCKED rows (the layer-list frontier, expected once):"
  grep 'P1-2-IMAGE-BLOCKED] setImageDrawable view=728' "$EV/$f.stdout" | sed 's/^/    /'
done
echo "--- the F-NEW-871 dynamic profile must be UNCHANGED by S38 (run H):"
echo "  SYSFS-MODEL-DYN receipts: $(grep -c 'SYSFS-MODEL-DYN' "$EV/run_h_dynamic.stdout") (S37 run G: 80)"
echo "  S18M-TEXT setText receipts: $(grep -c 'S18M-TEXT' "$EV/run_h_dynamic.stdout") (S37 run G: 90)"
echo "  [NOTIFY] id=10 deliveries:  $(grep -c '\[NOTIFY\] id=10' "$EV/run_h_dynamic.stdout") (S37 run G raw receipt: 9)"
} | tee "$EV/navicon_delta.txt"

# Regression matrix (the S37 pinned baselines, now in-repo)
echo "=== regressions ==="
env MINIANDROID_SYSFS_MODEL=1 "$BIN" run --trace-live --dump-view-tree \
    -o "$EV/regress_anothermon" --max-seconds 45 "$R/anothermonitor.apk" \
    > "$EV/regress_anothermon.stdout" 2>&1
echo "anothermonitor rc=$?" | tee -a "$EV/runs.rc"
env MINIANDROID_SYSFS_MODEL=1 "$BIN" run --trace-live --dump-view-tree \
    -o "$EV/regress_cpuspy" --max-seconds 30 "$R/cpuspy_204.apk" \
    > "$EV/regress_cpuspy.stdout" 2>&1
echo "cpuspy rc=$?" | tee -a "$EV/runs.rc"
"$BIN" run --trace-live --dump-view-tree \
    -o "$EV/regress_a2048" --max-seconds 30 "$R/a2048.apk" \
    > "$EV/regress_a2048.stdout" 2>&1
echo "a2048 rc=$?" | tee -a "$EV/runs.rc"

# Signature comparison vs the S37 baselines
echo "=== signature comparison vs S37 baselines ==="
: > "$EV/signature_comparison.txt"
for app in regress_anothermon regress_cpuspy regress_a2048; do
  echo "--- $app" >> "$EV/signature_comparison.txt"
  if [ -f "$EV/$app/trace_summary.json" ] && [ -f "$BASE/$app/trace_summary.json" ]; then
    python3 - "$EV/$app/trace_summary.json" "$BASE/$app/trace_summary.json" >> "$EV/signature_comparison.txt" <<'PY'
import json, sys
new = json.load(open(sys.argv[1])); old = json.load(open(sys.argv[2]))
keys = ('activity','apk_package','events_total','events_retained','first_divergence','first_failure_event')
for k in keys:
    nv, ov = new.get(k), old.get(k)
    mark = 'SAME' if nv == ov else 'DRIFT'
    print(f'  {k}: {mark}  new={nv!r} base={ov!r}')
PY
  fi
  if [ -f "$EV/$app/execution_failure_trace.jsonl" ]; then
    python3 - "$EV/$app/execution_failure_trace.jsonl" "$BASE/$app/execution_failure_trace.jsonl" >> "$EV/signature_comparison.txt" <<'PY'
import json, sys
def chain(p):
    out = []
    try:
        for line in open(p):
            try: e = json.loads(line)
            except: continue
            out.append((e.get('event'), e.get('pc'), e.get('method') or e.get('source_method'), e.get('exception_class')))
    except FileNotFoundError:
        return None
    return out
n, o = chain(sys.argv[1]), chain(sys.argv[2])
print(f'  failure_chain: {"SAME" if n == o else "DRIFT"}  new={len(n) if n is not None else "MISSING"} events, base={len(o) if o is not None else "MISSING"} events')
PY
  fi
done
cat "$EV/signature_comparison.txt"

# Focused law gates (incl. SEL1 inside s36 + the NEW s38 battery)
echo "=== gates ==="
: > "$EV/gates.txt"
for t in s38_image_pipeline_law_test s37_cpufreq_dynamic_law_test \
          s36_layer_list_decode_test s35_tracker_report_honesty_test \
          s20_report_honesty_law_test s20_viewsize_family_law_test \
          s647_cpustats_runtime_law_test simple_test s130_laws_test; do
  if make "build/tests/$t" >/dev/null 2>&1; then
    "./build/tests/$t" > "$EV/gate_$t.txt" 2>&1
    rc=$?
    echo "$t rc=$rc $(tail -1 "$EV/gate_$t.txt" | head -c 80)" | tee -a "$EV/gates.txt"
  else
    echo "$t BUILD-FAILED" | tee -a "$EV/gates.txt"
  fi
done
echo "battery complete"
