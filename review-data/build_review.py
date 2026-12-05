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

# English text is a review index only. Installation must use the context records
# or an existing translation key, never a global English-to-Chinese replacement.
ids = json.loads((DATA / 'review-id-map.json').read_text(encoding='utf-8'))
revision = json.loads((DATA / 'round1-revisions.json').read_text(encoding='utf-8'))
if set(ids) != set(proposed) or len(set(ids.values())) != len(ids):
    raise ValueError('Review IDs must match the 1028 original entries without renumbering.')
if revision['source_commit'] != BASELINE['source_commit']:
    raise ValueError('Revision source commit does not match the pinned source.')

for review_id, update in revision['proposed_revisions'].items():
    english = update['english']
    if ids.get(english) != review_id or proposed[english]['chinese'] != update['before']:
        raise ValueError('Proposed revision is stale or mismatched: ' + review_id)
    proposed[english]['chinese'] = update['chinese']
    proposed[english]['review'] = update

for key, update in revision['existing_revisions'].items():
    if current.get(key) != update['before'] or source_entries[key]['english'] != update['english']:
        raise ValueError('Existing-key revision is stale or mismatched: ' + key)

context_overrides = {}
for update in revision['context_overrides']:
    selector = (update['english'], update['file'], update['line'])
    if selector in context_overrides:
        raise ValueError('Duplicate context override: ' + str(selector))
    context_overrides[selector] = update

context_records = []
used_overrides = set()
for english, entry in proposed.items():
    entry['contexts'] = []
    for number, loc in enumerate(entry['locations'], 1):
        selector = (english, loc['file'], loc['line'])
        update = context_overrides.get(selector)
        if update:
            used_overrides.add(selector)
        review = entry.get('review', {})
        record = {
            'context_id':ids[english] + '.C' + str(number).zfill(2),
            'review_id':ids[english], 'english':english,
            'source_commit':BASELINE['source_commit'],
            'file':loc['file'], 'line':loc['line'], 'source_context':loc['context'],
            'chinese':update['chinese'] if update else entry['chinese'],
            'status':update['status'] if update else review.get('status', '初拟，待上下文核对'),
            'note':update['note'] if update else review.get('reason', ''),
            'evidence':update['evidence'] if update else review.get('evidence', []),
        }
        source_lines = (SOURCE / loc['file']).read_text(encoding='utf-8-sig').splitlines()
        if english not in source_lines[loc['line'] - 1]:
            raise ValueError('Context source location is stale: ' + record['context_id'])
        entry['contexts'].append(record)
        context_records.append(record)
    values = list(dict.fromkeys(record['chinese'] for record in entry['contexts']))
    entry['display_chinese'] = values[0] if len(values) == 1 else '按上下文：' + '／'.join(values)

if used_overrides != set(context_overrides):
    raise ValueError('Some context overrides did not match a source occurrence.')

missing = [english for english, entry in proposed.items() if entry['chinese'] is None]
(DATA / 'missing-proposals.json').write_text(json.dumps(missing, ensure_ascii=False, indent=2), encoding='utf-8')
if missing:
    print(json.dumps({'missing':missing}, ensure_ascii=True, indent=2))
    raise SystemExit(2)

LABELS = {
 'aimbot_esp':'自瞄与透视', 'airbrake':'自由移动', 'anims':'动作与情景', 'area_effect':'区域效果',
 'bodyguards':'保镖与角色外观', 'drive_to_marker':'司机与自动驾驶', 'fuel':'燃油系统', 'hotkeys':'快捷键',
 'interior_customization':'室内场景与装修', 'misc':'修改器、手机、收音机及 HUD', 'neonlightsmenu':'霓虹灯',
 'paintmenu':'喷漆、涂装与颜色', 'peds_dont_like_weapons':'NPC 对持械的反应', 'prison_break':'越狱玩法',
 'propplacement':'物体摆放', 'props':'物体与爆炸效果', 'road_laws':'交通规则', 'script':'玩家与主菜单',
 'skins':'角色模型', 'speed_altitude':'速度与高度显示', 'time':'时间与日期', 'tyresmokemenu':'轮胎烟雾',
 'vehicle_weapons':'载具武器', 'vehicles':'车辆功能', 'vehmod_interiorcols':'车辆内饰颜色',
 'vehmodmenu':'载具改装', 'weapons':'武器', 'world':'天气、云层与世界', 'xenonColourMenu':'氙气灯',
 'entcolor':'菜单配色', 'menu_functions':'通用菜单与提示',
}

SECTION_LABELS = {
 'AimbotMenu':'自瞄与透视', 'AnimsMenu':'动作', 'AreaEffectMenu':'区域效果', 'BodyguardMenu':'保镖',
 'Common':'通用', 'FuelMenu':'燃油', 'HotkeysMenu':'快捷键', 'InteriorColsMenu':'车辆内饰颜色',
 'InteriorCustomizationMenu':'室内装修', 'MainMenu':'主菜单及玩家', 'MiscMenu':'其他功能', 'NeonMenu':'霓虹灯',
 'PaintMenu':'喷漆', 'PropsMenu':'物体', 'RoadLawsMenu':'交通规则', 'SkinsMenu':'角色外观',
 'TeleportMenu':'传送', 'TimeMenu':'时间', 'TyreSmokeMenu':'轮胎烟雾', 'VehModMenu':'载具改装',
 'VehicleMenu':'载具', 'VehicleWeaponsMenu':'载具武器', 'WeaponMenu':'武器', 'WorldMenu':'世界', 'XenonMenu':'氙气灯',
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
 ('Airbrake','自由移动模式','采用首轮审阅用语；穿墙、飞行可用于功能说明。'),
 ('Ragdoll','布娃娃效果','开关区分“禁用布娃娃效果”与“中弹时触发布娃娃效果”。'),
 ('Skin','角色模型／外观','角色选择用“模型”，服装、纹理和已保存搭配用“外观”；武器 Skin 不套用“角色模型”。'),
 ('Ped / Peds / Pedestrians','NPC／NPC／行人','Ped、Peds 可包括警察、保镖和敌人，保留 NPC；Pedestrians 按行人语境处理。'),
 ('Prop','物体／配饰','世界物体用“物体”，角色帽子眼镜等用“配饰”，按菜单上下文区分。'),
 ('Drawable','款式','角色部件的模型款式；Texture 另译“纹理”，两者不混用。'),
 ('Mech. Only / Mech. + Visual / Mech. + Vis. + Cosmetic','机械无损／机械与外观无损／机械与外观无损＋自动修复','已核对源码分支，第三档有条件修复调用；不承诺所有车型、车窗及既有形变已实测。'),
 ('Invisibility / Invincibility','隐身／无敌','两项不同功能，译名必须区分。'),
 ('Radar / Waypoint / Blip','小地图／导航点／地图图标','地图相关术语保持统一，任务标记仍按具体用途区分。'),
 ('Online Skins','线上模式角色模型','表示模型来源；在当前线下修改器中的显示不代表进入线上模式。'),
 ('Peds Don\'t Like Weapons','NPC 对持械的反应','源码有包括近战武器的选项，不能缩窄为仅持枪。'),
 ('Alpha (Opacity)','不透明度','原词 Opacity 指不透明度；数值越高越不透明。表内拟译也应统一为“不透明度”。'),
 ('Muffled Radio','电台声音闷化','按审阅建议暂译；源码不能单独证明具体听感，保留待试听状态。'),
 ('Kill Engine / Kill The Engine','摧毁引擎','二者都调用把引擎耐久度设为 -4000 的函数，不是普通熄火。'),
 ('Limp Mode','故障限速模式','源码按引擎损坏程度限速；与人物受伤跛行分开。'),
 ('Persistent Props','保持帽子和眼镜','源码恢复槽 0、1，且有水中例外；不承诺所有配饰永久保存。'),
 ('Wanted Fugitive','逃犯模拟','记录涉案载具或服装，被警察认出后重新通缉。'),
 ('Dirt Level','污渍程度','数值越大越脏，避免使用方向相反的清洁度。'),
 ('Golden Shower','金色','此处为车辆灯光／烟雾色名，按颜色语境处理。'),
 ('GTA 专名和品牌色名','按简体中文资料修订，标明证据边界','已比对部分 Rockstar 中文资料；车漆 GXT2、色号和具体分类名称仍有待核验项。'),
]

lines = [
 '# Enhanced Native Trainer 汉化英中对照（待确认）', '',
 '> 这是供你审阅的文字稿。没有修改游戏目录中的 translation.ini 或 EnhancedNativeTrainer.asi，没有编译或安装新版修改器。', '',
 '修订日期：2026-12-05，第二轮审阅修订版。已吸收两轮审阅意见，修正重复文字并统一菜单标题与选项译名；修订、暂定、源码已核对和游戏内待验分别标记，不把本轮意见视作安装授权。“当前中文”仍忠实保留原基线。', '',
 '## 怎么审阅', '',
 '先看“术语约定”和“优先核对的标题”，再按常用菜单看详细表。修改建议可以直接写成“编号 → 新译文”，例如“N0001 → 你认可的中文”；也可以直接改此文档的“拟译中文”列。原文中的编号、单位和按键会保留其功能含义。', '',
 '## 核对范围与证据', '',
 f'- 本机翻译表：**{len(current)} 条**；附录列出英文、当前中文、修订拟译和键名。',
 f'- 原有 **{len(proposed)} 个英文审阅索引及 N 编号保持不变**；它们展开为 **{len(context_records)} 条源码上下文记录**。同词展示可以合并，实际接入必须按上下文或现有键名区分。',
 f'- 资源浏览器候选：另检出 **{len(deferred)} 个去重项**，主要为角色人名／模型显示名、传送地点以及动作资源字符串。本轮尚未逐条拟译，见“尚未完成的专名范围”；不计入已完成汉化。',
 '- 源码参照：ENT 58.0，2026-08-04 的提交 `' + source_commit + '`。本机 ASI 的文件修改时间也在该日，但时间接近及键名相符不等于二进制与源码逐字节同源证明。',
 '- 源码位置均相对于 `upstream-ent/EnhancedNativeTrainer/src/`，行号来自该固定提交。后续代码接入只在你确认后进行。',
 '- 本机 981 条均已找到对应英文；其中 ' + str(len(historical_keys)) + ' 条只存在于参照源码的注释代码中，在附录标作“历史／注释项”，不能据此认定当前游戏里会显示。',
 '- 原文件以 UTF-8 读取。`%d`、`%s`、`%02d` 和 `~HUD_COLOUR_...~` 等格式标记保留；没有写入游戏目录。',
 '- 这里列出的“新增”指尚未接入翻译的显示文字；部分同词在别的菜单已有翻译键，仍不能自动覆盖这里的硬编码文字。', '',
 '源码与翻译机制参考：[ENT 58.0 源码快照](https://github.com/FIying-Scotsman/GTAV-EnhancedNativeTrainer/tree/' + source_commit + ')、[translation.md](https://github.com/FIying-Scotsman/GTAV-EnhancedNativeTrainer/blob/' + source_commit + '/translation.md)。', '',
 '核对细节：[第二轮审阅处理记录](docs/第二轮审阅处理.md)、[首轮审阅处理记录](docs/首轮审阅处理.md)、[源码语义与官方用语证据](docs/源码语义核对.md)。', '',
 '译名优先级：游戏内官方简体中文 > Rockstar 简体中文官方用语 > 玩家常用表达 > 按功能意译。NPC、HUD、ESP 等缩写按菜单需要保留。', '',
 '## 术语约定：累计修订', '', '| 英文 | 拟用中文 | 说明 |', '|---|---|---|',
]
for row in TERMS:
    lines.append('| ' + ' | '.join(cell(x) for x in row) + ' |')

groups = collections.defaultdict(list)
for english, entry in proposed.items():
    groups[Path(entry['locations'][0]['file']).stem].append((english, entry))

lines += ['', '## 优先核对的标题与常用功能', '', '| 编号 | 英文 | 拟译中文 |', '|---|---|---|']
for english, entry in sorted(proposed.items(), key=lambda row:row[0].casefold()):
    if any(re.search(r'draw_generic_menu|std::string caption\s*=|caption\s*=', loc['context']) for loc in entry['locations']):
        lines.append(f'| {ids[english]} | {cell(english)} | {cell(entry["display_chinese"])} |')

lines += ['', '## 新增拟译明细', '', '以下按菜单分组，保留原始 N 编号。出现不同含义时展示各上下文译文，不能把主表当作全局英文替换表。每处源码位置、代码行、译文及状态完整记录在 `review-data/context-catalogue.json`。', '']
for group in sorted(groups):
    rows = sorted(groups[group], key=lambda row:row[0].casefold())
    lines += ['### ' + LABELS.get(group, group) + '（' + str(len(rows)) + ' 项）', '', '| 编号 | 英文原文 | 修订拟译 | 位置／出现次数 | 审阅状态 |', '|---|---|---|---|---|']
    for english, entry in rows:
        text = entry['display_chinese']
        status = entry.get('review', {}).get('status', '初拟，待上下文核对')
        if len({record['chinese'] for record in entry['contexts']}) > 1:
            status = '同词多义，按上下文区分'
        loc = location(entry['locations'][0])
        if len(entry['locations']) > 1:
            loc += '，共 ' + str(len(entry['locations'])) + ' 处'
        lines.append(f'| {ids[english]} | {cell(english)} | {cell(text)} | {loc} | {cell(status)} |')
    lines.append('')

lines += ['## 同词多义与上下文覆盖', '', '| 上下文编号或翻译键 | 英文 | 译文 | 上下文 |', '|---|---|---|---|']
for record in context_records:
    selector = (record['english'], record['file'], record['line'])
    if selector in context_overrides:
        lines.append('| ' + code(record['context_id']) + ' | ' + cell(record['english']) + ' | ' + cell(record['chinese']) + ' | ' + location(record) + '：' + cell(record['note']) + ' |')
lines.append('| `VehModMenu.Front` | Front | 前轮 | `features/vehmodmenu.cpp:540`，轮毂选择；与 N0395 的霓虹灯前方分开。 |')
lines += ['', '## 现有译文的累计修订', '', '| 键名 | 英文 | 当前中文 | 修订拟译 | 状态／原因 |', '|---|---|---|---|---|']
for key, update in sorted(revision['existing_revisions'].items()):
    lines.append('| ' + ' | '.join([code(key),cell(update['english']),cell(current[key]),cell(update['chinese']),cell(update['status'] + '；' + update['reason'])]) + ' |')

lines += ['', '## 尚未完成的专名范围', '',
 '本轮先让你确认功能术语，尚未把以下候选逐条配上中文，因此不能据此宣称“完整汉化”。后续仍需要核对：', '',
 '- `skins.h`：角色人名、职业、动物和 NPC 模型显示名；人名需统一音译，模型资源 ID 保持不变。',
 '- `teleportation.cpp`：安全屋、建筑、海底地点、线上室内场景等地点显示名；应优先对齐游戏中文地名。',
 '- `anims.cpp`：部分字符串实际由动作字典与动画资源名组成；可翻译菜单标题和显示说明，资源 ID 不能直接改。', '',
 '完整候选证据保存在同目录的 `review-data/english-candidates.json`。这些是源码文本候选，不代表每条都应翻译，日志、资源 ID 与实际 UI 显示名仍需区分。', '',
 '## 附录：当前 translation.ini 的全部译文', '',
 '“当前中文”逐条保留原文件；“修订拟译”只表示本轮提议，没有安装到游戏中。没有重拟的条目标记为基线保留。格式片段保持原样。', '',
]
for section in sorted({key.split('.')[0] for key in current}):
    keys = sorted(key for key in current if key.split('.')[0] == section)
    lines += ['### ' + SECTION_LABELS.get(section,section) + ' / ' + section + '（' + str(len(keys)) + ' 条）', '', '| 键名 | 英文原文 | 当前中文 | 修订拟译 | 状态 |', '|---|---|---|---|---|']
    for key in keys:
        english = source_entries.get(key,{}).get('english','【参照源码未匹配，需要单独核对】')
        if key in historical_keys:
            english += ' ［历史／注释项］'
        update = revision['existing_revisions'].get(key)
        new = update['chinese'] if update else current[key]
        status = update['status'] if update else '基线保留，未重拟'
        lines.append('| ' + code(key) + ' | ' + cell(english) + ' | ' + cell(current[key]) + ' | ' + cell(new) + ' | ' + cell(status) + ' |')
    lines.append('')

lines += ['## 文件核验记录', '',
 '- 本机 ASI SHA-256：`' + asi_sha256 + '`。',
 '- 本机 translation.ini SHA-256：`' + sha(INI) + '`。',
 '- 源码有效静态翻译键：' + str(active_source_count) + ' 个；另匹配历史／注释键 ' + str(len(historical_keys)) + ' 个；本机未匹配键：' + str(len(ini_only)) + ' 个；源码独有键：' + str(len(source_only)) + ' 个。',
 '- 本次交付仅为对照文档及其提取记录；未进行游戏内显示测试，也未安装汉化补丁。', '',
 '## 确认记录', '',
 '- [x] 已收到并处理首轮审阅意见，保留暂定项。',
 '- [x] 已处理第二轮 13 处勘误与译名统一，保留拼接提示末尾空格。',
 '- [ ] 修订稿中的术语约定已最终确认。',
 '- [ ] 常用菜单及选项译文已确认。',
 '- [ ] 地名、人名及品牌色名采用哪套译名已确定。',
 '- [ ] 明确授权后再修改翻译文件／接入遗漏显示文字。', '',
]
output = ROOT / 'ENT_汉化英中对照_待确认.md'
output.write_text('\n'.join(lines), encoding='utf-8')
catalogue = {'schema_version':1,'source_commit':source_commit,'usage':'Review data only. Match context_id/source location or translation key, never English alone.', 'raw_ui_contexts':context_records,'existing_keys':[{'key':key,'english':source_entries[key]['english'],'current_chinese':current[key],'proposed_chinese':revision['existing_revisions'].get(key,{}).get('chinese',current[key]),'file':source_entries[key]['file'],'line':source_entries[key]['line'],'status':revision['existing_revisions'].get(key,{}).get('status','基线保留，未重拟')} for key in sorted(current)]}
(DATA / 'context-catalogue.json').write_text(json.dumps(catalogue,ensure_ascii=False,indent=2) + '\n',encoding='utf-8')
report = {'source_commit':source_commit,'current_entries':len(current),'active_source_keys':active_source_count,'historical_keys':historical_keys, 'ini_only':ini_only,'source_only':source_only,'new_proposals':len(proposed),'deferred_resource_candidates':len(deferred), 'manual_pairs':len(manual),'document':output.name,'document_bytes':output.stat().st_size,'game_asi_sha256':asi_sha256,'game_translation_sha256':sha(INI),'revision':revision['revision'],'context_records':len(context_records),'revised_proposed_texts':sum(x['before'] != x['chinese'] for x in revision['proposed_revisions'].values()),'revised_existing_texts':sum(x['before'] != x['chinese'] for x in revision['existing_revisions'].values()),'context_overrides':len(context_overrides)}
(DATA/'review-manifest.json').write_text(json.dumps(report,ensure_ascii=False,indent=2),encoding='utf-8')
print(json.dumps(report, ensure_ascii=True, indent=2))
