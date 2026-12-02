#!/bin/bash
# r4_rest_round.sh — the r4 RESTORATION round: after the F-NEW-703 rebuild,
# preserve the pre-703 (v1) outputs as evidence, then re-run every gate:
# s703 (restored), s647, f714, the 67-target battery, the CPU Stats wall
# (faces MUST stay byte-exact — the render-neutral proof), and the corpus.
set -u
M=/home/z/my-project
S=$M/scripts
EV=$M/download/render100_audit_r4
cd $M/render100/miniandroid

echo "== binary: $(sha256sum build/miniandroid | cut -c1-16)"
sha256sum build/miniandroid | cut -c1-72 > $S/r4rest_binary_sha.txt

# preserve v1 (pre-703) outputs — never overwritten
mkdir -p $EV/wall_v1_pre703 $EV/corpus_v1_pre703
cp $EV/wall/*.log $EV/wall_v1_pre703/ 2>/dev/null
mv $EV/wall/frames $EV/wall_v1_pre703/frames 2>/dev/null
cp $EV/corpus/corpus_results.txt $EV/corpus_v1_pre703/ 2>/dev/null
cp $S/r4_battery_results.txt $EV/corpus_v1_pre703/r4_battery_results_v1_66.txt 2>/dev/null
cp $S/corpus_verdicts_r4.json $EV/corpus_v1_pre703/corpus_verdicts_r4_v1.json 2>/dev/null
echo "v1 evidence preserved"

# gates
make build/tests/s703_compound_toggle_law_test build/tests/s647_cpustats_runtime_law_test build/tests/f714_measurespec_law_test > $S/r4rest_tests_build.log 2>&1
echo "tests_build_rc=$?"
env MINIANDROID_SYSFS_MODEL=virtual8 timeout 90 ./build/tests/s703_compound_toggle_law_test > $S/r4_s703.log 2>&1
echo "s703_rc=$?"
env MINIANDROID_SYSFS_MODEL=virtual8 timeout 90 ./build/tests/s647_cpustats_runtime_law_test > $S/r4_s647.log 2>&1
echo "s647_rc=$?"
env timeout 60 ./build/tests/f714_measurespec_law_test > $S/r4_f714.log 2>&1
echo "f714_rc=$?"
grep -E "PASS|s703:" $S/r4_s703.log | tail -4
tail -1 $S/r4_s647.log
tail -1 $S/r4_f714.log

# battery (67) — compile-heavy, runs alone first
bash $S/r4_battery.sh > $S/r4_battery_console.log 2>&1
echo "battery_done: $(grep -cE '^PASS' $S/r4_battery_results.txt)/67 PASS, $(grep -cE '^FAIL|^BUILD-FAIL' $S/r4_battery_results.txt) nonPASS"

# CPU Stats wall (faces must stay byte-exact)
bash $S/r4_wall.sh > $S/r4_wall_console.log 2>&1
echo "wall done"

# corpus v2
bash $S/r4_corpus_wall.sh > $S/r4_corpus_console.log 2>&1
echo "corpus done"
python3 $S/r4_corpus_summary.py > $S/r4_corpus_summary_out.txt 2>&1
head -2 $S/r4_corpus_summary_out.txt
echo "== REST ROUND COMPLETE"
