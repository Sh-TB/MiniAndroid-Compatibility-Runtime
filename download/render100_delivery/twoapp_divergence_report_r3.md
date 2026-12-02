# TWO-APP CAMPAIGN — 差异报告 r3（shell-exec 通道打通轮）

生成时间：2026-12-02（第三工作轮）

## 本轮主题：F-NEW-752 shell-exec 通道从 PARTIAL → WORKING（协议级打通）

### 破译的应用外壳协议（DroidTop Shell.kt 真实行为，全程收据）
应用通过 `su`-style 交互会话执行采样：`ProcessBuilder("sh")` → `getOutputStream()` 写入**多行脚本**（`exec 2>/dev/null; id -u` + `printf '\n%s\n' __DROIDTOP_N__`）→ 从 `getInputStream()` 逐行读，**以 printf 标记行为定界**解析每条命令的输出，直到标记行才推进下一条命令。观测到的脚本链：**77 个脚本**依次执行（id -u → … → cat /proc/stat → …）。

### 本轮新法（全部落树 + 编译 rc=0）

| 法 | 内容 | 状态 |
|---|---|---|
| **F-NEW-752b（重构）** | `virtual_proc_snapshot(cmd, tick)` 成员函数：/proc/stat、/proc/meminfo、/proc/loadavg、/proc/uptime、ps、top 的确定性合成快照（tick 纯函数） | IMPLEMENTED+TESTED |
| **F-NEW-752c** | Process stdin 通道：`getOutputStream()` 返回真实流 + 堆上 `__pb_owner__` 所有权戳（跨域共享）+ Writer 包装器（OutputStreamWriter/BufferedWriter）ctor/write 的所有权传播与 `write(String)` 捕获 → `__pb_stdin__` | IMPLEMENTED+TESTED（捕获收据 `owned=yes`、stdin_len=55） |
| **F-NEW-752d** | readLine 惰性活命令解析：invoke 层（`dalvik_engine_invoke.cpp` 的真身 readLine 法——invoke-direct 早拦截与 invoke-virtual 两条路径都先于 bridge）经 `__pb_owner__` 链解析写入的命令；资产名 `__proc__:<argv>#<tick>` 仅作回退 | IMPLEMENTED+TESTED（`[F-NEW-752D-ST] proc=271 stdin_len=55`） |
| **F-NEW-752e** | **shell 脚本解释器**：多行脚本逐行求值——exec 前缀剥离、id -u → 10090、printf 标记 → 空行+标记 token（裸 token 修复）、/proc/ps/top 快照、echo/which；单命令形式委托 `virtual_proc_snapshot_command` | IMPLEMENTED+TESTED（标记 `__DROIDTOP_77__` = 77 脚本链全推进，/proc/stat 快照真实服务） |

### 关键发现（架构级，已文档化）
1. **bridge 双入口**：`bridge_to_api` 存在两份实现（dalvik_bridge.cpp:82 链式入口 / engine.cpp:41257 fork），invoke-direct 早拦截与 invoke-virtual 各有专属路径——**同一法必须放在实际执行的拷贝**（本轮教训：EXP071 reader-ctor 法存在 3 份拷贝，只有 invoke 层早拦截那份真正执行）。
2. **剩余缺口（下一轮首要任务）**：采样数据已流到解析层，但 **ListView 适配器绑定层从未触发**（0 条 notifyDataSetChanged/getView/setAdapter 收据；`Lb/j0;`（BaseAdapter）仅有 <init>）——这是继 compose canvas（ProcessLens）之后的第二个体渲染缺口类。

### 回归（整波后 ×3 检查点）
- DroidTop `f6464a6e0323bbe3` ✓ / ProcessLens `5e7a323f5b178fbb` ✓ — 全程逐字节不变。

### GitHub
- 写操作仍 BLOCKED（PAT 401 过期）。即贴载荷见 cpu_spy_comment.md / cpu_stats_comment.md（已提交 c1008e39）。
