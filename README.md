# Enhanced Native Trainer 简体中文菜单补丁

**当前路线：原版 ZaWarudo V1.3 + ScriptHookVDotNet Enhanced。** 已停止独立 C++ 时停开发，代码保留作备份，运行入口默认停用；本机 ENT 已恢复为不含自研时停的版本。原版 DLL 未修改，主键通过 INI 改为 J。用户已确认基线验证结束，后续只做必要的配置和兼容增量；原始 DLL、音效与本地备份不进入本仓库。见[当前架构与验证归属](docs/original-zawarudo-baseline.md)及[安装回执](validation/original-zawarudo-baseline-install.json)。

以下独立时停说明和源码验证属于历史实验，不代表当前启用架构。

**最新核心追加（基于 `57921ff`，仅源码）：** 修正冻结探针的同帧假设与失败后不重试，补齐已识别投射物的注册/等待/锁定及速度恢复，并在玩家尝试进入时提前解冻车辆、乘员与拖挂组。生产扫描/捕获改为每帧执行。完整投射物池及其余 ENT 共存要求仍未完成；没有生成或安装新 ASI。见[追加说明](docs/time-stop-v13-core-followup.md)及[验证记录](validation/time-stop-v13-core-followup.json)。

**上一轮源码（`57921ff`，尚未构建为新 ASI）：** 增加独立实现的时停模块，并对照 ZaWarudo V1.3 DLL 的静态方法行为补齐位置约束、逐帧 Ped 维护、玩家移动保护及多帧动量恢复。默认 J，可通过 ENT 菜单和快捷键重绑定。新增生产 NativeHost 回归先复现 7 项失败，修正后 374 条断言通过；另有 339 条控制器断言、39 条读取器断言、23 单元 SDK 检查和 64 文件补丁重放。没有执行原 DLL、复制其实现或分发其音效。见[功能及限制](docs/time-stop.md)、[V1.3 对照报告](docs/time-stop-v13-alignment.md)和[该轮源码验证](validation/time-stop-v13-alignment.json)。

**当前本机安装候选 `ENT-58.0-zh-CN-time-stop-core-rc1`：** 2026-12-08 获授权构建并替换 ASI 与配套 INI，个人 XML 和数据库保留、绳索枪关闭。该二进制早于上述 12 月 10 日修正，不能用它验证新源码。本仓库不跟踪本地 `dist/` 包；安装历史见[回执](validation/time-stop-core-install.json)，游戏内效果尚未验收。

**历史构建候选 `ENT-58.0-zh-CN-seat-force-v2-rc1`：** 以功能源码 `d53d732` 构建，包含普通 NPC/保镖/陌生司机强制换座、共享三态乘车判断、完整回滚诊断，以及传送枪 V2 Hybrid 识别和驾驶座优先。Release/x64 构建及 3298 条控制器断言、2215 个翻译键测试通过。提供 ASI 与配套 INI，并附对应源码包；该轮未安装、未启动游戏。历史检查见[独立验证记录](validation/seat-force-v2-package-verification.json)及[强制换座说明](docs/vehicle-seat-exchange.md)。

**源码 V2（已用于 seat-force-v2-rc1）：** 在 `8c4e111` / 功能源码 `50db993` 上增加按需 Hybrid Ray-OBB 识别、驾驶座优先及独立尸体腾座阶段，分别验证后集成。保留原生成功目标、乘车三态、输入门槛、1000ms 事务/回滚与 P11 核心；不改绳索枪及 P11 核心策略。联合源码已提交为 `d53d732`，本次后续获授权构建并打包为 `seat-force-v2-rc1`；未安装、未启动游戏。旧 `50db993` 候选包不包含 V2 或强制换座修订。见[完整实现、默认参数、限制和实机验收](docs/vehicle-teleport-gun-v2.md)及[源码验证记录](validation/bodyguard-driving-report.json)。

**强制换座修订：** 普通 NPC、保镖和陌生驾驶员统一强制腾座，增加即时清任务、必要的车外坐标移动、实际腾座确认、临时限制释放及完整回滚诊断；正常/回滚各 1000ms。与传送枪共享原样提取的三态乘车判断，保留两者各自业务策略。最新 `seat-force-v2-rc1` 构建包含本次修订。见[换座实现与验收](docs/vehicle-seat-exchange.md)和[联合验证记录](validation/bodyguard-driving-report.json)。

**历史候选 `ENT-58.0-zh-CN-teleport-ride-state-rc1`：** 2026-12-07 获授权构建并打包，功能源码固定为 `50db993`。修复传送枪把非零车辆 getter 误当作当前乘车的问题，统一区分步行、确认入座与上下车/状态矛盾，并补充玩家及 NPC 原始状态日志。Release/x64 构建及 2497 条控制器断言、2215 个翻译键测试通过。提供 ASI 与配套 INI，未安装到游戏，新构建仍待实测。见[构建记录](validation/build-report.json)、[乘车状态与验证说明](docs/vehicle-teleport-gun.md)和[源码验证记录](validation/bodyguard-driving-report.json)。

**已有候选 `ENT-58.0-zh-CN-teleport-ray-rc1`：** 包含 `f151f61` 的传送枪相机射线修复：按下时相机快照、2000 米异步射线、查询取消、松键重试与诊断日志。该旧包没有 `50db993` 乘车状态修复，保留作历史候选。

**已有候选 `ENT-58.0-zh-CN-rope-gun-rc1`：** 此前已获用户授权构建和打包，包含截至 `3369b86` 的绳索枪 R-A/R-B/R-C 修订、旧目标识别版传送枪、座位交换及 P11。提供 Release/x64 ASI 与配套的 2215 键 `translation.ini`。该包构建记录保留，未自动安装，游戏实测待完成。

绳索枪使用信号枪两次射击连接挂点，支持地图锚点、多绳收放、ID/准星选择、可重绑快捷键与有界增强牵引；默认 20 条、最多 64 条，参数仍待实机校准，详见[实现与默认键位](docs/rope-gun.md)。传送枪使用电击枪，与重力枪互斥，允许剧情任务中使用；已发布 `50db993` 包仍采用乘客优先，源码 V2 改为驾驶座优先，详见[传送枪说明](docs/vehicle-teleport-gun.md)。

其他已包含功能：[座位交换](docs/vehicle-seat-exchange.md)、[P11 战斗驾驶与局部脱困](docs/bodyguard-driving-p11.md)。这些文档中先前源码交付的状态属于历史记录，当前候选构建以 `validation/build-report.json` 为准。

面向 GTA V Enhanced 故事模式、基于 ENT 58.0 固定源码的菜单汉化。

**历史候选状态：源码接入和本机 Release/x64 编译已完成，已有待实机验收的候选构建。游戏内覆盖率、字形、截断和功能尚未验证，不能称为“完整汉化已验收”。**

常规菜单译文采用两轮审校后的版本。1534个角色、地点和动作资源候选仍为后续范围，不阻塞本次菜单补丁。历史审阅稿及审阅数据保持原样。

**rc2 标题字体修复：** 菜单标题改用与正文相同的字体 0，页码继续使用字体 4。译文文件与 rc1 相同；已安装 rc1 的用户退出游戏后，只需替换新 ASI。中文标题的实际字形及长标题布局仍待游戏内复测。

**保镖驾驶：** 生成保镖时从空闲驾驶位 `-1` 开始遍历，再检查乘客座位。保镖菜单末尾可选择到目的地、自由巡航和全地图巡游，关菜单后继续驾驶。司机车内射击、巡游路点和驾驶流畅性仍待游戏验收，详见[实现与验收](docs/bodyguard-driving.md)。`dist/` 中原候选归档保留，本次构建与配套文件的哈希写入 `validation/build-report.json`。

## 当前产物

| 内容 | 位置与状态 |
|---|---|
| 本地安装用 ASI 与翻译表 | `dist/ENT-58.0-zh-CN-time-stop-core-rc1.zip`，配套 2241 键 INI；未包含 12 月 10 日源码修正，`dist/` 不进入 Git |
| 当前源码接入补丁 | [`patches/menu-localization.patch`](patches/menu-localization.patch)，应用于固定上游提交，包含 V2、强制换座、输入修复和当前时停源码 |
| 每处上下文的处理记录 | [`localization/context-bindings.json`](localization/context-bindings.json) |
| 构建和验证记录 | [`docs/实现与验证.md`](docs/实现与验证.md) |
| 构建哈希与源码测试回执 | [`validation/build-report.json`](validation/build-report.json)保留现有候选构建；[当前源码验证](validation/bodyguard-driving-report.json)记录乘车状态基线失败、修复回归及历史功能证据 |
| 安装及回退说明 | [`docs/安装与实机验收.md`](docs/安装与实机验收.md) |
| 本地安装包与对应源码包 | `dist/ENT-58.0-zh-CN-teleport-ride-state-rc1.zip` 与同名 `-source.zip`；二进制不混入 Git 源码历史 |

981个旧键全部保留，应用其中125条修订。汉化接入新增1167个有效键，本次保镖驾驶另新增24个 `BodyguardDrive.*` 键，座位交换再新增3个、载具传送枪新增4个、绳索枪新增36个，共新增1234个；同一英文在不同功能里可以有不同译文。

1536条审阅上下文中，1410条连接到显示时的翻译读取，87条属于程序标识，39条属于已无显示调用的旧武器色调表。后一类的现行菜单使用游戏 GXT 译名。这些是**固定审阅目录的处理统计**，不是对全部菜单的游戏内覆盖率测量。

## 构建

需要 Windows、Python 3.10+、Git、带 C++ x64 工具和 Windows SDK 的 Visual Studio Build Tools。本机验证使用 VS 2022 的 v143 工具集。上游工程声明 v145，构建脚本通过命令行指定 v143。

```powershell
python scripts/integrate.py
python scripts/verify_bodyguard_reproducibility.py
.\scripts\build.ps1
.\scripts\check_bodyguard_sdk.ps1
# 需要出包时另行执行，必须使用明确的新版本名：
# python scripts/package.py --version ENT-58.0-zh-CN-teleport-ride-state-rc1 --gameplay-commit 50db993
```

脚本取得并核验上游 `d1356bcbb96c61ea39e775bd286e51c8adb01ae2`，在 `build/source/` 生成独立源码，输出 ASI，运行检查及实际 C++ 翻译读取器测试。`upstream-ent/` 保持为只读参照；`build/source/` 是可再生构建目录，不应放入手工修改。

安装包只包含本次 ASI、翻译表及说明；对应源码包包含构建所需的修改后源码、上游导入库和重建说明。ScriptHookV、ASI Loader 与游戏本体不在包内。

## 验证范围

- 原有审阅完整性检查通过；125条修订逐键核对。
- 新键的格式占位符和 GTA 控制标记校核通过。
- 274 个静态数据表保持原值，1 个热键表仅尾部追加；显示与游戏资源标识分开处理。
- 实际生产 C++ 读取器对当前全部2241个键逐一核验，并测试 UTF-8、BOM、CRLF、空值回退、缺文件回退、空格保存及列表存储期。
- 已发布 `50db993` 候选在发布时通过 Release/x64 编译、2497 条控制器断言、14 单元 SDK 语法检查与 46 文件补丁回放。新 `seat-force-v2-rc1` 以 `d53d732` 完成 Release/x64 构建，3298 条控制器断言及 2215 个翻译键测试通过；实际包的构建证据见 `validation/build-report.json`，游戏验收仍待进行。
- 保镖驾驶使用真实控制器源码进行模拟 native 测试，并校验重复生成、干净上游补丁回放和新源文件收录。
- **游戏内测试未完成**，实机检查表见安装说明。

## 译文来源与后续修改

[`ENT_汉化英中对照_待确认.md`](ENT_汉化英中对照_待确认.md) 保留原文件名，作为冻结的审阅证据。两轮修订见 [首轮记录](docs/首轮审阅处理.md)、[第二轮记录](docs/第二轮审阅处理.md)，功能含义核对见 [源码语义核对](docs/源码语义核对.md)。

`review-data/baseline-translation.ini` 是原始基线，不能作为此次安装文件。接入脚本使用 `context-catalogue.json` 中的上下文及现有键名，不按英文做全局运行时替换。需要调整暂定词时，可先在实机记录具体菜单、键名及截图，再更新对应审阅来源并重建。

重新生成历史审阅稿：

```powershell
python review-data/build_review.py
python review-data/check_review.py
```

## 上游与许可

上游：[FIying-Scotsman/GTAV-EnhancedNativeTrainer](https://github.com/FIying-Scotsman/GTAV-EnhancedNativeTrainer)，固定提交 `d1356bcbb96c61ea39e775bd286e51c8adb01ae2`。保留 GPL v2 许可证及原作者声明，见 [LICENSE.md](LICENSE.md) 和 [NOTICE.md](NOTICE.md)。本仓库是独立汉化项目。
