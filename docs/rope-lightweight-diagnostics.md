# 绳索枪轻量全生命周期诊断候选

2026-12-11。仅增加绳索枪诊断；不根据重复的游戏异常地址推断具体 Native，也不修改绳索玩法、Native 参数和调用顺序。ZaWarudo V1.3、滤镜、音效、个人配置和数据库不进入诊断包。

已完成本地候选 `dist/ENT-58.0-rope-light-diag-rc1.zip`，源码检查、控制器回归、异常恢复测试、干净基线补丁回放和 Release/x64 构建通过。安装包文件摘要、对应源码修订和验证结果见[候选回执](../validation/rope-lightweight-diagnostics.json)，该回执保留打包时等待安装授权的状态。

用户随后授权“替换吧，游戏目录的”。已在游戏关闭时备份并原子替换 `EnhancedNativeTrainer.asi`，安装后摘要与候选一致；另外 39 个受保护文件未变，包括 ZaWarudo DLL、INI、WAV 和 ENT 配置、数据库。绳索枪数据库开关保持 1。备份位置及摘要见[安装回执](../validation/rope-lightweight-diagnostic-install.json)。未启动游戏，实机复现尚未进行。

## 记录范围

| 阶段 | 覆盖内容 |
|---|---|
| D01–D02 | 启用状态、玩家/武器/座位、输入变化、held/reset/fire/armed/trigger |
| D03–D05 | 相机、射线参数和句柄、轮询状态与有效的命中结果 |
| D06–D09 | 实体身份、局部/世界坐标、第一及第二挂点、标记绘制 |
| C01 | 绳索纹理/模型资源、辅助对象创建、冻结/可见性/碰撞设置 |
| C02–C03 | ADD_ROPE 的全部实际参数及返回句柄、ATTACH_ENTITIES_TO_ROPE |
| C04 | 初始长度、菜单设定、连续收紧/放松的 ROPE_FORCE_LENGTH |
| M01–M02 | 绳索存在性、顶点读取、实体速度/位置、APPLY_FORCE_TO_ENTITY |
| X01 | DELETE_ROPE、DELETE_ENTITY、模型释放，包括取消、异常路径及关闭清理 |

每个被追踪的 Native 使用配对 PRE/POST、调用序号、帧号、尝试号、线程、固定 SDK 哈希和上下文。输出转换为实际声明的 Native 参数类型，浮点数使用可往返的有效数字；句柄指针还记录调用前后的句柄值。射线 pending 时不解读输出指针。

只在绳索枪启用时采集；关闭时只完成现有资源的清理追踪。输入无变化时不重复采集 D01/D02 玩家与控制查询；存在挂点或绳索时仍覆盖其维护 Native。没有开启 ENT 全局调试，Release 保持 NDEBUG 与 DEBUG_LOG_ENABLED=false。

## 环形文件

首次记录时一次性创建 `Enhanced Native Trainer/rope-native-ring-<pid>-<tick>.bin` 并预分配文件映射。4096 字节头部加 8192 个 2048 字节槽，共 16 MiB + 4 KiB；每次进程会话使用独立文件，不覆盖旧证据。

每条记录在固定槽内先清除提交序号，再写长度、正文和校验，最后以 InterlockedExchange64 发布提交序号。读取器只接受两次序号一致、槽位置匹配且校验通过的完整记录。回绕保留最后 8192 条，报告明确标注历史窗口被覆盖；超长记录标注截断。文件映射写入由 Windows 缓存管理，不逐条 CreateFile/WriteFile/FlushFileBuffers/CloseHandle，也不逐条 FlushViewOfFile。

进程异常退出后的回读通过独立 Windows 子进程实测。此机制不依赖正常析构或异常处理回调，但**不承诺断电、系统崩溃、磁盘硬件故障时的全部记录持久性**。映射页 I/O 错误只在访问诊断映射时处理，不捕获或吞掉被追踪 Native 的异常；记录器初始化失败后停止重试，并通过 OutputDebugString 报告，保持原 Native 执行。

Windows 行为依据：

- [Creating a File View](https://learn.microsoft.com/en-us/windows/win32/memory/creating-a-file-view)
- [Closing a File Mapping Object](https://learn.microsoft.com/en-us/windows/win32/memory/closing-a-file-mapping-object)
- [InterlockedExchange64](https://learn.microsoft.com/en-us/windows/win32/api/winnt/nf-winnt-interlockedexchange64)
- [Reading and Writing From a File View](https://learn.microsoft.com/en-us/windows/win32/memory/reading-and-writing-from-a-file-view)

## 验证与构建

```powershell
python scripts/integrate.py
.\scripts\test.ps1
.\scripts\test_rope_trace_flush.ps1
python scripts/check_rope_trace.py
python scripts/verify_bodyguard_reproducibility.py
.\scripts\build.ps1 -RopeDiagnostics -SkipTests
python scripts/package_rope_diagnostics.py
```

旧 `test_rope_trace_flush.ps1` 名称保留兼容，实际运行的是新的文件映射恢复测试。覆盖正常返回、未处理 SEH、TerminateProcess、运行中读取后由父进程结束、缓冲区回绕后异常、关闭状态、路径失败及校验损坏/未提交槽。测量中的日志耗时仅属于离线测试机器，不能冒充实机帧率验证。

诊断包装器去除后，控制器与 `eff3a40` 的 6644 个逻辑 token 完全相同；48 个 Native 哈希核对固定 SDK。普通构建默认 ENT_ROPE_DIAGNOSTICS=0；专项构建通过独立输出/中间目录和编译参数显式开启，仍为 Release/x64。

## 使用与取证

本机已按上述授权安装。后续重新安装也只需替换 ENT ASI，不带 INI、数据库、ZaWarudo DLL 或 WAV。复现后及时保存对应 `.bin`，避免把旧日志或其他进程的文件混入同一会话。解码时根据头部时间选择会话，不依赖映射文件的修改时间。

```powershell
python scripts/analyze_rope_trace.py "D:\SteamLibrary\steamapps\common\Grand Theft Auto V Enhanced\Enhanced Native Trainer" --text decoded-rope-trace.txt --json rope-analysis.json
```

重点查看 `last_unmatched_pre`、`unmatched_pre`、ring 的回绕/损坏/截断字段，再与同一时间的 ScriptHookV.log 对照。未配对 PRE 只定位被中断的调用窗口；同一个 `GTA5_Enhanced.exe+0x00FE9A2D` 地址不是具体 Native 的身份证明。尚未运行本候选进行 GTA 实机复现。
