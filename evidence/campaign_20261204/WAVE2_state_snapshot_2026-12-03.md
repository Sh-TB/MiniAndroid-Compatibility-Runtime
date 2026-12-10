# TWOAPP-8 WAVE-2 状态快照 v2（2026-12-03 会话2，基线 213536da5）

## 本会话完成 ✅
1. **WAVE-2 完全恢复**：dalvik_interpreter.cpp + dalvik_opcodes_invoke.cpp 整体从
   64a64af2b（最后已知良好构建代）恢复——切分器损伤=顶部 splice（:190）+ 尾部截断
   （6558 vs 6196 行）；`scripts/interp_splice_fix.py` = 修复脚本（留档）。
2. **F-NEW-801b**（range 臂 prefs 拦截）+ **F-NEW-801c**（活副本 35c 拦截）重放 ✓
3. **干净构建证明**：build20/21/22 全部零错误完成（增量 10 单元 ~3 分钟）。
4. **DroidTop 基线复现**：面 f6464a6e ×14 确定性 ✓；prefs miss=0 ✓
5. **标签链推进**（运行从 1 行推进到 2 行查询后死）：
   - F-NEW-804 触发✓（launcher3+systemui 种子 ApplicationInfo）
   - F-NEW-804b loadLabel 触发✓（concat("unknown",…) 收据；无日志行）
   - F-NEW-805 getApplicationLabel 已加（收据 0=应用实际先调 CHM.keySet，见下）
   - F-NEW-806 CHM.keySet/KeySetView.contains 已加（收据 0=分派层未达 bridge_to_api，
     下会话首查：F-068 walk 的 runtime-class 臂 or try_recursive_invoke 的 CHM 路径）
6. **回归墙字节稳定**：CPU Stats 主面 frame_000 = **581933d4 = README 钉扎本尊** ✓；
   后续帧动画（5212a530/e65ccba8/62593a0c/100b1c3e/59c1c1c6）与上会话逐字节一致
   = 确定性帧索引动画，非回归；hide/exit/about MISMATCH=已知旧档案演进错配。
7. before 截图存档：`download/cpustats_firstrow_before_2026-12-03.png`

## CPU Stats 首行 bug 调查（PENDING 实现）
- 症状：首行圆框空 + "0 MHz [Core 1: 0%] (0 MHz - 0 MHz)"；Core1-5 行正常（彩条在框内）。
- 数据侧假设：首行=CPU 总览行，其频率源（/sys/devices/system/cpu/cpuN/cpufreq/
  scaling_cur_freq 或 /proc/cpuinfo）引擎未服务→0 MHz→条宽 0→空框。
- 证据：virtual_proc_snapshot_command 只覆盖 stat/meminfo/loadavg/uptime/ps/top/id/which/echo；
  无 cpuinfo/cpufreq 臂。
- 下一步：加 /proc/cpuinfo + cpufreq 合成臂（确定性 8 核 300-2000 MHz）→重建→
  before/after 对照（同 APK 同条件）→回归墙重跑。

## Windows x64（BLOCKED→PENDING）
- 移植面调查完成：无 WIN32 分支；依赖 pthread/dlfcn/sys/mman/x86intrin；CMakeLists 存在。
- mingw-w64 安装 BLOCKED：dpkg lock 被容器进程持有（两次重试失败）。
- 下一步：重试 `apt-get install gcc-mingw-w64-x86-64 g++-mingw-w64-x86-64`；若成功先
  单 TU 试编译（io_lang 最小依赖），统计真实移植工作量后给诚实评估。

## 下会话任务队列（优先级序）
1. CHM.keySet 分派层排查（806 收据 0 的原因）→ DroidTop 行门打通
2. CPU Stats 首行 cpuinfo/cpufreq 臂 → before/after
3. mingw 重试 → Windows 分发
4. notepad/lrceditor corpus 重恢复 + 钉扎核验（本会话 corpus 缺 APK 未跑）
5. v0.0.6.3 发布包（Linux zip 先行；README 面更新=随首行修复后）

## 备忘
- 本会话 HEAD 链：47bdc1d63(family map)→213536da5(恢复)→本提交(证据)。
- token 在 .git/config credential.helper（勿打印勿提交）。
- 引擎二进制 = build22 可用（121MB）。
