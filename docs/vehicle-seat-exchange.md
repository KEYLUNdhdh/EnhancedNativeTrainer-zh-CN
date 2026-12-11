# 车辆座位交换：强制腾座源码修订

## 2026-12-11：同车驾驶座尸体腾座修正

用户确认问题是同车切换到驾驶座。旧入口对所有 `IS_PED_DEAD_OR_DYING` 目标直接返回 `invalid-seat-or-occupant`，并要求目标乘员具有存活时的坐稳标志；尸体因此不能进入腾座事务。修改前已用实际生产控制器的 `seat-corpse` 用例复现玩家仍留在乘客座的失败，记录保存在本地 `build/seat-corpse-red.json`。

本修订仅对目标座位 `-1`、确认为已死亡且非玩家的同型号 Ped 增加分支。用真实座位占用确认身份，不再要求尸体保留活人的坐稳标志。复用原有单次清任务与车体侧面坐标腾座机制，不向尸体下发自主离车任务，不新增 AI 限制。玩家入座前，必须确认尸体不占据本车任何座位、未进入其他车辆、在车体包围盒外，并且驾驶位为空且没有待入座任务。

尸体保留在车外，不复活、不删除、不放进玩家原来的乘客座。失败时只恢复玩家，不尝试给尸体重新入座；身份变化、复活、其他车辆或第三者抢座仍终止事务。活人交换、死亡乘客座的旧拒绝规则、共享乘车解析、电击枪跨车传送与 P11 核心逻辑保持不变。死亡确认及车外几何判断复用既有只读 helper，没有修改传送枪的座位策略或 OBB 算法。

新增测试 `tests/vehicle_seat_corpse_cases.h` 覆盖死亡/坐姿标志缺失、原始车辆句柄残留、普通尸体/死亡保镖、满员车、快捷键循环、延迟腾座与入座、车体内残留、第三者预留/抢座、腾座失败、玩家入座失败、身份变化、复活、取消、无效几何及时间回绕。[源码验证记录](../validation/seat-dead-driver-source.json)包含修改前失败与修改后回归证据。测试模拟 Native 的效果，不代表已经完成 Enhanced 实机验收。

已构建并核验 `dist/ENT-58.0-seat-dead-driver-rope-diag-rc1.zip`，文件摘要与对应源码见[安装包回执](../validation/seat-dead-driver-package.json)。候选保留已安装的绳索枪环形专项诊断，ENT 全局调试及自研时停继续关闭。构建和打包命令：

```powershell
python scripts/integrate.py
.\scripts\test.ps1
python scripts/verify_bodyguard_reproducibility.py
.\scripts\build.ps1 -RopeDiagnostics -SkipTests
python scripts/package_rope_diagnostics.py --seat-dead-driver-fix
```

候选制作时未覆盖正在运行的游戏。用户随后授权在游戏目录安装，已在游戏关闭时备份并替换 `EnhancedNativeTrainer.asi`，安装后摘要与该候选一致，绳索枪专项诊断保留。另 39 个受保护文件摘要未变，包括 ZaWarudo DLL、音效、滤镜 INI、ENT 配置及数据库；备份位置与摘要见[安装回执](../validation/seat-dead-driver-install.json)。本轮未启动游戏，实际腾座效果仍待实机验证。

## 以下为历史活人强制交换方案

2026-12-07：根据实机日志中 16 次请求、15 次停在 Vacating 的反馈，将独立座位交换改为默认强制交换。普通 NPC、ENT 保镖及陌生驾驶员使用相同腾座机制。本次后续获授权，以 d53d732 构建并打包为 ENT-58.0-zh-CN-seat-force-v2-rc1；未安装、未启动游戏。现有 50db993 历史发布包不包含本修订。

实现与离线验证阶段仅修订座位控制器及必要的共享判断、生成、测试和文档。2026-12-07 后续获用户授权，将通过联合验证的强制换座与此前传送枪 V2 源码一并提交、推送；不构建 ASI、不打包、不安装、不启动游戏。绳索枪与 P11 核心策略保持不变。验证记录中的未提交/未推送标志描述 22:54 的验证时点。

## 行为与边界

玩家必须确认坐在有效载具的实际座位。空座直接指定入座；活人占座只接受存活的非玩家 NPC，并确认其实际座位及坐稳状态。拒绝无效座位、其他玩家、死亡乘客、矛盾乘车状态及驾驶服务冲突；死亡驾驶员按上节的新分支处理。

交换只使用玩家原座位和目标座位，满员不借用第三座位。不删除、重建或主动伤害 NPC，不移动整车，不更改车速，也不向无关乘员下发任务。目标 NPC 被清除的原始 AI 任务无法完整恢复，成功或恢复后均不宣称恢复原驾驶/乘坐任务。

## 强制腾座

生产实现为 features/vehicle_seats/vehicle_seats.cpp，入口与原菜单、快捷键 API 不变：

1. 记录身份、车型、实际座位和 NPC 是否登记为保镖，先完成原有 P11 驾驶权交接或相关乘客任务释放。
2. 读取目标 NPC 的配置标志 17（BlockNonTemporaryEvents）；原值为 false 时临时设为 true，并记录本模块所有权。原值已为 true 时不取得该限制的所有权。
3. 对目标 NPC 调用一次 CLEAR_PED_TASKS_IMMEDIATELY，立即复查身份、乘车状态及座位占用。
4. 如果尚未确认离座，调用一次 TASK_LEAVE_VEHICLE(...,16) 尝试即时退出。此任务仍为 waiting/performing/dormant 时，在任何重新入座前用 CLEAR_PED_TASKS_IMMEDIATELY 取消本次离座任务，不等待自主离座完成。
5. 如果仍未离座，使用 SET_ENTITY_COORDS_NO_OFFSET(npc,x,y,z,FALSE,FALSE,TRUE) 强制移到车体模型侧面。坐标由当前车辆坐标系与 NPC 当前局部位置计算；侧向超出模型包围盒 0.75 米属于尚未实机校准的工程默认值。模型边界或坐标无效时拒绝坐标移动并进入恢复。
6. 只有共享三态判断确认 NPC 步行、原车中已找不到该 NPC，并且目标座位实际为空且没有待入座/换座任务，才让玩家进入目标座位。
7. 确认玩家占据目标座位、原位释放后，将同一个 NPC 放入玩家原座位。双方必须同时满足原车、指定实际座位、坐稳及确认乘车状态才能完成。

各阶段效果即时生效时可同帧完成；未生效则逐帧观察，不反复清任务、下发离座或坐标移动，不使用 WAIT。普通 NPC 与保镖没有不同的强制操作分支。

## 三态与事务

vehicle_ride_state.h 从传送枪已验证的 resolveRide 原样提取算法，统一区分步行、确认入座、过渡或矛盾。传送枪仅改为类型别名和函数委托；相机射线、OBB、2000 米距离、输入松键门槛、驾驶座优先和尸体业务均不改动，也没有接入本次强制腾座机制。

确认步行时允许车辆 getter 仍返回旧句柄，包括不同旧车辆句柄；未找到座位但其他乘车标志未一致时，不视为步行。真实进入其他车辆时拒绝继续操纵该 NPC。

Idle、Vacating、MovingPlayer、MovingNPC、Rollback 状态保留。正常总时限为 1000ms 游戏时间，回滚另为 1000ms，重复取消不延长窗口，支持无符号计时回绕。

恢复玩家原位后，必须同时确认原车、原位占用及坐稳。此前保留事务和 P11 双乘客位暂态容忍，再尝试恢复 NPC。双方已被本次入座占据交换后的座位、但坐稳标志跨越正常期限时，在既有回滚窗口内继续核对，不额外延长时间或挤出占位者。

任何插入前都重查实际占位与待入座任务。第三者抢占原位或目标位时保留第三者，记录具体恢复失败；NPC 真实换车、身份失效或玩家离开原车时不强拉回。结束时仅释放本模块新增的事件限制，不清除之后出现的新任务，不改写复用句柄的新实体。原有 P11 驾驶位交接不自动重启。

## 日志

所有记录继续使用 [vehicle-seats]，新增 request 事务号。事件包括：

- force-clear-issued / force-clear-observed
- force-leave-issued / force-leave-cancel-issued / cancel-owned-leave-task
- force-warp-issued / force-warp-observed / force-vacate-confirmed
- player-insert-issued / npc-insert-issued
- npc-events-blocked / npc-events-released
- state-observed：关键观察值变化时记录
- rollback-started / rollback-player-insert-issued / rollback-npc-insert-issued
- rollback-restored、rollback-timeout，以及原位被抢、目标位被抢、身份或车辆丢失等具体恢复结果
- completed / failed-or-rolled-back；另记录请求拒绝原因

快照含双方原始车辆句柄、原始车辆中的实际座位、在车内/坐稳/入车标志、解析状态、NPC 在事务车辆中的座位、双方座位占用者、原始空闲值和包含待入座任务的可用值、leave/any 脚本任务状态、保镖类别、限制所有权、坐标移动目标、NPC 当前位置、车型及车速。失败汇总不再代替具体回滚结果。

## 离线验证与生成

测试编译真实生产控制器，以模拟 Native 表现覆盖控制流与所有权，不把模拟结果当作 Enhanced 物理保证。先在修改前的实际控制器上运行 force-repro，确认自主离座拒绝使交换失败，再以同一测试确认修订后可同帧交换。

新增用例见 tests/vehicle_seat_force_cases.h：普通 NPC、保镖、陌生驾驶员、满员、旋转且行驶的载具、自主离座拒绝、强制移动失败、原始句柄残留、状态矛盾、真实换车、延迟入座/坐稳/回滚、第三者抢座和待入座预留、P11 驾驶交接及乘客暂态、已有限制保留、身份变化、无效几何、计时回绕与诊断字段。

保留原有 709 条 P11、146 条换座及 1587 条传送枪断言，新增 274 条强制换座断言，另有 582 条绳索枪断言。16 个生产编译单元通过固定 SDK 的 MSVC /Zs 语法检查，不链接，不生成 ASI。2215 个翻译键保持不变，没有新增 INI 配置项。

复现命令：

~~~powershell
python scripts/integrate.py
.\scripts\test.ps1
.\scripts\check_bodyguard_sdk.ps1
python scripts/verify_bodyguard_reproducibility.py
python scripts/record_bodyguard_validation.py --source-only --seat-force
~~~

完整接入补丁仍为 patches/menu-localization.patch。生成幂等、固定上游全新生成和补丁回放逐字节核验，保护真实 Git index；验证记录为 validation/bodyguard-driving-report.json。记录同时核对新旧 ASI、发布包库存及本轮开始前的源码快照，确认原有传送枪 V2 业务和绳索枪/P11 核心未变。

## 待授权构建后的实机验收

- [ ] 普通 NPC、保镖、陌生司机及满员车的同帧成功率。
- [ ] 静止、低速和正常行驶时的碰撞、地面、NPC 生命值及视觉表现。
- [ ] 公交、双座、特殊车型与特殊座位，侧向 0.75 米默认裕量是否合适。
- [ ] 迟到 Native 效果、失败恢复、真实第三者抢座及 P11 暂态。
- [ ] NPC 原始 AI 被清除后的新行为及剧情脚本兼容性。

本轮没有游戏运行验证，也不承诺任何车型必然同帧成功。SET_PED_INTO_VEHICLE 和坐标移动没有可由本模块取消的请求句柄；时限内恢复属于有界尝试，不能宣称引擎原子交换、完整 AI 恢复或任意迟到效果均已撤销。
