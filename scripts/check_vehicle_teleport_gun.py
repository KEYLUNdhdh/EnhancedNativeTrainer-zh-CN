"""Verify generator seams and compile the production gun/controller in the fake host."""
from pathlib import Path
from integrate_vehicle_teleport_gun import MESSAGES

ROOT = Path(__file__).resolve().parents[1]


def check_and_prepare(source, out, bindings, ini):
    for name in ('vehicle_teleport_gun.cpp', 'vehicle_teleport_gun.h','vehicle_teleport_geometry.h',
                 'vehicle_teleport_targeting.cpp','vehicle_teleport_targeting.h','vehicle_teleport_seat_policy.cpp','vehicle_teleport_seat_policy.h'):
        assert (source/'features'/name).read_bytes() == (ROOT/'features/vehicle_teleport_gun'/name).read_bytes()
        code=(source/'features'/name).read_text(encoding='utf-8')
        for forbidden in ('DELETE_ENTITY(', 'DELETE_PED(', 'RESURRECT_PED(', 'CREATE_PED(', 'SET_ENTITY_COORDS', 'SET_ENTITY_HEALTH(', 'WAIT('):
            assert forbidden not in code, name+': '+forbidden
    for name in ('vehicle_teleport_geometry.h','vehicle_teleport_targeting.h','vehicle_teleport_seat_policy.h'):
        (out/name).write_text((source/'features'/name).read_text(encoding='utf-8').replace('#include "../../inc/types.h"',''),encoding='utf-8',newline='\n')
    targeting=(source/'features/vehicle_teleport_targeting.cpp').read_text(encoding='utf-8')
    for header in ('vehicle_teleport_targeting.h','../../inc/main.h','../../inc/natives.h'):
        targeting=targeting.replace('#include "'+header+'"','')
    (out/'vehicle_teleport_targeting_under_test.cpp').write_text(targeting,encoding='utf-8',newline='\n')
    seat_policy=(source/'features/vehicle_teleport_seat_policy.cpp').read_text(encoding='utf-8')
    for header in ('vehicle_teleport_seat_policy.h','vehicle_teleport_geometry.h','../../inc/natives.h'):
        seat_policy=seat_policy.replace('#include "'+header+'"','')
    (out/'vehicle_teleport_seat_policy_under_test.cpp').write_text(seat_policy,encoding='utf-8',newline='\n')
    code = (source/'features/vehicle_teleport_gun.cpp').read_text(encoding='utf-8')
    assert code.count('#include <windows.h>') == 1
    code = code.replace('#include <windows.h>', '')
    # Raw vehicle access belongs to the one ride resolver, not its callers.
    ride=(source/'features/vehicle_ride_state.h').read_text(encoding='utf-8')
    assert code.count('PED::GET_VEHICLE_PED_IS_IN(') == 0
    assert ride.count('PED::GET_VEHICLE_PED_IS_IN(') == 1
    assert 'return vehicle_ride::resolve(p);' in code
    for native in ('IS_PED_IN_ANY_VEHICLE', 'IS_PED_SITTING_IN_ANY_VEHICLE', 'IS_PED_GETTING_INTO_A_VEHICLE'):
        assert 'PED::'+native+'(' in ride
    for forbidden in ('GET_MISSION_FLAG', 'IS_THIS_MODEL_A_CAR', 'IS_PED_SHOOTING', 'WAIT(',
                      'CREATE_PED(', 'DELETE_PED(', 'SET_ENTITY_COORDS', 'SET_ENTITY_AS_MISSION_ENTITY',
                      'SET_ENTITY_HEALTH', 'SET_ENTITY_INVINCIBLE', 'SET_PED_RELATIONSHIP', 'GIVE_WEAPON',
                      'GET_ENTITY_PLAYER_IS_FREE_AIMING_AT'):
        assert forbidden not in code, forbidden
    for header in ('vehicle_teleport_gun.h', 'vehicle_seats.h', 'bodyguards.h', 'bodyguard_drive.h','vehicle_teleport_targeting.h','vehicle_teleport_seat_policy.h',
                   'drive_to_marker.h', '../io/translation.h', '../debug/debuglog.h'):
        assert code.count('#include "'+header+'"') == 1
        code = code.replace('#include "'+header+'"', '')
    (out/'vehicle_teleport_gun_under_test.cpp').write_text(code, encoding='utf-8', newline='\n')
    for name in ('vehicle_seats.h', 'vehicle_teleport_gun.h'):
        header = (source/'features'/name).read_text(encoding='utf-8').replace('#include "../../inc/types.h"', '')
        (out/name).write_text(header, encoding='utf-8', newline='\n')
    weapon = (source/'features/weapons.cpp').read_text(encoding='utf-8')
    start = weapon.index('void clear_vehicle_gravity_gun_target()')
    end = weapon.index('\n};', start)+3
    (out/'vehicle_gun_menu_under_test.cpp').write_text(weapon[start:end], encoding='utf-8', newline='\n')
    assert weapon.count('new VehicleGunToggle(false)') == 1
    assert weapon.count('new VehicleGunToggle(true)') == 1
    assert 'FeatureEnabledLocalDefinition{"featureVehicleTeleportGun", &featureVehicleTeleportGun}' in weapon
    assert 'void reset_weapon_globals(){\n\tset_vehicle_teleport_gun(false);\n\tclear_vehicle_gravity_gun_target();' in weapon
    assert 'clear_vehicle_gravity_gun_target();  // Release stale lock' in weapon
    assert 'if (!vehicle_teleport_gun_suppresses_fire() && !rope_gun_suppresses_fire() && WORLD_GRAVITY_LEVEL_VALUES[WeaponsFireModeIndex] > 0)' in weapon
    assert 'if (featureRapidFire && !vehicle_teleport_gun_suppresses_fire() && !rope_gun_suppresses_fire())' in weapon
    assert 'if (!vehicle_teleport_gun_suppresses_fire() && !rope_gun_suppresses_fire() && VehCurrWeaponIndex > 0 &&' in weapon
    script = (source/'features/script.cpp').read_text(encoding='utf-8')
    assert script.count('update_vehicle_teleport_gun();') == 1
    assert script.index('update_vehicle_teleport_gun();') < script.index('maintain_vehicle_seat_change();') < script.index('maintain_bodyguards();')
    assert script.index('update_vehicle_teleport_gun();') < script.index('update_weapon_features(bPlayerExists, player);')
    assert '\tupdate_veh_weapons_features();\n\tsuppress_vehicle_teleport_gun_fire();' in script
    assert 'load_feature_enabled_pairs(get_feature_enablements());\n\tnormalize_vehicle_gun_settings();' in script
    for key, (english, chinese) in MESSAGES.items():
        assert ini['VehicleTeleportGun.'+key] == chinese
        assert bindings['defaults']['VehicleTeleportGun.'+key] == english
    guards=(source/'features/bodyguards.cpp').read_text(encoding='utf-8')
    assert 'IS_PED_DEAD_OR_DYING(spawnedENTBodyguards[i], true) && !vehicle_seat_change_reserves(spawnedENTBodyguards[i])' in guards
    start=guards.index('\t\t\tif (PED::IS_PED_DEAD_OR_DYING(spawnedENTBodyguards[i], true)')
    end=guards.index('\n\t\t\t}',start)+len('\n\t\t\t}')
    (out/'vehicle_teleport_dead_cleanup_under_test.cpp').write_text('void cleanup_dead_guard_under_test(int i){\n'+guards[start:end]+'\n}\n',encoding='utf-8',newline='\n')
