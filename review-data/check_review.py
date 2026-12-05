"""Validate the published review data without writing to a game installation."""
from pathlib import Path
import argparse
import collections
import hashlib
import json
import re

ROOT = Path(__file__).resolve().parents[1]
DATA = ROOT / 'review-data'
parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument('--game-dir', type=Path, help='Optionally check installed files against the recorded baseline.')
args = parser.parse_args()

def read_json(name):
    return json.loads((DATA / name).read_text(encoding='utf-8'))

def digest(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()

manifest = read_json('review-manifest.json')
baseline = read_json('baseline-provenance.json')
revision = read_json('round1-revisions.json')
catalogue = read_json('context-catalogue.json')
ids = read_json('review-id-map.json')
document = (ROOT / manifest['document']).read_text(encoding='utf-8')
raw = catalogue['raw_ui_contexts']
existing = {entry['key']:entry for entry in catalogue['existing_keys']}

assert len(ids) == 1028 and len(set(ids.values())) == 1028
assert manifest['new_proposals'] == 1028
assert manifest['deferred_resource_candidates'] == 1534
assert len(existing) == 981
assert len(raw) == manifest['context_records']
assert len({entry['context_id'] for entry in raw}) == len(raw)
assert {entry['review_id'] for entry in raw} == set(ids.values())
assert all(ids[entry['english']] == entry['review_id'] for entry in raw)
assert all(entry['chinese'] for entry in raw)
assert not manifest['ini_only'] and not manifest['source_only']
assert catalogue['source_commit'] == baseline['source_commit'] == revision['source_commit']
assert digest(DATA / 'baseline-translation.ini') == baseline['game_translation_sha256']
assert len((ROOT / manifest['document']).read_bytes()) == manifest['document_bytes']
assert '\ufffd' not in document

details = document.split('## 新增拟译明细', 1)[1].split('## 同词多义与上下文覆盖', 1)[0]
assert len(re.findall(r'^\| N\d{4} \|', details, re.M)) == 1028
front = [entry for entry in raw if entry['english'] == 'Front']
assert front and all(entry['file'] == 'features/neonlightsmenu.cpp' and entry['chinese'] == '前方' for entry in front)
assert existing['VehModMenu.Front']['proposed_chinese'] == '前轮'
assert next(entry for entry in raw if entry['english'] == 'Kill Engine')['chinese'] == '摧毁引擎'
assert existing['VehicleMenu.KillTheEngine']['proposed_chinese'] == '摧毁引擎'
assert next(entry for entry in raw if entry['english'] == 'Hold Exit To Kill Engine')['chinese'] == '按住下车键熄火'
assert existing['VehicleMenu.LimpMode']['proposed_chinese'] == '故障限速模式'
assert existing['SkinsMenu.PersistentProps']['proposed_chinese'] == '保持帽子和眼镜'
assert existing['PaintMenu.DirtLevel']['proposed_chinese'] == '污渍程度'
assert len({entry['chinese'] for entry in raw if entry['english'] == 'Normal'}) > 1
assert next(entry for entry in raw if entry['english'] == '1 Day per Second')['chinese'] == '1 天/秒'
assert next(entry for entry in raw if entry['english'] == 'Muffled Radio')['status'] == '待游戏内试听'
for entry in raw:
    if entry['english'] in ('Burst Semi', 'Burst Auto'):
        assert '三连发' not in entry['chinese']
    if entry['english'] == 'Epsilon Blue' or entry['english'] == 'Util' or entry['english'].startswith('Util '):
        assert '待核验' in entry['status']

# Review edits must retain the same substitutions and game text control markers.
printf = re.compile(r'%(?:[-+#0 ]*)(?:\d+|\*)?(?:\.(?:\d+|\*))?(?:hh|h|ll|l|L|j|z|t)?[diuoxXfFeEgGaAcspn]')
gta = re.compile(r'~[^~]+~')
for key, entry in revision['existing_revisions'].items():
    for token in (printf, gta):
        assert collections.Counter(token.findall(entry['before'])) == collections.Counter(token.findall(entry['chinese'])), key
    assert existing[key]['proposed_chinese'] == entry['chinese']

if args.game_dir:
    assert digest(args.game_dir / 'EnhancedNativeTrainer.asi') == baseline['game_asi_sha256']
    assert digest(args.game_dir / 'Enhanced Native Trainer' / 'translation.ini') == baseline['game_translation_sha256']

print(json.dumps({'validation':'passed','review_ids':len(ids),'raw_ui_contexts':len(raw),'existing_keys':len(existing),'game_files_checked':bool(args.game_dir)}, ensure_ascii=True))
