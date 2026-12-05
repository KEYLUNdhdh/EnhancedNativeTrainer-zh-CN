# Enhanced Native Trainer 简体中文汉化

为 GTA V Enhanced 的 Enhanced Native Trainer 整理简体中文译文，并补齐未接入翻译表的菜单文字。

**当前状态：文字审阅阶段。** 目前提供汉化对照稿和整理数据，尚未修改修改器源码、编译 ASI 或发布可安装补丁。项目面向线下／故事模式。

## 先看对照稿

**[打开汉化英中对照稿（待确认）](ENT_汉化英中对照_待确认.md)**

- 1,028 个新增界面拟译词条，按菜单分组并编号。
- 981 条现有译文，附对应英文和翻译键名。
- 术语约定、易误译项和待确认范围。
- 另有 1,534 个角色、地点及动作资源候选尚未逐条拟译；当前不宣称已完成完整汉化。

所有拟译均为待确认草案。可以提交 Issue，按 `编号 → 建议译文 → 原因` 提出修改，也可以直接修改对照稿或翻译数据后提交 Pull Request。

## 文件说明

| 文件 | 内容 |
|---|---|
| `ENT_汉化英中对照_待确认.md` | 供人工核对的完整审阅稿 |
| `review-data/proposed-translations.tsv` | 手工拟译词条；部分数字、单位和颜色组合由脚本生成 |
| `review-data/baseline-translation.ini` | 现有翻译表的审阅基线，不是已补全的安装文件 |
| `review-data/english-candidates.json` | 源码英文候选及其上下文、文件位置 |
| `review-data/baseline-provenance.json` | 固定源码提交、审阅日期及参考文件校验值 |
| `review-data/review-manifest.json` | 对照稿生成统计与文件核验记录 |
| `review-data/build_review.py` | 使用固定源码与基线文件生成对照稿的脚本 |

## 重新生成对照稿

需要 Python 3.9 或更高版本，以及 Git。脚本使用 Python 标准库，不安装依赖，也不写入游戏目录。

在本仓库根目录执行：

```sh
git clone https://github.com/FIying-Scotsman/GTAV-EnhancedNativeTrainer.git upstream-ent
git -C upstream-ent checkout d1356bcbb96c61ea39e775bd286e51c8adb01ae2
python review-data/build_review.py
```

`upstream-ent/` 是本地参照源码目录，不纳入本仓库提交。源码按固定提交核对，防止后续版本变化使译文编号和位置失去对应关系。

修改 `review-data/proposed-translations.tsv` 后可重新运行生成脚本。审稿时请保留格式占位符、颜色标记、资源 ID 和按键的实际含义。生成脚本尚未实现对所有格式占位符的自动校验。

## 下一步

- 确认功能术语和常用菜单译文。
- 统一人名、地名及品牌色名的译名。
- 按确认结果补齐翻译文件，并接入遗漏的显示文字。
- 编译后进行游戏内显示与功能验证，再发布安装包。

## 上游与许可

参照项目：[FIying-Scotsman/GTAV-EnhancedNativeTrainer](https://github.com/FIying-Scotsman/GTAV-EnhancedNativeTrainer)。当前审阅基于 ENT 58.0 的固定提交 `d1356bcbb96c61ea39e775bd286e51c8adb01ae2`。

本仓库保留上游项目的 GPL v2 许可证，详见 [LICENSE.md](LICENSE.md)；来源和贡献说明见 [NOTICE.md](NOTICE.md)。本仓库是独立的中文汉化整理项目。
