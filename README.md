# Enhanced Native Trainer 简体中文汉化

为 GTA V Enhanced 的 Enhanced Native Trainer 整理简体中文译文，并补齐未接入翻译表的菜单文字。

**当前状态：文字审阅阶段。** 目前提供汉化对照稿和整理数据，尚未修改修改器源码、编译 ASI 或发布可安装补丁。项目面向线下／故事模式。

已完成[首轮审阅修订](docs/首轮审阅处理.md)：修订 153 个新增索引的译文及 115 条现有译文建议，保留暂定项。功能含义的核对记录见[源码语义核对](docs/源码语义核对.md)。

已完成[第二轮勘误与统一译名](docs/第二轮审阅处理.md)：修正 3 处重复文字，统一 10 处菜单标题及选项译名；现有键累计提出 125 条修订建议。

## 先看对照稿

**[打开汉化英中对照稿（待确认）](ENT_汉化英中对照_待确认.md)**

- 1,028 个英文审阅索引，保留初稿 N 编号，展开为 1,536 条源码显示上下文。
- 981 条现有译文，附对应英文、翻译键名和本轮修订拟译；原始基线保持不变。
- 术语约定、易误译项和待确认范围。
- 另有 1,534 个角色、地点及动作资源候选尚未逐条拟译；当前不宣称已完成完整汉化。

所有拟译均为待确认草案。可以提交 Issue，按 `编号 → 建议译文 → 原因` 提出修改，也可以直接修改对照稿或翻译数据后提交 Pull Request。

## 文件说明

| 文件 | 内容 |
|---|---|
| `ENT_汉化英中对照_待确认.md` | 供人工核对的完整审阅稿 |
| `review-data/proposed-translations.tsv` | 手工拟译词条；部分数字、单位和颜色组合由脚本生成 |
| `review-data/round1-revisions.json` | 首轮及后续累计修订；按编号、翻译键和源码位置记录拟译及核验状态 |
| `review-data/review-id-map.json` | 初稿的固定 N 编号 |
| `review-data/context-catalogue.json` | 逐处显示上下文与全部现有翻译键的审阅目录 |
| `review-data/baseline-translation.ini` | 现有翻译表的审阅基线，不是已补全的安装文件 |
| `review-data/english-candidates.json` | 源码英文候选及其上下文、文件位置 |
| `review-data/baseline-provenance.json` | 固定源码提交、审阅日期及参考文件校验值 |
| `review-data/review-manifest.json` | 对照稿生成统计与文件核验记录 |
| `review-data/build_review.py` | 使用固定源码与基线文件生成对照稿的脚本 |
| `review-data/check_review.py` | 编号、上下文语义、占位符及基线完整性核验 |

## 重新生成对照稿

需要 Python 3.9 或更高版本，以及 Git。脚本使用 Python 标准库，不安装依赖，也不写入游戏目录。

在本仓库根目录执行：

```sh
git clone https://github.com/FIying-Scotsman/GTAV-EnhancedNativeTrainer.git upstream-ent
git -C upstream-ent checkout d1356bcbb96c61ea39e775bd286e51c8adb01ae2
python review-data/build_review.py
python review-data/check_review.py
```

`upstream-ent/` 是本地参照源码目录，不纳入本仓库提交。源码按固定提交核对，防止后续版本变化使译文编号和位置失去对应关系。

修订稿由初稿种子和 `review-data/round1-revisions.json` 的显式修订共同生成。该文件保留原名，累计收录后续勘误，以 `revision` 和逐条 `status` 标明轮次；`before` 始终保留最初拟译或原始翻译基线。修订按固定编号、现有翻译键和源码位置匹配，并验证修订前值；修改初稿种子时也须检查对应修订是否过时。

同一英文可以有不同译文，例如霓虹灯 `Front → 前方`、轮毂 `VehModMenu.Front → 前轮`。**禁止将通用词条表用于运行时全局替换。** 后续接入应使用 `context-catalogue.json` 中的上下文或现有翻译键。核验脚本检查本轮修订的占位符和 GTA 文本控制标记，不代替对所有旧译文的完整安全校核。

## 下一步

- 确认功能术语和常用菜单译文。
- 统一人名、地名及品牌色名的译名。
- 按确认结果补齐翻译文件，并接入遗漏的显示文字。
- 编译后进行游戏内显示与功能验证，再发布安装包。

## 上游与许可

参照项目：[FIying-Scotsman/GTAV-EnhancedNativeTrainer](https://github.com/FIying-Scotsman/GTAV-EnhancedNativeTrainer)。当前审阅基于 ENT 58.0 的固定提交 `d1356bcbb96c61ea39e775bd286e51c8adb01ae2`。

本仓库保留上游项目的 GPL v2 许可证，详见 [LICENSE.md](LICENSE.md)；来源和贡献说明见 [NOTICE.md](NOTICE.md)。本仓库是独立的中文汉化整理项目。
