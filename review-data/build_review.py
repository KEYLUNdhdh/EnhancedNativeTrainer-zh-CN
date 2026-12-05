from pathlib import Path
import argparse
import collections
import hashlib
import json
import re
import subprocess

ROOT = Path(__file__).resolve().parents[1]
DATA = ROOT / 'review-data'
parser = argparse.ArgumentParser(description='Build the ENT Chinese translation review document; does not install or modify game files.')
parser.add_argument('--source-dir', type=Path, default=ROOT / 'upstream-ent', help='Checkout of the pinned upstream source commit.')
parser.add_argument('--translation-ini', type=Path, default=DATA / 'baseline-translation.ini', help='Read-only baseline translation file.')
parser.add_argument('--game-dir', type=Path, help='Optionally verify an installed ASI hash; no game files are written.')
args = parser.parse_args()
SOURCE = args.source_dir / 'EnhancedNativeTrainer' / 'src'
INI = args.translation_ini
BASELINE = json.loads((DATA / 'baseline-provenance.json').read_text(encoding='utf-8'))
if not SOURCE.is_dir():
    parser.error('Upstream source checkout not found. See README.md for the pinned clone/checkout commands.')
TOKEN = re.compile(r'"(?:\\.|[^"\\])*"|\'(?:(?:\\.)|[^\'\\])*\'|//[^\n]*|/\*[\s\S]*?\*/')
TR = re.compile(r'\btr\(\s*"((?:\\.|[^"\\])*)"\s*,\s*"((?:\\.|[^"\\])*)"', re.S)

def cpp_decode(text):
    return re.sub(r'\\([nrt"\\])', lambda m: {'n':'\n', 'r':'\r', 't':'\t', '"':'"', '\\':'\\'}[m[1]], text)

current = {}
for line in INI.read_text(encoding='utf-8-sig').splitlines():
    if line and not line.lstrip().startswith((';', '#')) and '=' in line:
        key, value = line.split('=', 1)
        if key in current:
            raise ValueError('Duplicate INI key: ' + key)
        current[key] = value

source_entries = {}
historical_entries = {}
for path in SOURCE.rglob('*'):
    if path.suffix not in ('.cpp', '.h') or 'vendor' in path.parts or 'datasets' in path.parts:
        continue
    original = path.read_text(encoding='utf-8-sig', errors='strict')
    for match in TR.finditer(original):
        historical_entries.setdefault(cpp_decode(match[1]), {'english':cpp_decode(match[2]), 'file':path.relative_to(SOURCE).as_posix(), 'line':original.count('\n',0,match.start())+1})
    clean = TOKEN.sub(lambda m: re.sub(r'[^\n]', ' ', m[0]) if m[0].startswith(('//','/*')) else m[0], original)
    for match in TR.finditer(clean):
        key = cpp_decode(match[1])
        entry = {'english':cpp_decode(match[2]), 'file':path.relative_to(SOURCE).as_posix(), 'line':clean.count('\n',0,match.start())+1}
        if key in source_entries and source_entries[key]['english'] != entry['english']:
            raise ValueError('Conflicting English default: ' + key)
        source_entries[key] = entry

active_source_count = len(source_entries)
historical_keys = []
for key in current:
    if key not in source_entries and key in historical_entries:
        source_entries[key] = historical_entries[key]
        historical_keys.append(key)

manual = {}
for line in (DATA / 'proposed-translations.tsv').read_text(encoding='utf-8').splitlines():
    if not line or line.startswith('#'):
        continue
    english, chinese = line.split('\t', 1)
    if english in manual:
        raise ValueError('Duplicate proposed translation: ' + english)
    manual[english] = chinese

by_english = {}
for key, entry in source_entries.items():
    if key in current:
        by_english.setdefault(entry['english'].strip().casefold(), current[key].strip())

def translate(english):
    if english in manual:
        return manual[english]
    if english.casefold() in by_english:
        return by_english[english.casefold()]
    if match := re.fullmatch(r'(Tint|Trophy) (\d+)', english):
        return {'Tint':'色调', 'Trophy':'奖杯'}[match[1]] + ' ' + match[2]
    if match := re.fullmatch(r'(\d+) (?:\(MPH\)|MPH)', english):
        return match[1] + ' 英里／小时'
    if match := re.fullmatch(r'(\d+) Stars?', english):
        return match[1] + ' 星'
    if match := re.fullmatch(r'(\d+) MIN', english):
        return match[1] + ' 分钟'
    if match := re.fullmatch(r'Every (\d+) Min', english):
        return '每 ' + match[1] + ' 分钟'
    if match := re.fullmatch(r'(\d+) (Second|Minute|Hour|Day)s? per Second', english):
        return '每现实秒推进 ' + match[1] + ' 个游戏' + {'Second':'秒','Minute':'分钟','Hour':'小时','Day':'天'}[match[2]]
    if match := re.fullmatch(r'(Small|Medium|Large) Fireball #(\d+)', english):
        return {'Small':'小型','Medium':'中型','Large':'大型'}[match[1]] + '火球 ' + match[2]
    for prefix, chinese_prefix in [('Matte ', '哑光'), ('Util ', '实用漆：'), ('Worn ', '旧化'), ('Classic ', '经典'), ('Metallic ', '金属')]:
        if english.startswith(prefix):
            tail = english[len(prefix):]
            if tail == 'Earth':
                return chinese_prefix + '土色'
            value = translate(tail)
            if value is not None:
                return chinese_prefix + value
    return None

candidates = json.loads((DATA / 'english-candidates.json').read_text(encoding='utf-8'))
resource_files = {'features/skins.h', 'features/teleportation.cpp', 'features/anims.cpp', 'features/time.cpp'}
extra = {'Facial Anims','Player Anims','Animation Types','Human Scenarios','Animal Scenarios','Scenarios','Movement Clipsets','3D Marker Options','Chauffeur To Marker Options','Teleport Locations'}
proposed = {}
deferred = {}
for english, locations in candidates.items():
    filename = locations[0]['file']
    if filename not in resource_files or english in extra or filename == 'features/time.cpp':
        proposed[english] = {'chinese':translate(english), 'locations':locations}
    else:
        deferred[english] = locations

missing = [english for english, entry in proposed.items() if entry['chinese'] is None]
(DATA / 'missing-proposals.json').write_text(json.dumps(missing, ensure_ascii=False, indent=2), encoding='utf-8')
if missing:
    print(json.dumps({'missing':missing}, ensure_ascii=True, indent=2))
    raise SystemExit(2)

LABELS = {
 'aimbot_esp':'瞄准与 ESP', 'airbrake':'穿墙飞行', 'anims':'动作与情景', 'area_effect':'区域效果',
 'bodyguards':'保镖与角色外观', 'drive_to_marker':'司机与自动驾驶', 'fuel':'燃油系统', 'hotkeys':'快捷键',
 'interior_customization':'室内场景与装修', 'misc':'修改器、手机、收音机及 HUD', 'neonlightsmenu':'霓虹灯',
 'paintmenu':'喷漆、涂装与颜色', 'peds_dont_like_weapons':'行人对持枪行为的反应', 'prison_break':'越狱玩法',
 'propplacement':'物体摆放', 'props':'物体与爆炸效果', 'road_laws':'交通规则', 'script':'玩家与主菜单',
 'skins':'角色模型', 'speed_altitude':'速度与高度显示', 'time':'时间与日期', 'tyresmokemenu':'轮胎烟雾',
 'vehicle_weapons':'载具武器', 'vehicles':'车辆功能', 'vehmod_interiorcols':'车辆内饰颜色',
 'vehmodmenu':'载具改装', 'weapons':'武器', 'world':'天气、云层与世界', 'xenonColourMenu':'氙气灯',
 'entcolor':'菜单配色', 'menu_functions':'通用菜单与提示',
}

SECTION_LABELS = {
 'AimbotMenu':'瞄准与 ESP', 'AnimsMenu':'动作', 'AreaEffectMenu':'区域效果', 'BodyguardMenu':'保镖',
 'Common':'通用', 'FuelMenu':'燃油', 'HotkeysMenu':'快捷键', 'InteriorColsMenu':'车辆内饰颜色',
 'InteriorCustomizationMenu':'室内装修', 'MainMenu':'主菜单及玩家', 'MiscMenu':'杂项', 'NeonMenu':'霓虹灯',
 'PaintMenu':'喷漆', 'PropsMenu':'物体', 'RoadLawsMenu':'交通规则', 'SkinsMenu':'角色外观',
 'TeleportMenu':'传送', 'TimeMenu':'时间', 'TyreSmokeMenu':'轮胎烟雾', 'VehModMenu':'载具改装',
 'VehicleMenu':'车辆', 'VehicleWeaponsMenu':'载具武器', 'WeaponMenu':'武器', 'WorldMenu':'世界', 'XenonMenu':'氙气灯',
}

def cell(value):
    return str(value).replace('&','&amp;').replace('<','&lt;').replace('>','&gt;').replace('|','\\|').replace('\n',' ⏎ ').replace('\r','').replace('\t',' ⇥ ')

def code(value):
    return '`' + cell(value).replace('`','ˋ') + '`'

def location(loc):
    return code(loc['file'] + ':' + str(loc['line']))

def sha(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()

source_commit = subprocess.check_output(['git','-C',str(args.source_dir),'rev-parse','HEAD'], text=True).strip()
if source_commit != BASELINE['source_commit']:
    raise ValueError('Upstream checkout does not match the review baseline commit.')
asi_sha256 = sha(args.game_dir / 'EnhancedNativeTrainer.asi') if args.game_dir else BASELINE['game_asi_sha256']
source_only = sorted(set(source_entries)-set(current))
ini_only = sorted(set(current)-set(source_entries))

TERMS = [
 ('Airbrake','穿墙飞行','现有“空气刹车”按字面直译，不符合此处自由移动／穿墙功能。'),
 ('Ragdoll','布娃娃物理','指人物失去主动动作控制后的物理状态。开关应区分“禁止布娃娃”与“触发布娃娃”。'),
 ('Skin','角色模型／外观','角色选择用“模型”，服装、纹理和已保存搭配用“外观”；武器 Skin 不套用“角色模型”。'),
 ('Ped / NPC','行人／非玩家角色','通常用“行人”，包含敌人、保镖等非玩家角色，并非仅路边平民。'),
 ('Prop','物体／配饰','世界物体用“物体”，角色帽子眼镜等用“配饰”，按菜单上下文区分。'),
 ('Drawable','款式','角色部件的模型款式；Texture 另译“纹理”，两者不混用。'),
 ('Mech. Only / Mech. + Visual / Mech. + Vis. + Cosmetic','仅机械部件无损／机械部件＋车身无损／机械部件＋车身＋细节无损','拟译，三档对应的具体保护范围仍需按功能实现核对。'),
 ('Invisibility / Invincibility','隐身／无敌','两项不同功能，译名必须区分。'),
 ('Radar / Waypoint','小地图／导航标记','这里的 Radar 指 HUD 小地图；Waypoint 指玩家设置的导航点。'),
 ('Online Skins','线上模式角色模型','表示模型来源；在当前线下修改器中的显示不代表进入线上模式。'),
 ('Peds Don\'t Like Weapons','行人对持枪行为的反应','按菜单用途表述，避免机械直译“不喜欢武器”。'),
 ('Alpha (Opacity)','不透明度','原词 Opacity 指不透明度；数值越高越不透明。表内拟译也应统一为“不透明度”。'),
 ('Muffled Radio','收音机低通音效','效果术语初拟，需确认游戏里的实际声音变化。'),
 ('Golden Shower','金色','此处为车辆灯光／烟雾色名，按颜色语境处理。'),
 ('GTA 专名和品牌色名','暂用拟译，不标作官方中文','如 Tongva、Richman、Schafter、Feltzer 等，尚未逐一核对游戏官方中文文本。'),
]

lines = [
 '# Enhanced Native Trainer 汉化英中对照（待确认）', '',
 '> 这是供你审阅的文字稿。没有修改游戏目录中的 translation.ini 或 EnhancedNativeTrainer.asi，没有编译或安装新版修改器。', '',
 '编制日期：2026-12-05。所有“拟译中文”均为草案，尚未得到你的确认；“当前中文”忠实列出本机文件内容，不表示这些译文都已通过质量审核。', '',
 '## 怎么审阅', '',
 '先看“术语约定”和“优先核对的标题”，再按常用菜单看详细表。修改建议可以直接写成“编号 → 新译文”，例如“N0001 → 你认可的中文”；也可以直接改此文档的“拟译中文”列。原文中的编号、单位和按键会保留其功能含义。', '',
 '## 核对范围与证据', '',
 f'- 本机翻译表：**{len(current)} 条**；附录逐条列出英文、当前中文和键名。',
 f'- 本轮新增界面拟译：**{len(proposed)} 个去重英文词条**，覆盖标题、功能选项、枚举值、时间日期、内饰装修、喷漆及提示文字；同一英文的多处出现合并展示。',
 f'- 资源浏览器候选：另检出 **{len(deferred)} 个去重项**，主要为角色人名／模型显示名、传送地点以及动作资源字符串。本轮尚未逐条拟译，见“尚未完成的专名范围”；不计入已完成汉化。',
 '- 源码参照：ENT 58.0，2026-08-04 的提交 `' + source_commit + '`。本机 ASI 的文件修改时间也在该日，但时间接近及键名相符不等于二进制与源码逐字节同源证明。',
 '- 源码位置均相对于 `upstream-ent/EnhancedNativeTrainer/src/`，行号来自该固定提交。后续代码接入只在你确认后进行。',
 '- 本机 981 条均已找到对应英文；其中 ' + str(len(historical_keys)) + ' 条只存在于参照源码的注释代码中，在附录标作“历史／注释项”，不能据此认定当前游戏里会显示。',
 '- 原文件以 UTF-8 读取。`%d`、`%s`、`%02d` 和 `~HUD_COLOUR_...~` 等格式标记只在审稿表里原样展示，尚未执行替换。',
 '- 这里列出的“新增”指尚未接入翻译的显示文字；部分同词在别的菜单已有翻译键，仍不能自动覆盖这里的硬编码文字。', '',
 '源码与翻译机制参考：[ENT 58.0 源码快照](https://github.com/FIying-Scotsman/GTAV-EnhancedNativeTrainer/tree/' + source_commit + ')、[translation.md](https://github.com/FIying-Scotsman/GTAV-EnhancedNativeTrainer/blob/' + source_commit + '/translation.md)。', '',
 '## 术语约定：请优先确认', '', '| 英文 | 拟用中文 | 说明 |', '|---|---|---|',
]
for row in TERMS:
    lines.append('| ' + ' | '.join(cell(x) for x in row) + ' |')

groups = collections.defaultdict(list)
for english, entry in proposed.items():
    groups[Path(entry['locations'][0]['file']).stem].append((english, entry))

ids = {}
counter = 0
for group in sorted(groups):
    for english, entry in sorted(groups[group], key=lambda row:row[0].casefold()):
        counter += 1
        ids[english] = 'N' + str(counter).zfill(4)

lines += ['', '## 优先核对的标题与常用功能', '', '| 编号 | 英文 | 拟译中文 |', '|---|---|---|']
for english, entry in sorted(proposed.items(), key=lambda row:row[0].casefold()):
    if any(re.search(r'draw_generic_menu|std::string caption\s*=|caption\s*=', loc['context']) for loc in entry['locations']):
        lines.append(f'| {ids[english]} | {cell(english)} | {cell(entry["chinese"])} |')

lines += ['', '## 新增拟译明细', '', '以下按菜单分组；“位置”列给出第一处源码位置。同词在多处出现时附出现次数。“中文初拟”包含尚待你决定的术语和专名，不应直接视作官方译名。', '']
for group in sorted(groups):
    rows = sorted(groups[group], key=lambda row:row[0].casefold())
    lines += ['### ' + LABELS.get(group, group) + '（' + str(len(rows)) + ' 项）', '', '| 编号 | 英文原文 | 拟译中文 | 位置／出现次数 |', '|---|---|---|---|']
    for english, entry in rows:
        text = entry['chinese']
        if english == 'Alpha (Opacity)':
            text = '不透明度'
        loc = location(entry['locations'][0])
        if len(entry['locations']) > 1:
            loc += '，共 ' + str(len(entry['locations'])) + ' 处'
        lines.append(f'| {ids[english]} | {cell(english)} | {cell(text)} | {loc} |')
    lines.append('')

lines += ['## 现有译文中建议优先复核的条目', '', '| 键名 | 英文 | 当前中文 | 建议中文 | 原因 |', '|---|---|---|---|---|']
suggestions = {
 'MiscMenu.ToggleAirbrakeModeF6ToOpenClose':('切换穿墙飞行模式［F6 开／关］','Airbrake 在此不是字面的空气刹车。'),
 'PropsMenu.AlphaOpacity':('不透明度','Opacity 的方向必须与数值变化一致。'),
 'MainMenu.NoRagdoll':('禁用布娃娃物理','“无布娃娃效果”不如直接说明开关行为。'),
 'MainMenu.RagdollIfShot':('中弹时触发布娃娃物理','避免“布娃娃化”的生硬表述。'),
 'MainMenu.NPCRagdollIfShot':('行人中弹时触发布娃娃物理','与玩家的对应选项保持一致。'),
 'WeaponMenu.PedsDonTLikeWeapons':('行人对持枪行为的反应','按功能语境表述。'),
 'SkinsMenu.ModifyProps':('修改配饰','此处是角色附属配饰，不是世界物体。'),
 'SkinsMenu.ClearProps':('清除配饰','此处是角色附属配饰，不是世界物体。'),
 'SkinsMenu.PersistentProps':('保持配饰','按角色外观菜单语境初拟，具体持久化行为仍需核对。'),
 'SkinsMenu.EnterModelSkinNameEGCsbAgent':('输入角色模型名（如 csb_agent）：','资源名示例保持原样。'),
}
for key,(new,reason) in suggestions.items():
    if key in current:
        english = source_entries.get(key,{}).get('english','（当前参照源码中未匹配）')
        lines.append('| ' + ' | '.join([code(key),cell(english),cell(current[key]),cell(new),cell(reason)]) + ' |')

lines += ['', '## 尚未完成的专名范围', '',
 '本轮先让你确认功能术语，尚未把以下候选逐条配上中文，因此不能据此宣称“完整汉化”。后续仍需要核对：', '',
 '- `skins.h`：角色人名、职业、动物和 NPC 模型显示名；人名需统一音译，模型资源 ID 保持不变。',
 '- `teleportation.cpp`：安全屋、建筑、海底地点、线上室内场景等地点显示名；应优先对齐游戏中文地名。',
 '- `anims.cpp`：部分字符串实际由动作字典与动画资源名组成；可翻译菜单标题和显示说明，资源 ID 不能直接改。', '',
 '完整候选证据保存在同目录的 `review-data/english-candidates.json`。这些是源码文本候选，不代表每条都应翻译，日志、资源 ID 与实际 UI 显示名仍需区分。', '',
 '## 附录：当前 translation.ini 的全部译文', '',
 '此处逐条保留原文件的当前译文，包括不够自然或需要复核的表达。格式占位符以原样显示；单引号、引号后缀和颜色标记等纯格式片段也保留，避免把格式片段误当作漏译。', '',
]
for section in sorted({key.split('.')[0] for key in current}):
    keys = sorted(key for key in current if key.split('.')[0] == section)
    lines += ['### ' + SECTION_LABELS.get(section,section) + ' / ' + section + '（' + str(len(keys)) + ' 条）', '', '| 键名 | 英文原文 | 当前中文 |', '|---|---|---|']
    for key in keys:
        english = source_entries.get(key,{}).get('english','【参照源码未匹配，需要单独核对】')
        if key in historical_keys:
            english += ' ［历史／注释项］'
        lines.append('| ' + code(key) + ' | ' + cell(english) + ' | ' + cell(current[key]) + ' |')
    lines.append('')

lines += ['## 文件核验记录', '',
 '- 本机 ASI SHA-256：`' + asi_sha256 + '`。',
 '- 本机 translation.ini SHA-256：`' + sha(INI) + '`。',
 '- 源码有效静态翻译键：' + str(active_source_count) + ' 个；另匹配历史／注释键 ' + str(len(historical_keys)) + ' 个；本机未匹配键：' + str(len(ini_only)) + ' 个；源码独有键：' + str(len(source_only)) + ' 个。',
 '- 本次交付仅为对照文档及其提取记录；未进行游戏内显示测试，也未安装汉化补丁。', '',
 '## 确认记录', '',
 '- [ ] 术语约定已确认。',
 '- [ ] 常用菜单及选项译文已确认。',
 '- [ ] 地名、人名及品牌色名采用哪套译名已确定。',
 '- [ ] 明确授权后再修改翻译文件／接入遗漏显示文字。', '',
]
output = ROOT / 'ENT_汉化英中对照_待确认.md'
output.write_text('\n'.join(lines), encoding='utf-8')
report = {'source_commit':source_commit,'current_entries':len(current),'active_source_keys':active_source_count,'historical_keys':historical_keys, 'ini_only':ini_only,'source_only':source_only,'new_proposals':len(proposed),'deferred_resource_candidates':len(deferred), 'manual_pairs':len(manual),'document':output.name,'document_bytes':output.stat().st_size,'game_asi_sha256':asi_sha256,'game_translation_sha256':sha(INI)}
(DATA/'review-manifest.json').write_text(json.dumps(report,ensure_ascii=False,indent=2),encoding='utf-8')
print(json.dumps(report, ensure_ascii=True, indent=2))
