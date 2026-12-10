# TWO-APP CAMPAIGN — 更新差异报告（第二轮）

生成时间：2026-12-02（第二工作轮）

## 通用法实现（Phase 3 交付，全部落树 miniandroid/）

| 法 | 内容 | 触发证据（DroidTop v1.12.1 实测） | 状态 |
|---|---|---|---|
| **F-NEW-750** | HandlerThread 通用法（<init>/start/getLooper/quit/isAlive/getThreadId；serialized-counterpart=共享主 Looper） | `REC-MISS Landroid/os/HandlerThread;.<init>/.start/.getLooper caller=Lb/U0;.c`；法命中收据 ×3 | IMPLEMENTED+TESTED（采样线程被唤醒） |
| **F-NEW-751** | CopyOnWriteArrayList.addIfAbsent（S24 槽位模型家族+值/身份等价扫描） | `S186I-STUB ...addIfAbsent caller=Lb/U0;.a`；法后 STUB 收据归零 | IMPLEMENTED+TESTED |
| **F-NEW-752 族** | ProcessBuilder/Process/Redirect shell-exec 通道：ctor argv 捕获（String[]/String/List 三型）、配置法返回 this（AOSP 链式定律——实测缺此则 start() 永不调度）、start()→Process 对象+虚拟 procfs 快照注册、getOutputStream 返回真实流（实测 null 触发 "getOutputStream(...) must not be null" NPE）、stdin 捕获（write(String/bytes)+包装器所有权传播）、getInputStream 键入快照 | `Lb/J;.m` 链：Redirect.to→redirectError→start→getOutputStream→OutputStreamWriter/BufferedWriter 包装→getInputStream；EXP071-WRAP 传播收据 `asset=__proc__:sh#0` | PARTIAL（快照生成器就绪；写入捕获尚未落地——见下） |
| **F-NEW-752b** | BufferedReader.readLine 虚拟 procfs 臂：/proc/stat、/proc/meminfo、/proc/loadavg、/proc/uptime、ps 的确定性合成快照（值为 tick 的纯函数→逐字节确定性面） | 待 752 链打通后服务 | IMPLEMENTED（等待上游打通） |

## 链条推进实测（REC-MISS→法命中→下一缺口，全程收据）

1. 采样线程从不启动（HandlerThread 法缺失）→ **F-NEW-750 唤醒**（`[F-NEW-750] law-reached <init>/start/getLooper`）
2. 采样 tick 执行 `Lb/U0;.a`（14×/12帧）、队列循环 `[QUEUE] enqueued/dequeued → [EXP090-DRAIN] Runnable id=251/272 invoked`（495 次入队）
3. 累加器死于 addIfAbsent STUB → **F-NEW-751 消除 STUB**
4. 采样读数走 shell：ProcessBuilder 链 → **F-NEW-752**：start() 从不调度（配置法 void 吞链）→ 修正为返回 this 后 start() 命中；getOutputStream null NPE（"getOutputStream(...) must not be null"，栈 Lj/d;.d→Lb/d1;.<init>→Lb/J;.q→Lb/U0;.d）→ 返回真实流后推进到 Reader 链
5. **当前剩余缺口（下一轮任务）**：`Ljava/io/OutputStreamWriter;.<init>`/`BufferedWriter;.<init>`（argc=3）与 `BufferedWriter.write(String)` 的 invoke-direct 构造路径未进入 jdk 域法块（f752i 全程 0 条 law-reached Ljava/io 收据、`__pb_stdin__` 为空）→ getInputStream 仍键入 argv（`__proc__:sh#0`）而非写入的命令 → 快照臂无匹配 → EOF。需诊断 invoke-direct <init> 的构造路由（疑似 android_core 通用构造路径绕过域链）。

## 回归（三法引入后）

- DroidTop 基线面 `f6464a6e0323bbe3` ×3 波重跑逐字节不变 ✓
- ProcessLens 基线面 `5e7a323f5b178fbb` 复跑逐字节不变 ✓
- AM/spy/cpustats 三钉 = BLOCKED（其专属法在 W23-D 祖先上缺席，见第一轮报告；恢复=backlog 任务 e）

## GitHub 交付状态

- push/comment = 仍 BLOCKED（存储 PAT API 401 过期、无 gh CLI；6 次尝试）。即贴载荷：[cpu_spy_comment.md](/home/z/my-project/download/render100_delivery/cpu_spy_comment.md)、[cpu_stats_comment.md](/home/z/my-project/download/render100_delivery/cpu_stats_comment.md)
