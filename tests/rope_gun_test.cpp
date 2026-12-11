// Production rope controller, key adapter, menu and math with only external host bindings replaced.
#include <array>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <iostream>
#include <map>
#include <set>
#include <stdexcept>
#include <string>
#include <vector>
using Entity=int;using Ped=int;using Vehicle=int;using Object=int;using Hash=std::uint32_t;using BOOL=bool;
constexpr bool TRUE=true,FALSE=false;
constexpr int INPUT_ATTACK=24,INPUT_ATTACK2=257,INPUT_VEH_ATTACK=69,INPUT_VEH_ATTACK2=70,INPUT_VEH_PASSENGER_ATTACK=92,INPUT_VEH_FLY_ATTACK=114,INPUT_VEH_FLY_ATTACK2=331,INPUT_VEH_FLY_ATTACK_CAMERA=121;
constexpr int VK_F7=118,VK_F8=119,VK_F9=120,VK_F10=121,VK_F11=122,VK_F12=123,VK_PRIOR=33,VK_NEXT=34;
struct Vector3 {float x=0,y=0,z=0;};
struct StringPairSettingDBRow {std::string name,value;};
#include "rope_gun_policy.h"
#include "rope_gun.h"
#include "rope_gun_trace.h"
using rope_gun::Vec;
namespace host {
struct Ent {bool exists=true,dead=false,stat=false,own=false,player=false;int type=3;Hash model=7;Vec position{},velocity{};double yaw=0;Vehicle car=0;int seat=-2;};
struct Rope {bool exists=true;int a=0,b=0;Vec localA{},localB{};double length=0;bool breakable=false;std::vector<Vec> vertices;};
struct Job {int pending=0;bool hit=true;Entity entity=0;Vec position{};int status=2;};
struct Applied {Entity entity;Vec force,offset;};
std::map<int,Ent> ents;
std::map<int,Rope> ropes;
std::map<int,Job> jobs;
std::map<int,bool> controls,physical;
std::set<std::pair<int,int>> disabled;
std::vector<Applied> applied;
std::vector<std::string> logs,messages;
std::vector<std::string> diagnostics;
std::string throwNative;
void native(const char* name){if(throwNative==name)throw std::runtime_error(std::string("injected: ")+name);}
Job next;
Vec camera{0,0,1},rotation{};
Hash weapon=1001;bool weaponValid=true,menu=false,airbrake=false,placement=false,ctrl=true,shift=true,alt=false;
bool textures=true,modelLoaded=true,modelValid=true,failRope=false;
int player=1,nextEntity=100,nextRope=200,nextJob=300,anchorFail=0,anchorsMade=0,anchorsDeleted=0,ropesMade=0,ropesDeleted=0;
int textureRequests=0,modelRequests=0,modelReleases=0,shapeStarts=0,shapePolls=0,fireSuppressed=0,lengthCalls=0,attachCalls=0,lineCalls=0,vertexWait=0,vertexCount=32;
std::uint32_t time=100;double dt=0.016;
Ent& ent(int e){return ents.at(e);}
bool exists(int e){return e&&ents.count(e)&&ents.at(e).exists;}
Vec world(int e,Vec local){double c=std::cos(ent(e).yaw),s=std::sin(ent(e).yaw);return ent(e).position+Vec{local.x*c-local.y*s,local.x*s+local.y*c,local.z};}
Vec local(int e,Vec world){Vec p=world-ent(e).position;double c=std::cos(ent(e).yaw),s=std::sin(ent(e).yaw);return {p.x*c+p.y*s,-p.x*s+p.y*c,p.z};}
Vector3 v(Vec p){return {static_cast<float>(p.x),static_cast<float>(p.y),static_cast<float>(p.z)};}
}
std::string tr(const char*,const char* fallback){return fallback;}
void set_status_text(std::string s){host::messages.push_back(s);}
void write_text_to_log_file(std::string s){if(s.find("event=first-endpoint ")!=std::string::npos)host::native("first-endpoint-save");host::logs.push_back(s);}
namespace rope_trace {
void write(const std::string& line) noexcept {host::diagnostics.push_back(line);}
bool physicalLeftDown() noexcept {return host::controls[24]||host::controls[69]||host::controls[92];}
}
#include "rope_trace_hashes_under_test.cpp"
namespace MISC {int GET_GAME_TIMER(){return static_cast<int>(host::time);}float GET_FRAME_TIME(){return static_cast<float>(host::dt);}Hash GET_HASH_KEY(const char* s){return std::string(s)=="WEAPON_FLAREGUN"?1001u:3001u;}}
namespace ENTITY {
bool DOES_ENTITY_EXIST(Entity e){return host::exists(e);}Hash GET_ENTITY_MODEL(Entity e){return host::ent(e).model;}
int GET_ENTITY_TYPE(Entity e){host::native("GET_ENTITY_TYPE");return host::ent(e).type;}bool IS_ENTITY_DEAD(Entity e,bool){return host::ent(e).dead;}
bool IS_ENTITY_STATIC(Entity e){return host::ent(e).stat;}
Vector3 GET_ENTITY_COORDS(Entity e,bool){return host::v(host::ent(e).position);}Vector3 GET_ENTITY_VELOCITY(Entity e){return host::v(host::ent(e).velocity);}
Vector3 GET_OFFSET_FROM_ENTITY_GIVEN_WORLD_COORDS(Entity e,float x,float y,float z){host::native("GET_OFFSET_FROM_ENTITY_GIVEN_WORLD_COORDS");return host::v(host::local(e,{x,y,z}));}
Vector3 GET_OFFSET_FROM_ENTITY_IN_WORLD_COORDS(Entity e,float x,float y,float z){return host::v(host::world(e,{x,y,z}));}
void FREEZE_ENTITY_POSITION(Entity e,bool value){if(!host::ent(e).own||!value)throw std::runtime_error("External freeze");host::ent(e).stat=value;}
void SET_ENTITY_VISIBLE(Entity e,bool value,bool){if(!host::ent(e).own||value)throw std::runtime_error("External visibility write");}
void SET_ENTITY_COLLISION(Entity e,bool value,bool){if(!host::ent(e).own||value)throw std::runtime_error("External collision write");}
void DELETE_ENTITY(Entity* e){host::native("DELETE_ENTITY");if(!host::exists(*e)||!host::ent(*e).own)throw std::runtime_error("External entity delete");host::ent(*e).exists=false;++host::anchorsDeleted;*e=0;}
void APPLY_FORCE_TO_ENTITY(Entity e,int type,float x,float y,float z,float ox,float oy,float oz,int bone,bool localForce,bool localOffset,bool mass,bool audio,bool timeWarp){host::native("APPLY_FORCE_TO_ENTITY");
    if(!host::exists(e)||host::ent(e).stat||host::ent(e).own||type!=2||bone||localForce||localOffset||mass||audio||!timeWarp)throw std::runtime_error("Illegal force call");
    Vec f{x,y,z},o{ox,oy,oz};if(!rope_gun::finite(f)||!rope_gun::finite(o))throw std::runtime_error("Nonfinite force");host::applied.push_back({e,f,o});
}
}
namespace PED {bool IS_PED_DEAD_OR_DYING(Ped p,bool){return host::ent(p).dead;}bool IS_PED_A_PLAYER(Ped p){return host::ent(p).player;}Vehicle GET_VEHICLE_PED_IS_IN(Ped p,bool){return host::ent(p).car;}}
namespace PLAYER {Ped PLAYER_PED_ID(){return host::player;}int PLAYER_ID(){return 0;}void DISABLE_PLAYER_FIRING(int,bool v){if(!v)throw std::runtime_error("Fire enable");++host::fireSuppressed;}}
namespace VEHICLE {int GET_VEHICLE_MODEL_NUMBER_OF_SEATS(Hash){return 4;}Ped GET_PED_IN_VEHICLE_SEAT(Vehicle v,int seat,bool){for(auto& e:host::ents)if(e.second.exists&&e.second.type==1&&e.second.car==v&&e.second.seat==seat)return e.first;return 0;}}
namespace WEAPON {bool GET_CURRENT_PED_WEAPON(Ped,Hash* w,bool){host::native("GET_CURRENT_PED_WEAPON");*w=host::weapon;return host::weaponValid;}}
namespace PAD {void DISABLE_CONTROL_ACTION(int g,int c,bool v){if(v)host::disabled.insert({g,c});}bool IS_DISABLED_CONTROL_PRESSED(int,int c){return host::controls[c];}}
namespace CAMERA {Vector3 GET_GAMEPLAY_CAM_COORD(){host::native("GET_GAMEPLAY_CAM_COORD");return host::v(host::camera);}Vector3 GET_GAMEPLAY_CAM_ROT(int){return host::v(host::rotation);}}
namespace STREAMING {void REQUEST_MODEL(Hash){++host::modelRequests;}bool HAS_MODEL_LOADED(Hash){return host::modelLoaded;}bool IS_MODEL_VALID(Hash){return host::modelValid;}bool IS_MODEL_IN_CDIMAGE(Hash){return host::modelValid;}void SET_MODEL_AS_NO_LONGER_NEEDED(Hash){++host::modelReleases;}}
namespace OBJECT {Object CREATE_OBJECT_NO_OFFSET(Hash model,float x,float y,float z,bool network,bool script,bool dynamic,int){host::native("CREATE_OBJECT_NO_OFFSET");
    if(network||script||dynamic)throw std::runtime_error("Unexpected anchor flags");++host::anchorsMade;
    if(host::anchorsMade==host::anchorFail)return 0;
    int id=++host::nextEntity;auto& e=host::ents[id];e.model=model;e.position={x,y,z};e.own=true;return id;
}}
namespace PHYSICS {
bool ROPE_ARE_TEXTURES_LOADED(){return host::textures;}void ROPE_LOAD_TEXTURES(){++host::textureRequests;}
int ADD_ROPE(float,float,float,float,float,float,float maximum,int type,float initial,float minimum,float rate,bool ppu,bool collision,bool lock,float multiplier,bool breakable,void* unknown){host::native("ADD_ROPE");
    if(maximum!=200||type!=4||minimum!=0.25f||rate!=0||ppu||collision||lock||multiplier!=1||unknown)throw std::runtime_error("Invalid rope args");
    ++host::ropesMade;if(host::failRope)return 0;int id=++host::nextRope;host::ropes[id].length=initial;host::ropes[id].breakable=breakable;return id;
}
bool DOES_ROPE_EXIST(int* r){return *r&&host::ropes.count(*r)&&host::ropes.at(*r).exists;}
void DELETE_ROPE(int* r){host::native("DELETE_ROPE");if(!DOES_ROPE_EXIST(r))throw std::runtime_error("Duplicate rope delete");host::ropes.at(*r).exists=false;*r=0;++host::ropesDeleted;}
void ATTACH_ENTITIES_TO_ROPE(int r,int a,int b,float ax,float ay,float az,float bx,float by,float bz,float length,bool p10,bool p11,void* boneA,void* boneB){host::native("ATTACH_ENTITIES_TO_ROPE");
    if(!DOES_ROPE_EXIST(&r)||!host::exists(a)||!host::exists(b)||p10||p11||boneA||boneB)throw std::runtime_error("Invalid attach");
    auto& rope=host::ropes.at(r);rope.a=a;rope.b=b;rope.localA=host::local(a,{ax,ay,az});rope.localB=host::local(b,{bx,by,bz});rope.length=length;++host::attachCalls;
}
void ROPE_FORCE_LENGTH(int r,float length){host::native("ROPE_FORCE_LENGTH");if(!DOES_ROPE_EXIST(&r)||length<0.25f||length>200||!std::isfinite(length))throw std::runtime_error("Invalid length");host::ropes.at(r).length=length;++host::lengthCalls;}
int GET_ROPE_VERTEX_COUNT(int r){host::native("GET_ROPE_VERTEX_COUNT");if(!DOES_ROPE_EXIST(&r))throw std::runtime_error("Invalid vertex query");if(host::vertexWait>0){--host::vertexWait;return 0;}auto& v=host::ropes.at(r).vertices;return v.empty()?host::vertexCount:static_cast<int>(v.size());}
Vector3 GET_ROPE_VERTEX_COORD(int r,int i){auto& v=host::ropes.at(r);if(!v.vertices.empty())return host::v(v.vertices.at(i));Vec a=host::world(v.a,v.localA),b=host::world(v.b,v.localB);return host::v(a+(b-a)*(static_cast<double>(i)/(host::vertexCount-1)));}
}
namespace SHAPETEST {
int START_SHAPE_TEST_LOS_PROBE(float,float,float,float,float,float,int flags,Entity excluded,int options){host::native("START_SHAPE_TEST_LOS_PROBE");
    if(!host::jobs.empty()||flags!=31||excluded!=host::player||options!=0)throw std::runtime_error("Unbounded or invalid probe");
    int id=++host::nextJob;host::jobs[id]=host::next;++host::shapeStarts;return id;
}
int GET_SHAPE_TEST_RESULT(int id,BOOL* hit,Vector3* end,Vector3*,Entity* e){host::native("GET_SHAPE_TEST_RESULT");
    auto& j=host::jobs.at(id);++host::shapePolls;
    if(j.pending>0){--j.pending;*hit=true;*end={NAN,NAN,NAN};*e=9999;return 1;}
    *hit=j.hit;*end=host::v(j.position);*e=j.entity;int status=j.status;host::jobs.erase(id);return status;
}
}
namespace GRAPHICS {void DRAW_LINE(float,float,float,float,float,float,int,int,int,int){host::native("DRAW_LINE");++host::lineCalls;}}
class KeyConfig {public:explicit KeyConfig(int code):keyCode(code){}int keyCode;bool modCtrl=false,modAlt=false,modShift=false;inline static const std::string KEY_HOT_1="hotkey_1",KEY_HOT_2="hotkey_2",KEY_HOT_3="hotkey_3",KEY_HOT_4="hotkey_4",KEY_HOT_5="hotkey_5",KEY_HOT_6="hotkey_6",KEY_HOT_7="hotkey_7",KEY_HOT_8="hotkey_8",KEY_HOT_9="hotkey_9";};
class KeyInputConfig {public:std::map<std::string,KeyConfig*> keyConfigs;KeyConfig* get_key(std::string name){auto i=keyConfigs.find(name);return i==keyConfigs.end()?nullptr:i->second;}~KeyInputConfig(){for(auto& p:keyConfigs)delete p.second;}};
struct TrainerConfig {KeyInputConfig keys;KeyInputConfig* get_key_config(){return &keys;}};
TrainerConfig config;
constexpr int CONTROLLER_BUTTON_NONE=-1;
struct ControllerBind {int primary=-1,secondary=-1;};
std::map<std::string,ControllerBind> controller_binds;
bool featureControllerIgnoreInTrainer=false;
TrainerConfig* get_config(){return &config;}
int functionIDs[9]={};bool keyboard_on_screen_already=false;
bool IsKeyDown(std::string name){auto k=config.keys.get_key(name);return k&&k->keyCode&&host::physical[k->keyCode]&&(!k->modCtrl||host::ctrl)&&(!k->modShift||host::shift)&&(!k->modAlt||host::alt);}
bool is_bind_disabled_pressed(const std::string& name,int slot=1){if(featureControllerIgnoreInTrainer)return false;auto b=controller_binds.find(name);if(b==controller_binds.end())return false;int key=slot==2?b->second.secondary:b->second.primary;return key!=CONTROLLER_BUTTON_NONE&&host::controls[key];}
bool is_bind_pressed(const std::string& name,int slot=1){return is_bind_disabled_pressed(name,slot);}
bool is_menu_showing(){return host::menu;}bool is_in_airbrake_mode(){return host::airbrake;}bool is_in_prop_placement_mode(){return host::placement;}
template<class T>class MenuItem {public:std::string caption;bool enabled=true;virtual ~MenuItem()=default;virtual bool onConfirm(){return false;}virtual bool isAbsorbingLeftAndRightEvents(){return false;}virtual void handleLeftPress(){}virtual void handleRightPress(){}};
template<class T>class ToggleMenuItem:public MenuItem<T>{public:bool* toggleValue=nullptr;};
std::vector<MenuItem<int>*> menuItems;
void(*menu_per_frame_call)()=nullptr;
void set_menu_per_frame_call(void(*callback)()){menu_per_frame_call=callback;}
template<class T>bool draw_generic_menu(std::vector<MenuItem<T>*> items,int*,std::string,void*,void*,void*){menuItems.assign(items.begin(),items.end());if(menu_per_frame_call)menu_per_frame_call();return false;}
std::string keyboardText;
std::string show_keyboard(const char*,char*){return keyboardText;}
#include "rope_gun_under_test.cpp"
#include "rope_gun_keys_under_test.cpp"
#include "rope_gun_menu_under_test.cpp"
int checks=0;
#define CHECK(v) do{++checks;if(!(v))throw std::runtime_error(std::string(__func__)+":"+std::to_string(__LINE__)+": " #v);}while(false)
bool near(double a,double b,double eps=1e-4){return std::fabs(a-b)<eps;}
void frame(std::uint32_t ms=16,bool offline=true){host::time+=ms;update_rope_gun(offline);}
void setup(){
    host::throwNative.clear();rope_trace::state={};host::diagnostics.clear();
    reset_rope_gun();for(auto* item:menuItems)delete item;menuItems.clear();
    host::ents.clear();host::ropes.clear();host::jobs.clear();host::controls.clear();host::physical.clear();host::applied.clear();host::disabled.clear();host::logs.clear();host::messages.clear();
    for(auto& k:config.keys.keyConfigs)delete k.second;config.keys.keyConfigs.clear();install_rope_key_defaults(&config.keys);
    for(int i=0;i<9;++i){functionIDs[i]=0;config.keys.keyConfigs["hotkey_"+std::to_string(i+1)]=new KeyConfig(0);}
    controller_binds.clear();for(const char* name:rope_keys_local::controllerNames)controller_binds[name]={};featureControllerIgnoreInTrainer=false;
    host::ents[1].type=1;host::ents[1].player=true;host::ents[2].type=2;host::ents[2].position={0,10,0};host::ents[3].position={0,20,0};
    host::player=1;host::weapon=1001;host::weaponValid=true;host::menu=host::airbrake=host::placement=false;keyboard_on_screen_already=false;
    host::ctrl=host::shift=true;host::alt=false;host::textures=host::modelLoaded=host::modelValid=true;host::failRope=false;
    host::time=100;host::dt=.016;host::camera={0,0,1};host::rotation={};host::next={};
    host::anchorFail=host::anchorsMade=host::anchorsDeleted=host::ropesMade=host::ropesDeleted=0;
    host::textureRequests=host::modelRequests=host::modelReleases=host::shapeStarts=host::shapePolls=host::fireSuppressed=host::lengthCalls=host::attachCalls=host::lineCalls=host::vertexWait=0;host::vertexCount=32;
    using namespace rope_gun_local;probe={};creation={};owner=0;ownerModel=0;lastWeapon=0;lastVehicle=0;lastKeys=0;lastEnabled=false;lastAlive=false;lastBlocked=true;lastOffline=true;
    set_rope_gun(true);frame();frame();
}
void shoot(Entity e,Vec p){host::next={0,true,e,p,2};host::controls[24]=true;frame();frame();host::controls[24]=false;frame();}
void pair(Entity a=2,Entity b=3){shoot(a,a?host::ents[a].position:Vec{0,10,0});shoot(b,b?host::ents[b].position:Vec{0,20,0});}
void key(int action,bool down){host::physical[rope_keys_local::defaults[action]]=down;frame();}
void selfQueryRegressionTests(){
    // A first shot, second shot and selection query must all own the connection window.
    for(int query:{1,2,0}){
        setup();if(query)shoot(0,{0,10,0});
        host::next={3,query!=2,2,{0,20,0},2};
        if(query==2)key(rope_gun::Select,true);else{host::controls[24]=true;frame();}
        int handle=rope_gun_local::probe.handle,starts=host::shapeStarts;auto generation=rope_gun_local::epoch;
        CHECK(handle!=0);CHECK(host::jobs.size()==1);
        key(rope_gun::Self,true);
        CHECK(rope_gun_ids().empty());CHECK(!rope_gun_local::creation.active);
        CHECK(rope_gun_local::hasPending==(query!=0));CHECK(rope_gun_local::probe.handle==handle);CHECK(rope_gun_local::epoch==generation);
        CHECK(host::anchorsMade==0);CHECK(host::modelRequests==0);CHECK(host::textureRequests==0);
        CHECK(host::messages.back()=="A rope query or creation is already in progress.");
        host::controls[24]=false;
        for(int i=0;i<6;++i)frame();
        CHECK(host::jobs.empty());CHECK(rope_gun_local::probe.handle==0);CHECK(host::shapeStarts==starts);
        if(query==1){
            CHECK(rope_gun_ids().size()==1);CHECK(!rope_gun_local::hasPending);
            CHECK(rope_gun_local::records[0].a.world);CHECK(rope_gun_local::records[0].b.entity==2);
        }else{
            CHECK(rope_gun_ids().empty());CHECK(rope_gun_local::hasPending);
            CHECK(rope_gun_local::pending.world==(query==2));
            key(rope_gun::Self,false);key(rope_gun::Self,true);
            CHECK(rope_gun_ids().size()==1);CHECK(rope_gun_local::records[0].b.player);CHECK(!rope_gun_local::hasPending);
        }
    }
    // Opening the menu invalidates the query but must still wait for its handle to drain.
    setup();shoot(0,{0,10,0});host::next={3,true,3,{0,20,0},2};host::controls[24]=true;frame();
    host::menu=true;frame();process_rope_gun_menu();menuItems[8]->onConfirm();
    CHECK(rope_gun_ids().empty());CHECK(rope_gun_local::hasPending);CHECK(host::anchorsMade==0);
    CHECK(rope_gun_local::probe.handle!=0);CHECK(host::messages.back()=="A rope query or creation is already in progress.");
    for(int i=0;i<5;++i)frame();
    CHECK(host::jobs.empty());CHECK(rope_gun_ids().empty());CHECK(rope_gun_local::hasPending);
    menuItems[8]->onConfirm();CHECK(rope_gun_ids().size()==1);CHECK(rope_gun_local::records[0].b.player);CHECK(!rope_gun_local::hasPending);
    // Expiry does not release ownership of the still-pending engine query either.
    setup();shoot(0,{0,10,0});host::next={3,true,3,{0,20,0},2};host::controls[24]=true;frame();frame(2000);
    CHECK(rope_gun_local::probe.expired);rope_gun_action(rope_gun::Self);
    CHECK(rope_gun_ids().empty());CHECK(rope_gun_local::hasPending);CHECK(host::anchorsMade==0);
    CHECK(host::messages.back()=="A rope query or creation is already in progress.");
    for(int i=0;i<5;++i)frame();
    CHECK(host::jobs.empty());CHECK(rope_gun_ids().empty());CHECK(rope_gun_local::hasPending);
    rope_gun_action(rope_gun::Self);CHECK(rope_gun_ids().size()==1);CHECK(rope_gun_local::records[0].b.player);CHECK(!rope_gun_local::hasPending);
}
void capacityCancellationRegressionTests(){
    for(int capacity:{1,20,64})for(bool world:{true,false}){
        setup();if(capacity!=20)set_rope_gun_setting(2,capacity);
        for(int i=0;i<capacity;++i)pair(0,0);
        auto ids=rope_gun_ids();auto selected=rope_gun_selected();
        CHECK(static_cast<int>(ids.size())==capacity);
        int made=host::ropesMade,anchors=host::anchorsMade,models=host::modelRequests,textures=host::textureRequests;
        shoot(world?0:2,{1,10,0});CHECK(rope_gun_local::hasPending);
        // A different point, or another entity at that point, still cannot create at capacity.
        shoot(world?0:3,world?Vec{1.5,10,0}:Vec{1,10,0});
        CHECK(rope_gun_local::hasPending);CHECK(rope_gun_ids()==ids);CHECK(!rope_gun_local::creation.active);
        if(!world){host::ents[2].position={5,10,0};host::ents[2].yaw=1.57079632679;frame();}
        // Entity cancellation compares the original local attachment after it moves/rotates.
        shoot(world?0:2,world?Vec{1.125,10,0}:Vec{5,11.125,0});
        CHECK(!rope_gun_local::hasPending);CHECK(!rope_gun_local::creation.active);CHECK(rope_gun_ids()==ids);CHECK(rope_gun_selected()==selected);
        CHECK(host::ropesMade==made);CHECK(host::anchorsMade==anchors);CHECK(host::modelRequests==models);CHECK(host::textureRequests==textures);
        CHECK(host::ropesDeleted==0);CHECK(host::anchorsDeleted==0);
    }
    // Reordering cancellation must not disturb an already-started creation transaction.
    setup();host::textures=false;pair(0,0);auto started=rope_gun_local::creation.started;
    CHECK(rope_gun_local::creation.active);rope_gun_action(rope_gun::Self);
    CHECK(rope_gun_local::creation.active);CHECK(rope_gun_local::creation.started==started);CHECK(rope_gun_local::hasPending);
    host::textures=true;frame();CHECK(rope_gun_ids().size()==1);CHECK(!rope_gun_local::hasPending);
}
void seatContextRegressionTests(){
    // Passenger-to-passenger changes share the same attack alias; seat identity must still reset it.
    for(auto seats:std::array<std::array<int,2>,3>{{{{0,1}},{{-1,0}},{{0,-1}}}}){
        setup();pair(0,0);auto ids=rope_gun_ids();auto selected=rope_gun_selected();
        host::ents[1].car=2;host::ents[1].seat=seats[0];frame();frame();
        int before=seats[0]==-1?69:92,after=seats[1]==-1?69:92;
        host::next={0,true,0,{1,10,0},2};host::controls[before]=true;frame();frame();host::controls[before]=false;frame();
        CHECK(rope_gun_local::hasPending);
        host::next={1,true,3,{0,20,0},2};host::controls[before]=true;frame();int starts=host::shapeStarts;
        host::ents[1].seat=seats[1];host::controls[69]=host::controls[70]=host::controls[92]=true;frame();frame();
        CHECK(!rope_gun_local::hasPending);CHECK(!rope_gun_local::creation.active);CHECK(host::jobs.empty());
        CHECK(rope_gun_ids()==ids);CHECK(rope_gun_selected()==selected);CHECK(host::ropesMade==1);CHECK(host::anchorsMade==2);
        for(int i=0;i<3;++i)frame();CHECK(host::shapeStarts==starts);CHECK(!rope_gun_local::hasPending);
        host::controls[69]=host::controls[70]=host::controls[92]=false;frame();
        host::next={0,true,3,{0,20,0},2};host::controls[after]=true;frame();frame();
        CHECK(host::shapeStarts==starts+1);CHECK(rope_gun_local::hasPending);CHECK(rope_gun_local::pending.entity==3);
        CHECK(rope_gun_ids()==ids);CHECK(host::ropesDeleted==0);CHECK(host::anchorsDeleted==0);
    }
    // The same context transition consumes discrete presses and gates held continuous controls.
    setup();pair(0,0);auto ids=rope_gun_ids();host::ents[1].car=2;host::ents[1].seat=0;frame();frame();
    host::next={0,true,0,{1,10,0},2};host::controls[92]=true;frame();frame();host::controls[92]=false;frame();
    CHECK(rope_gun_local::hasPending);host::ents[1].seat=1;key(rope_gun::Self,true);
    CHECK(rope_gun_ids()==ids);CHECK(!rope_gun_local::hasPending);CHECK(host::ropesMade==1);CHECK(host::anchorsMade==2);
    for(int action:{rope_gun::Tighten,rope_gun::Loosen}){
        setup();pair(0,0);auto rope=rope_gun_selected();host::ents[1].car=2;host::ents[1].seat=0;frame();frame();
        key(action,true);double length=rope_gun_length(rope);host::ents[1].seat=1;frame();frame();
        CHECK(near(rope_gun_length(rope),length));CHECK(rope_gun_selected()==rope);CHECK(host::ropesDeleted==0);
        key(action,false);key(action,true);CHECK(!near(rope_gun_length(rope),length));
    }
}
void creationTests(){
    setup();shoot(2,{1,10,0});CHECK(rope_gun_local::hasPending);CHECK(rope_gun_ids().empty());CHECK(host::anchorsMade==0);
    shoot(3,{0,20,0});CHECK(rope_gun_ids().size()==1);CHECK(host::ropesMade==1);CHECK(host::attachCalls==1);CHECK(!rope_gun_local::hasPending);
    CHECK(near(rope_gun_length(rope_gun_selected()),std::sqrt(101.0)));CHECK(host::anchorsMade==0);CHECK(host::modelRequests==0);
    auto id=rope_gun_selected();host::ents[2].position={5,10,0};host::ents[2].yaw=1.57079632679;frame();
    CHECK(near(rope_gun_local::point(rope_gun_local::records[0].a).x,5));CHECK(near(rope_gun_local::point(rope_gun_local::records[0].a).y,11));CHECK(rope_gun_selected()==id);
    clear_rope_gun("test");clear_rope_gun("test");CHECK(host::ropesDeleted==1);CHECK(host::anchorsDeleted==0);CHECK(host::ents[2].exists);
    setup();pair(0,0);CHECK(rope_gun_ids().size()==1);CHECK(host::anchorsMade==2);CHECK(host::modelRequests==1);CHECK(host::modelReleases==1);CHECK(host::applied.empty());
    clear_rope_gun("test");CHECK(host::anchorsDeleted==2);CHECK(host::ropesDeleted==1);
    setup();pair(2,0);CHECK(host::anchorsMade==1);CHECK(host::modelReleases==1);clear_rope_gun("test");CHECK(host::anchorsDeleted==1);
    for(int failure=0;failure<6;++failure){
        setup();host::anchorFail=failure==0?1:(failure==1?2:0);host::failRope=failure==2;host::modelValid=failure!=3;host::vertexCount=failure==4?100:32;host::vertexWait=failure==5?100:0;
        pair(0,0);if(failure==5)frame(2000);
        CHECK(rope_gun_ids().empty());CHECK(!rope_gun_local::creation.active);CHECK(rope_gun_local::hasPending);
        int surviving=0;for(const auto& e:host::ents)if(e.second.own&&e.second.exists)++surviving;CHECK(surviving==0);
        CHECK(host::modelReleases==host::modelRequests);
    }
    setup();host::textures=false;pair();CHECK(rope_gun_local::creation.active);CHECK(host::textureRequests==1);CHECK(host::ropesMade==0);
    frame();CHECK(host::textureRequests==1);host::textures=true;frame();CHECK(rope_gun_ids().size()==1);CHECK(host::ropesMade==1);
    setup();host::modelLoaded=false;pair(0,0);CHECK(host::anchorsMade==0);frame();CHECK(host::modelRequests==1);host::modelLoaded=true;frame();CHECK(rope_gun_ids().size()==1);CHECK(host::anchorsMade==2);
    setup();host::vertexWait=10;pair(0,0);CHECK(rope_gun_local::creation.created);host::ents[rope_gun_local::creation.record.aa.entity].exists=false;frame();CHECK(rope_gun_ids().empty());CHECK(!rope_gun_local::creation.active);CHECK(host::anchorsDeleted==1);CHECK(host::ropesDeleted==1);
    setup();host::modelLoaded=false;pair(0,0);host::ents[1].dead=true;frame();CHECK(!rope_gun_local::creation.active);CHECK(host::modelReleases==1);host::modelLoaded=true;frame();CHECK(host::ropesMade==0);
    setup();host::textures=false;pair();frame(2000);CHECK(!rope_gun_local::creation.active);host::textures=true;frame();CHECK(host::ropesMade==0);
    setup();host::modelLoaded=false;pair(2,0);host::ents[2].position={0,500,0};host::modelLoaded=true;frame();CHECK(rope_gun_ids().empty());CHECK(host::anchorsMade==0);
    setup();shoot(0,{0,10,0});shoot(0,{0.1,10,0});CHECK(!rope_gun_local::hasPending);CHECK(host::ropesMade==0);
    setup();shoot(2,{0,10,0});shoot(2,{1,10,0});CHECK(rope_gun_ids().size()==1);CHECK(host::applied.empty());
    setup();pair();pair();CHECK(rope_gun_ids().size()==2);CHECK(rope_gun_ids()[0]!=rope_gun_ids()[1]);
    setup();pair();pair();host::textures=false;pair();CHECK(rope_gun_local::creation.active);set_rope_gun_setting(2,1);host::textures=true;frame();CHECK(!rope_gun_local::creation.active);CHECK(rope_gun_ids().size()==2);CHECK(host::ropesMade==2);CHECK(rope_gun_local::hasPending);
    setup();host::ents[3].position=host::ents[2].position;pair();CHECK(rope_gun_local::hasPending);CHECK(rope_gun_ids().empty());
    setup();host::ropes[999].exists=true;pair(0,0);clear_rope_gun("owned-only");CHECK(host::ropes.at(999).exists);CHECK(host::ents[2].exists);CHECK(host::anchorsDeleted==2);
    setup();host::textures=false;pair();host::textures=true;frame();CHECK(rope_gun_ids().size()==1);host::textures=false;pair();CHECK(host::textureRequests==2);host::textures=true;frame();CHECK(rope_gun_ids().size()==2);
}
void inputAndProbeTests(){
    setup();set_rope_gun(false);int suppress=host::fireSuppressed;host::controls[24]=true;frame();CHECK(host::shapeStarts==0);CHECK(host::fireSuppressed==suppress);
    setup();host::weapon=999;frame();host::controls[24]=true;frame();CHECK(host::shapeStarts==0);CHECK(host::fireSuppressed==2);
    setup();host::next.hit=false;host::controls[24]=true;frame();frame();CHECK(!rope_gun_local::hasPending);CHECK(host::ropesMade==0);
    for(int i=0;i<5;++i)frame();CHECK(host::shapeStarts==1);CHECK(host::fireSuppressed>0);
    for(int g=0;g<3;++g)for(int c:{24,257,69,70,92,114,331,121})CHECK(host::disabled.count({g,c})==1);
    setup();host::next={4,true,2,{0,10,0},2};host::controls[24]=true;frame();frame();CHECK(!rope_gun_local::hasPending);CHECK(host::jobs.size()==1);
    host::controls[24]=false;frame();host::controls[24]=true;frame();CHECK(host::shapeStarts==1);frame();frame();CHECK(rope_gun_local::hasPending);CHECK(host::jobs.empty());
    for(int fault=0;fault<7;++fault){
        setup();host::next={2,true,2,{0,10,0},2};host::controls[24]=true;frame();
        if(fault==0)host::weapon=999;if(fault==1)set_rope_gun(false);if(fault==2)host::ents[1].dead=true;if(fault==3)host::menu=true;
        if(fault==4){host::ents[4].type=1;host::ents[4].player=true;host::player=4;}if(fault==5)config.keys.get_key("rope_self")->keyCode=222;if(fault==6)host::ents[2].exists=false;
        frame();frame();frame();CHECK(!rope_gun_local::hasPending);CHECK(host::ropesMade==0);CHECK(host::jobs.empty());
    }
    setup();host::next={50,true,2,{0,10,0},2};host::controls[24]=true;frame();frame(2000);CHECK(rope_gun_local::probe.expired);
    for(int i=0;i<3;++i){host::controls[24]=false;frame();host::controls[24]=true;frame();}CHECK(host::shapeStarts==1);
    for(int i=0;i<55;++i)frame();CHECK(host::jobs.empty());CHECK(!rope_gun_local::hasPending);
    setup();host::next={0,true,99,{0,10,0},2};host::controls[24]=true;frame();frame();CHECK(!rope_gun_local::hasPending);CHECK(host::anchorsMade==0);
    setup();host::next={0,true,0,{NAN,0,0},2};host::controls[24]=true;frame();frame();CHECK(!rope_gun_local::hasPending);
    setup();host::next={0,true,2,{0,10,0},0};host::controls[24]=true;frame();frame();CHECK(!rope_gun_local::hasPending);
    setup();host::controls[24]=true;host::menu=true;frame();host::menu=false;frame();frame();CHECK(host::shapeStarts==0);host::controls[24]=false;frame();host::controls[24]=true;frame();CHECK(host::shapeStarts==1);
    setup();host::ents[1].car=2;host::ents[1].seat=0;frame();frame();host::next={0,true,3,{0,20,0},2};host::controls[92]=true;frame();frame();CHECK(rope_gun_local::hasPending);CHECK(host::shapeStarts==1);
    setup();host::ents[1].car=2;host::ents[1].seat=-1;frame();frame();host::controls[24]=true;frame();CHECK(host::shapeStarts==0);host::controls[69]=true;frame();frame();CHECK(rope_gun_local::hasPending);
}
void registryAndLengthTests(){
    setup();set_rope_gun_setting(2,1);pair();pair();CHECK(rope_gun_ids().size()==1);CHECK(host::ropesMade==1);CHECK(rope_gun_local::hasPending);
    setup();pair();pair();auto ids=rope_gun_ids();set_rope_gun_setting(2,1);CHECK(rope_gun_ids().size()==2);CHECK(select_rope_gun_id(ids[0]));
    CHECK(set_rope_gun_length(3));CHECK(near(rope_gun_length(ids[0]),3));CHECK(near(rope_gun_length(ids[1]),10));int lengths=host::lengthCalls;CHECK(set_rope_gun_length(3));CHECK(host::lengthCalls==lengths);
    set_rope_gun_setting(5,1);CHECK(set_rope_gun_length(5));CHECK(near(rope_gun_length(ids[1]),5));
    CHECK(!set_rope_gun_length(NAN));CHECK(!set_rope_gun_length(0));CHECK(!set_rope_gun_length(201));
    set_rope_gun_setting(5,0);rope_gun_action(rope_gun::DeleteSelected);CHECK(rope_gun_ids().size()==1);CHECK(rope_gun_selected()==0);CHECK(!set_rope_gun_length(4));
    rope_gun_action(rope_gun::DeleteLatest);CHECK(rope_gun_ids().empty());rope_gun_action(rope_gun::DeleteAll);CHECK(host::ropesDeleted==2);
    setup();pair();auto id=rope_gun_selected();host::weapon=999;frame();frame();double before=rope_gun_length(id);key(rope_gun::Tighten,true);frame();CHECK(rope_gun_length(id)<before);
    key(rope_gun::Tighten,false);double after=rope_gun_length(id);frame();CHECK(near(rope_gun_length(id),after));
    key(rope_gun::Tighten,true);key(rope_gun::Loosen,true);after=rope_gun_length(id);frame();CHECK(near(rope_gun_length(id),after));
    host::menu=true;frame();host::menu=false;frame();frame();CHECK(near(rope_gun_length(id),after));key(rope_gun::Tighten,false);key(rope_gun::Loosen,false);
    config.keys.get_key("rope_tighten")->keyCode=200;frame();frame();host::physical[VK_F7]=true;frame();CHECK(near(rope_gun_length(id),after));host::physical[200]=true;frame();CHECK(rope_gun_length(id)<after);
    setup();pair();auto current=rope_gun_selected();config.keys.get_key("rope_tighten")->keyCode=0;config.keys.get_key("hotkey_1")->keyCode=210;functionIDs[0]=166;frame();frame();host::physical[210]=true;frame();CHECK(rope_gun_length(current)<10);
    setup();CHECK(rope_gun_setting(0)==1);CHECK(rope_gun_setting(1)==1);CHECK(rope_gun_setting(2)==20);CHECK(rope_gun_setting(3)==3);CHECK(rope_gun_setting(4)==15);
    set_rope_gun_setting(2,100);CHECK(rope_gun_setting(2)==64);set_rope_gun_setting(2,0);CHECK(rope_gun_setting(2)==1);
    std::vector<StringPairSettingDBRow> rows={{"rope_gun_2","999"},{"rope_gun_3","nan"},{"rope_gun_4","2junk"},{"rope_gun_0","0"},{"unrelated","1"}};
    load_rope_gun_settings(&rows);CHECK(rope_gun_setting(2)==64);CHECK(rope_gun_setting(3)==3);CHECK(rope_gun_setting(4)==15);CHECK(rope_gun_setting(0)==0);
    rows.clear();add_rope_gun_settings(&rows);CHECK(rows.size()==6);for(const auto& row:rows)CHECK(row.value.find("entity")==std::string::npos);
    setup();shoot(0,{0,10,0});key(rope_gun::Self,true);CHECK(rope_gun_ids().size()==1);CHECK(rope_gun_local::records[0].b.entity==1);CHECK(host::anchorsMade==1);
    setup();shoot(0,{0,10,0});host::menu=true;frame();CHECK(rope_gun_local::hasPending);process_rope_gun_menu();menuItems[8]->onConfirm();CHECK(rope_gun_ids().size()==1);CHECK(rope_gun_local::records[0].b.entity==1);
    setup();key(rope_gun::Self,true);CHECK(rope_gun_ids().empty());CHECK(host::anchorsMade==0);
    setup();controller_binds["KEY_ROPE_SELF"]={50,51};frame();frame();shoot(0,{0,10,0});host::controls[50]=true;frame();CHECK(rope_gun_ids().empty());host::controls[51]=true;frame();CHECK(rope_gun_ids().size()==1);
    setup();controller_binds["KEY_ROPE_SELF"]={50,51};featureControllerIgnoreInTrainer=true;frame();frame();shoot(0,{0,10,0});host::controls[50]=host::controls[51]=true;frame();CHECK(rope_gun_ids().empty());CHECK(rope_gun_local::hasPending);
    for(int capacity:{20,64}){
        setup();set_rope_gun_setting(2,capacity);for(int i=0;i<capacity;++i)pair();
        auto capacityIds=rope_gun_ids();CHECK(static_cast<int>(capacityIds.size())==capacity);CHECK(host::ropesMade==capacity);
        pair();CHECK(rope_gun_ids()==capacityIds);CHECK(host::ropesMade==capacity);CHECK(rope_gun_local::hasPending);
        set_rope_gun_setting(2,1);CHECK(rope_gun_ids()==capacityIds);clear_rope_gun("capacity-test");CHECK(host::ropesDeleted==capacity);
    }
}
void forceTests(){
    using namespace rope_gun;
    auto f=tension({0,0,0},{0,20,0},{},{},10,100,10,5000);CHECK(near(f.magnitude,1000));CHECK(near(f.a.y,-f.b.y));
    CHECK(near(tension({},{0,10,0},{},{0,100,0},10,100,10,5000).magnitude,0));
    CHECK(near(tension({},{0,11,0},{},{0,3,0},10,100,10,5000).magnitude,130));
    CHECK(near(tension({},{0,11,0},{},{0,-30,0},10,100,10,5000).magnitude,0));
    CHECK(near(tension({},{0,100,0},{},{},1,100,10,500).magnitude,500));
    CHECK(near(tension({NAN,0,0},{},{},{},1,100,10,500).magnitude,0));CHECK(near(tension({},{0,20,0},{},{INFINITY,0,0},1,100,10,500).magnitude,0));
    CHECK(near(tension({},{0,20,0},{},{},1,INFINITY,10,500).magnitude,0));CHECK(near(frameStep(NAN),0));CHECK(near(frameStep(-1),0));CHECK(near(frameStep(100),.05));
    CHECK(near(adjust(10,15,.01,-1),9.85));CHECK(near(adjust(.3,15,1,-1),.25));CHECK(near(adjust(199.9,15,1,1),200));
    double at60=30,at120=30;for(int i=0;i<60;++i)at60=adjust(at60,15,1.0/60,-1);for(int i=0;i<120;++i)at120=adjust(at120,15,1.0/120,-1);CHECK(near(at60,at120));CHECK(near(at60,15));
    setup();pair();CHECK(host::applied.empty());CHECK(set_rope_gun_length(1));host::applied.clear();frame();CHECK(host::applied.size()==2);CHECK(host::applied[0].entity==2);CHECK(host::applied[1].entity==3);CHECK(near(host::applied[0].force.y,-host::applied[1].force.y));
    host::ents[2].stat=true;host::applied.clear();frame();CHECK(host::applied.size()==1);CHECK(host::applied[0].entity==3);
    host::ents[3].stat=true;host::applied.clear();frame();CHECK(host::applied.empty());
    host::ents[2].stat=host::ents[3].stat=false;set_rope_gun_setting(0,0);host::applied.clear();frame();CHECK(host::applied.empty());
    set_rope_gun_setting(0,1);host::ents[2].velocity={NAN,0,0};frame();CHECK(host::applied.empty());host::ents[2].velocity={};host::dt=0;frame();CHECK(host::applied.empty());
    setup();set_rope_gun_setting(2,64);for(int i=0;i<8;++i)pair();set_rope_gun_setting(5,1);CHECK(set_rope_gun_length(1));host::applied.clear();frame();
    std::map<int,double> total;for(auto& p:host::applied)total[p.entity]+=norm(p.force);CHECK(total.size()==2);CHECK(total[2]<=72000.01);CHECK(total[3]<=72000.01);CHECK(host::applied.size()==16);
    for(std::size_t i=0;i<host::applied.size();i+=2)CHECK(norm(host::applied[i].force+host::applied[i+1].force)<1e-5);
    // Opposing ropes still consume magnitude budget, even when their net force cancels.
    setup();host::ents[4].position={0,0,0};for(int i=0;i<4;++i){pair();pair(2,4);}set_rope_gun_setting(5,1);set_rope_gun_length(1);host::applied.clear();frame();
    double magnitude=0;Vec net{};for(auto& p:host::applied)if(p.entity==2){magnitude+=norm(p.force);net=net+p.force;}CHECK(magnitude<=72000.01);CHECK(norm(net)<1e-4);CHECK(magnitude>0);
}
void selectionAndLifecycleTests(){
    setup();pair();pair();auto ids=rope_gun_ids();auto& r=rope_gun_local::records[0];host::ropes.at(r.rope).vertices={{-1,5,1},{1,5,1},{1,20,1}};
    host::next={0,false,0,{},2};key(rope_gun::Select,true);frame();CHECK(rope_gun_selected()==ids[0]);CHECK(host::lineCalls>0);
    key(rope_gun::Select,false);host::next={0,true,0,{0,3,1},2};key(rope_gun::Select,true);frame();CHECK(rope_gun_selected()==0);
    CHECK(select_rope_gun_id(ids[1]));rope_gun_action(rope_gun::DeleteLatest);CHECK(rope_gun_selected()==0);CHECK(rope_gun_ids().size()==1);
    setup();pair();host::next={1,false,0,{},2};key(rope_gun::Select,true);host::ropes.at(rope_gun_local::records[0].rope).exists=false;frame();frame();CHECK(rope_gun_ids().empty());CHECK(rope_gun_selected()==0);CHECK(host::jobs.empty());
    for(int fault=0;fault<7;++fault){
        setup();pair(2,0);
        if(fault==0)host::ents[2].exists=false;if(fault==1)host::ents[2].model=999;if(fault==2)host::ents[2].dead=true;
        if(fault==3)host::ropes.at(rope_gun_local::records[0].rope).exists=false;if(fault==4)host::ents[2].position={INFINITY,0,0};
        if(fault==5)host::ents[2].position={0,2000,0};if(fault==6)host::ents[2].type=1;
        frame();CHECK(rope_gun_ids().empty());CHECK(host::anchorsDeleted==1);CHECK(rope_gun_selected()==0);
    }
    setup();pair(0,0);host::weapon=999;frame();CHECK(rope_gun_ids().size()==1);host::ents[1].dead=true;frame();CHECK(rope_gun_ids().empty());CHECK(host::anchorsDeleted==2);CHECK(featureRopeGun);CHECK(rope_gun_setting(0)==1);
    host::ents[1].dead=false;host::weapon=1001;frame();frame();CHECK(rope_gun_ids().empty());pair();CHECK(rope_gun_ids().size()==1);
    host::ents[4].type=1;host::ents[4].player=true;host::player=4;frame();CHECK(rope_gun_ids().empty());CHECK(featureRopeGun);
    setup();pair(0,0);frame(16,false);CHECK(rope_gun_ids().empty());CHECK(host::anchorsDeleted==2);CHECK(featureRopeGun);
    setup();set_rope_gun_setting(1,0);pair();CHECK(host::ropes.at(rope_gun_local::records[0].rope).breakable);set_rope_gun_setting(1,1);CHECK(host::ropes.at(rope_gun_local::records[0].rope).breakable);pair();CHECK(!host::ropes.at(rope_gun_local::records[1].rope).breakable);
    setup();host::modelLoaded=false;host::time=0xffffff00u;pair(0,0);frame(2000);CHECK(!rope_gun_local::creation.active);CHECK(host::modelReleases==1);
    setup();pair();process_rope_gun_menu();CHECK(menuItems.size()==15);CHECK(menu_per_frame_call==nullptr);CHECK(menuItems.back()->caption.find("Vehicle / Object")!=std::string::npos);menuItems[1]->handleLeftPress();CHECK(rope_gun_setting(0)==0);
    keyboardText="2.75";menuItems[7]->onConfirm();CHECK(near(rope_gun_length(rope_gun_selected()),2.75));CHECK(!keyboard_on_screen_already);
    keyboardText="nan";menuItems[7]->onConfirm();CHECK(near(rope_gun_length(rope_gun_selected()),2.75));menuItems[0]->onConfirm();CHECK(!featureRopeGun);CHECK(rope_gun_ids().empty());
    setup();pair();pair();auto all=rope_gun_ids();process_rope_gun_menu();keyboardText=std::to_string(all[0]);menuItems[13]->onConfirm();CHECK(rope_gun_selected()==all[0]);
    rope_gun_action(rope_gun::DeleteSelected);auto* row=dynamic_cast<rope_menu_local::Choose*>(menuItems[14]);row->refresh();CHECK(!row->enabled);CHECK(row->caption.find("Removed")!=std::string::npos);
    setup();pair();pair();host::camera={0,0,0};host::next={0,false,0,{},2};key(rope_gun::Select,true);frame();CHECK(rope_gun_selected()==rope_gun_ids()[0]);
}
#if ENT_ROPE_DIAGNOSTICS
#include "rope_trace_cases.h"
#endif
int main(int argc,char** argv){try{
    std::string suite=argc>1?argv[1]:"all";
    if(suite=="all"||suite=="R-A")selfQueryRegressionTests();
    if(suite=="all"||suite=="R-B")capacityCancellationRegressionTests();
    if(suite=="all"||suite=="R-C")seatContextRegressionTests();
    if(suite=="all"){creationTests();inputAndProbeTests();registryAndLengthTests();forceTests();selectionAndLifecycleTests();}
#if ENT_ROPE_DIAGNOSTICS
    if(suite=="all"||suite=="trace")ropeTraceAllTests();
#else
    CHECK(host::diagnostics.empty());
#endif
    if(suite!="all"&&suite!="R-A"&&suite!="R-B"&&suite!="R-C"&&suite!="trace")throw std::runtime_error("Unknown regression suite");
    reset_rope_gun();for(auto* i:menuItems)delete i;menuItems.clear();
    std::cout<<"PASS: production rope controller, keys, menu and math ("<<suite<<"), "<<checks<<" assertions; mocked natives, no in-game validation\n";
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
