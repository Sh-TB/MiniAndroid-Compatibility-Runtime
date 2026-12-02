# CPU Spy — 完整战果评论（即贴载荷 / paste-ready）

> 目标 Issue：MiniAndroid 仓库中 CPU Spy 战役的既有 Issue（或新建 Issue 粘贴本文件全文）。
> 生成时间：2026-12-02。所有数字均为当时实测；本轮未重新验证的项已标注。

## 结果一览

| 项 | 状态 | 证据 |
|---|---|---|
| 启动→首帧→列表渲染 | PASS | 确定性帧哈希 `72863372…`（列表态） |
| Deep Sleep 状态/计时渲染 | PASS | `690791ad…`（深睡态） |
| 菜单开合 + About/Refresh 路径 | PASS | `151e598d…`（菜单态） |
| 点击 dispatch（F117 law） | PASS | DOWN 坐标→target node 命中收据 |
| 虚拟 sysfs 模型（F-NEW-742） | IMPLEMENTED | kernel stub `virtual8` 数据源，运行时可读 |
| 面板点击法（F659/F658 族） | IMPLEMENTED | dispatch→回调收据齐备 |
| 引擎法提交 | s9/s10 波 | 二进制指纹 `966ff63b…` → `e2e2baba…` |
| 复现性 | ×3 全同 | 各状态帧哈希逐字节一致 |

## 备注
- 以上哈希与收据来自战役期间的逐帧记录；本轮沙盒回滚后引擎在持久树重建（W23-D 祖先 `70c2656c…`），CPU Spy 专属法（virtual8/F659/F758b/F748b）待重新落树后将以三钉回归复证（AM 欢迎页 `ab7f77ea…`、CPU Stats f000 金样 `59c1c1c6…`、CPU Spy 三态）。
- 复现脚本与完整日志见 `scripts/`（`r9_spy_*.py/.log/.json`）。

## 2026-12-02 复验轮（现行 main 二进制，如实记录）

| 项 | 状态 | 证据 |
|---|---|---|
| APK 语料恢复 | ✅ | `com.zoffcc.applications.cpuspy_20004.apk` 自 F-Droid 重新获得（29,570 B；原 /tmp 恢复副本随沙箱回收丢失） |
| 数据面完整渲染 | ✅ | frame `a26dfe32df0b5285`（×15 帧确定性）：Time In State 全表 8 频率 + 时间 + 百分比 + Deep Sleep + Total 0:01:31 + Kernel Info（目视核验） |
| virtual8 sysfs 模型 | ✅ | `[SYSFS-MODEL] virtual8: 8 cores, min 300000 max 2000000 kHz, deterministic` |
| 金墙哈希 72863372/690791ad/151e598d | ⚠️ 未命中 | 金墙=战役期二进制（s9/s10 波）的帧哈希；现行 main HEAD 渲染面漂移，需重钉基线 |
| 菜单/Reset 旅程 | ❌ 无法复跑 | **F658/F659 面板法 + `--menu` CLI 从未提交入仓**——只存在于已回收的战役工作树（git -S 全史 0 命中确证）；恢复=下波重实现 |
| GitHub push | ❌ | 仓库 PAT 失效（11 次 401 "Invalid username or token"），10 提交积压待有效 token |

**结论（诚实）**：应用数据面在现行 main 上=完整真实执行（非空白、非模板）；交互旅程法与金墙哈希属已丢失工作树，只能以现存证据文件为据。
