#include "time_stop.h"
#include "../io/translation.h"
#include "../ui_support/menu_functions.h"
#include "../storage/database.h"
#include "script.h"
#include <algorithm>
#include <string>
#include <exception>
#ifdef min
#undef min
#endif
#ifdef max
#undef max
#endif

namespace time_stop_runtime {
time_stop::Settings getSettings();
bool setSettings(const time_stop::Settings&);
std::size_t frozenCount();
void releaseAll();
}
namespace time_stop_menu {
enum class Setting { Animations,Damage,OwnVehicle,Thrown,Group,Effects,Sounds,Text,Duration,Cooldown,Scale };
class ToggleWorld : public MenuItem<int> {
public:
    ToggleWorld(){caption=tr("TimeStop.Toggle","Toggle world time stop");}
    bool onConfirm()override{time_stop_hotkey_action(0);return true;}
};
class Value : public MenuItem<int> {
    Setting setting;
public:
    explicit Value(Setting s):setting(s){refresh();}
    void refresh(){
        auto s=time_stop_runtime::getSettings();std::string value;const char* key="";const char* label="";
        bool boolean=true,flag=false;
        switch(setting){
        case Setting::Animations:key="TimeStop.Animations";label="Freeze animations (V1.3 native)";flag=s.freezeAnimations;break;
        case Setting::Damage:key="TimeStop.Damage";label="Delayed NPC damage";flag=s.delayedDamage;break;
        case Setting::OwnVehicle:key="TimeStop.OwnVehicle";label="Freeze player vehicle by default";flag=s.freezePlayerVehicle;break;
        case Setting::Thrown:key="TimeStop.Thrown";label="Freeze player thrown items";flag=s.freezePlayerThrownItems;break;
        case Setting::Group:key="TimeStop.Group";label="Exclude player group members";flag=s.excludeGroupMembers;break;
        case Setting::Effects:key="TimeStop.Effects";label="Screen filter";flag=s.effects;break;
        case Setting::Sounds:key="TimeStop.Sounds";label="Transition sounds";flag=s.sounds;break;
        case Setting::Text:key="TimeStop.Text";label="Status text";flag=s.showText;break;
        case Setting::Duration:key="TimeStop.Duration";label="Duration seconds (0 = unlimited)";value=std::to_string(s.durationSeconds);boolean=false;break;
        case Setting::Cooldown:key="TimeStop.Cooldown";label="Cooldown seconds";value=std::to_string(s.cooldownSeconds);boolean=false;break;
        case Setting::Scale:key="TimeStop.Scale";label="Deferred damage multiplier";value=std::to_string(s.damageScale);boolean=false;break;
        }
        caption=tr(key,label)+": "+(boolean?(flag?tr("TimeStop.On","On"):tr("TimeStop.Off","Off")):value);
    }
    void change(int direction){
        auto s=time_stop_runtime::getSettings();
        switch(setting){
        case Setting::Animations:s.freezeAnimations=!s.freezeAnimations;break;
        case Setting::Damage:s.delayedDamage=!s.delayedDamage;break;
        case Setting::OwnVehicle:s.freezePlayerVehicle=!s.freezePlayerVehicle;break;
        case Setting::Thrown:s.freezePlayerThrownItems=!s.freezePlayerThrownItems;break;
        case Setting::Group:s.excludeGroupMembers=!s.excludeGroupMembers;break;
        case Setting::Effects:s.effects=!s.effects;break;
        case Setting::Sounds:s.sounds=!s.sounds;break;
        case Setting::Text:s.showText=!s.showText;break;
        case Setting::Duration:s.durationSeconds=static_cast<unsigned>(std::max(0,std::min(3600,static_cast<int>(s.durationSeconds)+direction*5)));break;
        case Setting::Cooldown:s.cooldownSeconds=static_cast<unsigned>(std::max(0,std::min(3600,static_cast<int>(s.cooldownSeconds)+direction)));break;
        case Setting::Scale:s.damageScale=std::max(0.0f,std::min(10.0f,s.damageScale+direction*0.25f));break;
        }
        if(!time_stop_runtime::setSettings(s))set_status_text(tr("TimeStop.SettingsBusy","Resume time and release single targets before changing settings."));
        refresh();
    }
    bool isAbsorbingLeftAndRightEvents()override{return true;}
    void handleLeftPress()override{change(-1);}
    void handleRightPress()override{change(1);}
    bool onConfirm()override{change(1);return true;}
};
class Release : public MenuItem<int> {
public:Release(){caption=tr("TimeStop.Release","Restore all time-stop entities");}
    bool onConfirm()override{time_stop_runtime::releaseAll();return true;}
};
}
void process_time_stop_menu(){
    static int line=0;std::vector<MenuItem<int>*> items;
    items.push_back(new time_stop_menu::ToggleWorld());
    for(int i=0;i<11;++i)items.push_back(new time_stop_menu::Value(static_cast<time_stop_menu::Setting>(i)));
    items.push_back(new time_stop_menu::Release());
    draw_generic_menu<int>(items,&line,tr("TimeStop.Label","Time Stop (ZaWarudo behavior)"),nullptr,nullptr,nullptr);
}
void add_time_stop_settings(std::vector<StringPairSettingDBRow>* rows){
    auto s=time_stop_runtime::getSettings();
    const char* names[]={"FreezeAnimations","DelayedDamage","FreezePlayerVehicle","FreezePlayerThrownItems","ExcludeGroupMembers","Effects","Sounds","ShowText"};
    const bool values[]={s.freezeAnimations,s.delayedDamage,s.freezePlayerVehicle,s.freezePlayerThrownItems,s.excludeGroupMembers,s.effects,s.sounds,s.showText};
    for(int i=0;i<8;++i)rows->push_back({std::string("TimeStop.")+names[i],values[i]?"1":"0"});
    rows->push_back({"TimeStop.Duration",std::to_string(s.durationSeconds)});rows->push_back({"TimeStop.Cooldown",std::to_string(s.cooldownSeconds)});
    rows->push_back({"TimeStop.DamageScale",std::to_string(s.damageScale)});
}
void load_time_stop_settings(std::vector<StringPairSettingDBRow>* rows){
    auto s=time_stop_runtime::getSettings();
    for(auto& row:*rows){
        if(row.name.compare(0,9,"TimeStop.")!=0)continue;
        try{
            if(row.name=="TimeStop.Duration"||row.name=="TimeStop.Cooldown"){
                std::size_t n=0;int v=std::stoi(row.value,&n);if(n!=row.value.size()||v<0||v>3600)continue;
                if(row.name=="TimeStop.Duration")s.durationSeconds=static_cast<unsigned>(v);else s.cooldownSeconds=static_cast<unsigned>(v);
            }else if(row.name=="TimeStop.DamageScale"){
                std::size_t n=0;float v=std::stof(row.value,&n);if(n==row.value.size()&&v>=0&&v<=10)s.damageScale=v;
            }else{
                if(row.value!="0"&&row.value!="1")continue;bool v=row.value=="1";
                if(row.name=="TimeStop.FreezeAnimations")s.freezeAnimations=v;
                else if(row.name=="TimeStop.DelayedDamage")s.delayedDamage=v;
                else if(row.name=="TimeStop.FreezePlayerVehicle")s.freezePlayerVehicle=v;
                else if(row.name=="TimeStop.FreezePlayerThrownItems")s.freezePlayerThrownItems=v;
                else if(row.name=="TimeStop.ExcludeGroupMembers")s.excludeGroupMembers=v;
                else if(row.name=="TimeStop.Effects")s.effects=v;
                else if(row.name=="TimeStop.Sounds")s.sounds=v;
                else if(row.name=="TimeStop.ShowText")s.showText=v;
            }
        }catch(const std::exception&){/* Invalid persisted values keep defaults. */}
    }
    time_stop_runtime::setSettings(s);
}
