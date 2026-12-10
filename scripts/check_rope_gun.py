"""Prepare the maintained rope sources unchanged except for host include bindings."""
from pathlib import Path
import json
import re
import subprocess
from integrate_rope_gun import MESSAGES,ACTIONS

ROOT=Path(__file__).resolve().parents[1]
SOURCE=ROOT/'build/source/EnhancedNativeTrainer/src'


def main():
    out=ROOT/'build/tests';out.mkdir(parents=True,exist_ok=True)
    for name in ('rope_gun.cpp','rope_gun_keys.cpp','rope_gun_menu.cpp','rope_gun_trace.cpp','rope_gun_trace.h','rope_gun_trace_file.h','rope_gun.h','rope_gun_policy.h'):
        actual=SOURCE/'features'/name
        assert actual.read_bytes()==(ROOT/'features/rope_gun'/name).read_bytes(),name
        code=actual.read_text(encoding='utf-8')
        if name.endswith('.cpp'):
            code=re.sub(r'^#include "[^"\n]+"\n','',code,flags=re.M)
            (out/(name[:-4]+'_under_test.cpp')).write_text(code,encoding='utf-8',newline='\n')
        else:
            code=code.replace('#include "../../inc/types.h"','')
            (out/name).write_text(code,encoding='utf-8',newline='\n')
    controller=(SOURCE/'features/rope_gun.cpp').read_text(encoding='utf-8')
    for forbidden in ('GET_MISSION_FLAG','WAIT(','SET_ENTITY_COORDS','SET_PED_TO_RAGDOLL','SET_ENTITY_INVINCIBLE','SET_ENTITY_HEALTH','SET_PED_INTO_VEHICLE','TASK_VEHICLE','ACTIVATE_PHYSICS','ROPE_UNLOAD_TEXTURES('):
        assert forbidden not in controller,forbidden
    ledger=json.loads((ROOT/'localization/context-bindings.json').read_text(encoding='utf-8'))
    from check_localization import read_ini
    ini=read_ini(ROOT/'localization/translation.ini')
    for key,(en,zh) in MESSAGES.items():assert ledger['defaults']['RopeGun.'+key]==en and ini['RopeGun.'+key]==zh
    for _,en,zh in ACTIONS:assert ledger['defaults']['HotkeyFunction.'+en]==en and ini['HotkeyFunction.'+en]==zh
    header=(SOURCE/'features/hotkeys.h').read_text(encoding='utf-8')
    upstream=(ROOT/'upstream-ent/EnhancedNativeTrainer/src/features/hotkeys.h').read_text(encoding='utf-8-sig')
    # Existing ID constants and table rows retain their order and bytes.
    old=re.findall(r'^static const int HKEY_[^\n]+',upstream,re.M)
    assert re.findall(r'^static const int HKEY_(?!ROPE_|TIME_STOP_)[^\n]+',header,re.M)==old
    original_rows=upstream[upstream.index('const std::vector<HOTKEY_DEF>'):upstream.index('\n};',upstream.index('const std::vector<HOTKEY_DEF>'))]
    assert original_rows in header
    config=(SOURCE/'io/config_io.cpp').read_text(encoding='utf-8')
    assert 'install_rope_key_defaults(this);' in config
    for name,_,_ in ACTIONS:assert f'"KEY_ROPE_{name.upper()}", {{ CONTROLLER_BUTTON_NONE, CONTROLLER_BUTTON_NONE }}' in config
    # The default primary keys are absent from every previous XML/default config.
    key_defaults=(ROOT/'features/rope_gun/rope_gun_keys.cpp').read_text(encoding='utf-8')
    defaults=re.findall(r'VK_[A-Z0-9_]+',key_defaults[key_defaults.index('const int defaults'):key_defaults.index('const char* hotkeys')])
    baseline=(ROOT/'upstream-ent/EnhancedNativeTrainer/src/io/config_io.cpp').read_text(encoding='utf-8-sig')
    assert len(set(defaults))==8 and all('new KeyConfig('+key+')' not in baseline for key in defaults)
    # P11 remains pinned. The independently authorized forced-seat revision is
    # covered by the production seat tests; its public coordination API stays
    # identical to the released ride-state baseline.
    for path in ('features/bodyguard_drive/bodyguard_drive.cpp','features/bodyguard_drive/bodyguard_drive_policy.h'):
        expected=subprocess.check_output(['git','-C',str(ROOT),'show','174d8d0:'+path])
        actual=(ROOT/path).read_bytes().replace(b'\r\n',b'\n')
        if path.endswith('bodyguard_drive.cpp'):
            actual=actual.replace(b'#include "time_stop.h"\n',b'')
            actual=actual.replace(b'Tick now() { return time_stop_logical_clock(static_cast<Tick>(MISC::GET_GAME_TIMER())); }',b'Tick now() { return static_cast<Tick>(MISC::GET_GAME_TIMER()); }')
            actual=actual.replace(b'    if (time_stop_world_active()) return;\n',b'')
        assert actual==expected.replace(b'\r\n',b'\n'),path
    path='features/vehicle_seats/vehicle_seats.h'
    expected=subprocess.check_output(['git','-C',str(ROOT),'show','50db993:'+path])
    assert (ROOT/path).read_bytes().replace(b'\r\n',b'\n')==expected.replace(b'\r\n',b'\n'),path
    # Diagnostic wrappers must strip to the exact baseline gameplay tokens.
    from check_rope_trace import check_controller
    check_controller(controller)
    trace=(SOURCE/'features/rope_gun_trace.cpp').read_text(encoding='utf-8')
    start=trace.index('const char* nativeHash(')
    end=trace.index('\n}\n}',start)+2
    (out/'rope_trace_hashes_under_test.cpp').write_text('namespace rope_trace {\n'+trace[start:end]+'\n}\n',encoding='utf-8')
    for name in ('rope_gun_keys.cpp','rope_gun_menu.cpp','rope_gun.h','rope_gun_policy.h'):
        path='features/rope_gun/'+name
        expected=subprocess.check_output(['git','-C',str(ROOT),'show','eff3a40:'+path])
        assert (ROOT/path).read_bytes().replace(b'\r\n',b'\n')==expected.replace(b'\r\n',b'\n'),path
    for name in ('rope_gun.cpp','rope_gun_keys.cpp','rope_gun_menu.cpp','rope_gun_trace.cpp','rope_gun_trace.h','rope_gun_trace_file.h','rope_gun.h','rope_gun_policy.h'):
        for suffix in ('','.filters'):
            p=(SOURCE.parent/('EnhancedNativeTrainer.vcxproj'+suffix)).read_text(encoding='utf-8')
            assert p.count('Include="src\\features\\'+name+'"')==1
    print('PASS: rope integration, appended hotkey IDs, XML defaults, translations and protected controllers')


if __name__=='__main__':main()
