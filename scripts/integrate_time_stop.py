"""Independent ZaWarudo-behavior time stop, source-only integration recipe."""
from pathlib import Path

ROOT=Path(__file__).resolve().parents[1]
FILES=('time_stop.cpp','time_stop.h','time_stop_controller.cpp','time_stop_controller.h',
       'time_stop_memory.cpp','time_stop_memory.h','time_stop_menu.cpp','time_stop_layout.h')
MESSAGES={
 'Label':('Time Stop (ZaWarudo behavior)','时停（参考 ZaWarudo）'),
 'Toggle':('Toggle world time stop','切换全局时停'),
 'Started':('Time stopped.','时间已停止。'),
 'Restored':('Time resumed.','时间已恢复。'),
 'Active':('Time stop active. Use the assigned toggle key to resume.','时停进行中，按绑定的切换键恢复。'),
 'Capacity':('Some loaded entities exceed the time-stop capacity.','部分已加载实体超出时停处理容量。'),
 'ReaderUnsupported':('Time stop unavailable: the game-version read-only check failed.','时停不可用：当前游戏版本的只读状态检查未通过。'),
 'Conflict':('Exit airbrake/object placement and disable gravity/rope guns first.','请先退出自由移动/物体放置，并关闭重力枪、绳索枪及换座/传送事务。'),
 'Animations':('Freeze animations (V1.3 native)','冻结动画（V1.3 原生方式）'),
 'Damage':('Delayed NPC damage','NPC 伤害延迟结算'),
 'OwnVehicle':('Freeze player vehicle by default','默认冻结玩家自身载具'),
 'Thrown':('Freeze player thrown items','冻结玩家投掷物'),
 'Group':('Exclude player group members','豁免玩家队伍成员'),
 'Effects':('Screen filter','画面滤镜'),
 'Sounds':('Transition sounds','启停音效'),
 'Text':('Status text','时停状态提示'),
 'Duration':('Duration seconds (0 = unlimited)','持续秒数（0 为无限）'),
 'Cooldown':('Cooldown seconds','冷却秒数'),
 'Scale':('Deferred damage multiplier','延迟伤害倍率'),
 'On':('On','开'),'Off':('Off','关'),
 'SettingsBusy':('Resume time and release single targets before changing settings.','请先恢复时间并释放单体目标，再修改设置。'),
 'Release':('Restore all time-stop entities','恢复全部受管实体'),
}
ACTIONS=(('Toggle','Time Stop: Toggle World','时停：切换全局'),
         ('Target','Time Stop: Freeze/Release Target','时停：冻结/释放目标'),
         ('Vehicle','Time Stop: Freeze/Release Own Vehicle','时停：冻结/释放自身载具'))

def apply(files,replace,add):
    for name in FILES:files['features/'+name]=(ROOT/'features/time_stop'/name).read_text(encoding='utf-8')
    for key,(en,zh) in MESSAGES.items():add('TimeStop.'+key,en,zh)
    fn='features/script.cpp';files[fn]='#include "time_stop.h"\n'+files[fn]
    replace(fn,'\tupdate_vehicle_teleport_gun();','\tupdate_vehicle_teleport_gun();\n\tupdate_time_stop();')
    replace(fn,'\tmaintain_bodyguards();','\tif (!time_stop_world_active()) maintain_bodyguards();')
    replace(fn,'void reset_globals(){','void reset_globals(){\n\treset_time_stop();')
    replace(fn,'void ScriptTidyUp(){','void ScriptTidyUp(){\n\tclear_time_stop("script-tidy-up");')
    replace(fn,'\t\twrite_text_to_log_file("ScriptMain ended");','\t\tclear_time_stop("script-main-ended");\n\t\twrite_text_to_log_file("ScriptMain ended");')
    replace(fn,'\tadd_time_generic_settings(&settings);','\tadd_time_generic_settings(&settings);\n\tadd_time_stop_settings(&settings);')
    replace(fn,'\thandle_generic_settings_time(&settings);','\thandle_generic_settings_time(&settings);\n\tload_time_stop_settings(&settings);')
    fn='features/time.cpp';files[fn]='#include "time_stop.h"\n'+files[fn]
    replace(fn,'void process_time_menu(){','void onconfirm_time_stop_item(MenuItem<int>) { process_time_stop_menu(); }\n\nvoid process_time_menu(){')
    anchor='\tdraw_generic_menu<int>(menuItems, &activeLineIndexTime, caption, onconfirm_time_menu, nullptr, nullptr, nullptr);'
    replace(fn,anchor,'''    if (EntInternalTimeStopEnabled) {
    item = new MenuItem<int>();
    item->caption = tr("TimeStop.Label", "Time Stop (ZaWarudo behavior)");
    item->isLeaf = false;
    item->onConfirmFunction = onconfirm_time_stop_item;
    menuItems.push_back(item);
    }
'''+anchor)
    replace(fn,'void update_time_features(Player player){','void update_time_features(Player player){\n\tif (time_stop_world_active()) { BUILTIN::SETTIMERA(0); return; }')
    files[fn]+='''
void restore_time_stop_clock(){
    timeFlowRateIndex.changed = true;
    timeSinceAimingBegan = 0;
    BUILTIN::SETTIMERA(0);
    CLOCK::PAUSE_CLOCK(timeFlowRateIndex.value != DEFAULT_TIME_FLOW_RATE);
    MISC::SET_TIME_SCALE(TIME_SPEED_VALUES.at(timeSpeedIndex));
}
'''
    fn='features/teleportation.cpp';files[fn]='#include "time_stop.h"\n'+files[fn]
    replace(fn,'if (!bodyguard_drive_conflicts(driver_to_marker_pilot, curr_veh)) {',
            'if (!time_stop_world_active() && !bodyguard_drive_conflicts(driver_to_marker_pilot, curr_veh)) {')
    fn='io/config_io.cpp';files[fn]='#include "../features/time_stop.h"\n'+files[fn]
    replace(fn,'KeyInputConfig::KeyInputConfig(){','KeyInputConfig::KeyInputConfig(){\n\tinstall_time_stop_key_defaults(this);')
    rows='\n'.join(f'\t{{ "KEY_TIME_STOP_{n.upper()}", {{ CONTROLLER_BUTTON_NONE, CONTROLLER_BUTTON_NONE }} }},' for n,_,_ in ACTIONS)
    replace(fn,'std::map<std::string, ControllerBind> controller_binds =\n{','std::map<std::string, ControllerBind> controller_binds =\n{\n'+rows)
    fn='features/hotkeys.h'
    constants='\n'.join(f'static const int HKEY_TIME_STOP_{n.upper()} = {174+i};' for i,(n,_,_) in enumerate(ACTIONS))
    replace(fn,'const std::vector<HOTKEY_DEF> HOTKEY_AVAILABLE_FUNCS{',constants+'\n\nconst std::vector<HOTKEY_DEF> HOTKEY_AVAILABLE_FUNCS{')
    rows=[]
    for name,en,zh in ACTIONS:
        add('HotkeyFunction.'+en,en,zh);rows.append(f'\t{{ "{en}", HKEY_TIME_STOP_{name.upper()} }},')
    anchor='\t{ "Rope: Delete All", HKEY_ROPE_DELETEALL },\n};'
    replace(fn,anchor,'\t{ "Rope: Delete All", HKEY_ROPE_DELETEALL },\n'+'\n'.join(rows)+'\n};')
