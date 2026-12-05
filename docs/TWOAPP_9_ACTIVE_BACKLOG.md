# TWOAPP-9 ACTIVE BACKLOG (2026-12-03, 自主工程战役)

> 规则：每批工作后更新此文档；不覆盖历史证据；任务 ID 唯一；状态 ∈
> PENDING/INVESTIGATING/IMPLEMENTING/IMPLEMENTED/TESTED/PARTIAL/BLOCKED/DEFERRED。
> 配套交接：docs/TWOAPP_9_HANDOFF.md；上期交接：scripts/MAIN_CODER_FINAL_HANDOFF_2026-12-03.md。

## 工作流总览（mandate §3 A-J → 仓库映射）

| WS | 领域 | 主要文件 | 状态 |
|---|---|---|---|
| A | 运行时/Dalvik 引擎 | src/dex/*.cpp | 活跃 |
| B | Android API 兼容 | src/dex/dalvik_bridge_domain_*.cpp | 活跃 |
| C | UI 渲染/布局 | src/renderer/, ui_graphics laws | 活跃 |
| D | APK 兼容战役 | corpus/, upload/canonical_apks/ | 活跃 |
| E | 运行时稳定性 | interpreter/crash paths | 待启动 |
| F | CPU/性能 | Makefile, interpreter hot loop | 待启动 |
| G | 构建系统 | Makefile, scripts/build_windows.sh, tools/mingw-root | 活跃 |
| H | 测试基建 | miniandroid/tests/ (130 files) | 待启动 |
| I | 文档/仓库卫生 | README.md, docs/ | 活跃 |
| J | GitHub Issue 完结 | evidence 文件（API 写入被 401 挡） | 本地推进 |

## 基线锚（不许回归）

- 引擎二进制 miniandroid/build/miniandroid 121MB；Linux make rc=0。
- 面/收据钉扎：DT `b7d73a91`×14（readlines 1207, C102×1）；CPUStats r6 62/62 行
  （f000=`581933d4`）；Spy `a26dfe32`×15；notepad `894a69b0`×6；lrc f0=`09a653c6`
  （f1-5=ea62ee67 状态条时钟 tick）。
- 每批改动后跑：`python3 scripts/tw_wave2_run.py`（DT）+ 按改动面选 r6/r9/np-lrc。
- 回归脚本：tw_wave2_run.py / r6_surface_wall.py / r9_spy_interactive.py /
  closeout_notepad_lrc_anchors.py（详见上期交接 §Q）。

## 中型任务（30 目标；每项含验收标准）

| ID | 描述 | 文件/Issue | 优先 | 依赖 | 状态 | 验收 | 证据 |
|---|---|---|---|---|---|---|---|
| T9-M01 | Animation 状态族持久化：setDuration/setStartOffset/setFillAfter/setFillBefore/setRepeatCount 存到堆对象字段；getDuration/computeDurationHint/hasStarted/hasEnded 读回真实值（现在 getDuration 硬编码 300、hasStarted 恒 false = 语义 bug） | ui_graphics.cpp:5957-5989 | P1 | - | IMPLEMENTED→TESTED | r6 墙 62/62 不变；新单测断言 getDuration==setDuration 值 | T9-B01 |
| T9-M02 | #753 fillAfter 渲染端 | renderer + ui_graphics | P1 | T9-M01 | **PARTIAL（侦查完成）**：视图动画执行层不存在（View.startAnimation 无 law、无逐帧变换、无 elapsed 分支——wave plan 假设与现实不符）；需新建：Animation 子类 ctor 参数存储（Rotate/Alpha/Translate/Scale）+ 插值 + view_renderer 逐帧矩阵 + fillAfter 终态应用；M01 的 fill_after 字段已就绪 | 探针动画终态保持 | scripts/TWOAPP_wave_plan WAVE-3 重估 |
| T9-M03 | #752 DeviceMetrics 注入链 | app_runtime/DeviceMetrics | P1 | - | **TESTED**：根因=--width/--height 旗标解析后无任何消费者（死线）+ S222 物化臂硬编码 1080x1920/2.625/420。修复=res_config override_device_screen()+MINIANDROID_SCREEN env（px+dp 换算+可逆）+ opcodes/engine_tail 两硬编码臂改读 device_config + main.cpp cmd_run 接线。单测 13/13；720x1280 帧尺寸实证；默认值双墙逐字节不变 | tests/t9_device_screen_test.cpp |
| T9-M04 | Windows 构建切换到分裂 TU 集：build_windows.sh SRCS = DALVIK_SPLIT_PARTS（单体已证超 COFF 上限） | build_windows.sh:190, Makefile:137 | P1 | mingw-root 工具链 ✓ | PENDING | 12+ 分裂 TU 全部 -c 产出 pe-x86-64 .o | io_lang ✓ 已证 |
| T9-M05 | Windows 依赖库构建（zlib/png/freetype/harfbuzz/fribidi/webp/jpeg 官方源 × mingw） | build_windows.sh:60-110 | P2 | T9-M04 | PENDING | 各库 .a 产出 + 头安装 DEP/ | - |
| T9-M06 | Windows 全引擎链接 → miniandroid.exe | build_windows.sh | P2 | T9-M04,M05 | PENDING | PE32+ 可执行 + --help 运行 | - |
| T9-M07 | DroidTop su 授权门：EXP071 su 会话 grant 自动放行链 → C102 count>0 | engine io_lang su law | P2 | - | PENDING | tw_dt801.json adapter_receipts>1 且 row_string>0；新面哈希 | - |
| T9-M08 | CPU Stats 首行 item{} 重组缺口：state 快照失效通知链 | Compose shadow 层 | P2 | - | PENDING | f000 新哈希且首行频率≠0；Core 行不回归 | - |
| T9-M09 | 测试基建盘点：130 个 test 文件哪些实际执行？Makefile test target 状态 | Makefile, tests/ | P1 | - | INVESTIGATING | 报告：可跑/不跑/假阳性清单 | - |
| T9-M10 | 警告清理批次 1 | rebuild log 清单 | P3 | - | **IMPLEMENTED（进行中）**：全量重建暴露真实基线 399（增量构建掩盖）；级联头修复 7 处（android_stubs/vtable_dispatch/shadow_registry/quickjs pragma/webview/manifest/runtime_metadata）→ **206**（-48%）；剩余=webview JS 回调 71（结构性签名）+三方+C 级小项。**新发现：全闭包测试电池 50 二进制=5.4GB 爆 10G 磁盘 → 电池须分套运行+即用即删（T9-M09 发现）** | rb9.log 206 警告 rc=0 |
| T9-M11 | 警告清理批次 2：6 when-initialized-here + 5 unused-variable（真实小修） | 同上 | P3 | - | PENDING | 同上 | - |
| T9-M12 | v0.0.6.3 打包：Linux zip + RELEASE_v0.0.6.3.md（模板=RELEASE_v0.0.6.2.md） | docs/releases/ | P3 | - | PENDING | zip 内 binary+README+校验和；notes 入库 | - |
| T9-M13 | canonical_apks 交互战役：8 个简单应用 tap/导航/持久化矩阵 | upload/canonical_apks/ | P2 | - | PENDING | 每应用 rc+帧哈希+异常清单入库 | - |
| T9-M14 | 重复运行一致性审计：DT/spy/r6 三脚本各跑 2 遍 diff | scripts/ | P2 | - | PENDING | 零差异报告入库 | - |
| T9-M15 | #751 GL 合成最小复现（语料: bouncy vc43） | renderer/gles | P3 | - | PENDING | 8 帧无黑白交替 | - |
| T9-M16 | Makefile overriding-recipe 警告修复 | Makefile | P3 | - | **TESTED**：legacy 5-target 空规则块（P0 注释自证废弃）删除，pattern rule 独立；overriding/ignoring 警告 0 | make -n 零警告 |
| T9-M17 | 崩溃路径审计：crash.log 全仓库扫描归类 | logs | P3 | - | PENDING | 分类表入库 | - |
| T9-M18 | README 全链接自动校验脚本+修复 | scripts+README | P3 | - | PENDING | 校验脚本入库 0 missing | - |
| T9-M19 | JNI 边界审计：JNI* law 覆盖面 vs Android NDK 常用面 | bridge TUs | P3 | - | PENDING | 缺口清单 | - |
| T9-M20 | SharedPreferences 契约测试：getX 默认值矩阵 | tests/ | P2 | - | PENDING | 全 pass 单测 | - |
| T9-M21 | Intent/URI 解析边界：畸形 URI/extra 矩阵 | io_lang Uri laws | P2 | - | PENDING | 不崩溃+合理 null | - |
| T9-M22 | 字体度量审计：Paint.measureText/FontMetrics vs 预期 | fonts/ | P3 | - | PENDING | 偏差报告 | - |
| T9-M23 | 触摸事件命中测试矩阵：ScrollView/ListView 嵌套 | renderer | P3 | - | PENDING | 命中报告 | - |
| T9-M24 | 资源清理审计：Bitmap/Drawable 释放路径 | graphics | P3 | - | PENDING | 泄漏点清单 | - |
| T9-M25 | 增量构建时延测量与 -MMD 缓存健康 | Makefile | P3 | - | PENDING | before/after 秒数 | - |
| T9-M26 | interpreter 热循环分配审计（性能） | interpreter | P3 | - | PENDING | 分配计数 before/after | - |
| T9-M27 | 密度换算 audit：dp/sp/px 全链 | resources | P3 | - | PENDING | 换算表 | - |
| T9-M28 | exception 传播审计：throw_deferred 覆盖 vs Java 检查异常 | engine | P3 | - | PENDING | 缺口清单 | - |
| T9-M29 | String 家族审计：format/substring/编码边界 | jdk domain | P2 | - | PENDING | 边界报告 | - |
| T9-M30 | 反射审计：setAccessible/Method.invoke 已修面回归 | jdk domain | P3 | - | PENDING | 回归通过 | - |

## 小任务工厂（100 目标；逐批执行、逐批勾销）

### 批次 1（T9-B01..）：Animation 状态族 + 语义小修（P1）
- [x] T9-B01 setDuration 存储到对象字段 `__anim_duration_ms__`（默认 300 保留 AOSP 默认）
- [x] T9-B02 getDuration 读回存储值
- [x] T9-B03 computeDurationHint = duration + startOffset
- [x] T9-B04 setStartOffset 存 `__anim_start_offset_ms__`
- [x] T9-B05 getStartOffset 读回（新 getter law——先查 AOSP 是否有；有则加）
- [x] T9-B06 setFillAfter/setFillBefore 存布尔字段
- [x] T9-B07 getFillAfter/getFillBefore 读回（若 DEX 有调用证据）
- [x] T9-B08 setRepeatCount 存储+getRepeatCount 读回
- [x] T9-B09 hasStarted/hasEnded 反映真实状态字段（start() 置 started）
- [x] T9-B10 新增单测 tests/t9_anim_state_test.cpp 断言存储/读回矩阵
- [x] T9-B11 r6 墙回归（动画帧哈希不变=确定性保持）
- [x] T9-B12 提交+收据

（执行中随时追加新发现缺陷；不从 faux 拆分凑数。）

### 批次 2（预登记）：警告清理+测试盘点
- [ ] T9-B13 unused-parameter [[maybe_unused]] 批 1（engine_core/invoke）
- [ ] T9-B14 unused-parameter 批 2（bridge domains）
- [ ] T9-B15 unused-variable 真修 5 处
- [ ] T9-B16 when-initialized-here 6 处重排
- [ ] T9-B17 Makefile overriding recipe 定位修复
- [ ] T9-B18 tests 盘点报告（可跑/不跑/假阳性）
- [ ] T9-B19 失联测试接回 ≥3 个
- [ ] T9-B20 假阳性断言修正 ≥2 处

### 批次 3（预登记）：#752 DeviceMetrics 注入
- [ ] T9-B21 定位 DisplayMetrics 构造点
- [ ] T9-B22 width/height 命令行旗标贯通
- [ ] T9-B23 density/scaledDensity 链
- [ ] T9-B24 canonical 应用 720x1280 验证 + view-tree 证据
- [ ] T9-B25 1080 基线不回归（r6）

### 批次 4（预登记）：Windows 分裂 TU
- [ ] T9-B26 build_windows.sh SRCS 改 DALVIK_SPLIT_PARTS
- [ ] T9-B27 剩余 TU（renderer/fonts/framework/api/storage/main）mingw 语法扫
- [ ] T9-B28 各 TU 移植修复（同款 3 类）
- [ ] T9-B29 依赖库构建（zlib→jpeg 逐个）
- [ ] T9-B30 链接 + PE32+ exe + --help

### 批次 5+（滚动）：DroidTop su 门 / item{} / 语料战役 / 文档卫生 …
（每批执行后在此滚动登记下一批 10 项）

## 已发现新缺陷登记（滚动）
- [x] DEF-01 getDuration 硬编码 300（semantics bug）→ T9-B01/B02
- [x] DEF-02 hasStarted/hasEnded 恒 false → T9-B09
- [x] DEF-03 computeDurationHint 忽略 startOffset/duration → T9-B03
- [ ] DEF-04（待登记区）
