"""Check integration evidence and generate a standalone test of the real C++ loader."""
from pathlib import Path
import collections
import json
import re
import sys

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / 'scripts'))
from integrate import masked


def read_ini(path):
    result = {}
    for line in path.read_text(encoding='utf-8-sig').splitlines():
        if not line.strip() or line.lstrip().startswith((';','#','[')):
            continue
        key,value = line.split('=',1)
        assert key not in result, key
        result[key] = value
    return result


def main():
    ledger = json.loads((ROOT/'localization/context-bindings.json').read_text(encoding='utf-8'))
    cat = json.loads((ROOT/'review-data/context-catalogue.json').read_text(encoding='utf-8'))
    ini = read_ini(ROOT/'localization/translation.ini')
    baseline = read_ini(ROOT/'review-data/baseline-translation.ini')
    assert len(ini) == ledger['total_keys']
    assert len(ledger['contexts']) == len(cat['raw_ui_contexts']) == 1536
    assert len({x['context_id'] for x in ledger['contexts']}) == 1536
    assert sum(ini[k] != v for k,v in baseline.items()) == 125
    assert all(ini[x['key']] == x['proposed_chinese'] for x in cat['existing_keys'])
    assert '\ufffd' not in (ROOT/'localization/translation.ini').read_text(encoding='utf-8')
    token = re.compile(r'%(?:[-+#0 ]*)(?:\d+|\*)?(?:\.(?:\d+|\*))?(?:hh|h|ll|l|L|j|z|t)?[diuoxXfFeEgGaAcspn]|~[^~]+~')
    inherited_token_mismatches = []
    for key,english in ledger['defaults'].items():
        # This suffix is concatenated to a percentage, not passed to printf.
        # "% F" happens to look like a printf directive to a lexical regex.
        if key == 'PaintMenu.FadedSuffix':
            assert english == '% Faded' and ini[key] == '% 褪色'
            continue
        a,b = collections.Counter(token.findall(english)), collections.Counter(token.findall(ini[key]))
        if a != b:
            if key in baseline:
                inherited_token_mismatches.append(key)
            else:
                raise AssertionError(('New format token mismatch', key,a,b))
    src = ROOT/'build/source/EnhancedNativeTrainer/src'
    original = ROOT/'upstream-ent/EnhancedNativeTrainer/src'
    changed = {fn:(src/fn).read_text(encoding='utf-8-sig') for fn in ledger['changed_source_files']}
    header = (src/'ui_support/menu_functions.h').read_text(encoding='utf-8-sig')
    start = header.index('inline void draw_menu_header_line(')
    end = header.index('\ntemplate<typename T>', start)
    header_fonts = re.findall(r'HUD::SET_TEXT_FONT\((\w+)\)', header[start:end])
    assert header_fonts == ['fontItem', 'fontHeader'], 'Title uses body font; page counter keeps header font'
    assert 'const int fontHeader = 4, fontItem = 0, fontWanted = 7;' in header
    for b in ledger['contexts']:
        if b['mode'] in ('preserve_identifier','inactive_legacy_caption'):
            # Entire original line survives, except duplicate cloud rows where the
            # caption field changes and the engine ID remains in the second field.
            old = (original/b['file']).read_text(encoding='utf-8-sig').splitlines()[b['line']-1]
            now = changed.get(b['file'], (src/b['file']).read_text(encoding='utf-8-sig'))
            if b['reason'].startswith('Second field'):
                assert ', "'+b['english']+'",' in now
            else:
                assert old in now, ('Identifier changed',b['context_id'])
        else:
            assert ini[b['key']] == b['runtime_chinese'], b['context_id']
            assert ledger['defaults'][b['key']] == b['runtime_default']
            if b['mode'] == 'direct_tr':
                assert 'tr("'+b['key']+'",' in changed[b['file']], b['context_id']
    for name,scope in ledger['caption_scopes'].items():
        assert any('tr_captions("'+scope+'",' in t or 'tr_caption("'+scope+'",' in t for t in changed.values()), name

    # No translation during static table initialization. These complete source
    # tables, including engine values and indices, must remain byte-for-byte text.
    arrays_checked = 0
    appended_tables = 0
    for path in original.rglob('*'):
        if path.suffix not in ('.cpp','.h') or 'vendor' in path.parts:
            continue
        text = path.read_text(encoding='utf-8-sig')
        clean = masked(text)
        for m in re.finditer(r'(?:const\s+)?(?:std::vector<[^;\n]+?>|Option<[^>]+>)\s+\w+\s*(?:\[\])?\s*(?:=\s*)?\{',clean):
            if clean[:m.start()].count('{') != clean[:m.start()].count('}'):
                continue
            depth,end = 1,m.end()
            while depth:
                depth += (clean[end]=='{')-(clean[end]=='}')
                end += 1
            chunk = text[m.start():end]
            generated=(src/path.relative_to(original)).read_text(encoding='utf-8-sig')
            if path.name=='hotkeys.h' and 'HOTKEY_AVAILABLE_FUNCS' in chunk:
                # Authorized append-only rope action IDs. Preserve the entire
                # old table prefix, including captions, values and row order.
                from integrate_rope_gun import ACTIONS
                additions='\n'.join(f'\t{{ "{en}", HKEY_ROPE_{name.upper()} }},' for name,en,_ in ACTIONS)+'\n'
                from integrate_time_stop import ACTIONS as TIME_STOP_ACTIONS
                additions+='\n'.join(f'\t{{ "{en}", HKEY_TIME_STOP_{name.upper()} }},' for name,en,_ in TIME_STOP_ACTIONS)+'\n'
                assert chunk[:-1]+additions+'}' in generated, 'Hotkey rows reordered or changed'
                appended_tables += 1
            else:
                assert chunk in generated, ('Static table changed',path.name,chunk[:90])
                arrays_checked += 1

    # Test source is the production loader, with only the two game-dependent
    # includes replaced by path/log stubs. No alternate parser is tested.
    out = ROOT/'build/tests'
    out.mkdir(parents=True,exist_ok=True)
    code = (src/'io/translation.cpp').read_text(encoding='utf-8')
    code = code.replace('#include "translation.h"', '#include "../source/EnhancedNativeTrainer/src/io/translation.h"')
    code = code.replace('#include "../utils.h"', 'std::string GetCurrentModulePath();')
    code = code.replace('#include "../debug/debuglog.h"', 'void write_text_to_log_file(const std::string&);')
    (out/'translation_under_test.cpp').write_text(code,encoding='utf-8',newline='\n')
    pairs = ',\n'.join('{u8'+json.dumps(k,ensure_ascii=True)+',u8'+json.dumps(v,ensure_ascii=True)+'}' for k,v in ini.items())
    (out/'expected.inc').write_text(pairs,encoding='ascii',newline='\n')
    result = dict(status='passed', ini_keys=len(ini), revised_existing_keys=125,
                  reviewed_contexts=1536, integrated_contexts=sum('key' in x for x in ledger['contexts']),
                  preserved_identifier_contexts=sum(x['mode']=='preserve_identifier' for x in ledger['contexts']),
                  inactive_legacy_caption_contexts=sum(x['mode']=='inactive_legacy_caption' for x in ledger['contexts']),
                  unchanged_static_tables=arrays_checked,
                  append_only_extended_tables=appended_tables,
                  header_rendering=dict(title_font=0, page_font=4, check='native_font_selection', in_game_glyphs_verified=False),
                  inherited_token_mismatches=inherited_token_mismatches,
                  in_game_validation='not_run')
    (ROOT/'build/static-validation.json').write_text(json.dumps(result,indent=2)+'\n',encoding='utf-8')
    print(json.dumps(result))


if __name__ == '__main__':
    main()
