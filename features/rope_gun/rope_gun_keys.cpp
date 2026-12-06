#include "rope_gun.h"
#include "rope_gun_policy.h"
#include "hotkeys.h"
#include "../io/config_io.h"
#include "../io/keyboard.h"
#include "../io/controller.h"
#include "../ui_support/menu_functions.h"
#include "airbrake.h"
#include "propplacement.h"
#include "vehicles.h"
#include <string>

extern int functionIDs[9];
extern bool featureControllerIgnoreInTrainer;
namespace rope_keys_local {
const char* names[]={"rope_tighten","rope_loosen","rope_scope","rope_select","rope_self","rope_delete_selected","rope_delete_latest","rope_delete_all"};
const int defaults[]={VK_F7,VK_F8,VK_F9,VK_F10,VK_F11,VK_F12,VK_PRIOR,VK_NEXT};
// Literal names avoid cross-translation-unit std::string initialization order.
const char* hotkeys[]={"hotkey_1","hotkey_2","hotkey_3","hotkey_4","hotkey_5","hotkey_6","hotkey_7","hotkey_8","hotkey_9"};
const char* controllerNames[]={"KEY_ROPE_TIGHTEN","KEY_ROPE_LOOSEN","KEY_ROPE_SCOPE","KEY_ROPE_SELECT","KEY_ROPE_SELF","KEY_ROPE_DELETE_SELECTED","KEY_ROPE_DELETE_LATEST","KEY_ROPE_DELETE_ALL"};
}
void install_rope_key_defaults(KeyInputConfig* inputConfig){
    for(int i=0;i<rope_gun::ActionCount;++i){auto key=new KeyConfig(rope_keys_local::defaults[i]);key->modCtrl=true;key->modShift=true;inputConfig->keyConfigs[rope_keys_local::names[i]]=key;}
}
bool rope_action_held(int action){
    if(action<0||action>=rope_gun::ActionCount||!get_config())return false;
    bool held=IsKeyDown(std::string(rope_keys_local::names[action]));
    const std::string controller=rope_keys_local::controllerNames[action];auto bind=controller_binds.find(controller);
    auto pressed=[&](int slot){return is_bind_pressed(controller,slot)||is_bind_disabled_pressed(controller,slot);};
    if(bind!=controller_binds.end()&&pressed(1)&&
       (bind->second.secondary==CONTROLLER_BUTTON_NONE||pressed(2)))held=true;
    for(int i=0;i<9;++i)if(functionIDs[i]==166+action)held=IsKeyDown(rope_keys_local::hotkeys[i])||held;
    return held;
}
std::uint64_t rope_keys_signature(){
    if(!get_config())return 0;
    auto inputConfig=get_config()->get_key_config();std::uint64_t hash=1469598103934665603ULL;
    auto mix=[&](std::uint64_t v){hash=(hash^v)*1099511628211ULL;};
    auto binding=[&](const std::string& name){auto key=inputConfig->get_key(name);if(!key){mix(0);return;}mix(key->keyCode);mix(key->modCtrl);mix(key->modAlt);mix(key->modShift);};
    for(const char* name:rope_keys_local::names)binding(name);
    for(int i=0;i<9;++i){binding(rope_keys_local::hotkeys[i]);mix(functionIDs[i]);}
    for(const char* name:rope_keys_local::controllerNames){auto bind=controller_binds.find(name);if(bind==controller_binds.end()){mix(0);continue;}mix(bind->second.primary);mix(bind->second.secondary);}
    mix(featureControllerIgnoreInTrainer);
    return hash;
}
bool rope_controls_blocked(){return !get_config()||is_menu_showing()||keyboard_on_screen_already||is_in_airbrake_mode()||is_in_prop_placement_mode();}
