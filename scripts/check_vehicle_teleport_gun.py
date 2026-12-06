"""Verify generator seams and compile the production gun/controller in the fake host."""
from pathlib import Path
from integrate_vehicle_teleport_gun import MESSAGES

ROOT = Path(__file__).resolve().parents[1]


def check_and_prepare(source, out, bindings, ini):
    for name in ('vehicle_teleport_gun.cpp', 'vehicle_teleport_gun.h'):
        assert (source/'features'/name).read_bytes() == (ROOT/'features/vehicle_teleport_gun'/name).read_bytes()
    code = (source/'features/vehicle_teleport_gun.cpp').read_text(encoding='utf-8')
    # Raw vehicle access belongs to the one ride resolver, not its callers.
    assert code.count('PED::GET_VEHICLE_PED_IS_IN(') == 1
    for native in ('IS_PED_IN_ANY_VEHICLE', 'IS_PED_SITTING_IN_ANY_VEHICLE', 'IS_PED_GETTING_INTO_A_VEHICLE'):
        assert 'PED::'+native+'(' in code
    for forbidden in ('GET_MISSION_FLAG', 'IS_THIS_MODEL_A_CAR', 'IS_PED_SHOOTING', 'WAIT(',
                      'CREATE_PED(', 'DELETE_PED(', 'SET_ENTITY_COORDS', 'SET_ENTITY_AS_MISSION_ENTITY',
                      'SET_ENTITY_HEALTH', 'SET_ENTITY_INVINCIBLE', 'SET_PED_RELATIONSHIP', 'GIVE_WEAPON',
                      'GET_ENTITY_PLAYER_IS_FREE_AIMING_AT'):
        assert forbidden not in code, forbidden
    for header in ('vehicle_teleport_gun.h', 'vehicle_seats.h', 'bodyguards.h', 'bodyguard_drive.h',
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
