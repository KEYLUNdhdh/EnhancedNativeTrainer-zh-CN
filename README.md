# Enhanced Native Trainer 简体中文菜单补丁

**当前新增绳索枪（源码交付）：** [实现、默认键位与 30 项状态](docs/rope-gun.md)。信号枪两次射击连接挂点，支持地图锚点、多绳收放、ID/准星选择、可重绑快捷键与有界增强牵引。默认 20 条、最多 64 条；具体物理参数为待实机校准的候选。当前 2215 个译文键；未生成新版 ASI、未打包、未安装。原有二进制不含本次功能。

**此前载具传送枪（源码交付）：** [实现与验收](docs/vehicle-teleport-gun.md)。允许剧情任务中使用；电击枪单次按键锁定目标，优先空乘客座、空驾驶座，再移出普通 NPC 或 ENT 保镖乘客。与重力枪互斥，共享换座事务仲裁。当前译文为 2179 键；未生成新版 ASI、未打包、未安装，以下旧候选构建不含本次功能。

**此前座位交换源码：** [实现与验收](docs/vehicle-seat-exchange.md)。菜单与快捷键共用有界互换事务，配套 INI 为 2175 键。本轮不生成 ASI；当前联合验证记录区分原 P11 回归和新增座位测试。

**P11 源码说明：** [战斗驾驶与局部脱困记录](docs/bodyguard-driving-p11.md)。本轮按用户要求只进行离线测试、SDK 语法检查和补丁复现，未生成新 ASI；已有 ASI 和旧版 Release 构建记录不包含 P11。

面向 GTA V Enhanced 故事模式、基于 ENT 58.0 固定源码的菜单汉化。

**历史候选状态：源码接入和本机 Release/x64 编译已完成，已有待实机验收的候选构建。游戏内覆盖率、字形、截断和功能尚未验证，不能称为“完整汉化已验收”。**

常规菜单译文采用两轮审校后的版本。1534个角色、地点和动作资源候选仍为后续范围，不阻塞本次菜单补丁。历史审阅稿及审阅数据保持原样。

**rc2 标题字体修复：** 菜单标题改用与正文相同的字体 0，页码继续使用字体 4。译文文件与 rc1 相同；已安装 rc1 的用户退出游戏后，只需替换新 ASI。中文标题的实际字形及长标题布局仍待游戏内复测。

**保镖驾驶历史交付：** 生成保镖时从空闲驾驶位 `-1` 开始遍历，再检查乘客座位。保镖菜单末尾新增一行，可选择到目的地、自由巡航和全地图巡游，关菜单后继续驾驶。源码、Windows Release/x64 构建和离线控制器测试已完成；司机车内射击、巡游路点和驾驶流畅性仍待游戏验收，详见 [实现与验收](docs/bodyguard-driving.md) 和 [本次验证记录](validation/bodyguard-driving-report.json)。`dist/` 中原有 rc2 安装包及 `validation/build-report.json` 保留为历史记录，不包含本次功能。

## 当前产物

| 内容 | 位置与状态 |
|---|---|
| 安装用翻译表 | [`localization/translation.ini`](localization/translation.ini)，2215个键；传送枪和绳索枪所需新版 ASI 尚未生成 |
| 源码接入补丁 | [`patches/menu-localization.patch`](patches/menu-localization.patch)，应用于固定上游提交 |
| 每处上下文的处理记录 | [`localization/context-bindings.json`](localization/context-bindings.json) |
| 构建和验证记录 | [`docs/实现与验证.md`](docs/实现与验证.md) |
| 本次构建哈希与测试回执 | [`validation/bodyguard-driving-report.json`](validation/bodyguard-driving-report.json)；原 `build-report.json` 保留历史候选构建记录 |
| 安装及回退说明 | [`docs/安装与实机验收.md`](docs/安装与实机验收.md) |
| 本地安装包与对应源码包 | 执行打包后位于 `dist/`；二进制不混入 Git 源码历史 |

981个旧键全部保留，应用其中125条修订。汉化接入新增1167个有效键，本次保镖驾驶另新增24个 `BodyguardDrive.*` 键，座位交换再新增3个、载具传送枪新增4个、绳索枪新增36个，共新增1234个；同一英文在不同功能里可以有不同译文。

1536条审阅上下文中，1410条连接到显示时的翻译读取，87条属于程序标识，39条属于已无显示调用的旧武器色调表。后一类的现行菜单使用游戏 GXT 译名。这些是**固定审阅目录的处理统计**，不是对全部菜单的游戏内覆盖率测量。

## 构建

需要 Windows、Python 3.10+、Git、带 C++ x64 工具和 Windows SDK 的 Visual Studio Build Tools。本机验证使用 VS 2022 的 v143 工具集。上游工程声明 v145，构建脚本通过命令行指定 v143。

```powershell
.\scripts\build.ps1
python scripts/verify_bodyguard_reproducibility.py
python scripts/record_bodyguard_validation.py
# 需要出包时另行执行，必须使用明确的新版本名：
# python scripts/package.py --version ENT-58.0-zh-CN-bodyguard-drive-rc1
```

脚本取得并核验上游 `d1356bcbb96c61ea39e775bd286e51c8adb01ae2`，在 `build/source/` 生成独立源码，输出 ASI，运行检查及实际 C++ 翻译读取器测试。`upstream-ent/` 保持为只读参照；`build/source/` 是可再生构建目录，不应放入手工修改。

安装包只包含本次 ASI、翻译表及说明；对应源码包包含构建所需的修改后源码、上游导入库和重建说明。ScriptHookV、ASI Loader 与游戏本体不在包内。

## 验证范围

- 原有审阅完整性检查通过；125条修订逐键核对。
- 新键的格式占位符和 GTA 控制标记校核通过。
- 275个静态数据表保持原值；显示与游戏资源标识分开处理。
- 实际生产 C++ 读取器对全部2215个键逐一核验，并测试 UTF-8、BOM、CRLF、空值回退、缺文件回退、空格保存及列表存储期。
- 此前候选曾通过 Release/x64 编译；本次载具传送枪仅完成 SDK 语法检查、控制器测试和源码复现，未生成新版 ASI。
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
