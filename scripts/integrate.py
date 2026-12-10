"""Apply the frozen review and maintained ENT fixes without touching a game.

Static data stays English: only display consumers are translated. In particular,
resource IDs, keyboard GXT keys, comparisons and persisted identifiers stay intact.
The generated binding ledger accounts for every reviewed source context.
"""
from pathlib import Path
import argparse
import collections
import json
import re
import subprocess
from integrate_bodyguard_drive import apply as apply_bodyguard_drive, write_project_files
from integrate_vehicle_seats import apply as apply_vehicle_seats
from integrate_vehicle_teleport_gun import apply as apply_vehicle_teleport_gun
from integrate_rope_gun import apply as apply_rope_gun
from integrate_time_stop import apply as apply_time_stop

ROOT = Path(__file__).resolve().parents[1]
PIN = 'd1356bcbb96c61ea39e775bd286e51c8adb01ae2'
TOKEN = re.compile(r'"(?:\\.|[^"\\])*"|\'(?:\\.|[^\'\\])*\'|//[^\n]*|/\*[\s\S]*?\*/')
STRING = re.compile(r'"(?:\\.|[^"\\])*"')


def decode(s):
    return re.sub(r'\\([nrt"\\])', lambda m: {'n':'\n','r':'\r','t':'\t','"':'"','\\':'\\'}[m[1]], s)


def cpp(s):
    return json.dumps(s, ensure_ascii=True)


def masked(s):
    return TOKEN.sub(lambda m: re.sub(r'[^\n]', ' ', m[0]), s)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--upstream', type=Path, default=ROOT / 'upstream-ent')
    parser.add_argument('--output', type=Path, default=ROOT / 'build/source')
    args = parser.parse_args()
    head = subprocess.check_output(['git', '-C', str(args.upstream), 'rev-parse', 'HEAD'], text=True).strip()
    if head != PIN:
        raise SystemExit('Upstream HEAD must be ' + PIN)
    subprocess.run(['git', '-C', str(args.upstream), 'diff', '--exit-code', 'HEAD'], check=True, stdout=subprocess.DEVNULL)
    if args.upstream.resolve() == args.output.resolve():
        raise SystemExit('Use a separate output directory.')
    source = args.upstream / 'EnhancedNativeTrainer/src'
    target = args.output / 'EnhancedNativeTrainer/src'
    if not (args.output / 'EnhancedNativeTrainer/EnhancedNativeTrainer.vcxproj').is_file():
        raise SystemExit('Prepare the isolated pinned checkout first; see build.ps1.')
    cat = json.loads((ROOT / 'review-data/context-catalogue.json').read_text(encoding='utf-8'))
    if cat['source_commit'] != PIN:
        raise SystemExit('Review source does not match the pinned source.')
    raw = cat['raw_ui_contexts']
    files = {p.relative_to(source).as_posix(): p.read_text(encoding='utf-8-sig')
             for p in source.rglob('*') if p.suffix in ('.h', '.cpp')}
    changes = collections.defaultdict(list)
    translations = {x['key']: x['proposed_chinese'] for x in cat['existing_keys']}
    defaults = {x['key']: x['english'] for x in cat['existing_keys']}
    bindings = []
    lists = {}
    ranges = collections.defaultdict(list)
    uses = collections.defaultdict(list)
    occurrences = collections.Counter()

    def add(key, english, chinese):
        if key in translations and (translations[key] != chinese or defaults[key] != english):
            raise ValueError('Conflicting contextual translation: ' + key)
        translations[key], defaults[key] = chinese, english

    # Locate caption-only vectors and Option<T> tables. The *values* vector remains
    # untouched. Runtime/local vectors are translated at their literal sites.
    for fn, text in files.items():
        if fn not in {x['file'] for x in raw}:
            continue
        clean = masked(text)
        for m in re.finditer(r'(?:const\s+)?(?:std::vector<std::string>|Option<[^>]+>)\s+(\w+)\s*(?:\[\])?\s*(?:=\s*)?\{', clean):
            start = m.end()-1
            # Brace depth zero is a file-scope declaration, not a local list.
            if clean[:m.start()].count('{') != clean[:m.start()].count('}'):
                continue
            depth, end = 1, start+1
            while depth:
                depth += (clean[end] == '{') - (clean[end] == '}')
                end += 1
            lo, hi = text.count('\n', 0, start)+1, text.count('\n', 0, end)+1
            entries = [x for x in raw if x['file'] == fn and lo <= x['line'] <= hi]
            if not entries:
                continue
            name = m[1]
            if 'Option<' in m[0]:
                derived = re.findall(r'(\w+)\s*=\s*captionsOf\(' + name + r'\)', text)
                if len(derived) != 1:
                    raise ValueError('Ambiguous caption vector for ' + name)
                name = derived[0]
            scope = 'Options.' + name
            lists[name] = scope
            ranges[fn].append((lo, hi, scope))

    for entry in raw:
        fn, line, english, chinese = (entry[k] for k in ('file','line','english','chinese'))
        text = files[fn]
        lines = text.splitlines(keepends=True)
        original_line = lines[line-1]
        code_line = TOKEN.sub(lambda m: '' if m[0].startswith(('//','/*')) else m[0], original_line).strip()
        if entry['source_context'] != code_line:
            raise ValueError('Source context drift: ' + entry['context_id'])
        result = dict(context_id=entry['context_id'], file=fn, line=line, english=english, chinese=chinese)
        key = None
        reason = None
        occurrence = occurrences[fn, line, english]
        occurrences[fn, line, english] += 1
        scope = next((s for lo, hi, s in ranges[fn] if lo <= line <= hi), None)
        if occurrence:
            if fn != 'features/world.cpp' or not 432 <= line <= 449:
                raise ValueError('Review repeated literal: ' + entry['context_id'])
            reason = 'Second field is the engine cloud ID; first field is the translated caption'
        elif scope in ('Options.CAPTIONS_TINT', 'Options.CAPTIONS_TINT_MK2'):
            reason = 'Unused legacy tint caption table; active tint menu reads localized game GXT labels'
            result['mode'] = 'inactive_legacy_caption'
        elif scope:
            key = scope + '.' + english
            result['mode'] = 'caption_list_at_display'
        elif fn == 'features/interior_customization.cpp':
            key = 'InteriorCustomizationMenu.' + english
            result['mode'] = 'existing_interior_display_lookup'
            # The constants also identify teleport destinations. Their identity must
            # survive translation; the teleport display has its own scoped lookup.
            if 'const char* const ' in original_line:
                add('TeleportLocation.' + english, english, chinese)
        elif fn == 'features/teleportation.cpp' and line in (315,316,317,318):
            key = 'TeleportLocation.' + english
            result['mode'] = 'teleport_display_lookup'
        elif fn in ('features/paintmenu.cpp','features/vehmod_interiorcols.cpp') and re.match(r'\s*\{\d+,', original_line):
            key = 'PaintColor.' + english
            result['mode'] = 'paint_display_lookup'
        elif fn == 'features/hotkeys.h':
            key = 'HotkeyFunction.' + english
            result['mode'] = 'hotkey_display_lookup'
        elif fn == 'ui_support/entcolor.cpp':
            key = 'MenuColor.' + english
            result['mode'] = 'menu_color_display_lookup'
        elif fn == 'features/vehmodmenu.cpp' and line == 33:
            key = 'PlateStyle.' + english
            result['mode'] = 'plate_display_lookup'
        elif fn == 'features/paintmenu.cpp' and line in (35,36):
            key = 'PaintType.' + english
            result['mode'] = 'paint_type_display_lookup'
        elif fn == 'features/vehicles.cpp' and line in (5096,5097):
            key = 'VehicleVariant.' + english
            result['mode'] = 'variant_display_lookup'
        elif fn == 'features/vehicles.h' and 253 <= line <= 283:
            key = ('XenonColor.' if line <= 268 else 'NeonColor.') + english
            result['mode'] = 'light_color_display_lookup'
        elif 'show_keyboard(' in original_line:
            reason = 'GXT keyboard title identifier; visible prompt already uses set_curr_message/tr'
        elif ('IS_VEHICLE_IN_GARAGE_AREA(' in original_line or 'LOAD_CLOUD_HAT(' in original_line
              or 'lastClouds =' in original_line or 'PathCombineW(' in original_line
              or 'folder_path =' in original_line):
            reason = 'Game resource or persistent path identifier, not display text'
        elif english == 'Random' and any(x in original_line for x in (' == ', ' != ')):
            reason = 'Accepted input command; preserve the English command grammar'
        elif english == 'Custom Weapon' and any(x in original_line for x in (' == ', ' != ')):
            reason = 'Comparison with original caption data; translation is at the display consumer'
        elif '.compare(' in original_line:
            reason = 'Comparison with a game-provided label; preserve the matching condition'
        else:
            key = 'MenuText.' + entry['context_id']
            matches = [m for m in STRING.finditer(original_line) if decode(m[0][1:-1]).strip() == english]
            if not matches:
                raise ValueError('Literal not found: ' + entry['context_id'])
            # Some cloud rows have the same string as caption and engine ID.
            # The first literal is the caption; never rewrite the second ID.
            m = matches[0]
            literal = decode(m[0][1:-1])
            chinese = literal[:len(literal)-len(literal.lstrip())] + chinese + literal[len(literal.rstrip()):]
            english = literal
            replacement = 'tr(' + cpp(key) + ', ' + m[0] + ')'
            if 'ADD_TEXT_COMPONENT_SUBSTRING_KEYBOARD_DISPLAY(' in original_line:
                replacement = '(' + replacement + ').c_str()'
            offset = sum(map(len, lines[:line-1]))
            changes[fn].append((offset+m.start(), offset+m.end(), replacement))
            result['mode'] = 'direct_tr'
        if key:
            add(key, english, chinese)
            result['key'] = key
            result['runtime_default'] = english
            result['runtime_chinese'] = chinese
        else:
            result.setdefault('mode', 'preserve_identifier')
            result['reason'] = reason
        bindings.append(result)

    # Translate only consumers which display caption lists, not their definitions,
    # .size() checks, comparisons, engine arguments or settings values.
    for fn, text in files.items():
        if '/vendor/' in '/' + fn or fn.startswith('vendor/'):
            continue
        for line in text.splitlines(keepends=True):
            if line.lstrip().startswith('//'):
                continue
            for name, scope in lists.items():
                if not re.search(r'\b' + name + r'\b', line):
                    continue
                if ('std::vector' in line or 'captionsOf(' in line or
                    re.search(r'\b' + name + r'\s*\.size\(', line) or
                    ' == ' in line or ' != ' in line):
                    continue
                if not any(x in line for x in ('SelectFromListMenuItem(', '->caption',
                                              'draw_generic_menu', 'set_status_text(',
                                              'return ', 'for(auto a :', 'for (auto a :')):
                    # A few old arrays named CAPTIONS are also used for hashing a
                    # weapon or storing a name. Those consumers must stay English.
                    continue
                if 'SelectFromListMenuItem(' in line:
                    # Passing by value selects the owning constructor.
                    new = re.sub(r'&\s*\b' + name + r'\b', 'tr_captions(' + cpp(scope) + ', ' + name + ')', line)
                elif re.search(r'\b' + name + r'(?:\[|\.at\()', line):
                    # Individual display reads do not allocate/copy the whole list.
                    pattern = r'\b' + name + r'(?:\[[^\]\n]+\]|\.at\([^()\n]+\))'
                    new = re.sub(pattern, lambda m:'tr_caption(' + cpp(scope) + ', ' + m[0] + ')', line)
                elif 'for(' in line or 'for (' in line or ' = ' in line:
                    new = re.sub(r'\b' + name + r'\b', 'tr_captions(' + cpp(scope) + ', ' + name + ')', line)
                else:
                    raise ValueError('Review caption use: ' + fn + ': ' + line.strip())
                if new != line:
                    # Record the complete original line for an exact later replacement.
                    uses[fn].append((line, new))

    for fn, edits in changes.items():
        text = files[fn]
        end = len(text)
        for a,b,new in sorted(edits, reverse=True):
            if b > end:
                raise ValueError(f'Overlapping edit in {fn}: {text[a:b]} -> {new}')
            text = text[:a] + new + text[b:]
            end = a
        files[fn] = text
    for fn, edits in uses.items():
        for (old, new), count in collections.Counter(edits).items():
            if files[fn].count(old) != count:
                raise ValueError('Non-unique caption consumer in ' + fn + ': ' + old)
            files[fn] = files[fn].replace(old,new)

    def replace(fn, old, new, count=1):
        if files[fn].count(old) != count:
            raise ValueError(f'Expected {count} match(es) in {fn}: {old}')
        files[fn] = files[fn].replace(old,new)

    replace('features/misc.cpp', 'captions.push_back(var.caption);', 'captions.push_back(tr_caption("HotkeyFunction", var.caption));')
    for fn in ('features/misc.cpp','features/paintmenu.cpp'):
        text = files[fn]
        text = re.sub(r'ENTColor::cols(?:Comp)?Captions\[[^\]]+\]', lambda m:'tr_caption("MenuColor", '+m[0]+')', text)
        for name in ('colsCaptions','colsCompCaptions'):
            text = text.replace('for(auto a : ENTColor::'+name+')', 'for(auto a : tr_captions("MenuColor", ENTColor::'+name+'))')
        files[fn] = text
    replace('features/paintmenu.cpp','item->caption = paints.at(a).name;', 'item->caption = tr_caption("PaintColor", paints.at(a).name);')
    replace('features/vehmod_interiorcols.cpp','item->caption = b.name;', 'item->caption = tr_caption("PaintColor", b.name);', 2)
    replace('features/vehmodmenu.cpp','return PLATE_NAMES[index];','return tr_caption("PlateStyle", PLATE_NAMES[index]);')
    for name in ('MENU_PAINT_INDEX_TYPE','MENU_CUSTOM_PAINT_TYPE'):
        replace('features/paintmenu.cpp','->caption = '+name+';', '->caption = tr_caption("PaintType", '+name+');')
    replace('features/vehicles.cpp','return caption + " (" + label + ")";', 'return caption + " (" + tr_caption("VehicleVariant", label) + ")";')
    replace('features/xenonColourMenu.cpp','item->caption = XENON_COLOURS[i].colorString;', 'item->caption = tr_caption("XenonColor", XENON_COLOURS[i].colorString);')
    replace('features/neonlightsmenu.cpp','item->caption = NEON_COLORS[i].colorString;', 'item->caption = tr_caption("NeonColor", NEON_COLORS[i].colorString);')
    replace('features/anims.cpp', '\tchar* caption;', '\tstd::string caption;')
    replace('features/vehmodmenu.cpp', 'const char* getLocalisedModCategory(int modType)', 'std::string getLocalisedModCategory(int modType)')
    replace('features/vehmodmenu.cpp', 'std::pair<int, const char*>(i, getLocalisedModCategory(i))', 'std::pair<int, std::string>(i, getLocalisedModCategory(i))')
    replace('features/teleportation.cpp','item->caption = VOV_LOCATIONS[categoryIndex][i].text;', 'item->caption = tr_caption("TeleportLocation", VOV_LOCATIONS[categoryIndex][i].text);')
    # Consider the empty driver seat (-1) before passenger seats (0 and up).
    replace('features/bodyguards.cpp',
            'for (int i = 0; i < VEHICLE::GET_VEHICLE_MAX_NUMBER_OF_PASSENGERS(veh); i++) {\n\t\t\t\t\tif (VEHICLE::IS_VEHICLE_SEAT_FREE(veh, i, FALSE)) {',
            'for (int i = -1; i < VEHICLE::GET_VEHICLE_MAX_NUMBER_OF_PASSENGERS(veh); i++) {\n\t\t\t\t\tif (VEHICLE::IS_VEHICLE_SEAT_FREE(veh, i, FALSE)) {')
    # Localized titles use the body font; pagination keeps its original font.
    replace('ui_support/menu_functions.h',
            '// text upper part\n\tHUD::SET_TEXT_FONT(fontHeader);',
            '// text upper part\n\tHUD::SET_TEXT_FONT(fontItem);')
    # Month/week strings must own the translated bytes until the HUD call finishes.
    for name in ('month_to_show_char','week_to_show_char'):
        replace('features/time.cpp','char* '+name+' = "0";', 'std::string '+name+' = "0";')
        replace('features/time.cpp','KEYBOARD_DISPLAY('+name+');','KEYBOARD_DISPLAY('+name+'.c_str());')

    # Explicit source overlays contain the portable translation helpers/parser fix.
    for name in ('translation.h','translation.cpp'):
        files['io/'+name] = (ROOT / 'localization/runtime' / name).read_text(encoding='utf-8')
    apply_bodyguard_drive(files, replace, add)
    apply_vehicle_seats(files, replace, add)
    apply_vehicle_teleport_gun(files, replace, add)
    apply_rope_gun(files, replace, add)
    apply_time_stop(files, replace, add)
    # Release must honor the upstream debug switch before opening/flushing logs.
    replace('debug/debuglog.cpp',
            '\t//if(!DEBUG_LOG_ENABLED){\n\t//\treturn;\n\t//}',
            '\tif(!DEBUG_LOG_ENABLED){\n\t\treturn;\n\t}')
    write_project_files(args.upstream, args.output)
    changed_files = []
    for fn,text in files.items():
        original = (source/fn).read_text(encoding='utf-8-sig') if (source/fn).is_file() else None
        if text == original:
            # This directory is generated. Restore files changed by an earlier
            # generator run if their current recipe now leaves them unchanged.
            if (target/fn).read_bytes() != (source/fn).read_bytes():
                (target/fn).write_bytes((source/fn).read_bytes())
            continue
        # Targeting has no localized UI; ostringstream::str() is not tr().
        if fn not in ('io/translation.h','io/translation.cpp','features/vehicle_teleport_targeting.cpp',
                      'features/rope_gun_trace.cpp','features/rope_gun_trace.h','features/rope_gun_trace_file.h',
                      'features/time_stop_controller.h','features/time_stop_controller.cpp','features/time_stop_memory.h','features/time_stop_memory.cpp','features/time_stop_layout.h') and ('tr(' in text or 'tr_caption' in text):
            # Most files already include this transitively, but a direct dependency
            # is clearer and avoids include-order accidents in standalone headers.
            if fn != 'io/translation.h' and 'translation.h"' not in text:
                text = '#include "../io/translation.h"\n' + text
        text = '\n'.join(line.rstrip(' \t') if 'tr("MenuText.' in line else line for line in text.split('\n'))
        (target/fn).parent.mkdir(parents=True, exist_ok=True)
        content = text.encode('utf-8')
        if not (target/fn).is_file() or (target/fn).read_bytes() != content:
            (target/fn).write_bytes(content)
        changed_files.append(fn)

    ini = ['; ENT 58.0 zh-CN menu patch. UTF-8; preserve spaces after =.',
           '; Generated from the frozen review; missing/empty values fall back to English.', '']
    section = None
    for key,value in sorted(translations.items()):
        if any(c in key for c in '\r\n=') or any(c in value for c in '\r\n'):
            raise ValueError('Not an INI line: ' + key)
        group = key.split('.')[0]
        if group != section:
            ini.extend(['', '; ===== '+group+' ====='])
            section = group
        ini.append(key+'='+value)
    (ROOT/'localization/translation.ini').write_text('\n'.join(ini)+'\n', encoding='utf-8', newline='\n')
    ledger = dict(source_commit=PIN, existing_keys=len(cat['existing_keys']),
                  revised_existing_keys=sum(x['current_chinese']!=x['proposed_chinese'] for x in cat['existing_keys']),
                  total_keys=len(translations), modes=dict(collections.Counter(x['mode'] for x in bindings)),
                  changed_source_files=changed_files,
                  caption_scopes={k:v for k,v in lists.items() if k not in ('CAPTIONS_TINT','CAPTIONS_TINT_MK2')},
                  display_consumers={fn:[new.strip() for old,new in edits] for fn,edits in uses.items()},
                  contexts=bindings, defaults=defaults)
    (ROOT/'localization/context-bindings.json').write_text(json.dumps(ledger, ensure_ascii=False, indent=2)+'\n', encoding='utf-8',newline='\n')
    print(json.dumps({k:v for k,v in ledger.items() if k in ('total_keys','modes','revised_existing_keys')},ensure_ascii=True))


if __name__ == '__main__':
    main()
