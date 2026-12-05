# MAINLINE INTEGRATION HANDOFF（2026-12-04 会话末）

> 配套：docs/MAINLINE_INTEGRATION_LEDGER.md（逐成就台账）+ docs/TWOAPP_9_HANDOFF.md。
> **本会话核心事实：沙箱 odb 曾回滚到 TWOAPP-6，全部工作树源码幸存并已重建提交链。**

## 当前状态

- **本地 main**：ac5beb2cf（远程）→ 7 个新提交（见下）。远程推送 **BLOCKED**（PAT 401）。
- **工作树**：干净；引擎二进制 build/miniandroid rc=0 最新（含全部 7 修复）。
- **补丁束（推送恢复用）**：`scripts/patches_twoapp9_integration/0001..0007`（git format-patch ac5beb2cf..HEAD）+ `download/twoapp9_integration_patches/SHA256SUMS.txt`。恢复命令：
  ```bash
  git am scripts/patches_twoapp9_integration/*.patch   # 于 ac5beb2cf 基线
  ```

## 提交链（ac5beb2cf..HEAD）

| SHA | 内容 | 验证 |
|---|---|---|
| 680a58149 | TWOAPP-9 恢复（Animation 状态族/DM/#752 修复/警告-48%/Windows SRCS/win_shims） | 全墙复绿 |
| 88f7a6c9e | F-NEW-815 List.add(index,STRING_REF) 门修复 | 14/14 法测+墙 |
| 686d24b10 | F-NEW-814 getMemoryInfo 生产者（meminfo_law.h 单一权威） | 13/13+墙 |
| 75e12cdaa | F10 half-a：194 权威 android.R$color IDs（framework R$color 逐字段解析） | rc=0+DT |
| 0378195d4 | 集成台账+补丁束入库 | — |
| 499c3f6a4 | F754-P1 prefs 持久提交链（fsync file+dir） | rc=0+np 锚 |
| ac5b1183e | F754-P3 SQLite 嵌套事务 AOSP 深度法则 | rc=0+DT |

## 恢复后的墙基线（全部逐字节）

DT `b7d73a91`×14 / r6 62/62（581933d4）/ notepad `894a69b0` / lrc `09a653c6`+`ea62ee67` /
spy interactive=已知 GAP（非回归）。固定装置已恢复：/tmp/apks/droidtop.apk（自 corpus/）、
download/render100_assets/ cpustats_26+cpuspy_20004（F-Droid byte-exact 56e91654/1e5f68da）。

## 精确续作队列（按优先级）

1. **F7 动画执行层**（#753/#756 调解，mandate P4）：按 #756 issue 已发布设计在现 main 重建
   F-NEW-757（6 文件 +480/-12 规模）：Animation 子类 ctor 参数存储→ViewNode attach 状态→
   startAnimation/clearAnimation law→逐帧线性插值（AOSP getTransformation）→fillAfter 终态
   保持→draw_quad 旋转背景渲染→子树 pivot 继承（两条 child-push 路径）。与本地
   anim_state_law.h（T9-M01 状态持久化）合并为一个状态源。探针设计：fillfix.apk
   （LinearLayout 红左/蓝右，RotateAnimation 0→90 @1000ms，RELATIVE_TO_SELF 0.5/0.5，
   tap 驱动）；A/B=fill=true 持 90°、fill=false 回原态；插值收据 6.3°/33.3°/60.3°/87.3°。
   工具链重建需 aapt2/ecj/D8（TWOAPP-8 session-2 有产物清单）。
2. **F10 half-b**：0x0106xxxx 色 ID→ARGB 值路由（framework resources.arsc 已解出
   /tmp/rjar/x/resources.arsc 16.4MB；ARSC 解析骨架在本会话日志；engine 侧挂
   getColor/parse_color_attr 0x01-package 分支）。
3. **#754 审计发现→法化**（剩余）：GLES sb_slot_for/bouncy_slot_for null 守卫、
   MediaStore/Contacts 种子+F720 law 在默认分裂构建失效（P0 F754-D1）、Gravity START/END
   RTL（F754-L1）、数字字符引用、stream map/flatMap 惰性。
4. **推送**：需新 token；或 owner 用补丁束 `git am`。
5. **v0.0.6.3 打包**（Linux zip）+ Windows PE 续作（build_windows.sh 续跑命令在
   docs/TWOAPP_9_HANDOFF.md）。

## 关键恢复命令

```bash
# 墙固定装置（若再被回收）
cp corpus/droidtop-v1.12.apk /tmp/apks/droidtop.apk
curl -sL -o download/render100_assets/cpustats_26.apk https://f-droid.org/repo/jp.takke.cpustats_26.apk
curl -sL -o download/render100_assets/cpuspy_20004.apk https://f-droid.org/repo/com.zoffcc.applications.cpuspy_20004.apk
# 墙
python3 scripts/tw_wave2_run.py                 # DT: b7d73a91 x14
python3 scripts/r6_surface_wall.py              # r6: 62/62
python3 scripts/closeout_notepad_lrc_anchors.py # np/lrc 锚
# 引擎
cd miniandroid && make -j2                      # rc=0
# 色值解析源（F10 half-b）
# /tmp/rjar/android-all.jar + x/resources.arsc（若 /tmp 已清：重取
# https://repo1.maven.org/maven2/org/robolectric/android-all/14-robolectric-10818077/android-all-14-robolectric-10818077.jar）
```

## 阻塞清单（准确表述）

- GitHub 推送 401（无 token）；issue 工件下载需 gh CLI+鉴权（#756 patch bundle、#754
  PATCH_23/24-26 均受限）——**mandate 中"12 #754 补丁/71-71 电池"的描述与 issue 实况不符**
  （实际=CODER-AUDIT，OBSERVED 未验证，补丁编号 #2-16 为审计工件）。
- S12（F-NEW-814/815/816 原始补丁）、#597（2bb50d0）、#745（F-NEW-762）对象/工件在本地与
  远程均不可达——815/814 已按根因描述自行实现并验证；816 已在 main。
