# V1.3 静态实现对照与时停核心修正（2026-12-10）

**历史归档：独立 C++ 时停路线已终止。** 当前使用原版 ZaWarudo V1.3，见[原版基线](original-zawarudo-baseline.md)。以下记录不代表当前启用方案。

本轮修正的是 ENT 源码。此前安装的 `time-stop-core-rc1` 没有被替换，本轮没有链接 ASI、打包、安装或启动 GTA。Native 调用边界测试通过，不等于 Enhanced 游戏内验收通过。

## 原件与证据

- 用户原件：`C:/Users/KEYLUN/Downloads/2414ac-FreezeTime.zip`，2,600,751 字节。
- ZIP SHA-256：`6f0a8fc10642c162cdbe5a0b198f09f61774283997369262b89112632d307f58`。与 12 月 8 日的研究副本一致，并非此前没有取得这个 DLL。
- `scripts/ZaWarudo.dll`：67,584 字节，SHA-256 `c544c24fa00255351bb0825f9a97684bc64bf4e8990f0a603322fce232f8a917`；ZIP 条目时间为 2026-10-22 16:33:36，不把 ZIP 时间视为经验证的真实编译时间。
- CLR 有 101 条方法记录，其中 97 个包含 IL 方法体，4 个为外部接口。静态读取每个方法的名称、RVA、IL 摘要、调用关系及 Native 哈希；没有加载、运行程序集或复制反编译源码到 ENT。
- [方法清单](../validation/time-stop-v13-reference-inventory.json) 保留静态接口事实。原始 IL、修正前源码和失败输出仅保存在忽略目录 `build/research/time-stop-20261210/`。

可重复执行的检查命令：

```powershell
python scripts/inspect_time_stop_reference.py C:/Users/KEYLUN/Downloads/2414ac-FreezeTime.zip
```

脚本依赖 `dnfile` 和 `dncil`，可用 `--dependencies` 指定已有模块目录；不使用 .NET 程序集加载接口。

## 关键方法的实际差异

| 原版方法及证据位置 | 先前 ENT | 本轮处理 |
|---|---|---|
| `OnKeyDown` / `OnKeyUp` / `PollKeyboardState` / `HandleToggleKey` | 已是独立键边沿，底层调用 `GetAsyncKeyState` | 保留 J、重绑定及焦点/菜单保护；增加绑定、输入拒绝和状态切换记录 |
| `EnsurePlayerUnfrozenAndMobile`，RVA 23644，IL `002d`–`007e` | 仅排除玩家并设时速 1，未主动解除其冻结 | 全局/单体冻结期间主动解冻玩家、移动率 1、清除 292、时速 1 |
| `EnforceFrozenState`，RVA 31432，IL `060e`–`06eb` | 只有 292 和速度归零 | 每帧重施 Ped 移动率；维持 292；车内 Ped 使用两帧延后时机 |
| `ApplyFrozenPedProtectionFlags`，RVA 26332，IL `01b9`–`0240` | 缺射击率、保留任务和移动率 | 增加组合冻结，并保存/恢复可读原标志；射击率沿用原版恢复值 100 |
| `FreezePed`，RVA 26916，IL `037d`–`038c` | 无条件冻结车内 Ped 坐标 | 车内 Ped 不独立冻结/移动；本模块不新增强制重新入座 |
| `EnforceFrozenState`，IL `0615`、`074d`、`0950` 分支 | 保存位置和姿态，但不用于修正漂移 | 普通实体漂移平方大于 `0.0025` 时拉回并校正姿态；附着车辆不强拉 |
| 同方法投射物分支，IL `0192`–`0220` | 无位置约束 | 已识别投射物用平方阈值 `0.0009` |
| `SafeGetAllProjectiles`，RVA 26064；`ScanAndFreezeWorld` | 已枚举物体池并有限补查投射物，但报告混淆了覆盖缺口与启动门槛 | 物体池降级可用且有回归；完整投射物枚举缺失不阻止全局模式 |
| `EnqueuePendingMomentum` / `ProcessPendingMomentum`，RVA 19424 / 19560 | 只在解冻调用一次速度恢复 | 增加独立有界队列；车辆 3 帧、撞击布娃娃 Ped 4 帧；对应 `UnfreezeEntity` IL `05e0` / `03e0` |
| `ProcessPendingMomentum`，IL `0174`–`023b` | 无后续补施 | 后续游戏帧补施线/角速度，Ped 的 Z 分量逐次减 0.16；每个游戏帧最多消费一次 |
| `FreezeVehicle` / `EnforceFrozenState` / `UnfreezeEntity` | 已有火车和受校验旋翼分支 | 保持既有读回门槛，补上维护中的旋翼归零；未擅自猜测转速偏移 |
| `Release` / `HardCleanup` / `OnAborted` | 已有 ENT 清理入口与身份检查 | 保持；新增动量队列在重冻、身份变化、玩家切换及功能冲突时取消 |

声音加载、音频缩放、字幕/UI、命令文件和自测方法也进入静态方法清单；它们不是本轮核心冻结修正的移植对象。ENT 使用自身菜单、配置与测试设施，不引入原版命令文件、程序集重载器或原始 WAV。

## 原有测试为何漏掉问题

原来的 339 条断言执行真实 Controller，但使用的测试 Host 把“维护”抽象为一个成功动作，未检查实际适配器是否发出移动覆盖、坐标校正等 Native 调用。因此它们可在核心维护缺失时全部通过。

新增测试机械提取实际生产 `NativeHost`，并把 Native 边界接入可控状态世界。执行 `.\scripts\test_time_stop.ps1` 时，修正前有以下 7 个用例失败：

```text
FAIL positionLock: fakeWorld[2].position.x==s.position.x
FAIL noJitterBelowThreshold: fakeWorld[2].position.x==s.position.x
FAIL pedMaintenance: fakeWorld[2].shootRate==0
FAIL seatedPed: !fakeWorld[2].frozen
FAIL playerMobile: !fakeWorld[1].frozen
FAIL vehicleMomentum: fakeWorld[2].velocity.x==8
FAIL everyFrameMaintenance: fakeWorld[i].moveRate==0
```

修正后同时检查：0.04 米不校正、0.06 米校正、车内/车外区别、300 个 Ped 当帧维护、被 AI 覆盖的恢复速度、帧数耗尽、同帧重复调用、句柄复用、重冻取消、其他功能接管、原冻结状态、附着物和无投射物枚举时的物体降级。正式固定 SDK 检查另行验证 Native 的命名空间与参数，不能由模拟接口代替。

## 读取器与实机失败的证据边界

冻结位 `address + 0x2E` 的 bit 1 与固定 SHVDNE 源码一致。本机 EXE 文件资源版本仍为 `1.0.1158.16`，在候选列表内；这只能排除“这个文件版本未列入名单”，不能证明真实游戏中的探针一定通过。

当前安装 ASI 回读 SHA-256 仍为 `103eb701d7edbe89ddd2544cd8fb13c5ec5345cfb5085993a9321bcde62528f2`。最新读取的 `ScriptHookV.log` 有注册、运行和退出记录，没有时停状态事件；`ent - log.txt` 不存在，且先前候选关闭了常规运行日志。因此没有足够证据把当前实机失败归因于某个 Native、冻结位偏移或某条输入分支。

本轮保留“已知版本 + 自建物体 Native false/true/false 读回”准入，不放宽到未经验证的版本或猜测偏移。新增状态文件在 Release 保留，按事件关闭文件后即可回读，离线沙箱已测试实际文件写入。下一次实测可区分：

1. 没有 `input-ready`：新构建未进入该更新路径或配置未就绪。
2. 有 `input-ready` 无 `toggle-key`：核对实际 `toggle_vk`、修饰键、焦点及 `input-rejected`。
3. 有 `reader-rejected`：查看 `reason`、`exe_version`、`probe_bytes`；区分版本读取、模型超时、对象创建、地址和位读回问题。
4. 有 `world-freeze` 仍活动：检查实际冻结覆盖、Native 行为及维护成本，不再混同为输入失败。

## 验证结果与剩余边界

最新源码和证据摘要由 [本轮验证记录](../validation/time-stop-v13-alignment.json) 关联，包含测试回执、对应源码哈希和安装文件保持不变的核验。旧 rc1 源码验收记录保存在 `validation/time-stop-source-validation-rc1.json`；不要把旧二进制与新源码混为一谈。

本轮没有证明完整引信暂停、所有投射物覆盖、精确累计碰撞冲量、292 对 Enhanced 人口/流式加载的长期效果，以及每帧全部维护的实机性能。生命缓冲、临时状态归属和对其他 ENT 功能的保护沿用当前实现，没有为了贴近原版而增加复活 NPC、强制重塞座位或直接内存写入。
