#!/bin/bash
# r5_stage3.sh — assemble the delivery package:
#   1. provide the r4-named gate logs the assembler expects
#   2. r4_assemble_delivery.sh (copies wall/corpus/battery/clone/harness/records/
#      bundle; runs r4_manifest.py; builds SHA256_MANIFEST + ACCEPTANCE_MANIFEST)
#   3. inject the FA report + delivery README + confirmation dir, re-run the
#      manifest block so every file is covered
set -uo pipefail
M=/home/z/my-project
S=$M/scripts
D=$M/download/render100_delivery

cp "$S/r4c_s647.log" "$S/r4_s647.log" 2>/dev/null
cp "$S/r4c_f714.log" "$S/r4_f714.log" 2>/dev/null

bash "$S/r4_assemble_delivery.sh" > "$S/r5_assemble_console.log" 2>&1
echo "assemble rc=$?"; tail -4 "$S/r5_assemble_console.log"

mkdir -p "$D/confirmation"
cp "$M/download/render100_confirmation/"*.png "$D/confirmation/" 2>/dev/null
cp "$M/download/render100_confirmation/README.md" "$D/confirmation/" 2>/dev/null
cp "$M/download/render100_confirmation/"*.log "$D/confirmation/" 2>/dev/null
cp "$S/r5_REPORT_FA.md" "$D/REPORT_FA.md"
cp "$S/r5_stage1.sh" "$S/r5_stage2.sh" "$S/r5_stage3.sh" "$S/r4_recover2.sh" \
   "$S/r4c_extract_and_run.py" "$S/r4_confirmation_sheet.py" "$D/harness/" 2>/dev/null

cat > "$D/DELIVERY_README.md" << 'EOF'
# RENDER-100 — بستهٔ تحویل (بازسازی r5 پس از recycle)

**باینری لِین:** 2f29ebc3d4711cc2 · **commit:** 38560df2 · **باندل:** render100_lane_r4.bundle (۲۸۱MB)

## محتوا
- REPORT_FA.md — گزارش کامل فارسی (بازسازی + تایید + یافته‌ها)
- SHA256_MANIFEST.txt + ACCEPTANCE_MANIFEST.json — مانیفست‌های تطبیق
- wall/ — دیوار r4: لِین‌های main×3/config/toggle×3/restart + ۶۷ قاب + لاگ‌ها
- corpus/ — ۱۸ برنامهٔ canonical، ۱۸/۱۸ DETERMINISTIC (قاعدهٔ r3f)
- ریشه در r4_battery_results.txt — باتری ۶۷ هدف: ۶۷/۶۷ PASS
- clone/ — بازتولید Stage 7 از باندل (build rc=0، گیت‌ها سبز، وجه اصلی بایت‌دقیق)
- confirmation/ — برگهٔ تایید رندر تعاملی + ۴ وجه + لاگ‌ها
- harness/ — اسکریپت‌های کامل زنجیره (r5_stage1/2/3 + r4_*)
- surviving_records/ — رکوردهای بازماندهٔ جلسات قبل (دست‌نخورده)

## گیت‌های نهایی (باینری 2f29ebc3d4711cc2)
s703 3/3 · s647 17/17 · f714 9/9 · وجوه: 59c1c1c6 / 84bc01df / 7ee8a1f0 — بایت‌دقیق
EOF

cd "$D"
find . -type f ! -name SHA256_MANIFEST.txt ! -name ACCEPTANCE_MANIFEST.json \
     ! -name manifest_run_output.txt ! -name "*.bundle" | sort | \
  xargs sha256sum > SHA256_MANIFEST.txt
python3 "$S/r4_manifest.py" > "$D/manifest_run_output.txt" 2>&1
sha256sum ACCEPTANCE_MANIFEST.json manifest_run_output.txt >> SHA256_MANIFEST.txt
echo "delivery files: $(grep -c . SHA256_MANIFEST.txt)"
echo "verify OK rows: $(sha256sum -c SHA256_MANIFEST.txt 2>/dev/null | grep -c ': OK$')"
ls "$D"
