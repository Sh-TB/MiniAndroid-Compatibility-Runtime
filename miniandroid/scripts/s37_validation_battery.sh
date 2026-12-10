#!/usr/bin/env bash
# s37_validation_battery.sh — the S20-integration + S37 validation battery
# (CODER-06, run on the integrate/coder06-v071 tree: main 25bcad01 + S34-S36
#  e2fc091a + the S37 F-NEW-871 dynamic-cpufreq profile).
#
# Produces under evidence/coder06/v071_s37/:
#   run_f_static/   — the EXACT helper command (run A/E command, static
#                     model): the S20 directive validation face. Must
#                     reproduce the S36 run-E results (9 resumes @5000ms,
#                     1.9 frequency card, 8 live rows, layer-list
#                     provenance) on the INTEGRATED tree.
#   run_g_dynamic/  — the same command + MINIANDROID_CPUFREQ_DYNAMIC=1:
#                     the S37 proof — the numbers MOVE per tick (the
#                     user's requirement).
#   regress_*/      — the pinned regression matrix vs the S36 baselines.
#   gates.txt       — the focused law-test gates incl. SEL1.
set -u
M=/home/z/my-project/lane_int/miniandroid
BIN=$M/build/miniandroid
EV=$M/evidence/coder06/v071_s37
R=/home/z/my-project/research
BASE=/home/z/my-project/lane_v071/miniandroid/evidence/coder06/v071_s36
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

# F: the exact helper command (static model — the S20 validation face)
run_case run_f_static MINIANDROID_SYSFS_MODEL=1
# G: the same + the dynamic profile (the S37 proof)
run_case run_g_dynamic MINIANDROID_SYSFS_MODEL=1 MINIANDROID_CPUFREQ_DYNAMIC=1

# Regression matrix (the S36 pinned baselines)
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

# Signature comparison vs the S36 baselines
echo "=== signature comparison vs S36 baselines ==="
: > "$EV/signature_comparison.txt"
for app in regress_anothermon regress_cpuspy regress_a2048; do
  echo "--- $app" >> "$EV/signature_comparison.txt"
  for f in trace_summary.json; do
    if [ -f "$EV/$app/$f" ] && [ -f "$BASE/$app/$f" ]; then
      python3 - "$EV/$app/$f" "$BASE/$app/$f" >> "$EV/signature_comparison.txt" <<'PY'
import json, sys
new = json.load(open(sys.argv[1])); old = json.load(open(sys.argv[2]))
keys = ('activity','apk_package','events_total','events_retained','first_divergence','first_failure_event')
for k in keys:
    nv, ov = new.get(k), old.get(k)
    mark = 'SAME' if nv == ov else 'DRIFT'
    print(f'  {k}: {mark}  new={nv!r} base={ov!r}')
PY
    fi
  done
  # the failure-event chain (event, pc, method) byte-compare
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

# Focused law gates (incl. SEL1 inside s36)
echo "=== gates ==="
: > "$EV/gates.txt"
for t in s37_cpufreq_dynamic_law_test s36_layer_list_decode_test \
          s35_tracker_report_honesty_test s20_report_honesty_law_test \
          s20_viewsize_family_law_test s647_cpustats_runtime_law_test \
          simple_test s130_laws_test; do
  if make "build/tests/$t" >/dev/null 2>&1; then
    "./build/tests/$t" > "$EV/gate_$t.txt" 2>&1
    rc=$?
    echo "$t rc=$rc $(tail -1 "$EV/gate_$t.txt" | head -c 80)" | tee -a "$EV/gates.txt"
  else
    echo "$t BUILD-FAILED" | tee -a "$EV/gates.txt"
  fi
done
# s18_tracker is a HEADER-ONLY test (its own documented build: no core
# closure — a make rule would double-define the engine ctor):
g++ -std=c++17 -O2 -Isrc -Ithird_party/nlohmann_json/include \
    tests/s18_tracker_release2_laws_test.cpp \
    -o build/tests/s18_tracker_release2_laws_test
"./build/tests/s18_tracker_release2_laws_test" > "$EV/gate_s18_tracker_release2_laws_test.txt" 2>&1
echo "s18_tracker_release2_laws_test rc=$? $(tail -1 "$EV/gate_s18_tracker_release2_laws_test.txt" | head -c 60)" | tee -a "$EV/gates.txt"
echo "battery complete"
