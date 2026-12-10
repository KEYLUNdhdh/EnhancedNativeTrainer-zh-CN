"""Maintained bodyguard-driving overlays and checked edits to the pinned ENT."""
from pathlib import Path
import json
import math

ROOT = Path(__file__).resolve().parents[1]
FEATURE = ROOT / 'features/bodyguard_drive'

MESSAGES = {
    'Destination': ('To Destination', '到目的地'),
    'Wander': ('Free Cruise', '自由巡航'),
    'Tour': ('Map Tour', '全地图巡游'),
    'Label': ('Bodyguard Driving', '保镖驾驶'),
    'Stop': ('Stop Bodyguard Driving', '停止保镖驾驶'),
    'NotSeated': ('Sit in a passenger seat first.', '请先坐在车辆乘客席。'),
    'PlayerDriving': ('You are in the driver seat.', '你正在驾驶位，请先坐到乘客席。'),
    'NotGuard': ('The driver must be an ENT bodyguard.', '驾驶位上的乘员必须是 ENT 保镖。'),
    'InvalidDriver': ('The driver must be a living human bodyguard.', '司机必须是存活的人类保镖。'),
    'InvalidCar': ('A driveable road car is required.', '请使用可正常驾驶的公路汽车。'),
    'FollowStopped': ('Enable bodyguard following first.', '请先恢复保镖跟随。'),
    'ChauffeurBusy': ('End the current chauffeur service first.', '请先结束当前专车服务。'),
    'BodyguardBusy': ('Stop bodyguard driving first.', '请先停止保镖驾驶。'),
    'NoWaypoint': ('Please mark a destination on the map first.', '请先在地图上标记目的地'),
    'Started': ('Bodyguard driving started: ', '已启动保镖驾驶：'),
    'Arrived': ('Destination reached.', '已到达目的地并停车。'),
    'Stopped': ('Bodyguard driving stopped.', '已停止保镖驾驶。'),
    'StopTimeout': ('Driving cancelled; smooth stop could not be confirmed.', '驾驶已取消，但未确认车辆已平稳停下。'),
    'Invalidated': ('Bodyguard driving ended: driver, passenger or vehicle changed.', '保镖驾驶已结束：司机、玩家乘坐状态或车辆发生变化。'),
    'NodesLoading': ('Road nodes did not load. Try again when the area is available.', '道路节点尚未加载，已取消本次请求，请稍后重试。'),
    'AmbiguousRoad': ('Road elevation is ambiguous. Mark a clear ground-level road.', '无法确定道路高度层，请在明确的地面公路上标点。'),
    'NoRoad': ('No suitable paved road was found near the destination.', '目的地附近未找到合适的铺装公路。'),
    'NoRoutes': ('No usable tour routes remain. Check the driving log.', '剩余巡游路点均多次失败，已停止。详情见驾驶日志。'),
    'Interrupted': ('Driving could not be restored. Stopping.', '无法恢复当前驾驶路段，正在停车。'),
}


def apply(files, replace, add):
    for key, (english, chinese) in MESSAGES.items():
        add('BodyguardDrive.' + key, english, chinese)
    for name in ('bodyguard_drive.cpp', 'bodyguard_drive.h', 'bodyguard_drive_policy.h'):
        files['features/' + name] = (FEATURE / name).read_text(encoding='utf-8')
    points = json.loads((FEATURE / 'tour_points.json').read_text(encoding='utf-8'))
    assert len(points['regions']) == 6
    ids = set()
    rows = []
    for region in points['regions']:
        assert len(region['points']) == 2
        cells = []
        for point in region['points']:
            assert point['id'] not in ids and point['source']
            ids.add(point['id'])
            assert len(point['xyz']) == 3 and all(math.isfinite(x) for x in point['xyz'])
            cells.append('{' + json.dumps(region['id']) + ',' + json.dumps(point['id']) + ',' +
                         ','.join(f'{x:.6f}f' for x in point['xyz']) + '}')
        rows.append('    {' + ','.join(cells) + '}')
    files['features/bodyguard_drive_points.h'] = (
        '#pragma once\n// Generated candidate SEARCH SEEDS; see tour_points.json provenance.\n'
        '// Runtime node resolution is mandatory. In-game verification is pending.\n'
        'namespace bodyguard_drive {\n'
        'struct TourPoint { const char* region; const char* id; float x,y,z; };\n'
        'constexpr TourPoint TourPoints[6][2] = {\n' + ',\n'.join(rows) + '\n};\n}\n')

    fn = 'features/bodyguards.cpp'
    files[fn] = '#include "bodyguard_drive.h"\n' + files[fn]
    replace(fn, 'void maintain_bodyguards(){', 'void maintain_bodyguards(){\n\tmaintain_bodyguard_drive();')
    replace(fn, 'void dismiss_bodyguards(){', 'void dismiss_bodyguards(){\n\tcancel_bodyguard_drive("dismiss-all");')
    replace(fn, 'void reset_bodyguards_globals(){', 'void reset_bodyguards_globals(){\n\tcancel_bodyguard_drive("script-reset");')
    replace(fn, '\t\t\tstop_b = !stop_b;', '\t\t\tstop_b = !stop_b;\n\t\t\tif (stop_b) cancel_bodyguard_drive("stop-following");')
    dismiss_anchor = 'if (!spawnedENTBodyguards.empty() && b_curr_num > -1 && b_curr_num < spawnedENTBodyguards.size()) {\n\t\t\t\t\tif (PED::IS_PED_IN_ANY_VEHICLE'
    replace(fn, dismiss_anchor, dismiss_anchor.replace('\n\t\t\t\t\tif (', '\n\t\t\t\t\tbodyguard_drive_before_dismiss(spawnedENTBodyguards[b_curr_num]);\n\t\t\t\t\tif ('))
    replace(fn, '\t\tdraw_generic_menu<int>(menuItems, &activeLineIndexBodyguards, caption, onconfirm_bodyguard_menu, NULL, NULL, bodyguards_main_menu_interrupt);',
            '\t\tmenuItems.push_back(make_bodyguard_drive_menu_item());\n'
            '\t\tdraw_generic_menu<int>(menuItems, &activeLineIndexBodyguards, caption, onconfirm_bodyguard_menu, NULL, NULL, bodyguards_main_menu_interrupt);')
    # All existing row indices stay fixed; the new item absorbs confirm itself.
    replace(fn, '&& PED::GET_PED_TYPE(spawnedENTBodyguards[i]) != 28 && stop_b == false)',
            '&& PED::GET_PED_TYPE(spawnedENTBodyguards[i]) != 28 && stop_b == false && !bodyguard_drive_controls(spawnedENTBodyguards[i]))')
    replace(fn, '\t\t\tif (animal_in_group == true) {',
            '\t\t\tif (animal_in_group == true && !bodyguard_drive_controls(spawnedENTBodyguards[i])) {')
    replace(fn, '\t\t\tif (stop_b == false) {',
            '\t\t\tif (stop_b == false && !bodyguard_drive_controls(spawnedENTBodyguards[i])) {')
    # Keep death cleanup and weapon/invincibility maintenance. Prevent the legacy
    # escort paths from moving/re-tasking the managed car or its seated guards.
    start = files[fn].index('\t\t// follow in vehicle\n')
    end = files[fn].index('} // end of void maintain_bodyguards()',start)
    before, section, after = files[fn][:start], files[fn][start:end], files[fn][end:]
    import re
    section, loops = re.subn(r'(for \(int ([mg]) = 0; \2 < B_VEHICLE.size\(\); \2\+\+\) \{)',
        lambda m: m[0] + '\n\t\t\t\t\t\tif (bodyguard_drive_owns_vehicle(B_VEHICLE[' + m[2] + ']) || B_VEHICLE[' + m[2] + '] == veh) continue;',section)
    assert loops == 6, loops
    section, guards = re.subn(r'(for \(int n = 0; n < spawnedENTBodyguards.size\(\); n\+\+\) \{)',
        r'\1\n\t\t\t\tif (bodyguard_drive_controls(spawnedENTBodyguards[n])) continue;',section)
    assert guards == 2
    files[fn] = before + section + after

    fn = 'features/drive_to_marker.cpp'
    files[fn] = '#include "bodyguard_drive.h"\n' + files[fn]
    # Claim the legacy request before its first WAIT; bodyguard starts cannot
    # race a model-loading/network-control yield. RAII releases on every return.
    marker = '////////////////////////////////// DRIVE TO MARKER ////////////////////////////////////'
    replace(fn, marker, '''namespace {
bool chauffeurStarting = false;
Ped chauffeurReservedDriver = 0;
Vehicle chauffeurReservedVehicle = 0;
struct ChauffeurStartReservation {
    ChauffeurStartReservation(Ped driver, Vehicle vehicle) {
        chauffeurStarting = true;
        chauffeurReservedDriver = driver;
        chauffeurReservedVehicle = vehicle;
    }
    ~ChauffeurStartReservation() { chauffeurStarting = false; }
};
}
bool chauffeur_conflicts_with_bodyguard_drive(Ped driver, Vehicle vehicle) {
    return (chauffeurStarting && ((vehicle && vehicle == chauffeurReservedVehicle) ||
            (driver && driver == chauffeurReservedDriver))) ||
        (marker_been_set && ((vehicle && vehicle == curr_veh) || (driver && driver == driver_to_marker_pilot)));
}
''' + marker)
    replace(fn, 'void drive_to_marker()\n{\n\tPlayer playerPed = PLAYER::PLAYER_PED_ID();',
        '''void drive_to_marker()
{
    Player playerPed = PLAYER::PLAYER_PED_ID();
    Vehicle requestedVehicle = PED::GET_VEHICLE_PED_IS_IN(playerPed, false);
    Ped requestedDriver = requestedVehicle ? VEHICLE::GET_PED_IN_VEHICLE_SEAT(requestedVehicle, -1, FALSE) : 0;
    if (bodyguard_drive_conflicts(requestedDriver, requestedVehicle)) {
        set_status_text(tr("BodyguardDrive.BodyguardBusy", "Stop bodyguard driving first."));
        return;
    }
    if (chauffeurStarting) return;
    ChauffeurStartReservation reservation(requestedDriver, requestedVehicle);''')
    files['features/drive_to_marker.h'] += '\n// Read-only ownership check, including a start waiting for model loading.\nbool chauffeur_conflicts_with_bodyguard_drive(Ped driver, Vehicle vehicle);\n'

    fn = 'features/teleportation.cpp'
    files[fn] = '#include "bodyguard_drive.h"\n' + files[fn]
    # Defense at the legacy maintenance boundary too: never release/task an
    # entity currently claimed by bodyguard driving.
    replace(fn, '\tif (!PED::IS_PED_IN_ANY_VEHICLE(driver_to_marker_pilot, false)) {',
            '\tif (!bodyguard_drive_conflicts(driver_to_marker_pilot, curr_veh)) {\n'
            '\tif (!PED::IS_PED_IN_ANY_VEHICLE(driver_to_marker_pilot, false)) {')
    replace(fn, '\t// Teleport To Marker Automatically', '\t} // legacy chauffeur ownership guard\n\n\t// Teleport To Marker Automatically')


def write_project_files(upstream, output):
    """Derive project membership from the pin, never from a previous generation."""
    for suffix in ('', '.filters'):
        rel = 'EnhancedNativeTrainer/EnhancedNativeTrainer.vcxproj' + suffix
        text = (upstream/rel).read_text(encoding='utf-8-sig')
        for tag, baseline, names in (
            ('ClCompile', 'bodyguards.cpp', ('bodyguard_drive.cpp','vehicle_seats.cpp','vehicle_teleport_gun.cpp','vehicle_teleport_targeting.cpp','vehicle_teleport_seat_policy.cpp','rope_gun.cpp','rope_gun_keys.cpp','rope_gun_menu.cpp','rope_gun_trace.cpp','time_stop.cpp','time_stop_controller.cpp','time_stop_memory.cpp','time_stop_menu.cpp')),
            ('ClInclude', 'bodyguards.h', ('bodyguard_drive.h','bodyguard_drive_policy.h','bodyguard_drive_points.h','vehicle_seats.h','vehicle_ride_state.h','vehicle_teleport_gun.h','vehicle_teleport_geometry.h','vehicle_teleport_targeting.h','vehicle_teleport_seat_policy.h','rope_gun.h','rope_gun_policy.h','rope_gun_trace.h','rope_gun_trace_file.h','time_stop.h','time_stop_controller.h','time_stop_memory.h','time_stop_layout.h'))):
            if suffix:
                import re
                pattern = r'    <' + tag + r' Include="src\\features\\' + re.escape(baseline) + r'">[\s\S]*?</' + tag + '>'
                old = re.search(pattern,text).group(0)
            else:
                old = '    <' + tag + ' Include="src\\features\\' + baseline + '" />'
            assert text.count(old) == 1
            text = text.replace(old, old + '\n' + '\n'.join(old.replace(baseline,n) for n in names))
        data = text.encode('utf-8')
        target = output/rel
        if target.read_bytes() != data: target.write_bytes(data)
