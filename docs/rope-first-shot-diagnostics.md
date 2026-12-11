# 绳索枪首发异常专项诊断

> 历史方案。2026-12-11 的新候选改用文件映射环形缓冲并覆盖完整生命周期，见 [轻量专项诊断](rope-lightweight-diagnostics.md)。下文的逐条同步刷盘不再用于新候选。

2026-12-08。此修订只增加诊断，不修复功能，不调整输入、射线、绳索创建、座位或牵引参数。本轮仅交付源码和离线验证，等待后续授权构建、安装诊断 ASI。既有 ASI 不包含这些日志。

## 诊断文件与编号

诊断 ASI 运行后写入 ASI 所在目录下的 `Enhanced Native Trainer/rope-first-shot-trace.log`，原 `ent - log.txt` 保留。每个关键调用使用相同的 `call` 编号输出 `PRE` 和 `POST`；记录 UTC 毫秒时间、Windows tick、进程、线程、会话、帧、尝试编号、Native 名称与固定 SDK 哈希、实际入参和返回值。`context_cached=1` 的上下文来自已取得的缓存，不是日志追加的 Native 查询；应结合当前 Native 的 `args/result/weapon` 判断即时值。

| 编号 | 覆盖 |
|---|---|
| D01 | 玩家/武器识别、原生武器查询返回值及武器哈希、射击拦截、攻击别名禁用、原有上下文 Native |
| D02 | 原攻击控制按组读取、物理左键观察值、`shot.sample` 前后的 held/reset/fire/armed/trigger |
| D03 | 相机位置、`ROT(2)`、位置和方向计算所用输入 |
| D04 | 异步射线全部参数和返回句柄 |
| D05 | 每次射线结果轮询及返回状态；仅状态 2 记录 hit/entity/position/normal |
| D06 | 玩家存活及命中实体存在性、模型、类型、生死和玩家身份等原有检查 |
| D07 | 命中世界坐标转实体局部坐标，包含实体和返回坐标 |
| D08 | 首挂点保存、既有事件输出之前及之后；记录地图/实体、模型、类型和挂点 |
| D09 | 挂点局部坐标转世界坐标，以及首次显示中的两次 DRAW_LINE |

物理左键仅用于提前打开日志窗口；实际触发仍使用原有 `shot.sample`，没有借诊断修复绳索枪输入。地图命中本就不调用 D07，因此地图场景没有 D07 记录属于正常路径。

## 刷盘与重复日志

每条记录使用同步 `WriteFile`、`FlushFileBuffers`，完成后才返回 Native 调用入口。原生产写入器在离线子进程中执行：正常退出应包含 PRE/POST；未处理 SEH 和 `TerminateProcess` 应保留 PRE 且没有 POST。写入错误会向 `OutputDebugString` 报告，不伪造 POST 或吞掉被追踪的 Native 异常。此验证不等于已复现 GTA 原生异常，也不保证硬件断电后的磁盘状态。

功能切换、物理左键变化和输入决策变化记录上下文；空闲和稳定长按不反复记录 D01/D02。每次发起射线的 D03/D04、在途句柄的每次 D05 和命中处理 D06–D08 不省略；D09 完整记录首次挂点显示的两个更新帧，之后仅在输入变化窗口记录。同步刷盘会增加时延，不能把它当成零开销的实机性能测试。

## 读取异常窗口

```powershell
python scripts/analyze_rope_trace.py "D:\SteamLibrary\steamapps\common\Grand Theft Auto V Enhanced\Enhanced Native Trainer\rope-first-shot-trace.log"
```

脚本按最新 `session/pid` 选择会话，以 `thread/call` 配对，并返回 `last_unmatched_pre` 和协议异常。不要只看物理文件最后一行：例如 D08 内调用的计时 Native 已返回，最后一行可能是它的 POST，而 D08 的保存操作仍未完成。未配对 PRE 可缩小中断窗口，仍需结合实机异常栈判断根因。

## 行为与验证边界

`scripts/check_rope_trace.py` 移除诊断块并还原 Native 包装后，将控制器与 `eff3a40` 的 6644 个游戏逻辑 token 比较，验证调用参数、顺序和短路结构保持相同；25 个不同 Native 名称的哈希逐一核对固定 SDK。原有绳索枪测试仍执行生产控制器，专项测试覆盖 D01–D09 配对、pending 输出、故障注入、后续尝试和日志限流。

可重跑的源码验证：`scripts/test.ps1`、`scripts/check_bodyguard_sdk.ps1`、`scripts/test_rope_trace_flush.ps1`、`python scripts/check_rope_trace.py`、`python scripts/verify_bodyguard_reproducibility.py`。它们只编译离线测试程序或执行语法检查，不构建 ASI。完整结果与文件哈希见 `validation/rope-first-shot-diagnostics.json`。
