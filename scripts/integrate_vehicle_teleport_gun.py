"""Checked hooks for the single-player vehicle teleport gun; no binary build."""
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
MESSAGES = {
    'Label': ('Vehicle Teleport Gun', '载具传送枪'),
    'NoTarget': ('Aim at a vehicle or its seated occupant.', '请瞄准载具或已入座的乘员。'),
    'NoSeat': ('No safe seat is available.', '没有可安全进入的座位。'),
    'Failed': ('Teleport failed; safe recovery was attempted.', '传送失败，已尝试安全恢复；请检查乘员位置。'),
}


def apply(files, replace, add):
    # A dead driver reserved by this transaction must not be released by ENT's
    # independent dead-body cleanup before the leave result is observed.
    replace('features/bodyguards.cpp',
        '\t\t\tif (PED::IS_PED_DEAD_OR_DYING(spawnedENTBodyguards[i], true)) {',
        '\t\t\tif (PED::IS_PED_DEAD_OR_DYING(spawnedENTBodyguards[i], true) && !vehicle_seat_change_reserves(spawnedENTBodyguards[i])) {')
    for key, (en, zh) in MESSAGES.items():
        add('VehicleTeleportGun.' + key, en, zh)
    for name in ('vehicle_teleport_gun.cpp', 'vehicle_teleport_gun.h', 'vehicle_teleport_geometry.h',
                 'vehicle_teleport_targeting.cpp', 'vehicle_teleport_targeting.h',
                 'vehicle_teleport_seat_policy.cpp','vehicle_teleport_seat_policy.h'):
        files['features/' + name] = (ROOT / 'features/vehicle_teleport_gun' / name).read_text(encoding='utf-8')
    fn = 'features/weapons.cpp'
    files[fn] = '#include "vehicle_teleport_gun.h"\n' + files[fn]
    replace(fn, 'DWORD grav_partfx = 0;', '''DWORD grav_partfx = 0;

void clear_vehicle_gravity_gun_target() {
    // Same local lock release as the original not-aiming branch. Do not change
    // mission ownership on an entity merely because the feature was disabled.
    grav_target_locked = false;
    grav_entity = 0;
    shown_gravitygun_message = false;
}

class VehicleGunToggle : public ToggleMenuItem<int> {
    bool teleport;
public:
    explicit VehicleGunToggle(bool isTeleport) : teleport(isTeleport) {
        toggleValue = teleport ? &featureVehicleTeleportGun : &featureGravityGun;
    }
    bool onConfirm() override {
        if (teleport) set_vehicle_teleport_gun(!featureVehicleTeleportGun);
        else set_vehicle_gravity_gun(!featureGravityGun);
        return true;
    }
};''')
    replace(fn, '\ttoggleItem = new ToggleMenuItem<int>();\n\ttoggleItem->caption = tr("WeaponMenu.GravityGun", "Gravity Gun");',
        '\ttoggleItem = new VehicleGunToggle(false);\n\ttoggleItem->caption = tr("WeaponMenu.GravityGun", "Gravity Gun");')
    # Append before draw, preserving every existing row value/index.
    anchor = '\treturn draw_generic_menu<int>(menuItems, &activeLineIndexWeapon, caption, NULL, NULL, NULL);'
    replace(fn, anchor, '''
    toggleItem = new VehicleGunToggle(true);
    toggleItem->caption = tr("VehicleTeleportGun.Label", "Vehicle Teleport Gun");
    toggleItem->value = i++;
    menuItems.push_back(toggleItem);
''' + anchor)
    replace(fn, 'void reset_weapon_globals(){', 'void reset_weapon_globals(){\n\tset_vehicle_teleport_gun(false);\n\tclear_vehicle_gravity_gun_target();')
    replace(fn, 'results->push_back(FeatureEnabledLocalDefinition{"featureGravityGun", &featureGravityGun});',
        'results->push_back(FeatureEnabledLocalDefinition{"featureGravityGun", &featureGravityGun});\n'
        '\tresults->push_back(FeatureEnabledLocalDefinition{"featureVehicleTeleportGun", &featureVehicleTeleportGun});')
    replace(fn, 'if (WORLD_GRAVITY_LEVEL_VALUES[WeaponsFireModeIndex] > 0) {',
        'if (!vehicle_teleport_gun_suppresses_fire() && WORLD_GRAVITY_LEVEL_VALUES[WeaponsFireModeIndex] > 0) {')
    replace(fn, 'if (featureRapidFire) {', 'if (featureRapidFire && !vehicle_teleport_gun_suppresses_fire()) {')
    replace(fn, 'if (VehCurrWeaponIndex > 0 &&', 'if (!vehicle_teleport_gun_suppresses_fire() && VehCurrWeaponIndex > 0 &&')
    replace(fn, 'shown_gravitygun_message = false;  // Reset Marker', 'clear_vehicle_gravity_gun_target();  // Release stale lock on every disabled path')
    fn = 'features/script.cpp'
    files[fn] = '#include "vehicle_teleport_gun.h"\n' + files[fn]
    replace(fn, '\t\tonlineWarningShown = false;\n\t}', '\t\tonlineWarningShown = false;\n\t}\n\tupdate_vehicle_teleport_gun();')
    replace(fn, '\tdatabase->load_feature_enabled_pairs(get_feature_enablements());',
        '\tdatabase->load_feature_enabled_pairs(get_feature_enablements());\n\tnormalize_vehicle_gun_settings();')
    # Bomb-camera cleanup can re-enable aircraft attack after weapon maintenance.
    # This second pass only reasserts suppression; it never polls or fires a request.
    replace(fn, '\tupdate_veh_weapons_features();', '\tupdate_veh_weapons_features();\n\tsuppress_vehicle_teleport_gun_fire();')
