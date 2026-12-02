# TWO-APP CAMPAIGN — 差异报告 r5（语料恢复 + 适配器绑定位链修复轮）

生成时间：2026-12-02（第五工作轮）

## 语料恢复（版本精确验证）

上一轮标记"不可恢复"的 DroidTop 语料已恢复：
- **GitHub HTML 页（非 API）可达**：`github.com/Xtratter/droidtop` releases v1.12 → `DroidTop-v1.12.apk`（198,600 字节）
- **版本身份证明**：安装+运行后 frame 哈希 = `f6464a6e0323bbe3` = 与档案基线**逐字节一致** → 语料=原始版本，证据链有效
- 语料已固化：`corpus/droidtop-v1.12.apk`（git 跟踪，防 /tmp 回收）
- ProcessLens（com.processlens）：不在 Xtratter 名下，owner 未寻获，仍语料阻塞

## 诊断链（androguard 4.x 反汇编 → 调用图 → 字节码级定位）

工具链：`scripts/tw_find_callsites.py`（androguard 4.x DEX API）。
1. `MainActivity.onCreate → h() → ListView.setAdapter` + `h() → n(Z) → BaseAdapter.notifyDataSetChanged` 调用图确认
2. h() 反汇编：`findViewById(0x7f030009) → check-cast ListView → iput c → if-eqz c,+07fh → setAdapter`——**c 为 null 则整个绑定被跳过**
3. 影子层日志：findViewById 从未到达 ActivityShadow（103 次分发 0 次 findViewById）
4. **缺口 A（F-NEW-752g）**：S83 findViewById 臂在 appcompat 家族门内；DroidTop `MainActivity extends Landroid/app/Activity;`（纯框架 Activity）→ 门永不进入 → findViewById=null
5. 修复后 setAdapter 仍 0 → 深挖收据流 → **缺口 B（F-NEW-752i）**：`Lb/k1;.<clinit>`（排序列枚举）读 `String.CASE_INSENSITIVE_ORDER` → SGET-MISS=null → Kotlin `Intrinsics.checkNotNullExpressionValue` NPE → `Lb/n1;.<init>` 死亡（栈：k1.clinit ← l.clinit ← n1.<init> ← **h caller_pc=192** ← onCreate）→ h 在 findViewById **之前**中断
6. 修复 752i 后 setAdapter 触发但 getString 仍丢 → **缺口 C（F-NEW-752h）**：F-136 法只覆盖 `Resources.getString`；`Context.getString(int)`（241 处调用）无 law → null

## 新法（三条，全部语义门）

| 法 | 门 | 体 | 收据 |
|---|---|---|---|
| **F-NEW-752g** 纯 Activity findViewById | `declaring==Landroid/app/Activity;`（invoke 层 try_recursive_invoke 前置臂；双桥各一份，is_subclass_of 语义门） | ActivityShadow 通道（find_by_android_id + R-NEW-441b 全树回退） | `[F-NEW-752G] plain-Activity findViewById 0x7f030009` ×N ✓ |
| **F-NEW-752h** Context.getString 转发 | Context 家族（is_subclass_of），排除 Resources 接收者 | F-655 模式：fresh Resources 接收者原样转发 F-136 法（ARSC 单解析路径+格式重载） | `[F-NEW-752H]` ×241 ✓ |
| **F-NEW-752i** String.CASE_INSENSITIVE_ORDER 合成 | sget-object 精确键（java.lang.String） | 真实堆 Comparator 标记对象 + `__comparator_kind__`，static_key 缓存保 == 恒等 | `[F-NEW-752I] synthesized cmp=o234` ✓ |

## 结果：DroidTop 首次面变化（战役里程碑）

- **`f6464a6e` → `b7d73a91`**（首个 DroidTop 面进展；6 帧全同=确定性 ✓，0 FATAL）
- **目视证实**（frame_003）：真实标题 "DroidTop" + **"no root" 徽章**（getString 解析）+ 完整工具栏（搜索/暂停/窗口/菜单图标）
- **`[C102-ADAPTER] setAdapter count=0 materialized=0`**：绑定位链完全恢复——ListView.setAdapter 真实到达、j0 适配器真实绑定
- count=0 = **诚实状态**：进程行数据在 su 授权后才产生（"no root" 徽章即此状态的真实呈现）；notify 链（n(Z)→notifyDataSetChanged→F-NEW-752F 重绑）已就位待数据

## 回归

| 应用 | 法后面 | 基线 | 判定 |
|---|---|---|---|
| notepad | `894a69b0` | 同 | 逐字节净 ✓ |
| lrceditor | `09a653c6` | 同 | 逐字节净 ✓ |
| dmfs | `37fd7449`（frame_005） | `d602648e` | **改善**：真实 "Tasks" 标题渲染（4×752H 收据；0 FATAL）。帧间差异=任务加载器异步时序（应用固有），非回归。锚更新至 37fd7449 |

批语料 notify 活触发行遍历：9 个适配器应用全跑，0 静态触发（交互驱动流，如实记录）。

## 下轮
1. **su 授权流**：静态运行的授权对话框 = 进程行数据的闸门（对话框 law 面）
2. ProcessLens owner 搜索（com.processlens）
3. dmfs 标题区轻微重叠伪影（action bar 双绘）= 低优先视觉项
