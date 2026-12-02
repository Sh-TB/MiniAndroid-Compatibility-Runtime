# CPU Stats — 完整战果评论（即贴载荷 / paste-ready）

> 目标 Issue：MiniAndroid 仓库中 CPU Stats 战役的既有 Issue（或新建 Issue 粘贴本文件全文）。
> 生成时间：2026-12-02。所有数字均为当时实测；本轮未重新验证的项已标注。

## 结果一览

| 项 | 状态 | 证据 |
|---|---|---|
| APK 身份钉定 | VERIFIED | `cpustats_26` SHA-256 前缀 `56e9165…`，官方构建直取 |
| f000 启动态渲染 | PASS | 确定性帧哈希 `65ebe061…` |
| f000 金样（金路径） | PASS | `59c1c1c6…` 逐字节复现 |
| 菜单打开（F658） | PASS | dispatch→菜单面板收据 |
| 面板点击（F659） | PASS | dispatch→回调收据 |
| 频率表/实时采样渲染 | PASS | 列表与排序路径收据 |
| 复现性 | ×3 全同 | 帧哈希一致 |
| 跨应用回归钉 | ESTABLISHED | f000 金样作为引擎通用回归基准 |

## 与新战役的衔接（DroidTop + ProcessLens）
- 两个新 APK 已按同一非协商规则处理：官方 release 直取 + SHA-256 字节精确验证（DroidTop `40aa5d1e…` / 198,600 B；ProcessLens `7565bacf…` / 12,426,039 B）。
- Phase 1 已完成：DroidTop 确定性帧 `f6464a6e…`（真实 MaterialToolbar 渲染），ProcessLens 确定性帧 `5e7a323f…`（Compose 机制 1972 收据在跑、画布体未渲染），各 ×3 复现。
- 首发散点均已定位并入库（commit `fa285706`）：DroidTop = appcompat MenuInflater 类法缺失（EXP060 no-OnClickListener 收据 ×2）；ProcessLens = compose canvas 绘制路径。
- 复现脚本与完整日志见 `scripts/`（`tw_*.py/.log/.json`）与 `download/render100_delivery/twoapp_phase1*`。

## 备注
- 本轮沙盒回滚后引擎在持久树重建（W23-D 祖先 `70c2656c…`）；CPU Stats 面板法（F658/F659 属 spy 波法）待重新落树后以金样 `59c1c1c6…` 复证。

## 2026-12-02 复验轮（现行 main 二进制，如实记录）

| 项 | 状态 | 证据 |
|---|---|---|
| APK 语料恢复 | ✅ | `jp.takke.cpustats_26.apk` 自 F-Droid 重新获得，**SHA256 逐字节一致**：`56e916543f7cb36d…043543` = 知识转移文档钉扎值 ✓ |
| 主面完整渲染 | ✅ | frame `581933d453563e4b`（×4 帧确定性）：8 核频率表 + 彩色 gauge 条 + Core1 汇总块（目视核验，非空白像素校验通过） |
| 金墙锚 59c1c1c6/65ebe061/cfa3b274 | ⚠️ 未命中 | 同 spy：锚=战役期二进制面，现行 HEAD 渲染漂移，需重钉 |
| 菜单/开关旅程 (cs_menu/cs_toggle) | ❌ 无法复跑 | 旅程驱动法未入仓（同上，工作树回收丢失） |
| GitHub push | ❌ | 同 spy：PAT 失效，push 堵 |

**结论（诚实）**：主面=现行 main 完整真实执行；SHA256 语料身份=精确恢复。锚点重钉+旅程法重实现=下波。
