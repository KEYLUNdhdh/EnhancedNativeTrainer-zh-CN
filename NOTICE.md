# 来源与贡献说明

本项目参考 Enhanced Native Trainer 的界面文字和翻译机制。

- 上游仓库：<https://github.com/FIying-Scotsman/GTAV-EnhancedNativeTrainer>
- 参照提交：`d1356bcbb96c61ea39e775bd286e51c8adb01ae2`
- 参照版本：58.0
- 上游版权归原作者和贡献者所有；许可证全文保存在 `LICENSE.md`。

现有中文译文作为审阅基线收录，未将其全部归为本项目原创；其独立翻译作者尚未核实。对照稿明确区分“当前中文”与本轮“拟译中文”。本项目在两轮审校结果上实现上下文翻译接入、读取器空格修复、生成与验证脚本。

本仓库包含译文、来源记录、源码修改补丁和构建工具。构建输出的候选 ASI 应与对应修改后源码包一起分发；源码包保留原作者声明和许可证。上游提供的 ScriptHookV 导入库仅用于链接，不包含 ScriptHookV.dll。安装包不包含 GTA V 游戏文件、ScriptHookV.dll 或 ASI Loader。新构建尚待游戏内验收。

时停模块参考 GTAJoddy 的 Freeze Time / ZaWarudo V1.3 发布说明、包内配置及可观察的 Native 接口事实，独立实现 ENT C++ 控制器；没有复制或分发其 DLL、音效、反编译源码或 CHRONO 的实现。原项目源码及公开移植许可尚未取得。只读状态布局依据 ScriptHookVDotNetEnhanced 的公开实现，改写、版本门槛和 zlib 许可见 `third-party-notices/time-stop-shvdne.txt`。原作者素材不随本仓库分发。
