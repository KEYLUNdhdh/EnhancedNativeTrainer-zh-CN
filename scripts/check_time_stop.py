"""Verify time-stop integration and the source-only memory-access boundary."""
from pathlib import Path
import json,re
from integrate_time_stop import FILES,MESSAGES,ACTIONS
from check_localization import read_ini
ROOT=Path(__file__).resolve().parents[1]
SRC=ROOT/'build/source/EnhancedNativeTrainer/src'

def main():
    ledger=json.loads((ROOT/'localization/context-bindings.json').read_text(encoding='utf-8'))
    ini=read_ini(ROOT/'localization/translation.ini')
    for name in FILES:
        raw=(ROOT/'features/time_stop'/name).read_bytes()
        assert (SRC/'features'/name).read_bytes()==raw,name
        text=raw.decode('utf-8')
        for forbidden in ('WriteProcessMemory','VirtualProtect','mem::Write','memcpy(reinterpret_cast','GetProcAddress','s_createGuid','PAGE_EXECUTE_READWRITE'):
            assert forbidden not in text,(name,forbidden)
        for suffix in ('','.filters'):
            project=(SRC.parent/('EnhancedNativeTrainer.vcxproj'+suffix)).read_text(encoding='utf-8')
            assert project.count('Include="src\\features\\'+name+'"')==1,name
    for key,(en,zh) in MESSAGES.items():
        assert ledger['defaults']['TimeStop.'+key]==en and ini['TimeStop.'+key]==zh,key
    hotkeys=(SRC/'features/hotkeys.h').read_text(encoding='utf-8')
    for i,(name,en,zh) in enumerate(ACTIONS):
        assert f'HKEY_TIME_STOP_{name.upper()} = {174+i}' in hotkeys
        assert ledger['defaults']['HotkeyFunction.'+en]==en and ini['HotkeyFunction.'+en]==zh
    runtime=(SRC/'features/time_stop.cpp').read_text(encoding='utf-8')
    assert 'const int defaults[]={VK_KEY_J,VK_KEY_G,VK_NOTHING};' in runtime
    assert 'worldGetAllPeds,worldGetAllVehicles,worldGetAllObjects' in runtime
    assert '6000.0f,&at,&own,TRUE' in runtime and 'id.playerOwned=true' in runtime
    assert 'status==2&&!rayCancelled' in runtime
    assert 'rayEpoch!=actionEpoch' in runtime
    # Ray outputs may only affect gameplay after terminal status 2.
    assert 'if(status==0||status==2){ray=0;if(status==2&&!rayCancelled)' in runtime
    memory=(SRC/'features/time_stop_memory.cpp').read_text(encoding='utf-8')
    assert 'ReadProcessMemory' in memory and 'getScriptHandleBaseAddress' in memory
    assert 'if(!IsEnhanced()){statusReason="not-enhanced";return false;}' in memory and 'GetFileVersionInfoW' in memory
    assert 'ENTITY::FREEZE_ENTITY_POSITION(probeEntity,TRUE)' in memory
    assert 'ENTITY::FREEZE_ENTITY_POSITION(probeEntity,FALSE)' in memory
    assert 'if(frame==issuedFrame)return status;' in memory
    assert 'stage==Stage::FreezeWait' in memory and 'void FrozenReader::retry()' in memory
    assert 'if(status!=Probe::Ready)return false;' in memory
    out=ROOT/'build/tests/time-stop';out.mkdir(parents=True,exist_ok=True)
    header=(SRC/'features/time_stop_memory.h').read_text(encoding='utf-8').replace('#include "../../inc/types.h"','')
    (out/'time_stop_memory.h').write_text(header,encoding='utf-8',newline='\n')
    for name in ('time_stop_controller.h','time_stop_layout.h'):(out/name).write_bytes((SRC/'features'/name).read_bytes())
    for include in ('../../inc/main.h','../../inc/natives.h','../utils.h'):
        memory=memory.replace('#include "'+include+'"','')
    (out/'time_stop_memory_under_test.cpp').write_text(memory,encoding='utf-8',newline='\n')
    script=(SRC/'features/script.cpp').read_text(encoding='utf-8')
    assert script.index('update_vehicle_teleport_gun();')<script.index('update_time_stop();')<script.index('maintain_vehicle_seat_change();')
    assert 'if (!time_stop_world_active()) maintain_bodyguards();' in script
    for marker in ('reset_time_stop();','clear_time_stop("script-tidy-up");','clear_time_stop("script-main-ended");','load_time_stop_settings(&settings);','add_time_stop_settings(&settings);'):
        assert script.count(marker)==1,marker
    time=(SRC/'features/time.cpp').read_text(encoding='utf-8')
    assert 'if (time_stop_world_active()) { BUILTIN::SETTIMERA(0); return; }' in time
    assert 'void restore_time_stop_clock()' in time
    p11=(SRC/'features/bodyguard_drive.cpp').read_text(encoding='utf-8')
    assert 'return time_stop_logical_clock(static_cast<Tick>(MISC::GET_GAME_TIMER()));' in p11
    assert 'if (time_stop_world_active()) return;' in p11
    assert 'featureRopeGun=false;' in (ROOT/'features/rope_gun/rope_gun.cpp').read_text(encoding='utf-8')
    result={'status':'passed','source_files':len(FILES),'translation_keys':len(MESSAGES),'hotkey_ids':[174,175,176],
            'direct_game_memory_writes':False,'default_toggle_key':'J','game_validation':'not_run'}
    (ROOT/'build/time-stop-integration.json').write_text(json.dumps(result,indent=2)+'\n',encoding='utf-8')
    print(json.dumps(result))

if __name__=='__main__':main()
