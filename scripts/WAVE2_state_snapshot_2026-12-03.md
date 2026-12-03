# TWOAPP-8 WAVE-2 状态快照（2026-12-03，基线 e7072f53f）

## 已发布并独立验证 ✅
- **main = 64a64af2b**（本地=远端 SHA 一致）；CPU Spy `a26dfe32…` / CPU Stats `581933d4…`
  双渲染图已入库，远端字节哈希 = 战役钉扎本尊；README 首页执行成就区双图就位。
- 6 条评论公开可见：#748 进度（issuecomment-7369849035）、#599/-7369863263、#720/-7369863758、
  #753/-7369864180、#752/-7369864545、#751/-7369864949（triage 全部带复现/契约/出口标准）。
- 大工作计划 = 仓库 `scripts/TWOAPP_wave_plan_2026-12-03.md`（WAVE-1..6）。

## WAVE-2 四层根因链（全部已提交 e7072f53f，含证据 tw_dt801.log/json）
1. **ODR 活副本**：`SharedPreferences.getBoolean` 走 invoke-interface，REC-MISS；
   引擎有两个同名 `execute_invoke_interface`（engine.cpp 副本=休眠，**opcodes_invoke.cpp:2385=活**）。
   → F-NEW-801c 拦截已入活副本：40 次触发、miss 清零、prefs 默认值语义正确。
2. **grep -H 前缀法（主根因）**：su 脚本=`grep -svH '^intr ' /proc/stat … /proc/[0-9]*/stat`，
   V0.run 解析器按 `<file>:` 前缀路由行；引擎原先服务无前缀行→全部被丢。
   → F-NEW-803 前缀法落地后收据出现 `/proc/uptime:86400.12` 前缀行 + ps 行，
   **面已变化 b7d73a91→f6464a6e**（确定性 ×14）。
3. **进程 glob**：F-NEW-803b 补 `/proc/[0-9]*/stat` 臂（8 确定性进程行，utime/stime 逐 tick 增长）。
4. **运行杀手**：合成包名（systemui/launcher3）查包 → deferred NameNotFoundException + null 结果
   → null.toString NPE → V0.run 一轮即死。→ F-NEW-804（种子 ApplicationInfo）+
   F-NEW-804b（loadLabel 永不 null）已入 **app_runtime.cpp:9588 真身**（monolith 在分件模式=休眠）。

## 下次会话继续清单（按序）
1. `git checkout -- miniandroid/src/dex/dalvik_interpreter.cpp`（切分器 de-static 损坏：:190 起成员缺失）
2. 重放 F-NEW-801b（range 臂 prefs 拦截，插入点 = dalvik_interpreter.cpp `bool recursively_invoked = false;`
   之后、`if (config_.enable_api_bridge) {` 之前；旧代码在本提交历史 e7072f53f^ 可查）
3. `make -j2`（分件模式默认）；若 engine_invoke 等生成件再报错 → 先
   `git checkout -- miniandroid/src/dex/dalvik_engine_invoke.cpp dalvik_engine_core.cpp
   dalvik_engine_tail.cpp dalvik_bridge.cpp dalvik_engine_internal.h`
   （= HEAD 版生成件，编译通过）再重试；**勿再运行 w4_split.py**（会损 internal.h，
   diag_env 函数体泄漏；family map 已重生成但切分器仍错切）。
4. `python3 scripts/tw_wave2_run.py` 验证：目标 = adapter_receipts>1、row_string_receipts>0、
   行渲染新面哈希；回评 #748。
5. 回归墙：notepad `894a69b0…` / lrceditor `09a653c6…` / CPU Spy `a26dfe32` / CPU Stats `581933d4`。
6. 不论成败：如实提交（修好=新面哈希+#748 追评；修不好=证据+下一个假设）。

## 备忘
- token 已在 .git/config credential.helper（勿打印勿提交）。
- 引擎二进制 = build18 前状态可用（面 f6464a6e）；interpreter 损坏 = 仅影响下次重建起点。
- 关键判别事实：35c 拦截 0 触发 ≠ 补丁无效，而是调用形态/真身问题——一切以收据为准。
