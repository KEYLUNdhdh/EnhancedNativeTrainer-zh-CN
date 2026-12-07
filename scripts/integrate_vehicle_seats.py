"""Small checked hooks for the common menu/hotkey seat transaction."""
from pathlib import Path

ROOT=Path(__file__).resolve().parents[1]
MESSAGES={
    'Busy': ('A seat change is already in progress.', '正在换座，请稍候。'),
    'Invalid': ('That seat or occupant cannot be exchanged.', '无法交换该座位或乘员。'),
    'Failed': ('Seat change failed; safe recovery was attempted.', '换座失败，已尝试安全恢复；请检查乘员位置。'),
}

def apply(files,replace,add):
    for key,(en,zh) in MESSAGES.items():add('VehicleSeats.'+key,en,zh)
    for name in ('vehicle_seats.cpp','vehicle_seats.h','vehicle_ride_state.h'):
        files['features/'+name]=(ROOT/'features/vehicle_seats'/name).read_text(encoding='utf-8')
    fn='features/vehicles.cpp'
    files[fn]='#include "vehicle_seats.h"\n'+files[fn]
    text=files[fn]
    start=text.index('void seat_change_hotkey()\n')
    end=text.index('bool process_veh_seat_menu()',start)
    files[fn]=text[:start]+'''void seat_change_hotkey() { cycle_vehicle_seat(); }

bool onconfirm_seat_menu(MenuItem<int> choice) {
    request_vehicle_seat_change(choice.value);
    return false;
}

'''+text[end:]
    replace(fn,'int currseat = -1;','// Seat hotkey derives its index from the actual occupied seat.')
    replace(fn,'\tif (!PED::IS_PED_IN_ANY_VEHICLE(playerPed, 0)) currseat = -1;','\t// Seat transaction advances from the central per-frame maintenance entry.')
    replace(fn,'void reset_vehicle_globals() {','void reset_vehicle_globals() {\n\tcancel_vehicle_seat_change("vehicle-reset");')
    fn='features/script.cpp'
    files[fn]='#include "vehicle_seats.h"\n'+files[fn]
    replace(fn,'\tupdate_teleport_features();','\tmaintain_vehicle_seat_change();\n\tupdate_teleport_features();')
    fn='features/bodyguards.cpp'
    files[fn]='#include "vehicle_seats.h"\n'+files[fn]
    replace(fn,'void dismiss_bodyguards(){','void dismiss_bodyguards(){\n\tcancel_vehicle_seat_change("dismiss-all");')
    replace(fn,'void reset_bodyguards_globals(){','void reset_bodyguards_globals(){\n\tcancel_vehicle_seat_change("bodyguard-reset");')
    replace(fn,'\t\t\t\t\tbodyguard_drive_before_dismiss(spawnedENTBodyguards[b_curr_num]);',
        '\t\t\t\t\tvehicle_seat_change_before_dismiss(spawnedENTBodyguards[b_curr_num]);\n\t\t\t\t\tbodyguard_drive_before_dismiss(spawnedENTBodyguards[b_curr_num]);')
    replace(fn,'\t\t\tif (stop_b) cancel_bodyguard_drive("stop-following");',
        '\t\t\tif (stop_b) { cancel_vehicle_seat_change("stop-following"); cancel_bodyguard_drive("stop-following"); }')
    fn='features/drive_to_marker.cpp'
    files[fn]='#include "vehicle_seats.h"\n'+files[fn]
    replace(fn,'    if (bodyguard_drive_conflicts(requestedDriver, requestedVehicle)) {',
        '    if (vehicle_seat_change_in_vehicle(requestedVehicle)) {\n'
        '        set_status_text(tr("VehicleSeats.Busy", "A seat change is already in progress."));return;\n    }\n'
        '    if (bodyguard_drive_conflicts(requestedDriver, requestedVehicle)) {')
