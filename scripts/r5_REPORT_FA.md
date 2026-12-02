# گزارش RENDER-100 — بازسازی کامل پس از دو recycle و تایید نهایی

**باینری لِین:** 2f29ebc3d4711cc2 · **commit لِین:** 38560df2 · **باندل بازیابی:** scripts/render100_lane_r4.bundle (۲۸۱MB)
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
- **کورپوس:** 18 برنامهٔ canonical — 18/18 DETERMINISTIC (قاعدهٔ r3f)، 7 با معیار سخت‌گیرانهٔ rc
- **باتری:** 67/67 PASS، 0 FAIL، 0 BUILD-FAIL
  (روی باینری 2f29ebc3d4711cc2)
- **golden diff:** 11 MATCH / 1 DIFFER در مقایسه هش با پین‌ها؛
  3 وجه pixel-diff صفر در برابر طلایی‌های آرشیو؛ R4_FACE_PINS_ALL_MATCH=True
  - یافتهٔ حسابرسی: فایل طلاییِ آرشیو «w38_toggle_flipped_onecopy_7ee8a1f0.png» بایت‌های وجه
    روشن (84bc01df) را در خود دارد، در حالی که پین مستندش 7ee8a1f0 است؛ r4 دقیقاً همان پین را
    بازتولید می‌کند و pixel-diff در برابر آن فایل آرشیو فقط ناحیهٔ کلید است:
    2209 px (0.1065%) bbox=(972,165)-(1019,212) (سازگار با سردرگمی نام‌گذاری در جلسهٔ اصلی؛ پین درست است)
- **بازتولید از باندل (Stage 7):** clone از bundle → build rc=0
  (باینری c80506a3b7da938c) · s703 3/3 ·
  s647 17/17 · f714 9 passed, 0 failed
  · وجه اصلی clone: 59c1c1c6fcd684e0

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
