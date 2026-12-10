"""Check integration seams and prepare tests of the production driving module."""
from pathlib import Path
import hashlib
import json
import re

ROOT = Path(__file__).resolve().parents[1]
SOURCE = ROOT/'build/source/EnhancedNativeTrainer/src'


def main():
    code = (SOURCE/'features/bodyguard_drive.cpp').read_text(encoding='utf-8')
    for name in ('bodyguard_drive.cpp','bodyguard_drive.h','bodyguard_drive_policy.h'):
        assert (SOURCE/'features'/name).read_bytes()==(ROOT/'features/bodyguard_drive'/name).read_bytes(), 'Regenerate changed overlay: '+name
    policy = (SOURCE/'features/bodyguard_drive_policy.h').read_text(encoding='utf-8')
    guards = (SOURCE/'features/bodyguards.cpp').read_text(encoding='utf-8')
    legacy = (SOURCE/'features/drive_to_marker.cpp').read_text(encoding='utf-8')
    teleport = (SOURCE/'features/teleportation.cpp').read_text(encoding='utf-8')
    bindings = json.loads((ROOT/'localization/context-bindings.json').read_text(encoding='utf-8'))
    from integrate_bodyguard_drive import MESSAGES
    from check_localization import read_ini
    ini = read_ini(ROOT/'localization/translation.ini')
    defaults = dict(re.findall(r'tr\("(BodyguardDrive\.[^"]+)", "([^"]*)"\)',code+legacy))
    assert set(defaults) == {'BodyguardDrive.'+k for k in MESSAGES}
    for key, english in defaults.items():
        assert bindings['defaults'][key] == english
        assert ini[key] == MESSAGES[key.split('.')[1]][1]
    assert guards.count('menuItems.push_back(make_bodyguard_drive_menu_item());') == 1
    assert 'return true; // never fall through' in code
    assert 'get_button_state(' not in code, 'Do not consume keyboard release events in periodic maintenance'
    assert 'for (int i = -1; i < VEHICLE::GET_VEHICLE_MAX_NUMBER_OF_PASSENGERS(veh); i++)' in guards
    assert re.search(r'IS_VEHICLE_SEAT_FREE\(veh, i, FALSE\)[\s\S]{0,250}break;',guards)
    assert 'maintain_bodyguards(){\n\tmaintain_bodyguard_drive();' in guards
    for reason in ('dismiss-all','script-reset','stop-following'):
        assert f'cancel_bodyguard_drive("{reason}")' in guards
    assert guards.count('bodyguard_drive_before_dismiss(') == 1
    assert guards.count('bodyguard_drive_owns_vehicle(B_VEHICLE[') == 6
    escort = guards[guards.index('\t\t// follow in vehicle\n'):guards.index('} // end of void maintain_bodyguards()')]
    assert len(re.findall(r'bodyguard_drive_owns_vehicle\(B_VEHICLE\[([mg])\]\) \|\| B_VEHICLE\[\1\] == veh',escort))==6, 'Never escort the player using the player car itself after stop'
    assert 'bodyguard_drive_conflicts(driver_to_marker_pilot, curr_veh)' in teleport
    assert legacy.index('bodyguard_drive_conflicts(requestedDriver') < legacy.index('curr_veh = PED::')
    assert legacy.index('ChauffeurStartReservation reservation') < legacy.index('WAIT(')
    for forbidden in ('CREATE_PED(', 'SET_PED_INTO_VEHICLE(', 'SET_ENTITY_COORDS(', 'SET_NEW_WAYPOINT(',
                      'SET_WAYPOINT_OFF(', 'REMOVE_ALL_PED_WEAPONS(', 'GIVE_WEAPON_TO_PED(',
                      'TASK_COMBAT_PED(', 'TASK_VEHICLE_CHASE(', 'SET_VEHICLE_MAX_SPEED('):
        assert forbidden not in code, forbidden
    assert '0x21D33957' in policy and '0xF09B15B3' in policy and '0x158BB33F920D360C' not in code
    for name in ('bodyguard_drive.cpp','bodyguard_drive.h','bodyguard_drive_policy.h','bodyguard_drive_points.h','vehicle_seats.cpp','vehicle_seats.h','vehicle_ride_state.h','vehicle_teleport_gun.cpp','vehicle_teleport_gun.h','vehicle_teleport_geometry.h','vehicle_teleport_targeting.cpp','vehicle_teleport_targeting.h','vehicle_teleport_seat_policy.cpp','vehicle_teleport_seat_policy.h'):
        for suffix in ('','.filters'):
            project = (SOURCE.parent/('EnhancedNativeTrainer.vcxproj'+suffix)).read_text(encoding='utf-8')
            assert project.count('Include="src\\features\\'+name+'"') == 1
    # Compile the actual controller, replacing only its game/ENT bindings with
    # a deterministic fake host. No separate implementation of its state machine.
    for header in ('bodyguard_drive.h','bodyguards.h','drive_to_marker.h','../io/translation.h','../debug/debuglog.h','vehicle_seats.h','time_stop.h'):
        needle = '#include "'+header+'"'
        assert code.count(needle)==1
        code = code.replace(needle,'')
    out = ROOT/'build/tests'
    out.mkdir(parents=True,exist_ok=True)
    # A broad /I src/features would shadow the CRT's time.h with ENT's time.h.
    for header in ('bodyguard_drive_policy.h','bodyguard_drive_points.h'):
        (out/header).write_bytes((SOURCE/'features'/header).read_bytes())
    (out/'bodyguard_drive_under_test.cpp').write_text(code,encoding='utf-8',newline='\n')
    seat=(SOURCE/'features/vehicle_seats.cpp').read_text(encoding='utf-8')
    assert seat==(ROOT/'features/vehicle_seats/vehicle_seats.cpp').read_text(encoding='utf-8')
    ride=(SOURCE/'features/vehicle_ride_state.h').read_text(encoding='utf-8')
    assert ride==(ROOT/'features/vehicle_seats/vehicle_ride_state.h').read_text(encoding='utf-8')
    (out/'vehicle_ride_state.h').write_text(ride.replace('#include "../../inc/natives.h"',''),encoding='utf-8',newline='\n')
    for header in ('vehicle_seats.h','vehicle_teleport_gun.h','bodyguards.h','bodyguard_drive.h','drive_to_marker.h','../io/translation.h','../debug/debuglog.h'):
        seat=seat.replace('#include "'+header+'"','')
    (out/'vehicle_seats_under_test.cpp').write_text(seat,encoding='utf-8',newline='\n')
    from check_vehicle_teleport_gun import check_and_prepare
    check_and_prepare(SOURCE, out, bindings, ini)
    vehicle=(SOURCE/'features/vehicles.cpp').read_text(encoding='utf-8-sig')
    assert 'request_vehicle_seat_change(choice.value);' in vehicle and 'cycle_vehicle_seat();' in vehicle
    assert 'currseat' not in vehicle
    script=(SOURCE/'features/script.cpp').read_text(encoding='utf-8-sig')
    assert script.count('maintain_vehicle_seat_change();')==1
    assert script.index('maintain_vehicle_seat_change();')<script.index('maintain_bodyguards();')
    assert 'vehicle_seat_change_before_dismiss(spawnedENTBodyguards[b_curr_num]);' in guards
    assert 'vehicle_seat_change_in_vehicle(requestedVehicle)' in legacy
    for forbidden in ('WAIT(', 'CREATE_PED(', 'DELETE_PED(', 'DELETE_ENTITY(', 'SET_ENTITY_HEALTH(',
                      'APPLY_FORCE_TO_ENTITY(', 'SET_ENTITY_COORDS(', 'SET_VEHICLE_FORWARD_SPEED(', 'SET_VEHICLE_MAX_SPEED('):
        assert forbidden not in seat, forbidden
    assert seat.count('TASK::CLEAR_PED_TASKS_IMMEDIATELY(')==seat.count('TASK::CLEAR_PED_TASKS_IMMEDIATELY(tx.npc)')==2
    assert seat.count('ENTITY::SET_ENTITY_COORDS_NO_OFFSET(')==seat.count('ENTITY::SET_ENTITY_COORDS_NO_OFFSET(tx.npc,')==1
    assert 'PED::GET_VEHICLE_PED_IS_IN(' not in seat
    assert 'vehicle_ride::resolve(' in seat
    assert 'constexpr Tick Limit=1000;' in seat
    from integrate_vehicle_seats import MESSAGES as SEAT_MESSAGES
    for key,(english,chinese) in SEAT_MESSAGES.items():
        assert ini['VehicleSeats.'+key]==chinese and bindings['defaults']['VehicleSeats.'+key]==english

    print(json.dumps({'static_integration':'passed','bodyguard_translation_keys':len(defaults),'new_seat_translation_keys':len(SEAT_MESSAGES),'game_validation':'not_run'}))


if __name__ == '__main__': main()
