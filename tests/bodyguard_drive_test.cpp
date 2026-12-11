// Tests execute the production controller against a deterministic fake native
// host. They verify decisions/ownership, not GTA physics or engine compatibility.
#include <array>
#include <cstdint>
#include <cstdlib>
#include <iostream>
#include <map>
#include <stdexcept>
#include <string>
#include <vector>
using BOOL=bool;
using Ped=int;
using Vehicle=int;
using Player=int;
using Entity=int;
using Blip=int;
using Hash=std::uint32_t;
using DWORD=unsigned long;
using HWND=void*;
constexpr int VK_LBUTTON=1,VK_RBUTTON=2;
constexpr bool TRUE=true, FALSE=false;
constexpr int INPUT_FRONTEND_ACCEPT=201;
constexpr int INPUT_ATTACK=24,INPUT_ATTACK2=257,INPUT_VEH_ATTACK=69,INPUT_VEH_ATTACK2=70,
    INPUT_VEH_PASSENGER_ATTACK=92,INPUT_VEH_FLY_ATTACK=114,INPUT_VEH_FLY_ATTACK2=331,INPUT_VEH_FLY_ATTACK_CAMERA=121;
struct Vector3 { float x=0,y=0,z=0; };
template<class T> struct MenuItem {
    T value{};
    std::string caption;
    virtual ~MenuItem()=default;
    virtual bool onConfirm(){return false;}
    virtual bool isAbsorbingLeftAndRightEvents(){return false;}
    virtual void handleLeftPress(){}
    virtual void handleRightPress(){}
};
template<class T> struct ToggleMenuItem : MenuItem<T> { bool* toggleValue=nullptr; };
#include "bodyguard_drive_policy.h"
using namespace bodyguard_drive;
namespace fake {
bool keyboard=false,foreground=true,foreignProcess=false,mouseLeft=false,mouseRight=false;
short mouseLowBits=0;
struct Actor {
    bool vehicle=false;
    bool ped=true;
    bool exists=true, dead=false, dying=false,ragdoll=false,human=true, armed=true, otherPlayer=false, sitting=true;
    float ability=0.25f, aggression=0.3f;
    Hash model=123;
    Vehicle car=10;
    // Keep reported natives independent of authoritative seat occupancy.
    Vehicle reportedCar=-1;
    int inVehicle=-1,sittingAny=-1;
    bool gettingIn=false;
    int seat=-1;
    int task=3;
    Hash taskHash=0;
    bool attached=false;
    Ped combatTarget=0, reportedTarget=0;
    int drivingStyle=0;
    int relation=5;
    Hash group=1;
    std::map<int,bool> flags;
    Vector3 position{0,0,30};
    Vector3 forward{0,1,0},right{1,0,0},up{0,0,1};
};
std::map<int,Actor> actors;
Tick time=0;
bool waypointActive=true, held=false, driveable=true, carModel=true, legacyBusy=false;
bool obstacle=false, shapePending=false, uniqueNodes=false;
int shapeStatus=2;
bool onRoad=true;
bool nodesLoaded=true, nodeFound=true, ambiguous=false, shotKnocksOut=false, attachWorks=true;
int wanted=0;
int nodeFlags=0;
float nodeHeightOffset=0, speed=10, cruiseSpeed=0;
Vector3 marker{1000,1000,30};
Vector3 queried;
int player=1, navCalls=0, wanderCalls=0, stops=0, shots=0, clears=0, styleChanges=0;
unsigned random=0;
int abilityWrites=0, aggressionWrites=0, probeStarts=0, probePolls=0;
std::map<int,bool> pendingProbes;
struct RayJob { int pending=0,status=2;bool hit=true;Entity entity=0;Vector3 position{0,100,30}; };
std::map<int,RayJob> rayJobs;
int rayStarts=0,rayPolls=0,rayPending=0,rayStatus=2,rayFlags=0,rayOptions=-1,rayExcluded=0;
bool rayHit=true,rayStartFails=false;
Vector3 camera{0,-10,30},cameraRotation{},rayOrigin{},rayEnd{},rayPosition{0,100,30};
struct SeatOp { Ped ped; Vehicle car; int seat; int remaining; bool leave; };
std::vector<SeatOp> seatQueue, seatCalls;
int leaveDelay=0, enterDelay=0, seats=4, leaveCalls=0;
bool leaveFails=false, playerEnterFails=false, invalidateNpcOnPlayerMove=false;
int npcFailureSeat=-99;
Hash weapon=999;
bool weaponAvailable=true,menu=false,aimSuccess=true,mission=false;
Entity aim=20;
int suppressed=0,aimReads=0;
std::map<int,bool> attack,justPressed;
std::map<std::pair<int,int>,bool> disabled;
std::map<std::pair<int,int>,bool> entering;
std::vector<Vehicle> vehiclePool;
bool poolSaturated=false,poolInvalid=false;
bool deadExitInside=false;
bool deadLeaveFails=false,deadClearFails=false,leaveInactive=false;
int poolReads=0,dimensionReads=0;
Tick poolDelay=0;
std::map<Hash,std::pair<Vector3,Vector3>> modelBoxes;
struct ForceOp { Ped ped; Vector3 position; int remaining; };
std::vector<ForceOp> forceQueue,forceCalls;
std::vector<Ped> immediateClearPeds;
bool forceWarpFails=false,forceKeepRawVehicle=false,immediateClearVacates=false,intrudeOnPlayerMove=false;
int forceWarpDelay=0;
Ped forceSeatIntruder=0;
int forceIntruderSeat=-99;


std::vector<Vector3> targets;
std::vector<std::string> logs, messages;
Actor& a(int p){return actors[p];}
bool exists(int p){return p && actors.count(p) && actors.at(p).exists;}
void leaveResult(Ped p,Vehicle car){
    a(p).car=0;a(p).seat=-2;
    // Fake engine effect of a supported warp-out Native, not a production
    // coordinate operation. A separate case models an unsafe engine exit.
    if(a(p).dead&&!deadExitInside){const auto& v=a(car);a(p).position={v.position.x+v.right.x*10,v.position.y+v.right.y*10,v.position.z+v.right.z*10};}
}
void forceResult(Ped p,Vector3 position){
    Vehicle old=a(p).car;
    a(p).position=position;a(p).car=0;a(p).seat=-2;
    if(forceKeepRawVehicle)a(p).reportedCar=old;
}
}
int worldGetAllVehicles(int* values,int capacity){
    fake::time+=fake::poolDelay;
    ++fake::poolReads;if(fake::poolInvalid)return -1;
    int count=fake::poolSaturated ? capacity : std::min(capacity,static_cast<int>(fake::vehiclePool.size()));
    for(int i=0;i<count;++i)values[i]=fake::vehiclePool.empty()?0:fake::vehiclePool[static_cast<std::size_t>(i)%fake::vehiclePool.size()];
    return count;
}
std::vector<Ped> spawnedENTBodyguards;
std::vector<Hash> spawnedBodyguardsSecWeap;
bool featureBodyguardDespawn=false;
int releasedDeadGuards=0;
void add_body_blip(){}
bool stop_b=false, c_armed=true, featureAddRemoveWeapon=false, requireRefreshOfBodyguardMainMenu=false;
bool featureGravityGun=false,grav_target_locked=false,shown_gravitygun_message=false;
Entity grav_entity=0;
bool is_menu_showing(){return fake::menu;}
HWND GetForegroundWindow(){return fake::foreground ? reinterpret_cast<HWND>(1) : nullptr;}
DWORD GetCurrentProcessId(){return 7;}
DWORD GetWindowThreadProcessId(HWND,DWORD* process){*process=fake::foreignProcess?8:7;return 1;}
short GetAsyncKeyState(int key){return static_cast<short>(((key==VK_LBUTTON?fake::mouseLeft:fake::mouseRight)?0x8000:0)|fake::mouseLowBits);}
int TelChauffeur_speed_IndexN=1;
const std::vector<int> TEL_CHAUFFEUR_SPEED_VALUES{20,40,70,100,120,150,200};
std::string tr(const char*,const char* fallback){return fallback;}
void set_status_text(const std::string& s){fake::messages.push_back(s);}
void write_text_to_log_file(const std::string& s){fake::logs.push_back(s);}
bool chauffeur_conflicts_with_bodyguard_drive(Ped,Vehicle){return fake::legacyBusy;}
namespace MISC {
void GET_MODEL_DIMENSIONS(Hash model,Vector3* lo,Vector3* hi){++fake::dimensionReads;auto found=fake::modelBoxes.find(model);if(found==fake::modelBoxes.end()){*lo={-1,-2,-1};*hi={1,2,1};}else{*lo=found->second.first;*hi=found->second.second;}}
int GET_GAME_TIMER(){return static_cast<int>(fake::time);}
int GET_RANDOM_INT_IN_RANGE(int low,int high){return low+static_cast<int>(fake::random++%static_cast<unsigned>(high-low));}
Hash GET_HASH_KEY(const char*){return 999;}
bool GET_GROUND_Z_FOR_3D_COORD(float,float,float,float*,bool,bool){return false;}
}
namespace ENTITY {
bool IS_ENTITY_DEAD(Entity p,bool){return fake::a(p).dead;}
Vector3 GET_ENTITY_FORWARD_VECTOR(Entity){return {0,1,0};}
bool DOES_ENTITY_EXIST(Entity p){return fake::exists(p);}
Hash GET_ENTITY_MODEL(Entity p){return fake::a(p).model;}
Vector3 GET_ENTITY_COORDS(Entity p,bool){return fake::a(p).position;}
bool IS_ENTITY_A_PED(Entity p){return fake::exists(p) && !fake::a(p).vehicle && fake::a(p).ped;}
bool IS_ENTITY_A_VEHICLE(Entity p){return fake::exists(p) && fake::a(p).vehicle;}
float GET_ENTITY_SPEED(Entity){return fake::speed;}
void SET_PED_AS_NO_LONGER_NEEDED(Ped*){++releasedDeadGuards;}
void GET_ENTITY_MATRIX(Entity p,Vector3* forward,Vector3* right,Vector3* up,Vector3* position){const auto& a=fake::a(p);*forward=a.forward;*right=a.right;*up=a.up;*position=a.position;}
Vector3 GET_OFFSET_FROM_ENTITY_GIVEN_WORLD_COORDS(Entity p,float x,float y,float z){
    const auto& a=fake::a(p);Vector3 d{x-a.position.x,y-a.position.y,z-a.position.z};
    auto project=[&](Vector3 axis){return d.x*axis.x+d.y*axis.y+d.z*axis.z;};
    return {project(a.right),project(a.forward),project(a.up)};
}
Vector3 GET_OFFSET_FROM_ENTITY_IN_WORLD_COORDS(Entity p,float x,float y,float z){
    const auto& a=fake::a(p);
    return {a.position.x+a.right.x*x+a.forward.x*y+a.up.x*z,
            a.position.y+a.right.y*x+a.forward.y*y+a.up.y*z,
            a.position.z+a.right.z*x+a.forward.z*y+a.up.z*z};
}
void SET_ENTITY_COORDS_NO_OFFSET(Entity p,float x,float y,float z,bool keepTasks,bool keepIK,bool warp){
    if(p==fake::player || keepTasks || keepIK || !warp)throw std::runtime_error("Unsafe forced exit arguments");
    fake::forceCalls.push_back({p,{x,y,z},fake::forceWarpDelay});
    if(fake::forceSeatIntruder){fake::a(fake::forceSeatIntruder).car=fake::a(p).car;fake::a(fake::forceSeatIntruder).seat=fake::forceIntruderSeat;}
    if(fake::forceWarpFails)return;
    if(fake::forceWarpDelay){fake::forceQueue.push_back({p,{x,y,z},fake::forceWarpDelay});return;}
    fake::forceResult(p,{x,y,z});
}
}
namespace PED {
bool IS_PED_A_PLAYER(Ped p){return p==fake::player || fake::a(p).otherPlayer;}
void SET_PED_INTO_VEHICLE(Ped p,Vehicle car,int seat){
    for(const auto& entry:fake::actors) if(entry.first!=p && !entry.second.vehicle && entry.second.exists && entry.second.car==car && entry.second.seat==seat)
        throw std::runtime_error("Native insertion into occupied seat");
    fake::seatCalls.push_back({p,car,seat,fake::enterDelay,false});
    if((p==fake::player && fake::playerEnterFails) || (p!=fake::player && seat==fake::npcFailureSeat))return;
    if(fake::enterDelay){fake::seatQueue.push_back({p,car,seat,fake::enterDelay,false});return;}
    fake::a(p).car=car;fake::a(p).seat=seat;fake::a(p).reportedCar=-1;
    if(p==fake::player && fake::intrudeOnPlayerMove){fake::a(4).car=car;fake::a(4).seat=0;}
    if(p==fake::player && fake::invalidateNpcOnPlayerMove)fake::a(3).dead=true;
}

void SET_DRIVER_ABILITY(Ped p,float v){++fake::abilityWrites;fake::a(p).ability=v;}
void SET_DRIVER_AGGRESSIVENESS(Ped p,float v){++fake::aggressionWrites;fake::a(p).aggression=v;}
bool IS_PED_DEAD_OR_DYING(Ped p,bool){return fake::a(p).dead||fake::a(p).dying;}
bool IS_PED_HUMAN(Ped p){return fake::a(p).human;}
bool IS_PED_SITTING_IN_VEHICLE(Ped p,Vehicle v){return fake::a(p).car==v && fake::a(p).sitting;}
bool IS_PED_IN_ANY_VEHICLE(Ped p,bool){const auto& a=fake::a(p);return a.inVehicle<0 ? a.car!=0 : a.inVehicle!=0;}
bool IS_PED_SITTING_IN_ANY_VEHICLE(Ped p){const auto& a=fake::a(p);return a.sittingAny<0 ? a.car!=0 && a.sitting : a.sittingAny!=0;}
bool IS_PED_GETTING_INTO_A_VEHICLE(Ped p){return fake::a(p).gettingIn;}
Vehicle GET_VEHICLE_PED_IS_IN(Ped p,bool){const auto& a=fake::a(p);return a.reportedCar<0 ? a.car : a.reportedCar;}
bool GET_PED_CONFIG_FLAG(Ped p,int f,bool){return fake::a(p).flags[f];}
void SET_PED_CONFIG_FLAG(Ped p,int f,bool v){fake::a(p).flags[f]=v;}
Hash GET_PED_RELATIONSHIP_GROUP_HASH(Ped p){return fake::a(p).group;}
bool IS_PED_GROUP_MEMBER(Ped p,int group){return fake::a(p).group==static_cast<Hash>(group);}
void SET_PED_NEVER_LEAVES_GROUP(Ped,bool){}
void REMOVE_PED_FROM_GROUP(Ped){}
int GET_RELATIONSHIP_BETWEEN_PEDS(Ped p,Ped){return fake::a(p).relation;}
bool IS_PED_IN_COMBAT(Ped p,Ped target){return fake::a(p).combatTarget==target;}
Entity GET_PED_TARGET_FROM_COMBAT_PED(Ped p,int){return fake::a(p).reportedTarget ? fake::a(p).reportedTarget : fake::a(p).combatTarget;}
bool IS_PED_DOING_DRIVEBY(Ped p){return fake::a(p).attached || fake::a(p).taskHash==DriveByTask;}
bool IS_PED_SHOOTING(Ped){return false;}
int GET_PED_ACCURACY(Ped){return 60;}
}
namespace VEHICLE {
int GET_VEHICLE_MODEL_NUMBER_OF_SEATS(Hash){return fake::seats;}

Ped GET_PED_IN_VEHICLE_SEAT(Vehicle v,int seat,bool){
    for(const auto& p:fake::actors) if(!p.second.vehicle && p.second.exists && p.second.car==v && p.second.seat==seat) return p.first;
    return 0;
}
bool IS_VEHICLE_SEAT_FREE(Vehicle v,int seat,bool tasks){return GET_PED_IN_VEHICLE_SEAT(v,seat,FALSE)==0 && (!tasks || !fake::entering[{v,seat}]);}
bool IS_VEHICLE_DRIVEABLE(Vehicle,bool){return fake::driveable;}
bool IS_THIS_MODEL_A_CAR(Hash){return fake::carModel;}
int GET_VEHICLE_MAX_NUMBER_OF_PASSENGERS(Vehicle){return 3;}
}
namespace PLAYER {
int GET_PLAYER_WANTED_LEVEL(Player){return fake::wanted;}
Ped PLAYER_PED_ID(){return fake::player;}
Player PLAYER_ID(){return 0;}
int GET_PLAYER_GROUP(Player){return 1;}
void DISABLE_PLAYER_FIRING(Player,bool value){if(!value)throw std::runtime_error("Unexpected fire enable");++fake::suppressed;}
bool GET_ENTITY_PLAYER_IS_FREE_AIMING_AT(Player,Entity* p){++fake::aimReads;*p=fake::aim;return fake::aimSuccess;}
}
namespace HUD {
bool IS_WAYPOINT_ACTIVE(){return fake::waypointActive;}
int GET_WAYPOINT_BLIP_ENUM_ID(){return 8;}
Blip GET_FIRST_BLIP_INFO_ID(int){return fake::waypointActive?1:0;}
bool DOES_BLIP_EXIST(Blip b){return b!=0;}
int GET_BLIP_INFO_ID_TYPE(Blip){return 4;}
Vector3 GET_BLIP_INFO_ID_COORD(Blip){return fake::marker;}
}
namespace PATH {
bool IS_POINT_ON_ROAD(float,float,float,Vehicle){return fake::onRoad;}
bool REQUEST_PATH_NODES_IN_AREA_THIS_FRAME(float,float,float,float){return fake::nodesLoaded;}
bool ARE_NODES_LOADED_FOR_AREA(float,float,float,float){return fake::nodesLoaded;}
int GET_NTH_CLOSEST_VEHICLE_NODE_ID(float x,float y,float z,int n,int,float,float){
    fake::queried={x,y,z};
    return fake::nodeFound && (n==1 || (fake::ambiguous && n==2)) ? (fake::uniqueNodes ? 100+static_cast<int>(x+10000)+n : n) : 0;
}
bool IS_VEHICLE_NODE_ID_VALID(int n){return n!=0;}
bool GET_VEHICLE_NODE_IS_GPS_ALLOWED(int){return true;}
bool GET_VEHICLE_NODE_IS_SWITCHED_OFF(int){return false;}
void GET_VEHICLE_NODE_POSITION(int id,Vector3* p){*p=fake::queried;p->z+=fake::nodeHeightOffset+(id==2?10.0f:0.0f);}
bool GET_VEHICLE_NODE_PROPERTIES(float,float,float,int* density,int* flags){*density=5;*flags=fake::nodeFlags;return true;}
}
namespace SHAPETEST {
int START_SHAPE_TEST_LOS_PROBE(float x,float y,float z,float ex,float ey,float ez,int flags,Entity excluded,int options){
    if(!fake::rayJobs.empty())throw std::runtime_error("Overlapping teleport rays");
    ++fake::rayStarts;fake::rayOrigin={x,y,z};fake::rayEnd={ex,ey,ez};fake::rayFlags=flags;fake::rayExcluded=excluded;fake::rayOptions=options;
    if(fake::rayStartFails)return 0;
    int id=10000+fake::rayStarts;fake::rayJobs[id]={fake::rayPending,fake::rayStatus,fake::rayHit,fake::aim,fake::rayPosition};return id;
}
int START_SHAPE_TEST_CAPSULE(float,float,float,float,float,float,float,int,Entity,int){
    if(!fake::pendingProbes.empty()) throw std::runtime_error("Overlapping engine probes");
    int id=++fake::probeStarts;fake::pendingProbes[id]=true;return id;
}
int GET_SHAPE_TEST_RESULT(int id,BOOL* hit,Vector3* end,Vector3* normal,Entity* entity){
    auto ray=fake::rayJobs.find(id);
    if(ray!=fake::rayJobs.end()){
        ++fake::rayPolls;auto& job=ray->second;
        if(job.pending>0){--job.pending;*hit=true;*end={NAN,NAN,NAN};*entity=9999;return 1;}
        int status=job.status;*hit=job.hit;*end=job.position;*normal={1,0,0};*entity=job.entity;
        if(status==0 || status==2)fake::rayJobs.erase(ray);return status;
    }
    ++fake::probePolls;
    if(!fake::pendingProbes.count(id)) throw std::runtime_error("Polling a released probe");
    int result=fake::shapePending ? 1 : fake::shapeStatus;
    if(result==0 || result==2) fake::pendingProbes.erase(id);
    *hit=fake::obstacle;*end={};*normal={1,0,0};*entity=0;
    return result;
}
}
namespace CAMERA {Vector3 GET_GAMEPLAY_CAM_COORD(){return fake::camera;}Vector3 GET_GAMEPLAY_CAM_ROT(int order){if(order!=2)throw std::runtime_error("Unexpected camera rotation order");return fake::cameraRotation;}}
namespace STREAMING { void REQUEST_COLLISION_AT_COORD(float,float,float){} }
namespace WEAPON {
bool IS_PED_ARMED(Ped p,int){return fake::a(p).armed;}
bool GET_CURRENT_PED_WEAPON(Ped,Hash* w,bool){*w=fake::weapon;return fake::weaponAvailable;}
}
namespace PAD {
bool IS_USING_KEYBOARD_AND_MOUSE(int){return fake::keyboard;}
bool IS_DISABLED_CONTROL_PRESSED(int,int c){return c==INPUT_FRONTEND_ACCEPT ? fake::held : fake::attack[c];}
bool IS_DISABLED_CONTROL_JUST_PRESSED(int,int c){return fake::justPressed[c];}
void DISABLE_CONTROL_ACTION(int group,int c,bool v){fake::disabled[{group,c}]=v;}
}
namespace TASK {
void TASK_LEAVE_VEHICLE(Ped p,Vehicle car,int flags){
    if(flags!=16 || p==fake::player)throw std::runtime_error("Unexpected exit operation");
    ++fake::leaveCalls;fake::seatCalls.push_back({p,car,-2,fake::leaveDelay,true});
    fake::a(p).taskHash=0x1AE73569;fake::a(p).task=1;
    if(fake::leaveFails || (fake::a(p).dead&&fake::deadLeaveFails)){if(fake::leaveInactive){fake::a(p).task=3;fake::a(p).taskHash=0;}return;}
    if(fake::leaveDelay){fake::seatQueue.push_back({p,car,-2,fake::leaveDelay,true});return;}
    fake::leaveResult(p,car);
}

int GET_SCRIPT_TASK_STATUS(Ped p,Hash hash){
    const auto& a=fake::a(p);
    if(hash==AnyTask) return a.task;
    return hash==a.taskHash?a.task:7;
}
void CLEAR_PED_TASKS(Ped p){
    if(fake::a(p).dead&&fake::deadClearFails){++fake::clears;return;}
    for(auto it=fake::seatQueue.begin();it!=fake::seatQueue.end();) {
        if(it->ped==p && it->leave)it=fake::seatQueue.erase(it);else ++it;
    }
    ++fake::clears;fake::a(p).task=3;fake::a(p).taskHash=0;}
void CLEAR_PED_TASKS_IMMEDIATELY(Ped p){
    fake::immediateClearPeds.push_back(p);
    for(auto it=fake::seatQueue.begin();it!=fake::seatQueue.end();){
        if(it->ped==p && it->leave)it=fake::seatQueue.erase(it);else ++it;
    }
    fake::a(p).task=3;fake::a(p).taskHash=0;
    if(fake::immediateClearVacates && fake::a(p).car){
        auto old=fake::a(p).car;fake::leaveResult(p,old);
        if(fake::forceKeepRawVehicle)fake::a(p).reportedCar=old;
    }
}
bool IS_DRIVEBY_TASK_UNDERNEATH_DRIVING_TASK(Ped p){return fake::a(p).attached;}
void CLEAR_DRIVEBY_TASK_UNDERNEATH_DRIVING_TASK(Ped p){fake::a(p).attached=false;}
void TASK_VEHICLE_MISSION(Ped p,Vehicle,Vehicle,int mission,float,int,float,float,bool){
    if(mission!=5) throw std::runtime_error("Unexpected mission");
    ++fake::stops;fake::a(p).taskHash=0xB41F1A34;fake::a(p).task=1;
}
void TASK_VEHICLE_DRIVE_WANDER(Ped p,Vehicle,float speed,int){
    ++fake::navCalls;++fake::wanderCalls;fake::cruiseSpeed=speed;fake::a(p).taskHash=WanderTask;fake::a(p).task=1;
}
void TASK_VEHICLE_DRIVE_TO_COORD_LONGRANGE(Ped p,Vehicle,float x,float y,float z,float speed,int,float){
    ++fake::navCalls;fake::cruiseSpeed=speed;fake::targets.push_back({x,y,z});fake::a(p).taskHash=LongRangeTask;fake::a(p).task=1;
}
void SET_DRIVE_TASK_DRIVING_STYLE(Ped p,int style){++fake::styleChanges;fake::a(p).drivingStyle=style;}
void SET_DRIVEBY_TASK_TARGET(Ped,Ped,Vehicle,float,float,float){}
void TASK_DRIVE_BY(Ped p,Ped,Vehicle,float,float,float,float,int,bool underneath,Hash){
    if(!underneath) throw std::runtime_error("Expected under-driving request");
    ++fake::shots;
    if(fake::a(p).seat==-1 && !fake::shotKnocksOut) fake::a(p).attached=fake::attachWorks;
    else {fake::a(p).taskHash=DriveByTask;fake::a(p).task=1;}
}
}
void request_vehicle_seat_change(int);
void cycle_vehicle_seat();
void maintain_vehicle_seat_change();
void cancel_vehicle_seat_change(const char*);
void vehicle_seat_change_before_dismiss(Ped);
bool vehicle_seat_change_reserves(Ped);
bool vehicle_seat_change_in_vehicle(Vehicle);
bool vehicle_seat_change_keeps_passenger(Ped,Vehicle);
#include "vehicle_seats.h"
#include "vehicle_teleport_gun.h"
bool timeStopPaused=false;
std::uint32_t timeStopPausedMs=0;
bool time_stop_world_active(){return timeStopPaused;}
std::uint32_t time_stop_logical_clock(std::uint32_t real){return real-timeStopPausedMs;}
#include "bodyguard_drive_under_test.cpp"
#include "vehicle_seats_under_test.cpp"
#include "vehicle_teleport_gun.h"
#include "vehicle_gun_menu_under_test.cpp"
#include "vehicle_teleport_targeting.h"
#include "vehicle_teleport_targeting_under_test.cpp"
#include "vehicle_teleport_seat_policy.h"
#include "vehicle_teleport_seat_policy_under_test.cpp"
#include "vehicle_teleport_gun_under_test.cpp"
#include "vehicle_teleport_dead_cleanup_under_test.cpp"

int checks=0;
#define CHECK(x) do { ++checks; if(!(x)) throw std::runtime_error(std::string(__func__)+":"+std::to_string(__LINE__)+": " #x); } while(false)
void setup(Mode mode=Mode::Destination) {
    timeStopPaused=false;timeStopPausedMs=0;
    fake::keyboard=false;fake::foreground=true;fake::foreignProcess=fake::mouseLeft=fake::mouseRight=false;fake::mouseLowBits=0;
    vehicle_teleport_local::tx=vehicle_teleport_local::Transaction{};
    vehicle_teleport_local::aimQuery=vehicle_teleport_local::TargetQuery{};
    vehicle_teleport_local::lastHeld=vehicle_teleport_local::lastPressed=false;
    vehicle_teleport_local::lastKeyboard=vehicle_teleport_local::lastFocused=false;
    vehicle_teleport_local::lastMouseLeft=vehicle_teleport_local::lastMouseRight=false;
    vehicle_teleport_local::lastBusy=vehicle_teleport_local::lastQueryBusy=false;
    vehicle_teleport_local::lastFirstInput=vehicle_teleport_local::lastSecondInput=vehicle_teleport_local::AttackInput{};
    vehicle_teleport_local::lastPlayerModel=vehicle_teleport_local::lastCarModel=vehicle_teleport_local::lastWeapon=0;
    vehicle_teleport_local::triggerArmed=vehicle_teleport_local::lastActive=vehicle_teleport_local::lastMenu=false;
    vehicle_teleport_local::lastPlayer=vehicle_teleport_local::lastCar=0;vehicle_teleport_local::lastSeat=-2;
    vehicle_teleport_local::lastRide=vehicle_teleport_local::RideContext{};
    featureVehicleTeleportGun=featureGravityGun=grav_target_locked=shown_gravitygun_message=false;grav_entity=0;
    fake::weapon=999;fake::weaponAvailable=fake::aimSuccess=true;fake::menu=fake::mission=false;fake::aim=20;
    fake::suppressed=fake::aimReads=0;fake::attack.clear();fake::justPressed.clear();fake::disabled.clear();fake::entering.clear();
    vehicle_seats_local::tx=vehicle_seats_local::Transaction{};vehicle_seats_local::advancing=false;
    fake::seatQueue.clear();fake::seatCalls.clear();fake::leaveDelay=fake::enterDelay=fake::leaveCalls=0;
    fake::vehiclePool.clear();fake::modelBoxes.clear();fake::poolSaturated=fake::poolInvalid=false;fake::poolReads=fake::dimensionReads=0;
    fake::deadExitInside=false;
    fake::deadLeaveFails=fake::deadClearFails=fake::leaveInactive=false;
    fake::poolDelay=0;
    fake::forceQueue.clear();fake::forceCalls.clear();fake::immediateClearPeds.clear();
    fake::forceWarpFails=fake::forceKeepRawVehicle=fake::immediateClearVacates=fake::intrudeOnPlayerMove=false;fake::forceWarpDelay=0;
    fake::forceSeatIntruder=0;fake::forceIntruderSeat=-99;
    vehicle_teleport_targeting::resetModelCache();
    fake::seats=4;fake::leaveFails=fake::playerEnterFails=fake::invalidateNpcOnPlayerMove=false;fake::npcFailureSeat=-99;
    probe=ProbeManager{};sessionSerial=0;probeEpoch=0;
    fake::pendingProbes.clear();fake::probeStarts=fake::probePolls=fake::abilityWrites=fake::aggressionWrites=0;
    fake::rayJobs.clear();fake::rayStarts=fake::rayPolls=fake::rayPending=0;fake::rayStatus=2;fake::rayHit=true;fake::rayStartFails=false;
    fake::camera={0,-10,30};fake::cameraRotation={};fake::rayPosition={0,100,30};fake::rayOrigin=fake::rayEnd={};
    session=Session{}; selected=mode; selectionInitialized=false; confirmLatched=false;
    fake::actors.clear(); fake::a(1).seat=0; fake::a(2).seat=-1;
    fake::a(3).seat=1; fake::a(10).car=0; fake::a(10).human=false;fake::a(10).vehicle=true;
    fake::player=1; fake::time=100; fake::waypointActive=true; fake::held=false;
    fake::driveable=true;fake::carModel=true;fake::legacyBusy=false;fake::nodesLoaded=true;
    fake::nodeFound=true;fake::ambiguous=false;fake::shotKnocksOut=false;fake::attachWorks=true;
    fake::obstacle=false;fake::shapePending=false;fake::shapeStatus=2;fake::uniqueNodes=false;fake::wanted=0;fake::onRoad=true;fake::nodeFlags=0;fake::nodeHeightOffset=0;fake::speed=10;fake::random=0;
    fake::marker={1000,1000,30};fake::queried={};
    fake::navCalls=fake::wanderCalls=fake::stops=fake::shots=fake::clears=fake::styleChanges=0;
    fake::targets.clear();fake::logs.clear();fake::messages.clear();
    spawnedENTBodyguards={2,3};stop_b=false;c_armed=true;featureAddRemoveWeapon=false;TelChauffeur_speed_IndexN=1;
    spawnedBodyguardsSecWeap={0,0};featureBodyguardDespawn=false;releasedDeadGuards=0;
}
void tick(Tick delta=400){fake::time+=delta;maintain_bodyguard_drive();}
void begin(Mode mode=Mode::Destination){setup(mode);start();tick();CHECK(session.phase==Phase::Driving);}
bool same(Vector3 a,Vector3 b){return a.x==b.x && a.y==b.y && a.z==b.z;}
void threat() {
    fake::a(8).car=0;fake::a(8).group=2;fake::a(8).position=fake::a(10).position;
    fake::a(8).combatTarget=1;fake::a(1).combatTarget=8;
}
void rejectionTests(){
    setup();fake::a(1).car=0;start();CHECK(session.phase==Phase::Idle);
    setup();fake::a(1).seat=-1;fake::a(2).seat=0;start();CHECK(session.phase==Phase::Idle);
    setup();spawnedENTBodyguards={3};start();CHECK(session.phase==Phase::Idle);
    setup();fake::a(2).dead=true;start();CHECK(session.phase==Phase::Idle);
    setup();fake::a(2).human=false;start();CHECK(session.phase==Phase::Idle);
    setup();fake::driveable=false;start();CHECK(session.phase==Phase::Idle);
    setup();fake::carModel=false;start();CHECK(session.phase==Phase::Idle);
    setup();stop_b=true;start();CHECK(session.phase==Phase::Idle);
    setup();fake::legacyBusy=true;start();CHECK(session.phase==Phase::Idle);
    setup();fake::waypointActive=false;start();CHECK(session.phase==Phase::Idle);CHECK(fake::navCalls==0);
    CHECK(fake::a(2).flags.empty());CHECK(fake::clears==0);
}
void routeAndRecoveryTests(){
    begin();Vector3 original=session.target;
    fake::marker={-500,-500,0};fake::waypointActive=false;
    fake::speed=0;
    for(int i=0;i<150;i++)tick();
    CHECK(fake::navCalls==1);CHECK(same(session.target,original)); // traffic lights
    fake::a(2).task=7;tick();CHECK(fake::navCalls==1);
    fake::a(2).task=1;tick();CHECK(fake::navCalls==1); // one missing sample
    for(int retry=0;retry<3;retry++){
        fake::a(2).task=7;tick(3000);tick();tick();
        CHECK(fake::navCalls==retry+2);CHECK(same(fake::targets.back(),original));
    }
    fake::a(2).task=7;tick(3000);tick();tick();
    CHECK(session.phase==Phase::Stopping);CHECK(fake::stops==1);
    tick();tick();CHECK(session.phase==Phase::Idle);tick(10000);CHECK(fake::navCalls==4);
    begin();fake::a(2).task=2;for(int i=0;i<20;i++)tick();CHECK(fake::navCalls==1); // dormant
    begin();fake::a(2).task=7;tick();tick();CHECK(fake::navCalls==1); // launch grace
    setup();TelChauffeur_speed_IndexN=-10;start();tick();CHECK(fake::cruiseSpeed==40);
    setup();TelChauffeur_speed_IndexN=999;start();tick();CHECK(fake::cruiseSpeed==40);
    setup();TelChauffeur_speed_IndexN=2;start();tick();CHECK(fake::cruiseSpeed==70);
}
void stoppingAndOwnershipTests(){
    begin();fake::a(10).position=session.target;tick();CHECK(session.phase==Phase::Stopping);CHECK(fake::stops==1);
    tick();CHECK(session.phase==Phase::Stopping); // moving: no arrival notification yet
    fake::speed=0;tick();tick();CHECK(session.phase==Phase::Idle);
    CHECK(fake::messages.back()=="Destination reached.");auto messages=fake::messages.size();tick();CHECK(fake::messages.size()==messages);
    begin();beginStop(false);beginStop(false);CHECK(fake::stops==1);
    tick(9000);CHECK(session.phase==Phase::Idle);tick(10000);CHECK(fake::navCalls==1);
    begin();fake::a(1).seat=-1;fake::a(2).seat=0;tick();CHECK(session.phase==Phase::Idle);CHECK(fake::stops==0);CHECK(fake::clears==0);
    begin();fake::a(2).seat=2;fake::a(4).seat=-1;tick();CHECK(fake::stops==0);CHECK(session.phase==Phase::Idle);
    begin();fake::a(2).car=11;tick();CHECK(fake::stops==0);CHECK(session.phase==Phase::Idle);
    begin();fake::a(2).model=456;tick();CHECK(fake::stops==0);CHECK(session.phase==Phase::Idle);
    begin();fake::a(10).model=456;tick();CHECK(fake::stops==0);CHECK(session.phase==Phase::Idle);
    begin();fake::a(2).dead=true;tick();CHECK(fake::stops==0);CHECK(session.phase==Phase::Idle);
    begin();fake::driveable=false;tick();CHECK(fake::stops==0);CHECK(session.phase==Phase::Idle);
    begin();fake::a(1).car=0;tick();CHECK(session.phase==Phase::Idle);CHECK(fake::stops==1);tick(9000);CHECK(fake::navCalls==1);
    begin();stop_b=true;tick();CHECK(session.phase==Phase::Idle);CHECK(fake::stops==1);
    begin();bodyguard_drive_before_dismiss(2);CHECK(session.phase==Phase::Idle);CHECK(fake::stops==1);
    begin();cancel_bodyguard_drive("script-reset");cancel_bodyguard_drive("script-reset");CHECK(fake::stops==1);tick(9000);CHECK(fake::navCalls==1);
    setup();fake::nodesLoaded=false;start();cancel_bodyguard_drive("stop-pending");CHECK(fake::stops==0);CHECK(fake::a(2).flags.empty());
    begin();CHECK(bodyguard_drive_conflicts(0,10));CHECK(bodyguard_drive_conflicts(2,11));CHECK(!bodyguard_drive_conflicts(3,11));
    setup();fake::nodesLoaded=false;start();CHECK(bodyguard_drive_conflicts(2,10));CHECK(!bodyguard_drive_controls(2));
    setup();fake::a(2).flags[17]=true;start();tick();CHECK(fake::a(2).flags[12]);cancel_bodyguard_drive("reset");
    CHECK(fake::a(2).flags[17]);CHECK(!fake::a(2).flags[12]);
}
void nodeAndTourTests(){
    setup();fake::nodesLoaded=false;start();tick();CHECK(fake::navCalls==0);CHECK(session.phase==Phase::Resolving);
    tick(12000);CHECK(session.phase==Phase::Idle);CHECK(fake::navCalls==0);CHECK(fake::messages.back().find("did not load")!=std::string::npos);
    setup();fake::nodeFound=false;start();tick();tick();tick();CHECK(session.phase==Phase::Idle);CHECK(fake::navCalls==0);
    setup();fake::nodeFlags=1024;start();tick();tick();tick();CHECK(fake::navCalls==0);CHECK(session.phase==Phase::Idle);
    setup();fake::nodeHeightOffset=50;start();tick();tick();tick();CHECK(fake::navCalls==0);
    setup();fake::marker.z=0;fake::ambiguous=true;start();tick();tick();tick();CHECK(session.phase==Phase::Idle);CHECK(fake::messages.back().find("ambiguous")!=std::string::npos);
    begin(Mode::Tour);Vector3 first=session.target;
    fake::a(10).position=first;fake::a(10).position.x+=400;tick();
    CHECK(session.next.ready);CHECK(session.tour.visited==0);CHECK(fake::navCalls==1);
    fake::a(10).position=first;tick();CHECK(session.phase==Phase::Driving);CHECK(fake::navCalls==2);
    begin(Mode::Tour);tick(301000);CHECK(session.phase==Phase::Resolving);CHECK(session.tour.visited==0);
    begin(Mode::Tour);Vector3 marker=fake::marker;unsigned seen=0,previousRound=1;int previousRegion=-1;
    for(int i=0;i<12;i++){
        int r=session.tour.region;
        CHECK(previousRegion!=r);CHECK(!(seen&(1u<<r)));seen|=1u<<r;
        fake::a(10).position=session.target;fake::a(10).position.z+=20;tick();CHECK(session.tour.visited!=(seen));
        fake::a(10).position=session.target;tick();
        if(session.phase==Phase::Resolving)tick();
        CHECK(session.phase==Phase::Driving);
        if(session.tour.round!=previousRound){CHECK(seen==63);seen=0;previousRound=session.tour.round;}
        previousRegion=r;
    }
    CHECK(session.tour.round==3);CHECK(same(fake::marker,marker));CHECK(fake::stops==0);
    begin(Mode::Tour);int region=session.tour.region,point=session.tour.point;
    failedLeg("injected");CHECK(session.tour.region==region);CHECK(session.tour.point!=point);CHECK(session.tour.visited==0);
    failedLeg("injected");CHECK(session.tour.region!=region);CHECK(session.tour.visited==0);
    int failures=0;
    while(session.phase!=Phase::Idle && session.phase!=Phase::Stopping && failures++<30) failedLeg("injected");
    CHECK(failures<30);CHECK(session.tour.visited==0);CHECK(session.phase==Phase::Stopping);
    begin(Mode::Tour);fake::nodesLoaded=false;failedLeg("injected");tick(12000);
    CHECK(session.tour.visited==0);CHECK(session.phase==Phase::Resolving); // loading failure tries another candidate
    setup(Mode::Wander);fake::waypointActive=false;start();tick();CHECK(fake::wanderCalls==1);CHECK(session.phase==Phase::Driving);
    tick(301000);CHECK(fake::wanderCalls==2); // bounded stationary cruise recovery
}
void combatTests(){
    begin();threat();tick(3000);CHECK(session.combat);CHECK(fake::shots==2);CHECK(fake::navCalls==1);
    Vector3 target=session.target;fake::a(8).position={200,200,30};tick();CHECK(!session.combat);CHECK(session.risk.aggressive);fake::a(1).combatTarget=0;fake::a(8).combatTarget=0;tick();tick(10000);CHECK(!session.risk.aggressive);
    CHECK(same(session.target,target));CHECK(fake::navCalls==1);CHECK(!fake::a(2).attached);CHECK(fake::clears==1);
    begin();threat();fake::a(8).relation=1;tick(3000);CHECK(fake::shots==0);
    begin();threat();fake::a(8).combatTarget=0;tick(3000);CHECK(fake::shots==0); // not enough: player's target
    begin();threat();spawnedENTBodyguards.push_back(8);tick(3000);CHECK(fake::shots==0);
    begin();threat();featureAddRemoveWeapon=true;c_armed=false;tick(3000);CHECK(fake::shots==0);CHECK(fake::navCalls==1);
    begin();threat();fake::a(2).armed=false;tick(3000);CHECK(fake::shots==1);CHECK(!session.driver.shotOwned);
    begin();threat();fake::a(3).task=1;fake::a(3).taskHash=55;tick(3000);CHECK(fake::shots==1);
    cancel_bodyguard_drive("reset");CHECK(fake::a(3).taskHash==55);CHECK(fake::clears==0);
    begin();threat();fake::a(2).attached=true;tick(3000);CHECK(!session.driver.shotOwned);
    cancel_bodyguard_drive("reset");CHECK(fake::a(2).attached); // did not clear foreign attachment
    begin();threat();fake::shotKnocksOut=true;tick(3000);tick(3000);tick();tick();
    CHECK(fake::navCalls==2);CHECK(session.driver.shotIncompatible);CHECK(same(fake::targets[0],fake::targets[1]));
    int shots=fake::shots;tick(6000);CHECK(fake::shots==shots);CHECK(fake::navCalls==2);
    begin();threat();tick(3000);bodyguard_drive_before_dismiss(3);CHECK(session.phase==Phase::Driving);CHECK(fake::a(3).task==3);
    CHECK(!fake::a(3).flags[17]);CHECK(fake::a(2).attached);
}
void revisionTests(){
    // All-loading tour is bounded (6 regions x 2 points x 2 passes); never visited.
    setup(Mode::Tour);fake::nodesLoaded=false;start();
    int n=0;
    while(session.phase==Phase::Resolving && n<30){tick(12000);++n;CHECK(session.tour.visited==0);}
    CHECK(n==24);CHECK(session.phase==Phase::Idle);CHECK(fake::navCalls==0);
    setup(Mode::Tour);fake::nodesLoaded=false;start();int r=session.tour.region,p=session.tour.point;
    tick(12000);CHECK(session.tour.region==r);CHECK(session.tour.point!=p);
    fake::nodesLoaded=true;tick();CHECK(session.phase==Phase::Driving);CHECK(session.tour.visited==0);
    // Road-at-target alone is insufficient for arrival.
    begin(Mode::Tour);fake::a(10).position=session.target;fake::onRoad=false;tick();CHECK(session.tour.visited==0);
    fake::onRoad=true;fake::nodeHeightOffset=4;tick();CHECK(session.tour.visited==0);
    fake::nodeHeightOffset=0;fake::nodeFlags=1;tick();CHECK(session.tour.visited==0);
    fake::nodeFlags=0;tick();CHECK(session.tour.visited!=0);
    begin(Mode::Wander);tick(299000);CHECK(fake::navCalls==1);
    for(int i=0;i<3;++i){tick(301000);CHECK(fake::navCalls==i+2);CHECK(session.phase==Phase::Driving);}
    tick(301000);CHECK(session.phase==Phase::Stopping);CHECK(fake::navCalls==4);
    begin(Mode::Wander);tick(200000);fake::a(10).position.x+=40;tick();tick(200000);CHECK(fake::navCalls==1);
    // A task observed running can finish naturally: wait for the next combat.
    begin();threat();tick(3000);tick();fake::a(2).attached=false;tick(3000);
    CHECK(session.driver.waitNextCombat);CHECK(!session.driver.shotIncompatible);int count=fake::shots;
    tick(15000);CHECK(fake::shots==count);
    fake::a(8).combatTarget=0;tick();threat();tick();CHECK(session.driver.shotOwned);CHECK(fake::shots>count);
    // Never-attached shots retry on a cooldown, with three total failed attempts.
    begin();threat();fake::attachWorks=false;tick(3000);tick(3000);
    CHECK(session.driver.shotFailures==1);CHECK(!session.driver.shotIncompatible);
    count=fake::shots;tick(9000);CHECK(fake::shots==count);tick(1000);CHECK(fake::shots==count+1);
    tick(3000);tick(10000);tick(3000);CHECK(session.driver.shotFailures==3);
    count=fake::shots;tick(30000);CHECK(fake::shots==count);CHECK(fake::navCalls==1);
    fake::a(8).combatTarget=0;tick();CHECK(session.driver.shotFailures==0);
    fake::attachWorks=true;threat();tick();CHECK(session.driver.shotOwned);
    // Unrelated navigation loss is not proof of shot incompatibility.
    begin();threat();tick(3000);tick();fake::a(2).task=7;tick(6000);tick();tick();
    CHECK(!session.driver.shotIncompatible);CHECK(fake::navCalls==2);
    // Evidence from a transient primary replacement expires once navigation returns.
    begin();threat();fake::shotKnocksOut=true;tick(3000);tick();CHECK(session.driver.shotConflict);
    fake::a(2).taskHash=LongRangeTask;fake::a(2).task=1;tick();CHECK(!session.driver.shotConflict);
    tick(3000);CHECK(!session.driver.shotIncompatible);
    // Driver conflict fallback leaves passenger shooting alive.
    begin();threat();fake::shotKnocksOut=true;tick(3000);tick(3000);tick();tick();
    CHECK(session.driver.shotIncompatible);CHECK(session.passengers[0].shotOwned);
    fake::a(8).combatTarget=0;tick();threat();tick(10000);CHECK(!session.driver.shotOwned);
    CHECK(session.passengers[0].shotOwned);
    // Pending cooldowns cannot restart after cancellation/player takeover.
    begin();threat();fake::attachWorks=false;tick(3000);tick(3000);count=fake::shots;
    cancel_bodyguard_drive("reset");tick(20000);CHECK(fake::shots==count);CHECK(session.phase==Phase::Idle);
}
void resolvingCombatAndWeaponTests(){
    // Use the real transition into a next-leg resolve with the old route alive.
    begin(Mode::Tour);threat();tick(3000);CHECK(session.passengers[0].shotOwned);
    failedLeg("test-next-leg");fake::nodesLoaded=false;tick();
    CHECK(session.phase==Phase::Resolving);CHECK(session.driver.shotOwned);
    CHECK(session.passengers[0].shotOwned);CHECK(fake::navCalls==1);
    fake::a(8).dead=true;tick();
    CHECK(!session.driver.shotOwned);CHECK(!session.passengers[0].shotOwned);
    CHECK(!fake::a(3).flags[17]);CHECK(!session.combat);
    // A fresh enemy is acquired by the passenger while the driver's task is gone.
    fake::a(8).dead=false;fake::a(2).task=7;threat();tick();
    CHECK(session.passengers[0].shotOwned);CHECK(!session.driver.shotOwned);
    CHECK(fake::navCalls==1);
    fake::a(8).combatTarget=0;fake::a(1).combatTarget=9;
    fake::a(9)=fake::a(8);fake::a(9).combatTarget=1;tick();
    CHECK(session.passengers[0].target==9);CHECK(session.phase==Phase::Resolving);
    // Cadence and fallback: repeated timeouts still maintain passenger cleanup.
    int shots=fake::shots;tick(1);CHECK(fake::shots==shots);
    tick(12000);CHECK(session.phase==Phase::Resolving);
    fake::a(9).dead=true;tick();CHECK(!session.passengers[0].shotOwned);
    fake::nodesLoaded=true;tick();CHECK(session.phase==Phase::Driving);
    CHECK(fake::navCalls==2);
    // Initial failed resolution never seizes existing tasks or changes flags.
    setup(Mode::Tour);fake::nodesLoaded=false;threat();start();tick(3000);
    CHECK(fake::shots==0);CHECK(fake::a(2).flags.empty());CHECK(fake::a(3).flags.empty());
    // Waiting/dormant navigation is not sufficient to add driver fire in resolve.
    for(int state : {0,2,3,7}) {
        begin(Mode::Tour);failedLeg("test-next-leg");fake::nodesLoaded=false;
        fake::a(2).task=state;threat();tick(3000);
        CHECK(!session.driver.shotOwned);CHECK(session.passengers[0].shotOwned);
        cancel_bodyguard_drive("test-stop");shots=fake::shots;tick(15000);
        CHECK(session.phase==Phase::Idle);CHECK(fake::shots==shots);
    }
    begin(Mode::Tour);failedLeg("test-next-leg");fake::nodesLoaded=false;threat();tick(3000);
    CHECK(session.driver.shotOwned);fake::a(1).seat=-1;fake::a(2).seat=0;
    shots=fake::shots;tick();CHECK(session.phase==Phase::Idle);CHECK(fake::stops==0);
    tick(15000);CHECK(fake::shots==shots);
    // Original collective weapon switch + actual gun possession truth table.
    for(bool feature : {false,true}) for(bool collective : {false,true}) for(bool gun : {false,true}) {
        setup();featureAddRemoveWeapon=feature;c_armed=collective;fake::a(2).armed=gun;
        CHECK(armed(2)==((!feature || collective) && gun));
    }
    begin();threat();featureAddRemoveWeapon=true;c_armed=false;tick(3000);CHECK(fake::shots==0);
    featureAddRemoveWeapon=false;tick();CHECK(session.driver.shotOwned);CHECK(session.passengers[0].shotOwned);
    featureAddRemoveWeapon=true;tick();CHECK(!session.driver.shotOwned);CHECK(!session.passengers[0].shotOwned);
    c_armed=true;tick();CHECK(session.driver.shotOwned);CHECK(session.passengers[0].shotOwned);
}
void riskTests(){
    setup(Mode::Wander);fake::wanted=2;start();CHECK(session.risk.aggressive);
    CHECK(fake::a(2).ability==1.0f);CHECK(fake::a(2).aggression==1.0f);tick(4000);CHECK(fake::shots==0);
    fake::wanted=0;tick();tick(9600);CHECK(session.risk.aggressive);fake::wanted=1;tick();
    fake::wanted=0;tick();tick(10000);CHECK(!session.risk.aggressive);CHECK(fake::a(2).aggression==0.1f);
    cancel_bodyguard_drive("risk-test");CHECK(fake::a(2).ability==0.9f);CHECK(fake::a(2).aggression==0.1f);
    begin();threat();tick();CHECK(session.risk.aggressive);CHECK(fake::a(2).ability==1.0f);
    Risk r;r.update(0xfffffff0u,true);r.update(0xfffffff1u,false);r.update(10000,false);CHECK(!r.aggressive);
    setup();fake::wanted=1;fake::nodesLoaded=false;start();tick();CHECK(fake::a(2).ability==0.25f);
}
void frames(int count){for(int i=0;i<count;++i)tick();}
void beginRisk(Mode mode=Mode::Wander){begin(mode);fake::wanted=1;fake::obstacle=true;}
void reachBreakthrough(){
    for(int i=0;i<14 && session.escape.state!=Escape::Breakthrough;++i)tick();
    CHECK(session.escape.state==Escape::Breakthrough);
}
void threeBreakthroughs(){
    for(int j=0;j<3;++j){reachBreakthrough();CHECK(session.escape.breakthroughs==j+1);frames(25);}
    CHECK(session.escape.state==Escape::Detour);CHECK(session.escape.resolving);
}
void escapeTests(){
    beginRisk();fake::obstacle=false;frames(30);CHECK(session.escape.state==Escape::None);
    beginRisk();frames(8);CHECK(session.escape.state==Escape::None);
    fake::a(10).position.x+=3;tick();CHECK(session.escape.state==Escape::None);
    beginRisk();reachBreakthrough();int calls=fake::navCalls;CHECK(session.appliedStyle==BreakthroughStyle);
    frames(4);CHECK(fake::navCalls==calls);CHECK(session.escape.breakthroughs==1);
    fake::obstacle=false;tick();CHECK(session.escape.state==Escape::None);CHECK(session.appliedStyle==CombatStyle);
    CHECK(session.escape.breakthroughs==1);fake::a(10).position.x+=101;tick();CHECK(!session.escape.anchored);
    // Pending/invalid probes cannot be used as obstacle evidence, nor spawn endlessly.
    beginRisk();fake::shapePending=true;frames(30);CHECK(session.probeFault);CHECK(session.escape.breakthroughs==0);
    beginRisk();fake::shapeStatus=0;frames(30);CHECK(session.escape.breakthroughs==0);
    // Temporary LongRange must not be mistaken for missing Wander.
    beginRisk();session.watch.retries=2;Vector3 goal=session.target;threeBreakthroughs();tick();
    CHECK(!session.escape.resolving);CHECK(session.actualTask==LongRangeTask);CHECK(session.mode==Mode::Wander);
    CHECK(same(session.target,goal));CHECK(session.watch.retries==2);
    calls=fake::navCalls;frames(10);CHECK(fake::navCalls==calls);
    fake::a(10).position=session.escape.temporaryTarget;tick();CHECK(session.actualTask==WanderTask);
    CHECK(session.watch.retries==2);CHECK(fake::navCalls==calls+1);CHECK(same(session.target,goal));
    // Distinct nodes and all three failures suppress only local intervention.
    beginRisk();fake::uniqueNodes=true;threeBreakthroughs();tick();
    for(int j=0;j<3;++j){
        CHECK(session.escape.detours==j+1);frames(25);
        if(j<2)tick();
    }
    CHECK(session.escape.state==Escape::Suppressed);CHECK(session.actualTask==WanderTask);
    CHECK(session.escape.triedNodes.size()==3);calls=fake::navCalls;frames(30);CHECK(fake::navCalls==calls);
    fake::a(2).task=7;frames(3);CHECK(fake::navCalls==calls+1); // original recovery still works
    fake::a(10).position.x+=101;tick();CHECK(session.escape.breakthroughs==0);CHECK(session.escape.detours==0);
    // No available nodes: 3 x 12s bounded parsing then return to main.
    beginRisk();threeBreakthroughs();fake::nodesLoaded=false;frames(90);
    CHECK(session.escape.state==Escape::Suppressed);CHECK(session.actualTask==WanderTask);
    // Temporary goals never credit a tour region or overwrite seed/target/plan.
    beginRisk(Mode::Tour);goal=session.target;Vector3 seed=session.seed;unsigned visits=session.tour.visited;
    threeBreakthroughs();tick();fake::a(10).position=session.escape.temporaryTarget;tick();
    CHECK(same(goal,session.target));CHECK(same(seed,session.seed));CHECK(session.tour.visited==visits);
    CHECK(session.actualTask==LongRangeTask);
    // Clear risk while detouring: keep moving to that goal with normal settings.
    beginRisk();threeBreakthroughs();tick();goal=session.escape.temporaryTarget;fake::wanted=0;
    for(int i=0;i<26;++i){fake::a(10).position.y+=3;tick();}
    CHECK(!session.risk.aggressive);CHECK(session.escape.state==Escape::Detour);
    CHECK(session.appliedStyle==DailyStyle);CHECK(fake::a(2).aggression==0.1f);
    CHECK(same(goal,session.escape.temporaryTarget));fake::a(10).position=goal;tick();CHECK(session.actualTask==WanderTask);
    // Movement postpones the 10s stall test, never the 60s total deadline.
    beginRisk();fake::uniqueNodes=true;threeBreakthroughs();tick();
    for(int i=0;i<150 && session.escape.detours==1;++i){fake::a(10).position.y+=3;tick();}
    CHECK(session.escape.detours==2);
    // Stop/seat/identity changes clear temporary ownership without touching a new driver.
    beginRisk();threeBreakthroughs();tick();fake::a(1).seat=-1;fake::a(2).seat=0;tick();
    CHECK(session.phase==Phase::Idle);CHECK(fake::stops==0);CHECK(fake::a(2).ability==0.9f);
    calls=fake::navCalls;frames(30);CHECK(fake::navCalls==calls);
    beginRisk();threeBreakthroughs();tick();cancel_bodyguard_drive("test-reset");
    CHECK(!probe.evidence);CHECK(session.escape.triedNodes.empty());CHECK(fake::a(2).aggression==0.1f);
    // Intentional route replacement is not a shooting conflict; actual-task hashes follow detour.
    beginRisk();threeBreakthroughs();tick();threat();frames(8);
    CHECK(session.driver.shotOwned);CHECK(session.passengers[0].shotOwned);CHECK(!session.driver.shotIncompatible);
    fake::a(10).position=session.escape.temporaryTarget;tick();CHECK(!session.driver.shotIncompatible);
    CHECK(session.actualTask==WanderTask);
}
void escapeIntegrationTests(){
    beginRisk(Mode::Destination);Vector3 original=session.target;threeBreakthroughs();tick();
    CHECK(session.actualTask==LongRangeTask);CHECK(same(original,session.target));
    fake::a(10).position=session.escape.temporaryTarget;tick();
    CHECK(session.phase==Phase::Driving);CHECK(same(fake::targets.back(),original));CHECK(fake::stops==0);
    // Do not retry the same node on a second detour attempt.
    beginRisk();threeBreakthroughs();tick();CHECK(session.escape.triedNodes.size()==1);
    frames(25);CHECK(session.escape.detours==2);frames(30);CHECK(session.escape.detours==3);
    frames(30);CHECK(session.escape.state==Escape::Suppressed);CHECK(session.escape.triedNodes.size()==1);
    // Genuine shot interference still has priority over retaliation on a detour.
    beginRisk();threeBreakthroughs();tick();fake::shotKnocksOut=true;threat();frames(12);
    CHECK(session.driver.shotIncompatible);CHECK(session.actualTask==LongRangeTask);
    CHECK(session.passengers[0].shotOwned);CHECK(session.watch.retries==0);
    // Ending risk is not exhaustion of the area's remaining recovery budget.
    beginRisk();threeBreakthroughs();tick();fake::wanted=0;
    for(int i=0;i<26;++i){fake::a(10).position.y+=3;tick();}
    frames(25);CHECK(session.escape.state==Escape::None);CHECK(session.escape.detours==1);
    setup(Mode::Wander);fake::time=0xffffd000u;start();fake::wanted=1;fake::obstacle=true;
    threeBreakthroughs();CHECK(session.escape.detours==1); // escape clocks cross UINT32 wrap
    // Wanted cleared does not imply safe while native combat is still present.
    beginRisk();threat();tick();fake::wanted=0;frames(30);CHECK(session.risk.aggressive);
    // Leaving the original car cancels temporary work but restores only the old guard's attributes.
    beginRisk();threeBreakthroughs();tick();fake::a(2).car=11;fake::a(4).seat=-1;
    tick();CHECK(session.phase==Phase::Idle);CHECK(fake::stops==0);
    CHECK(fake::a(2).ability==0.9f);CHECK(fake::a(4).ability==0.25f);CHECK(fake::a(4).aggression==0.3f);
    // If that guard becomes the player, do not write NPC settings onto the player.
    beginRisk();tick();fake::player=2;tick();CHECK(session.phase==Phase::Idle);CHECK(fake::a(2).ability==1.0f);
    // Risk exit during breakthrough removes only the style overlay.
    beginRisk();reachBreakthrough();fake::wanted=0;frames(26);
    CHECK(!session.risk.aggressive);CHECK(session.escape.state!=Escape::Breakthrough);
    CHECK(session.appliedStyle==DailyStyle);
}
void cacheProbeAndRiskTests(){
    // An inactive task must not be marked as having received a new style.
    begin();int attributes=fake::abilityWrites, styles=fake::styleChanges;
    fake::a(2).task=7;fake::wanted=1;tick();
    CHECK(session.requestedStyle==CombatStyle);CHECK(session.appliedStyle==-1);
    CHECK(fake::styleChanges==styles);CHECK(fake::abilityWrites==attributes+1);
    frames(2);CHECK(fake::styleChanges==styles);CHECK(fake::abilityWrites==attributes+1);
    fake::a(2).task=1;tick();CHECK(session.appliedStyle==CombatStyle);CHECK(fake::a(2).drivingStyle==CombatStyle);
    CHECK(fake::styleChanges==styles+1);frames(3);CHECK(fake::styleChanges==styles+1);
    issueDrive(false);CHECK(session.appliedStyleGeneration==session.taskGeneration);CHECK(fake::styleChanges==styles+2);
    frames(3);CHECK(fake::styleChanges==styles+2);CHECK(fake::abilityWrites==attributes+1);
    // Same style, but observed task disappearance, needs one resend on reactivation.
    fake::a(2).task=7;tick();fake::a(2).task=1;tick();CHECK(fake::styleChanges==styles+3);
    // Probes survive risk exit and re-entry: never create a second pending handle.
    beginRisk();fake::shapePending=true;tick();int handle=probe.handle;CHECK(handle!=0);
    fake::wanted=0;frames(27);CHECK(!session.risk.aggressive);CHECK(probe.handle==handle);
    CHECK(session.probeFault);CHECK(fake::probeStarts==1);
    fake::wanted=1;tick();CHECK(fake::probeStarts==1);
    session.escape.anchored=true;session.escape.anchor={0,0,30};session.escape.breakthroughs=3;
    fake::a(10).position.x=101;tick();CHECK(session.escape.breakthroughs==0);
    CHECK(session.probeFault);CHECK(probe.handle==handle);CHECK(fake::probeStarts==1);
    fake::shapePending=false;tick();CHECK(probe.handle==0);CHECK(!probe.evidence);
    frames(10);CHECK(fake::probeStarts==1); // fault persists after terminal result too
    // Tour change, return-to-main and region reset invalidate evidence, not ownership.
    beginRisk(Mode::Tour);fake::shapePending=true;tick();handle=probe.handle;
    failedLeg("test-transition");CHECK(probe.handle==handle);CHECK(!probe.evidence);
    fake::nodesLoaded=false;tick();CHECK(probe.handle==handle);CHECK(fake::probeStarts==1);
    fake::shapePending=false;tick();CHECK(probe.handle==0);CHECK(!probe.evidence);
    // Returning from a temporary navigation override retains the same outstanding engine handle.
    beginRisk();fake::shapePending=true;tick();handle=probe.handle;returnToMain(false);
    CHECK(probe.handle==handle);CHECK(fake::probeStarts==1);CHECK(!probe.evidence);
    fake::shapePending=false;tick();CHECK(fake::probeStarts==2);CHECK(!probe.evidence);
    // Even a new session must drain the old engine query first.
    beginRisk();fake::shapePending=true;tick();handle=probe.handle;
    cancel_bodyguard_drive("stop-with-pending");CHECK(probe.handle==handle);CHECK(!probe.evidence);
    start();CHECK(session.phase==Phase::Driving);tick();CHECK(probe.handle==handle);CHECK(fake::probeStarts==1);
    fake::shapePending=false;tick();CHECK(fake::probeStarts==2);CHECK(probe.handle!=handle);CHECK(!probe.evidence);
    // Idle cleanup reads results but cannot start a query or drive a car.
    cancel_bodyguard_drive("stop-new-session");int nav=fake::navCalls;tick();
    CHECK(probe.handle==0);CHECK(fake::pendingProbes.empty());CHECK(fake::navCalls==nav);
    // A pending query crossing 100m is retained, and its spatially stale result rejected.
    beginRisk();fake::shapePending=true;tick();handle=probe.handle;
    session.escape.anchored=true;session.escape.anchor={0,0,30};fake::a(10).position.x=101;
    tick();CHECK(probe.handle==handle);fake::shapePending=false;tick();CHECK(!probe.evidence);
    // Pending result 1 is not evidence; invalid result 0 permits a fresh query.
    beginRisk();fake::shapePending=true;tick();frames(2);CHECK(!probe.evidence);CHECK(session.escape.breakthroughs==0);
    fake::shapePending=false;fake::shapeStatus=0;tick();CHECK(fake::probeStarts==2);CHECK(!probe.evidence);
    // Retaliation evidence is directional: the enemy attacks, our ped has not fought back.
    begin();fake::a(8).car=0;fake::a(8).group=2;fake::a(8).combatTarget=1;
    fake::a(1).reportedTarget=8;CHECK(!actualCombat());tick();CHECK(session.verifiedThreat==8);
    CHECK(session.risk.aggressive);CHECK(session.requestedStyle==CombatStyle);
    fake::a(8).combatTarget=0;tick();CHECK(session.verifiedThreat==0);CHECK(session.risk.aggressive);
    tick(10000);CHECK(!session.risk.aggressive);
    // Non-hostile/unverified target and wanted-only input never become a shooting target.
    begin();fake::a(8).car=0;fake::a(8).group=2;fake::a(1).reportedTarget=8;tick();
    CHECK(session.verifiedThreat==0);CHECK(!session.risk.aggressive);CHECK(fake::shots==0);
    fake::wanted=1;tick();CHECK(session.risk.aggressive);CHECK(fake::shots==0);
}
void seatEngineFrame(){
    for(auto it=fake::forceQueue.begin();it!=fake::forceQueue.end();){
        if(--it->remaining>0){++it;continue;}
        auto op=*it;it=fake::forceQueue.erase(it);
        if(fake::exists(op.ped))fake::forceResult(op.ped,op.position);
    }
    for(auto it=fake::seatQueue.begin();it!=fake::seatQueue.end();) {
        if(--it->remaining>0){++it;continue;}
        auto op=*it;it=fake::seatQueue.erase(it);
        if(!fake::exists(op.ped) || !fake::exists(op.car))continue;
        if(op.leave){fake::leaveResult(op.ped,op.car);}
        else if(VEHICLE::IS_VEHICLE_SEAT_FREE(op.car,op.seat,FALSE)){
            fake::a(op.ped).car=op.car;fake::a(op.ped).seat=op.seat;fake::a(op.ped).reportedCar=-1;
        }
    }
}
void seatFrame(Tick delta=100){fake::time+=delta;seatEngineFrame();maintain_vehicle_seat_change();maintain_bodyguard_drive();}
void seatsAt(int playerSeat,int npcSeat){CHECK(fake::a(1).seat==playerSeat);CHECK(fake::a(3).seat==npcSeat);}
void seatTests(){
    using vehicle_seats_local::Stage;
    // S01, S02, S03: no-op / empty / full / ordinary NPC / registered guard.
    setup();request_vehicle_seat_change(0);request_vehicle_seat_change(-2);request_vehicle_seat_change(3);
    CHECK(fake::seatCalls.empty());request_vehicle_seat_change(2);CHECK(fake::a(1).seat==2);CHECK(fake::seatCalls.size()==1);
    setup();fake::seats=1;fake::a(1).seat=-1;fake::a(2).car=0;fake::a(3).car=0;cycle_vehicle_seat();CHECK(fake::seatCalls.empty());
    setup();fake::a(4).seat=2;spawnedENTBodyguards={2};request_vehicle_seat_change(1);seatsAt(1,0);
    CHECK(fake::a(2).seat==-1);CHECK(fake::a(4).seat==2);CHECK(fake::leaveCalls==1);
    CHECK(fake::seatCalls.size()==3);CHECK(vehicle_seats_local::tx.stage==Stage::Idle);
    for(const auto& op:fake::seatCalls)CHECK(op.leave || op.seat==0 || op.seat==1);
    setup();request_vehicle_seat_change(1);seatsAt(1,0);CHECK(registered(3));
    setup();fake::a(3).otherPlayer=true;request_vehicle_seat_change(1);CHECK(fake::seatCalls.empty());
    setup();fake::a(3).dead=true;request_vehicle_seat_change(1);CHECK(fake::seatCalls.empty());
    setup();fake::legacyBusy=true;request_vehicle_seat_change(-1);CHECK(fake::seatCalls.empty());
    // S04: all three native effects may be delayed, no repeated phase dispatch.
    setup();fake::leaveDelay=3;fake::enterDelay=2;request_vehicle_seat_change(1);
    CHECK(vehicle_seat_change_reserves(3));CHECK(bodyguard_drive_controls(3));
    request_vehicle_seat_change(2);CHECK(fake::leaveCalls==1);
    for(int i=0;i<7;++i)seatFrame();seatsAt(1,0);CHECK(fake::seatCalls.size()==3);
    CHECK(!vehicle_seat_change_reserves(3));CHECK(vehicle_seats_local::tx.stage==Stage::Idle);
    setup();fake::enterDelay=1;request_vehicle_seat_change(1);fake::a(3).sitting=false;
    seatFrame();seatFrame();CHECK(vehicle_seats_local::tx.stage==Stage::MovingNPC);
    fake::a(3).sitting=true;seatFrame();CHECK(vehicle_seats_local::tx.stage==Stage::Idle);seatsAt(1,0);
    // S05: independent failures and bounded rollback.
    setup();fake::leaveFails=true;fake::forceWarpFails=true;request_vehicle_seat_change(1);seatFrame(1000);seatsAt(0,1);
    CHECK(vehicle_seats_local::tx.stage==Stage::Idle);CHECK(fake::leaveCalls==1);CHECK(fake::immediateClearPeds.size()==2);
    setup();fake::playerEnterFails=true;request_vehicle_seat_change(1);seatFrame(1000);seatsAt(0,1);CHECK(fake::seatCalls.size()==3);
    setup();fake::npcFailureSeat=0;request_vehicle_seat_change(1);seatFrame(1000);seatsAt(0,1);CHECK(fake::seatCalls.size()==5);
    setup();fake::npcFailureSeat=0;request_vehicle_seat_change(1);fake::npcFailureSeat=1;seatFrame(1000);
    CHECK(vehicle_seats_local::tx.stage==Stage::Rollback);seatFrame(1000);CHECK(vehicle_seats_local::tx.stage==Stage::Idle);
    CHECK(fake::a(1).seat==0);CHECK(fake::a(3).car==0);
    // S06: never insert into a third party's seat; identity changes cannot redirect recovery.
    setup();fake::leaveDelay=1;fake::forceWarpDelay=1;request_vehicle_seat_change(1);seatEngineFrame();fake::a(4).seat=1;maintain_vehicle_seat_change();
    CHECK(fake::a(4).seat==1);CHECK(fake::a(1).seat==0);CHECK(fake::seatCalls.size()==1);
    setup();fake::enterDelay=1;request_vehicle_seat_change(1);seatEngineFrame();fake::a(4).seat=0;maintain_vehicle_seat_change();
    CHECK(fake::a(4).seat==0);CHECK(fake::seatCalls.size()==2);CHECK(vehicle_seats_local::tx.stage==Stage::Idle);
    for(int fault=0;fault<8;++fault){
        setup();fake::leaveDelay=20;fake::forceWarpDelay=20;request_vehicle_seat_change(1);
        if(fault==0)fake::a(3).model=456;
        if(fault==1)fake::a(3).car=11;
        if(fault==2)fake::a(10).exists=false;
        if(fault==3)fake::player=5;
        if(fault==4)fake::a(1).car=0;
        if(fault==5)fake::a(3).dead=true;
        if(fault==6)spawnedENTBodyguards={2};
        if(fault==7)fake::a(10).dead=true;
        seatFrame();CHECK(vehicle_seats_local::tx.stage==Stage::Idle);CHECK(fake::seatCalls.size()==1);
    }
    setup();fake::invalidateNpcOnPlayerMove=true;request_vehicle_seat_change(1);
    CHECK(vehicle_seats_local::tx.stage==Stage::Idle);CHECK(fake::a(1).seat==0);
    for(const auto& op:fake::seatCalls)CHECK(op.leave || op.ped==1);
    // S07: menu-equivalent request then hotkey cycles actual seat, including occupied driver seat.
    setup();request_vehicle_seat_change(1);cycle_vehicle_seat();CHECK(fake::a(1).seat==2);
    cycle_vehicle_seat();CHECK(fake::a(1).seat==-1);CHECK(fake::a(2).seat==2);
    CHECK(fake::navCalls==0);cycle_vehicle_seat();CHECK(fake::a(1).seat==0);CHECK(fake::a(3).seat==-1);
    // S08: P11 driver handoff cancels officially, even if swap later fails.
    begin();request_vehicle_seat_change(-1);CHECK(session.phase==Phase::Idle);CHECK(fake::stops==1);
    CHECK(fake::a(1).seat==-1);CHECK(fake::a(2).seat==0);int nav=fake::navCalls;tick(10000);CHECK(fake::navCalls==nav);
    begin();fake::leaveFails=true;fake::forceWarpFails=true;request_vehicle_seat_change(-1);seatFrame(1000);
    CHECK(session.phase==Phase::Idle);CHECK(fake::a(1).seat==0);CHECK(fake::a(2).seat==-1);CHECK(fake::navCalls==1);
    // S09: passenger swap during detour leaves navigation and unrelated shooting unchanged.
    beginRisk();threeBreakthroughs();tick();fake::a(4).seat=2;spawnedENTBodyguards.push_back(4);threat();frames(8);
    Vector3 target=session.target;Hash native=session.actualTask;unsigned generation=session.taskGeneration;
    int budget=session.escape.breakthroughs,retries=session.watch.retries;nav=fake::navCalls;
    fake::leaveDelay=2;fake::forceWarpDelay=2;request_vehicle_seat_change(1);CHECK(fake::a(3).flags[17]);CHECK(fake::a(2).attached);
    CHECK(vehicle_seat_change_reserves(3));CHECK(bodyguard_drive_controls(3));
    seatFrame();seatFrame();seatsAt(1,0);CHECK(fake::navCalls==nav);CHECK(session.taskGeneration==generation);
    CHECK(session.actualTask==native);CHECK(same(session.target,target));CHECK(session.escape.breakthroughs==budget);CHECK(session.watch.retries==retries);
    CHECK(fake::a(4).taskHash==DriveByTask);CHECK(fake::a(2).attached);
    begin();fake::a(4).seat=2;nav=fake::navCalls;request_vehicle_seat_change(2);CHECK(fake::navCalls==nav);CHECK(session.phase==Phase::Driving);
    // A transient sitting flag is tolerated only with authoritative passenger-seat ownership.
    begin();fake::leaveDelay=2;fake::forceWarpDelay=2;request_vehicle_seat_change(1);fake::a(1).sitting=false;
    seatFrame();CHECK(session.phase==Phase::Driving);CHECK(vehicle_seat_change_keeps_passenger(1,10));
    seatFrame();CHECK(session.phase==Phase::Driving);CHECK(vehicle_seats_local::tx.stage!=Stage::Idle);
    fake::a(1).sitting=true;seatFrame();CHECK(vehicle_seats_local::tx.stage==Stage::Idle);CHECK(fake::navCalls==1);
    begin();threat();tick(3000);request_vehicle_seat_change(0);CHECK(fake::a(2).attached);CHECK(fake::stops==0);CHECK(fake::seatCalls.empty());
    // S10, S11: cancellation, dismissal, wraparound and late leave cancellation.
    setup();fake::time=0xffffff00u;fake::leaveDelay=20;fake::forceWarpFails=true;request_vehicle_seat_change(1);seatFrame(1000);
    CHECK(vehicle_seats_local::tx.stage==Stage::Idle);CHECK(fake::seatQueue.empty());
    for(int i=0;i<25;++i)seatFrame();seatsAt(0,1);CHECK(fake::leaveCalls==1);
    setup();fake::leaveDelay=20;fake::forceWarpFails=true;request_vehicle_seat_change(1);vehicle_seat_change_before_dismiss(3);
    CHECK(vehicle_seats_local::tx.stage==Stage::Idle);CHECK(!vehicle_seat_change_reserves(3));CHECK(fake::seatQueue.empty());
    setup();fake::leaveDelay=20;fake::forceWarpFails=true;request_vehicle_seat_change(1);cancel_vehicle_seat_change("reset");cancel_vehicle_seat_change("reset");
    CHECK(fake::immediateClearPeds.size()==2);CHECK(fake::leaveCalls==1);seatsAt(0,1);
    // Direct insertion has no cancellable engine handle. A late result cannot revive our transaction.
    setup();fake::enterDelay=25;request_vehicle_seat_change(1);seatFrame(1000);seatFrame(1000);
    CHECK(vehicle_seats_local::tx.stage==Stage::Idle);int calls=static_cast<int>(fake::seatCalls.size());
    for(int i=0;i<30;++i)seatFrame();CHECK(vehicle_seats_local::tx.stage==Stage::Idle);
    CHECK(static_cast<int>(fake::seatCalls.size())==calls);CHECK(fake::navCalls==0);
    // An external NPC task superseding leave must not be cleared by our rollback.
    setup();fake::leaveFails=true;fake::forceWarpFails=true;request_vehicle_seat_change(1);fake::a(3).taskHash=55;cancel_vehicle_seat_change("reset");
    CHECK(fake::a(3).taskHash==55);CHECK(fake::clears==0);
}
void menuTests(){
    setup();fake::waypointActive=false;auto* item=make_bodyguard_drive_menu_item();CHECK(selected==Mode::Tour);
    fake::waypointActive=true;auto* again=make_bodyguard_drive_menu_item();CHECK(selected==Mode::Tour);delete again;
    item->handleRightPress();CHECK(selected==Mode::Destination);CHECK(item->isAbsorbingLeftAndRightEvents());
    fake::held=true;CHECK(item->onConfirm());CHECK(session.phase==Phase::Resolving);
    CHECK(item->onConfirm());tick();CHECK(session.phase==Phase::Driving);CHECK(fake::navCalls==1);
    item->handleRightPress();CHECK(selected==Mode::Destination);CHECK(item->onConfirm());CHECK(session.phase==Phase::Driving);
    fake::held=false;tick();fake::held=true;CHECK(item->onConfirm());CHECK(session.phase==Phase::Stopping);
    fake::speed=0;tick();tick();CHECK(session.phase==Phase::Idle);CHECK(item->onConfirm());CHECK(session.phase==Phase::Idle);
    delete item;
    setup();auto* first=make_bodyguard_drive_menu_item();CHECK(selected==Mode::Destination);delete first;
}
void rolloverTests(){
    TaskWatch watch;watch.sent(0xfffffff0u);
    CHECK(watch.observe(100,7)==Recovery::None);
    CHECK(watch.observe(4000,7)==Recovery::None);CHECK(watch.observe(4400,7)==Recovery::None);
    CHECK(watch.observe(4800,7)==Recovery::Reissue);
}
void timeStopDrivingPauseTest(){
    begin(Mode::Wander);
    auto phaseBefore=session.phase;
    int navBefore=fake::navCalls;
    auto pausedAt=fake::time;
    timeStopPaused=true;
    tick(300000);
    CHECK(session.phase==phaseBefore);CHECK(fake::navCalls==navBefore);
    timeStopPausedMs+=fake::time-pausedAt;
    timeStopPaused=false;
    tick(400);
    CHECK(session.phase==Phase::Driving);
    CHECK(fake::navCalls==navBefore);
    CHECK(!session.probeFault);
    setup();
}
#include "vehicle_teleport_gun_cases.h"
#include "vehicle_teleport_ray_cases.h"
#include "vehicle_teleport_input_cases.h"
#include "vehicle_teleport_occupancy_cases.h"
#include "vehicle_teleport_v2_cases.h"
#include "vehicle_teleport_geometry_cases.h"
#include "vehicle_teleport_hybrid_cases.h"
#include "vehicle_teleport_driver_cases.h"
#include "vehicle_teleport_v2_integration_cases.h"
#include "vehicle_seat_force_cases.h"
#include "vehicle_seat_corpse_cases.h"
int main(int argc,char** argv){
    try {
        if(argc>1 && std::string(argv[1])=="seat-corpse"){seatCorpseAllTests();std::cout<<"PASS: same-vehicle dead driver vacancy, "<<checks<<" assertions; mocked natives\n";return 0;}
        if(argc>1 && std::string(argv[1])=="mouse-repro"){gunMouseRightAimRepro();std::cout<<"PASS: physical left click with right aim, "<<checks<<" assertions\n";return 0;}
        if(argc>1 && std::string(argv[1])=="physical-input"){gunPhysicalInputAllTests();std::cout<<"PASS: physical mouse and controller input, "<<checks<<" assertions\n";return 0;}
        if(argc>1 && std::string(argv[1])=="force-repro"){seatForceRefusedExitRepro();std::cout<<"PASS: forced seat exit tracer, "<<checks<<" assertions\n";return 0;}
        if(argc>1 && std::string(argv[1])=="seat-force"){seatForceAllTests();std::cout<<"PASS: forced seat exchange, "<<checks<<" assertions\n";return 0;}
        if(argc>1 && std::string(argv[1])=="v2-integration"){gunV2IntegrationTests();std::cout<<"PASS: V2 integration, "<<checks<<" assertions\n";return 0;}
        if(argc>1 && std::string(argv[1])=="driver"){gunDriverAllTests();std::cout<<"PASS: driver seating, "<<checks<<" assertions\n";return 0;}
        if(argc>1 && std::string(argv[1])=="dead-driver-repro"){gunDeadDriverReproTest();std::cout<<"PASS: dead driver tracer, "<<checks<<" assertions\n";return 0;}
        if(argc>1 && std::string(argv[1])=="geometry"){gunGeometryTests();std::cout<<"PASS: geometry, "<<checks<<" assertions\n";return 0;}
        if(argc>1 && std::string(argv[1])=="hybrid"){gunHybridAllTests();std::cout<<"PASS: hybrid picking, "<<checks<<" assertions\n";return 0;}
        if(argc>1 && std::string(argv[1])=="hybrid-repro"){gunHybridReproTest();std::cout<<"PASS: hybrid tracer, "<<checks<<" assertions\n";return 0;}
        if(argc>1 && std::string(argv[1])=="driver-repro"){gunDriverPriorityReproTest();std::cout<<"PASS: driver priority tracer, "<<checks<<" assertions\n";return 0;}
        if(argc>1 && std::string(argv[1])=="occupancy-source") {gunOccupancyRequestReproTest(argc>2 ? std::stoi(argv[2]) : 20);std::cout<<"PASS: teleport source occupancy, "<<checks<<" assertions\n";return 0;}
        if(argc>1 && std::string(argv[1])=="occupancy") {gunOccupancyAllTests();std::cout<<"PASS: teleport occupancy, "<<checks<<" assertions\n";return 0;}
        if(argc>1 && std::string(argv[1])=="ray") {gunRayAllTests();std::cout<<"PASS: teleport ray acquisition and lifecycle, "<<checks<<" assertions\n";return 0;}
        rejectionTests();routeAndRecoveryTests();stoppingAndOwnershipTests();nodeAndTourTests();combatTests();revisionTests();resolvingCombatAndWeaponTests();riskTests();escapeTests();escapeIntegrationTests();cacheProbeAndRiskTests();timeStopDrivingPauseTest();int seatStart=checks;seatTests();int seatChecks=checks-seatStart;menuTests();rolloverTests();
        int gunStartChecks=checks;gunOccupancyAllTests();gunRayAllTests();gunPhysicalInputAllTests();gunRollbackSittingTests();gunInputTests();gunTargetAndSeatTests();gunTransactionTests();gunCoordinationTests();
        int legacyChecks=checks;gunGeometryTests();gunHybridAllTests();gunDriverAllTests();gunV2IntegrationTests();int gunChecks=checks-gunStartChecks;
        int forceStart=checks;seatForceAllTests();seatCorpseAllTests();int forceChecks=checks-forceStart;
        std::cout<<"PASS: production bodyguard + seat + teleport controllers, "<<checks<<" assertions ("<<(gunStartChecks-seatChecks)<<" P11 regression + "<<seatChecks<<" seat + "<<gunChecks<<" teleport + "<<forceChecks<<" forced seat); legacy_total="<<legacyChecks<<"; mocked natives, no in-game validation\n";
    } catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}
}
