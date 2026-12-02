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
