# 游戏运行诊断关闭（2026-12-08）

用户要求关闭绳索枪和游戏内调试，以处理每次左键按下时的卡顿。此前已安装的 `rope-first-shot-diag-rc1` 在左键状态变化时追踪 Native 调用，每条记录同步写入并强制刷盘；这是可确认的额外开销，尚未通过游戏实测确定全部卡顿原因。

本轮正式 ASI 默认 `ENT_ROPE_DIAGNOSTICS=0`：D01–D09 诊断块不进入编译，Native 包装直接调用原 Native，诊断写入器不进入二进制。Release 日志写入器恢复 `DEBUG_LOG_ENABLED` 判断，在打开日志文件前返回；Release 工程已有 `NDEBUG`。源码里的 `static_assert` 是编译时布局检查，继续保留。

绳索枪通过现有 ENT 数据库 `ENT_FEATURE_ENABLEMENT.featureRopeGun` 关闭。未删除功能，之后仍可在菜单中主动打开；重开也不会启用正式构建中已经编译关闭的诊断。个人按键、翻译、传送枪及其他配置保持原值。

`test_rope_gun.ps1` 同时运行诊断关闭的生产控制器回归和显式开启诊断的测试。诊断刷盘测试需显式设置 `ENT_ROPE_DIAGNOSTICS=1`。源码改动通过生成器进入 `build/source`，没有直接修改生成目录。

本轮安装记录、校验值和测试结果见 `validation/runtime-diagnostics-disabled-install.json`；旧 ASI、完整 ENT 数据库和原诊断日志备份位于 `dist/ENT-58.0-zh-CN-no-runtime-diag-rc1/pre-install-backup/`。离线通过不代表已完成游戏内卡顿验收。
