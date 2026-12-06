#include "rope_gun.h"
#include "rope_gun_policy.h"
#include "weapons.h"
#include "script.h"
#include "../io/translation.h"
#include <iomanip>
#include <sstream>
#include <stdexcept>

namespace rope_menu_local {
std::string number(double x){std::ostringstream out;out<<std::fixed<<std::setprecision(2)<<x;return out.str();}
class Enable : public ToggleMenuItem<int> {
public: Enable(){toggleValue=&featureRopeGun;caption=tr("RopeGun.Label","Rope Gun");}
    bool onConfirm() override {set_rope_gun(!featureRopeGun);return true;}
};
class Setting : public MenuItem<int> {
    int index;
public:
    explicit Setting(int i):index(i){refresh();}
    void refresh(){
        const char* keys[]={"RopeGun.Mode","RopeGun.Unbreakable","RopeGun.Limit","RopeGun.Strength","RopeGun.Speed","RopeGun.Scope"};
        const char* english[]={"Enhanced Pull (0 = Native)","Unbreakable When Shot (New Ropes)","Maximum Ropes","Global Strength","Length Speed (m/s)","Scope (0 = Selected, 1 = All)"};
        caption=tr(keys[index],english[index])+": "+std::to_string(rope_gun_setting(index));
    }
    bool isAbsorbingLeftAndRightEvents() override{return true;}
    void handleLeftPress() override{set_rope_gun_setting(index,rope_gun_setting(index)-1);refresh();}
    void handleRightPress() override{set_rope_gun_setting(index,rope_gun_setting(index)+1);refresh();}
    bool onConfirm() override{return true;}
};
class Action : public MenuItem<int> {
    int action;
public: Action(int a,const std::string& label):action(a){caption=label;}
    bool onConfirm() override{rope_gun_action(action);return true;}
};
class Choose : public MenuItem<int> {
    std::uint64_t id;
public: explicit Choose(std::uint64_t n):id(n){refresh();}
    void refresh(){
        const char* keys[]={"RopeGun.World","RopeGun.Ped","RopeGun.Vehicle","RopeGun.Object","RopeGun.Player"};
        const char* names[]={"World","Ped","Vehicle","Object","Player"};
        int a=rope_gun_endpoint_type(id,false),b=rope_gun_endpoint_type(id,true);enabled=a>=0&&b>=0;
        caption=std::string(id==rope_gun_selected()?"> ":"")+"#"+std::to_string(id)+"  ";
        if(enabled)caption+=tr(keys[a],names[a])+" / "+tr(keys[b],names[b])+"  "+number(rope_gun_length(id))+" m";
        else caption+=tr("RopeGun.Removed","Removed");
    }
    bool onConfirm() override{select_rope_gun_id(id);return true;}
};
class Exact : public MenuItem<int> {
public: Exact(){caption=tr("RopeGun.ExactLength","Set Exact Length (metres)");}
    bool onConfirm() override{
        std::string initial=number(rope_gun_length(rope_gun_selected()));
        keyboard_on_screen_already=true;
        std::string text=show_keyboard("FMMC_KEY_TIP8",const_cast<char*>(initial.c_str()));
        keyboard_on_screen_already=false;
        if(text.empty())return true;
        try{std::size_t used=0;double value=std::stod(text,&used);if(used!=text.size()||!set_rope_gun_length(value))throw std::invalid_argument("length");}
        catch(const std::exception&){set_status_text(tr("RopeGun.LengthRange","Rope length must be between 0.25 and 200 metres."));}
        return true;
    }
};
class ById : public MenuItem<int> {
public: ById(){caption=tr("RopeGun.ById","Select Rope By ID");}
    bool onConfirm() override{
        std::string initial=std::to_string(rope_gun_selected());keyboard_on_screen_already=true;
        std::string text=show_keyboard("FMMC_KEY_TIP8",const_cast<char*>(initial.c_str()));keyboard_on_screen_already=false;
        if(text.empty())return true;
        try{std::size_t n=0;auto id=std::stoull(text,&n);if(text[0]=='-'||n!=text.size()||!select_rope_gun_id(id))throw std::invalid_argument("id");}
        catch(const std::exception&){set_status_text(tr("RopeGun.NoSelection","No rope is selected."));}
        return true;
    }
};
std::vector<MenuItem<int>*>* active=nullptr;
void refresh(){if(active)for(auto* item:*active){if(auto* choice=dynamic_cast<Choose*>(item))choice->refresh();if(auto* setting=dynamic_cast<Setting*>(item))setting->refresh();}}
struct FrameScope {
    void(*previous)();std::vector<MenuItem<int>*>* previousItems;
    explicit FrameScope(std::vector<MenuItem<int>*>* items):previous(menu_per_frame_call),previousItems(active){active=items;set_menu_per_frame_call(refresh);}
    ~FrameScope(){active=previousItems;menu_per_frame_call=previous;}
};
}
void process_rope_gun_menu(){
    static int line=0;std::vector<MenuItem<int>*> items;
    items.push_back(new rope_menu_local::Enable());
    for(int i=0;i<6;++i)items.push_back(new rope_menu_local::Setting(i));
    items.push_back(new rope_menu_local::Exact());
    items.push_back(new rope_menu_local::Action(rope_gun::Self,tr("RopeGun.Self","Connect Pending Endpoint To Player")));
    items.push_back(new rope_menu_local::Action(rope_gun::Select,tr("RopeGun.Select","Select Rope At Crosshair")));
    items.push_back(new rope_menu_local::Action(rope_gun::DeleteSelected,tr("RopeGun.DeleteSelected","Delete Selected Rope")));
    items.push_back(new rope_menu_local::Action(rope_gun::DeleteLatest,tr("RopeGun.DeleteLatest","Delete Latest Rope")));
    items.push_back(new rope_menu_local::Action(rope_gun::DeleteAll,tr("RopeGun.DeleteAll","Delete All Ropes")));
    items.push_back(new rope_menu_local::ById());
    for(auto id:rope_gun_ids())items.push_back(new rope_menu_local::Choose(id));
    rope_menu_local::FrameScope frameScope(&items);
    draw_generic_menu<int>(items,&line,tr("RopeGun.Label","Rope Gun"),nullptr,nullptr,nullptr);
}
