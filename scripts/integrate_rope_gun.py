"""Rope gun overlays, appended hotkey IDs and backward-compatible XML bindings."""
from pathlib import Path

ROOT=Path(__file__).resolve().parents[1]
MESSAGES={
 'Label':('Rope Gun','绳索枪'),
 'CreateFailed':('Rope creation failed; the first endpoint is retained when valid.','绳索创建失败；有效的首个挂点保留，可重试。'),
 'NoEndpoint':('Select the first endpoint with the flare gun first.','请先用信号枪选择首个挂点。'),
 'Capacity':('Rope creation is busy or the rope limit has been reached.','正在创建绳索或已达到数量上限。'),
 'LengthRange':('Rope length must be between 0.25 and 200 metres.','绳长须在 0.25 至 200 米之间，并选中有效绳索。'),
 'NoHit':('No valid surface was hit.','未命中有效表面。'),
 'Busy':('A rope query or creation is already in progress.','绳索射线或创建请求尚未完成。'),
 'NoSelection':('No rope is selected.','未选中绳索。'),
 'QueryTimeout':('Rope query timed out; waiting for the engine query to finish.','绳索射线超时，正在等待引擎查询结束。'),
 'Mode':('Enhanced Pull (0 = Native)','增强牵引（0 为原生物理）'),
 'Unbreakable':('Unbreakable When Shot (New Ropes)','新绳不可被射断'),
 'Limit':('Maximum Ropes','绳索数量上限'),
 'Strength':('Global Strength','全局牵引强度'),
 'Speed':('Length Speed (m/s)','收放速度（米/秒）'),
 'Scope':('Scope (0 = Selected, 1 = All)','操作范围（0 为选中，1 为全部）'),
 'ExactLength':('Set Exact Length (metres)','精确设置绳长（米）'),
 'Self':('Connect Pending Endpoint To Player','将待选挂点连接玩家自身'),
 'Select':('Select Rope At Crosshair','准星选择绳索'),
 'DeleteSelected':('Delete Selected Rope','解除选中绳索'),
 'DeleteLatest':('Delete Latest Rope','解除最新绳索'),
 'DeleteAll':('Delete All Ropes','解除全部绳索'),
 'ById':('Select Rope By ID','按编号选择绳索'),
 'World':('World','地图锚点'),'Ped':('Ped','行人'),'Vehicle':('Vehicle','载具'),
 'Object':('Object','物体'),'Player':('Player','玩家'),'Removed':('Removed','已失效或解除'),
}
ACTIONS=[('Tighten','Rope: Tighten (Hold)','绳索：收紧（按住）'),('Loosen','Rope: Loosen (Hold)','绳索：放松（按住）'),
 ('Scope','Rope: Selected / All','绳索：单条/全局'),('Select','Rope: Select At Crosshair','绳索：准星选择'),('Self','Rope: Connect Player','绳索：连接自身'),
 ('DeleteSelected','Rope: Delete Selected','绳索：解除选中'),('DeleteLatest','Rope: Delete Latest','绳索：解除最新'),('DeleteAll','Rope: Delete All','绳索：解除全部')]


def apply(files,replace,add):
    for key,(en,zh) in MESSAGES.items():add('RopeGun.'+key,en,zh)
    for name in ('rope_gun.cpp','rope_gun.h','rope_gun_policy.h','rope_gun_keys.cpp','rope_gun_menu.cpp','rope_gun_trace.cpp','rope_gun_trace.h','rope_gun_trace_file.h'):
        files['features/'+name]=(ROOT/'features/rope_gun'/name).read_text(encoding='utf-8')
    fn='features/script.cpp'
    files[fn]='#include "rope_gun.h"\n'+files[fn]
    replace(fn,'\tBOOL bPlayerExists = ENTITY::DOES_ENTITY_EXIST(playerPed);',
        '\tBOOL bPlayerExists = ENTITY::DOES_ENTITY_EXIST(playerPed);\n\tupdate_rope_gun(!NETWORK::NETWORK_IS_GAME_IN_PROGRESS());')
    replace(fn,'\tsuppress_vehicle_teleport_gun_fire();','\tsuppress_vehicle_teleport_gun_fire();\n\tsuppress_rope_gun_fire();')
    replace(fn,'void reset_globals(){','void reset_globals(){\n\treset_rope_gun();')
    replace(fn,'void ScriptTidyUp(){','void ScriptTidyUp(){\n\tclear_rope_gun("script-tidy-up");')
    replace(fn,'\t\twrite_text_to_log_file("ScriptMain ended");','\t\tclear_rope_gun("script-main-ended");\n\t\twrite_text_to_log_file("ScriptMain ended");')
    replace(fn,'\tadd_weapons_generic_settings(&settings);','\tadd_weapons_generic_settings(&settings);\n\tadd_rope_gun_settings(&settings);')
    replace(fn,'\thandle_generic_settings_weapons(&settings);','\thandle_generic_settings_weapons(&settings);\n\tload_rope_gun_settings(&settings);')
    fn='features/weapons.cpp'
    files[fn]='#include "rope_gun.h"\n'+files[fn]
    replace(fn,'bool process_weapon_menu(){','void onconfirm_rope_gun_item(MenuItem<int>) { process_rope_gun_menu(); }\n\nbool process_weapon_menu(){')
    anchor='\treturn draw_generic_menu<int>(menuItems, &activeLineIndexWeapon, caption, NULL, NULL, NULL);'
    replace(fn,anchor,'''    item = new MenuItem<int>();
    item->caption = tr("RopeGun.Label", "Rope Gun");
    item->value = i++;
    item->isLeaf = false;
    item->onConfirmFunction = onconfirm_rope_gun_item;
    menuItems.push_back(item);
'''+anchor)
    replace(fn,'\tresults->push_back(FeatureEnabledLocalDefinition{"featureVehicleTeleportGun", &featureVehicleTeleportGun});',
        '\tresults->push_back(FeatureEnabledLocalDefinition{"featureVehicleTeleportGun", &featureVehicleTeleportGun});\n\tresults->push_back(FeatureEnabledLocalDefinition{"featureRopeGun", &featureRopeGun});')
    # Do not alter either stun-gun setter or its latch/state machine.
    replace(fn,'!vehicle_teleport_gun_suppresses_fire()','!vehicle_teleport_gun_suppresses_fire() && !rope_gun_suppresses_fire()',3)
    fn='io/config_io.cpp'
    files[fn]='#include "../features/rope_gun.h"\n'+files[fn]
    replace(fn,'KeyInputConfig::KeyInputConfig(){','KeyInputConfig::KeyInputConfig(){\n\tinstall_rope_key_defaults(this);')
    controllers='\n'.join(f'\t{{ "KEY_ROPE_{name.upper()}", {{ CONTROLLER_BUTTON_NONE, CONTROLLER_BUTTON_NONE }} }},' for name,_,_ in ACTIONS)
    replace(fn,'std::map<std::string, ControllerBind> controller_binds =\n{','std::map<std::string, ControllerBind> controller_binds =\n{\n'+controllers)
    fn='features/hotkeys.h'
    constants='\n'.join(f'static const int HKEY_ROPE_{name.upper()} = {166+i};' for i,(name,_,_) in enumerate(ACTIONS))
    replace(fn,'const std::vector<HOTKEY_DEF> HOTKEY_AVAILABLE_FUNCS{',constants+'\n\nconst std::vector<HOTKEY_DEF> HOTKEY_AVAILABLE_FUNCS{')
    anchor='\t{ "Traffic On/Off", HKEY_TRAFFIC_TOGGLE },\n};'
    rows=[]
    for name,en,zh in ACTIONS:
        add('HotkeyFunction.'+en,en,zh)
        rows.append(f'\t{{ "{en}", HKEY_ROPE_{name.upper()} }},')
    replace(fn,anchor,'\t{ "Traffic On/Off", HKEY_TRAFFIC_TOGGLE },\n'+'\n'.join(rows)+'\n};')
