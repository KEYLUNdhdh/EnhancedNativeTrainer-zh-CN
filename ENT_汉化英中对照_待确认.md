# Enhanced Native Trainer 汉化英中对照（待确认）

> 这是供你审阅的文字稿。没有修改游戏目录中的 translation.ini 或 EnhancedNativeTrainer.asi，没有编译或安装新版修改器。

编制日期：2026-12-05。所有“拟译中文”均为草案，尚未得到你的确认；“当前中文”忠实列出本机文件内容，不表示这些译文都已通过质量审核。

## 怎么审阅

先看“术语约定”和“优先核对的标题”，再按常用菜单看详细表。修改建议可以直接写成“编号 → 新译文”，例如“N0001 → 你认可的中文”；也可以直接改此文档的“拟译中文”列。原文中的编号、单位和按键会保留其功能含义。

## 核对范围与证据

- 本机翻译表：**981 条**；附录逐条列出英文、当前中文和键名。
- 本轮新增界面拟译：**1028 个去重英文词条**，覆盖标题、功能选项、枚举值、时间日期、内饰装修、喷漆及提示文字；同一英文的多处出现合并展示。
- 资源浏览器候选：另检出 **1534 个去重项**，主要为角色人名／模型显示名、传送地点以及动作资源字符串。本轮尚未逐条拟译，见“尚未完成的专名范围”；不计入已完成汉化。
- 源码参照：ENT 58.0，2026-08-04 的提交 `d1356bcbb96c61ea39e775bd286e51c8adb01ae2`。本机 ASI 的文件修改时间也在该日，但时间接近及键名相符不等于二进制与源码逐字节同源证明。
- 源码位置均相对于 `upstream-ent/EnhancedNativeTrainer/src/`，行号来自该固定提交。后续代码接入只在你确认后进行。
- 本机 981 条均已找到对应英文；其中 9 条只存在于参照源码的注释代码中，在附录标作“历史／注释项”，不能据此认定当前游戏里会显示。
- 原文件以 UTF-8 读取。`%d`、`%s`、`%02d` 和 `~HUD_COLOUR_...~` 等格式标记只在审稿表里原样展示，尚未执行替换。
- 这里列出的“新增”指尚未接入翻译的显示文字；部分同词在别的菜单已有翻译键，仍不能自动覆盖这里的硬编码文字。

源码与翻译机制参考：[ENT 58.0 源码快照](https://github.com/FIying-Scotsman/GTAV-EnhancedNativeTrainer/tree/d1356bcbb96c61ea39e775bd286e51c8adb01ae2)、[translation.md](https://github.com/FIying-Scotsman/GTAV-EnhancedNativeTrainer/blob/d1356bcbb96c61ea39e775bd286e51c8adb01ae2/translation.md)。

## 术语约定：请优先确认

| 英文 | 拟用中文 | 说明 |
|---|---|---|
| Airbrake | 穿墙飞行 | 现有“空气刹车”按字面直译，不符合此处自由移动／穿墙功能。 |
| Ragdoll | 布娃娃物理 | 指人物失去主动动作控制后的物理状态。开关应区分“禁止布娃娃”与“触发布娃娃”。 |
| Skin | 角色模型／外观 | 角色选择用“模型”，服装、纹理和已保存搭配用“外观”；武器 Skin 不套用“角色模型”。 |
| Ped / NPC | 行人／非玩家角色 | 通常用“行人”，包含敌人、保镖等非玩家角色，并非仅路边平民。 |
| Prop | 物体／配饰 | 世界物体用“物体”，角色帽子眼镜等用“配饰”，按菜单上下文区分。 |
| Drawable | 款式 | 角色部件的模型款式；Texture 另译“纹理”，两者不混用。 |
| Mech. Only / Mech. + Visual / Mech. + Vis. + Cosmetic | 仅机械部件无损／机械部件＋车身无损／机械部件＋车身＋细节无损 | 拟译，三档对应的具体保护范围仍需按功能实现核对。 |
| Invisibility / Invincibility | 隐身／无敌 | 两项不同功能，译名必须区分。 |
| Radar / Waypoint | 小地图／导航标记 | 这里的 Radar 指 HUD 小地图；Waypoint 指玩家设置的导航点。 |
| Online Skins | 线上模式角色模型 | 表示模型来源；在当前线下修改器中的显示不代表进入线上模式。 |
| Peds Don't Like Weapons | 行人对持枪行为的反应 | 按菜单用途表述，避免机械直译“不喜欢武器”。 |
| Alpha (Opacity) | 不透明度 | 原词 Opacity 指不透明度；数值越高越不透明。表内拟译也应统一为“不透明度”。 |
| Muffled Radio | 收音机低通音效 | 效果术语初拟，需确认游戏里的实际声音变化。 |
| Golden Shower | 金色 | 此处为车辆灯光／烟雾色名，按颜色语境处理。 |
| GTA 专名和品牌色名 | 暂用拟译，不标作官方中文 | 如 Tongva、Richman、Schafter、Feltzer 等，尚未逐一核对游戏官方中文文本。 |

## 优先核对的标题与常用功能

| 编号 | 英文 | 拟译中文 |
|---|---|---|
| N0704 | 3D Marker Options | 3D 标记设置 |
| N0343 | Airbrake Menu Options | 穿墙飞行设置 |
| N0007 | Airbrake Mode | 穿墙飞行模式 |
| N0865 | All Wheels | 全部车轮 |
| N0042 | Animal Skins | 动物模型 |
| N0017 | Animation Types | 动作类型 |
| N0043 | Available Drawables | 可用款式 |
| N0044 | Available Props | 可用配饰 |
| N0045 | Available Textures | 可用纹理 |
| N0047 | Bodyguard Options | 保镖设置 |
| N0048 | Bodyguard Skins | 保镖模型 |
| N0803 | Car Thief Options | 盗车设置 |
| N0705 | Chauffeur To Marker Options | 司机送往标记点设置 |
| N0049 | Choose Bodyguard Weapons | 选择保镖武器 |
| N0862 | Choose Dash Color | 选择仪表台颜色 |
| N0394 | Choose Neon Lights Color | 选择霓虹灯颜色 |
| N0425 | Choose Paint Type | 选择车漆类型 |
| N0761 | Choose Tire Smoke Color | 选择轮胎烟雾颜色 |
| N0863 | Choose Trim Color | 选择内饰饰条颜色 |
| N0426 | Choose Which Part To Paint | 选择喷漆部位 |
| N1028 | Choose Xenon Color | 选择氙气灯颜色 |
| N0972 | Clouds Options | 云层设置 |
| N0925 | Cop Weapons Options | 警察武器设置 |
| N0873 | Custom Engine Power Multiplier | 自定义引擎动力倍率 |
| N0438 | Dirt Level | 脏污程度 |
| N0053 | Drawable # | 款式编号： |
| N0810 | Engine Damage Options | 引擎损坏设置 |
| N0875 | Engine Sounds List | 引擎音效列表 |
| N0610 | Explosions | 爆炸效果 |
| N0018 | Facial Anims | 面部表情动作 |
| N0356 | Freeze Radio to Station | 锁定电台 |
| N0880 | Front Wheels | 前轮 |
| N0817 | Fuel Bar Colour | 油量表颜色 |
| N0818 | Fuel Consumption Options | 燃油消耗设置 |
| N0694 | General Skins | 通用角色模型 |
| N0360 | Hotkey Config | 快捷键设置 |
| N0362 | HUD Settings Options | HUD 显示设置 |
| N0864 | Interior Colors | 内饰颜色 |
| N0664 | Jedi Powers Options | 绝地原力设置 |
| N0460 | Liveries | 涂装 |
| N0931 | Livery | 涂装 |
| N0061 | Mark On Map Options | 地图标记设置 |
| N0365 | Miscellaneous Options | 杂项设置 |
| N0397 | Neon Lights | 霓虹灯 |
| N0625 | New Object Options | 新物体设置 |
| N0064 | NPC Skins | 行人模型 |
| N0626 | Object Categories | 物体类别 |
| N0627 | Object Options | 物体设置 |
| N0602 | Object Placement | 物体摆放 |
| N0628 | Objects | 对象 |
| N0695 | Online NPC Skins | 线上模式行人模型 |
| N0065 | Online Skins | 线上模式角色模型 |
| N0494 | Paint Fade | 漆面褪色 |
| N0375 | Pause Menu Settings Options | 暂停菜单设置 |
| N0032 | Peds Angry Options | 行人攻击性设置 |
| N0944 | Peds Don't Like Weapons Options | 行人对持枪行为的反应设置 |
| N0033 | Peds Weapons Options | 行人武器设置 |
| N0034 | People Effects | 行人效果 |
| N0376 | Phone Bill Options | 手机话费设置 |
| N0378 | Phone Settings Options | 手机设置 |
| N0068 | Pistol 50 | .50 口径手枪 |
| N0762 | Plane Bomb Options | 飞机投弹设置 |
| N0379 | Play Scripted Music | 播放脚本配乐 |
| N0021 | Player Anims | 玩家动作 |
| N0676 | Player Appearance | 玩家外观 |
| N0678 | Player Data | 玩家数据 |
| N0680 | Player Movement Speed Options | 玩家移动速度设置 |
| N0681 | Player Options | 玩家设置 |
| N0696 | Player Skin Options | 玩家模型设置 |
| N0069 | Player Skins | 玩家模型 |
| N0682 | Power Punch Options | 超级重拳设置 |
| N0684 | Prison Break Options | 越狱玩法设置 |
| N0070 | Prop Categories | 配饰类别 |
| N0071 | Prop Item # | 配饰编号： |
| N0382 | Radio Settings Options | 收音机设置 |
| N0686 | Ragdoll Options | 布娃娃物理设置 |
| N0506 | Random Colour | 随机颜色 |
| N0888 | Rear Wheels | 后轮 |
| N0843 | RGB Settings | RGB 颜色设置 |
| N0844 | Road Laws Options | 交通规则设置 |
| N0075 | Saved Bodyguards | 已保存的保镖 |
| N0512 | Saved Colour Sets | 已保存配色 |
| N0629 | Saved Object Sets | 已保存的对象集 |
| N0699 | Saved Skins | 已保存模型 |
| N0845 | Saved Vehicles | 已保存的载具 |
| N0947 | Saved Weapons | 已保存的武器 |
| N0022 | Scenarios | 情景动作 |
| N0383 | Screen Filters | 画面滤镜 |
| N0846 | Seat Options | 座位设置 |
| N0750 | Set Time To | 设定时间 |
| N0700 | Skin Categories | 模型类别 |
| N0076 | Skin Details | 外观细节 |
| N0077 | Slot | 部件槽位 |
| N0635 | Spawned Instances | 已生成实例 |
| N0848 | Speed And Altitude Options | 速度与高度显示设置 |
| N0849 | Speed Limit Options | 限速设置 |
| N0706 | Teleport Locations | 传送地点 |
| N0078 | Texture # | 纹理编号： |
| N0755 | Time Options | 时间设置 |
| N0756 | Time Settings | 时间设置 |
| N0388 | Trainer Menu Colors | 修改器菜单配色 |
| N0389 | Trainer Options | 修改器设置 |
| N0390 | Use Phone While On Bike Options | 骑摩托时使用手机的设置 |
| N0855 | Vehicle Categories | 载具类别 |
| N0856 | Vehicle Control Options | 车辆操控设置 |
| N0039 | Vehicle Effects | 车辆效果 |
| N0857 | Vehicle Indicators Options | 车辆转向灯设置 |
| N0895 | Vehicle Mod Options | 载具改装设置 |
| N0896 | Vehicle Mods | 载具改装 |
| N0858 | Vehicle Options | 车辆设置 |
| N0859 | Vehicle Tracking Options | 车辆追踪设置 |
| N0392 | View Cutscene | 观看过场动画 |
| N0690 | Wanted Fugitive Options | 通缉与逃亡设置 |
| N0693 | Wanted Level Settings Options | 通缉等级设置 |
| N0958 | Weapon Categories | 武器类别 |
| N0959 | Weapon Options | 武器设置 |
| N1023 | Weather Options | 天气设置 |
| N1024 | Weather Settings | 天气设置 |
| N1026 | World Options | 世界设置 |

## 新增拟译明细

以下按菜单分组；“位置”列给出第一处源码位置。同词在多处出现时附出现次数。“中文初拟”包含尚待你决定的术语和专名，不应直接视作官方译名。

### 瞄准与 ESP（5 项）

| 编号 | 英文原文 | 拟译中文 | 位置／出现次数 |
|---|---|---|---|
| N0001 | Head | 头部 | `features/aimbot_esp.h:39` |
| N0002 | Nearest Crosshair | 最靠近准星 | `features/aimbot_esp.h:16` |
| N0003 | Neck | 颈部 | `features/aimbot_esp.h:39` |
| N0004 | OFF | 关闭 | `features/aimbot_esp.h:15`，共 36 处 |
| N0005 | Pelvis | 骨盆 | `features/aimbot_esp.h:39` |

### 穿墙飞行（10 项）

| 编号 | 英文原文 | 拟译中文 | 位置／出现次数 |
|---|---|---|---|
| N0006 | A - Toggle Move Speed | A－切换移动速度 | `features/airbrake.cpp:231` |
| N0007 | Airbrake Mode | 穿墙飞行模式 | `features/airbrake.cpp:62` |
| N0008 | B - Toggle Frozen Time | B－切换时间冻结 | `features/airbrake.cpp:232`，共 2 处 |
| N0009 | Default Controller Input: | 默认手柄按键： | `features/airbrake.cpp:228`，共 2 处 |
| N0010 | Fast | 快速 | `features/airbrake.cpp:209`，共 2 处 |
| N0011 | H - Toggle This Help | H－显示／隐藏操作说明 | `features/airbrake.cpp:226`，共 2 处 |
| N0012 | Shift - Toggle Move Speed | Shift－切换移动速度 | `features/airbrake.cpp:224` |
| N0013 | Slow | 慢速 | `features/airbrake.cpp:206`，共 2 处 |
| N0014 | T - Toggle Frozen Time | T－切换时间冻结 | `features/airbrake.cpp:225`，共 2 处 |
| N0015 | Very Fast | 极快 | `features/airbrake.cpp:212`，共 2 处 |

### 动作与情景（7 项）

| 编号 | 英文原文 | 拟译中文 | 位置／出现次数 |
|---|---|---|---|
| N0016 | Animal Scenarios | 动物情景动作 | `features/anims.cpp:4083` |
| N0017 | Animation Types | 动作类型 | `features/anims.cpp:3931` |
| N0018 | Facial Anims | 面部表情动作 | `features/anims.cpp:3850` |
| N0019 | Human Scenarios | 人物情景动作 | `features/anims.cpp:4078` |
| N0020 | Movement Clipsets | 行走动作组 | `features/anims.cpp:4169` |
| N0021 | Player Anims | 玩家动作 | `features/anims.cpp:3853` |
| N0022 | Scenarios | 情景动作 | `features/anims.cpp:4125` |

### 区域效果（17 项）

| 编号 | 英文原文 | 拟译中文 | 位置／出现次数 |
|---|---|---|---|
| N0023 | Advanced | 高级 | `features/area_effect.h:46` |
| N0024 | Countryside | 乡村风格 | `features/area_effect.h:160` |
| N0025 | Custom Weapon | 自定义武器 | `features/area_effect.cpp:1546`，共 4 处 |
| N0026 | Explosives | 爆炸物 | `features/area_effect.h:160` |
| N0027 | Gangsta | 帮派风格 | `features/area_effect.h:160` |
| N0028 | Heavy | 重型武器 | `features/area_effect.h:160` |
| N0029 | Melee | 近战武器 | `features/area_effect.h:160`，共 2 处 |
| N0030 | Only Men Are Angry | 仅男性具有攻击性 | `features/area_effect.cpp:116` |
| N0031 | Only Women Are Angry | 仅女性具有攻击性 | `features/area_effect.cpp:116` |
| N0032 | Peds Angry Options | 行人攻击性设置 | `features/area_effect.cpp:422` |
| N0033 | Peds Weapons Options | 行人武器设置 | `features/area_effect.cpp:464` |
| N0034 | People Effects | 行人效果 | `features/area_effect.cpp:288` |
| N0035 | Random (all weapons) | 随机（所有武器） | `features/area_effect.h:160` |
| N0036 | Rifles | 步枪 | `features/area_effect.h:160` |
| N0037 | Simple | 简单 | `features/area_effect.h:46` |
| N0038 | Small Arms | 轻型枪械 | `features/area_effect.h:160` |
| N0039 | Vehicle Effects | 车辆效果 | `features/area_effect.cpp:385` |

### 保镖与角色外观（41 项）

| 编号 | 英文原文 | 拟译中文 | 位置／出现次数 |
|---|---|---|---|
| N0040 | Accessory | 配饰 | `features/bodyguards.cpp:187`，共 2 处 |
| N0041 | Always | 始终 | `features/bodyguards.cpp:144`，共 8 处 |
| N0042 | Animal Skins | 动物模型 | `features/bodyguards.cpp:1345`，共 2 处 |
| N0043 | Available Drawables | 可用款式 | `features/bodyguards.cpp:343`，共 2 处 |
| N0044 | Available Props | 可用配饰 | `features/bodyguards.cpp:524`，共 2 处 |
| N0045 | Available Textures | 可用纹理 | `features/bodyguards.cpp:283`，共 4 处 |
| N0046 | Badges | 徽章 | `features/bodyguards.cpp:189`，共 2 处 |
| N0047 | Bodyguard Options | 保镖设置 | `features/bodyguards.cpp:2342` |
| N0048 | Bodyguard Skins | 保镖模型 | `features/bodyguards.cpp:1043` |
| N0049 | Choose Bodyguard Weapons | 选择保镖武器 | `features/bodyguards.cpp:1443` |
| N0050 | Chop | 小查 | `features/bodyguards.cpp:155`，共 2 处 |
| N0051 | Circle Around Leader | 环绕队长 | `features/bodyguards.cpp:136` |
| N0052 | Default | 默认 | `features/bodyguards.cpp:135`，共 7 处 |
| N0053 | Drawable # | 款式编号： | `features/bodyguards.cpp:333`，共 2 处 |
| N0054 | Earrings | 耳饰 | `features/bodyguards.cpp:206`，共 2 处 |
| N0055 | Enter Name Manually | 手动输入名称 | `features/bodyguards.cpp:751`，共 32 处 |
| N0056 | German Shepherd | 德国牧羊犬 | `features/bodyguards.cpp:156`，共 2 处 |
| N0057 | Glasses | 眼镜 | `features/bodyguards.cpp:204`，共 2 处 |
| N0058 | Husky | 哈士奇 | `features/bodyguards.cpp:157`，共 2 处 |
| N0059 | Legs | 下装 | `features/bodyguards.cpp:179`，共 2 处 |
| N0060 | Line With Leader At Center | 横排（队长居中） | `features/bodyguards.cpp:137` |
| N0061 | Mark On Map Options | 地图标记设置 | `features/bodyguards.cpp:1452` |
| N0062 | Mountain Lion | 美洲狮 | `features/bodyguards.cpp:158`，共 2 处 |
| N0063 | Never | 从不 | `features/bodyguards.cpp:144`，共 4 处 |
| N0064 | NPC Skins | 行人模型 | `features/bodyguards.cpp:1317` |
| N0065 | Online Skins | 线上模式角色模型 | `features/bodyguards.cpp:1331` |
| N0066 | Panther | 黑豹 | `features/bodyguards.cpp:159`，共 2 处 |
| N0067 | Pistol .50 | .50 口径手枪 | `features/bodyguards.cpp:592`，共 2 处 |
| N0068 | Pistol 50 | .50 口径手枪 | `features/bodyguards.cpp:593`，共 2 处 |
| N0069 | Player Skins | 玩家模型 | `features/bodyguards.cpp:1303` |
| N0070 | Prop Categories | 配饰类别 | `features/bodyguards.cpp:572`，共 2 处 |
| N0071 | Prop Item # | 配饰编号： | `features/bodyguards.cpp:514`，共 2 处 |
| N0072 | Random | 随机 | `features/bodyguards.cpp:1066`，共 16 处 |
| N0073 | Retriever | 寻回犬 | `features/bodyguards.cpp:160`，共 2 处 |
| N0074 | Saved Bodyguard | 已保存的保镖 | `features/bodyguards.cpp:768` |
| N0075 | Saved Bodyguards | 已保存的保镖 | `features/bodyguards.cpp:940` |
| N0076 | Skin Details | 外观细节 | `features/bodyguards.cpp:414`，共 2 处 |
| N0077 | Slot | 部件槽位 | `features/bodyguards.cpp:406`，共 4 处 |
| N0078 | Texture # | 纹理编号： | `features/bodyguards.cpp:274`，共 4 处 |
| N0079 | Top | 上衣 | `features/bodyguards.cpp:177`，共 2 处 |
| N0080 | When Menu Is Open | 仅菜单打开时 | `features/bodyguards.cpp:144` |

### 司机与自动驾驶（4 项）

| 编号 | 英文原文 | 拟译中文 | 位置／出现次数 |
|---|---|---|---|
| N0081 | Careful Driver | 谨慎驾驶 | `features/drive_to_marker.h:50` |
| N0082 | Careless Driver | 激进驾驶 | `features/drive_to_marker.h:49` |
| N0083 | Prioritise Shortcuts | 优先走捷径 | `features/drive_to_marker.h:51` |
| N0084 | Straight To Target | 直奔目标 | `features/drive_to_marker.h:52` |

### 菜单配色（13 项）

| 编号 | 英文原文 | 拟译中文 | 位置／出现次数 |
|---|---|---|---|
| N0085 | Active Item Box | 选中项背景 | `ui_support/entcolor.cpp:66` |
| N0086 | Active Item Text | 选中项文字 | `ui_support/entcolor.cpp:65` |
| N0087 | Alpha (Opacity) | 不透明度 | `ui_support/entcolor.cpp:78` |
| N0088 | Empty Wanted Star | 未点亮通缉星 | `ui_support/entcolor.cpp:70` |
| N0089 | Filled Wanted Star | 已点亮通缉星 | `ui_support/entcolor.cpp:69` |
| N0090 | Item Box | 菜单项背景 | `ui_support/entcolor.cpp:64` |
| N0091 | Item Text | 菜单项文字 | `ui_support/entcolor.cpp:63` |
| N0092 | Locked List Item | 锁定的列表选项 | `ui_support/entcolor.cpp:67` |
| N0093 | Preview Image Borders | 预览图边框 | `ui_support/entcolor.cpp:72` |
| N0094 | Symbol When Sub-Menu Exists | 子菜单指示符 | `ui_support/entcolor.cpp:71` |
| N0095 | Title Box | 标题背景 | `ui_support/entcolor.cpp:62` |
| N0096 | Title Text | 标题文字 | `ui_support/entcolor.cpp:61` |
| N0097 | Unlocked List Item | 未锁定的列表选项 | `ui_support/entcolor.cpp:68` |

### 燃油系统（11 项）

| 编号 | 英文原文 | 拟译中文 | 位置／出现次数 |
|---|---|---|---|
| N0098 | Above Radar | 小地图上方 | `features/fuel.h:95` |
| N0099 | Below Radar | 小地图下方 | `features/fuel.h:95` |
| N0100 | Everywhere | 始终显示 | `features/fuel.h:106` |
| N0101 | HOLD LEFT MOUSE BUTTON TO REFUEL | 按住鼠标左键加油 | `features/fuel.cpp:698` |
| N0102 | If Phone In Hand Only | 仅拿出手机时 | `features/fuel.h:106` |
| N0103 | NO | 否 | `features/fuel.h:13`，共 2 处 |
| N0104 | On Radar Only | 仅在小地图上显示 | `features/fuel.h:106` |
| N0105 | On The Left Of Radar | 小地图左侧 | `features/fuel.h:95` |
| N0106 | On The Right Of Radar | 小地图右侧 | `features/fuel.h:95` |
| N0107 | PRESS 'E' TO REFUEL | 按 E 加油 | `features/fuel.cpp:544` |
| N0108 | PRESS 'S' TO STOP REFUELING | 按 S 停止加油 | `features/fuel.cpp:555` |

### 快捷键（53 项）

| 编号 | 英文原文 | 拟译中文 | 位置／出现次数 |
|---|---|---|---|
| N0109 | Add Nearest Ped As Bodyguard | 将最近的 NPC 添加为保镖 | `features/hotkeys.h:147` |
| N0110 | Change Seat | 切换座位 | `features/hotkeys.h:135` |
| N0111 | Clean Car | 清洁车辆 | `features/hotkeys.h:105` |
| N0112 | Clear Props | 清除配饰 | `features/hotkeys.h:142` |
| N0113 | Dismiss All Bodyguards | 解散所有保镖 | `features/hotkeys.h:148` |
| N0114 | Doors Locked | 车门已上锁 | `features/hotkeys.h:134` |
| N0115 | Driver Window Roll | 升降驾驶座车窗 | `features/hotkeys.h:129` |
| N0116 | Drop Bomb | 投放炸弹 | `features/hotkeys.h:151` |
| N0117 | Drop Mine [HK + 1-6] | 投放地雷［热键＋1～6］ | `features/hotkeys.h:156` |
| N0118 | Enter Damaged Vehicle | 进入受损载具 | `features/hotkeys.h:143` |
| N0119 | Explode All Vehicles | 引爆所有车辆 | `features/hotkeys.h:123` |
| N0120 | Fill Ammo | 补满弹药 | `features/hotkeys.h:114` |
| N0121 | Fire Mode | 射击模式 | `features/hotkeys.h:144` |
| N0122 | Fix Car | 修理车辆 | `features/hotkeys.h:104` |
| N0123 | Flip A Vehicle | 将车辆翻正 | `features/hotkeys.h:124` |
| N0124 | Give All Weapons | 给予所有武器 | `features/hotkeys.h:132` |
| N0125 | Half Normal Motion (Hold Key) | 半速运行（按住） | `features/hotkeys.h:119` |
| N0126 | Heal Player | 恢复玩家生命值 | `features/hotkeys.h:106`，共 2 处 |
| N0127 | Interior Light | 车内灯 | `features/hotkeys.h:130` |
| N0128 | Kill All Nearby Peds | 杀死附近所有行人 | `features/hotkeys.h:122` |
| N0129 | Kill Engine | 关闭引擎 | `features/hotkeys.h:128` |
| N0130 | Mini Map Size | 小地图大小 | `features/hotkeys.h:145` |
| N0131 | Muffled Radio | 收音机低通音效 | `features/hotkeys.h:149` |
| N0132 | Next Radio Track | 下一首电台曲目 | `features/hotkeys.h:115` |
| N0133 | Nitrous (Hold Key) | 氮气加速（按住） | `features/hotkeys.h:150` |
| N0134 | No Function | 未分配功能 | `features/hotkeys.h:103` |
| N0135 | Normal Motion (Hold Key) | 正常速度（按住） | `features/hotkeys.h:120` |
| N0136 | Police Lights | 警灯 | `features/hotkeys.h:152` |
| N0137 | Remove Waypoint Marker | 清除导航标记 | `features/hotkeys.h:141` |
| N0138 | Replay Last Anim | 重播上一个动作 | `features/hotkeys.h:108` |
| N0139 | Reset Wanted | 清除通缉 | `features/hotkeys.h:107` |
| N0140 | Search Light | 探照灯 | `features/hotkeys.h:131` |
| N0141 | Slow Motion (Hold Key) | 慢动作（按住） | `features/hotkeys.h:118` |
| N0142 | Spawn Bodyguard | 生成保镖 | `features/hotkeys.h:146` |
| N0143 | Spawn Saved Vehicle | 生成已保存载具 | `features/hotkeys.h:154` |
| N0144 | Spawn Vehicle Manually | 手动输入载具名称生成 | `features/hotkeys.h:155` |
| N0145 | Speed Limiter | 限速器 | `features/hotkeys.h:125` |
| N0146 | Teleport To Last Veh | 传送到上一辆载具 | `features/hotkeys.h:112` |
| N0147 | Teleport To Marker | 传送至标记点 | `features/hotkeys.h:109` |
| N0148 | Teleport To Mission Marker | 传送到任务标记 | `features/hotkeys.h:110` |
| N0149 | Teleport To Vehicle As Passenger | 传送到车辆乘客座 | `features/hotkeys.h:111` |
| N0150 | Toggle Burnout | 切换烧胎 | `features/hotkeys.h:138` |
| N0151 | Toggle Global Game Speed | 切换整体游戏速度 | `features/hotkeys.h:136` |
| N0152 | Toggle Handbrake | 切换手刹 | `features/hotkeys.h:137` |
| N0153 | Toggle Invincibility | 切换无敌 | `features/hotkeys.h:126` |
| N0154 | Toggle Invisibility | 切换隐身 | `features/hotkeys.h:113` |
| N0155 | Toggle Night Vision | 切换夜视 | `features/hotkeys.h:116` |
| N0156 | Toggle Thermal Vision | 切换热成像 | `features/hotkeys.h:117` |
| N0157 | Toggle Traction Control | 切换牵引力控制 | `features/hotkeys.h:140` |
| N0158 | Toggle Vehicle Alarm | 切换载具警报 | `features/hotkeys.h:139` |
| N0159 | Toggle Vision For Sniper Rifles | 切换狙击枪视觉模式 | `features/hotkeys.h:133` |
| N0160 | Vehicle Extra Power (Hold Key) | 车辆动力增强（按住） | `features/hotkeys.h:121` |
| N0161 | Wanted Level [HK + 0-5] | 通缉等级［热键＋0～5］ | `features/hotkeys.h:159` |

### 室内场景与装修（171 项）

| 编号 | 英文原文 | 拟译中文 | 位置／出现次数 |
|---|---|---|---|
| N0162 | Auto Shop | 改装铺 | `features/interior_customization.cpp:133` |
| N0163 | Autoshop: Arcadius Business Centre | 改装铺：阿卡狄奥斯商业中心 | `features/interior_customization.cpp:38`，共 2 处 |
| N0164 | Autoshop: Lombank West | 改装铺：朗邦银行西部 | `features/interior_customization.cpp:40`，共 2 处 |
| N0165 | Autoshop: Maze Bank Building | 改装铺：花园银行大楼 | `features/interior_customization.cpp:39`，共 2 处 |
| N0166 | Autoshop: Maze Bank West | 改装铺：花园银行西部 | `features/interior_customization.cpp:41`，共 2 处 |
| N0167 | Bar Content | 吧台陈设 | `features/interior_customization.cpp:689` |
| N0168 | Basement Pump | 地下室泵机 | `features/interior_customization.cpp:250` |
| N0169 | Basic | 基础 | `features/interior_customization.cpp:140`，共 2 处 |
| N0170 | Bedroom | 卧室 | `features/interior_customization.cpp:121` |
| N0171 | Bedroom Blinds | 卧室百叶窗 | `features/interior_customization.cpp:130` |
| N0172 | Bedroom Clutter | 卧室杂物 | `features/interior_customization.cpp:127` |
| N0173 | Bedroom Style | 卧室风格 | `features/interior_customization.cpp:124` |
| N0174 | Biker Clubhouse (1 Floor) | 摩托帮会所（单层） | `features/interior_customization.cpp:34`，共 2 处 |
| N0175 | Biker Clubhouse (2 Floors) | 摩托帮会所（双层） | `features/interior_customization.cpp:35`，共 2 处 |
| N0176 | Birthday Decorations | 生日装饰 | `features/interior_customization.cpp:543`，共 3 处 |
| N0177 | Blocked | 封闭 | `features/interior_customization.cpp:184` |
| N0178 | Blocked Gun Range | 封闭射击场 | `features/interior_customization.cpp:187` |
| N0179 | Blocked Section | 封闭区域 | `features/interior_customization.cpp:187` |
| N0180 | Booze | 酒水 | `features/interior_customization.cpp:680` |
| N0181 | Branded | 品牌风格 | `features/interior_customization.cpp:248` |
| N0182 | Bunker | 地堡 | `features/interior_customization.cpp:33`，共 2 处 |
| N0183 | Cat | 猫 | `features/interior_customization.cpp:488`，共 2 处 |
| N0184 | Chair | 椅子 | `features/interior_customization.cpp:720` |
| N0185 | Christmas Decorations | 圣诞节装饰 | `features/interior_customization.cpp:540`，共 3 处 |
| N0186 | Closed | 关闭 | `features/interior_customization.cpp:131`，共 2 处 |
| N0187 | Club Name | 夜总会名称 | `features/interior_customization.cpp:675` |
| N0188 | Club Style | 夜总会风格 | `features/interior_customization.cpp:665` |
| N0189 | Clutter | 杂物 | `features/interior_customization.cpp:98`，共 2 处 |
| N0190 | Coastal | 海岸风格 | `features/interior_customization.cpp:483` |
| N0191 | Cocaine Warehouse | 可卡因仓库 | `features/interior_customization.cpp:48`，共 2 处 |
| N0192 | Counterfeit Cash Factory | 假钞工厂 | `features/interior_customization.cpp:49`，共 2 处 |
| N0193 | Crane | 起重机 | `features/interior_customization.cpp:136` |
| N0194 | Crew Emblem | 帮会徽章 | `features/interior_customization.cpp:101` |
| N0195 | Deco | 装饰艺术 | `features/interior_customization.cpp:483` |
| N0196 | Decor | 室内装潢 | `features/interior_customization.cpp:476` |
| N0197 | Decoration | 装饰 | `features/interior_customization.cpp:212` |
| N0198 | Delivery Truck | 送货卡车 | `features/interior_customization.cpp:691` |
| N0199 | Desk | 书桌 | `features/interior_customization.cpp:721` |
| N0200 | Disabled | 关闭 | `features/interior_customization.cpp:87`，共 6 处 |
| N0201 | DJ Booth | DJ 台 | `features/interior_customization.cpp:671`，共 2 处 |
| N0202 | Document Forgery Office | 证件伪造办公室 | `features/interior_customization.cpp:50`，共 2 处 |
| N0203 | Dog | 狗 | `features/interior_customization.cpp:488` |
| N0204 | Doomsday Facility | 末日豪劫设施 | `features/interior_customization.cpp:31` |
| N0205 | Doomsday Heist Facility | 末日豪劫设施 | `features/interior_customization.cpp:74` |
| N0206 | Drills | 电钻 | `features/interior_customization.cpp:729` |
| N0207 | Dry Ice | 干冰烟雾 | `features/interior_customization.cpp:690` |
| N0208 | Easel | 画架 | `features/interior_customization.cpp:721` |
| N0209 | Empty | 空置 | `features/interior_customization.cpp:125` |
| N0210 | Enabled | 启用 | `features/interior_customization.cpp:87`，共 6 处 |
| N0211 | Equipment Setup | 设备布置 | `features/interior_customization.cpp:686` |
| N0212 | Equipment Upgrade | 设备升级 | `features/interior_customization.cpp:687` |
| N0213 | Firepit | 户外火盆 | `features/interior_customization.cpp:537`，共 3 处 |
| N0214 | Floor | 地板 | `features/interior_customization.cpp:142`，共 2 处 |
| N0215 | Floor Decoration | 地板装饰 | `features/interior_customization.cpp:145` |
| N0216 | Furnishing | 家具陈设 | `features/interior_customization.cpp:215` |
| N0217 | Furniture | 家具 | `features/interior_customization.cpp:536`，共 3 处 |
| N0218 | Glass Cutter | 玻璃切割器 | `features/interior_customization.cpp:730` |
| N0219 | Graphics | 装饰图案 | `features/interior_customization.cpp:78` |
| N0220 | Gun Locker | 武器柜 | `features/interior_customization.cpp:189`，共 2 处 |
| N0221 | Gun Range | 射击场 | `features/interior_customization.cpp:186` |
| N0222 | Gun Schematics | 武器设计图 | `features/interior_customization.cpp:192` |
| N0223 | Hacking Device | 骇入设备 | `features/interior_customization.cpp:717` |
| N0224 | Halloween Decorations | 万圣节装饰 | `features/interior_customization.cpp:542`，共 3 处 |
| N0225 | Hangar | 机库 | `features/interior_customization.cpp:32`，共 2 处 |
| N0226 | Hangar Lighting | 机库照明 | `features/interior_customization.cpp:150` |
| N0227 | Hazmat Suits | 防化服 | `features/interior_customization.cpp:731` |
| N0228 | IAA | IAA（国际事务局） | `features/interior_customization.cpp:84` |
| N0229 | Kortz Center: Exhibition Basement | 科尔兹中心：地下展厅 | `features/interior_customization.cpp:771`，共 2 处 |
| N0230 | Kortz Center: Exhibition Room | 科尔兹中心：展厅 | `features/interior_customization.cpp:763`，共 2 处 |
| N0231 | Kortz Center: Loading Bay Tunnel | 科尔兹中心：装卸区隧道 | `features/interior_customization.cpp:755`，共 2 处 |
| N0232 | Kortz Center: Sewers Access | 科尔兹中心：下水道入口 | `features/interior_customization.cpp:747`，共 2 处 |
| N0233 | Lighting | 照明 | `features/interior_customization.cpp:329` |
| N0234 | Los Santos Loft | 洛圣都阁楼风格 | `features/interior_customization.cpp:477` |
| N0235 | Lounge | 休息室 | `features/interior_customization.cpp:92` |
| N0236 | Lunar New Year Decorations | 农历新年装饰 | `features/interior_customization.cpp:541`，共 3 处 |
| N0237 | Mail Suits | 邮差制服 | `features/interior_customization.cpp:732` |
| N0238 | Main Shell | 主体室内场景 | `features/interior_customization.cpp:77`，共 2 处 |
| N0239 | Manhole Cover | 井盖 | `features/interior_customization.cpp:739` |
| N0240 | Mansion Art Studio | 豪宅艺术工作室 | `features/interior_customization.cpp:712` |
| N0241 | Mansion: Garage | 豪宅：车库 | `features/interior_customization.cpp:552`，共 3 处 |
| N0242 | Mansion: Richman Villa | 豪宅：里奇曼别墅 | `features/interior_customization.cpp:56` |
| N0243 | Mansion: The Tongva Estate | 豪宅：通瓦庄园 | `features/interior_customization.cpp:58` |
| N0244 | Mansion: The Vinewood Residence | 豪宅：好麦坞公馆 | `features/interior_customization.cpp:57` |
| N0245 | Mansion: Vault | 豪宅：金库 | `features/interior_customization.cpp:553`，共 3 处 |
| N0246 | Meth Lab | 冰毒实验室 | `features/interior_customization.cpp:46`，共 2 处 |
| N0247 | Military Weapons | 军用武器 | `features/interior_customization.cpp:733` |
| N0248 | Mod Booth | 改装工位 | `features/interior_customization.cpp:218` |
| N0249 | Modern | 现代 | `features/interior_customization.cpp:125`，共 2 处 |
| N0250 | Murals | 壁画 | `features/interior_customization.cpp:205` |
| N0251 | Neutral | 中性 | `features/interior_customization.cpp:154`，共 2 处 |
| N0252 | Nightclub | 夜总会 | `features/interior_customization.cpp:59`，共 2 处 |
| N0253 | None | 无 | `features/interior_customization.cpp:84`，共 28 处 |
| N0254 | Normal | 普通 | `features/interior_customization.cpp:77`，共 7 处 |
| N0255 | Numbering Style | 编号样式 | `features/interior_customization.cpp:336` |
| N0256 | Office | 办公室 | `features/interior_customization.cpp:139`，共 2 处 |
| N0257 | Office Garage: Arcadius Business Centre | 办公室车库：阿卡狄奥斯商业中心 | `features/interior_customization.cpp:42`，共 2 处 |
| N0258 | Office Garage: Lombank West | 办公室车库：朗邦银行西部 | `features/interior_customization.cpp:44`，共 2 处 |
| N0259 | Office Garage: Maze Bank Building | 办公室车库：花园银行大楼 | `features/interior_customization.cpp:43`，共 2 处 |
| N0260 | Office Garage: Maze Bank West | 办公室车库：花园银行西部 | `features/interior_customization.cpp:45`，共 2 处 |
| N0261 | Open | 打开 | `features/interior_customization.cpp:131`，共 2 处 |
| N0262 | Orbital Cannon | 天基炮 | `features/interior_customization.cpp:86` |
| N0263 | Pattern | 花纹 | `features/interior_customization.cpp:482` |
| N0264 | Pattern Tint | 花纹色调 | `features/interior_customization.cpp:485` |
| N0265 | Pet | 宠物 | `features/interior_customization.cpp:487` |
| N0266 | Player | 玩家 | `features/interior_customization.cpp:102`，共 2 处 |
| N0267 | Playing Card | 扑克牌 | `features/interior_customization.cpp:728` |
| N0268 | Pop Art | 波普艺术 | `features/interior_customization.cpp:483` |
| N0269 | Premier | 豪华风格 | `features/interior_customization.cpp:93`，共 2 处 |
| N0270 | Present | 已设置 | `features/interior_customization.cpp:187`，共 5 处 |
| N0271 | Prestige | 尊贵风格 | `features/interior_customization.cpp:93`，共 2 处 |
| N0272 | Private Room | 私人房间 | `features/interior_customization.cpp:535`，共 3 处 |
| N0273 | Railings | 栏杆 | `features/interior_customization.cpp:538`，共 3 处 |
| N0274 | Richman Villa | 里奇曼别墅 | `features/interior_customization.cpp:531` |
| N0275 | Rustic | 乡村风格 | `features/interior_customization.cpp:484` |
| N0276 | Safari | 狩猎风格 | `features/interior_customization.cpp:484` |
| N0277 | San Andreas Coastal | 圣安地列斯海岸风格 | `features/interior_customization.cpp:478` |
| N0278 | Screen | 屏幕 | `features/interior_customization.cpp:688` |
| N0279 | Security | 安保 | `features/interior_customization.cpp:180` |
| N0280 | Security Room | 安保室 | `features/interior_customization.cpp:89` |
| N0281 | Security Upgrade | 安保升级 | `features/interior_customization.cpp:685` |
| N0282 | Set | 布置 | `features/interior_customization.cpp:177` |
| N0283 | Shutters | 百叶窗 | `features/interior_customization.cpp:539`，共 3 处 |
| N0284 | Sleeping Quarters | 卧室 | `features/interior_customization.cpp:95` |
| N0285 | Standard | 标准 | `features/interior_customization.cpp:178`，共 4 处 |
| N0286 | Stealth Weapons | 潜行武器 | `features/interior_customization.cpp:734` |
| N0287 | Street Weapons | 街头武器 | `features/interior_customization.cpp:735` |
| N0288 | Style | 风格 | `features/interior_customization.cpp:174`，共 2 处 |
| N0289 | Subtle | 素雅风格 | `features/interior_customization.cpp:484` |
| N0290 | Tactical Gear | 战术装备 | `features/interior_customization.cpp:736` |
| N0291 | The Tongva Estate | 通瓦庄园 | `features/interior_customization.cpp:632` |
| N0292 | The Vinewood Residence | 好麦坞公馆 | `features/interior_customization.cpp:582` |
| N0293 | Theme | 主题 | `features/interior_customization.cpp:322` |
| N0294 | Thermite | 铝热剂 | `features/interior_customization.cpp:737` |
| N0295 | Tint 1 | 色调 1 | `features/interior_customization.cpp:154` |
| N0296 | Tint 2 | 色调 2 | `features/interior_customization.cpp:154` |
| N0297 | Tint 3 | 色调 3 | `features/interior_customization.cpp:155` |
| N0298 | Tint 4 | 色调 4 | `features/interior_customization.cpp:155` |
| N0299 | Tint 5 | 色调 5 | `features/interior_customization.cpp:155` |
| N0300 | Tint 6 | 色调 6 | `features/interior_customization.cpp:156` |
| N0301 | Tint 7 | 色调 7 | `features/interior_customization.cpp:156` |
| N0302 | Tint 8 | 色调 8 | `features/interior_customization.cpp:156` |
| N0303 | Tint 9 | 色调 9 | `features/interior_customization.cpp:157` |
| N0304 | Tracker | 追踪器 | `features/interior_customization.cpp:738` |
| N0305 | Traditional | 传统 | `features/interior_customization.cpp:125`，共 2 处 |
| N0306 | Traditional Lights | 传统灯具 | `features/interior_customization.cpp:694` |
| N0307 | Trophy | 奖杯 | `features/interior_customization.cpp:83` |
| N0308 | Trophy 1 | 奖杯 1 | `features/interior_customization.cpp:695` |
| N0309 | Trophy 10 | 奖杯 10 | `features/interior_customization.cpp:703` |
| N0310 | Trophy 11 | 奖杯 11 | `features/interior_customization.cpp:704` |
| N0311 | Trophy 2 | 奖杯 2 | `features/interior_customization.cpp:696` |
| N0312 | Trophy 3 | 奖杯 3 | `features/interior_customization.cpp:697` |
| N0313 | Trophy 4 | 奖杯 4 | `features/interior_customization.cpp:698` |
| N0314 | Trophy 5 | 奖杯 5 | `features/interior_customization.cpp:699` |
| N0315 | Trophy 7 | 奖杯 7 | `features/interior_customization.cpp:700` |
| N0316 | Trophy 8 | 奖杯 8 | `features/interior_customization.cpp:701` |
| N0317 | Trophy 9 | 奖杯 9 | `features/interior_customization.cpp:702` |
| N0318 | Upgrade Level | 升级等级 | `features/interior_customization.cpp:388`，共 5 处 |
| N0319 | Upgraded | 已升级 | `features/interior_customization.cpp:178`，共 3 处 |
| N0320 | Urban | 都市风格 | `features/interior_customization.cpp:248` |
| N0321 | Utility | 实用风格 | `features/interior_customization.cpp:93`，共 2 处 |
| N0322 | Vault Door | 金库门 | `features/interior_customization.cpp:498` |
| N0323 | Vault State | 金库状态 | `features/interior_customization.cpp:723` |
| N0324 | Vault Type | 金库类型 | `features/interior_customization.cpp:493` |
| N0325 | Vehicle Bunker | 载具地堡 | `features/interior_customization.cpp:37`，共 2 处 |
| N0326 | Vehicle Warehouse | 载具仓库 | `features/interior_customization.cpp:36`，共 2 处 |
| N0327 | Vinewood Regency | 好麦坞奢华风格 | `features/interior_customization.cpp:479` |
| N0328 | Wall Colour | 墙面颜色 | `features/interior_customization.cpp:480` |
| N0329 | Wall Lighting | 墙面照明 | `features/interior_customization.cpp:153` |
| N0330 | Walls | 墙面 | `features/interior_customization.cpp:209` |
| N0331 | Weed Farm | 大麻种植场 | `features/interior_customization.cpp:47`，共 2 处 |
| N0332 | Work Lamps | 工作灯 | `features/interior_customization.cpp:693` |

### 通用菜单与提示（9 项）

| 编号 | 英文原文 | 拟译中文 | 位置／出现次数 |
|---|---|---|---|
| N0333 | Cash added | 现金已增加 | `ui_support/menu_functions.cpp:363` |
| N0334 | Cash removed | 现金已扣除 | `ui_support/menu_functions.cpp:363` |
| N0335 | Current armor modified | 当前护甲值已修改 | `ui_support/menu_functions.h:512` |
| N0336 | Current health modified | 当前生命值已修改 | `ui_support/menu_functions.h:504` |
| N0337 | Fast Scroll | 快速滚动 | `ui_support/menu_functions.h:73` |
| N0338 | Maximum armor modified | 护甲值上限已修改 | `ui_support/menu_functions.h:516` |
| N0339 | Maximum health modified | 生命值上限已修改 | `ui_support/menu_functions.h:508` |
| N0340 | Page Scrolling | 翻页 | `ui_support/menu_functions.h:73` |
| N0341 | Whoops, nothing to see here | 这里暂无内容 | `ui_support/menu_functions.h:1154` |

### 修改器、手机、收音机及 HUD（51 项）

| 编号 | 英文原文 | 拟译中文 | 位置／出现次数 |
|---|---|---|---|
| N0342 | Airbrake Menu | 穿墙飞行菜单 | `features/misc.cpp:1027` |
| N0343 | Airbrake Menu Options | 穿墙飞行设置 | `features/misc.cpp:629` |
| N0344 | Brief | 简报 | `features/misc.h:89` |
| N0345 | Cutscene Viewer | 过场动画查看器 | `features/misc.cpp:1026` |
| N0346 | Every 10 Min | 每 10 分钟 | `features/misc.cpp:214`，共 2 处 |
| N0347 | Every 15 Min | 每 15 分钟 | `features/misc.cpp:215`，共 2 处 |
| N0348 | Every 3 Min | 每 3 分钟 | `features/misc.cpp:211`，共 2 处 |
| N0349 | Every 30 Min | 每 30 分钟 | `features/misc.cpp:216`，共 2 处 |
| N0350 | Every 5 Min | 每 5 分钟 | `features/misc.cpp:212`，共 2 处 |
| N0351 | Every 7 Min | 每 7 分钟 | `features/misc.cpp:213`，共 2 处 |
| N0352 | First Person Stunt Jump Camera | 特技跳跃使用第一人称镜头 | `features/misc.cpp:1012` |
| N0353 | Fix Jittering Weapons In Mod Shops | 修复改装铺内武器抖动 | `features/misc.cpp:1016` |
| N0354 | For Bikes Only | 仅摩托车 | `features/misc.cpp:204` |
| N0355 | FPS Counter | 帧率显示 | `features/misc.cpp:1019` |
| N0356 | Freeze Radio to Station | 锁定电台 | `features/misc.cpp:617` |
| N0357 | Friends | 好友 | `features/misc.h:90` |
| N0358 | Gallery | 相册 | `features/misc.h:91` |
| N0359 | Game | 游戏 | `features/misc.h:92` |
| N0360 | Hotkey Config | 快捷键设置 | `features/misc.cpp:265` |
| N0361 | HUD Settings | HUD 显示设置 | `features/misc.cpp:1002` |
| N0362 | HUD Settings Options | HUD 显示设置 | `features/misc.cpp:905` |
| N0363 | Map | 地图 | `features/misc.h:88` |
| N0364 | Military | 军事风格 | `features/misc.cpp:196` |
| N0365 | Miscellaneous Options | 杂项设置 | `features/misc.cpp:997` |
| N0366 | No 'Mission Passed' Message | 隐藏“任务通过”提示 | `features/misc.cpp:1011` |
| N0367 | No Flight Music | 禁用飞行配乐 | `features/misc.cpp:1007` |
| N0368 | No Police Scanner | 关闭警用无线电播报 | `features/misc.cpp:1008` |
| N0369 | No Stunt Jumps | 禁用特技跳跃 | `features/misc.cpp:1013` |
| N0370 | No Wanted Music | 禁用通缉配乐 | `features/misc.cpp:1006` |
| N0371 | On Press | 按下按键时触发 | `features/misc.h:59` |
| N0372 | On Release | 松开按键时触发 | `features/misc.h:59` |
| N0373 | Online | 线上 | `features/misc.h:96` |
| N0374 | Pause Menu Settings | 暂停菜单设置 | `features/misc.cpp:1024` |
| N0375 | Pause Menu Settings Options | 暂停菜单设置 | `features/misc.cpp:674` |
| N0376 | Phone Bill Options | 手机话费设置 | `features/misc.cpp:704` |
| N0377 | Phone Settings | 手机设置 | `features/misc.cpp:1023` |
| N0378 | Phone Settings Options | 手机设置 | `features/misc.cpp:779` |
| N0379 | Play Scripted Music | 播放脚本配乐 | `features/misc.cpp:596` |
| N0380 | Prologue | 序章 | `features/misc.cpp:197` |
| N0381 | Radio Settings | 收音机设置 | `features/misc.cpp:1003` |
| N0382 | Radio Settings Options | 收音机设置 | `features/misc.cpp:840` |
| N0383 | Screen Filters | 画面滤镜 | `features/misc.cpp:558`，共 2 处 |
| N0384 | Scripted Music | 脚本配乐 | `features/misc.cpp:1025` |
| N0385 | Settings | 设置 | `features/misc.h:93` |
| N0386 | Stats | 统计 | `features/misc.h:94` |
| N0387 | Store | 商店 | `features/misc.h:95` |
| N0388 | Trainer Menu Colors | 修改器菜单配色 | `features/misc.cpp:330` |
| N0389 | Trainer Options | 修改器设置 | `features/misc.cpp:345`，共 2 处 |
| N0390 | Use Phone While On Bike Options | 骑摩托时使用手机的设置 | `features/misc.cpp:740` |
| N0391 | Via 'Next Radio Track' | 使用“下一首电台曲目” | `features/misc.cpp:210` |
| N0392 | View Cutscene | 观看过场动画 | `features/misc.cpp:528` |

### 霓虹灯（7 项）

| 编号 | 英文原文 | 拟译中文 | 位置／出现次数 |
|---|---|---|---|
| N0393 | Back | 后方 | `features/neonlightsmenu.cpp:85` |
| N0394 | Choose Neon Lights Color | 选择霓虹灯颜色 | `features/neonlightsmenu.cpp:119` |
| N0395 | Front | 前轮 | `features/neonlightsmenu.cpp:83` |
| N0396 | Left | 左侧 | `features/neonlightsmenu.cpp:79` |
| N0397 | Neon Lights | 霓虹灯 | `features/neonlightsmenu.cpp:192` |
| N0398 | Right | 右侧 | `features/neonlightsmenu.cpp:81` |
| N0399 | Unknown | 未知 | `features/neonlightsmenu.cpp:87` |

### 喷漆、涂装与颜色（183 项）

| 编号 | 英文原文 | 拟译中文 | 位置／出现次数 |
|---|---|---|---|
| N0400 | Alloy | 合金色 | `features/paintmenu.cpp:122`，共 2 处 |
| N0401 | Anthracite Black | 无烟煤黑 | `features/paintmenu.cpp:50`，共 2 处 |
| N0402 | Beechwood Brown | 榉木棕 | `features/paintmenu.cpp:98`，共 2 处 |
| N0403 | Bison Brown | 野牛棕 | `features/paintmenu.cpp:96`，共 2 处 |
| N0404 | Black | 黑色 | `features/paintmenu.cpp:39`，共 2 处 |
| N0405 | Black Purple | 黑紫色 | `features/paintmenu.cpp:115`，共 2 处 |
| N0406 | Black Steel | 黑钢色 | `features/paintmenu.cpp:41`，共 2 处 |
| N0407 | Blaze Red | 烈焰红 | `features/paintmenu.cpp:54`，共 2 处 |
| N0408 | Bleached Brown | 漂白棕 | `features/paintmenu.cpp:101`，共 2 处 |
| N0409 | Blue | 蓝色 | `features/paintmenu.cpp:72`，共 6 处 |
| N0410 | Bluish Silver | 蓝调银 | `features/paintmenu.cpp:44`，共 2 处 |
| N0411 | Bright Green | 亮绿色 | `features/paintmenu.cpp:67`，共 2 处 |
| N0412 | Bright Orange | 亮橙色 | `features/paintmenu.cpp:111`，共 2 处 |
| N0413 | Bright Purple | 亮紫色 | `features/paintmenu.cpp:118`，共 2 处 |
| N0414 | Bronze | 青铜色 | `features/paintmenu.cpp:85`，共 2 处 |
| N0415 | Brushed Aluminium | 拉丝铝色 | `features/paintmenu.cpp:153`，共 2 处 |
| N0416 | Brushed Black Steel | 拉丝黑钢色 | `features/paintmenu.cpp:152`，共 2 处 |
| N0417 | Brushed Gold | 拉丝金色 | `features/paintmenu.cpp:155`，共 2 处 |
| N0418 | Brushed Steel | 拉丝钢色 | `features/paintmenu.cpp:151`，共 2 处 |
| N0419 | Cabernet Red | 赤霞珠红 | `features/paintmenu.cpp:58`，共 2 处 |
| N0420 | Candy Red | 糖果红 | `features/paintmenu.cpp:59`，共 2 处 |
| N0421 | Carbon Black | 碳黑色 | `features/paintmenu.cpp:120`，共 2 处 |
| N0422 | Cast Iron Silver | 铸铁银 | `features/paintmenu.cpp:49`，共 2 处 |
| N0423 | Champagne | 香槟色 | `features/paintmenu.cpp:88`，共 2 处 |
| N0424 | Chocolate Brown | 巧克力棕 | `features/paintmenu.cpp:91`，共 2 处 |
| N0425 | Choose Paint Type | 选择车漆类型 | `features/paintmenu.cpp:971` |
| N0426 | Choose Which Part To Paint | 选择喷漆部位 | `features/paintmenu.cpp:797` |
| N0427 | Chrome | 镀铬 | `features/paintmenu.cpp:34`，共 3 处 |
| N0428 | Classic | 经典漆 | `features/paintmenu.cpp:34` |
| N0429 | Cream | 奶油色 | `features/paintmenu.cpp:102`，共 2 处 |
| N0430 | Creek Brown | 溪流棕 | `features/paintmenu.cpp:90`，共 2 处 |
| N0431 | Custom | 自定义 | `features/paintmenu.cpp:36` |
| N0432 | Dark Blue | 深蓝色 | `features/paintmenu.cpp:70`，共 3 处 |
| N0433 | Dark Green | 深绿色 | `features/paintmenu.cpp:63`，共 3 处 |
| N0434 | Dark Steel | 深钢色 | `features/paintmenu.cpp:42`，共 2 处 |
| N0435 | Dash | 仪表台 | `features/paintmenu.cpp:31` |
| N0436 | Dew Yellow | 露珠黄 | `features/paintmenu.cpp:86`，共 2 处 |
| N0437 | Diamond Blue | 钻石蓝 | `features/paintmenu.cpp:75`，共 2 处 |
| N0438 | Dirt Level | 脏污程度 | `features/paintmenu.cpp:325` |
| N0439 | Epsilon Blue | 厄普西隆蓝 | `features/paintmenu.cpp:123`，共 2 处 |
| N0440 | Feltzer Brown | 飞特者棕 | `features/paintmenu.cpp:89`，共 2 处 |
| N0441 | Fluorescent Blue | 荧光蓝 | `features/paintmenu.cpp:113`，共 2 处 |
| N0442 | Formula Red | 方程式红 | `features/paintmenu.cpp:53`，共 2 处 |
| N0443 | Frost White | 霜白色 | `features/paintmenu.cpp:104`，共 2 处 |
| N0444 | Galaxy Blue | 银河蓝 | `features/paintmenu.cpp:69`，共 2 处 |
| N0445 | Garnet Red | 石榴红 | `features/paintmenu.cpp:56`，共 2 处 |
| N0446 | Gasoline Green | 汽油绿 | `features/paintmenu.cpp:68`，共 2 处 |
| N0447 | Gold | 金色 | `features/paintmenu.cpp:61`，共 4 处 |
| N0448 | Grace Red | 优雅红 | `features/paintmenu.cpp:55`，共 2 处 |
| N0449 | Graphite | 石墨色 | `features/paintmenu.cpp:40`，共 2 处 |
| N0450 | Green | 绿色 | `features/paintmenu.cpp:112`，共 6 处 |
| N0451 | Harbor Blue | 港湾蓝 | `features/paintmenu.cpp:74`，共 2 处 |
| N0452 | Hot Pink | 亮粉色 | `features/paintmenu.cpp:108`，共 4 处 |
| N0453 | Hunter Green | 猎人绿 | `features/paintmenu.cpp:117`，共 2 处 |
| N0454 | Ice White | 冰白色 | `features/paintmenu.cpp:103`，共 2 处 |
| N0455 | Index | 编号 | `features/paintmenu.cpp:35` |
| N0456 | Interior | 内饰 | `features/paintmenu.cpp:31` |
| N0457 | Lava Red | 熔岩红 | `features/paintmenu.cpp:121`，共 2 处 |
| N0458 | Light Blue | 浅蓝色 | `features/paintmenu.cpp:82`，共 2 处 |
| N0459 | Lime Green | 青柠绿 | `features/paintmenu.cpp:87`，共 4 处 |
| N0460 | Liveries | 涂装 | `features/paintmenu.cpp:401` |
| N0461 | Maple Brown | 枫木棕 | `features/paintmenu.cpp:92`，共 2 处 |
| N0462 | Mariner Blue | 航海蓝 | `features/paintmenu.cpp:73`，共 2 处 |
| N0463 | Matte | 哑光漆 | `features/paintmenu.cpp:34` |
| N0464 | Matte Black | 哑光黑色 | `features/paintmenu.cpp:127`，共 2 处 |
| N0465 | Matte Blue | 哑光蓝色 | `features/paintmenu.cpp:136`，共 2 处 |
| N0466 | Matte Brown | 哑光棕色 | `features/paintmenu.cpp:139`，共 2 处 |
| N0467 | Matte Dark Blue | 哑光深蓝色 | `features/paintmenu.cpp:135`，共 2 处 |
| N0468 | Matte Dark Earth | 哑光深土色 | `features/paintmenu.cpp:145`，共 2 处 |
| N0469 | Matte Dark Red | 哑光深红色 | `features/paintmenu.cpp:131`，共 2 处 |
| N0470 | Matte Desert Tan | 哑光沙漠棕褐色 | `features/paintmenu.cpp:146`，共 2 处 |
| N0471 | Matte Foliage Green | 哑光叶绿色 | `features/paintmenu.cpp:147`，共 2 处 |
| N0472 | Matte Forest Green | 哑光森林绿 | `features/paintmenu.cpp:143`，共 2 处 |
| N0473 | Matte Gray | 哑光灰色 | `features/paintmenu.cpp:128`，共 2 处 |
| N0474 | Matte Green | 哑光绿色 | `features/paintmenu.cpp:138`，共 2 处 |
| N0475 | Matte Ice White | 哑光冰白色 | `features/paintmenu.cpp:140`，共 2 处 |
| N0476 | Matte Light Gray | 哑光浅灰色 | `features/paintmenu.cpp:129`，共 2 处 |
| N0477 | Matte Lime Green | 哑光青柠绿 | `features/paintmenu.cpp:134`，共 2 处 |
| N0478 | Matte Midnight Blue | 哑光午夜蓝 | `features/paintmenu.cpp:137`，共 2 处 |
| N0479 | Matte Midnight Purple | 哑光午夜紫 | `features/paintmenu.cpp:142`，共 2 处 |
| N0480 | Matte Olive Drab | 哑光暗橄榄绿 | `features/paintmenu.cpp:144`，共 2 处 |
| N0481 | Matte Orange | 哑光橙色 | `features/paintmenu.cpp:132`，共 2 处 |
| N0482 | Matte Red | 哑光红色 | `features/paintmenu.cpp:130`，共 2 处 |
| N0483 | Matte Schafter Purple | 哑光莎夫特紫 | `features/paintmenu.cpp:141`，共 2 处 |
| N0484 | Matte Yellow | 哑光黄色 | `features/paintmenu.cpp:133`，共 2 处 |
| N0485 | Metallic | 金属漆 | `features/paintmenu.cpp:34` |
| N0486 | Metals | 金属材质 | `features/paintmenu.cpp:34` |
| N0487 | Midnight Blue | 午夜蓝 | `features/paintmenu.cpp:114`，共 2 处 |
| N0488 | Midnight Purple | 午夜紫 | `features/paintmenu.cpp:119`，共 2 处 |
| N0489 | Midnight Silver | 午夜银 | `features/paintmenu.cpp:48`，共 2 处 |
| N0490 | Moss Brown | 苔藓棕 | `features/paintmenu.cpp:95`，共 2 处 |
| N0491 | Nautical Blue | 海洋蓝 | `features/paintmenu.cpp:77`，共 2 处 |
| N0492 | Olive Green | 橄榄绿 | `features/paintmenu.cpp:66`，共 2 处 |
| N0493 | Orange | 橙色 | `features/paintmenu.cpp:62`，共 7 处 |
| N0494 | Paint Fade | 漆面褪色 | `features/paintmenu.cpp:293` |
| N0495 | Pearlescent | 珠光色 | `features/paintmenu.cpp:31` |
| N0496 | Pfister Pink | 菲斯特粉 | `features/paintmenu.cpp:110`，共 2 处 |
| N0497 | Police Car Blue | 警车蓝 | `features/paintmenu.cpp:106`，共 2 处 |
| N0498 | Polished Gold | 抛光金色 | `features/paintmenu.cpp:156`，共 2 处 |
| N0499 | Primary | 主色 | `features/paintmenu.cpp:31` |
| N0500 | Primary &amp; Secondary | 主色与副色 | `features/paintmenu.cpp:31` |
| N0501 | Pure Gold | 纯金色 | `features/paintmenu.cpp:154`，共 2 处 |
| N0502 | Pure White | 纯白色 | `features/paintmenu.cpp:107`，共 2 处 |
| N0503 | Race Yellow | 赛车黄 | `features/paintmenu.cpp:84`，共 2 处 |
| N0504 | Racing Blue | 赛车蓝 | `features/paintmenu.cpp:81`，共 2 处 |
| N0505 | Racing Green | 赛车绿 | `features/paintmenu.cpp:64`，共 2 处 |
| N0506 | Random Colour | 随机颜色 | `features/paintmenu.cpp:714` |
| N0507 | Red | 红色 | `features/paintmenu.cpp:51`，共 7 处 |
| N0508 | Rolled Steel | 轧钢银 | `features/paintmenu.cpp:45`，共 2 处 |
| N0509 | Saddle Brown | 马鞍棕 | `features/paintmenu.cpp:93`，共 2 处 |
| N0510 | Salmon Pink | 鲑鱼粉 | `features/paintmenu.cpp:109`，共 2 处 |
| N0511 | Sandy Brown | 沙棕色 | `features/paintmenu.cpp:100`，共 2 处 |
| N0512 | Saved Colour Sets | 已保存配色 | `features/paintmenu.cpp:635` |
| N0513 | Saxon Blue | 萨克森蓝 | `features/paintmenu.cpp:71`，共 2 处 |
| N0514 | Schafter Purple | 莎夫特紫 | `features/paintmenu.cpp:79`，共 2 处 |
| N0515 | Sea Green | 海绿色 | `features/paintmenu.cpp:65`，共 2 处 |
| N0516 | Secondary | 副色 | `features/paintmenu.cpp:31` |
| N0517 | Securicor Green | 保安公司绿 | `features/paintmenu.cpp:105`，共 2 处 |
| N0518 | Shadow Silver | 暗影银 | `features/paintmenu.cpp:46`，共 2 处 |
| N0519 | Sienna Brown | 赭棕色 | `features/paintmenu.cpp:99`，共 2 处 |
| N0520 | Silver | 银色 | `features/paintmenu.cpp:43`，共 2 处 |
| N0521 | Spinnaker Purple | 帆船紫 | `features/paintmenu.cpp:80`，共 2 处 |
| N0522 | Stone Silver | 岩石银 | `features/paintmenu.cpp:47`，共 2 处 |
| N0523 | Straw Brown | 稻草棕 | `features/paintmenu.cpp:94`，共 2 处 |
| N0524 | Sunrise Orange | 日出橙 | `features/paintmenu.cpp:60`，共 2 处 |
| N0525 | Sunset Red | 日落红 | `features/paintmenu.cpp:57`，共 2 处 |
| N0526 | Surf Blue | 冲浪蓝 | `features/paintmenu.cpp:76`，共 2 处 |
| N0527 | Torino Red | 都灵红 | `features/paintmenu.cpp:52`，共 2 处 |
| N0528 | Ultra Blue | 极致蓝 | `features/paintmenu.cpp:78`，共 2 处 |
| N0529 | Util | 实用漆 | `features/paintmenu.cpp:34` |
| N0530 | Util Black | 实用漆：黑色 | `features/paintmenu.cpp:160`，共 2 处 |
| N0531 | Util Black Poly | 实用漆：聚合黑 | `features/paintmenu.cpp:161`，共 2 处 |
| N0532 | Util Blue | 实用漆：蓝色 | `features/paintmenu.cpp:173`，共 2 处 |
| N0533 | Util Bright Blue | 实用漆：亮蓝色 | `features/paintmenu.cpp:177`，共 2 处 |
| N0534 | Util Bright Red | 实用漆：亮红色 | `features/paintmenu.cpp:167`，共 2 处 |
| N0535 | Util Brown | 实用漆：棕色 | `features/paintmenu.cpp:178`，共 2 处 |
| N0536 | Util Dark Blue | 实用漆：深蓝色 | `features/paintmenu.cpp:171`，共 2 处 |
| N0537 | Util Dark Green | 实用漆：深绿色 | `features/paintmenu.cpp:169`，共 2 处 |
| N0538 | Util Dark Silver | 实用漆：深银色 | `features/paintmenu.cpp:162`，共 2 处 |
| N0539 | Util Garnet Red | 实用漆：石榴红 | `features/paintmenu.cpp:168`，共 2 处 |
| N0540 | Util Green | 实用漆：绿色 | `features/paintmenu.cpp:170`，共 2 处 |
| N0541 | Util Gun Metal | 实用漆：枪灰色 | `features/paintmenu.cpp:164`，共 2 处 |
| N0542 | Util Light Brown | 实用漆：浅棕色 | `features/paintmenu.cpp:180`，共 2 处 |
| N0543 | Util Lightning Blue | 实用漆：闪电蓝 | `features/paintmenu.cpp:175`，共 2 处 |
| N0544 | Util Maui Blue Poly | 实用漆：毛伊聚合蓝 | `features/paintmenu.cpp:176`，共 2 处 |
| N0545 | Util Medium Brown | 实用漆：中棕色 | `features/paintmenu.cpp:179`，共 2 处 |
| N0546 | Util Midnight Blue | 实用漆：午夜蓝 | `features/paintmenu.cpp:172`，共 2 处 |
| N0547 | Util Off-White | 实用漆：米白色 | `features/paintmenu.cpp:181`，共 2 处 |
| N0548 | Util Red | 实用漆：红色 | `features/paintmenu.cpp:166`，共 2 处 |
| N0549 | Util Sea Foam Blue | 实用漆：海沫蓝 | `features/paintmenu.cpp:174`，共 2 处 |
| N0550 | Util Shadow Silver | 实用漆：暗影银 | `features/paintmenu.cpp:165`，共 2 处 |
| N0551 | Util Silver | 实用漆：银色 | `features/paintmenu.cpp:163`，共 2 处 |
| N0552 | Wheels | 轮毂 | `features/paintmenu.cpp:31` |
| N0553 | Wine Red | 酒红色 | `features/paintmenu.cpp:116`，共 2 处 |
| N0554 | Woodbeech Brown | 山毛榉棕 | `features/paintmenu.cpp:97`，共 2 处 |
| N0555 | Worn | 旧化漆 | `features/paintmenu.cpp:34` |
| N0556 | Worn Black | 旧化黑色 | `features/paintmenu.cpp:185`，共 2 处 |
| N0557 | Worn Blue | 旧化蓝色 | `features/paintmenu.cpp:198`，共 2 处 |
| N0558 | Worn Blue Silver | 旧化蓝银色 | `features/paintmenu.cpp:189`，共 2 处 |
| N0559 | Worn Brown | 旧化棕色 | `features/paintmenu.cpp:201`，共 2 处 |
| N0560 | Worn Dark Blue | 旧化深蓝色 | `features/paintmenu.cpp:197`，共 2 处 |
| N0561 | Worn Dark Brown | 旧化深棕色 | `features/paintmenu.cpp:202`，共 2 处 |
| N0562 | Worn Dark Green | 旧化深绿色 | `features/paintmenu.cpp:194`，共 2 处 |
| N0563 | Worn Dark Red | 旧化深红色 | `features/paintmenu.cpp:193`，共 2 处 |
| N0564 | Worn Golden Red | 旧化金红色 | `features/paintmenu.cpp:192`，共 2 处 |
| N0565 | Worn Graphite | 旧化石墨色 | `features/paintmenu.cpp:186`，共 2 处 |
| N0566 | Worn Green | 旧化绿色 | `features/paintmenu.cpp:195`，共 2 处 |
| N0567 | Worn Honey Beige | 旧化蜜米色 | `features/paintmenu.cpp:200`，共 2 处 |
| N0568 | Worn Light Blue | 旧化浅蓝色 | `features/paintmenu.cpp:199`，共 2 处 |
| N0569 | Worn Light Orange | 旧化浅橙色 | `features/paintmenu.cpp:206`，共 2 处 |
| N0570 | Worn Off-White | 旧化米白色 | `features/paintmenu.cpp:204`，共 2 处 |
| N0571 | Worn Olive Army Green | 旧化军用橄榄绿 | `features/paintmenu.cpp:210`，共 2 处 |
| N0572 | Worn Orange | 旧化橙色 | `features/paintmenu.cpp:205`，共 2 处 |
| N0573 | Worn Pale Orange | 旧化淡橙色 | `features/paintmenu.cpp:208`，共 2 处 |
| N0574 | Worn Red | 旧化红色 | `features/paintmenu.cpp:191`，共 2 处 |
| N0575 | Worn Sea Wash | 旧化水洗海绿 | `features/paintmenu.cpp:196`，共 2 处 |
| N0576 | Worn Shadow Silver | 旧化暗影银 | `features/paintmenu.cpp:190`，共 2 处 |
| N0577 | Worn Silver | 旧化银色 | `features/paintmenu.cpp:188`，共 2 处 |
| N0578 | Worn Silver Gray | 旧化银灰色 | `features/paintmenu.cpp:187`，共 2 处 |
| N0579 | Worn Straw Beige | 旧化稻草米色 | `features/paintmenu.cpp:203`，共 2 处 |
| N0580 | Worn Taxi Yellow | 旧化出租车黄 | `features/paintmenu.cpp:207`，共 2 处 |
| N0581 | Worn White | 旧化白色 | `features/paintmenu.cpp:209`，共 2 处 |
| N0582 | Yellow | 黄色 | `features/paintmenu.cpp:83`，共 5 处 |

### 行人对持枪行为的反应（5 项）

| 编号 | 英文原文 | 拟译中文 | 位置／出现次数 |
|---|---|---|---|
| N0583 | Good | 较多 | `features/peds_dont_like_weapons.h:15` |
| N0584 | Great | 大量 | `features/peds_dont_like_weapons.h:16` |
| N0585 | Some | 少量 | `features/peds_dont_like_weapons.h:13` |
| N0586 | Tiny | 极少 | `features/peds_dont_like_weapons.h:12` |
| N0587 | Zero | 无 | `features/peds_dont_like_weapons.h:11` |

### 越狱玩法（10 项）

| 编号 | 英文原文 | 拟译中文 | 位置／出现次数 |
|---|---|---|---|
| N0588 | 10 MIN | 10 分钟 | `features/prison_break.h:28` |
| N0589 | 120 MIN | 120 分钟 | `features/prison_break.h:33` |
| N0590 | 20 MIN | 20 分钟 | `features/prison_break.h:29` |
| N0591 | 30 MIN | 30 分钟 | `features/prison_break.h:30` |
| N0592 | 60 MIN | 60 分钟 | `features/prison_break.h:31` |
| N0593 | 90 MIN | 90 分钟 | `features/prison_break.h:32` |
| N0594 | Died At 2 Stars Or More | 死亡时通缉等级至少为 2 星 | `features/prison_break.h:13` |
| N0595 | Died At 3 Stars Or More | 死亡时通缉等级至少为 3 星 | `features/prison_break.h:14` |
| N0596 | Died At 4 Stars Or More | 死亡时通缉等级至少为 4 星 | `features/prison_break.h:15` |
| N0597 | Died At 5 Stars | 死亡时通缉等级为 5 星 | `features/prison_break.h:16` |

### 物体摆放（9 项）

| 编号 | 英文原文 | 拟译中文 | 位置／出现次数 |
|---|---|---|---|
| N0598 | A - Cycle Move Speeds | A－循环切换移动速度 | `features/propplacement.cpp:338` |
| N0599 | Alt - Alternate Movement | Alt－切换移动方式 | `features/propplacement.cpp:328` |
| N0600 | G - Toggle Object Frozen On Exit | G－切换退出后是否冻结物体 | `features/propplacement.cpp:331` |
| N0601 | No | 否 | `features/propplacement.cpp:347`，共 2 处 |
| N0602 | Object Placement | 物体摆放 | `features/propplacement.cpp:57` |
| N0603 | Press 'Menu Back' to save and exit this mode | 按“菜单返回键”保存并退出此模式 | `features/propplacement.cpp:343` |
| N0604 | Very Slow | 极慢 | `features/propplacement.cpp:306` |
| N0605 | Y - Toggle Object Frozen On Exit | Y－切换退出后是否冻结物体 | `features/propplacement.cpp:340` |
| N0606 | Yes | 是 | `features/propplacement.cpp:347` |

### 物体与爆炸效果（33 项）

| 编号 | 英文原文 | 拟译中文 | 位置／出现次数 |
|---|---|---|---|
| N0607 | Blimp Explosion | 飞艇爆炸 | `features/props.cpp:932` |
| N0608 | CS Gas 1 | 催泪瓦斯 1 | `features/props.cpp:922` |
| N0609 | CS Gas 2 | 催泪瓦斯 2 | `features/props.cpp:924` |
| N0610 | Explosions | 爆炸效果 | `features/props.cpp:1158` |
| N0611 | Flare | 信号弹 | `features/props.cpp:926` |
| N0612 | Gas Jet (Brief) | 喷气（短时） | `features/props.cpp:912` |
| N0613 | Gas Jet (Prolonged) | 喷气（持续） | `features/props.cpp:916` |
| N0614 | Grenade | 手榴弹 | `features/props.cpp:918` |
| N0615 | Large Fireball #1 | 大型火球 1 | `features/props.cpp:950` |
| N0616 | Large Fireball #2 | 大型火球 2 | `features/props.cpp:952` |
| N0617 | Large Fireball #3 | 大型火球 3 | `features/props.cpp:954` |
| N0618 | Large Fireball #4 | 大型火球 4 | `features/props.cpp:956` |
| N0619 | Medium Fireball #1 | 中型火球 1 | `features/props.cpp:944` |
| N0620 | Medium Fireball #2 | 中型火球 2 | `features/props.cpp:946` |
| N0621 | Medium Fireball #3 | 中型火球 3 | `features/props.cpp:948` |
| N0622 | Mine | 地雷 | `features/props.cpp:928` |
| N0623 | Mini Detonation | 微型爆炸 | `features/props.cpp:934` |
| N0624 | Molotov | 燃烧瓶 | `features/props.cpp:908` |
| N0625 | New Object Options | 新物体设置 | `features/props.cpp:521` |
| N0626 | Object Categories | 物体类别 | `features/props.cpp:453` |
| N0627 | Object Options | 物体设置 | `features/props.cpp:1131` |
| N0628 | Objects | 对象 | `features/props.cpp:627` |
| N0629 | Saved Object Sets | 已保存的对象集 | `features/props.cpp:1485` |
| N0630 | Small Fireball #1 | 小型火球 1 | `features/props.cpp:938` |
| N0631 | Small Fireball #2 | 小型火球 2 | `features/props.cpp:940` |
| N0632 | Small Fireball #3 | 小型火球 3 | `features/props.cpp:942` |
| N0633 | Small Fireball With Radius | 小型火球（范围） | `features/props.cpp:936` |
| N0634 | Smoke Bomb | 烟雾弹 | `features/props.cpp:920` |
| N0635 | Spawned Instances | 已生成实例 | `features/props.cpp:721` |
| N0636 | Unknown Explosion ID | 未知爆炸类型编号 | `features/props.cpp:958` |
| N0637 | Water Jet (Brief) | 水柱（短时） | `features/props.cpp:930` |
| N0638 | Water Jet (Short) | 水柱（短） | `features/props.cpp:910` |
| N0639 | Water Jet (Tall) | 水柱（高） | `features/props.cpp:914` |

### 交通规则（12 项）

| 编号 | 英文原文 | 拟译中文 | 位置／出现次数 |
|---|---|---|---|
| N0640 | 1 Star | 1 星 | `features/road_laws.h:72` |
| N0641 | 100 MPH | 100 英里／小时 | `features/road_laws.h:28` |
| N0642 | 120 MPH | 120 英里／小时 | `features/road_laws.h:29` |
| N0643 | 150 MPH | 150 英里／小时 | `features/road_laws.h:30` |
| N0644 | 180 MPH | 180 英里／小时 | `features/road_laws.h:31` |
| N0645 | 2 Stars | 2 星 | `features/road_laws.h:73` |
| N0646 | 3 Stars | 3 星 | `features/road_laws.h:74` |
| N0647 | 4 Stars | 4 星 | `features/road_laws.h:75` |
| N0648 | 45 MPH | 45 英里／小时 | `features/road_laws.h:25` |
| N0649 | 5 Stars | 5 星 | `features/road_laws.h:76` |
| N0650 | 60 MPH | 60 英里／小时 | `features/road_laws.h:26` |
| N0651 | 80 MPH | 80 英里／小时 | `features/road_laws.h:27` |

### 玩家与主菜单（42 项）

| 编号 | 英文原文 | 拟译中文 | 位置／出现次数 |
|---|---|---|---|
| N0652 | 1x (Normal) | 1 倍（正常） | `features/script.cpp:199`，共 2 处 |
| N0653 | Add or Remove Cash | 增加／扣除现金 | `features/script.cpp:2299` |
| N0654 | Animations | 动作 | `features/script.cpp:2333` |
| N0655 | Can Run In Apartments | 允许在公寓内奔跑 | `features/script.cpp:2312` |
| N0656 | Enhanced Native Trainer | Enhanced Native Trainer（保留产品名） | `features/script.cpp:2719` |
| N0657 | Fire Proof | 防火 | `features/script.cpp:2298` |
| N0658 | Freeze Waves | 冻结海浪 | `features/script.h:87` |
| N0659 | GTAV Enhanced Native Trainer | GTAV Enhanced Native Trainer（保留产品名） | `features/script.cpp:3172`，共 2 处 |
| N0660 | Invincible | 无敌 | `features/script.cpp:2296` |
| N0661 | Invisibility | 隐身 | `features/script.cpp:2316` |
| N0662 | Invisibility In Vehicle | 车内隐身 | `features/script.cpp:2317` |
| N0663 | Jedi Powers | 绝地原力 | `features/script.cpp:2336` |
| N0664 | Jedi Powers Options | 绝地原力设置 | `features/script.cpp:2202` |
| N0665 | Manual Respawn | 手动重生 | `features/script.cpp:2328` |
| N0666 | Mode 1 | 模式 1 | `features/script.h:111` |
| N0667 | Mode 2 | 模式 2 | `features/script.h:111` |
| N0668 | Night Vision | 夜视 | `features/script.cpp:2318`，共 2 处 |
| N0669 | No Fall Damage | 免疫坠落伤害 | `features/script.cpp:2297` |
| N0670 | No Regeneration | 不自动回血 | `features/script.cpp:195` |
| N0671 | No Scuba Breathing Sound | 关闭潜水呼吸音效 | `features/script.cpp:2325` |
| N0672 | No Scuba Gear Mask | 隐藏潜水面罩 | `features/script.cpp:2324` |
| N0673 | No Waves | 无海浪 | `features/script.h:81` |
| N0674 | No Whistling For Taxi | 叫出租车时不吹口哨 | `features/script.cpp:2337` |
| N0675 | Noiseless | 移动无声 | `features/script.cpp:2313` |
| N0676 | Player Appearance | 玩家外观 | `features/script.cpp:2302`，共 2 处 |
| N0677 | Player Can Be Headshot | 玩家可被爆头 | `features/script.cpp:2323` |
| N0678 | Player Data | 玩家数据 | `features/script.cpp:1899`，共 2 处 |
| N0679 | Player Movement Speed | 玩家移动速度 | `features/script.cpp:2311` |
| N0680 | Player Movement Speed Options | 玩家移动速度设置 | `features/script.cpp:2045` |
| N0681 | Player Options | 玩家设置 | `features/script.cpp:2291` |
| N0682 | Power Punch Options | 超级重拳设置 | `features/script.cpp:1850` |
| N0683 | Prison Break | 越狱玩法 | `features/script.cpp:2335` |
| N0684 | Prison Break Options | 越狱玩法设置 | `features/script.cpp:2142` |
| N0685 | Ragdoll | 布娃娃物理 | `features/script.cpp:2322` |
| N0686 | Ragdoll Options | 布娃娃物理设置 | `features/script.cpp:2094` |
| N0687 | Thermal Vision | 热成像 | `features/script.cpp:2319`，共 2 处 |
| N0688 | Unlimited Ability | 无限特殊能力 | `features/script.cpp:2310` |
| N0689 | Wanted Fugitive | 通缉与逃亡 | `features/script.cpp:2307` |
| N0690 | Wanted Fugitive Options | 通缉与逃亡设置 | `features/script.cpp:2009` |
| N0691 | Wanted Level | 通缉等级 | `features/script.cpp:2305` |
| N0692 | Wanted Level Settings | 通缉等级设置 | `features/script.cpp:2306` |
| N0693 | Wanted Level Settings Options | 通缉等级设置 | `features/script.cpp:1949` |

### 角色模型（7 项）

| 编号 | 英文原文 | 拟译中文 | 位置／出现次数 |
|---|---|---|---|
| N0694 | General Skins | 通用角色模型 | `features/skins.cpp:657` |
| N0695 | Online NPC Skins | 线上模式行人模型 | `features/skins.cpp:584` |
| N0696 | Player Skin Options | 玩家模型设置 | `features/skins.cpp:910` |
| N0697 | Restore Character | 恢复原角色 | `features/skins.cpp:71` |
| N0698 | Saved Character Only | 仅已保存角色 | `features/skins.cpp:71` |
| N0699 | Saved Skins | 已保存模型 | `features/skins.cpp:1218` |
| N0700 | Skin Categories | 模型类别 | `features/skins.cpp:820` |

### 速度与高度显示（3 项）

| 编号 | 英文原文 | 拟译中文 | 位置／出现次数 |
|---|---|---|---|
| N0701 | Bottom Center | 底部居中 | `features/speed_altitude.h:14` |
| N0702 | Bottom Right | 右下角 | `features/speed_altitude.h:14` |
| N0703 | Top Right | 右上角 | `features/speed_altitude.h:14` |

### teleportation（3 项）

| 编号 | 英文原文 | 拟译中文 | 位置／出现次数 |
|---|---|---|---|
| N0704 | 3D Marker Options | 3D 标记设置 | `features/teleportation.cpp:1069` |
| N0705 | Chauffeur To Marker Options | 司机送往标记点设置 | `features/teleportation.cpp:1111` |
| N0706 | Teleport Locations | 传送地点 | `features/teleportation.cpp:1448`，共 2 处 |

### 时间与日期（54 项）

| 编号 | 英文原文 | 拟译中文 | 位置／出现次数 |
|---|---|---|---|
| N0707 | 1 Day per Second | 每现实秒推进 1 个游戏天 | `features/time.cpp:61` |
| N0708 | 1 Hour per Second | 每现实秒推进 1 个游戏小时 | `features/time.cpp:57` |
| N0709 | 1 Minute per Second | 每现实秒推进 1 个游戏分钟 | `features/time.cpp:48` |
| N0710 | 10 Minutes per Second | 每现实秒推进 10 个游戏分钟 | `features/time.cpp:53` |
| N0711 | 10 Seconds per Second | 每现实秒推进 10 个游戏秒 | `features/time.cpp:44` |
| N0712 | 12 Hours per Second | 每现实秒推进 12 个游戏小时 | `features/time.cpp:60` |
| N0713 | 12 Minutes per Second | 每现实秒推进 12 个游戏分钟 | `features/time.cpp:54` |
| N0714 | 12 Seconds per Second | 每现实秒推进 12 个游戏秒 | `features/time.cpp:45` |
| N0715 | 15 Minutes per Second | 每现实秒推进 15 个游戏分钟 | `features/time.cpp:55` |
| N0716 | 15 Seconds per Second | 每现实秒推进 15 个游戏秒 | `features/time.cpp:46` |
| N0717 | 2 Minutes per Second | 每现实秒推进 2 个游戏分钟 | `features/time.cpp:49` |
| N0718 | 2 Seconds per Second | 每现实秒推进 2 个游戏秒 | `features/time.cpp:40` |
| N0719 | 3 Hours per Second | 每现实秒推进 3 个游戏小时 | `features/time.cpp:58` |
| N0720 | 3 Minutes per Second | 每现实秒推进 3 个游戏分钟 | `features/time.cpp:50` |
| N0721 | 3 Seconds per Second | 每现实秒推进 3 个游戏秒 | `features/time.cpp:41` |
| N0722 | 30 Minutes per Second | 每现实秒推进 30 个游戏分钟 | `features/time.cpp:56` |
| N0723 | 5 Minutes per Second | 每现实秒推进 5 个游戏分钟 | `features/time.cpp:51` |
| N0724 | 5 Seconds per Second | 每现实秒推进 5 个游戏秒 | `features/time.cpp:42` |
| N0725 | 6 Hours per Second | 每现实秒推进 6 个游戏小时 | `features/time.cpp:59` |
| N0726 | 6 Minutes per Second | 每现实秒推进 6 个游戏分钟 | `features/time.cpp:52` |
| N0727 | 6 Seconds per Second | 每现实秒推进 6 个游戏秒 | `features/time.cpp:43` |
| N0728 | April | 四月 | `features/time.cpp:1005` |
| N0729 | August | 八月 | `features/time.cpp:1009` |
| N0730 | Date is now | 当前日期 | `features/time.cpp:566`，共 2 处 |
| N0731 | Date is now: | 当前日期： | `features/time.cpp:512` |
| N0732 | December | 十二月 | `features/time.cpp:1013` |
| N0733 | February | 二月 | `features/time.cpp:1003` |
| N0734 | Fri | 周五 | `features/time.cpp:762` |
| N0735 | Friday | 星期五 | `features/time.cpp:1020` |
| N0736 | Half a Second per Second | 每现实秒推进半个游戏秒 | `features/time.cpp:38` |
| N0737 | January | 一月 | `features/time.cpp:1002` |
| N0738 | July | 七月 | `features/time.cpp:1008` |
| N0739 | June | 六月 | `features/time.cpp:1007` |
| N0740 | March | 三月 | `features/time.cpp:1004` |
| N0741 | May | 五月 | `features/time.cpp:1006` |
| N0742 | Minimum | 最低 | `features/time.cpp:20` |
| N0743 | Mon | 周一 | `features/time.cpp:754` |
| N0744 | Monday | 星期一 | `features/time.cpp:1016` |
| N0745 | November | 十一月 | `features/time.cpp:1012` |
| N0746 | October | 十月 | `features/time.cpp:1011` |
| N0747 | Sat | 周六 | `features/time.cpp:764` |
| N0748 | Saturday | 星期六 | `features/time.cpp:1021` |
| N0749 | September | 九月 | `features/time.cpp:1010` |
| N0750 | Set Time To | 设定时间 | `features/time.cpp:333` |
| N0751 | Sun | 周日 | `features/time.cpp:752` |
| N0752 | Sunday | 星期日 | `features/time.cpp:1015` |
| N0753 | Thu | 周四 | `features/time.cpp:760` |
| N0754 | Thursday | 星期四 | `features/time.cpp:1019` |
| N0755 | Time Options | 时间设置 | `features/time.cpp:373` |
| N0756 | Time Settings | 时间设置 | `features/time.cpp:276` |
| N0757 | Tue | 周二 | `features/time.cpp:756` |
| N0758 | Tuesday | 星期二 | `features/time.cpp:1017` |
| N0759 | Wed | 周三 | `features/time.cpp:758` |
| N0760 | Wednesday | 星期三 | `features/time.cpp:1018` |

### 轮胎烟雾（1 项）

| 编号 | 英文原文 | 拟译中文 | 位置／出现次数 |
|---|---|---|---|
| N0761 | Choose Tire Smoke Color | 选择轮胎烟雾颜色 | `features/tyresmokemenu.cpp:85` |

### 载具武器（1 项）

| 编号 | 英文原文 | 拟译中文 | 位置／出现次数 |
|---|---|---|---|
| N0762 | Plane Bomb Options | 飞机投弹设置 | `features/vehicle_weapons.cpp:206` |

### 车辆功能（99 项）

| 编号 | 英文原文 | 拟译中文 | 位置／出现次数 |
|---|---|---|---|
| N0763 | 10 (MPH) | 10 英里／小时 | `features/vehicles.h:72` |
| N0764 | 100 (MPH) | 100 英里／小时 | `features/vehicles.h:90` |
| N0765 | 105 (MPH) | 105 英里／小时 | `features/vehicles.h:91` |
| N0766 | 110 (MPH) | 110 英里／小时 | `features/vehicles.h:92` |
| N0767 | 115 (MPH) | 115 英里／小时 | `features/vehicles.h:93` |
| N0768 | 120 (MPH) | 120 英里／小时 | `features/vehicles.h:94` |
| N0769 | 125 (MPH) | 125 英里／小时 | `features/vehicles.h:95` |
| N0770 | 130 (MPH) | 130 英里／小时 | `features/vehicles.h:96` |
| N0771 | 135 (MPH) | 135 英里／小时 | `features/vehicles.h:97` |
| N0772 | 140 (MPH) | 140 英里／小时 | `features/vehicles.h:98` |
| N0773 | 145 (MPH) | 145 英里／小时 | `features/vehicles.h:99` |
| N0774 | 15 (MPH) | 15 英里／小时 | `features/vehicles.h:73` |
| N0775 | 150 (MPH) | 150 英里／小时 | `features/vehicles.h:100` |
| N0776 | 160 (MPH) | 160 英里／小时 | `features/vehicles.h:101` |
| N0777 | 170 (MPH) | 170 英里／小时 | `features/vehicles.h:102` |
| N0778 | 180 (MPH) | 180 英里／小时 | `features/vehicles.h:103` |
| N0779 | 190 (MPH) | 190 英里／小时 | `features/vehicles.h:104` |
| N0780 | 20 (MPH) | 20 英里／小时 | `features/vehicles.h:74` |
| N0781 | 200 (MPH) | 200 英里／小时 | `features/vehicles.h:105` |
| N0782 | 25 (MPH) | 25 英里／小时 | `features/vehicles.h:75` |
| N0783 | 30 (MPH) | 30 英里／小时 | `features/vehicles.h:76` |
| N0784 | 35 (MPH) | 35 英里／小时 | `features/vehicles.h:77` |
| N0785 | 40 (MPH) | 40 英里／小时 | `features/vehicles.h:78` |
| N0786 | 45 (MPH) | 45 英里／小时 | `features/vehicles.h:79` |
| N0787 | 5 (MPH) | 5 英里／小时 | `features/vehicles.h:71` |
| N0788 | 50 (MPH) | 50 英里／小时 | `features/vehicles.h:80` |
| N0789 | 55 (MPH) | 55 英里／小时 | `features/vehicles.h:81` |
| N0790 | 60 (MPH) | 60 英里／小时 | `features/vehicles.h:82` |
| N0791 | 65 (MPH) | 65 英里／小时 | `features/vehicles.h:83` |
| N0792 | 70 (MPH) | 70 英里／小时 | `features/vehicles.h:84` |
| N0793 | 75 (MPH) | 75 英里／小时 | `features/vehicles.h:85` |
| N0794 | 80 (MPH) | 80 英里／小时 | `features/vehicles.h:86` |
| N0795 | 85 (MPH) | 85 英里／小时 | `features/vehicles.h:87` |
| N0796 | 90 (MPH) | 90 英里／小时 | `features/vehicles.h:88` |
| N0797 | 95 (MPH) | 95 英里／小时 | `features/vehicles.h:89` |
| N0798 | Black Light | 紫外光 | `features/vehicles.h:283` |
| N0799 | Blacklight | 紫外光 | `features/vehicles.h:266` |
| N0800 | Both Colours | 主色与副色 | `features/vehicles.h:180` |
| N0801 | Bright White | 亮白色 | `features/vehicles.h:271` |
| N0802 | Brown | 棕色 | `features/vehicles.h:154` |
| N0803 | Car Thief Options | 盗车设置 | `features/vehicles.cpp:1755` |
| N0804 | Dark Purple | 深紫色 | `features/vehicles.h:157` |
| N0805 | Daytime Only | 仅白天 | `features/vehicles.cpp:317` |
| N0806 | Dim White | 暗白色 | `features/vehicles.h:272` |
| N0807 | Drift | 漂移 | `features/vehicles.cpp:5096` |
| N0808 | Driver | 驾驶座 | `features/vehicles.cpp:1424` |
| N0809 | Electric Blue | 电光蓝 | `features/vehicles.h:256`，共 2 处 |
| N0810 | Engine Damage Options | 引擎损坏设置 | `features/vehicles.cpp:1654` |
| N0811 | Fastest In The World | 世界最快 | `features/vehicles.cpp:240` |
| N0812 | Franklin - Aunt | 富兰克林－姑妈家 | `features/vehicles.cpp:4046` |
| N0813 | Franklin - Hills | 富兰克林－山顶住宅 | `features/vehicles.cpp:4045` |
| N0814 | Front Left Door | 左前车门 | `features/vehicles.cpp:1232` |
| N0815 | Front Passenger | 前排乘客座 | `features/vehicles.cpp:1425` |
| N0816 | Front Right Door | 右前车门 | `features/vehicles.cpp:1233` |
| N0817 | Fuel Bar Colour | 油量表颜色 | `features/vehicles.cpp:1645` |
| N0818 | Fuel Consumption Options | 燃油消耗设置 | `features/vehicles.cpp:1874` |
| N0819 | Golden Shower | 金色 | `features/vehicles.h:260` |
| N0820 | Grey | 灰色 | `features/vehicles.h:153` |
| N0821 | Hold | 按住 | `features/vehicles.cpp:364` |
| N0822 | Hold Exit To Kill Engine | 按住离开载具键关闭引擎 | `features/vehicles.cpp:360` |
| N0823 | Hood | 引擎盖 | `features/vehicles.cpp:1236` |
| N0824 | Manual Only | 仅手动 | `features/vehicles.cpp:256` |
| N0825 | Manually | 手动 | `features/vehicles.cpp:331` |
| N0826 | Mayhem | 疯狂模式 | `features/vehicles.h:63` |
| N0827 | Mech. + Vis. + Cosmetic | 机械部件＋车身＋细节无损 | `features/vehicles.h:54` |
| N0828 | Mech. + Visual | 机械部件＋车身无损 | `features/vehicles.h:54` |
| N0829 | Mech. Only | 仅机械部件无损 | `features/vehicles.h:54` |
| N0830 | Michael - Beverly Hills | 麦克－比佛利山庄住宅 | `features/vehicles.cpp:4045` |
| N0831 | Mint Green | 薄荷绿 | `features/vehicles.h:257`，共 2 处 |
| N0832 | Nothing Can Stop Me | 势不可挡 | `features/vehicles.cpp:240` |
| N0833 | Only When Already Moving | 仅行驶时 | `features/vehicles.cpp:240` |
| N0834 | Pink | 粉色 | `features/vehicles.h:155`，共 4 处 |
| N0835 | Police | 警察 | `features/vehicles.cpp:5097` |
| N0836 | Pony Pink | 小马粉 | `features/vehicles.h:263` |
| N0837 | Primary Colour Only | 仅主色 | `features/vehicles.h:180` |
| N0838 | Professional | 专业车手 | `features/vehicles.cpp:421` |
| N0839 | Purple | 紫色 | `features/vehicles.h:152`，共 4 处 |
| N0840 | Rear Left Door | 左后车门 | `features/vehicles.cpp:1234` |
| N0841 | Rear Passenger | 后排乘客座 | `features/vehicles.cpp:1430` |
| N0842 | Rear Right Door | 右后车门 | `features/vehicles.cpp:1235` |
| N0843 | RGB Settings | RGB 颜色设置 | `features/vehicles.cpp:1620` |
| N0844 | Road Laws Options | 交通规则设置 | `features/vehicles.cpp:2154` |
| N0845 | Saved Vehicles | 已保存的载具 | `features/vehicles.cpp:5803` |
| N0846 | Seat Options | 座位设置 | `features/vehicles.cpp:1443` |
| N0847 | Secondary Colour Only | 仅副色 | `features/vehicles.h:180` |
| N0848 | Speed And Altitude Options | 速度与高度显示设置 | `features/vehicles.cpp:1462` |
| N0849 | Speed Limit Options | 限速设置 | `features/vehicles.cpp:1587` |
| N0850 | Stock | 原厂 | `features/vehicles.h:267` |
| N0851 | Street Kid | 街头小子 | `features/vehicles.cpp:421` |
| N0852 | Trevor - Countryside | 崔佛－乡村住宅 | `features/vehicles.cpp:4046` |
| N0853 | Trunk | 后备箱 | `features/vehicles.cpp:1237` |
| N0854 | Trunk 2 | 后备箱 2 | `features/vehicles.cpp:1238` |
| N0855 | Vehicle Categories | 载具类别 | `features/vehicles.cpp:5048` |
| N0856 | Vehicle Control Options | 车辆操控设置 | `features/vehicles.cpp:1225` |
| N0857 | Vehicle Indicators Options | 车辆转向灯设置 | `features/vehicles.cpp:1522` |
| N0858 | Vehicle Options | 车辆设置 | `features/vehicles.cpp:2371` |
| N0859 | Vehicle Tracking Options | 车辆追踪设置 | `features/vehicles.cpp:2058` |
| N0860 | Waypoint | 导航标记 | `features/vehicles.h:219` |
| N0861 | White | 白色 | `features/vehicles.h:147`，共 3 处 |

### 车辆内饰颜色（3 项）

| 编号 | 英文原文 | 拟译中文 | 位置／出现次数 |
|---|---|---|---|
| N0862 | Choose Dash Color | 选择仪表台颜色 | `features/vehmod_interiorcols.cpp:207` |
| N0863 | Choose Trim Color | 选择内饰饰条颜色 | `features/vehmod_interiorcols.cpp:248` |
| N0864 | Interior Colors | 内饰颜色 | `features/vehmod_interiorcols.cpp:289` |

### 载具改装（35 项）

| 编号 | 英文原文 | 拟译中文 | 位置／出现次数 |
|---|---|---|---|
| N0865 | All Wheels | 全部车轮 | `features/vehmodmenu.cpp:501` |
| N0866 | Benny's Bespoke | 班尼定制轮毂 | `features/vehmodmenu.cpp:50` |
| N0867 | Benny's Originals | 班尼原创轮毂 | `features/vehmodmenu.cpp:50` |
| N0868 | Bike | 摩托车型 | `features/vehmodmenu.cpp:50` |
| N0869 | Blue on White | 白底蓝字 | `features/vehmodmenu.cpp:33` |
| N0870 | Classical Horn 8 Preview | 古典喇叭 8 试听 | `features/vehmodmenu.cpp:252` |
| N0871 | Classical Horn Loop 1 Preview | 古典喇叭循环 1 试听 | `features/vehmodmenu.cpp:251` |
| N0872 | Classical Horn Loop 2 Preview | 古典喇叭循环 2 试听 | `features/vehmodmenu.cpp:253` |
| N0873 | Custom Engine Power Multiplier | 自定义引擎动力倍率 | `features/vehmodmenu.cpp:766` |
| N0874 | Engine Sound | 引擎音效 | `features/vehmodmenu.cpp:179` |
| N0875 | Engine Sounds List | 引擎音效列表 | `features/vehmodmenu.cpp:751` |
| N0876 | Festive Bells 1 | 节日铃声 1 | `features/vehmodmenu.cpp:263` |
| N0877 | Festive Bells 2 | 节日铃声 2 | `features/vehmodmenu.cpp:265` |
| N0878 | Festive Bells 3 | 节日铃声 3 | `features/vehmodmenu.cpp:267` |
| N0879 | Formula | 方程式 | `features/vehmodmenu.cpp:50` |
| N0880 | Front Wheels | 前轮 | `features/vehmodmenu.cpp:503` |
| N0881 | Halloween Loop 1 Preview | 万圣节喇叭循环 1 试听 | `features/vehmodmenu.cpp:255` |
| N0882 | Halloween Loop 2 Preview | 万圣节喇叭循环 2 试听 | `features/vehmodmenu.cpp:257` |
| N0883 | Liberty City Loop Preview | 自由城喇叭循环试听 | `features/vehmodmenu.cpp:261` |
| N0884 | Lowrider | 低底盘型 | `features/vehmodmenu.cpp:50` |
| N0885 | Modded Plate | 自定义车牌 | `features/vehmodmenu.cpp:197` |
| N0886 | Muscle | 肌肉车型 | `features/vehmodmenu.cpp:50` |
| N0887 | Offroad | 越野型 | `features/vehmodmenu.cpp:50` |
| N0888 | Rear Wheels | 后轮 | `features/vehmodmenu.cpp:506` |
| N0889 | San Andreas Loop Preview | 圣安地列斯喇叭循环试听 | `features/vehmodmenu.cpp:259` |
| N0890 | Sport | 运动型 | `features/vehmodmenu.cpp:50` |
| N0891 | Street | 街头型 | `features/vehmodmenu.cpp:50` |
| N0892 | Track | 赛道型 | `features/vehmodmenu.cpp:50` |
| N0893 | Tuner | 改装型 | `features/vehmodmenu.cpp:50` |
| N0894 | Unknown Horn | 未知喇叭 | `features/vehmodmenu.cpp:271`，共 2 处 |
| N0895 | Vehicle Mod Options | 载具改装设置 | `features/vehmodmenu.cpp:1073` |
| N0896 | Vehicle Mods | 载具改装 | `features/vehmodmenu.cpp:1265` |
| N0897 | Wheel Category | 轮毂类别 | `features/vehmodmenu.cpp:168` |
| N0898 | Wheel Choice | 轮毂款式 | `features/vehmodmenu.cpp:170` |
| N0899 | Xenon Lights Colour | 氙气灯颜色 | `features/vehmodmenu.cpp:182` |

### 武器（61 项）

| 编号 | 英文原文 | 拟译中文 | 位置／出现次数 |
|---|---|---|---|
| N0900 | Add To Inventory | 加入武器栏 | `features/weapons.cpp:281` |
| N0901 | Army | 军用色 | `features/weapons.h:237` |
| N0902 | Assault Rifles | 突击步枪 | `features/weapons.h:77` |
| N0903 | Blue Contrast | 蓝色对比配色 | `features/weapons.h:243` |
| N0904 | Bold Blue &amp; White | 鲜亮蓝白配色 | `features/weapons.h:243` |
| N0905 | Bold Cyan Features | 鲜亮青色细节 | `features/weapons.h:243` |
| N0906 | Bold Green &amp; Purple | 鲜亮绿紫配色 | `features/weapons.h:243` |
| N0907 | Bold Green Features | 鲜亮绿色细节 | `features/weapons.h:243` |
| N0908 | Bold Orange | 鲜亮橙色 | `features/weapons.h:243` |
| N0909 | Bold Pink | 鲜亮粉色 | `features/weapons.h:243` |
| N0910 | Bold Purple &amp; Yellow | 鲜亮紫黄配色 | `features/weapons.h:243` |
| N0911 | Bold Red &amp; White | 鲜亮红白配色 | `features/weapons.h:243` |
| N0912 | Bold Red Features | 鲜亮红色细节 | `features/weapons.h:243` |
| N0913 | Bold Yellow Features | 鲜亮黄色细节 | `features/weapons.h:243` |
| N0914 | Burst Auto | 三连发(全自动) | `features/weapons.cpp:273` |
| N0915 | Burst Semi | 三连发(半自动) | `features/weapons.cpp:273` |
| N0916 | Classic Beige | 经典米色 | `features/weapons.h:243` |
| N0917 | Classic Black | 经典黑色 | `features/weapons.h:243` |
| N0918 | Classic Blue | 经典蓝色 | `features/weapons.h:243` |
| N0919 | Classic Brown &amp; Black | 经典棕黑双色 | `features/weapons.h:243` |
| N0920 | Classic Earth | 经典土色 | `features/weapons.h:243` |
| N0921 | Classic Gray | 经典灰色 | `features/weapons.h:243` |
| N0922 | Classic Green | 经典绿色 | `features/weapons.h:243` |
| N0923 | Classic Two-Tone | 经典双色 | `features/weapons.h:243` |
| N0924 | Classic White | 经典白色 | `features/weapons.h:243` |
| N0925 | Cop Weapons Options | 警察武器设置 | `features/weapons.cpp:1296` |
| N0926 | Five Stars Or Less | 不超过 5 星 | `features/weapons.cpp:248` |
| N0927 | For First Person Mode Only | 仅第一人称模式 | `features/weapons.cpp:277` |
| N0928 | Four Stars Or Less | 不超过 4 星 | `features/weapons.cpp:248` |
| N0929 | Handguns | 手枪 | `features/weapons.h:77` |
| N0930 | Heavy Weapons | 重型武器 | `features/weapons.h:77` |
| N0931 | Livery | 涂装 | `features/weapons.cpp:3497` |
| N0932 | Manual | 手动 | `features/weapons.h:1115` |
| N0933 | Metallic Blue | 金属蓝色 | `features/weapons.h:243` |
| N0934 | Metallic Gold | 金属金色 | `features/weapons.h:243` |
| N0935 | Metallic Gray &amp; Lilca | 金属灰与淡紫配色 | `features/weapons.h:243` |
| N0936 | Metallic Green | 金属绿色 | `features/weapons.h:243` |
| N0937 | Metallic Platinum | 金属铂金色 | `features/weapons.h:243` |
| N0938 | Metallic Purple &amp; Lime | 金属紫与青柠绿配色 | `features/weapons.h:243` |
| N0939 | Metallic Red | 金属红色 | `features/weapons.h:243` |
| N0940 | Metallic Red &amp; Yellow | 金属红黄配色 | `features/weapons.h:243` |
| N0941 | Metallic White &amp; Aqua | 金属白与水蓝配色 | `features/weapons.h:243` |
| N0942 | One Star | 1 星 | `features/weapons.cpp:247` |
| N0943 | Orange Contrast | 橙色对比配色 | `features/weapons.h:243` |
| N0944 | Peds Don't Like Weapons Options | 行人对持枪行为的反应设置 | `features/weapons.cpp:1430` |
| N0945 | Platinum | 铂金色 | `features/weapons.h:237` |
| N0946 | Red Contrast | 红色对比配色 | `features/weapons.h:243` |
| N0947 | Saved Weapons | 已保存的武器 | `features/weapons.cpp:1710` |
| N0948 | Saved Weapons Only | 仅已保存武器 | `features/weapons.cpp:281` |
| N0949 | Shotguns | 霰弹枪 | `features/weapons.h:77` |
| N0950 | Single Fire | 单发射击 | `features/weapons.cpp:273` |
| N0951 | Sniper Rifles | 狙击步枪 | `features/weapons.h:77` |
| N0952 | Submachine Guns | 冲锋枪 | `features/weapons.h:77` |
| N0953 | Three Stars Or Less | 不超过 3 星 | `features/weapons.cpp:247` |
| N0954 | Thrown Weapons | 投掷武器 | `features/weapons.h:77` |
| N0955 | Two Stars Or Less | 不超过 2 星 | `features/weapons.cpp:247` |
| N0956 | Via Hotkey | 使用快捷键 | `features/weapons.cpp:266` |
| N0957 | Weapon 0x | 武器编号 0x | `features/weapons.cpp:183` |
| N0958 | Weapon Categories | 武器类别 | `features/weapons.cpp:1158` |
| N0959 | Weapon Options | 武器设置 | `features/weapons.cpp:1937` |
| N0960 | Yellow Contrast | 黄色对比配色 | `features/weapons.h:243` |

### 天气、云层与世界（67 项）

| 编号 | 英文原文 | 拟译中文 | 位置／出现次数 |
|---|---|---|---|
| N0961 | Altostratus | 高层云 | `features/world.cpp:430` |
| N0962 | Base Jumps | 定点跳伞 | `features/world.cpp:182` |
| N0963 | Big | 大 | `features/world.cpp:132` |
| N0964 | Blizzard | 暴风雪 | `features/world.cpp:358` |
| N0965 | Calm | 平静 | `features/world.cpp:141` |
| N0966 | Christmas | 圣诞天气 | `features/world.cpp:360` |
| N0967 | Cirrocumulus | 卷积云 | `features/world.cpp:431` |
| N0968 | Cirrus | 卷云 | `features/world.cpp:432`，共 2 处 |
| N0969 | Clear | 晴朗 | `features/world.cpp:348` |
| N0970 | Clear 01 | 晴空 01 | `features/world.cpp:433`，共 2 处 |
| N0971 | Clearing | 雨后放晴 | `features/world.cpp:355` |
| N0972 | Clouds Options | 云层设置 | `features/world.cpp:424` |
| N0973 | Cloudy | 多云 | `features/world.cpp:349` |
| N0974 | Cloudy 01 | 多云 01 | `features/world.cpp:434`，共 2 处 |
| N0975 | Contrails | 飞机凝结尾迹 | `features/world.cpp:435`，共 2 处 |
| N0976 | Custom Order | 自定义顺序 | `features/world.cpp:213` |
| N0977 | Darts | 飞镖 | `features/world.cpp:184` |
| N0978 | Earth | 地球 | `features/world.h:95` |
| N0979 | Every 1 Min | 每 1 分钟 | `features/world.cpp:201` |
| N0980 | Extra Sunny | 晴空万里 | `features/world.cpp:315`，共 2 处 |
| N0981 | Foggy | 有雾 | `features/world.cpp:351` |
| N0982 | Freeze Clouds | 冻结云层 | `features/world.cpp:427` |
| N0983 | Full | 满 | `features/world.cpp:132` |
| N0984 | Gentle Breeze | 微风 | `features/world.cpp:142` |
| N0985 | Golf | 高尔夫 | `features/world.cpp:185` |
| N0986 | Halloween | 万圣节天气 | `features/world.cpp:361` |
| N0987 | Horizon | 地平线云 | `features/world.cpp:436`，共 2 处 |
| N0988 | Horizonband 1 | 地平线云带 1 | `features/world.cpp:437` |
| N0989 | Horizonband 2 | 地平线云带 2 | `features/world.cpp:438` |
| N0990 | Horizonband 3 | 地平线云带 3 | `features/world.cpp:439` |
| N0991 | Horsey | 马形云 | `features/world.cpp:440` |
| N0992 | Hunting | 狩猎 | `features/world.cpp:186` |
| N0993 | Light Snow | 小雪 | `features/world.cpp:359` |
| N0994 | Mixed Weather | 混合天气 | `features/world.cpp:213` |
| N0995 | Moon | 月球 | `features/world.h:96` |
| N0996 | Near Zero | 近零重力 | `features/world.h:98` |
| N0997 | Nimbus | 雨云 | `features/world.cpp:441`，共 2 处 |
| N0998 | No Clouds | 无云 | `features/world.cpp:428` |
| N0999 | Often | 经常 | `features/world.cpp:155` |
| N1000 | Overcast | 阴天 | `features/world.cpp:352` |
| N1001 | Pilot School | 飞行学校 | `features/world.cpp:187` |
| N1002 | Pluto | 冥王星 | `features/world.h:97` |
| N1003 | Puffs | 团状云 | `features/world.cpp:442`，共 2 处 |
| N1004 | Races | 竞速 | `features/world.cpp:183` |
| N1005 | Rain | 下雨 | `features/world.cpp:353`，共 2 处 |
| N1006 | Rain Halloween | 万圣节雨天 | `features/world.cpp:362` |
| N1007 | Random Weather | 随机天气 | `features/world.cpp:213` |
| N1008 | Reset Weather | 重置天气 | `features/world.cpp:346` |
| N1009 | Shooting Range | 靶场 | `features/world.cpp:188` |
| N1010 | Shower | 阵雨云 | `features/world.cpp:444` |
| N1011 | Smog | 烟霾 | `features/world.cpp:350` |
| N1012 | Snow | 下雪 | `features/world.cpp:357` |
| N1013 | Snow Halloween | 万圣节雪天 | `features/world.cpp:363` |
| N1014 | Snowy 01 | 下雪 01 | `features/world.cpp:397`，共 6 处 |
| N1015 | Stormy | 雷暴 | `features/world.cpp:354` |
| N1016 | Stormy 01 | 暴风雨 01 | `features/world.cpp:330`，共 14 处 |
| N1017 | Stratoscumulus | 层积云 | `features/world.cpp:447` |
| N1018 | Stripey | 条纹云 | `features/world.cpp:448`，共 2 处 |
| N1019 | Strong Breeze | 强风 | `features/world.cpp:143` |
| N1020 | Tennis | 网球 | `features/world.cpp:189` |
| N1021 | Triathlon | 铁人三项 | `features/world.cpp:190` |
| N1022 | Very Often | 非常频繁 | `features/world.cpp:156` |
| N1023 | Weather Options | 天气设置 | `features/world.cpp:343` |
| N1024 | Weather Settings | 天气设置 | `features/world.cpp:229` |
| N1025 | Wispy | 丝状云 | `features/world.cpp:449`，共 2 处 |
| N1026 | World Options | 世界设置 | `features/world.cpp:533` |
| N1027 | Yoga | 瑜伽 | `features/world.cpp:191` |

### 氙气灯（1 项）

| 编号 | 英文原文 | 拟译中文 | 位置／出现次数 |
|---|---|---|---|
| N1028 | Choose Xenon Color | 选择氙气灯颜色 | `features/xenonColourMenu.cpp:42` |

## 现有译文中建议优先复核的条目

| 键名 | 英文 | 当前中文 | 建议中文 | 原因 |
|---|---|---|---|---|
| `MiscMenu.ToggleAirbrakeModeF6ToOpenClose` | Toggle Airbrake Mode [F6 to open/close] | 切换空中刹车模式 [F6 开/关] | 切换穿墙飞行模式［F6 开／关］ | Airbrake 在此不是字面的空气刹车。 |
| `PropsMenu.AlphaOpacity` | Alpha (Opacity) | Alpha(不透明度) | 不透明度 | Opacity 的方向必须与数值变化一致。 |
| `MainMenu.NoRagdoll` | No Ragdoll | 无布娃娃效果 | 禁用布娃娃物理 | “无布娃娃效果”不如直接说明开关行为。 |
| `MainMenu.RagdollIfShot` | Ragdoll If Shot | 中弹时布娃娃化 | 中弹时触发布娃娃物理 | 避免“布娃娃化”的生硬表述。 |
| `MainMenu.NPCRagdollIfShot` | NPC Ragdoll If Shot | NPC 中弹时布娃娃化 | 行人中弹时触发布娃娃物理 | 与玩家的对应选项保持一致。 |
| `WeaponMenu.PedsDonTLikeWeapons` | Peds Don't Like Weapons | NPC 不喜欢武器 | 行人对持枪行为的反应 | 按功能语境表述。 |
| `SkinsMenu.ModifyProps` | Modify Props | 修改配饰 | 修改配饰 | 此处是角色附属配饰，不是世界物体。 |
| `SkinsMenu.ClearProps` | Clear Props | 清除配饰 | 清除配饰 | 此处是角色附属配饰，不是世界物体。 |
| `SkinsMenu.PersistentProps` | Persistent Props | 持久配饰 | 保持配饰 | 按角色外观菜单语境初拟，具体持久化行为仍需核对。 |
| `SkinsMenu.EnterModelSkinNameEGCsbAgent` | Enter model skin name (e.g. csb_agent): | 输入模型外观名称(如 csb_agent): | 输入角色模型名（如 csb_agent）： | 资源名示例保持原样。 |

## 尚未完成的专名范围

本轮先让你确认功能术语，尚未把以下候选逐条配上中文，因此不能据此宣称“完整汉化”。后续仍需要核对：

- `skins.h`：角色人名、职业、动物和 NPC 模型显示名；人名需统一音译，模型资源 ID 保持不变。
- `teleportation.cpp`：安全屋、建筑、海底地点、线上室内场景等地点显示名；应优先对齐游戏中文地名。
- `anims.cpp`：部分字符串实际由动作字典与动画资源名组成；可翻译菜单标题和显示说明，资源 ID 不能直接改。

完整候选证据保存在同目录的 `review-data/english-candidates.json`。这些是源码文本候选，不代表每条都应翻译，日志、资源 ID 与实际 UI 显示名仍需区分。

## 附录：当前 translation.ini 的全部译文

此处逐条保留原文件的当前译文，包括不够自然或需要复核的表达。格式占位符以原样显示；单引号、引号后缀和颜色标记等纯格式片段也保留，避免把格式片段误当作漏译。

### 瞄准与 ESP / AimbotMenu（9 条）

| 键名 | 英文原文 | 当前中文 |
|---|---|---|
| `AimbotMenu.AimBone` | Aim Bone | 瞄准骨骼 |
| `AimbotMenu.AimThroughWalls` | Aim Through Walls | 穿墙瞄准 |
| `AimbotMenu.Aimbot` | Aimbot | 自瞄 |
| `AimbotMenu.AimbotESPOptions` | Aimbot ESP Options | 自瞄 ESP 选项 |
| `AimbotMenu.PedESP` | Ped ESP | 行人 ESP |
| `AimbotMenu.TargetLockRadius` | Target Lock Radius | 目标锁定半径 |
| `AimbotMenu.TargetMethod` | Target Method | 目标选择方式 |
| `AimbotMenu.TargetPedsInVehicles` | Target Peds in Vehicles | 瞄准车内行人 |
| `AimbotMenu.VehicleAimbotOffset` | Vehicle Aimbot Offset | 车辆自瞄偏移 |

### 动作 / AnimsMenu（15 条）

| 键名 | 英文原文 | 当前中文 |
|---|---|---|
| `AnimsMenu.AllAnimsImmediatePlay` | All Anims: Immediate Play | 所有动画:立即播放 |
| `AnimsMenu.AnimalScenarios` | Animal Scenarios | 动物场景 |
| `AnimsMenu.AnimationApplied` | Animation applied | 动画已应用 |
| `AnimsMenu.AnimsNotLoadedYetTryAgainLater` | Anims not loaded yet, try again later | 动画尚未加载,请稍后再试 |
| `AnimsMenu.CanTFindThisAnimation` | Can't find this animation | 找不到该动画 |
| `AnimsMenu.ClearResetToDefault` | Clear/Reset To Default | 清除/恢复默认 |
| `AnimsMenu.FacialAnimsImmediatePlay` | Facial Anims: Immediate Play | 面部动画:立即播放 |
| `AnimsMenu.FailedSuffix` |  failed |  失败 |
| `AnimsMenu.HumanScenarios` | Human Scenarios | 人类场景 |
| `AnimsMenu.LevelPrefix` |  Level  |  等级  |
| `AnimsMenu.LoadingClipsetPrefix` | Loading clipset  | 正在加载剪辑集  |
| `AnimsMenu.MovementClipsets` | Movement Clipsets | 移动剪辑集 |
| `AnimsMenu.NoAnimationToPlay` | No animation to play | 没有可播放的动画 |
| `AnimsMenu.PressMenuBackToStopThisScenario` | Press Menu Back to stop this scenario | 按“菜单返回”键停止此场景 |
| `AnimsMenu.Scenarios` | Scenarios | 场景 |

### 区域效果 / AreaEffectMenu（41 条）

| 键名 | 英文原文 | 当前中文 |
|---|---|---|
| `AreaEffectMenu.AggressiveDrivers` | Aggressive Drivers | 激进司机 |
| `AreaEffectMenu.AllVehiclesAbandoned` | All Vehicles Abandoned | 所有车辆被遗弃 |
| `AreaEffectMenu.AllVehiclesExploded` | All Vehicles Exploded | 所有车辆爆炸 |
| `AreaEffectMenu.AllVehiclesInvincible` | All Vehicles Invincible | 所有车辆无敌 |
| `AreaEffectMenu.AngryPedsAlsoTargetYou` | Angry Peds Also Target You | 愤怒NPC也会攻击你 |
| `AreaEffectMenu.AngryPedsUseCover` | Angry Peds Use Cover | 愤怒NPC会寻找掩体 |
| `AreaEffectMenu.BoostNPCRadioVolume` | Boost NPC Radio Volume | 提升 NPC 收音机音量 |
| `AreaEffectMenu.BusInteriorLightOnAtNight` | Bus Interior Light On At Night | 夜间开启巴士车内灯 |
| `AreaEffectMenu.CustomWeapon` | Custom Weapon | 自定义武器 |
| `AreaEffectMenu.DestroyCarOnCollision` | Destroy Car On Collision | 碰撞时摧毁汽车 |
| `AreaEffectMenu.EffectsIncludeDrivers` | Effects Include Drivers | 效果包含司机 |
| `AreaEffectMenu.EffectsIncludePilots` | Effects Include Pilots | 效果包含飞行员 |
| `AreaEffectMenu.Enabled` | Enabled | 启用 |
| `AreaEffectMenu.EquipTheStungunAimAtAPedAndAtAnotherPedT` | Equip the Stungun. Aim at a ped and at another ped to start a fight. | 装备电击枪,先瞄准一个 NPC,再瞄准另一个 NPC 以挑起斗殴 |
| `AreaEffectMenu.EveryoneDies` | Everyone Dies | 所有人死亡 |
| `AreaEffectMenu.EveryoneInvincible` | Everyone Invincible | 所有人无敌 |
| `AreaEffectMenu.EveryonePermanentlyCalm` | Everyone Permanently Calm | 所有人永久平静 |
| `AreaEffectMenu.ExplosiveAmmo` | Explosive Ammo | 爆炸弹药 |
| `AreaEffectMenu.ExplosiveMelee` | Explosive Melee | 爆炸近战 |
| `AreaEffectMenu.NPCCleanVehicles` | NPC Clean Vehicles | NPC 车辆清洁 |
| `AreaEffectMenu.NPCDirtyVehicles` | NPC Dirty Vehicles | NPC 车辆脏污 |
| `AreaEffectMenu.NPCNoGravityPeds` | NPC No Gravity Peds | NPC 行人无重力 |
| `AreaEffectMenu.NPCNoGravityVehicles` | NPC No Gravity Vehicles | NPC 车辆无重力 |
| `AreaEffectMenu.NPCShowCurrentHealth` | NPC Show Current Health | NPC 显示当前血量 |
| `AreaEffectMenu.NPCVehiclesColour` | NPC Vehicles Colour | NPC 车辆颜色 |
| `AreaEffectMenu.NPCVehiclesForcedSpeed` | NPC Vehicles Forced Speed | NPC 车辆强制速度 |
| `AreaEffectMenu.NPCVehiclesHaveNeonXenonLights` | NPC Vehicles Have Neon/Xenon Lights | NPC 车辆配备霓虹/氙气灯 |
| `AreaEffectMenu.NPCVehiclesNoLights` | NPC Vehicles No Lights | NPC 车辆无灯光 |
| `AreaEffectMenu.NPCVehiclesReducedGrip` | NPC Vehicles Reduced Grip | NPC 车辆降低抓地力 |
| `AreaEffectMenu.NPCVehiclesUseFullBeam` | NPC Vehicles Use Full Beam | NPC 车辆使用远光灯 |
| `AreaEffectMenu.PedType` | Ped Type | NPC 类型 |
| `AreaEffectMenu.PedsAccuracy` | Peds Accuracy | NPC 射击精度 |
| `AreaEffectMenu.PedsAngry` | Peds Angry | NPC 愤怒 |
| `AreaEffectMenu.PedsArmedWith` | Peds Armed With... | NPC 武装武器为... |
| `AreaEffectMenu.PedsCanSwitchWeapons` | Peds Can Switch Weapons | NPC 可切换武器 |
| `AreaEffectMenu.PedsHealth` | Peds Health | NPC 血量 |
| `AreaEffectMenu.PedsWeapons` | Peds Weapons | NPC 武器 |
| `AreaEffectMenu.ShowVigilanteBlips` | Show Vigilante Blips | 显示义警雷达点 |
| `AreaEffectMenu.SpookedDrivers` | Spooked Drivers | 受惊司机 |
| `AreaEffectMenu.TargetedAngryPeds` | Targeted Angry Peds | 被瞄准的NPC变愤怒 |
| `AreaEffectMenu.VigilanteCitizens` | Vigilante Citizens | 义警市民 |

### 保镖 / BodyguardMenu（84 条）

| 键名 | 英文原文 | 当前中文 |
|---|---|---|
| `BodyguardMenu.AddAllWeaponAttachments` | Add All Weapon Attachments | 添加所有武器配件 |
| `BodyguardMenu.AddNearestPedAsBodyguard` | Add Nearest Ped As Bodyguard | 将最近的 NPC 添加为保镖 |
| `BodyguardMenu.AddRemoveWeapons` | Add/Remove Weapons | 添加/移除武器 |
| `BodyguardMenu.AggressiveDriving` | Aggressive driving | 激进驾驶 |
| `BodyguardMenu.AllBodyguardPrefix` | All bodyguard  | 所有保镖  |
| `BodyguardMenu.AllBodyguardWeaponsDisabled` | All bodyguard weapons disabled | 所有保镖武器已禁用 |
| `BodyguardMenu.AllBodyguardWeaponsEnabled` | All bodyguard weapons enabled | 所有保镖武器已启用 |
| `BodyguardMenu.Animals` | Animals | 动物 |
| `BodyguardMenu.Armed` | Armed | 已武装 |
| `BodyguardMenu.ArmedWith` | Armed With... | 武装武器... |
| `BodyguardMenu.BlipColour` | Blip Colour | 雷达点颜色 |
| `BodyguardMenu.BlipFlashing` | Blip Flashing | 雷达点闪烁 |
| `BodyguardMenu.BlipSize` | Blip Size | 雷达点大小 |
| `BodyguardMenu.BlipSymbol` | Blip Symbol | 雷达点图标 |
| `BodyguardMenu.BodyguardHealth` | Bodyguard Health | 保镖血量 |
| `BodyguardMenu.BodyguardsDismissed` | Bodyguards dismissed | 保镖已解散 |
| `BodyguardMenu.CannotBeHeadshot` | Cannot Be Headshot | 不会被爆头 |
| `BodyguardMenu.CannotSpawnAnyMoreBodyguards` | Cannot spawn any more bodyguards | 无法再生成更多保镖 |
| `BodyguardMenu.CarefulDriving` | Careful driving | 谨慎驾驶 |
| `BodyguardMenu.ChangeModel` | Change Model | 更换模型 |
| `BodyguardMenu.ChooseWeapons` | Choose Weapons | 选择武器 |
| `BodyguardMenu.CouldntFindModelPrefix` | Couldn't find model ' | 找不到模型 ' |
| `BodyguardMenu.CouldntFindModelSuffix` | ' | ' |
| `BodyguardMenu.CreateNewBodyguardSave` | Create New Bodyguard Save | 新建保镖存档 |
| `BodyguardMenu.Delete` | Delete | 删除 |
| `BodyguardMenu.DespawnWhenDeadDismissed` | Despawn When Dead/Dismissed | 死亡/解散后移除 |
| `BodyguardMenu.DifferentWeapons` | Different Weapons | 各自不同的武器 |
| `BodyguardMenu.Disarmed` | Disarmed | 已解除武装 |
| `BodyguardMenu.DismissAllBodyguards` | Dismiss All Bodyguards | 解散所有保镖 |
| `BodyguardMenu.DismissBodyguard` | Dismiss Bodyguard | 解散保镖 |
| `BodyguardMenu.EnableAddRemoveWeaponsOption` | Enable Add/Remove Weapons Option | 启用添加/移除武器选项 |
| `BodyguardMenu.Enabled` | Enabled | 启用 |
| `BodyguardMenu.EnterANewName` | Enter a new name: | 输入新名称: |
| `BodyguardMenu.EnterANumberOfTheBodyguardThatIsAboveHis` | Enter a number of the bodyguard (that is above his head) you want to save: | 输入要保存的保镖头顶编号: |
| `BodyguardMenu.EnterANumberOfTheBodyguardThatIsAboveHis2` | Enter a number of the bodyguard (that is above his head) you want to modify the skin of: | 输入要修改外观的保镖头顶编号: |
| `BodyguardMenu.EnterANumberOfTheBodyguardThatIsAboveHis3` | Enter a number of the bodyguard (that is above his head) you want to modify the weapon of: | 输入要修改武器的保镖头顶编号: |
| `BodyguardMenu.EnterANumberOfTheBodyguardThatIsAboveHis4` | Enter a number of the bodyguard (that is above his head) you want to dismiss: | 输入要解散的保镖头顶编号: |
| `BodyguardMenu.EnterASaveName` | Enter a save name: | 输入存档名称: |
| `BodyguardMenu.EnterBodyguardModelNameEGRandomSavedBody` | Enter bodyguard model name (e.g. random, saved_bodyguards, random_story): | 输入保镖模型名称(如 random、saved_bodyguards、random_story): |
| `BodyguardMenu.EnterNameManually` | Enter Name Manually | 手动输入名称 |
| `BodyguardMenu.Follow` | Follow | 跟随 |
| `BodyguardMenu.FollowInVehicle` | Follow In Vehicle | 乘车跟随 |
| `BodyguardMenu.GroupFormation` | Group Formation | 队形 |
| `BodyguardMenu.InfiniteAmmo` | Infinite Ammo | 无限弹药 |
| `BodyguardMenu.Invincible` | Invincible | 无敌 |
| `BodyguardMenu.MarkOnMap` | Mark On Map | 标记在地图上 |
| `BodyguardMenu.ModifyProps` | Modify Props | 修改配饰 |
| `BodyguardMenu.ModifySkin` | Modify Skin | 修改外观 |
| `BodyguardMenu.ModifyWeapon` | Modify Weapon | 修改武器 |
| `BodyguardMenu.NPCs` | NPCs | NPC |
| `BodyguardMenu.NoBloodAndBulletHoles` | No Blood And Bullet Holes | 无血迹与弹孔 |
| `BodyguardMenu.NoBodyguardsFound` | No bodyguards found | 未找到保镖 |
| `BodyguardMenu.Nothing` | Nothing | 无 |
| `BodyguardMenu.NothingAvailableForThisModel` | Nothing available for this model | 该模型没有可用内容 |
| `BodyguardMenu.Online` | Online | 线上 |
| `BodyguardMenu.OverwriteWithCurrent` | Overwrite With Current | 用当前设置覆盖 |
| `BodyguardMenu.Players` | Players | 玩家 |
| `BodyguardMenu.RAllBodyguardsAreDead` | ~r~All bodyguards are dead | ~r~所有保镖均已死亡 |
| `BodyguardMenu.RandomAppearance` | Random Appearance | 随机外观 |
| `BodyguardMenu.Rename` | Rename | 重命名 |
| `BodyguardMenu.SaveError` | Save error | 保存出错 |
| `BodyguardMenu.SavedBodyguard` | Saved bodyguard | 保镖已保存 |
| `BodyguardMenu.SavedBodyguards` | Saved Bodyguards | 已保存的保镖 |
| `BodyguardMenu.ShareWeaponWithBodyguards` | Share Weapon With Bodyguards | 与保镖共享武器 |
| `BodyguardMenu.ShowBlipNumber` | Show Blip Number | 显示雷达点编号 |
| `BodyguardMenu.ShowBodyguardNumber` | Show Bodyguard Number | 显示保镖编号 |
| `BodyguardMenu.SortByDateSaved` | Date Saved | 按保存日期 |
| `BodyguardMenu.SortByName` | Name | 按名称 |
| `BodyguardMenu.SortBySaveOrder` | Save Order | 按保存顺序 |
| `BodyguardMenu.Spawn` | Spawn | 生成 |
| `BodyguardMenu.SpawnAggressivePed` | Spawn Aggressive Ped | 生成敌对NPC |
| `BodyguardMenu.SpawnBodyguardPrefix` | Spawn Bodyguard:  | 生成保镖:  |
| `BodyguardMenu.SpawnDistance` | Spawn Distance | 生成距离 |
| `BodyguardMenu.SpawnPedPrefix` | Spawn Ped:  | 生成NPC:  |
| `BodyguardMenu.SpawnWithHelmet` | Spawn With Helmet | 佩戴头盔生成 |
| `BodyguardMenu.StayPut` | Stay Put | 原地待命 |
| `BodyguardMenu.ToggleAllWeaponsInCategory` | Toggle All Weapons In Category | 切换类别内所有武器 |
| `BodyguardMenu.ToggleAllWeaponsOff` | Toggle All Weapons Off | 全部武器设为禁用 |
| `BodyguardMenu.ToggleAllWeaponsOn` | Toggle All Weapons On | 全部武器设为启用 |
| `BodyguardMenu.ToggleBodyguardsToFollowPlayer` | Toggle Bodyguards To Follow Player | 切换保镖跟随玩家 |
| `BodyguardMenu.WeaponTints` | Weapon Tints | 武器染色 |
| `BodyguardMenu.WeaponsToggledSuffix` |  weapons toggled |  把武器已切换 |
| `BodyguardMenu.WrongNumber` | Wrong number | 编号错误 |
| `BodyguardMenu.YouDonTHaveAnyBodyguards` | You don't have any bodyguards | 你还没有任何保镖 |

### 通用 / Common（6 条）

| 键名 | 英文原文 | 当前中文 |
|---|---|---|
| `Common.No` | NO | 否 |
| `Common.NotAvailableOnEnhancedYet` | Not available on GTA V Enhanced yet | 暂不支持 GTA V 增强版 |
| `Common.NotAvailableOnLegacy` | Not available on GTA V Legacy | 不支持 GTA V 旧版 |
| `Common.PageOfPage` | ~HUD_COLOUR_GREYLIGHT~ of ~HUD_COLOUR_MENU_YELLOW~ | ~HUD_COLOUR_GREYLIGHT~ / ~HUD_COLOUR_MENU_YELLOW~ |
| `Common.SortBy` | Sort By | 排序方式 |
| `Common.Yes` | YES | 是 |

### 燃油 / FuelMenu（1 条）

| 键名 | 英文原文 | 当前中文 |
|---|---|---|
| `FuelMenu.Version20600OrHigherIsRequired` | Version 2060.0 or higher is required | 需要游戏版本 2060.0 或更高 |

### 快捷键 / HotkeysMenu（5 条）

| 键名 | 英文原文 | 当前中文 |
|---|---|---|
| `HotkeysMenu.Armed` | Armed | 已武装 |
| `HotkeysMenu.Disarmed` | Disarmed | 已解除武装 |
| `HotkeysMenu.HasUnrecognisedFunctionSuffix` |  has unrecognised function |  功能无法识别 |
| `HotkeysMenu.HotkeyPrefix` | Hotkey  | 热键  |
| `HotkeysMenu.KeyNotBound` | Key Not Bound | 未绑定按键 |

### 车辆内饰颜色 / InteriorColsMenu（4 条）

| 键名 | 英文原文 | 当前中文 |
|---|---|---|
| `InteriorColsMenu.DashColorHUDCOLOURGREYLIGHT161` | Dash Color ~HUD_COLOUR_GREYLIGHT~(161) | 仪表台颜色 ~HUD_COLOUR_GREYLIGHT~(161) |
| `InteriorColsMenu.PlayerIsnTInAVehicle` | Player isn't in a vehicle | 玩家不在载具中 |
| `InteriorColsMenu.ThisVehicleIsNotSupported` | This vehicle is not supported | 不支持此载具 |
| `InteriorColsMenu.TrimColorHUDCOLOURGREYLIGHT161` | Trim Color ~HUD_COLOUR_GREYLIGHT~(161) | 内饰颜色 ~HUD_COLOUR_GREYLIGHT~(161) |

### 室内装修 / InteriorCustomizationMenu（19 条）

| 键名 | 英文原文 | 当前中文 |
|---|---|---|
| `InteriorCustomizationMenu.ALoadDialogShouldAppearShortly` | A load dialog should appear shortly... | 加载对话框即将出现... |
| `InteriorCustomizationMenu.ASaveDialogShouldAppearShortly` | A save dialog should appear shortly... | 保存对话框即将出现... |
| `InteriorCustomizationMenu.ApplyingCustomization` | Applying customization... | 正在应用自定义... |
| `InteriorCustomizationMenu.EnterInterior` | Enter Interior | 进入室内 |
| `InteriorCustomizationMenu.EnterRoom` | Enter | 进入 |
| `InteriorCustomizationMenu.ExportCustomization` | Export Customization | 导出自定义 |
| `InteriorCustomizationMenu.ExportCustomizationEllipsis` | Export Customization... | 导出自定义... |
| `InteriorCustomizationMenu.FileFoundParsingContent` | File found - parsing content... | 找到文件 - 正在解析内容... |
| `InteriorCustomizationMenu.ImportCustomization` | Import Customization | 导入自定义 |
| `InteriorCustomizationMenu.ImportCustomizationEllipsis` | Import Customization... | 导入自定义... |
| `InteriorCustomizationMenu.ImportFailed` | Import failed | 导入失败 |
| `InteriorCustomizationMenu.ImportWrongInterior` | ~r~That file is for a different interior | ~r~该文件属于其他室内场景 |
| `InteriorCustomizationMenu.ImportedSuccessfully` | Imported successfully | 导入成功 |
| `InteriorCustomizationMenu.LoadCancelledFailed` | Load cancelled/failed | 加载已取消/失败 |
| `InteriorCustomizationMenu.SaveCancelled` | Save cancelled | 保存已取消 |
| `InteriorCustomizationMenu.SavedToXMLSuccessfully` | Saved to XML successfully | 成功保存为 XML |
| `InteriorCustomizationMenu.SavingCustomization` | Saving customization... | 正在保存自定义... |
| `InteriorCustomizationMenu.SavingToXMLFailed` | Saving to XML failed | 保存 XML 失败 |
| `InteriorCustomizationMenu.Tint` | Tint | 色调 |

### 主菜单及玩家 / MainMenu（78 条）

| 键名 | 英文原文 | 当前中文 |
|---|---|---|
| `MainMenu.AllSettingsResetToDefaults` | All settings reset to defaults | 所有设置已恢复默认 |
| `MainMenu.ApplyNow` | Apply Now | 立即应用 |
| `MainMenu.ApplyOnLoadRespawnChange` | Apply On Load/Respawn/Change | 在读取/重生/切换时应用 |
| `MainMenu.Bodyguards` | Bodyguards | 保镖 |
| `MainMenu.CharacterAbilityStats` | Character Ability Stats | 角色特殊能力数值 |
| `MainMenu.CopsReactToPrisonClothes` | Cops React To Prison Clothes | 警察对囚服有反应 |
| `MainMenu.DisablePlayerSwitchingWhileFugitive` | Disable Player Switching While Fugitive | 被通缉时禁用角色切换 |
| `MainMenu.Drunk` | Drunk | 醉酒 |
| `MainMenu.ENTCouldnTOpenTheDatabaseExiting` | ENT couldn't open the database - exiting | ENT 无法打开数据库 - 正在退出 |
| `MainMenu.Enable` | Enable | 启用 |
| `MainMenu.EnterPunchStrength` | Enter punch strength: | 输入出拳力度: |
| `MainMenu.EnterPunchStrength2` | Enter Punch Strength | 输入出拳力度 |
| `MainMenu.EscapeFailurePayment` | Escape Failure Payment | 逃脱失败罚金 |
| `MainMenu.FallingAnimationIsDisabled` | Falling animation is disabled | 摔倒动画已禁用 |
| `MainMenu.FallingAnimationIsEnabled` | Falling animation is enabled | 摔倒动画已启用 |
| `MainMenu.FastRun` | Fast Run | 快速奔跑 |
| `MainMenu.FastSwim` | Fast Swim | 快速游泳 |
| `MainMenu.Firearms` | Firearms | 火器 |
| `MainMenu.FistsOnly` | Fists Only | 仅拳头 |
| `MainMenu.FreezeWantedLevel` | Freeze Wanted Level | 冻结通缉等级 |
| `MainMenu.HUDCOLOURMENUYELLOWENTHUDCOLOURWHITEIsIn` | ~HUD_COLOUR_MENU_YELLOW~ENT~HUD_COLOUR_WHITE~ is initializing... | ~HUD_COLOUR_MENU_YELLOW~ENT~HUD_COLOUR_WHITE~ 正在初始化... |
| `MainMenu.HUDCOLOURMENUYELLOWENTHUDCOLOURWHITEIsNo` | ~HUD_COLOUR_MENU_YELLOW~ENT ~HUD_COLOUR_WHITE~is not for use online | ~HUD_COLOUR_MENU_YELLOW~ENT ~HUD_COLOUR_WHITE~不能在线上模式使用 |
| `MainMenu.HancockMode` | Hancock Mode | 汉考克模式 |
| `MainMenu.HardcoreMode` | Hardcore Mode | 硬核模式 |
| `MainMenu.HealthRegenerationRate` | Health Regeneration Rate | 血量恢复速度 |
| `MainMenu.HoldJumpToUseYourForce` | Hold 'Jump' to use your force. | 按住“跳跃”键使用你的原力 |
| `MainMenu.InvincibilityOFF` | Invincibility OFF | 无敌 关 |
| `MainMenu.InvincibilityON` | Invincibility ON | 无敌 开 |
| `MainMenu.LessAggressivePolicePursuit` | Less Aggressive Police Pursuit | 降低警察追捕强度 |
| `MainMenu.Levitation` | Levitation | 悬浮 |
| `MainMenu.LimpIfInjured` | Limp If Injured | 受伤时跛行 |
| `MainMenu.Locations` | Locations | 地点 |
| `MainMenu.MaxWantedLevel` | Max Wanted Level | 最高通缉等级 |
| `MainMenu.MeleeWeapons` | Melee Weapons | 近战武器 |
| `MainMenu.Miscellaneous` | Miscellaneous | 杂项 |
| `MainMenu.MorePrisonersAtYard` | More Prisoners At Yard | 监狱院内更多囚犯 |
| `MainMenu.NPCRagdollIfShot` | NPC Ragdoll If Shot | NPC 中弹时布娃娃化 |
| `MainMenu.NoPoliceBoats` | No Police Boats | 无警用船只 |
| `MainMenu.NoPoliceHelicopters` | No Police Helicopters | 无警用直升机 |
| `MainMenu.NoRagdoll` | No Ragdoll | 无布娃娃效果 |
| `MainMenu.NoRoadBlocks` | No Road Blocks | 无路障 |
| `MainMenu.NoSWATVehicles` | No SWAT Vehicles | 无特警载具 |
| `MainMenu.NumberOfStarsAfterEscaping` | Number Of Stars After Escaping | 逃脱后的通缉星数 |
| `MainMenu.Objects` | Objects | 对象 |
| `MainMenu.PedsReactToPrisonClothes` | Peds React To Prison Clothes | NPC 对囚服有反应 |
| `MainMenu.Player` | Player | 玩家 |
| `MainMenu.PlayerForceShield` | Player Force Shield | 玩家力场护盾 |
| `MainMenu.PlayerHealed` | Player healed | 玩家已回满血 |
| `MainMenu.PlayerImprisonedIf` | Player Imprisoned If | 玩家入狱条件 |
| `MainMenu.PlayerInvisible` | Player invisible | 玩家已隐身 |
| `MainMenu.PlayerNoLongerInvisible` | Player no longer invisible | 玩家已取消隐身 |
| `MainMenu.PoliceIgnoreYou` | Police Ignore You | 警察无视你 |
| `MainMenu.PowerPunch` | Power Punch | 强力重拳 |
| `MainMenu.PowerPunchStrength` | Power Punch Strength | 重拳力度 |
| `MainMenu.RagdollIfShot` | Ragdoll If Shot | 中弹时布娃娃化 |
| `MainMenu.ResetAllSettings` | Reset All Settings | 重置所有设置 |
| `MainMenu.RunningSpeed` | Running Speed: | 奔跑速度: |
| `MainMenu.SetPlayerArmor` | Set Player Armor | 设置玩家护甲 |
| `MainMenu.SetPlayerHealth` | Set Player Health | 设置玩家血量 |
| `MainMenu.SettingsWereApplied` | Settings were applied | 设置已应用 |
| `MainMenu.ShakeCameraIfInjured` | Shake Camera If Injured | 受伤时镜头晃动 |
| `MainMenu.ShakeCameraIfShot` | Shake Camera If Shot | 中弹时镜头晃动 |
| `MainMenu.SuperJump` | Super Jump | 超级跳 |
| `MainMenu.Time` | Time | 时间 |
| `MainMenu.TimeToDischarge` | Time To Discharge | 出狱时间 |
| `MainMenu.Vehicles` | Vehicles | 载具 |
| `MainMenu.WalkingStyle1` | Walking Style 1 | 步态样式 1 |
| `MainMenu.WalkingStyle2` | Walking Style 2 | 步态样式 2 |
| `MainMenu.WantedLevelCleared` | Wanted level cleared | 通缉等级已清除 |
| `MainMenu.WantedLevelFrozen` | Wanted Level Frozen | 通缉等级已冻结 |
| `MainMenu.WantedLevelUnfrozen` | Wanted Level Unfrozen | 通缉等级已解冻 |
| `MainMenu.WantedStarsIfSeen` | Wanted Stars If Seen | 被发现时的通缉星数 |
| `MainMenu.WantedStatusAt` | Wanted Status At | 通缉状态于 |
| `MainMenu.WarningEnableManualModeToUseIt` | ~r~Warning! Enable Manual Mode To Use It | ~r~警告!请启用手动模式才能使用 |
| `MainMenu.Weapons` | Weapons | 武器 |
| `MainMenu.WhoopsENTCrashed` | Whoops, ENT crashed! | 哎呀,ENT 崩溃了! |
| `MainMenu.World` | World | 世界 |
| `MainMenu.YouHaveDestroyedThisVehicleSEngineForSom` | You have destroyed this vehicle's engine for some reason | 你不知为何毁掉了这辆车的引擎 |

### 杂项 / MiscMenu（59 条）

| 键名 | 英文原文 | 当前中文 |
|---|---|---|
| `MiscMenu.AmountPerMinute` | Amount Per Minute | 每分钟数量 |
| `MiscMenu.AnimationType` | Animation Type | 动画类型 |
| `MiscMenu.BoostRadioVolume` | Boost Radio Volume | 提升收音机音量 |
| `MiscMenu.CanTUsePhoneIfZeroBalance` | Can't Use Phone If Zero Balance | 余额为零时无法使用手机 |
| `MiscMenu.ConsistentRadioVolume` | Consistent Radio Volume | 收音机音量保持一致 |
| `MiscMenu.ControlNavigation` | Control Navigation | 手柄导航 |
| `MiscMenu.DefaultPauseMenuTab` | Default Pause Menu Tab | 暂停菜单默认标签页 |
| `MiscMenu.DefaultPhoneModel` | Default Phone Model | 默认手机型号 |
| `MiscMenu.DisableControllerInTrainer` | Disable Controller Input In Trainer | 训练器中禁用手柄输入 |
| `MiscMenu.DisablePhoneIfMenuOpen` | Disable Phone If Menu Open | 菜单打开时禁用手机 |
| `MiscMenu.DisableRecording` | Disable Recording | 禁用录制 |
| `MiscMenu.DynamicHealthBar` | Dynamic Health Bar | 动态血条 |
| `MiscMenu.ENTMenuColorsReset` | ENT menu colors reset | ENT 菜单颜色已重置 |
| `MiscMenu.Enable` | Enable | 启用 |
| `MiscMenu.EnablePhoneBill` | Enable Phone Bill | 启用手机话费 |
| `MiscMenu.EnterCutsceneNameEGMphNarFinExtOrBmadInt` | Enter cutscene name (e.g. mph_nar_fin_ext or bmad_intro): | 输入过场动画名称(如 mph_nar_fin_ext 或 bmad_intro): |
| `MiscMenu.EnterNameManually` | Enter Name Manually | 手动输入名称 |
| `MiscMenu.FirstFreeSeconds` | First Free Seconds | 首次免费秒数 |
| `MiscMenu.FirstPersonCutsceneCamera` | First Person Cutscene Camera | 过场动画第一人称镜头 |
| `MiscMenu.FreezeRadioToStation` | Freeze Radio To Station | 锁定收音机电台 |
| `MiscMenu.FrozenTime` | Frozen Time | 已冻结的时间 |
| `MiscMenu.GameVersionOutdatedThisRequires144Onward` | Game version outdated. This requires 1.44 onwards to function! | 游戏版本过旧,此功能需要 1.44 及以上版本! |
| `MiscMenu.HideHUD` | Hide HUD | 隐藏 HUD |
| `MiscMenu.HidePlayerInfoInPauseMenu` | Hide Player Info In Pause Menu | 暂停菜单中隐藏玩家信息 |
| `MiscMenu.HotkeySetup` | Hotkey Setup | 热键设置 |
| `MiscMenu.IncludeNkjellmanSExtraScenery` | Include Nkjellman's Extra Scenery | 包含 Nkjellman 的额外场景 |
| `MiscMenu.MenuColors` | Menu Colors | 菜单颜色 |
| `MiscMenu.MenuScale` | Menu Scale | 菜单缩放 |
| `MiscMenu.MenuScrolling` | Menu Scrolling | 菜单滚动 |
| `MiscMenu.MouseMode` | Mouse Mode | 鼠标模式 |
| `MiscMenu.NextRadioTrack` | Next Radio Track | 下一首电台曲目 |
| `MiscMenu.NoNotifications` | No Notifications | 无通知 |
| `MiscMenu.NoPhone` | No Phone | 无手机 |
| `MiscMenu.NoPhoneOnHUDWhileInFirstPerson` | No Phone On HUD While In First Person | 第一人称时 HUD 不显示手机 |
| `MiscMenu.NoScriptedBlurSlowdown` | No Scripted Blur &amp; Slowdown | 无脚本模糊与慢动作 |
| `MiscMenu.None` | None | 无 |
| `MiscMenu.PauseGameWhenMenuOpen` | Pause Game When Menu Open | 菜单打开时暂停游戏 |
| `MiscMenu.PhoneBill` | Phone Bill | 手机话费 |
| `MiscMenu.PortableRadio` | Portable Radio | 便携式收音机 |
| `MiscMenu.RadioInPoliceVehicle` | Radio In Police Vehicle | 警车载具收音机 |
| `MiscMenu.RadioIsFrozenToStationPrefix` | Radio is frozen to station  | 收音机已锁定电台  |
| `MiscMenu.RadioIsNoLongerFrozenToAStation` | Radio is no longer frozen to a station | 收音机已解除电台锁定 |
| `MiscMenu.RadioOff` | Radio Off | 收音机关闭 |
| `MiscMenu.RadioStationShuffle` | Radio Station Shuffle | 电台随机切换 |
| `MiscMenu.ResetMenuColors` | Reset Menu Colors | 重置菜单颜色 |
| `MiscMenu.RestoreMissingRadioStation` | Restore Missing Radio Station | 恢复缺失的电台 |
| `MiscMenu.SaveMenuColorConfig` | Save Menu Color Config | 保存菜单颜色配置 |
| `MiscMenu.SavedToINIFile` | Saved to INI file | 已保存到 INI 文件 |
| `MiscMenu.ShowHUDIfMapMarkerSetOnly` | Show HUD If Map Marker Set Only | 仅设置了地图标记时显示 HUD |
| `MiscMenu.ShowHUDIfPhoneInHandOnly` | Show HUD If Phone In Hand Only | 仅手持手机时显示 HUD |
| `MiscMenu.ShowHUDInVehicleOnly` | Show HUD In Vehicle Only | 仅在载具中显示 HUD |
| `MiscMenu.ShowHelpControls` | Show Help &amp; Controls | 显示帮助与操作 |
| `MiscMenu.ShowStatusMessageOnStartup` | Show Status Message On Startup | 启动时显示状态消息 |
| `MiscMenu.ShowVehiclePreviews` | Show Vehicle Previews | 显示载具预览 |
| `MiscMenu.StopPressJumpToStop` | Stop [Press Jump To Stop] | 停止 [按跳跃键停止] |
| `MiscMenu.SwitchCamera` | Switch Camera | 切换镜头 |
| `MiscMenu.ToggleAirbrakeModeF6ToOpenClose` | Toggle Airbrake Mode [F6 to open/close] | 切换空中刹车模式 [F6 开/关] |
| `MiscMenu.Transparency` | Transparency | 透明度 |
| `MiscMenu.UsePhoneWhileOnBike` | Use Phone While On Bike | 骑车时使用手机 |

### 霓虹灯 / NeonMenu（6 条）

| 键名 | 英文原文 | 当前中文 |
|---|---|---|
| `NeonMenu.CanTAddNeonLightsToThisVehicle` | Can't add neon lights to this vehicle | 无法为此载具添加霓虹灯 |
| `NeonMenu.EnableNeonsPrefix` | Enable Neons:  | 启用霓虹灯:  |
| `NeonMenu.PlayerIsnTInAVehicle` | Player isn't in a vehicle | 玩家不在载具中 |
| `NeonMenu.RErrorRCanTAddNeonLightsToThisVehicle` | ~r~Error:~r~ Can't add neon lights to this vehicle | ~r~错误:~r~ 无法为此载具添加霓虹灯 |
| `NeonMenu.RErrorRPlayerIsnTInAVehicle` | ~r~Error:~r~ Player isn't in a vehicle | ~r~错误:~r~ 玩家不在载具中 |
| `NeonMenu.ToggleAllNeonLights` | Toggle All Neon Lights | 切换所有霓虹灯 |

### 喷漆 / PaintMenu（29 条）

| 键名 | 英文原文 | 当前中文 |
|---|---|---|
| `PaintMenu.Apply` | Apply | 应用 |
| `PaintMenu.Clean` | Clean | 清洁 |
| `PaintMenu.CreateNewColourSet` | Create New Colour Set | 新建颜色方案 |
| `PaintMenu.Delete` | Delete | 删除 |
| `PaintMenu.DirtLevel` | Dirt Level | 脏污程度 |
| `PaintMenu.DirtySuffix` | % Dirty | % 脏污 |
| `PaintMenu.EnterANewName` | Enter a new name: | 输入新名称: |
| `PaintMenu.EnterVehicleColoursSaveName` | Enter vehicle colours save name: | 输入载具颜色存档名称: |
| `PaintMenu.FadedSuffix` | % Faded | % 褪色 |
| `PaintMenu.FreshPaint` | Fresh Paint | 新漆面 |
| `PaintMenu.FullyDirty` | Fully Dirty | 完全脏污 |
| `PaintMenu.FullyFaded` | Fully Faded | 完全褪色 |
| `PaintMenu.LiveriesPrefix` | Liveries ( | 涂装 ( |
| `PaintMenu.LiveryPrefix` | Livery # | 涂装 # |
| `PaintMenu.NoLiveriesForThisVehicle` | No liveries for this vehicle ［历史／注释项］ | 此载具没有涂装 |
| `PaintMenu.OverwriteWithCurrent` | Overwrite With Current | 用当前设置覆盖 |
| `PaintMenu.PaintFade` | Paint Fade | 漆面褪色 |
| `PaintMenu.PaintFadeIsOnlyApplicableToCertainVehicl` | Paint fade is only applicable to certain vehicles | 漆面褪色仅适用于部分载具 |
| `PaintMenu.PlayerIsnTInAVehicle` | Player isn't in a vehicle | 玩家不在载具中 |
| `PaintMenu.Randomize` | Randomize | 随机 |
| `PaintMenu.RandomizeColours` | Randomize Colours | 随机颜色 |
| `PaintMenu.Rename` | Rename | 重命名 |
| `PaintMenu.SaveError` | Save error | 保存出错 |
| `PaintMenu.SavedColour` | Saved colour | 颜色已保存 |
| `PaintMenu.SavedColourPrefix` | Saved Colour  | 已保存颜色  |
| `PaintMenu.SavedColours` | Saved Colours | 已保存的颜色 |
| `PaintMenu.SortByDateSaved` | Date Saved | 按保存日期 |
| `PaintMenu.SortByName` | Name | 按名称 |
| `PaintMenu.SortBySaveOrder` | Save Order | 按保存顺序 |

### 物体 / PropsMenu（78 条）

| 键名 | 英文原文 | 当前中文 |
|---|---|---|
| `PropsMenu.ALoadDialogShouldAppearShortly` | A load dialog should appear shortly... | 加载对话框即将出现... |
| `PropsMenu.ASaveDialogShouldAppearShortly` | A save dialog should appear shortly... | 保存对话框即将出现... |
| `PropsMenu.AlphaOpacity` | Alpha (Opacity) | Alpha(不透明度) |
| `PropsMenu.CameraFailure` | Camera failure | 镜头故障 |
| `PropsMenu.CheckObjectLimit` | Check Object Limit | 检查对象数量上限 |
| `PropsMenu.CouldntFindModelPrefix` | Couldn't find model ' | 找不到模型 ' |
| `PropsMenu.CouldntFindModelSuffix` | ' | ' |
| `PropsMenu.CreateNewSavedObjectSet` | Create New Saved Object Set | 新建已保存对象集 |
| `PropsMenu.CustomExplosions` | Custom Explosions | 自定义爆炸 |
| `PropsMenu.Delete` | Delete | 删除 |
| `PropsMenu.DeleteThisObject` | Delete This Object | 删除此对象 |
| `PropsMenu.DoneMiddle` |  of  |  /  |
| `PropsMenu.DonePrefix` | Done  | 完成  |
| `PropsMenu.EditSpawnedObjects` | Edit Spawned Objects | 编辑已生成的对象 |
| `PropsMenu.EllipsisSuffix` | ... | ... |
| `PropsMenu.EnterAName` | Enter a name: | 输入名称: |
| `PropsMenu.EnterANewName` | Enter a new name: | 输入新名称: |
| `PropsMenu.EnterASaveName` | Enter a save name: | 输入存档名称: |
| `PropsMenu.EnterNameManually` | Enter Name Manually | 手动输入名称 |
| `PropsMenu.EnterPropNameEGPropFruitBasket` | Enter prop name (e.g. prop_fruit_basket): | 输入道具名称(如 prop_fruit_basket): |
| `PropsMenu.ErrorSavingObjects` | Error saving objects | 保存对象出错 |
| `PropsMenu.ExplodeThisObjectDefault` | Explode This Object (Default) | 爆炸此对象(默认) |
| `PropsMenu.FailedToCreatePrefix` | Failed to create  | 无法创建  |
| `PropsMenu.FailedToLoadIPL` | Failed to load IPL ［历史／注释项］ | IPL 加载失败 |
| `PropsMenu.HasGravity` | Has Gravity? | 有重力? |
| `PropsMenu.Immovable` | Immovable? | 固定不动? |
| `PropsMenu.ImportObjectSetFromXML` | Import Object Set From XML | 从 XML 导入对象集 |
| `PropsMenu.Invincible` | Invincible? | 无敌? |
| `PropsMenu.LoadObjectSetFromXML` | Load Object Set From XML | 从 XML 加载对象集 |
| `PropsMenu.LoadedIPL` | Loaded IPL ［历史／注释项］ | IPL 已加载 |
| `PropsMenu.ModelIsNotValidSuffix` |  is not valid |  无效 |
| `PropsMenu.ModelPrefix` | Model  | 模型  |
| `PropsMenu.MoveThisObject` | Move This Object | 移动此对象 |
| `PropsMenu.NoSpawnedObjectsCreateSomeFirst` | No spawned objects - create some first | 没有已生成的对象 - 请先创建一些 |
| `PropsMenu.ObjectDeleted` | Object deleted | 对象已删除 |
| `PropsMenu.ObjectFileFoundParsingContent` | Object file found - parsing content... | 找到对象文件 - 正在解析内容... |
| `PropsMenu.ObjectImportIntoDatabaseFailed` | Object import into database failed | 对象导入数据库失败 |
| `PropsMenu.ObjectLimitReachedPrefix` | Object limit ( | 对象数量上限 ( |
| `PropsMenu.ObjectLimitReachedSuffix` | ) reached - please remove some first | ) 已达上限 - 请先移除一些 |
| `PropsMenu.ObjectLoadCancelled` | Object load cancelled | 对象加载已取消 |
| `PropsMenu.ObjectLoadCancelledFailed` | Object load cancelled/failed | 对象加载已取消/失败 |
| `PropsMenu.ObjectLoadFailed` | Object load failed | 对象加载失败 |
| `PropsMenu.ObjectSpawner` | Object Spawner | 对象生成器 |
| `PropsMenu.ObjectSuffix` |  object |  个对象 |
| `PropsMenu.ObjectsCreatedSuffix` |  objects created |  个对象已生成 |
| `PropsMenu.ObjectsImportedSuccessfully` | Objects imported successfully | 对象导入成功 |
| `PropsMenu.OnFire` | On Fire? | 着火? |
| `PropsMenu.OutOfAPossiblePrefix` |  out of a possible  |  / 共  |
| `PropsMenu.OverwriteWithCurrent` | Overwrite With Current | 用当前设置覆盖 |
| `PropsMenu.RemoveAllSpawnedObjects` | Remove All Spawned Objects | 移除所有已生成对象 |
| `PropsMenu.RemovedSuffix` |  removed |  已移除 |
| `PropsMenu.Rename` | Rename | 重命名 |
| `PropsMenu.RequestIPLManually` | Request IPL Manually ［历史／注释项］ | 手动请求 IPL |
| `PropsMenu.SaveCancelled` | Save cancelled | 保存已取消 |
| `PropsMenu.SaveObjectSetPrefix` | Save Object Set " | 保存对象集 \" |
| `PropsMenu.SaveObjectSetSuffix` | " | \" |
| `PropsMenu.SaveToXML` | Save To XML | 保存为 XML |
| `PropsMenu.SavedObjectSetPrefix` | Saved Object Set  | 已保存对象集  |
| `PropsMenu.SavedObjectSets` | Saved Object Sets | 已保存的对象集 |
| `PropsMenu.SavedObjectsSuccessfully` | Saved objects successfully | 对象保存成功 |
| `PropsMenu.SavedToXMLSuccessfully` | Saved to XML successfully | 成功保存为 XML |
| `PropsMenu.SavingObjects` | Saving objects... | 正在保存对象... |
| `PropsMenu.SavingPrefix` | Saving  | 正在保存  |
| `PropsMenu.SavingToXMLFailed` | Saving to XML failed | 保存 XML 失败 |
| `PropsMenu.SortByDateSaved` | Date Saved | 按保存日期 |
| `PropsMenu.SortByName` | Name | 按名称 |
| `PropsMenu.SortBySaveOrder` | Save Order | 按保存顺序 |
| `PropsMenu.SpawnAllInCategory` | Spawn All In Category ［历史／注释项］ | 生成类别内全部对象 |
| `PropsMenu.SpawnObjects` | Spawn Objects | 生成对象 |
| `PropsMenu.SpawnOfObjectSetCompleted` | Spawn of object set completed | 对象集生成完毕 |
| `PropsMenu.SpawnOptions` | Spawn Options | 生成选项 |
| `PropsMenu.SpawnParam1` | Spawn Param 1 ［历史／注释项］ | 生成参数 1 |
| `PropsMenu.SpawnParam2` | Spawn Param 2 ［历史／注释项］ | 生成参数 2 |
| `PropsMenu.SpawnParam3` | Spawn Param 3 ［历史／注释项］ | 生成参数 3 |
| `PropsMenu.SpawnedPrefix` | Spawned  | 已生成  |
| `PropsMenu.TeleportToObject` | Teleport To Object | 传送到对象 |
| `PropsMenu.Teleported` | Teleported | 已传送 |
| `PropsMenu.TryingToSpawnAllObjectsInSet` | Trying to spawn all objects in set... | 正在尝试生成集合内所有对象... |

### 交通规则 / RoadLawsMenu（13 条）

| 键名 | 英文原文 | 当前中文 |
|---|---|---|
| `RoadLawsMenu.FINEDFORAVEHICLEACCIDENT` | FINED FOR A VEHICLE ACCIDENT | 因车辆事故被罚款 |
| `RoadLawsMenu.FINEDFORDRIVINGAGAINSTTRAFFIC` | FINED FOR DRIVING AGAINST TRAFFIC | 因逆行被罚款 |
| `RoadLawsMenu.FINEDFORDRIVINGONTHEPAVEMENT` | FINED FOR DRIVING ON THE PAVEMENT | 因在人行道上驾驶被罚款 |
| `RoadLawsMenu.FINEDFORDRIVINGWITHOUTHEADLIGHTS` | FINED FOR DRIVING WITHOUT HEADLIGHTS | 因未开车灯驾驶被罚款 |
| `RoadLawsMenu.FINEDFOREVADINGTHEPOLICE` | FINED FOR EVADING THE POLICE | 因逃避警察被罚款 |
| `RoadLawsMenu.FINEDFORNOTWEARINGAHELMETWHILEDRIVING` | FINED FOR NOT WEARING A HELMET WHILE DRIVING | 因驾驶未戴头盔被罚款 |
| `RoadLawsMenu.FINEDFORRUNNINGAREDLIGHT` | FINED FOR RUNNING A REDLIGHT | 因闯红灯被罚款 |
| `RoadLawsMenu.FINEDFORSPEEDINGINTHECITY` | FINED FOR SPEEDING IN THE CITY | 因市区超速被罚款 |
| `RoadLawsMenu.FINEDFORSPEEDINGONAFREEWAY` | FINED FOR SPEEDING ON A FREEWAY | 因高速超速被罚款 |
| `RoadLawsMenu.FINEDFORUSINGADAMAGEDVEHICLE` | FINED FOR USING A DAMAGED VEHICLE | 因使用受损车辆被罚款 |
| `RoadLawsMenu.FINEDFORUSINGAMOBILEPHONEWHILEDRIVING` | FINED FOR USING A MOBILE PHONE WHILE DRIVING | 因驾驶时使用手机被罚款 |
| `RoadLawsMenu.FINEDFORUSINGASTOLENVEHICLE` | FINED FOR USING A STOLEN VEHICLE | 因使用被盗车辆被罚款 |
| `RoadLawsMenu.YouReBeingArrestedBecauseYouHaveNoMoneyT` | You're being arrested because you have no money to pay the fine | 你没有钱支付罚款,正在被逮捕 |

### 角色外观 / SkinsMenu（37 条）

| 键名 | 英文原文 | 当前中文 |
|---|---|---|
| `SkinsMenu.Animals` | Animals | 动物 |
| `SkinsMenu.ApplyToPlayer` | Apply To Player | 应用到玩家 |
| `SkinsMenu.AutoApplyLastSavedSkin` | Auto Apply Last Saved Skin | 自动应用上次保存的外观 |
| `SkinsMenu.ChangeSkin` | Change Skin | 更换外观 |
| `SkinsMenu.ClearProps` | Clear Props | 清除配饰 |
| `SkinsMenu.CouldntFindModelPrefix` | Couldn't find model ' | 找不到模型 ' |
| `SkinsMenu.CouldntFindModelSuffix` | ' | ' |
| `SkinsMenu.CreateNewSkinSave` | Create New Skin Save | 新建外观存档 |
| `SkinsMenu.Delete` | Delete | 删除 |
| `SkinsMenu.EnterANewName` | Enter a new name: | 输入新名称: |
| `SkinsMenu.EnterASaveName` | Enter a save name: | 输入存档名称: |
| `SkinsMenu.EnterModelSkinNameEGCsbAgent` | Enter model skin name (e.g. csb_agent): | 输入模型外观名称(如 csb_agent): |
| `SkinsMenu.EnterNameManually` | Enter Name Manually | 手动输入名称 |
| `SkinsMenu.GiveHelmet` | Give Helmet | 给予头盔 |
| `SkinsMenu.ModifyCurrentSkin` | Modify Current Skin | 修改当前外观 |
| `SkinsMenu.ModifyProps` | Modify Props | 修改配饰 |
| `SkinsMenu.NPCs` | NPCs | NPC |
| `SkinsMenu.NoBloodAndBulletHoles` | No Blood And Bullet Holes | 无血迹与弹孔 |
| `SkinsMenu.Nothing` | Nothing | 无 |
| `SkinsMenu.NothingAvailableForThisModel` | Nothing available for this model | 该模型没有可用内容 |
| `SkinsMenu.OnlineNPCs` | Online NPCs | 线上 NPC |
| `SkinsMenu.OverwriteWithCurrent` | Overwrite With Current | 用当前设置覆盖 |
| `SkinsMenu.PersistentProps` | Persistent Props | 持久配饰 |
| `SkinsMenu.PlayerModel` | Player Model | 玩家模型 |
| `SkinsMenu.Players` | Players | 玩家 |
| `SkinsMenu.RandomizeAppearance` | Randomize Appearance | 随机外观 |
| `SkinsMenu.RandomizeHeadAccessories` | Randomize Head Accessories | 随机头部配饰 |
| `SkinsMenu.Rename` | Rename | 重命名 |
| `SkinsMenu.ResetCurrentSkin` | Reset Current Skin | 重置当前外观 |
| `SkinsMenu.SaveError` | Save error | 保存出错 |
| `SkinsMenu.SavedAppearances` | Saved Appearances | 已保存的外观 |
| `SkinsMenu.SavedSkin` | Saved skin | 外观已保存 |
| `SkinsMenu.SavedSkinPrefix` | Saved Skin  | 已保存外观  |
| `SkinsMenu.SortByDateSaved` | Date Saved | 按保存日期 |
| `SkinsMenu.SortByName` | Name | 按名称 |
| `SkinsMenu.SortBySaveOrder` | Save Order | 按保存顺序 |
| `SkinsMenu.UsingDefaultModelSkin` | Using default model skin | 使用默认模型外观 |

### 传送 / TeleportMenu（31 条）

| 键名 | 英文原文 | 当前中文 |
|---|---|---|
| `TeleportMenu.Altitude` | Altitude: | 高度: |
| `TeleportMenu.AutoTeleportIntoCustomizedInteriors` | Auto-Teleport Into Customized Interiors | 自动传送进已自定义的室内 |
| `TeleportMenu.ChauffeurModel` | Chauffeur Model | 司机模型 |
| `TeleportMenu.ChauffeurToMarker` | Chauffeur To Marker | 专车送至标记点 |
| `TeleportMenu.DriveToMarker` | Drive To Marker | 驾车前往标记点 |
| `TeleportMenu.DrivingStyle` | Driving Style | 驾驶风格 |
| `TeleportMenu.Enabled` | Enabled | 启用 |
| `TeleportMenu.EnterXYZCoordinatesUseSpaceOrCommaAsASep` | Enter X, Y, Z coordinates. Use space or comma as a separator. Type 'Random' for a random location. | 输入 X、Y、Z 坐标,用空格或逗号分隔。输入 'Random' 可随机传送。 |
| `TeleportMenu.GoToLastVehicle` | Go To Last Vehicle | 前往上一次的载具 |
| `TeleportMenu.GoToMissionMarker` | Go To Mission Marker | 前往任务标记点 |
| `TeleportMenu.GoToNearestVehicleAsPassenger` | Go To Nearest Vehicle As Passenger | 以乘客身份进入最近的载具 |
| `TeleportMenu.JumpToCoordinates` | Jump To Coordinates | 跳转至坐标 |
| `TeleportMenu.LandAtDestination` | Land At Destination | 在目的地降落 |
| `TeleportMenu.LoadCayoPericoIslandAutomatically` | Load Cayo Perico Island Automatically | 自动加载佩里科岛 |
| `TeleportMenu.LoadExtraMapStuffAutomatically` | Load Extra Map Stuff Automatically | 自动加载额外地图内容 |
| `TeleportMenu.LoadOnlineMap` | Load Online Map | 加载线上地图 |
| `TeleportMenu.LoadingNewScenery` | Loading new scenery... | 正在加载新场景... |
| `TeleportMenu.MapMarkerIsnTSet` | Map marker isn't set | 未设置地图标记 |
| `TeleportMenu.MarkerSymbol` | Marker Symbol | 标记图标 |
| `TeleportMenu.MarkerType` | Marker Type | 标记类型 |
| `TeleportMenu.MaxSpeedMPH` | Max Speed (MPH): | 最高速度(MPH): |
| `TeleportMenu.N3DMarker` | 3D Marker | 3D 标记 |
| `TeleportMenu.NewSceneryLoaded` | New scenery loaded | 新场景已加载 |
| `TeleportMenu.NoVehicleFound` | No vehicle found | 未找到载具 |
| `TeleportMenu.ShowCoordinates` | Show Coordinates | 显示坐标 |
| `TeleportMenu.TeleportToMarker` | Teleport To Marker | 传送至标记点 |
| `TeleportMenu.TeleportToMarkerAutomatically` | Teleport To Marker Automatically | 自动传送至标记点 |
| `TeleportMenu.Teleported` | Teleported | 已传送 |
| `TeleportMenu.TheGameVersionIsNotSupported` | The game version is not supported | 不支持当前游戏版本 |
| `TeleportMenu.UnloadingOldScenery` | Unloading old scenery... | 正在卸载旧场景... |
| `TeleportMenu.UseWeaponsInRestrictedInteriors` | Use Weapons In Restricted Interiors | 在受限室内使用武器 |

### 时间 / TimeMenu（35 条）

| 键名 | 英文原文 | 当前中文 |
|---|---|---|
| `TimeMenu.Afternoon` | Afternoon | 下午 |
| `TimeMenu.AimingSpeedPrefix` | Aiming speed:  | 瞄准时速度:  |
| `TimeMenu.Dawn` | Dawn | 黎明 |
| `TimeMenu.DayBackward` | Day Backward | 日期后退 |
| `TimeMenu.DayForward` | Day Forward | 日期前进 |
| `TimeMenu.Dusk` | Dusk | 黄昏 |
| `TimeMenu.EnterNewDateDDMMYYYY` | Enter new date (DD/MM/YYYY): | 输入新日期(DD/MM/YYYY): |
| `TimeMenu.EnterNewTimeHHMM` | Enter new time (HH:MM): | 输入新时间(HH:MM): |
| `TimeMenu.FastTimeSwitchingRAlt18RAltNpad` | Fast Time Switching [rAlt + 1-8, rAlt + Npad-/+] | 快速时间切换 [rAlt + 1-8, rAlt + Npad-/+] |
| `TimeMenu.GameSpeedPrefix` | Game speed:  | 游戏速度:  |
| `TimeMenu.GameSpeedWhileAiming` | Game Speed While Aiming | 瞄准时游戏速度 |
| `TimeMenu.GameSpeedWhileAimingInVehicleOnly` | Game Speed While Aiming In Vehicle Only | 仅载具内瞄准时游戏速度 |
| `TimeMenu.GlobalGameSpeed` | Global Game Speed | 全局游戏速度 |
| `TimeMenu.Midday` | Midday | 正午 |
| `TimeMenu.Midnight` | Midnight | 午夜 |
| `TimeMenu.Morning` | Morning | 早晨 |
| `TimeMenu.N1HourBackward` | 1 Hour Backward | 1 小时前 |
| `TimeMenu.N1HourForward` | 1 Hour Forward | 1 小时后 |
| `TimeMenu.N5MinsBackward` | 5 Mins Backward | 5 分钟前 |
| `TimeMenu.N5MinsForward` | 5 Mins Forward | 5 分钟后 |
| `TimeMenu.PreDawn` | Pre-Dawn | 破晓前 |
| `TimeMenu.SetDateDDMMYYYY` | Set Date (DD/MM/YYYY) | 设置日期(DD/MM/YYYY) |
| `TimeMenu.SetTimeHHMM` | Set Time (HH:MM) | 设置时间(HH:MM) |
| `TimeMenu.SetTimeToPreset` | Set Time to Preset | 设置预设时间 |
| `TimeMenu.ShowCurrentInGameTime` | Show Current In-Game Time | 显示当前游戏内时间 |
| `TimeMenu.Sunset` | Sunset | 日落 |
| `TimeMenu.SyncWithSystem` | Sync With System | 与系统同步 |
| `TimeMenu.TimeFlowRate` | Time Flow Rate | 时间流速 |
| `TimeMenu.TimeFlowRatePrefix` | Time flow rate:  | 时间流速:  |
| `TimeMenu.TimeIsFrozen` | Time is frozen | 时间已冻结 |
| `TimeMenu.TimeIsNowFmt` | Time is now %02d:%02d | 当前时间 %02d:%02d |
| `TimeMenu.TimeIsUnfrozen` | Time is unfrozen | 时间已解冻 |
| `TimeMenu.TimeSettings` | Time Settings | 时间设置 |
| `TimeMenu.TimeSyncedWithSystem` | Time synced with system | 时间已与系统同步 |
| `TimeMenu.ToggleFrozenTimeOnOff` | Toggle Frozen Time On/Off | 切换时间冻结 开/关 |

### 轮胎烟雾 / TyreSmokeMenu（2 条）

| 键名 | 英文原文 | 当前中文 |
|---|---|---|
| `TyreSmokeMenu.CanTAddSmokeToThisVehicle` | Can't add smoke to this vehicle | 无法为此载具添加轮胎烟雾 |
| `TyreSmokeMenu.PlayerIsnTInAVehicle` | Player isn't in a vehicle | 玩家不在载具中 |

### 载具改装 / VehModMenu（41 条）

| 键名 | 英文原文 | 当前中文 |
|---|---|---|
| `VehModMenu.AddAllArmorUpgrades` | Add All Armor Upgrades | 添加所有防弹改装 |
| `VehModMenu.AddAllAvailableUpgrades` | Add All Available Upgrades | 添加所有可用改装 |
| `VehModMenu.AddAllPerformanceUpgrades` | Add All Performance Upgrades | 添加所有性能升级 |
| `VehModMenu.AddedAllArmorUpgradesAndBulletproofTires` | Added all armor upgrades and bulletproof tires | 已添加所有防弹改装和防弹轮胎 |
| `VehModMenu.AddedAllAvailableUpgrades` | Added all available upgrades | 已添加所有可用改装 |
| `VehModMenu.AddedAllPerformanceUpgrades` | Added all performance upgrades | 已添加所有性能升级 |
| `VehModMenu.All` | All | 全部 |
| `VehModMenu.AppliedSuffix` |  Applied |  已应用 |
| `VehModMenu.ChangedAllWheels` | Changed all wheels | 已更换所有车轮 |
| `VehModMenu.ChangedEngineSound` | Changed engine sound | 已更换引擎声浪 |
| `VehModMenu.ChangedFrontWheel` | Changed front wheel | 已更换前轮 |
| `VehModMenu.ChangedLicensePlate` | Changed license plate | 已更换车牌 |
| `VehModMenu.ChangedRearWheel` | Changed rear wheel | 已更换后轮 |
| `VehModMenu.ChangedWheelCategory` | Changed wheel category | 已更换车轮类别 |
| `VehModMenu.ChangedWindowTint` | Changed window tint | 已更换车窗色调 |
| `VehModMenu.CountSuffixPrefix` |  ~HUD_COLOUR_GREYLIGHT~( |  ~HUD_COLOUR_GREYLIGHT~( |
| `VehModMenu.CustomEnginePowerMultiplier` | Custom Engine Power Multiplier | 自定义引擎动力倍率 |
| `VehModMenu.CustomizeLicensePlate` | Customize License Plate | 自定义车牌 |
| `VehModMenu.Default` | Default | 默认 |
| `VehModMenu.Enable` | Enable | 启用 |
| `VehModMenu.EnterEngineSoundNameEGAdderOrRandom` | Enter engine sound name (e.g. adder or random): | 输入引擎声浪名称(如 adder 或 random): |
| `VehModMenu.EnterNameManually` | Enter Name Manually | 手动输入名称 |
| `VehModMenu.EnterPlateTextTypeRandomForRandomText` | Enter plate text (type 'random' for random text): | 输入车牌文字(输入 'random' 可随机生成): |
| `VehModMenu.Front` | Front | 前轮 |
| `VehModMenu.ItemPrefix` |  Item  |  改件  |
| `VehModMenu.LowGripTyres` | Low Grip Tyres | 低抓地力轮胎 |
| `VehModMenu.NoRelevantModsForThisVehicle` | No relevant mods for this vehicle | 此载具没有相关改装件 |
| `VehModMenu.PressJumpToCancel` | Press jump to cancel | 按跳跃键取消 |
| `VehModMenu.RPlayerIsnTInAVehicle` | ~r~Player isn't in a vehicle | ~r~玩家不在载具中 |
| `VehModMenu.RSelectAWheelTypeFirst` | ~r~Select a wheel type first | ~r~请先选择车轮类型 |
| `VehModMenu.RXenonLightsAreNotEnabled` | ~r~Xenon lights are not enabled | ~r~氙气灯未启用 |
| `VehModMenu.RYourGameVersionDoesNotSupportXenonColou` | ~r~Your game version does not support Xenon colours | ~r~当前游戏版本不支持氙气灯颜色 |
| `VehModMenu.RandomizeUpgrades` | Randomize Upgrades | 随机改装 |
| `VehModMenu.Rear` | Rear | 后轮 |
| `VehModMenu.RemoveAllUpgrades` | Remove All Upgrades | 移除所有改装 |
| `VehModMenu.RemovedAllUpgrades` | Removed all upgrades | 已移除所有改装 |
| `VehModMenu.SetPlateTypeAsDefault` | Set Plate Type As Default | 设为默认车牌类型 |
| `VehModMenu.StockPrefix` | Stock  | 原厂  |
| `VehModMenu.TireSmokeMenu` | Tire Smoke Menu | 轮胎烟雾菜单 |
| `VehModMenu.ToggleExtraPrefix` | Toggle Extra # | 切换附加部件 # |
| `VehModMenu.XenonColourMenu` | Xenon Colour Menu | 氙气灯颜色菜单 |

### 车辆 / VehicleMenu（223 条）

| 键名 | 英文原文 | 当前中文 |
|---|---|---|
| `VehicleMenu.Airstrike` | Airstrike | 空袭 |
| `VehicleMenu.AllWindowsDown` | All Windows Down | 所有车窗降下 |
| `VehicleMenu.Altitude` | Altitude | 高度 |
| `VehicleMenu.AnchorDropped` | Anchor dropped | 锚已抛下 |
| `VehicleMenu.AnchorRaised` | Anchor raised | 锚已收起 |
| `VehicleMenu.AnyNonFlyingVehicle` | Any Non Flying Vehicle | 任意非飞行载具 |
| `VehicleMenu.AutolockDriverDoorAt` | Autolock Driver Door At | 驾驶座车门自动上锁速度 |
| `VehicleMenu.AutosaveTrackedVehiclesMin` | Autosave Tracked Vehicles (min) | 追踪载具自动保存间隔(分钟) |
| `VehicleMenu.B` | B: | B: |
| `VehicleMenu.BikeEngineDamageSpeedPerMile` | Bike Engine Damage Speed (% Per Mile) | 摩托车引擎损耗速度(%/英里) |
| `VehicleMenu.BikeEngineHealthMin` | Bike Engine Health (Min %) | 摩托车引擎血量下限(%) |
| `VehicleMenu.BikeFuelConsumption` | Bike Fuel Consumption | 摩托车油耗 |
| `VehicleMenu.BlipColour` | Blip Colour | 雷达点颜色 |
| `VehicleMenu.BlipFlashing` | Blip Flashing | 雷达点闪烁 |
| `VehicleMenu.BlipSize` | Blip Size | 雷达点大小 |
| `VehicleMenu.BlipSymbol` | Blip Symbol | 雷达点图标 |
| `VehicleMenu.Blips` | Blips | 雷达点 |
| `VehicleMenu.BoatEngineDamageSpeedPerMile` | Boat Engine Damage Speed (% Per Mile) | 船只引擎损耗速度(%/英里) |
| `VehicleMenu.BoatEngineHealthMin` | Boat Engine Health (Min %) | 船只引擎血量下限(%) |
| `VehicleMenu.BoatFuelConsumption` | Boat Fuel Consumption | 船只油耗 |
| `VehicleMenu.BreakInTimerMaxSec` | Break In Timer Max (sec) | 破窗报警最长计时(秒) |
| `VehicleMenu.BreakInTimerMinSec` | Break In Timer Min (sec) | 破窗报警最短计时(秒) |
| `VehicleMenu.BurnoutOnOff` | Burnout On/Off | 烧胎 开/关 |
| `VehicleMenu.CarEngineDamageSpeedPerMile` | Car Engine Damage Speed (% Per Mile) | 汽车引擎损耗速度(%/英里) |
| `VehicleMenu.CarEngineHealthMin` | Car Engine Health (Min %) | 汽车引擎血量下限(%) |
| `VehicleMenu.CarFuelConsumption` | Car Fuel Consumption | 汽车油耗 |
| `VehicleMenu.CarThief` | Car Thief | 偷车贼 |
| `VehicleMenu.CityAutoSpeedLimit` | City Auto Speed Limit | 市区自动限速 |
| `VehicleMenu.Clean` | Clean | 清洁 |
| `VehicleMenu.CommonSpeedLimit` | Common Speed Limit | 通用限速 |
| `VehicleMenu.ConvertibleRoofDown` | Convertible Roof Down? | 敞篷车顶降下? |
| `VehicleMenu.CopVehicleBlip` | Cop Vehicle Blip | 警车雷达点 |
| `VehicleMenu.CopVehiclesDonTTakeDamage` | Cop Vehicles Don't Take Damage | 警车不受伤害 |
| `VehicleMenu.CopVehiclesNeverFlip` | Cop Vehicles Never Flip | 警车不会翻车 |
| `VehicleMenu.CopsUseRadioHardcoreMode` | Cops Use Radio (Hardcore Mode) | 警察使用无线电(硬核模式) |
| `VehicleMenu.CountryAutoSpeedLimit` | Country Auto Speed Limit | 乡村自动限速 |
| `VehicleMenu.CreateNewVehicleSave` | Create New Vehicle Save | 新建载具存档 |
| `VehicleMenu.CrimeReportingDelaySec` | Crime Reporting Delay (sec) | 犯罪报警延迟(秒) |
| `VehicleMenu.DamageDoor05` | Damage Door (0-5) | 损坏车门(0-5) |
| `VehicleMenu.DamageTheEngine` | Damage The Engine | 损坏引擎 |
| `VehicleMenu.DaytimeOnly` | Daytime Only | 仅白天 |
| `VehicleMenu.Delete` | Delete | 删除 |
| `VehicleMenu.DeleteBlipByNumber` | Delete Blip By Number | 按编号删除雷达点 |
| `VehicleMenu.DetachWindscreen` | Detach Windscreen | 脱落挡风玻璃 |
| `VehicleMenu.DetectionRange` | Detection Range | 侦测范围 |
| `VehicleMenu.DisableDespawnOfDLCVehicles` | Disable Despawn Of DLC Vehicles | 禁用 DLC 载具消失 |
| `VehicleMenu.DisableIgnition` | Disable Ignition | 禁用点火 |
| `VehicleMenu.DisableReverseWhenBraking` | Disable Reverse When Braking | 刹车时禁止倒车 |
| `VehicleMenu.DisplayType` | Display Type ［历史／注释项］ | 显示类型 |
| `VehicleMenu.DonTWearHelmet` | Don't Wear Helmet | 不佩戴头盔 |
| `VehicleMenu.DoorsLocked` | Doors Locked | 车门已上锁 |
| `VehicleMenu.DoorsUnlocked` | Doors Unlocked | 车门已解锁 |
| `VehicleMenu.DriverWindowRollUpDown` | Driver Window Roll Up/Down | 驾驶座车窗升降 |
| `VehicleMenu.DrivingAgainstTraffic` | Driving Against Traffic | 逆行 |
| `VehicleMenu.DrivingWithoutHeadlightsAtNight` | Driving Without Headlights At Night | 夜间不开车灯 |
| `VehicleMenu.DropAnchor` | Drop Anchor | 抛锚 |
| `VehicleMenu.DropBombs` | Drop Bombs | 投放炸弹 |
| `VehicleMenu.DropRoadSpikes` | Drop Road Spikes | 投放路钉 |
| `VehicleMenu.EjectDriverSeat` | Eject Driver Seat | 弹出驾驶座 |
| `VehicleMenu.Enable` | Enable | 启用 |
| `VehicleMenu.EnableAnimations` | Enable Animations | 启用动画 |
| `VehicleMenu.EnableHazardLightsOnDamage` | Enable Hazard Lights On Damage | 受损时开启双闪灯 |
| `VehicleMenu.EnableIndicators` | Enable Indicators | 启用转向灯 |
| `VehicleMenu.Enabled` | Enabled | 启用 |
| `VehicleMenu.EngineDamage` | Engine Damage | 引擎损坏 |
| `VehicleMenu.EnginePowerMultiplier` | Engine Power Multiplier | 引擎动力倍率 |
| `VehicleMenu.EngineRecoverySpeedPerMinute` | Engine Recovery Speed (% Per Minute) | 引擎修复速度(%/分钟) |
| `VehicleMenu.EngineStartStop` | Engine Start/Stop | 引擎启动/熄火 |
| `VehicleMenu.EnterANewName` | Enter a new name: | 输入新名称: |
| `VehicleMenu.EnterANumber0FRDoor1FLDoor2BRDoor3BLDoor` | Enter a number: 0 = f_r door; 1 = f_l door; 2 = b_r door; 3 = b_l door; 4 = hood; 5 = trunk | 输入编号:0 = 右前门;1 = 左前门;2 = 右后门;3 = 左后门;4 = 引擎盖;5 = 后备箱 |
| `VehicleMenu.EnterASaveName` | Enter a save name: | 输入存档名称: |
| `VehicleMenu.EnterDamagedVehicle` | Enter Damaged Vehicle | 进入受损载具 |
| `VehicleMenu.EnterNameManually` | Enter Name Manually | 手动输入名称 |
| `VehicleMenu.EnterTheNumberOfABlip` | Enter the number of a blip: | 输入雷达点编号: |
| `VehicleMenu.EnterVehicleModelNamePrompt` | Enter vehicle model name (e.g. adder or random): | 输入载具模型名称(如 adder 或 random): |
| `VehicleMenu.ErrorCouldnTFindModel` | ~r~Error: Couldn't find model  | ~r~错误:找不到模型  |
| `VehicleMenu.EvadingPolice` | Evading Police | 逃避警察 |
| `VehicleMenu.FineAmount` | Fine Amount | 罚款金额 |
| `VehicleMenu.Fix` | Fix | 修复 |
| `VehicleMenu.ForceVehicleLightsOn` | Force Vehicle Lights On | 强制开启车灯 |
| `VehicleMenu.FuelBarBackgroundOpacity` | Fuel Bar Background Opacity | 油量表背景不透明度 |
| `VehicleMenu.FuelBarColour` | Fuel Bar Colour | 油量表颜色 |
| `VehicleMenu.FuelBarPosition` | Fuel Bar Position | 油量表位置 |
| `VehicleMenu.FuelConsumption` | Fuel Consumption | 油耗 |
| `VehicleMenu.FuelGauge` | Fuel Gauge | 油量表 |
| `VehicleMenu.G` | G: | G: |
| `VehicleMenu.GasStationFuelPrice` | Gas Station Fuel Price | 加油站油价 |
| `VehicleMenu.HandbrakeOnOff` | Handbrake On/Off | 手刹 开/关 |
| `VehicleMenu.HeavyVehicle` | Heavy Vehicle | 重型载具 |
| `VehicleMenu.HeliEngineDamageSpeedPerMile` | Heli Engine Damage Speed (% Per Mile) | 直升机引擎损耗速度(%/英里) |
| `VehicleMenu.HeliEngineHealthMin` | Heli Engine Health (Min %) | 直升机引擎血量下限(%) |
| `VehicleMenu.HeliFuelConsumption` | Heli Fuel Consumption | 直升机油耗 |
| `VehicleMenu.HideFuelBarInFirstPersonMode` | Hide Fuel Bar In First Person Mode | 第一人称模式隐藏油量表 |
| `VehicleMenu.HotWire` | Hot Wire | 短接点火 |
| `VehicleMenu.HotwireDurationMaxSec` | Hotwire Duration Max (sec) | 短接点火最长耗时(秒) |
| `VehicleMenu.HotwireDurationMinSec` | Hotwire Duration Min (sec) | 短接点火最短耗时(秒) |
| `VehicleMenu.IdleConsumption` | Idle Consumption | 怠速油耗 |
| `VehicleMenu.InfiniteRocketBoost` | Infinite Rocket Boost | 无限火箭推进 |
| `VehicleMenu.InteriorLightOnOff` | Interior Light On/Off | 车内灯 开/关 |
| `VehicleMenu.JerryCanFuelPrice` | Jerry Can Fuel Price | 油桶油价 |
| `VehicleMenu.KMH` | KM/H | KM/H |
| `VehicleMenu.KeepEngineRunning` | Keep Engine Running | 保持引擎运转 |
| `VehicleMenu.KillTheEngine` | Kill The Engine | 摧毁引擎 |
| `VehicleMenu.LimpMode` | Limp Mode | 跛行模式 |
| `VehicleMenu.LockVehicleDoors` | Lock Vehicle Doors | 锁上车门 |
| `VehicleMenu.Modifications` | Modifications | 改装 |
| `VehicleMenu.N2DSprite` | 2D Sprite | 2D 贴图 |
| `VehicleMenu.N3DVector` | 3D Vector | 3D 向量 |
| `VehicleMenu.Nitrous` | Nitrous | 氮气 |
| `VehicleMenu.NitrousPower` | Nitrous Power | 氮气动力 |
| `VehicleMenu.NoFallingOffOut` | No Falling Off/Out | 不会摔出车外 |
| `VehicleMenu.NoHeadlightsInTheEvening` | No Headlights In The Evening | 傍晚不开车灯 |
| `VehicleMenu.NoHelmetWhileDriving` | No Helmet While Driving | 驾驶时不戴头盔 |
| `VehicleMenu.NotAValidNumber` | Not a valid number | 不是有效数字 |
| `VehicleMenu.NumberOfVehiclesToTrack` | Number Of Vehicles To Track | 追踪载具数量 |
| `VehicleMenu.OnFoot` | On Foot | 步行 |
| `VehicleMenu.Other` | Other | 其他 |
| `VehicleMenu.OverwriteWithCurrent` | Overwrite With Current | 用当前设置覆盖 |
| `VehicleMenu.Paint` | Paint | 漆面 |
| `VehicleMenu.PavementDriving` | Pavement Driving | 人行道驾驶 |
| `VehicleMenu.PedSuspicionDistanceM` | Ped Suspicion Distance (m) | NPC 起疑距离(米) |
| `VehicleMenu.PlaneEngineDamageSpeedPerMile` | Plane Engine Damage Speed (% Per Mile) | 飞机引擎损耗速度(%/英里) |
| `VehicleMenu.PlaneEngineHealthMin` | Plane Engine Health (Min %) | 飞机引擎血量下限(%) |
| `VehicleMenu.PlaneFuelConsumption` | Plane Fuel Consumption | 飞机油耗 |
| `VehicleMenu.PlaneHeli` | Plane / Heli | 飞机 / 直升机 |
| `VehicleMenu.PlayerIsnTInAVehicle` | Player isn't in a vehicle | 玩家不在载具中 |
| `VehicleMenu.PlayerNotInVehicle` | Player not in vehicle | 玩家不在载具中 |
| `VehicleMenu.PoliceLightsOnOff` | Police Lights On/Off | 警灯 开/关 |
| `VehicleMenu.PoliceResponseForGTA` | Police Response For GTA | 警察响应(GTA 风格) |
| `VehicleMenu.PoliceResponseToBreakIn` | Police Response To Break In | 警察对破窗的响应 |
| `VehicleMenu.Position` | Position: | 位置: |
| `VehicleMenu.PressYourGHornButtonWForAnAirstrike` | Press your ~g~ horn button ~w~ for an airstrike | 按下你的 ~g~喇叭键~w~ 呼叫空袭 |
| `VehicleMenu.PressYourGHornButtonWToDeployRoadSpikes` | Press your ~g~ horn button ~w~ to deploy road spikes | 按下你的 ~g~喇叭键~w~ 部署路钉 |
| `VehicleMenu.PursuitRange` | Pursuit Range | 追捕范围 |
| `VehicleMenu.R` | R: | R: |
| `VehicleMenu.RErrorWBombDoorsRequireCuban800` | ~r~Error: ~w~ Bomb doors require Cuban 800 | ~r~错误: ~w~投弹舱门需要 Cuban 800 |
| `VehicleMenu.RErrorWPlayerNotInVehicle` | ~r~Error: ~w~ Player not in vehicle | ~r~错误: ~w~玩家不在载具中 |
| `VehicleMenu.RNoteRInGameShopsWillNotWorkUntilYouTurn` | ~r~Note:~r~ in-game shops will not work until you turn off the 'disable despawn' option. | ~r~注意:~r~ 在关闭“禁用载具消失”选项之前,游戏内商店将无法使用 |
| `VehicleMenu.RandomVehicleFuelMax` | Random Vehicle Fuel Max (%) | 随机载具油量上限(%) |
| `VehicleMenu.RandomVehicleFuelMin` | Random Vehicle Fuel Min (%) | 随机载具油量下限(%) |
| `VehicleMenu.RealisticCrashes` | Realistic Crashes | 真实碰撞 |
| `VehicleMenu.RefuelingSpeed` | Refueling Speed | 加油速度 |
| `VehicleMenu.RememberWheelAngle` | Remember Wheel Angle | 记忆车轮角度 |
| `VehicleMenu.Rename` | Rename | 重命名 |
| `VehicleMenu.RestoreTrackedVehiclesOnGameRestart` | Restore Tracked Vehicles On Game Restart | 游戏重启时恢复追踪载具 |
| `VehicleMenu.RoadLaws` | Road Laws | 交通法规 |
| `VehicleMenu.RollDriverWindowDownWhenShooting` | Roll Driver Window Down When Shooting | 开枪时降下驾驶座车窗 |
| `VehicleMenu.RunningRedLight` | Running Red Light | 闯红灯 |
| `VehicleMenu.SaveError` | Save error | 保存出错 |
| `VehicleMenu.SaveTrackedVehicles` | Save Tracked Vehicles | 保存追踪载具 |
| `VehicleMenu.SavedVehiclePrefix` | Saved Vehicle  | 已保存载具  |
| `VehicleMenu.SavedVehicles` | Saved Vehicles | 已保存的载具 |
| `VehicleMenu.SearchLightOnOff` | Search Light On/Off | 探照灯 开/关 |
| `VehicleMenu.SeasharkSpotlight` | Seashark Spotlight | Seashark 摩托艇探照灯 |
| `VehicleMenu.SetAlarmOnOff` | Set Alarm On/Off | 设置警报 开/关 |
| `VehicleMenu.SetTheNumberOfVehiclesToTrackOptionToMan` | Set the 'Number Of Vehicles To Track' option to 'Manually' | 请将“追踪载具数量”选项设为“手动” |
| `VehicleMenu.ShowAlertedNPCs` | Show Alerted NPCs | 显示警觉的 NPC |
| `VehicleMenu.ShowBlipNumber` | Show Blip Number | 显示雷达点编号 |
| `VehicleMenu.ShowCurrentMileage` | Show Current Mileage | 显示当前里程 |
| `VehicleMenu.ShowHealthBar` | Show Health Bar | 显示血条 |
| `VehicleMenu.ShowIgnitionAnimation` | Show Ignition Animation | 显示点火动画 |
| `VehicleMenu.ShowProgressBar` | Show Progress Bar | 显示进度条 |
| `VehicleMenu.ShutEngineAfterS` | Shut Engine After (s) | 自动熄火延时(秒) |
| `VehicleMenu.Size` | Size: | 大小: |
| `VehicleMenu.SortByDateSaved` | Date Saved | 按保存日期 |
| `VehicleMenu.SortByMake` | Make | 按品牌 |
| `VehicleMenu.SortByModel` | Model | 按模型 |
| `VehicleMenu.SortByName` | Name | 按名称 |
| `VehicleMenu.SortBySaveOrder` | Save Order | 按保存顺序 |
| `VehicleMenu.SoundOFF` | Sound OFF | 音效 关 |
| `VehicleMenu.SoundON` | Sound ON | 音效 开 |
| `VehicleMenu.Spawn` | Spawn | 生成 |
| `VehicleMenu.SpawnFailed` | Spawn failed | 生成失败 |
| `VehicleMenu.SpawnIntoVehicle` | Spawn Into Vehicle | 生成并进入载具 |
| `VehicleMenu.SpawnVehiclesFullyPimped` | Spawn Vehicles Fully Pimped | 生成载具时全部改装 |
| `VehicleMenu.SpawnVehiclesFullyTuned` | Spawn Vehicles Fully Tuned | 生成载具时完全调校 |
| `VehicleMenu.SpawnedSuffix` | spawned! | 已生成! |
| `VehicleMenu.SpeedAltitude` | Speed / Altitude | 速度 / 高度 |
| `VehicleMenu.SpeedBoost` | Speed Boost | 速度提升 |
| `VehicleMenu.SpeedBoostIndexPrefix` | speed boost index:  | 速度提升档位:  |
| `VehicleMenu.SpeedLimiter` | Speed Limiter | 限速器 |
| `VehicleMenu.SpeedLimiterOFF` | Speed Limiter OFF | 限速器 关 |
| `VehicleMenu.SpeedLimiterON` | Speed Limiter ON | 限速器 开 |
| `VehicleMenu.SpeedingInCity` | Speeding In City | 市区超速 |
| `VehicleMenu.SpeedingOnFreeway` | Speeding On Freeway | 高速超速 |
| `VehicleMenu.StatAcceleration` | Acceleration | 加速 |
| `VehicleMenu.StatBraking` | Braking | 刹车 |
| `VehicleMenu.StatTopSpeed` | Top Speed | 最高速度 |
| `VehicleMenu.StatTraction` | Traction | 抓地力 |
| `VehicleMenu.StickVehicleToGround` | Stick Vehicle To Ground | 载具贴地 |
| `VehicleMenu.StolenVehicle` | Stolen Vehicle | 被盗载具 |
| `VehicleMenu.SuspensionHeight` | Suspension Height | 悬挂高度 |
| `VehicleMenu.ThiefSkills` | Thief Skills | 盗贼技能 |
| `VehicleMenu.ThirdPersonViewOnly` | Third Person View Only | 仅第三人称视角 |
| `VehicleMenu.ToggleOpenDoorInstantly` | Toggle Open Door Instantly | 切换瞬间开门 |
| `VehicleMenu.ToggleVehicleAlarm` | Toggle Vehicle Alarm | 切换载具警报 |
| `VehicleMenu.ToggleVehicleAlarmAutomatically` | Toggle Vehicle Alarm Automatically | 自动切换载具警报 |
| `VehicleMenu.TrackVehicle` | Track Vehicle | 追踪载具 |
| `VehicleMenu.TrackedVehiclesSaved` | Tracked vehicles saved | 追踪载具已保存 |
| `VehicleMenu.TractionControl` | Traction Control | 牵引力控制 |
| `VehicleMenu.TractionControlDisabled` | Traction Control Disabled | 牵引力控制已禁用 |
| `VehicleMenu.TractionControlEnabled` | Traction Control Enabled | 牵引力控制已启用 |
| `VehicleMenu.TurnIndicatorsOffIfAcceleratedForSec` | Turn Indicators Off If Accelerated For (sec) | 加速后转向灯关闭延时(秒) |
| `VehicleMenu.TurnIndicatorsOnIfTurnAngleIs` | Turn Indicators On If Turn Angle Is | 转向角达到此值时开启转向灯 |
| `VehicleMenu.UsingPhoneWhileDriving` | Using Phone While Driving | 驾驶时使用手机 |
| `VehicleMenu.VehicleCleaned` | Vehicle cleaned | 载具已清洁 |
| `VehicleMenu.VehicleCollision` | Vehicle Collision | 载具碰撞 |
| `VehicleMenu.VehicleControl` | Vehicle Control | 载具控制 |
| `VehicleMenu.VehicleForceShield` | Vehicle Force Shield | 载具力场护盾 |
| `VehicleMenu.VehicleHeavilyDamaged` | Vehicle Heavily Damaged | 载具严重受损 |
| `VehicleMenu.VehicleIndicators` | Vehicle Indicators | 载具指示灯 |
| `VehicleMenu.VehicleInvincibility` | Vehicle Invincibility | 载具无敌 |
| `VehicleMenu.VehicleInvisibility` | Vehicle Invisibility | 载具隐身 |
| `VehicleMenu.VehicleJump` | Vehicle Jump | 载具跳跃 |
| `VehicleMenu.VehicleLightsOffByDefault` | Vehicle Lights Off By Default | 载具默认关灯 |
| `VehicleMenu.VehicleNeverGetsDirty` | Vehicle Never Gets Dirty | 载具永不脏污 |
| `VehicleMenu.VehicleRepaired` | Vehicle repaired | 载具已修复 |
| `VehicleMenu.VehicleSaved` | Vehicle saved | 载具已保存 |
| `VehicleMenu.VehicleSeats` | Vehicle Seats | 载具座位 |
| `VehicleMenu.VehicleSpawner` | Vehicle Spawner | 载具生成器 |
| `VehicleMenu.VehicleTracking` | Vehicle Tracking | 载具追踪 |
| `VehicleMenu.WantedLevelForEvadingArrest` | Wanted Level For Evading Arrest | 逃避逮捕的通缉等级 |
| `VehicleMenu.WrongNumber` | Wrong number! | 编号错误! |

### 载具武器 / VehicleWeaponsMenu（7 条）

| 键名 | 英文原文 | 当前中文 |
|---|---|---|
| `VehicleWeaponsMenu.AutoLevelInAir` | Auto-Level In Air | 空中自动配平 |
| `VehicleWeaponsMenu.BombDoorClosed` | Bomb door closed | 炸弹舱门已关闭 |
| `VehicleWeaponsMenu.BombDoorIsClosed` | Bomb-Door is closed | 炸弹舱门已关闭 |
| `VehicleWeaponsMenu.DropBomb` | Drop Bomb | 投放炸弹 |
| `VehicleWeaponsMenu.EnableBombDoorCamera` | Enable Bomb-Door Camera | 启用弹舱镜头 |
| `VehicleWeaponsMenu.OpenCloseBombBay` | Open/Close Bomb Bay | 打开/关闭弹舱 |
| `VehicleWeaponsMenu.PlayerIsnTInAVehicle` | Player isn't in a vehicle | 玩家不在载具中 |

### 武器 / WeaponMenu（105 条）

| 键名 | 英文原文 | 当前中文 |
|---|---|---|
| `WeaponMenu.AddAllWeaponAttachments` | Add All Weapon Attachments | 添加所有武器配件 |
| `WeaponMenu.AddAllWeaponAttachmentsAutomatically` | Add All Weapon Attachments Automatically | 自动添加所有武器配件 |
| `WeaponMenu.AddParachute` | Add Parachute | 添加降落伞 |
| `WeaponMenu.AddedSuffix` |  added |  已添加 |
| `WeaponMenu.AddonWeapons` | Addon Weapons | 附加武器(Addon) |
| `WeaponMenu.AddonWeaponsRescanned` | Addon weapons rescanned | 附加武器已重新扫描 |
| `WeaponMenu.AimbotESP` | Aimbot ESP | 自瞄 ESP |
| `WeaponMenu.AllAmmoFilled` | All ammo filled | 所有弹药已补满 |
| `WeaponMenu.AllAmmoRemoved` | All ammo removed | 所有弹药已清空 |
| `WeaponMenu.AllWeaponAttachmentsAddedToExistingWeapo` | All weapon attachments added to existing weapons | 已为现有武器添加所有配件 |
| `WeaponMenu.AllWeaponAttachmentsAndTintsRemovedFromE` | All weapon attachments and tints removed from existing weapons | 已移除现有武器的所有配件和染色 |
| `WeaponMenu.AllWeaponsAdded` | All weapons added | 所有武器已添加 |
| `WeaponMenu.AllWeaponsRemoved` | All weapons removed | 所有武器已移除 |
| `WeaponMenu.AmmoFilled` | Ammo filled | 弹药已补满 |
| `WeaponMenu.ArmedWith` | Armed With | 武装武器 |
| `WeaponMenu.BurstAuto` | Burst Auto | 三连发(全自动) |
| `WeaponMenu.BurstSemi` | Burst Semi | 三连发(半自动) |
| `WeaponMenu.CannotPickupDroppedWeapons` | Cannot Pickup Dropped Weapons | 无法拾取掉落的武器 |
| `WeaponMenu.ChanceOfAttackingYou` | Chance Of Attacking You | 攻击你的几率 |
| `WeaponMenu.ChanceOfCallingPolice` | Chance Of Calling Police | 报警几率 |
| `WeaponMenu.ClipFilled` | Clip filled | 弹匣已补满 |
| `WeaponMenu.CopWeapons` | Cop Weapons | 警用武器 |
| `WeaponMenu.CopsUseFirearmsIfShotAt` | Cops Use Firearms If Shot At | 警察被射击时使用枪械 |
| `WeaponMenu.CouldntFindWeaponPrefix` | ~r~Error: Couldn't find weapon " | ~r~错误:找不到武器 \" |
| `WeaponMenu.CouldntFindWeaponSuffix` | " | \" |
| `WeaponMenu.CreateNewWeaponSave` | Create New Weapon Save | 新建武器存档 |
| `WeaponMenu.Default` | Default | 默认 |
| `WeaponMenu.Delete` | Delete | 删除 |
| `WeaponMenu.DetainedIfDoNotMove` | Detained If Do Not Move | 不动时被拘留 |
| `WeaponMenu.DriversAgainst` | Drivers Against | 司机反感 |
| `WeaponMenu.DropWeaponIfHandShot` | Drop Weapon If Hand Shot | 手部中弹时掉落武器 |
| `WeaponMenu.DropWeaponWhenEmpty` | Drop Weapon When Empty | 弹药耗尽时掉落武器 |
| `WeaponMenu.Enable` | Enable | 启用 |
| `WeaponMenu.Enabled` | Enabled | 启用 |
| `WeaponMenu.EnterANewName` | Enter a new name: | 输入新名称: |
| `WeaponMenu.EnterASaveName` | Enter a save name: | 输入存档名称: |
| `WeaponMenu.EnterNameManually` | Enter Name Manually | 手动输入名称 |
| `WeaponMenu.EnterWeaponModelNameEGWeaponMicrosmg` | Enter weapon model name (e.g. weapon_microsmg): | 输入武器模型名称(如 weapon_microsmg): |
| `WeaponMenu.Equip` | Equip | 装备 |
| `WeaponMenu.EquipPrefix` | Equip | 装备 |
| `WeaponMenu.EquipSavedWeapons` | Equip Saved Weapons | 装备已保存的武器 |
| `WeaponMenu.EquipTheGGrenadeLauncher` | Equip the ~g~ Grenade Launcher | 装备 ~g~榴弹发射器 |
| `WeaponMenu.EquipTheGStungun` | Equip the ~g~ Stungun | 装备 ~g~电击枪 |
| `WeaponMenu.ExplosiveAmmo` | Explosive Ammo | 爆炸弹药 |
| `WeaponMenu.ExplosiveMelee` | Explosive Melee | 爆炸近战 |
| `WeaponMenu.ExtraClipAdded` | Extra clip added | 已添加额外弹匣 |
| `WeaponMenu.FillAllAmmo` | Fill All Ammo | 补满所有弹药 |
| `WeaponMenu.FillAmmo` | Fill Ammo | 补满弹药 |
| `WeaponMenu.FireAmmo` | Fire Ammo | 燃烧弹药 |
| `WeaponMenu.FireMode` | Fire Mode | 射击模式 |
| `WeaponMenu.FlashlightIntensity` | Flashlight Intensity | 手电筒亮度 |
| `WeaponMenu.FlashlightStrobe` | Flashlight Strobe | 手电筒频闪 |
| `WeaponMenu.FriendlyFire` | Friendly Fire | 友军伤害 |
| `WeaponMenu.GiveAllWeapons` | Give All Weapons | 给予所有武器 |
| `WeaponMenu.GiveAllWeaponsAutomatically` | Give All Weapons Automatically | 自动给予所有武器 |
| `WeaponMenu.GiveClip` | Give Clip | 给予弹匣 |
| `WeaponMenu.GravityGun` | Gravity Gun | 引力枪 |
| `WeaponMenu.IfPlayerUnarmedMeleeOnly` | If Player Unarmed/Melee Only | 仅当玩家空手/持近战武器 |
| `WeaponMenu.IncludingArmy` | Including Army | 包含军队 |
| `WeaponMenu.IncludingMeleeWeapons` | Including Melee Weapons | 包含近战武器 |
| `WeaponMenu.IndividualWeapons` | Individual Weapons | 单件武器 |
| `WeaponMenu.InfiniteAmmo` | Infinite Ammo | 无限弹药 |
| `WeaponMenu.InfiniteParachutes` | Infinite Parachutes | 无限降落伞 |
| `WeaponMenu.LoseWeaponsOnArrestDeath` | Lose Weapons On Arrest/Death | 被捕/死亡时失去武器 |
| `WeaponMenu.NoParachutes` | No Parachutes | 无降落伞 |
| `WeaponMenu.NoReload` | No Reload | 无需装填 |
| `WeaponMenu.NoReticle` | No Reticle | 无准星 |
| `WeaponMenu.OverwriteWithCurrent` | Overwrite With Current | 用当前设置覆盖 |
| `WeaponMenu.ParachuteAdded` | Parachute added | 降落伞已添加 |
| `WeaponMenu.ParachuteRemoved` | Parachute removed | 降落伞已移除 |
| `WeaponMenu.PedsAgainst` | Peds Against | NPC 反感 |
| `WeaponMenu.PedsDonTLikeWeapons` | Peds Don't Like Weapons | NPC 不喜欢武器 |
| `WeaponMenu.PoliceAgainst` | Police Against | 警察反感 |
| `WeaponMenu.QuestionSuffix` | ? | ? |
| `WeaponMenu.RapidFire` | Rapid Fire | 急速射击 |
| `WeaponMenu.RapidFireSpeed` | Rapid Fire Speed | 射击速度 |
| `WeaponMenu.RemoveAllAmmo` | Remove All Ammo | 清空所有弹药 |
| `WeaponMenu.RemoveAllWeaponAttachmentsAndTints` | Remove All Weapon Attachments and Tints | 移除所有武器配件和染色 |
| `WeaponMenu.RemoveAllWeapons` | Remove All Weapons | 移除所有武器 |
| `WeaponMenu.RemoveParachute` | Remove Parachute | 移除降落伞 |
| `WeaponMenu.Rename` | Rename | 重命名 |
| `WeaponMenu.RescanAddonWeapons` | Rescan Addon Weapons | 重新扫描附加武器 |
| `WeaponMenu.SaveError` | Save error | 保存出错 |
| `WeaponMenu.SavedWeapon` | Saved weapon | 武器已保存 |
| `WeaponMenu.SavedWeaponPrefix` | Saved Weapon  | 已保存武器  |
| `WeaponMenu.SavedWeapons` | Saved Weapons | 已保存的武器 |
| `WeaponMenu.SavedWeaponsEquipped` | Saved weapons equipped | 已装备保存的武器 |
| `WeaponMenu.SelectWeaponLiveryColour` | Select Weapon Livery Colour | 选择武器涂装颜色 |
| `WeaponMenu.SelectWeaponTint` | Select Weapon Tint | 选择武器染色 |
| `WeaponMenu.ShootToDisarmNPCs` | Shoot To Disarm NPCs | 射击缴械 NPC |
| `WeaponMenu.SingleFire` | Single Fire | 单发射击 |
| `WeaponMenu.SkinChoice` | Skin Choice | 外观选择 |
| `WeaponMenu.SortByDateSaved` | Date Saved | 按保存日期 |
| `WeaponMenu.SortByName` | Name | 按名称 |
| `WeaponMenu.SortBySaveOrder` | Save Order | 按保存顺序 |
| `WeaponMenu.SuckingGrenades` | Sucking Grenades | 吸力手雷 |
| `WeaponMenu.SuperExplosiveGrenades` | Super Explosive Grenades | 超级爆炸手雷 |
| `WeaponMenu.ToggleVisionForSniperRifles` | Toggle Vision For Sniper Rifles | 切换狙击枪视觉模式 |
| `WeaponMenu.VehicleWeapon` | Vehicle Weapon | 载具武器 |
| `WeaponMenu.WeaponCamo` | Weapon Camo | 武器迷彩 |
| `WeaponMenu.WeaponDamageModifier` | Weapon Damage Modifier | 武器伤害倍率 |
| `WeaponMenu.WeaponLiveryColours` | Weapon Livery Colours | 武器涂装颜色 |
| `WeaponMenu.WeaponPreview` | Weapon Preview | 武器预览 |
| `WeaponMenu.WeaponTints` | Weapon Tints | 武器染色 |
| `WeaponMenu.When` | When | 触发条件 |

### 世界 / WorldMenu（52 条）

| 键名 | 英文原文 | 当前中文 |
|---|---|---|
| `WorldMenu.Blackout` | Blackout | 停电 |
| `WorldMenu.ChangeWeather` | Change Weather | 更改天气 |
| `WorldMenu.Clouds` | Clouds | 云层 |
| `WorldMenu.CloudsFrozenAtPrefix` | Clouds frozen at:  | 云层已冻结于:  |
| `WorldMenu.CloudsPrefix` | Clouds:  | 云层:  |
| `WorldMenu.CloudsUnfrozen` | Clouds unfrozen | 云层已解冻 |
| `WorldMenu.DeadlyRain` | Deadly Rain | 致命雨 |
| `WorldMenu.DeadlyWater` | Deadly Water | 致命水域 |
| `WorldMenu.DisableFreeroamEventCamera` | Disable Freeroam Event Camera | 禁用自由模式事件镜头 |
| `WorldMenu.FreezeWeather` | Freeze Weather | 冻结天气 |
| `WorldMenu.GarbageTrucks` | Garbage Trucks | 垃圾车 |
| `WorldMenu.GravityLevel` | Gravity Level | 重力等级 |
| `WorldMenu.HeadlightsDuringBlackout` | Headlights During Blackout | 停电时开启车灯 |
| `WorldMenu.HeavySnow` | Heavy Snow | 大雪 |
| `WorldMenu.LightningIntensity` | Lightning Intensity | 闪电强度 |
| `WorldMenu.MPMapsEnabled` | MP Maps enabled | 线上地图已启用 |
| `WorldMenu.Method` | Method | 方式 |
| `WorldMenu.NoAmbulanceDepartmentDispatch` | No Ambulance Department Dispatch | 不派遣救护车 |
| `WorldMenu.NoAnimals` | No Animals | 无动物 |
| `WorldMenu.NoFireDepartmentDispatch` | No Fire Department Dispatch | 不派遣消防车 |
| `WorldMenu.NoFreeroamActivities` | No Freeroam Activities | 无自由模式活动 |
| `WorldMenu.NoMinimapRotation` | No Minimap Rotation | 小地图不旋转 |
| `WorldMenu.NoPedestrians` | No Pedestrians | 无行人 |
| `WorldMenu.NoPlanesHelicopters` | No Planes/Helicopters | 无飞机/直升机 |
| `WorldMenu.NoPoliceBlips` | No Police Blips | 无警察雷达点 |
| `WorldMenu.NoRangeLimit` | No Range Limit | 无距离限制 |
| `WorldMenu.NoTraffic` | No Traffic | 无车流 |
| `WorldMenu.NoWaypointGPSLine` | No Waypoint GPS Line | 无航点 GPS 路线 |
| `WorldMenu.People` | People | 人物 |
| `WorldMenu.RadarMapSize` | Radar Map Size | 雷达地图大小 |
| `WorldMenu.RandomBoats` | Random Boats | 随机船只 |
| `WorldMenu.RandomCops` | Random Cops | 随机警察 |
| `WorldMenu.RandomTrains` | Random Trains | 随机火车 |
| `WorldMenu.ReducedGripIfSnowing` | Reduced Grip If Snowing | 下雪时降低抓地力 |
| `WorldMenu.RestrictedZones` | Restricted Zones | 限制区域 |
| `WorldMenu.SetACloudsValueFirst` | Set a clouds value first | 请先设置一个云层数值 |
| `WorldMenu.ShortRange` | Short Range | 短距离 |
| `WorldMenu.ShowBolingbrokePenitentiaryOnMap` | Show Bolingbroke Penitentiary On Map | 在地图上显示博林布鲁克监狱 |
| `WorldMenu.ShowCayoPericoIslandOnMap` | Show Cayo Perico Island On Map | 在地图上显示佩里科岛 |
| `WorldMenu.ShowFortZancudoOnMap` | Show Fort Zancudo On Map | 在地图上显示桑库多堡垒 |
| `WorldMenu.ShowFullMap` | Show Full Map | 显示完整地图 |
| `WorldMenu.ShowPoliceBlipsPermanently` | Show Police Blips Permanently | 永久显示警察雷达点 |
| `WorldMenu.SlipperyWhenWet` | Slippery When Wet | 湿滑路面 |
| `WorldMenu.SnowDisabled` | Snow Disabled | 降雪已禁用 |
| `WorldMenu.SnowEnabled` | Snow Enabled | 降雪已启用 |
| `WorldMenu.TrainSpeed` | Train Speed | 火车速度 |
| `WorldMenu.Vehicles` | Vehicles | 载具 |
| `WorldMenu.WavesIntensity` | Waves Intensity | 海浪强度 |
| `WorldMenu.Weather` | Weather | 天气 |
| `WorldMenu.WeatherPrefix` | Weather:  | 天气:  |
| `WorldMenu.WeatherSettings` | Weather Settings | 天气设置 |
| `WorldMenu.WindStrength` | Wind Strength | 风力强度 |

### 氙气灯 / XenonMenu（1 条）

| 键名 | 英文原文 | 当前中文 |
|---|---|---|
| `XenonMenu.PlayerIsnTInAVehicle` | Player isn't in a vehicle | 玩家不在载具中 |

## 文件核验记录

- 本机 ASI SHA-256：`f8e97b90bdaca606c7460e273ee4faeb4985c92942a60f3fe4f19f4547220b3e`。
- 本机 translation.ini SHA-256：`506e8f35f5f89f3561dd8899c5af280fe62f7bcde8fe50c3e90b601142e82fef`。
- 源码有效静态翻译键：972 个；另匹配历史／注释键 9 个；本机未匹配键：0 个；源码独有键：0 个。
- 本次交付仅为对照文档及其提取记录；未进行游戏内显示测试，也未安装汉化补丁。

## 确认记录

- [ ] 术语约定已确认。
- [ ] 常用菜单及选项译文已确认。
- [ ] 地名、人名及品牌色名采用哪套译名已确定。
- [ ] 明确授权后再修改翻译文件／接入遗漏显示文字。
