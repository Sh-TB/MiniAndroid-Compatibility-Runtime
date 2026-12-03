# MiniAndroid 大工作计划（2026-12-03 起波次表）

状态基线：main=f0993a62c（本地就绪，待有效 PAT 推送）；双间谍语料复验钉扎全部逐字节复现
（CPU Spy a26dfe32 / CPU Stats 581933d4）；TWOAPP-8 证据链已入库。

## WAVE-1（当前会话已完成/就绪）
- [x] #751/#752/#753 P0 报告研读（GL 分层交替 / F6 尺寸未达 DeviceMetrics / F7 fillAfter 无效）
- [x] TWOAPP-8 行源链静态测绘入库（scripts/tw_row_source_findings.md）
- [x] 修复上轮断链：CPU Spy/CPU Stats 渲染图重新生成并入库（SHA 钉扎逐字节一致）
- [x] main 快进合并至 f0993a62c（含 README 首页执行成就区双图嵌入）
- [ ] 推送 GitHub —— **阻塞：PAT 过期**，需新 token

## WAVE-2：DroidTop 行渲染（TWOAPP-8b）
入口：setAdapter count=0；出口：行可见 + 新面哈希 + #748 报告。
1. EOF 探针：su stdin 通道在脚本 stdout 消费完后投递 EOF（先回归 notepad/lrceditor
   ——它们的循环可能依赖通道常开）。
2. 若 EOF 不解锁：引擎级 hook `Lb/z0;.<init>` 构造计数，重跑二分管道断点。
3. V0.run（~1100 行）全量 dump 静态兜底映射 parse→n() 交接。
4. 成功后：截图 + 新面哈希 + 提交 + #748 追评。

## WAVE-3：F7 fillAfter（issue #753）
1. 自建探针 APK fillfix.apk（两按钮一 ImageView，RotateAnimation 0→90 @1000ms，
   一侧 setFillAfter(true)）。
2. 复现：frame_011（≈2700ms）两像素带对比；修复渲染遍历的
   elapsed≥duration 分支（mFillAfter=true 时应用终态矩阵而非清除）。
3. 出口：fill 侧 top=红 bottom=蓝、nofill 侧 upright；锚定哈希入库 + 回评 #753。

## WAVE-4：F6 显示尺寸（issue #752）
1. 探针 counter.apk 双跑：基线 1080×1920 vs --width 720 --height 1280。
2. 修复 DeviceMetrics 注水链路（DisplayMetrics.widthPixels/density/scaledDensity 全链）。
3. 出口：720 跑的根 bounds=(0,0,720,1280)；--dump-view-tree 对比入库 + 回评 #752。

## WAVE-5：GL 合成（issue #751）
1. 最小探针：GLSurfaceView+View 层级叠加 app（或 Vector Pinball 语料 F-Droid vc43，
   sha256 ffda0d9c…）。
2. 修复 present 路径：GL 层与 View 层同帧合成。
3. 出口：8 帧无黑白交替；tap 命中不再因坐标错位而丢。

## WAVE-6：战役收口
- #748 追加 TWOAPP-8 报告；#599/#720 如有新面哈希同步。
- ProcessLens 语料复活再试（owner 未寻获记录于 r4/r5）。
- 回归墙：notepad 894a69b0 / lrceditor 09a653c6 / dmfs 字节级锚定每波必验。

## 阻塞与依赖（如实）
- GitHub 写入 = 需要新的 PAT（现行凭据 401）。WAVE-1 推送、各波回评均依赖它。
- 沙盒回收会抹 /tmp 与未跟踪产物：引擎二进制、语料、渲染图必须随证据提交（本轮已照此执行）。
