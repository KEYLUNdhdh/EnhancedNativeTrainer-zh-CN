// Actual production NativeHost, synthetic physics/AI that overwrites state.
// These checks detect missing Native calls; they do not emulate GTA physics.
#include "../features/time_stop/time_stop_controller.h"
#include <windows.h>
#include <algorithm>
#include <array>
#include <cmath>
#include <iostream>
#include <map>
#include <sstream>
#include <stdexcept>
#include <string>
#include <fstream>
#include <filesystem>
#ifdef min
#undef min
#endif
#ifdef max
#undef max
#endif
using namespace time_stop;
using Entity=int;using Ped=int;using Vehicle=int;using Object=int;using Player=int;using Hash=std::uint32_t;
struct Vector3 {float x=0,y=0,z=0;};
struct EngineEntity {
    int type=3,health=200,maxHealth=200,vehicle=0,shootRate=100;
    Hash model=7;
    std::uintptr_t address=1000;
    bool frozen=false,attached=false,ragdoll=true,keepTask=false;
    float moveRate=1,rotor=1;
    Vector3 position{10,20,30},velocity{8,2,1},angular{0,0,3};
    std::array<float,4> quaternion{{0,0,0,1}};
    std::map<int,bool> flags;
    int positionWrites=0,rotationWrites=0,activations=0;
};
std::map<int,EngineEntity> fakeWorld;
Tick gameTime=100;
float timeScale=1;
int clockRestores=0;
bool featureGravityGun=false,featureRopeGun=false;
bool conflicting=false;
bool is_in_airbrake_mode(){return false;}bool is_in_prop_placement_mode(){return false;}
bool vehicle_seat_change_busy(){return conflicting;}bool vehicle_teleport_gun_busy(){return false;}
bool vehicle_seat_change_reserves(int){return false;}bool vehicle_teleport_gun_reserves(int){return false;}
bool vehicle_seat_change_in_vehicle(int){return false;}bool vehicle_teleport_gun_in_vehicle(int){return false;}
bool bodyguard_drive_controls(int){return false;}bool bodyguard_drive_owns_vehicle(int){return false;}
namespace vehicle_ride {enum class State {Seated,OnFoot};struct Ride {State state=State::OnFoot;int vehicle=0;};Ride resolve(int){return {};}}
namespace PLAYER {Ped PLAYER_PED_ID(){return 1;}Player PLAYER_ID(){return 0;}int GET_PLAYER_GROUP(int){return 0;}}
namespace ENTITY {
BOOL DOES_ENTITY_EXIST(int e){return fakeWorld.count(e)!=0;}
int GET_ENTITY_TYPE(int e){return fakeWorld.at(e).type;}
Hash GET_ENTITY_MODEL(int e){return fakeWorld.at(e).model;}
Vector3 GET_ENTITY_COORDS(int e,BOOL){return fakeWorld.at(e).position;}
Vector3 GET_ENTITY_VELOCITY(int e){return fakeWorld.at(e).velocity;}
Vector3 GET_ENTITY_ROTATION_VELOCITY(int e){return fakeWorld.at(e).angular;}
Vector3 GET_ENTITY_FORWARD_VECTOR(int){return {1,0,0};}
void GET_ENTITY_QUATERNION(int e,float* x,float* y,float* z,float* w){auto q=fakeWorld.at(e).quaternion;*x=q[0];*y=q[1];*z=q[2];*w=q[3];}
void SET_ENTITY_QUATERNION(int e,float x,float y,float z,float w){fakeWorld.at(e).quaternion={{x,y,z,w}};++fakeWorld.at(e).rotationWrites;}
void SET_ENTITY_COORDS_NO_OFFSET(int e,float x,float y,float z,BOOL,BOOL,BOOL){fakeWorld.at(e).position={x,y,z};++fakeWorld.at(e).positionWrites;}
void FREEZE_ENTITY_POSITION(int e,BOOL on){fakeWorld.at(e).frozen=on!=FALSE;}
void SET_ENTITY_VELOCITY(int e,float x,float y,float z){fakeWorld.at(e).velocity={x,y,z};}
void SET_ENTITY_ANGULAR_VELOCITY(int e,float x,float y,float z){fakeWorld.at(e).angular={x,y,z};}
int GET_ENTITY_HEALTH(int e){return fakeWorld.at(e).health;}int GET_ENTITY_MAX_HEALTH(int e){return fakeWorld.at(e).maxHealth;}
void SET_ENTITY_HEALTH(int e,int h,int,int){fakeWorld.at(e).health=h;}
BOOL IS_ENTITY_ATTACHED(int e){return fakeWorld.at(e).attached;}
BOOL IS_ENTITY_TOUCHING_ENTITY(int,int){return FALSE;}
}
namespace PHYSICS {void ACTIVATE_PHYSICS(int e){++fakeWorld.at(e).activations;}}
namespace PED {
BOOL IS_PED_DEAD_OR_DYING(int e,BOOL){return fakeWorld.at(e).health<=0;}
BOOL IS_PED_A_PLAYER(int e){return e==1;}
BOOL CAN_PED_RAGDOLL(int e){return fakeWorld.at(e).ragdoll;}
BOOL IS_PED_RAGDOLL(int){return FALSE;}
BOOL IS_PED_IN_ANY_VEHICLE(int e,BOOL){return fakeWorld.at(e).vehicle!=0;}
BOOL IS_PED_SITTING_IN_VEHICLE(int e,int v){return fakeWorld.at(e).vehicle==v;}
int GET_VEHICLE_PED_IS_IN(int e,BOOL){return fakeWorld.at(e).vehicle;}
int GET_PED_CONFIG_FLAG(int e,int f,BOOL){return fakeWorld.at(e).flags[f];}
void SET_PED_CONFIG_FLAG(int e,int f,BOOL on){fakeWorld.at(e).flags[f]=on!=FALSE;}
void SET_PED_CAN_RAGDOLL(int e,BOOL on){fakeWorld.at(e).ragdoll=on!=FALSE;}
void SET_BLOCKING_OF_NON_TEMPORARY_EVENTS(int e,BOOL on){fakeWorld.at(e).flags[17]=on!=FALSE;}
void SET_PED_KEEP_TASK(int e,BOOL on){fakeWorld.at(e).keepTask=on!=FALSE;fakeWorld.at(e).flags[16]=on!=FALSE;}
void SET_PED_SHOOT_RATE(int e,int rate){fakeWorld.at(e).shootRate=rate;}
void SET_PED_MOVE_RATE_OVERRIDE(int e,float rate){fakeWorld.at(e).moveRate=rate;}
void SET_PED_MAX_HEALTH(int e,int h){fakeWorld.at(e).maxHealth=h;}
}
namespace VEHICLE {
BOOL IS_THIS_MODEL_A_TRAIN(Hash){return FALSE;}BOOL IS_THIS_MODEL_A_HELI(Hash){return FALSE;}
float GET_VEHICLE_ENGINE_HEALTH(int){return 1000;}float GET_VEHICLE_BODY_HEALTH(int){return 1000;}float GET_VEHICLE_PETROL_TANK_HEALTH(int){return 1000;}
}
namespace MISC {int GET_GAME_TIMER(){return static_cast<int>(gameTime);}int GET_FRAME_COUNT(){return static_cast<int>(gameTime/16);}void SET_TIME_SCALE(float s){timeScale=s;}}
Vec vec(Vector3 p){return {p.x,p.y,p.z};}Tick now(){return gameTime;}
constexpr int AnimationPoolFlag=292,BlockingEventsFlag=17,NoCriticalHitsFlag=2,KeepTasksFlag=16;
void set_status_text(const char*,int=0){}const char* tr(const char*,const char* fallback){return fallback;}
void write_text_to_log_file(const std::string&){}void restore_time_stop_clock(){++clockRestores;timeScale=0.5f;}
std::string GetCurrentModulePath(){return "build/tests/time-stop/status-sandbox/";}
int enumerate(int* buffer,int size,int type){int n=0;for(auto& p:fakeWorld)if(p.second.type==type&&n<size)buffer[n++]=p.first;return n;}
int worldGetAllPeds(int* p,int n){return enumerate(p,n,1);}int worldGetAllVehicles(int* p,int n){return enumerate(p,n,2);}int worldGetAllObjects(int* p,int n){return enumerate(p,n,3);}
struct FrozenReader {
    std::uintptr_t address(int e)const{return fakeWorld.count(e)?fakeWorld.at(e).address:0;}
    bool frozen(int e,bool& flag)const{if(!fakeWorld.count(e))return false;flag=fakeWorld.at(e).frozen;return true;}
    Probe poll(int,Tick){return Probe::Ready;}
    bool rotorSpeed(int,float&){return false;}
    const char* reason()const{return "ready";}
    std::string diagnostics()const{return "reader=ready";}
};
#include "time_stop_unused_natives.h"
#include "time_stop_native_host.inc"
int checks=0;
#define CHECK(x) do{++checks;if(!(x))throw std::runtime_error(std::string(__func__)+":"+std::to_string(__LINE__)+": "+#x);}while(0)
void reset(){fakeWorld.clear();gameTime=100;timeScale=1;clockRestores=0;conflicting=false;EngineEntity p;p.type=1;p.address=100;fakeWorld[1]=p;}
void add(int id,int type){EngineEntity e;e.type=type;e.address=static_cast<std::uintptr_t>(1000+id);fakeWorld[id]=e;}
Snapshot capture(NativeHost& host,int e){host.latest={true,false,100,1,0};Snapshot s;s.id=host.identity(e);s.options.delayedDamage=false;CHECK(host.snapshot(s.id,s));CHECK(host.freeze(s));return s;}
void positionLock(){reset();add(2,2);NativeHost h;auto s=capture(h,2);fakeWorld[2].position.x+=0.06f;fakeWorld[2].quaternion={{1,0,0,0}};h.maintain(s);CHECK(fakeWorld[2].position.x==s.position.x);CHECK(fakeWorld[2].quaternion==s.quaternion);CHECK(fakeWorld[2].positionWrites==1);}
void noJitterBelowThreshold(){reset();add(2,3);NativeHost h;auto s=capture(h,2);fakeWorld[2].position.x+=0.04f;h.maintain(s);CHECK(fakeWorld[2].positionWrites==0);fakeWorld[2].position.x+=0.02f;h.maintain(s);CHECK(fakeWorld[2].position.x==s.position.x);}
void pedMaintenance(){reset();add(2,1);NativeHost h;auto s=capture(h,2);CHECK(fakeWorld[2].shootRate==0);CHECK(fakeWorld[2].keepTask);fakeWorld[2].moveRate=1;fakeWorld[2].flags[292]=false;h.maintain(s);CHECK(fakeWorld[2].moveRate==0);CHECK(fakeWorld[2].flags[292]);h.restore(s,true);CHECK(fakeWorld[2].moveRate==1);CHECK(fakeWorld[2].shootRate==100);CHECK(fakeWorld[2].ragdoll);CHECK(!fakeWorld[2].flags[292]);CHECK(!fakeWorld[2].flags[17]);CHECK(!fakeWorld[2].keepTask);}
void seatedPed(){reset();add(2,1);add(3,2);fakeWorld[2].vehicle=3;NativeHost h;auto s=capture(h,2);CHECK(!fakeWorld[2].frozen);CHECK(!fakeWorld[2].flags[292]);h.maintain(s);h.maintain(s);CHECK(fakeWorld[2].flags[292]);CHECK(fakeWorld[2].positionWrites==0);h.restore(s,true);CHECK(!fakeWorld[2].flags[292]);}
void playerMobile(){reset();NativeHost h;h.latest={true,false,100,1,0};Settings s;s.effects=false;s.sounds=false;s.showText=false;h.environment(true,s);fakeWorld[1].frozen=true;fakeWorld[1].moveRate=0;fakeWorld[1].flags[292]=true;timeScale=0.1f;h.maintainEnvironment(s);CHECK(!fakeWorld[1].frozen);CHECK(fakeWorld[1].moveRate==1);CHECK(!fakeWorld[1].flags[292]);CHECK(timeScale==1);}
void vehicleMomentum(){reset();add(2,2);NativeHost h;Controller c(h);auto settings=c.settings();settings.delayedDamage=false;CHECK(c.configure(settings));c.requestWorld(true,100);c.tick(100);c.requestWorld(false,116);gameTime=116;c.tick(116);CHECK(!c.worldActive());for(int i=0;i<3;++i){fakeWorld[2].velocity={};gameTime+=16;c.tick(gameTime);CHECK(fakeWorld[2].velocity.x==8);CHECK(fakeWorld[2].angular.z==3);}fakeWorld[2].velocity={};gameTime+=16;c.tick(gameTime);CHECK(fakeWorld[2].velocity.x==0);}
void everyFrameMaintenance(){reset();for(int i=2;i<302;++i)add(i,1);NativeHost h;Controller c(h);auto settings=c.settings();settings.delayedDamage=false;CHECK(c.configure(settings));c.requestWorld(true,100);for(int i=0;i<3;++i){gameTime+=16;c.tick(gameTime);}for(int i=2;i<302;++i)fakeWorld[i].moveRate=1;gameTime+=16;c.tick(gameTime);for(int i=2;i<302;++i)CHECK(fakeWorld[i].moveRate==0);}
void identityDuringReplay(){reset();add(2,2);NativeHost h;Controller c(h);auto settings=c.settings();settings.delayedDamage=false;CHECK(c.configure(settings));c.requestWorld(true,100);c.tick(100);c.requestWorld(false,116);gameTime=116;c.tick(gameTime);fakeWorld[2].address+=100;fakeWorld[2].velocity={};gameTime+=16;c.tick(gameTime);CHECK(fakeWorld[2].velocity.x==0);}
void replayConflict(){reset();add(2,2);NativeHost h;Controller c(h);auto settings=c.settings();settings.delayedDamage=false;CHECK(c.configure(settings));c.requestWorld(true,100);c.tick(100);c.requestWorld(false,116);gameTime=116;c.tick(gameTime);fakeWorld[2].velocity={};conflicting=true;gameTime+=16;c.tick(gameTime);CHECK(fakeWorld[2].velocity.x==0);conflicting=false;gameTime+=16;c.tick(gameTime);CHECK(fakeWorld[2].velocity.x==0);}
void refreezeCancelsReplay(){reset();add(2,2);NativeHost h;Controller c(h);auto settings=c.settings();settings.delayedDamage=false;CHECK(c.configure(settings));c.requestWorld(true,100);c.tick(100);c.requestWorld(false,116);gameTime=116;c.tick(gameTime);c.requestWorld(true,132);gameTime=132;c.tick(gameTime);CHECK(fakeWorld[2].frozen);CHECK(fakeWorld[2].velocity.x==0);}
void attachedAndPrefrozen(){reset();add(2,3);add(3,2);fakeWorld[2].attached=true;fakeWorld[3].frozen=true;NativeHost h;h.context();Settings settings;CHECK(!h.eligible(h.identity(2),settings,true));auto s=capture(h,3);fakeWorld[3].position.x+=2;h.maintain(s);h.restore(s,true);CHECK(fakeWorld[3].frozen);CHECK(fakeWorld[3].positionWrites==0);CHECK(fakeWorld[3].velocity.x==8);}
void objectFallback(){reset();add(2,3);NativeHost h;Controller c(h);auto settings=c.settings();settings.delayedDamage=false;CHECK(c.configure(settings));c.requestWorld(true,100);c.tick(100);CHECK(c.frozen(2));CHECK(fakeWorld[2].frozen);c.clear("cleanup");CHECK(!fakeWorld[2].frozen);}
void sparseStatusFlush(){reset();const auto path=std::filesystem::path(GetCurrentModulePath())/"Enhanced Native Trainer/time-stop-status.log";writeTimeStopStatus("test:transition-flushed");std::ifstream file(path);std::string content((std::istreambuf_iterator<char>(file)),{});CHECK(content.find("test:transition-flushed")!=std::string::npos);NativeHost h;h.context();h.event("reader-ready");std::ifstream second(path);std::string fields((std::istreambuf_iterator<char>(second)),{});CHECK(fields.find("event=reader-ready")!=std::string::npos);CHECK(fields.find("player_address=100")!=std::string::npos);}
void replayCountsGameFrames(){reset();add(2,2);NativeHost h;Controller c(h);auto settings=c.settings();settings.delayedDamage=false;CHECK(c.configure(settings));c.requestWorld(true,100);c.tick(100);c.requestWorld(false,116);gameTime=116;c.tick(gameTime);gameTime=132;c.tick(gameTime);fakeWorld[2].velocity={2,0,0};gameTime=133;c.tick(gameTime);CHECK(fakeWorld[2].velocity.x==2);for(int t:{148,164}){fakeWorld[2].velocity={};gameTime=static_cast<Tick>(t);c.tick(gameTime);CHECK(fakeWorld[2].velocity.x==8);}fakeWorld[2].velocity={};gameTime=180;c.tick(gameTime);CHECK(fakeWorld[2].velocity.x==0);}
void singleTargetTimeScaleReleased(){reset();NativeHost h;h.latest={true,false,100,1,0};h.ensurePlayerMobile();CHECK(timeScale==1);h.releasePlayerMobility();CHECK(timeScale==0.5f);CHECK(clockRestores==1);h.releasePlayerMobility();CHECK(clockRestores==1);Settings s;s.effects=false;s.sounds=false;s.showText=false;h.environment(true,s);h.maintainEnvironment(s);h.environment(false,s);h.releasePlayerMobility();CHECK(clockRestores==2);CHECK(timeScale==0.5f);}
int main(){std::filesystem::create_directories(GetCurrentModulePath());int failed=0;for(auto test:{positionLock,noJitterBelowThreshold,pedMaintenance,seatedPed,playerMobile,vehicleMomentum,everyFrameMaintenance,identityDuringReplay,replayConflict,refreezeCancelsReplay,attachedAndPrefrozen,objectFallback,sparseStatusFlush,replayCountsGameFrames,singleTargetTimeScaleReleased})try{test();}catch(const std::exception& e){++failed;std::cerr<<"FAIL "<<e.what()<<'\n';}std::cout<<(failed?"FAIL: ":"PASS: ")<<"production NativeHost, "<<checks<<" assertions, "<<failed<<" failed cases; synthetic Native boundary, no GTA\n";return failed?1:0;}
