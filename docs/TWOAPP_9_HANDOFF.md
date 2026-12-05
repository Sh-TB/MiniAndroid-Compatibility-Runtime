# TWOAPP-9 HANDOFF（2026-12-03 会话截断前保存）

> 配套：docs/TWOAPP_9_ACTIVE_BACKLOG.md（任务台账）+ scripts/MAIN_CODER_FINAL_HANDOFF_2026-12-03.md（TWOAPP-8 全量交接）。本文件只记 TWOAPP-9 增量状态。

## 提交链（TWOAPP-9，基于 e00245b8c / 105fd4012）

| 提交 | 内容 |
|---|---|
| d1dc6a2a7 | 批1 T9-M01/B01-B12 Animation 状态族（DEF-01/02/03 修复；anim_state_law.h 纯函数头；30/30 单测；DT/r6 钉扎不变）|
| 4d2d9e095 | 批2 T9-M03 #752 DeviceMetrics 注入链修复（死旗标+硬编码 S222 臂→device_config 统一权威；13/13 单测；720x1280 帧实证）|
| 060e05275 | 批3 T9-M10/11/M16 警告 399→206（-48%；7 级联头+quickjs pragma+ctor 重排）+ Makefile legacy 规则删除 + **电池 5.4GB 爆盘发现** |
| 919b7f9f3 | 批4a T9-M04 build_windows.sh SRCS→分裂 TU 集 |
| cf356663c | 批4b 依赖管线暴露的 3 处移植修复（ui_graphics ma_gmtoff×3、shim #undef ERROR×3、SRCS 注释出串）|

## Windows 构建（T9-M04/05/06）精确状态

- **语法面：48/48 SRCS TU 全部 0 错误**（x86_64-w64-mingw32-g++-posix；两轮全量扫描）。
- **依赖管线**：zlib/libpng/freetype/harfbuzz/fribidi/webp/jpeg 已由 mingw 构建成功
  （build-win/work/win_deps/）。
- **引擎编译**：推进到 runtime/ 处每遇一处移植面即修复再续（日志
  /tmp/winbuild_t9{b,c,d,e,f}.log——**/tmp 会随回收丢失，最新=log f**）。
- **已修**：SRCS 注释出串、ui_graphics ma_gmtoff×3、shim #undef ERROR（utsname/
  execinfo/dlfcn）、此前 session 的 5 处（ma_gmtoff/ma_readlink/M_PI/dlopen .string()/
  F672）。
- **下次继续命令**：
  ```bash
  cd /home/z/my-project/miniandroid
  MINGW_DIR=/home/z/my-project/tools/win-toolchain \
  MINIANDROID_WIN_OUT=/home/z/my-project/tools/win-out \
    bash scripts/build_windows.sh   # 前台或 nohup；看 error: 逐个修
  ```
  工具链 shim：tools/win-toolchain/bin（gcc/g++/ar/as/ranlib…→mingw-root）。
  链接如报 liblto_plugin：给 LDFLAGS 加 `-fno-use-linker-plugin`。
- **已知剩余风险**：更多 Windows 宏碰撞（TRUE/FALSE/DELETE/IGNORE/OUT？）逐个
  `#undef` 或修枚举名；链接期 CRT 引用；-O2 内存（4GB RAM，大 TU 曾 OOM →
  依赖库已过，引擎 TU 与 Linux 同规模应可过）。

## Linux 回归基线（当前全部绿）

- DT `b7d73a91`×14（readlines 1207）/ r6 62/62（581933d4）/ Spy `a26dfe32`×15 /
  notepad `894a69b0`×6 / lrc f0 `09a653c6`。cf356663c 后 ui_graphics 增量重建 rc=0
  （**DT 墙在 ui_graphics 3 行等价替换后未复跑——下次会话第一步跑 tw_wave2_run.py 确认**）。

## 测试基建（T9-M09）

- 新增 2 电池成员：t9_anim_state_test（30 law）、t9_device_screen_test（13 law）。
- **电池磁盘限制**：全闭包链接 50 个测试二进制=5.4GB > 10G 沙盘 → 分套运行
  （make test-law 太重；用 `make run-battery TESTS="..."` 需先建 build/tests/ 并
  单独构建二进制，跑完即删）。
- run-battery 无 prerequisites（只跑不建）；test-law/test-all 先建后跑。

## 未完成（诚实清单）

1. Windows PE 链接（M06）——构建在 runtime/ TU 处反复，逐错修复法已验证有效。
2. DT 墙复跑（ui_graphics 等价替换后）——下次会话第一步。
3. #753 动画执行层（T9-M02 PARTIAL：层不存在，需新建——backlog 有精确范围）。
4. DroidTop su 门（M07）/ CPUStats item{}（M08）/ v0.0.6.3 打包（M12）。
5. GitHub 推送（PAT 401；本地含全部 5 个新提交）。
