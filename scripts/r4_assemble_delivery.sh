#!/bin/bash
# r4_assemble_delivery.sh — assemble the R4 acceptance delivery under
# download/render100_delivery/ (fresh dir; nothing pre-existing touched) and
# generate SHA256_MANIFEST.txt + the machine-readable manifest.
set -u
M=/home/z/my-project
D=$M/download/render100_delivery
EV=$M/download/render100_audit_r4
S=$M/scripts
rm -rf "$D"
mkdir -p "$D"/{wall/frames,corpus,clone,harness,surviving_records}

# wall + gates
cp "$EV"/wall/*.log "$D/wall/" 2>/dev/null
cp "$EV"/wall/frames/*.png "$D/wall/frames/" 2>/dev/null
cp "$S"/r4_s647.log "$S"/r4_f714.log "$D/" 2>/dev/null
cp "$EV"/golden_diff_r4.txt "$D/" 2>/dev/null

# battery + corpus
cp "$S"/r4_battery_results.txt "$D/" 2>/dev/null
cp "$EV"/corpus/corpus_results.txt "$D/corpus/" 2>/dev/null
cp "$S"/corpus_verdicts_r4.json "$S"/r4_corpus_uncaught.json \
   "$S"/r4_corpus_summary_out.txt "$D/corpus/" 2>/dev/null

# clone (Stage 7)
cp "$S"/r4_clone_repro.json "$D/clone/" 2>/dev/null
cp "$S"/r4_clone_console.log "$S"/r4_clone_s647.log "$S"/r4_clone_f714.log \
   "$S"/r4_clone_main.log "$D/clone/" 2>/dev/null

# harness (reproducibility)
cp "$S"/r100_recover.sh "$S"/r4_battery.sh "$S"/r4_wall.sh \
   "$S"/r4_corpus_wall.sh "$S"/r4_corpus_summary.py "$S"/r4_golden_diff.py \
   "$S"/r4_clone_gates.sh "$S"/r4_manifest.py "$D/harness/" 2>/dev/null

# surviving records from the lost session (SHA256d, never modified)
cp "$S"/r100_battery_results.txt "$S"/clone_repro.json \
   "$S"/corpus_verdicts_r3f.json "$S"/r100_wall_result.txt \
   "$S"/r100_toggle_wall_result.txt "$S"/r100_toggle_wall_result2.txt \
   "$S"/r100_materializer.txt "$S"/r100_battery_targets.txt \
   "$D/surviving_records/" 2>/dev/null

# the bundle
cp "$S"/render100_lane_r4.bundle "$D/" 2>/dev/null

# SHA256 manifest first (excluding the two manifest outputs themselves), then
# the machine-readable manifest, then append its hash for full coverage
cd "$D"
find . -type f ! -name SHA256_MANIFEST.txt ! -name ACCEPTANCE_MANIFEST.json \
     ! -name manifest_run_output.txt ! -name "*.bundle" | sort | \
  xargs sha256sum > SHA256_MANIFEST.txt

# machine-readable manifest (reads the SHA256 manifest it verifies)
python3 "$S"/r4_manifest.py > "$D/manifest_run_output.txt" 2>&1
cat "$D/manifest_run_output.txt"
sha256sum ACCEPTANCE_MANIFEST.json manifest_run_output.txt >> SHA256_MANIFEST.txt

echo "delivery files: $(grep -c . SHA256_MANIFEST.txt)"
echo "verify OK rows: $(sha256sum -c SHA256_MANIFEST.txt 2>/dev/null | grep -c ': OK$')"
sha256sum render100_lane_r4.bundle | cut -c1-72
