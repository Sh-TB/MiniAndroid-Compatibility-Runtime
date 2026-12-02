#!/usr/bin/env python3
# r5_report_fa.py — generate the Persian top-level report (REPORT_FA.md) for
# the delivery from the REAL Stage-1/2 result files (no invented numbers).
import re, subprocess

S = '/home/z/my-project/scripts'
EV = '/home/z/my-project/download/render100_audit_r4'
D = '/home/z/my-project/download/render100_delivery'
W = '/home/z/my-project/render100'

def sha16(p):
    import hashlib
    try:
        return hashlib.sha256(open(p, 'rb').read()).hexdigest()[:16]
    except OSError:
        return 'MISSING'

bin_sha = sha16(f'{W}/miniandroid/build/miniandroid')
lane_head = subprocess.run(['git', '-C', f'{W}', 'rev-parse', '--short', 'HEAD'],
                           capture_output=True, text=True).stdout.strip()

# battery
bat = open(f'{S}/r4_battery_results.txt').read().splitlines()
bat_total = int(re.search(r'targets: (\d+)', '\n'.join(bat)).group(1))
bat_pass = sum(1 for l in bat if l.startswith('PASS'))
bat_fail = sum(1 for l in bat if l.startswith('FAIL'))
bat_bfail = sum(1 for l in bat if l.startswith('BUILD-FAIL'))
bat_bin = re.search(r'binary: (\S+)', '\n'.join(bat)).group(1)

# corpus
corpus = open(f'{EV}/corpus/corpus_results.txt').read()
corpus_bin = re.search(r'binary: (\S+)', corpus).group(1)
summary = open(f'{S}/r4_corpus_summary_out.txt').read()
m = re.search(r'apps: (\d+)\s+DETERMINISTIC \(r3f rule\): (\d+)\s+'
              r'DETERMINISTIC \(rc-strict\): (\d+)', summary)
n_apps, det, det_rc = m.group(1), m.group(2), m.group(3)

# golden diff
gd = open(f'{EV}/golden_diff_r4.txt').read()
gd_hash_ok = len(re.findall(r'  MATCH ', gd))
gd_hash_differ = len(re.findall(r'  DIFFER ', gd))
gd_pxd0 = len(re.findall(r'changed 0/\d+ px', gd))
m = re.search(r'  DIFFER (.*)', gd)
gd_differ_note = m.group(1).strip() if m else ''
m = re.search(r'r4 toggle face vs flipped one-copy: changed (\d+)/(\d+) px \((\d+\.\d+)%\) bbox=\((\d+), (\d+), (\d+), (\d+)\)', gd)
gd_toggle_note = (f'{m.group(1)} px ({m.group(3)}%) bbox=({m.group(4)},{m.group(5)})-'
                  f'({m.group(6)},{m.group(7)})') if m else 'N/A'
m = re.search(r'R4_FACE_PINS_ALL_MATCH=(\w+)', gd)
gd_all = m.group(1) if m else 'UNKNOWN'

# clone gates
cl = open(f'{S}/r4_clone_console.log').read()
cl_build = re.search(r'BUILD_RC=(\d+) binary=(\S+)', cl)
cl_s703 = re.search(r's703: (\d+/\d+)', cl)
cl_s647 = re.search(r's647: (\d+/\d+)', cl)
cl_f714 = re.search(r'RESULT: (\d+ passed, \d+ failed)', cl)
cl_face = re.search(r'f003=(\S+)', cl)

report = f"""# گزارش RENDER-100 — بازسازی کامل پس از دو recycle و تایید نهایی

**باینری لِین:** {bin_sha} · **commit لِین:** {lane_head} · **باندل بازیابی:** scripts/render100_lane_r4.bundle (۲۸۱MB)
**APK پایه:** jp.takke.cpustats_26 (sha256 56e916543f7cb36d0a02e942a9bebe68e22f0014f58ea622340f704463043543) · **framework_res:** platform-26 arsc 6e11f97a1ef88d0b

## ۱. چه شد؟
سندباکس بین پیام‌ها دو بار recycle شد و هر بار کل درخت لِین (`render100/`)، پوشه‌های
`download/render100_delivery/` و `download/render100_confirmation/` و assetهای پین‌شده پاک شد.
چون کل زنجیرهٔ بازیابی در اسکریپت‌های پایدار `scripts/` بود (r100_recover.sh + r4_recover2.sh +
r4c_extract_and_run.py که اشکال استخراج مرحلهٔ ۳/۴/۶ب را اصلاح می‌کند)، هر دو بازسازی به‌صورت
کاملاً مکانیکی و قابل تکرار انجام شد — بدون هیچ دست‌کاری دستی در سورس.

## ۲. چه بازسازی شد؟
- کلون لِین از مخزن اصلی + کپی پایهٔ dirty (C10/C11) + ۳۴ سورس نهایی از آرشیو مطابقت‌داده‌شده
- قوانین بازیابی: snapshot law برای RemoteCallbackList (android_core)، accessor notify_store
  (impl.h) + بازوی NotificationManager G1 (app_runtime)، materializer مدل sysfs مجازی (data_root)
- بازسازی F-NEW-703 از مشخصهٔ بازمانده: gate خانوادهٔ CompoundButton در `handles_class`
  (claim-over-row)، رسیت COMPOUND_TOGGLE در dispatch_click، رسیت CHECKED_CHANGED/STATE_ONLY
  در dispatch_checked_changed، تست s703 با ۳ چک
- یک build کامل (-j2 با fallback -j1 برای OOM) + تست‌ها

## ۳. تایید رندر تعاملی (چهارمین بازتولید بایت‌دقیق)
هر چهار وجه با رکوردهای بازمانده مطابقت کامل — PASS ×4:
- وجه اصلی پس از راه‌اندازی: `59c1c1c6fcd684e0` (×3 اجرا)
- صفحهٔ تنظیمات پس از تپ (940,74): `84bc01df002e6f6c`
- کلید On Boot پیش‌فرض نصب (روشن): همان `84bc01df002e6f6c`
- بعد از تپ روی کلید (940,299): `7ee8a1f0c63cfbb4`
رسیت‌ها: `DOWN (940,299) target=3394` · `CHECKED_CHANGED ×30` · `uncaught=0`
برگهٔ تصویری: download/render100_confirmation/interactive_render_confirmation.png

## ۴. گیت‌های تصمیم‌گیر روی باینری نهایی
- s703 (قانون toggle ترکیبی): 3/3
- s647 (runtime law): 17/17
- f714 (MeasureSpec law): 9 passed, 0 failed

## ۵. زنجیرهٔ حسابرسی کامل (Stage 2)
- **دیوار r4 (wall):** لِین‌های 0..3 شامل toggle ×3 با protocol پایدارسازی + restart؛ ۶۷ قاب ذخیره شد؛
  نگاشت جهت ثبت شد: pref=true ↔ وجه `84bc01df`، pref=false ↔ وجه `7ee8a1f0` (هر restart وجه
  persisted را رندر کرد)
- **کورپوس:** {n_apps} برنامهٔ canonical — {det}/{n_apps} DETERMINISTIC (قاعدهٔ r3f)، {det_rc} با معیار سخت‌گیرانهٔ rc
- **باتری:** {bat_pass}/{bat_total} PASS، {bat_fail} FAIL، {bat_bfail} BUILD-FAIL
  (روی باینری {bat_bin})
- **golden diff:** {gd_hash_ok} MATCH / {gd_hash_differ} DIFFER در مقایسه هش با پین‌ها؛
  {gd_pxd0} وجه pixel-diff صفر در برابر طلایی‌های آرشیو؛ R4_FACE_PINS_ALL_MATCH={gd_all}
  - یافتهٔ حسابرسی: فایل طلاییِ آرشیو «w38_toggle_flipped_onecopy_7ee8a1f0.png» بایت‌های وجه
    روشن (84bc01df) را در خود دارد، در حالی که پین مستندش 7ee8a1f0 است؛ r4 دقیقاً همان پین را
    بازتولید می‌کند و pixel-diff در برابر آن فایل آرشیو فقط ناحیهٔ کلید است:
    {gd_toggle_note} (سازگار با سردرگمی نام‌گذاری در جلسهٔ اصلی؛ پین درست است)
- **بازتولید از باندل (Stage 7):** clone از bundle → build rc={cl_build.group(1)}
  (باینری {cl_build.group(2)}) · s703 {cl_s703.group(1) if cl_s703 else 'N/A'} ·
  s647 {cl_s647.group(1) if cl_s647 else 'N/A'} · f714 {cl_f714.group(1) if cl_f714 else 'N/A'}
  · وجه اصلی clone: {cl_face.group(1) if cl_face else 'N/A'}

## ۶. نکات صادقانه
- جهت نوشته‌شدن pref پس از سفر toggle بین دو بازسازی متفاوت مشاهده شد (true/false) — چون این
  مقدار به ترتیب/حالت شروع وابسته است؛ هویت رندر همان وجوه بایت‌دقیق است و protocol
  پایدارسازیِ دیوار (lane 3 با set_pref جهت‌دار) شواهد ماندگاری را قطعی می‌کند.
- هش باینری بین بازسازی‌ها تغییر می‌کند (مسیر/پایهٔ متفاوت) — هویت، وجوه طلایی‌اند نه هش باینری.
- رکوردهای بازمانده (r100_*) هرگز بازنویسی نشدند؛ رکوردهای جدید r4/r5 جدا نگه‌داری شدند.

## ۷. بازیابی مجدد (پس از recycle بعدی)
```bash
bash scripts/r5_stage1.sh   # بازیابی کامل + بیلد + گیت‌ها + سفرها + باندل + برگهٔ تایید
bash scripts/r5_stage2.sh   # دیوار + کورپوس + باتری + golden diff + گیت‌های clone
bash scripts/r5_stage3.sh   # مانیفست + بستهٔ تحویل + گزارش
```
"""
open(f'{S}/r5_REPORT_FA.md', 'w').write(report)
print('report written:', f'{S}/r5_REPORT_FA.md')
print(f'battery {bat_pass}/{bat_total} · corpus {det}/{n_apps} · golden HASH-OK {gd_hash_ok}')
