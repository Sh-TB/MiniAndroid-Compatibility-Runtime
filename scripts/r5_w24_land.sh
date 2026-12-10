#!/bin/bash
# r5_w24_land.sh — land W24 into the main repository after stages 1-3:
#   1. copy the decisive evidence of this reproduction into
#      evidence/runtime_waves/w24_render100_r5/
#   2. generate W24_FINAL_MISSION_REPORT.md (English) from the real results
#   3. fetch the lane branch into this repo (object-store insurance)
#   4. git add -A && commit W24 (W-series convention) + verify clean
set -uo pipefail
M=/home/z/my-project
S=$M/scripts
EV=$M/download/render100_audit_r4
EVD=$M/evidence/runtime_waves/w24_render100_r5

echo "===== W24-A: evidence copy"
mkdir -p "$EVD"
cp "$S/r4_battery_results.txt" "$S/r4_corpus_summary_out.txt" "$S/r4c_gates_summary.txt" \
   "$S/r4_clone_console.log" "$S/r4c_toggle.log" "$S/r5_REPORT_FA.md" "$EVD/" 2>/dev/null
cp "$EV/corpus/corpus_results.txt" "$EV/golden_diff_r4.txt" "$EVD/" 2>/dev/null
C=$M/download/render100_confirmation
cp "$C"/face_*.png "$C"/interactive_render_confirmation.png "$C"/toggle_journey_console.log "$EVD/" 2>/dev/null
sha256sum "$M/render100/miniandroid/build/miniandroid" | cut -c1-72 > "$EVD/final_binary_sha.txt" 2>/dev/null
ls "$EVD" | wc -l

echo "===== W24-B: report"
python3 "$S/r5_w24_report.py"

echo "===== W24-C: lane branch fetch (insurance)"
git -C "$M" fetch -q "$M/render100" render100-lane-r3:refs/heads/render100-lane-r3-final 2>&1 | tail -1
git -C "$M" log --oneline -1 render100-lane-r3-final | cut -c1-40

echo "===== W24-D: commit"
cd "$M"
git add -A
git commit -qm "W24 — RENDER-100 final landing: three-recycle scripted recovery + full audit chain re-executed (evidence/w24_render100_r5). (1) RECOVERY ×3 SCRIPTED: every recycle wipe (lane clone, delivery dirs, pinned assets) re-recovered mechanically via persisted chain scripts/r100_recover.sh + r4_recover2.sh + r4c_extract_and_run.py (fixed heredoc extraction) + r5_stage1/2/3.sh — zero manual source edits; recovery laws (RCL snapshot, notify_store accessor, NM G1 arm, virtual8 materializer) + F-NEW-703 compound-toggle restoration rebuilt each time; APK 56e91654 + platform-26 arsc 6e11f97a verified every pass. (2) IDENTITY byte-exact (5th journey reproduction): main×3 f003=59c1c1c6fcd684e0, config f002=84bc01df002e6f6c, toggle after=7ee8a1f0c63cfbb4, receipts CC=30/CT=0 target=3394, uncaught=0; gates s703 3/3 · s647 17/17 · f714 9/9 on every fresh binary. (3) AUDIT CHAIN: r4 wall 67 frames + directed toggle persistence protocol (pref=true↔84bc01df, pref=false↔7ee8a1f0, restart renders persisted face); corpus 18/18 canonical apps DETERMINISTIC (r3f rule, 7 rc-strict); battery 67/67 PASS; golden diff 11 MATCH + 3 pixel-identical faces (0 px) — AUDIT FINDING: archive golden w38_toggle_flipped_onecopy_7ee8a1f0.png carries ON-face bytes vs its documented pin 7ee8a1f0 (r4 reproduces the pin; diff confined to 47×47 switch bbox). (4) STAGE-7 BUNDLE REPRO: fresh clone of render100_lane_r4.bundle → build rc=0 (c80506a3b7da938c) · s703 3/3 · s647 17/17 · f714 9/9 · main f003=59c1c1c6 byte-exact. (5) DELIVERY: download/render100_delivery 127 files 127/127 SHA256 verify OK + honest LOST rows (A1_commit_chain); confirmation set re-delivered. (6) LANDING: evidence/runtime_waves/w24_render100_r5/ (report + decisive records + faces + FA appendix); branch render100-lane-r3-final fetched (object-store insurance); full r100/r3/r4/r4c/r5 harness committed per W-convention; heavy raw artifacts stay local per S230/S235 law (bundle, s647_probe, raw issue exports, render100/ clone — gitignored). Labels: RECOVERY×3 SCRIPTED; IDENTITY BYTE-EXACT ×5; WALL/CORPUS/BATTERY/GOLDEN PASS; STAGE7 BUNDLE REPRO PASS; DELIVERY 127/127; W24 LANDED."
rc=$?
echo "commit rc=$rc"
git log --oneline -1 | cut -c1-46
echo "porcelain after: $(git status --porcelain | wc -l)"
git show --stat HEAD | tail -3
