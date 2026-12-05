# MAINLINE INTEGRATION LEDGER（2026-12-04 会话）

> 证据状态标签：IMPLEMENTED / TESTED / OBSERVED / LANDED(local main, push BLOCKED) /
> PARTIAL / BLOCKED / PENDING / SUPERSEDED。基线：main=ac5beb2cf(远程) →
> 680a58149(TWOAPP-9 恢复) → 88f7a6c9e(815) → 686d24b10(814) → 75e12cdaa(755a)。
> 补丁束：scripts/patches_twoapp9_integration/0001..0004 + download/twoapp9_integration_patches/SHA256SUMS.txt。

## Phase 0 恢复台账

| 发现 | 状态 |
|---|---|
| 沙箱 odb 回滚到 TWOAPP-6(ea3deb33)：TWOAPP-8/9 全部本地提交对象 MISSING（d8423fd13/d1dc6a2a7/4d2d9e095/060e05275/919b7f9f3/cf356663c/e00245b8c/ac5beb2cf 均不在库） | OBSERVED |
| 工作树幸存（不走 git 对象）→ 保护提交 0111d9c74 → 快进 main 至 ac5beb2cf → 变基（7 冲突取 main 侧=远程 session-2 权威）→ 680a58149 | LANDED |
| 恢复树验证：引擎 rc=0；t9 单测 13/13+30/30；DT b7d73a91×14 / r6 62/62 / notepad 894a69b0 / lrc 09a653c6+ea62ee67 全墙逐字节复绿 | TESTED |
| 墙固定装置恢复：cpustats_26.apk 56e91654… / cpuspy_20004.apk 1e5f68da… byte-exact（交接留的 F-Droid 恢复命令） | TESTED |
| exec-achievements-2026-12-03 分支=已在 main 祖先（C10/C11/T281-283 台账 8 提交）——无新工作 | OBSERVED |
| origin/main 旧 ref（W23-D）≠ 远程真 main；真实 main=ac5beb2cf | OBSERVED |

## 成就核对（mandate 列名 vs 实际）

| 成就 | 来源 Issue/coder | 实际状态 | 本会话动作 | 集成提交 |
|---|---|---|---|---|
| TWOAPP-9 六提交（Animation 状态族/DM/警告/Windows SRCS） | 本 coder T9 | 源码幸存于工作树 | 变基+全墙验证后落 main | 680a58149 |
| F-NEW-815 List.add(index,STRING_REF) 门 | S12（本地/远程无踪迹，工件不可达） | main 复现根因（jdk.cpp:910 门拒 STRING_REF→存 int 0） | 自实现：纯分类器头+修门+14/14 法测+全墙 | 88f7a6c9e |
| F-NEW-814 ActivityManager.getMemoryInfo | S12 | main 零命中（法不存在） | 自实现：meminfo_law.h 单一权威（公式逐字取自 f752 law）+getMemoryInfo 生产者+13/13 法测 | 686d24b10 |
| F-NEW-816 per-PID /proc/stat | S12 | **已在 main**（F-NEW-802 双通道 law，TWOAPP-8 WAVE-2b）→ SUPERSEDED/重复 | 无需工作；另一监控面板=APK 不在语料→PENDING | — |
| #756 F7 动画执行层（F-NEW-757） | Sh-TB owner（工件受限 gh/鉴权不可下载） | 设计+方法论完整可读（6 文件 +480/-12；A/B 探针 fillfix.apk）；main 无实现 | 本会话未落地；下一单元=按已发布设计在当前 main 重建（与 T9-M01 状态族合并） | PENDING |
| #756 F6 DeviceMetrics（configured_metrics_ 方案） | 同上 | 工件受限；本 main 已有 device_config() 权威方案（TESTED） | **保留现有单一权威**； theirs 若可取回则做差异合并（两者可共存：CLI/env 权威 vs host-display law） | 记录 |
| #755 F10 android.R.color | 同上 | main 无 R$color 处理 | half-a：194 权威 ID 落活跃表（framework R$color 类逐字段解析）；half-b（ARGB 值路由）PENDING | 75e12cdaa |
| #754 12 补丁/71-71 电池（mandate 描述） | — | **mandate 前提与现实不符**：真实 #754=CODER-AUDIT（OBSERVED 未验证；补丁=受限工件 #2-16；无 71/71 声明；无 754_verification 路径） | 台账更正；审计发现转法化队列 | — |
| #754 审计发现（fsync/嵌套事务/GLES 守卫/MediaStore 种子） | #754 审计 | OBSERVED（源码级） | 转下一批法化（PENDING） | PENDING |
| #751 GL 半树/0 pump | #756 Phase 4 | owner 侧定性（walk-state 纠缠，深于原假设）；main 未修 | 未动（诚实：无验证的 GL 改动不上） | PENDING |
| #597 OpenCalc（2bb50d0/d542f42） | — | 对象 MISSING 且无工件可达；floatValue law main 无 | BLOCKED（无源） | — |
| #745 Coder-06 F-NEW-762 | — | 保留束不可达 | BLOCKED | — |
| #720 CPU Spy/Stats | 历史 | 已在 main（r6 墙 62/62 + spy 收据链） | 全墙复绿验证 | TESTED |

## 新发现（滚动）
- makefile run-battery 无 prerequisites（rc=127 陷阱）；电池 5.4GB 磁盘限制 → 分套策略（T9 台账已记）。
- origin remote 需修（指向过时 ref）；推送依赖新 token。

## 下一步（精确）
1. F7 动画执行层重建（P4）：ViewNode attach + startAnimation/clearAnimation + 逐帧插值 + fillAfter + draw_quad 旋转；与 anim_state_law.h 状态族合并；探针=fillfix.apk 设计（LinearLayout 红左/蓝右 Rotate 0→90 @1000ms RELATIVE_TO_SELF 0.5）。
2. F10 half-b：0x0106xxxx 色 ID→ARGB 值路由（jar resources.arsc 解析骨架已备）。
3. #754 审计发现法化：SharedPreferences.commit fsync / SQLite 嵌套事务守卫 / GLES sb_slot null 守卫 / MediaStore 种子。
4. 推送：需新 token（本地 main 含 4 新提交；补丁束为备份）。
