# 原版 ZaWarudo V1.3 基线

## 路线变更

正式停止 ENT 独立 C++ 时停核心路线。原实现和离线材料保留作历史备份，完整修订点为 `767d0ae8c93955380e2cedca95a691b26afe0002`，不再继续补齐其冻结、投射物、动画或恢复算法。

当前架构为：ENT 负责原有修改器功能；ZaWarudo V1.3 负责时停核心；ScriptHookV 与 ScriptHookVDotNet Enhanced 提供运行环境。初次基线使用未经修改的原版 DLL，后续局部修改与安装状态分别记录。原版正常运行是增量工作的起点。

## 本机安装

- 使用用户提供的 `2414ac-FreezeTime.zip`；ZaWarudo DLL SHA-256 为 `c544c24fa00255351bb0825f9a97684bc64bf4e8990f0a603322fce232f8a917`，安装后与原件逐字节一致。
- 初次基线安装仅修改原版 INI 的 `Key=Z` 为 `Key=J`；保留 X 备用键、G 单体键和其他原配置。后续音画调整见下节。
- 安装官方 ScriptHookVDotNet Enhanced `v1.1.0.6` 的同一套运行文件，发布包摘要经核对。
- SHVDN 控制台键由 F4 改为 F5，避免与 ENT F4 菜单冲突；保留 ENT F6 自由移动键。
- ENT ASI 恢复为已验证、不含自研时停的 `no-runtime-diag-rc1`，SHA-256 为 `0a68ad8517fe5f797f4888b2c2f194aba452991a994b546086bd33601afd972e`。完整 ENT 功能保留，个人 XML、ENT 翻译表与数据库未由安装程序修改。
- 原来的 ASI、加载器、配置和数据库已备份。具体本地路径、文件清单和哈希见[安装回执](../validation/original-zawarudo-baseline-install.json)。备份不进入 Git。

## 本地音画调整（2026-12-10）

按用户要求，将 `ZaWarudo_DeadEye_Clean_Audio.zip` 内的 `stinger.wav`、`clock.wav`、`resume.wav` 原样安装到 `scripts/ZaWarudo/sounds/`。三个文件均为 44.1 kHz、16 位、单声道 PCM，安装后逐字节与提供的压缩包一致；音频仅供本地使用，不上传仓库。

`[Effects]` 已核对为 `Timecycle=hud_def_desatcrunch`、`TimecycleStrength=0.3`、`Tint=false`、`CameraShake=false`、`ParticleBurst=false`。本次实际只改动 INI 的 Tint 和 CameraShake 两项，其余三项安装前已符合要求。J/X/G 按键、全部玩法设置及音量保持安装前的值。

原 INI 和三个 WAV 已在忽略目录内备份，文件位置、替换前后摘要及校验结果见[音画安装回执](../validation/original-zawarudo-deadeye-audio-install.json)。原版 DLL、ENT ASI、运行库、ENT 配置与数据库的摘要保持一致；未构建 ASI，也未恢复自研时停。安装期间游戏关闭，未启动游戏或执行实机音画验收，下次启动后加载新文件。

## 启停闪白补丁包（2026-12-11，待用户安装）

静态检查确认 `DrawOverlays` 单独绘制启停时的全屏白色矩形，未读取 INI 开关。仅将该方法的三个白屏透明度常量（255、235、120）置零，保持指令长度、调用顺序、程序集元数据及其他全部方法体字节不变；DLL 共改变 5 个字节，不涉及冻结与恢复核心。

按用户随后要求，仅生成本地 `dist/ZaWarudo-V1.3-no-flash-20261211.zip` 供手动安装，没有覆盖正在运行的游戏目录。包内仅含 `scripts/ZaWarudo.dll` 与安装说明，不含 INI、WAV 或 ENT ASI。原 DLL 的本地副本和补丁候选保留于忽略目录，二进制不上传仓库。

已解析原版与候选的全部方法，核对补丁范围，并用实际白屏绘制 IL 的计算路径检查启停阶段的 1,303 组时间输入，候选输出透明度均为零；这项静态检查不替代实机画面验收。包摘要、三个常量的位置及未安装状态见[补丁包回执](../validation/original-zawarudo-no-flash-package.json)。

## 源码停用措施

`EntInternalTimeStopEnabled=false` 是编译期停用开关，不是可被旧存档或菜单重新打开的设置。自研更新、启动、快捷键及清理入口直接返回，状态查询恒为关闭，逻辑时钟返回真实时钟；生成的 ENT 菜单不显示自研时停入口。

旧控制器测试移出默认测试流程，但保留历史文件；旧独立时停候选打包命令明确拒绝继续生成实验候选。不新建离线断言，不修改历史算法，也没有为此次切换构建新的 ASI。实际游戏使用的是上面恢复的、原本就不包含该核心的 ASI。

## 验证归属

用户随后确认“验证完了，你可以先推送了”。据此将基线记录为**用户确认验证结束**。代理未完成自动化游戏内逐项观察，也没有把这句确认扩展成 NPC、投射物、动画、伤害和所有 ENT 共存场景均已验收。

代理曾通过 Steam 发起游戏启动；用户确认后停止游戏界面操作，没有再次启动、关闭或接管用户游戏。此次仓库提交只包含停用措施、架构与安装元数据。

## 后续增量范围

优先用原版 INI 满足设置需求；ENT 共存优先研究通信/兼容层，保留原版核心。原版已有文件命令和状态通道可供下一阶段评估，本阶段不接入或修改该通道，也不修改 DLL。

没有取得原作者源码或修改版再分发授权。原始/修改 DLL、WAV 和运行库只保留在本地游戏或忽略目录，不纳入公开仓库。公开源码和本机个人使用分别管理。
