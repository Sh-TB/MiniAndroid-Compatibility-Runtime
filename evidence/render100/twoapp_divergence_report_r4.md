# TWO-APP CAMPAIGN — 差异报告 r4（通用适配器通知法轮）

生成时间：2026-12-02（第四工作轮）

## 事件：twoapp 语料丢失（不可恢复，如实记录）

沙箱回收导致 `/tmp/apks/`（droidtop.apk、processlens.apk）丢失。恢复尝试：
- F-Droid API：两包均 NOT_FOUND（非 F-Droid 应用）
- GitHub API：403 限流；`xtratter` 用户仓库列表不可达
- APKMirror / APKCombo：Cloudflare 403（机器人拦截）
- 证据档案无原始下载 URL 记录

**处置**：放弃使用错误版本语料（会污染面哈希证据纪律）。twoapp 专项（DroidTop 首渲染 + ProcessLens compose canvas）标记为 **语料阻塞**，待语料恢复后继续。已归档的全部 DroidTop/ProcessLens 证据日志与面哈希仍然有效（f6464a6e / 5e7a323f 及全部 wave 日志，git 跟踪）。

## 本轮新法：F-NEW-752f — 通用适配器通知法

**缺口**（上一轮报告的"ListView 适配器绑定层"）：notifyDataSetChanged 法门仅精确匹配 `Landroid/widget/ArrayAdapter;`（engine.cpp:77507）。应用的自定义适配器（基类 BaseAdapter，混淆名如 `Lb/j0;`）的通知：
1. 应用不覆写 notify → invoke-virtual/super 落到 bridge，描述符 = 自定义类名
2. 名字不含 "Adapter" → 旧门完全不匹配 → 静默 stub → ListView 永远保持旧行集

**修法**（engine.cpp，新增独立法臂，置于 ArrayAdapter 块之前）：
- 门 = **语义门**：`is_subclass_of(class_name, "Landroid/widget/BaseAdapter;")`（R-NEW-530 memoized 超类链遍历）+ ArrayAdapter/HeaderViewListAdapter 直配 + 保守的 "Adapter" 子串——绝不做纯名字猜测
- 覆盖 `notifyDataSetChanged` + `notifyDataSetInvalidated`
- 体 = `materialize_adapter_rows_for(ad_id)`：与 setAdapter 法同一重绑路径（AOSP RecycleBin  scrap/rebind 法、getViewTypeCount 元数据、AOSP 忠实 64 行窗口）

## 验证（batch 语料三应用，全通道真实运行）

| 应用 | setAdapter 链 | 面回归（法前后） |
|---|---|---|
| com.nononsenseapps.notepad | **`[C102-ADAPTER] setAdapter count=5 materialized=5`**（5 行全部经应用真实 getView 物化） | `894a69b0` ×12 帧 == 基线 ✓ |
| com.cg.lrceditor | 主界面非列表（列表在次级对话框） | `09a653c6` == 基线 ✓ |
| org.dmfs.tasks | 0 收据（fragment 自管） | `d602648e` == 基线 ✓ |

- notepad = 适配器绑定链的**活体验证**（setAdapter→count→getView×5→add_child 全收据）
- F-NEW-752f 臂 = 构造验证（物化器 = 已工作 setAdapter 路径的同一下沉调用；门 = memoized 子类遍历）+ 三应用回归净
- notify 活触发面：notepad 的 Loader 异步流在静态运行内未到达 notify（0 收据）——诚实记录；**DroidTop 上的活触发验证 = 语料阻塞**

## 证据档案
- tw_np_base.log / tw_np_f752f.log / tw_lrc_base.log / tw_dmfs_base.log（download/render100_delivery/twoapp_phase1/）

## 下轮
1. twoapp 语料恢复（需人工提供 apk 或可访问源）
2. DroidTop：notify 活触发 + 进程表首渲染验证（数据链已通：77 脚本 + /proc/stat 快照）
3. ProcessLens compose canvas（语料阻塞）
4. 备选：batch 语料 notify 活触发普查（floatdeck=RecyclerView、peri/dmfs 静态不触发）
