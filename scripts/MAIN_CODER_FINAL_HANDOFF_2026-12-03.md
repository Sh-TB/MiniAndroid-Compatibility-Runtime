# MAIN CODER FINAL HANDOFF — TWOAPP-8 CLOSEOUT (2026-12-03)

> 交接文档。新码农从零恢复工作所需的一切都在这里；不再需要向 owner 追问历史。
> 状态表在 §P（诚实分类：IMPLEMENTED / BUILD-VERIFIED / RUNTIME-VERIFIED / OBSERVED / PARTIAL / BLOCKED / PENDING）。

## A. 项目与运行时架构（与本任务相关部分）

MiniAndroid = 单进程 Linux 桌面引擎，直接解释执行 APK 的 DEX 字节码（`--execution-mode real-dalvik`），
自绘到 1080×1920 帧序列（`--frames N --frame-delay ms`）。核心链：

```
APK → install --data-root STORE → run --package PKG --frames N
  → ExecutionEngine: parse dex → stage_load_classes → REAL_DALVIK interpreter
  → bridge_to_api / bridge_to_api_w19 / dalvik_bridge_domain_* (API 桥法堆栈)
  → software_renderer → frames/frame_NNN.png (face 哈希 = 文件 SHA-256 前 16 hex)
```

- **分裂构建（Linux，默认）**：`DALVIK_SPLIT=1`（Makefile 默认）编译
  `DALVIK_SPLIT_PARTS`（dalvik_engine_core/invoke/tail, interpreter, opcodes, opcodes_invoke,
  bridge, bridge_domain_*）。**单体 `src/dex/dalvik_engine.cpp` 在 Linux 构建里被排除**
  ——它只被 Windows 构建使用。
- **单体（Windows）**：`scripts/build_windows.sh` 编译 `src/dex/dalvik_engine.cpp`
  （10 万+行）+ 全部 TU → PE32+。
- **法堆栈**：`bridge_to_api_w19`（dalvik_engine.cpp 内）是 W19 CODER-4 法堆栈
  （F-C4-666..F-C4-691），~80 个 col-0 `if (...) { ... return true; }` law 依次匹配。
- **收据**：运行日志含 `[C102-ADAPTER]`、`[EXP071-READLINE]`、`[F-NEW-801-PREFS]` 等
  stderr 标记；`tw_wave2_run.py` 类脚本从日志统计收据数。

## B. 精确当前 HEAD 与提交链

- 本地 main HEAD：见 `git rev-parse HEAD`（本文档随最终提交写入，提交链如下）。
- 链：`ea3deb33`（TWOAPP-6 corpus 恢复+752g/i/h）→ `346b81c5`（session-3c 救援：
  806b/807/808 + 809/809b + win_shims + 拼接修复）→ `fd13cad3`（P1-P3 回归墙复验）
  → 本提交（P4 Windows 打通 + P6 卫生 + 本交接文档）。
- **远端 main（权威）**：`git ls-remote origin main` = `ac5beb2cf…`。
  ⚠️ 本地 `origin/main` 跟踪引用是**陈旧的**（停在 11-19 的 `d7fe7c6c`，W23 幻影）——
  不要信它，只信 ls-remote。本地与远端 **DIVERGED**：远端有本地没有的 TWOAPP-8 wave-2
  提交（F-NEW-801..806、build20/21/22），本地有远端没有的 346b81c5+。推送前必须先
  `git fetch origin && git merge origin/main`（预期小冲突，见 §N）。

## C. WAVE-1 与 WAVE-2 成果

**WAVE-1（前序会话）**：#751/#752/#753 P0 报告研读；DroidTop 行源链静态测绘
（`scripts/tw_row_source_findings.md`）；CPU Spy/CPU Stats 渲染图重生成入库；
f0993a62c 快进（README 双图嵌入）；TWOAPP-6 语料恢复（GitHub HTML releases：
DroidTop v1.12 byte-exact = 版本证明）。

**WAVE-2（TWOAPP-8）**：
- F-NEW-801b/c：SharedPreferences range 臂 + 活副本 35c 拦截（prefs miss=0 ✓）
- grep -H 文件名前缀处理；合成 /proc 进程快照
- F-NEW-804/804b：launcher3+systemui 种子 ApplicationInfo；loadLabel concat 收据
- F-NEW-805：getApplicationLabel（收据 0=应用先调 CHM.keySet）
- F-NEW-806/806b：CHM.keySet/KeySetView.contains 分派 + static newKeySet 桥
- F-NEW-807：平台 CHM 强制桥（越过 bundled-framework 静默 null）
- F-NEW-808：getApplicationIcon → ColorDrawable 合成
- 成果：V0.run readlines 31→**1207**（su 会话脚本循环全活），面
  f6464a6e → **b7d73a91**（×14 确定性 = 历史最佳）：真标题+琥珀"no root"徽章+
  完整工具栏渲染。**行仍被 su 授权门挡住**（C102 count=0，诚实收据）。
- F-NEW-809/809b：CPU Stats 数据臂 `/proc/cpuinfo` 8 核 + `/sys` cpufreq 双桥 →
  CoreRow 行实时频率（300 MHz [0%] (300 MHz - 2.0 GHz)）。**首行 0 MHz 根因 =
  LazyColumn item{} 重组缺口**（运行时快照失效通知未达 item 块），非数据缺失。

## D. F-NEW-801..809 精确发现（法名 → 文件 → 状态）

| 法 | 位置 | 状态 |
|---|---|---|
| F-NEW-801b/c prefs | dalvik_bridge_domain_app_runtime.cpp | RUNTIME-VERIFIED（prefs miss=0）|
| F-NEW-804/804b 种子+loadLabel | 同上 | RUNTIME-VERIFIED（收据在 dt 日志）|
| F-NEW-805 getApplicationLabel | 同上 | BUILD-VERIFIED（运行收据 0）|
| F-NEW-806/806b CHM.keySet | dalvik_bridge_domain_jdk.cpp | RUNTIME-VERIFIED（收据>0 后行门推进到 count=0=授权门）|
| F-NEW-807 平台CHM强桥 | dalvik_bridge_domain_jdk.cpp | RUNTIME-VERIFIED |
| F-NEW-808 getApplicationIcon | dalvik_bridge_domain_app_runtime.cpp | RUNTIME-VERIFIED（徽章渲染）|
| F-NEW-809/809b cpuinfo+cpufreq | dalvik_bridge_domain_io_lang.cpp | RUNTIME-VERIFIED（CoreRow 300MHz）|

**假线索（已排除，勿重查）**：
- CHM 分派未达 bridge ≠ F-068 walk 缺口 —— 806b 证明 static newKeySet 才是入口。
- CPU Stats 首行 ≠ cpuinfo/cpufreq 缺失 —— 809 修完首行依旧 0；真因是 item{} 重组。
- DroidTop setAdapter count=0 ≠ adapter 法缺失 —— 行由 su 授权门 gate
  （`grep C102 tw_dt801.log`：count=0 materialized=0 = 诚实状态）。
- w4_split.py 尾截断 ≠ 唯一伤 —— 头部 splice + 法堆栈内散布 ±1 括号（见 §N）。

## E. DroidTop 执行链（当前钉扎 APK b9877c08…）

```
corpus/droidtop-v1.12.apk (sha256 b9877c08009bd90a…)
→ install --data-root /tmp/store_dt801
→ su 脚本 77 步 stdin 通道（EXP071 readlines ×1207 = 活）
→ /proc/stat 合成快照 per tick
→ V0.run（~1100 行）读脚本 → z0 → MainActivity.n()
→ setAdapter FIRED（C102 count=0 = su 授权 gate）
→ 行格式化 formatter 未触达（row_string_receipts=0）
→ 渲染：工具栏+标题+徽章 ✓（face b7d73a91），主体 0 行（像素分析确认）
```
复现：`python3 scripts/tw_wave2_run.py`（收据=scripts/tw_dt801.json）。
断点=**su 授权授予环节**（DroidTop 需要真 grant su 弹窗→自动允许链）。

## F. 确认根因 × / 已排除假线索

根因（已证实）：
1. w4_split.py 拼接伤 = 顶部 splice（:190）+ 尾截断（6196 vs 6558 行）+
   **法堆栈内散布缺失/多余 `}`**（本会话修复 14+ 处，最后净差 = F672 getProviders
   for-循环闭合 1 个 `}`，见 §N）。
2. CPU Stats 首行 = LazyColumn item{} 重组缺口（809 数据臂后仍 0）。
3. Windows TU 缺 mingw CRT 头 + 依赖头 + 5 处 POSIX 面（已修，见 §H）。
4. README 引用 `download/render100_delivery/spy_reverify_2026-12-02/spy_data_face.png`
   目录随沙箱回收丢失 → 本会话已重生成并按同路径提交（git add -f）。

## G. 实际活跃分派实现 vs 休眠副本

- **活跃**（Linux）：DALVIK_SPLIT=1 的分裂 TU（`DALVIK_SPLIT_PARTS`，Makefile:137）。
- **休眠**（Linux 不编译）：`src/dex/dalvik_engine.cpp` 单体 —— 它只在
  `DALVIK_SPLIT=0`（Makefile:131-135）或 Windows 构建（build_windows.sh:190）用。
- ⚠️ 陷阱：修法时若只改了单体，Linux 回归全部不变（单体休眠）；若只改分裂 TU，
  Windows 构建看不到。**凡改 bridge/engine 法，两处都要同步**（本会话 F690 的
  `_WIN32` 臂即在单体里，分裂 TU 的对应副本在 dalvik_bridge_domain_io_lang.cpp）。

## H. 构建命令、环境与已验证配方

**Linux（canonical）**：
```bash
cd miniandroid && make -j2          # 默认 DALVIK_SPLIT=1 → build/miniandroid (~121MB)
```
- 干净构建 rc=0，仅警告（nlohmann/portablegl 内部）。构建耗时 ~9-10 分钟（-j2）。
- 验证：`scripts/tw_wave2_run.py` + `scripts/r6_surface_wall.py` +
  `scripts/r9_spy_interactive.py` + `scripts/closeout_notepad_lrc_anchors.py`。

**Windows 交叉（本会话打通）**：
```bash
# 工具链（已就位，勿删）：
#   tools/mingw-root/usr/bin/x86_64-w64-mingw32-g++-posix   (gcc 14.2 cross)
#   tools/mingw-root/usr/x86_64-w64-mingw32/{include,lib}    (CRT: mingw-w64-common+x86-64-dev)
#   tools/mingw-root/usr/share/mingw-w64/include             (真实头, common 包)
#   tools/mingw-root/x86_64-w64-mingw32 -> usr/x86_64-w64-mingw32  (symlink, 必需)
MW=/home/z/my-project/tools/mingw-root/usr
$MW/bin/x86_64-w64-mingw32-g++-posix -std=c++17 -O2 -fno-use-linker-plugin \
  -Iscripts/win_shims -I<deps-inc> $(Makefile INCLUDES) \
  src/dex/dalvik_engine.cpp -c -o out.o
```
- 冒烟：`x86_64-w64-mingw32-g++-posix hello.cpp` → **PE32+ executable** ✓
- 单体 TU 语法检查：**0 error**（/tmp/mingw_tu3.log 已失，复跑命令同上）
- 依赖头（png/ft/hb/webp/jpeg/sqlite/curl）：Debian dev 包临时解到 /tmp/windeps/inc
  （平台中立 C 头，够语法/codegen 测试；真分发要用 build_windows.sh 的官方源构建）。
- `-fno-use-linker-plugin`：liblto_plugin.so 未随包提取；链接 .exe 需要（冒烟已证）。
- win_shims：`miniandroid/scripts/win_shims/`（dlfcn/execinfo/malloc/time/utsname/
  openssl EVP 自含 FIPS-180-4 SHA-256/sys）→ build_windows.sh 会拷进 DEP/include。
- **5 处移植修复**（本会话，单体）：`ma_gmtoff()`（_WIN32→0=UTC 虚拟契约）、
  `ma_readlink()`（_WIN32→-1 降级）、`M_PI` guard、`dlopen(path.string().c_str())`
  （真 bug：Windows c_str=wchar_t*）、F672 for 闭合（拼接伤）。

## I. 运行命令与钉扎 APK 身份

| 应用 | APK 路径 | SHA-256 | 复现脚本 | 面/帧钉扎 |
|---|---|---|---|---|
| DroidTop | corpus/droidtop-v1.12.apk | b9877c08009bd90a… | scripts/tw_wave2_run.py | b7d73a91×14（rc=1 已知）|
| CPU Stats | download/render100_assets/cpustats_26.apk | 56e916543f7cb36d…（F-Droid byte-exact）| scripts/r6_surface_wall.py | 581933d4=f000（README 钉扎本尊）|
| CPU Spy | download/render100_assets/cpuspy_20004.apk | 1e5f68da205839d4…（战役钉扎）| scripts/r9_spy_interactive.py | a26dfe32×15 |
| Notepad | upload/fdroid_batch/com.nononsenseapps.notepad_72700.apk | 0d79884020f2a09e… | scripts/closeout_notepad_lrc_anchors.py | 894a69b0×6 |
| LRC Editor | upload/fdroid_batch/com.cg.lrceditor_57.apk | ea720cf8ae77d9dc… | 同上 | 09a653c6=f000；f1-5=ea62ee67（状态条时钟 tick，内容区零差异）|

注：cpustats/cpuspy 在 download/（gitignored）——**回收即失**，恢复命令：
```bash
curl -sL -o download/render100_assets/cpustats_26.apk https://f-droid.org/repo/jp.takke.cpustats_26.apk
curl -sL -o download/render100_assets/cpuspy_20004.apk https://f-droid.org/repo/com.zoffcc.applications.cpuspy_20004.apk
# 验证：56e91654… / 1e5f68da… byte-exact
```

## J. 截图哈希与基线对照（本会话复验，全部与钉扎一致）

- DroidTop face `b7d73a915c609186` ×14 确定性；收据 json byte-identical
  （readlines 1207 / C102×1 / prefs_miss 0 / row_string 0）。
- CPU Stats r6 wall **62/62 收据行逐字一致**（PASS1=PASS2）；动画帧
  e65ccba8/62593a0c/5212a530/100b1c3e/59c1c1c6 = 确定性帧索引动画（非回归）。
- CPU Spy interact×10 + coldstart×5 全 `a26dfe32df0b5285`。
- notepad 894a69b0×6；lrceditor f000=09a653c6（钉扎）+ f1-5=ea62ee67
  （y≥1850 状态条时钟推进，内容区 y<1840 零像素差；基线日志 diff_px 4431,0,0,0 同型）。

## K. 已知回归 / 未决 / 阻塞

1. **DroidTop 行渲染**（PARTIAL）：C102 count=0 —— su 授权门未自动放行。
   下一查：EXP071 su 会话 grant 流（引擎侧自动-yes 或 shell 通道 grant 注入）。
2. **CPU Stats 首行**（PARTIAL）：item{} 重组缺口。下一查：Compose/LazyColumn
   快照失效通知链（引擎侧 state 通知 → item lambda 重执行）。
3. **Windows 完整构建**（PARTIAL→BUILDABLE）：单体 TU 语法 0 错 ✓，PE32+ 冒烟 ✓；
   codegen -O2 出 .o 与全引擎链接未完成（依赖库需按 build_windows.sh 从官方源构建）。
4. **GitHub 推送/回评**（BLOCKED）：PAT 失效（push → "Invalid username or token"；
   API → 401 "Bad credentials"）。**远端合并已在本地完成**：merge origin/main
   (ac5beb2cf) = 提交 d3db16df9，7 冲突全取 session-3 演化侧（逐 hunk 验证），
   合并树 make rc=0 + DT 钉扎 b7d73a91×14 复现 ✓。新 PAT 到位后只需
   `git push origin main`（本地已包含远端全部历史，fast-forward）。⚠️ 安全：
   收官会话日志中曾打印过 credential.helper 内容（PAT 已失效仍应轮换）——
   新 token 绝不入文档/日志。
5. **v0.0.6.3 发布包**（PENDING）：无 RELEASE_v0.0.6.3.md；Linux zip 未打。
   模板：docs/releases/RELEASE_v0.0.6.2.md。
6. **ProcessLens 语料**（BLOCKED）：owner 未寻获（r4/r5 记录），勿自造替代品。

## L. 新码农下一步（优先级序）

1. `git fetch origin && git merge origin/main`（解决远端 TWOAPP-8 提交与本地
   救援提交的合并；冲突预期在 README/evidence json —— 保留双方语义）。
2. 用有效 PAT 推送 + #748 终评（§O）。
3. MinGW codegen 完成验证 → 全引擎 Windows 构建（先按 build_windows.sh 构建依赖库）。
4. DroidTop su 授权门（§K.1）→ 行渲染出口（行可见+新面哈希）。
5. CPU Stats item{} 重组（§K.2）→ 首行修复 → README 首图更新。
6. v0.0.6.3 打包（Linux zip 先行）+ RELEASE notes。
7. 回归墙 5 应用每波必验（§I 脚本，钉扎=§J）。

## M. 不可随意修改的文件/函数

- `miniandroid/src/dex/dalvik_engine.cpp` 的 `bridge_to_api_w19` 法堆栈：拼接修复后
  刚刚 parse-clean；任何 brace 级改动先跑 `python3 scripts/w19_brace_audit.py 39124 <end>`
  + g++ -fsyntax-only（分裂 TU 不含它，Linux 构建不会暴露它的语法错！）。
- `miniandroid/scripts/win_shims/**`：openssl EVP shim 是自含 FIPS-180-4 实现，
  改动会破坏哈希语义。
- `scripts/tw_dt801.json` / `scripts/r9_spy_interactive.json` /
  `scripts/closeout_notepad_lrc_anchors.json`：钉扎收据，改动=历史证据丢失。
- `Makefile` DALVIK_SPLIT 分支（:131-148）：分裂/单体切换语义。
- `corpus/droidtop-v1.12.apk`：唯一幸存的 twoapp 语料，byte-exact 钉扎。

## N. 危险操作与已知失败模式

1. **`scripts/w4_split.py` 永勿重跑**（除非先独立证明其损坏已修）——它造成：
   顶部 splice、尾截断、法堆栈散布 brace 丢失。修复记录：`scripts/interp_splice_fix.py`
   + 本会话 w19 修复（14+ 处 brace：sdf case-y/case-S、F666/F668 循环、F669 ×8、
   F672 for、F673 if、F677 嵌套、F687 排序、F689 BitSet×2、sdf ×6、F672 for=最后净差）。
2. **本地 origin/main 跟踪引用是陈旧的**（d7fe7c6c, 11-19）——只信 ls-remote。
3. **沙箱回收**会清 /tmp + download/ 未跟踪文件 + build/ 目标树（本会话实证 2 次）。
   规则：重要产物立刻 `git add`（download/ 需 `-f`）+ 提交。
4. **build_dev/miniandroid 是 11-19 旧二进制**——勿用它宣称新源码生效（P5 规则）。
5. mingw-root（243MB）/mdebs（60MB）故意不入库（.gitignore）；但丢失后可重建：
   debs 在 tools/mdebs/*.deb，`dpkg-deb -x` 即恢复（见 §H）。
6. `apt-get install` 被 dpkg lock 挡 → 用 `apt-get download` + `dpkg-deb -x` 路线（已验证）。
7. mingw 链接需 `-fno-use-linker-plugin`（liblto_plugin.so 未提取）。
8. 收据脚本会 `rm -rf` 输出目录——重跑前确认钉扎 json 已提交。
9. 凭据在 .git/config credential.helper（勿打印勿提交勿上传）。

## O. GitHub Issue / 证据链接

- **#748**（TWOAPP 总账）：每波追评；本次终评含 b7d73a91×14、回归墙 5/5、Windows 打通。
- #599（架构承重墙）/#720：面哈希更新时同步。
- #751 GL / #752 尺寸 / #753 fillAfter：WAVE-3/4/5 计划见 scripts/TWOAPP_wave_plan_2026-12-03.md。
- 证据文件（本会话，均入库）：scripts/tw_dt801.{log,json}、scripts/r9_spy_interactive.{log,json}、
  scripts/r6_surface_results.txt、scripts/closeout_notepad_lrc_anchors.{py,json}、
  download/render100_delivery/spy_reverify_2026-12-02/spy_data_face.png（git add -f）、
  scripts/w19_brace_audit.py、scripts/interp_splice_fix.py。
- Issue 写入：`bash scripts/post_issue_comments.sh <issue> <body-file>`（PAT 有效时）。

## P. 诚实状态表

| 项 | 状态 | 证据 |
|---|---|---|
| 语料 5/5 恢复+钉扎验证 | RUNTIME-VERIFIED | §I 表；cpustats/cpuspy byte-exact |
| Linux 引擎构建=当前源码 | BUILD-VERIFIED | 本会话 make rc=0（重建至 §B 链 HEAD）|
| DroidTop b7d73a91×14 | RUNTIME-VERIFIED | tw_dt801.json byte-identical；像素分析=标题+徽章 ✓ 行 0 |
| DroidTop 行渲染 | PARTIAL | C102 count=0 su 授权门（§K.1）|
| CPU Stats 主面+全墙 | RUNTIME-VERIFIED | r6 62/62 收据行=钉扎 |
| CPU Stats 首行 | PARTIAL | 809 数据臂 ✓；item{} 重组缺口（§K.2）|
| CPU Spy a26dfe32×15 | RUNTIME-VERIFIED | r9 json byte-exact |
| Notepad/LRC 锚定 | RUNTIME-VERIFIED | 894a69b0×6；09a653c6 f0 ✓（f1-5 时钟变体已解释）|
| w4_split 拼接伤修复 | BUILD-VERIFIED | g++ 单体语法 0 错 + w19_brace_audit 深度归位 |
| Windows 交叉工具链+TU codegen | BUILD-VERIFIED | PE32+ 冒烟 ✓；io_lang.cpp → pe-x86-64 .o（7.7MB, 10503 符号）；⚠️ 单体 codegen 超 COFF section 上限（"file too big"）→ Windows 必须用分裂 TU 集（build_windows.sh SRCS 需改，交接 §K.3）|
| Windows 核心 12 TU 语法 | BUILD-VERIFIED | mingw sweep 全 0 错（engine_core/invoke/interpreter/opcodes/opcodes_invoke/bridge/tail/jdk/android_core/ui_graphics/app_runtime + io_lang）|
| F-NEW-801..809 | RUNTIME-VERIFIED（§D） | 收据链 |
| README 引用完整性 | PARTIAL | spy_data_face.png 已重生成提交；其余链接全验证 ✓ |
| v0.0.6.3 发布包 | PENDING | 无 release notes；Linux zip 未打（§K.5）|
| GitHub 推送+回评 | BLOCKED | PAT 401（§K.4）|
| ProcessLens 语料 | BLOCKED | 不可恢复（r4/r5）|

## Q. 恢复命令速查（新码农第一小时）

```bash
cd /home/z/my-project
git status && git ls-remote origin main    # 别信本地 origin/main
ls corpus/ upload/fdroid_batch/ upload/handoff_apks/   # 语料
ls tools/mingw-root/usr/bin/               # Windows 交叉工具链
# 引擎没 binary 就先构建（~10 分钟）：
cd miniandroid && make -j2 && cd ..
# 回归墙：
python3 scripts/tw_wave2_run.py            # DroidTop → tw_dt801.json
python3 scripts/r6_surface_wall.py         # CPU Stats → r6_surface_results.txt
python3 scripts/r9_spy_interactive.py      # Spy → r9_spy_interactive.json
python3 scripts/closeout_notepad_lrc_anchors.py
```




