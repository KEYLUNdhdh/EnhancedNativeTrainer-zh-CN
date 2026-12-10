#include "time_stop.h"
#include "time_stop_memory.h"
#include "vehicle_ride_state.h"
#include "vehicle_seats.h"
#include "vehicle_teleport_gun.h"
#include "bodyguard_drive.h"
#include "rope_gun.h"
#include "airbrake.h"
#include "propplacement.h"
#include "time.h"
#include "script.h"
#include "../io/config_io.h"
#include "../io/keyboard.h"
#include "../io/controller.h"
#include "../io/translation.h"
#include "../debug/debuglog.h"
#include <windows.h>
#include <algorithm>
#include <cmath>
#include <map>
#include <sstream>
#include <string>
#include <fstream>
#ifdef min
#undef min
#endif
#ifdef max
#undef max
#endif

extern int functionIDs[9];
extern bool featureGravityGun;
extern ChangeTrackedValue<int> timeFlowRateIndex;
extern bool featureTimeSynced;

namespace time_stop_runtime {
using namespace time_stop;
constexpr int AnimationPoolFlag=292; // Same native flag as V1.3; see compatibility note.
constexpr int BlockingEventsFlag=17,NoCriticalHitsFlag=2,KeepTasksFlag=16;
constexpr const char* KeyNames[]={"time_stop_toggle","time_stop_target","time_stop_vehicle"};
constexpr const char* ControllerNames[]={"KEY_TIME_STOP_TOGGLE","KEY_TIME_STOP_TARGET","KEY_TIME_STOP_VEHICLE"};
constexpr const char* HotkeyNames[]={"hotkey_1","hotkey_2","hotkey_3","hotkey_4","hotkey_5","hotkey_6","hotkey_7","hotkey_8","hotkey_9"};
constexpr int ActionBase=174;
bool focused(){DWORD process=0;HWND window=GetForegroundWindow();return window&&GetWindowThreadProcessId(window,&process)&&process==GetCurrentProcessId();}
Tick now(){return static_cast<Tick>(MISC::GET_GAME_TIMER());}
Vec vec(Vector3 p){return {p.x,p.y,p.z};}
bool keyHeld(int action){
    if(!get_config())return false;
    bool held=IsKeyDown(std::string(KeyNames[action]));
    auto bind=controller_binds.find(ControllerNames[action]);
    if(bind!=controller_binds.end()&&bind->second.primary!=CONTROLLER_BUTTON_NONE){
        auto down=[&](int slot){return is_bind_pressed(ControllerNames[action],slot)||is_bind_disabled_pressed(ControllerNames[action],slot);};
        held=held||(down(1)&&(bind->second.secondary==CONTROLLER_BUTTON_NONE||down(2)));
    }
    for(int i=0;i<9;++i)if(functionIDs[i]==ActionBase+action)held=held||IsKeyDown(std::string(HotkeyNames[i]));
    return held;
}
std::uint64_t keySignature(){
    if(!get_config())return 0;
    std::uint64_t value=1469598103934665603ULL;
    auto mix=[&](std::uint64_t v){value=(value^v)*1099511628211ULL;};
    for(auto name:KeyNames){auto k=get_config()->get_key_config()->get_key(name);if(k){mix(k->keyCode);mix(k->modCtrl);mix(k->modAlt);mix(k->modShift);}}
    for(int i=0;i<9;++i){mix(functionIDs[i]);auto k=get_config()->get_key_config()->get_key(HotkeyNames[i]);if(k){mix(k->keyCode);mix(k->modCtrl);mix(k->modAlt);mix(k->modShift);}}
    for(auto name:ControllerNames){auto i=controller_binds.find(name);if(i!=controller_binds.end()){mix(i->second.primary);mix(i->second.secondary);}}
    return value;
}

// Sparse state transitions only. Unlike the optional per-frame ENT debug log,
// this remains available in Release without enabling rope/native trace output.
void writeTimeStopStatus(const std::string& text){
    const auto directory=GetCurrentModulePath()+"Enhanced Native Trainer";
    CreateDirectoryA(directory.c_str(),nullptr);
    std::ofstream out(directory+"\\time-stop-status.log",std::ios::app);
    out<<text<<std::endl;
}

class NativeHost : public Host {
    std::vector<Identity> cached;
    bool environmentOwned=false,mobilityOwned=false;
    Tick worldFreezeFrame=0;
    bool readerReported=false;
    float wind=0,ocean=0;
    int hour=0,minute=0,second=0,ownTimecycle=-1;
    std::map<std::string,Tick> messages;
    std::set<std::uintptr_t> playerItems;
    std::map<int,Identity> playerVehicleGroup,enteringVehicleGroup;
public:
    FrozenReader reader;
    Context latest;
    Context context() override {
        Context c;c.player=PLAYER::PLAYER_PED_ID();
        c.safe=c.player&&ENTITY::DOES_ENTITY_EXIST(c.player)&&!PED::IS_PED_DEAD_OR_DYING(c.player,TRUE)&&
            !NETWORK::NETWORK_IS_GAME_IN_PROGRESS()&&!STREAMING::IS_PLAYER_SWITCH_IN_PROGRESS()&&!CUTSCENE::IS_CUTSCENE_ACTIVE();
        if(c.safe){
            c.playerAddress=reader.address(c.player);
            auto ride=vehicle_ride::resolve(c.player);if(ride.state==vehicle_ride::State::Seated)c.vehicle=ride.vehicle;
            Vehicle entering=c.vehicle?0:PED::GET_VEHICLE_PED_IS_TRYING_TO_ENTER(c.player);
            if(entering&&ENTITY::DOES_ENTITY_EXIST(entering)&&ENTITY::GET_ENTITY_TYPE(entering)==2)c.enteringVehicle=entering;
        }
        c.blocked=is_in_airbrake_mode()||is_in_prop_placement_mode()||featureGravityGun||featureRopeGun||vehicle_seat_change_busy()||vehicle_teleport_gun_busy();
        if(c.playerAddress!=latest.playerAddress)playerItems.clear();
        if(c.safe){auto held=WEAPON::GET_CURRENT_PED_WEAPON_ENTITY_INDEX(c.player,0);if(held)playerItems.insert(reader.address(held));}
        latest=c;
        playerVehicleGroup.clear();enteringVehicleGroup.clear();
        if(c.vehicle)for(const auto& id:group(c.vehicle))playerVehicleGroup[id.handle]=id;
        if(c.enteringVehicle)for(const auto& id:group(c.enteringVehicle))enteringVehicleGroup[id.handle]=id;
        return c;
    }
    void beginProbeAttempt() override{reader.retry();readerReported=false;}
    Probe probe() override{
        auto result=reader.poll(latest.player,now());
        if(result==Probe::Pending)readerReported=false;
        else if(!readerReported){readerReported=true;event(result==Probe::Ready?"reader-ready":"reader-rejected");}
        return result;
    }
    Tick frameNumber()const override{return static_cast<Tick>(MISC::GET_FRAME_COUNT());}
    Identity identity(Entity e,Kind hint=Kind::Object){
        Identity id;if(!e||!ENTITY::DOES_ENTITY_EXIST(e))return id;
        int type=ENTITY::GET_ENTITY_TYPE(e);if(type<1||type>3)return id;
        id.handle=e;id.model=ENTITY::GET_ENTITY_MODEL(e);id.address=reader.address(e);
        id.kind=hint==Kind::Projectile?hint:static_cast<Kind>(type);return id;
    }
    bool same(const Identity& id) override {
        return id.handle&&ENTITY::DOES_ENTITY_EXIST(id.handle)&&reader.address(id.handle)==id.address&&
            ENTITY::GET_ENTITY_MODEL(id.handle)==id.model&&
            ENTITY::GET_ENTITY_TYPE(id.handle)==(id.kind==Kind::Projectile?3:static_cast<int>(id.kind));
    }
    std::vector<Identity> entities() override {
        cached.clear();
        using Enumerate=int(*)(int*,int);
        const Enumerate calls[]={worldGetAllPeds,worldGetAllVehicles,worldGetAllObjects};
        for(auto enumerate:calls){
            std::vector<int> handles(1024);int count=0;
            for(;;){count=enumerate(handles.data(),static_cast<int>(handles.size()));if(count<static_cast<int>(handles.size())||handles.size()>=16384)break;handles.resize(handles.size()*2);}
            if(count==static_cast<int>(handles.size()))event("pool-truncated");
            count=std::max(0,std::min(count,static_cast<int>(handles.size())));
            for(int i=0;i<count;++i){auto id=identity(handles[i]);if(id.address)cached.push_back(id);}
        }
        // The SDK has no complete projectile enumerator. Native queries below
        // recover recognized projectiles; never pretend the object pool is one.
        const char* weapons[]={"WEAPON_RPG","WEAPON_HOMINGLAUNCHER","WEAPON_GRENADELAUNCHER","WEAPON_GRENADE","WEAPON_STICKYBOMB","WEAPON_MOLOTOV","WEAPON_FLAREGUN"};
        for(auto weapon:weapons){
            Vector3 at{};Object e=0;
            if(MISC::GET_PROJECTILE_OF_PROJECTILE_TYPE_WITHIN_DISTANCE(latest.player,MISC::GET_HASH_KEY(weapon),6000.0f,&at,&e,FALSE)){
                auto id=identity(e,Kind::Projectile);if(id.address){
                    auto found=std::find_if(cached.begin(),cached.end(),[&](const Identity& x){return x.handle==e;});
                    if(found==cached.end())cached.push_back(id);else *found=id;
                }
            }
            Object own=0;
            if(MISC::GET_PROJECTILE_OF_PROJECTILE_TYPE_WITHIN_DISTANCE(latest.player,MISC::GET_HASH_KEY(weapon),6000.0f,&at,&own,TRUE)){
                auto id=identity(own,Kind::Projectile);id.playerOwned=true;
                if(id.address){
                    auto found=std::find_if(cached.begin(),cached.end(),[&](const Identity& x){return x.handle==own;});
                    if(found==cached.end())cached.push_back(id);else *found=id;
                }
            }
        }
        return cached;
    }
    std::vector<Identity> group(int target) override {
        std::vector<Identity> ids;auto id=identity(target);if(!id.address)return ids;
        if(id.kind==Kind::Ped&&PED::IS_PED_IN_ANY_VEHICLE(target,FALSE)){
            Vehicle v=PED::GET_VEHICLE_PED_IS_IN(target,FALSE);if(v)return group(v);
        }
        if(id.kind!=Kind::Vehicle){ids.push_back(id);return ids;}
        std::deque<int> vehicles{target};std::set<int> seen;
        while(!vehicles.empty()&&seen.size()<16){
            auto vehicle=vehicles.front();vehicles.pop_front();
            if(!seen.insert(vehicle).second)continue;
            auto car=identity(vehicle);if(!car.address||car.kind!=Kind::Vehicle)continue;
            ids.push_back(car);
            int seats=std::min(64,VEHICLE::GET_VEHICLE_MODEL_NUMBER_OF_SEATS(car.model));
            for(int seat=-1;seat<seats-1;++seat){auto p=identity(VEHICLE::GET_PED_IN_VEHICLE_SEAT(vehicle,seat,FALSE));if(p.address)ids.push_back(p);}
            Vehicle trailer=0;if(VEHICLE::GET_VEHICLE_TRAILER_VEHICLE(vehicle,&trailer)&&trailer)vehicles.push_back(trailer);
        }
        return ids;
    }
    bool eligible(const Identity& id,const Settings& s,bool world) override {
        if(id.handle==latest.player)return false;
        if(!same(id))return false;
        auto entry=enteringVehicleGroup.find(id.handle);
        if(entry!=enteringVehicleGroup.end()&&entry->second==id)return false;
        auto own=playerVehicleGroup.find(id.handle);
        if(!s.freezePlayerVehicle&&own!=playerVehicleGroup.end()&&own->second==id)return false;
        // V1.3 relinquishes attached props; moving their coordinates would pull
        // the parent or fight a held-item/attachment script.
        if(id.kind==Kind::Object&&ENTITY::IS_ENTITY_ATTACHED(id.handle))return false;
        if(vehicle_seat_change_reserves(id.handle)||vehicle_teleport_gun_reserves(id.handle))return false;
        if(id.kind==Kind::Vehicle&&(vehicle_seat_change_in_vehicle(id.handle)||vehicle_teleport_gun_in_vehicle(id.handle)))return false;
        if(!world&&(bodyguard_drive_controls(id.handle)||bodyguard_drive_owns_vehicle(id.handle)))return false;
        if(id.kind==Kind::Ped){
            if(PED::IS_PED_A_PLAYER(id.handle))return false;
            if(s.excludeGroupMembers&&PED::IS_PED_GROUP_MEMBER(id.handle,PLAYER::GET_PLAYER_GROUP(PLAYER::PLAYER_ID())))return false;
            if(!s.freezePlayerVehicle&&latest.vehicle&&PED::IS_PED_SITTING_IN_VEHICLE(id.handle,latest.vehicle))return false;
        }
        if(!s.freezePlayerVehicle&&id.handle==latest.vehicle)return false;
        if(!s.freezePlayerThrownItems&&(id.kind==Kind::Object||id.kind==Kind::Projectile)){
            if(ENTITY::IS_ENTITY_ATTACHED_TO_ENTITY(id.handle,latest.player)){playerItems.insert(id.address);return false;}
            if(playerItems.count(id.address)||id.playerOwned)return false;
        }
        return true;
    }
    bool snapshot(const Identity& id,Snapshot& s) override {
        if(!same(id))return false;
        if(!reader.frozen(id.handle,s.wasFrozen)){event("snapshot-reader-failed",id.handle);return false;}
        s.position=vec(ENTITY::GET_ENTITY_COORDS(id.handle,TRUE));s.velocity=vec(ENTITY::GET_ENTITY_VELOCITY(id.handle));s.angular=vec(ENTITY::GET_ENTITY_ROTATION_VELOCITY(id.handle));
        ENTITY::GET_ENTITY_QUATERNION(id.handle,&s.quaternion[0],&s.quaternion[1],&s.quaternion[2],&s.quaternion[3]);
        for(float q:s.quaternion)if(!std::isfinite(q))return false;
        s.health=ENTITY::GET_ENTITY_HEALTH(id.handle);s.maxHealth=ENTITY::GET_ENTITY_MAX_HEALTH(id.handle);
        if(id.kind==Kind::Ped){
            s.pedAlive=!PED::IS_PED_DEAD_OR_DYING(id.handle,TRUE);s.canRagdoll=PED::CAN_PED_RAGDOLL(id.handle);
            s.animationFlag=PED::GET_PED_CONFIG_FLAG(id.handle,AnimationPoolFlag,TRUE);
            s.blockingEvents=PED::GET_PED_CONFIG_FLAG(id.handle,BlockingEventsFlag,TRUE);
            s.noCriticalHits=PED::GET_PED_CONFIG_FLAG(id.handle,NoCriticalHitsFlag,TRUE);
            s.keepTasks=PED::GET_PED_CONFIG_FLAG(id.handle,KeepTasksFlag,TRUE);
            s.pedWasInVehicle=PED::IS_PED_IN_ANY_VEHICLE(id.handle,FALSE)!=FALSE;
            s.armour=PED::GET_PED_ARMOUR(id.handle);
        }else if(id.kind==Kind::Vehicle){
            s.vehicleTrain=VEHICLE::IS_THIS_MODEL_A_TRAIN(id.model);s.vehicleHeli=VEHICLE::IS_THIS_MODEL_A_HELI(id.model);
            s.engineHealth=VEHICLE::GET_VEHICLE_ENGINE_HEALTH(id.handle);s.bodyHealth=VEHICLE::GET_VEHICLE_BODY_HEALTH(id.handle);s.tankHealth=VEHICLE::GET_VEHICLE_PETROL_TANK_HEALTH(id.handle);
            if(!std::isfinite(s.engineHealth)||!std::isfinite(s.bodyHealth)||!std::isfinite(s.tankHealth))return false;
            // Runtime code may differ from its disk image. Only the admitted
            // version + successful native probe + unique Enhanced instruction
            // match + bounded float read can enable this optional field.
            s.rotorKnown=s.vehicleHeli&&reader.rotorSpeed(id.handle,s.rotorSpeed);
            if(s.vehicleHeli&&!s.rotorKnown)event("rotor-reader-unavailable",id.handle);
        }
        return true;
    }
    bool freeze(Snapshot& s) override {
        const auto e=s.id.handle;
        // External pre-frozen entities keep all their original flags and momentum.
        if(s.wasFrozen)return true;
        if(s.id.kind==Kind::Projectile){
            s.projectileRegistered=true;s.projectileFirstSeen=now();
            if(lengthSquared(s.velocity)<=1.0f){
                auto forward=vec(ENTITY::GET_ENTITY_FORWARD_VECTOR(e));
                if(!finite(forward))return false;
                s.velocity={forward.x*55.0f,forward.y*55.0f,forward.z*55.0f};
            }
            auto player=vec(ENTITY::GET_ENTITY_COORDS(latest.player,TRUE));
            Vec relative{s.position.x-player.x,s.position.y-player.y,s.position.z-player.z};
            if(!environmentOwned||frameNumber()==worldFreezeFrame||lengthSquared(relative)>=4.84f)return lockProjectile(s);
            return true;
        }
        if(!s.pedWasInVehicle){
            s.positionOwned=true;ENTITY::FREEZE_ENTITY_POSITION(e,TRUE);
            ENTITY::SET_ENTITY_VELOCITY(e,0,0,0);ENTITY::SET_ENTITY_ANGULAR_VELOCITY(e,0,0,0);
        }
        if(s.id.kind==Kind::Ped&&s.pedAlive){
            if(s.options.freezeAnimations){
                s.animationsOwned=true;
                if(!s.pedWasInVehicle)PED::SET_PED_CONFIG_FLAG(e,AnimationPoolFlag,TRUE);
                PED::SET_BLOCKING_OF_NON_TEMPORARY_EVENTS(e,TRUE);
                PED::SET_PED_KEEP_TASK(e,TRUE);
                PED::SET_PED_SHOOT_RATE(e,0);
                PED::SET_PED_MOVE_RATE_OVERRIDE(e,0.0f);
                PED::SET_PED_CAN_RAGDOLL(e,FALSE);
            }
            if(s.options.delayedDamage&&s.health>0&&s.maxHealth>0&&s.maxHealth<45000){
                s.bufferMaxHealth=std::min(65000,std::max(s.maxHealth,s.health)+20000);
                s.bufferHealth=s.bufferMaxHealth;
                s.damageOwned=true;
                PED::SET_PED_MAX_HEALTH(e,s.bufferMaxHealth);
                ENTITY::SET_ENTITY_HEALTH(e,s.bufferHealth,0,0);
                PED::SET_PED_SUFFERS_CRITICAL_HITS(e,FALSE);
            }
        }
        if(s.vehicleTrain){VEHICLE::SET_TRAIN_CRUISE_SPEED(e,0);VEHICLE::SET_TRAIN_SPEED(e,0);}
        if(s.vehicleHeli&&s.rotorKnown)VEHICLE::SET_HELI_BLADES_SPEED(e,0);
        if(s.id.kind==Kind::Vehicle&&s.options.delayedDamage&&s.health>0&&s.engineHealth>0&&s.bodyHealth>0&&s.tankHealth>=0){
            s.vehicleDamageOwned=true;
            VEHICLE::SET_VEHICLE_ENGINE_HEALTH(e,std::max(s.engineHealth,1000.0f)+20000.0f);
            VEHICLE::SET_VEHICLE_BODY_HEALTH(e,std::max(s.bodyHealth,1000.0f)+20000.0f);
            VEHICLE::SET_VEHICLE_PETROL_TANK_HEALTH(e,std::max(s.tankHealth,1000.0f)+20000.0f);
            s.engineBuffer=VEHICLE::GET_VEHICLE_ENGINE_HEALTH(e);s.bodyBuffer=VEHICLE::GET_VEHICLE_BODY_HEALTH(e);s.tankBuffer=VEHICLE::GET_VEHICLE_PETROL_TANK_HEALTH(e);
            if(!std::isfinite(s.engineBuffer)||!std::isfinite(s.bodyBuffer)||!std::isfinite(s.tankBuffer))return false;
        }
        return true;
    }
    bool lockProjectile(Snapshot& s){
        const auto e=s.id.handle;
        bool frozen=false;
        if(!reader.frozen(e,frozen))return false;
        if(frozen&&!s.positionOwned){s.wasFrozen=true;s.projectileLocked=true;return true;}
        auto position=vec(ENTITY::GET_ENTITY_COORDS(e,TRUE));
        auto velocity=vec(ENTITY::GET_ENTITY_VELOCITY(e));
        std::array<float,4> rotation{};
        ENTITY::GET_ENTITY_QUATERNION(e,&rotation[0],&rotation[1],&rotation[2],&rotation[3]);
        if(!finite(position)||!finite(velocity))return false;
        for(float q:rotation)if(!std::isfinite(q))return false;
        if(lengthSquared(velocity)>1.0f)s.velocity=velocity;
        s.position=position;s.quaternion=rotation;
        BOOL p[8]{};
        if(ENTITY::GET_ENTITY_PROOFS(e,&p[0],&p[1],&p[2],&p[3],&p[4],&p[5],&p[6],&p[7])){
            s.originalCollisionProof=p[3]!=FALSE;s.collisionProofOwned=true;
            ENTITY::SET_ENTITY_PROOFS(e,p[0],p[1],p[2],TRUE,p[4],p[5],p[6],p[7]);
        }
        s.positionOwned=true;
        ENTITY::FREEZE_ENTITY_POSITION(e,TRUE);
        s.projectileLocked=true;
        return true;
    }
    void maintain(Snapshot& s) override {
        if(s.wasFrozen)return;
        int e=s.id.handle;
        if(s.projectileRegistered&&!s.projectileLocked){
            auto p=vec(ENTITY::GET_ENTITY_COORDS(e,TRUE));
            auto player=vec(ENTITY::GET_ENTITY_COORDS(latest.player,TRUE));
            Vec relative{p.x-player.x,p.y-player.y,p.z-player.z};
            if(static_cast<Tick>(now()-s.projectileFirstSeen)>=60||(finite(relative)&&lengthSquared(relative)>=3.5f))lockProjectile(s);
            return;
        }
        auto actual=vec(ENTITY::GET_ENTITY_VELOCITY(e));
        auto angular=vec(ENTITY::GET_ENTITY_ROTATION_VELOCITY(e));
        if(s.id.kind!=Kind::Projectile&&finite(actual)&&lengthSquared(actual)>0.01f){s.impactVelocity=actual;s.impactAngular=angular;s.impactObserved=true;}
        if(s.id.kind!=Kind::Projectile&&latest.vehicle&&latest.vehicle!=e&&ENTITY::IS_ENTITY_TOUCHING_ENTITY(e,latest.vehicle)){
            auto impact=vec(ENTITY::GET_ENTITY_VELOCITY(latest.vehicle));
            if(finite(impact)&&lengthSquared(impact)>1){s.impactVelocity=impact;s.impactObserved=true;}
        }
        if(s.damageOwned){
            int health=ENTITY::GET_ENTITY_HEALTH(e);
            if(health<=0||PED::IS_PED_DEAD_OR_DYING(e,TRUE)){s.bufferExhausted=true;event("damage-buffer-exhausted",e);}
            else if(!s.bufferExhausted&&health<s.bufferHealth){s.damage+=s.bufferHealth-health;ENTITY::SET_ENTITY_HEALTH(e,s.bufferHealth,0,0);}
        }
        if(s.vehicleDamageOwned){
            const float engine=VEHICLE::GET_VEHICLE_ENGINE_HEALTH(e),body=VEHICLE::GET_VEHICLE_BODY_HEALTH(e),tank=VEHICLE::GET_VEHICLE_PETROL_TANK_HEALTH(e);
            if(std::isfinite(engine)&&engine<s.engineBuffer){s.engineDamage+=s.engineBuffer-engine;VEHICLE::SET_VEHICLE_ENGINE_HEALTH(e,s.engineBuffer);}
            if(std::isfinite(body)&&body<s.bodyBuffer){s.bodyDamage+=s.bodyBuffer-body;VEHICLE::SET_VEHICLE_BODY_HEALTH(e,s.bodyBuffer);}
            if(std::isfinite(tank)&&tank<s.tankBuffer){s.tankDamage+=s.tankBuffer-tank;VEHICLE::SET_VEHICLE_PETROL_TANK_HEALTH(e,s.tankBuffer);}
        }
        ++s.maintainedFrames;
        const bool seated=s.id.kind==Kind::Ped&&PED::IS_PED_IN_ANY_VEHICLE(e,FALSE);
        if(s.animationsOwned){
            PED::SET_PED_MOVE_RATE_OVERRIDE(e,0.0f);
            if(!s.pedWasInVehicle||s.maintainedFrames>=2)PED::SET_PED_CONFIG_FLAG(e,AnimationPoolFlag,TRUE);
        }
        if(s.vehicleTrain){VEHICLE::SET_TRAIN_SPEED(e,0);VEHICLE::SET_TRAIN_CRUISE_SPEED(e,0);}
        if(s.vehicleHeli&&s.rotorKnown)VEHICLE::SET_HELI_BLADES_SPEED(e,0);
        if(!seated){
            bool frozen=false;
            if(!reader.frozen(e,frozen)||!frozen)ENTITY::FREEZE_ENTITY_POSITION(e,TRUE);
            s.positionOwned=true;
            const auto position=vec(ENTITY::GET_ENTITY_COORDS(e,TRUE));
            Vec drift{position.x-s.position.x,position.y-s.position.y,position.z-s.position.z};
            const float threshold=s.id.kind==Kind::Projectile?0.0009f:0.0025f;
            if(finite(position)&&lengthSquared(drift)>threshold&&!ENTITY::IS_ENTITY_ATTACHED(e)){
                ENTITY::SET_ENTITY_COORDS_NO_OFFSET(e,s.position.x,s.position.y,s.position.z,FALSE,FALSE,FALSE);
                ENTITY::SET_ENTITY_QUATERNION(e,s.quaternion[0],s.quaternion[1],s.quaternion[2],s.quaternion[3]);
            }
            ENTITY::SET_ENTITY_VELOCITY(e,0,0,0);ENTITY::SET_ENTITY_ANGULAR_VELOCITY(e,0,0,0);
        }
    }
    void restore(Snapshot& s,bool settle) override {
        if(s.wasFrozen)return;
        // A registered projectile released before locking has never been
        // mutated; do not rewind its live position, speed or proof flags.
        if(s.projectileRegistered&&!s.projectileLocked)return;
        int e=s.id.handle;
        // Capture the last engine damage/impulse before restoring, including a
        // release between scheduled maintenance samples.
        maintain(s);
        if(s.animationsOwned){
            PED::SET_PED_CONFIG_FLAG(e,AnimationPoolFlag,s.animationFlag);
            PED::SET_BLOCKING_OF_NON_TEMPORARY_EVENTS(e,s.blockingEvents);
            PED::SET_PED_KEEP_TASK(e,s.keepTasks);
            PED::SET_PED_MOVE_RATE_OVERRIDE(e,1.0f);
            // No shoot-rate getter exists in the pinned SDK. V1.3 likewise
            // restores its documented neutral value of 100.
            PED::SET_PED_SHOOT_RATE(e,100);
            PED::SET_PED_CAN_RAGDOLL(e,s.canRagdoll);
        }
        if(s.damageOwned){
            PED::SET_PED_MAX_HEALTH(e,s.maxHealth);
            PED::SET_PED_SUFFERS_CRITICAL_HITS(e,!s.noCriticalHits);
            if(!s.bufferExhausted)ENTITY::SET_ENTITY_HEALTH(e,s.health,0,0);
            if(!settle&&!s.bufferExhausted)PED::SET_PED_ARMOUR(e,s.armour);
            // Armour was consumed by the real engine while the buffer was active;
            // apply health loss without consuming it for a second time.
            if(settle&&!s.bufferExhausted&&s.damage>0){
                int damage=static_cast<int>(std::min(1000000.0,s.damage*s.options.damageScale));
                PED::APPLY_DAMAGE_TO_PED(e,damage,FALSE,0,0);
            }
        }
        if(s.positionOwned)ENTITY::FREEZE_ENTITY_POSITION(e,FALSE);
        if(s.collisionProofOwned){
            BOOL p[8]{};
            if(ENTITY::GET_ENTITY_PROOFS(e,&p[0],&p[1],&p[2],&p[3],&p[4],&p[5],&p[6],&p[7]))
                ENTITY::SET_ENTITY_PROOFS(e,p[0],p[1],p[2],s.originalCollisionProof,p[4],p[5],p[6],p[7]);
        }
        if(s.vehicleDamageOwned){
            float scale=settle?s.options.damageScale:0;
            VEHICLE::SET_VEHICLE_ENGINE_HEALTH(e,std::max(-4000.0f,s.engineHealth-static_cast<float>(s.engineDamage)*scale));
            VEHICLE::SET_VEHICLE_BODY_HEALTH(e,std::max(0.0f,s.bodyHealth-static_cast<float>(s.bodyDamage)*scale));
            VEHICLE::SET_VEHICLE_PETROL_TANK_HEALTH(e,std::max(-4000.0f,s.tankHealth-static_cast<float>(s.tankDamage)*scale));
        }
        Vec velocity=settle&&s.impactObserved?s.impactVelocity:s.velocity;
        Vec angular=settle&&s.impactObserved?s.impactAngular:s.angular;
        if(!finite(velocity))velocity=s.velocity;if(!finite(angular))angular=s.angular;
        if(s.vehicleTrain){
            auto forward=vec(ENTITY::GET_ENTITY_FORWARD_VECTOR(e));
            float speed=velocity.x*forward.x+velocity.y*forward.y+velocity.z*forward.z;
            VEHICLE::SET_TRAIN_SPEED(e,speed);VEHICLE::SET_TRAIN_CRUISE_SPEED(e,speed);
        }
        if(s.vehicleHeli&&s.rotorKnown)VEHICLE::SET_HELI_BLADES_SPEED(e,s.rotorSpeed);
        const bool seated=s.id.kind==Kind::Ped&&PED::IS_PED_IN_ANY_VEHICLE(e,FALSE);
        s.resumeRagdoll=s.id.kind==Kind::Ped&&s.canRagdoll&&s.impactObserved&&settle&&!seated;
        if(s.resumeRagdoll)PED::SET_PED_TO_RAGDOLL(e,2500,3000,0,FALSE,FALSE,FALSE);
        // Seated peds inherit vehicle motion; writing their velocity can affect
        // the entire occupied vehicle and undo the driver's restored momentum.
        if(seated)return;
        PHYSICS::ACTIVATE_PHYSICS(e);
        ENTITY::SET_ENTITY_VELOCITY(e,velocity.x,velocity.y,velocity.z);
        ENTITY::SET_ENTITY_ANGULAR_VELOCITY(e,angular.x,angular.y,angular.z);
        if(settle){
            s.resumeVelocity=velocity;s.resumeAngular=angular;
            s.momentumFrames=s.id.kind==Kind::Vehicle?3u:(s.resumeRagdoll?4u:0u);
        }
    }
    bool reapplyMomentum(Snapshot& s) override {
        const auto e=s.id.handle;
        if(!same(s.id)||vehicle_seat_change_reserves(e)||vehicle_teleport_gun_reserves(e)||
           vehicle_seat_change_in_vehicle(e)||vehicle_teleport_gun_in_vehicle(e))return false;
        bool frozen=false;if(!reader.frozen(e,frozen)||frozen)return false;
        if(s.id.kind==Kind::Ped&&PED::IS_PED_IN_ANY_VEHICLE(e,FALSE))return false;
        PHYSICS::ACTIVATE_PHYSICS(e);
        if(s.resumeRagdoll&&!PED::IS_PED_DEAD_OR_DYING(e,TRUE)&&!PED::IS_PED_RAGDOLL(e))PED::SET_PED_TO_RAGDOLL(e,2500,3000,0,FALSE,FALSE,FALSE);
        ENTITY::SET_ENTITY_VELOCITY(e,s.resumeVelocity.x,s.resumeVelocity.y,s.resumeVelocity.z);
        ENTITY::SET_ENTITY_ANGULAR_VELOCITY(e,s.resumeAngular.x,s.resumeAngular.y,s.resumeAngular.z);
        if(s.id.kind==Kind::Ped)s.resumeVelocity.z-=0.16f;
        return true;
    }
    void environment(bool active,const Settings& s) override {
        if(active){
            if(environmentOwned)return;
            environmentOwned=true;
            worldFreezeFrame=frameNumber();
            wind=MISC::GET_WIND_SPEED();ocean=WATER::GET_DEEP_OCEAN_SCALER();
            hour=CLOCK::GET_CLOCK_HOURS();minute=CLOCK::GET_CLOCK_MINUTES();second=CLOCK::GET_CLOCK_SECONDS();
            MISC::SET_WIND_SPEED(0);WATER::SET_DEEP_OCEAN_SCALER(0);
            if(s.effects&&GRAPHICS::GET_TIMECYCLE_MODIFIER_INDEX()<0){GRAPHICS::SET_TIMECYCLE_MODIFIER("hud_def_desatcrunch");GRAPHICS::SET_TIMECYCLE_MODIFIER_STRENGTH(s.effectStrength);ownTimecycle=GRAPHICS::GET_TIMECYCLE_MODIFIER_INDEX();}
            if(s.sounds&&s.volume>0)AUDIO::PLAY_SOUND_FRONTEND(-1,"FocusIn","HintCamSounds",TRUE);
            set_status_text(tr("TimeStop.Started","Time stopped."));
        }else{
            if(!environmentOwned)return;environmentOwned=false;
            MISC::SET_WIND_SPEED(wind);WATER::SET_DEEP_OCEAN_SCALER(ocean);
            if(ownTimecycle>=0&&GRAPHICS::GET_TIMECYCLE_MODIFIER_INDEX()==ownTimecycle)GRAPHICS::CLEAR_TIMECYCLE_MODIFIER();
            ownTimecycle=-1;restore_time_stop_clock();mobilityOwned=false;
            if(s.sounds&&s.volume>0)AUDIO::PLAY_SOUND_FRONTEND(-1,"FocusOut","HintCamSounds",TRUE);
            set_status_text(tr("TimeStop.Restored","Time resumed."));
        }
    }
    void maintainEnvironment(const Settings& s){
        if(!environmentOwned)return;
        ensurePlayerMobile();
        MISC::SET_TIME_SCALE(1.0f);MISC::SET_WIND_SPEED(0);
        CLOCK::PAUSE_CLOCK(TRUE);CLOCK::SET_CLOCK_TIME(hour,minute,second);
        // Density overrides are per frame; no persistent population budgets or
        // global pool writes are used. New loaded entities are still captured.
        PED::SET_PED_DENSITY_MULTIPLIER_THIS_FRAME(0);
        VEHICLE::SET_VEHICLE_DENSITY_MULTIPLIER_THIS_FRAME(0);
        if(s.showText)set_status_text(tr("TimeStop.Active","Time stop active. Use the assigned toggle key to resume."),1);
    }
    void ensurePlayerMobile(){
        if(!latest.safe)return;
        mobilityOwned=true;
        ENTITY::FREEZE_ENTITY_POSITION(latest.player,FALSE);
        PED::SET_PED_MOVE_RATE_OVERRIDE(latest.player,1.0f);
        PED::SET_PED_CONFIG_FLAG(latest.player,AnimationPoolFlag,FALSE);
        MISC::SET_TIME_SCALE(1.0f);
    }
    void releasePlayerMobility(){
        if(!mobilityOwned)return;
        mobilityOwned=false;
        if(!environmentOwned)restore_time_stop_clock();
    }
    void event(const char* reason,int handle=0) override {
        Tick t=now();auto found=messages.find(reason);
        if(found!=messages.end()&&static_cast<Tick>(t-found->second)<1000)return;
        messages[reason]=t;std::ostringstream out;out<<"[time-stop] t="<<t<<" event="<<reason<<" entity="<<handle;
        write_text_to_log_file(out.str());
        const std::string name(reason);
        if(name=="toggle-key"||name=="prepare"||name=="prepare-cancelled"||name=="reader-ready"||name=="reader-rejected"||name=="snapshot-reader-failed"||
           name=="unsupported-reader"||name=="world-freeze"||name=="restore-start"||name=="restored"||name=="context-blocked"||name=="conflicting-feature"){
            out<<" safe="<<latest.safe<<" blocked="<<latest.blocked<<" player="<<latest.player<<" player_address="<<latest.playerAddress<<" vehicle="<<latest.vehicle<<" entering_vehicle="<<latest.enteringVehicle<<' '<<reader.diagnostics();
            writeTimeStopStatus(out.str());
        }
        if(std::string(reason)=="unsupported-reader")set_status_text(tr("TimeStop.ReaderUnsupported","Time stop unavailable: the game-version read-only check failed."));
        if(std::string(reason)=="capacity"||std::string(reason)=="pool-truncated")set_status_text(tr("TimeStop.Capacity","Some loaded entities exceed the time-stop capacity."));
        if(std::string(reason)=="context-blocked"||std::string(reason)=="conflicting-feature")set_status_text(tr("TimeStop.Conflict","Exit airbrake/object placement and disable gravity/rope guns first."));
    }
};
NativeHost host;
Controller controller(host);
std::uint64_t actionEpoch=0,rayEpoch=0;
Settings getSettings(){return controller.settings();}
bool setSettings(const Settings& s){return controller.configure(s);}
std::size_t frozenCount(){return controller.count();}
void releaseAll(){if(!EntInternalTimeStopEnabled)return;++actionEpoch;controller.clear("manual-restore",true,now());host.releasePlayerMobility();}
KeyLatch keys[3];
bool lastFocus=false,lastBlocked=false;
bool inputReported=false,observedHeld[3]{};
std::uint64_t lastKeys=0;
int ray=0;bool rayCancelled=false;
Tick rayAt=0;
std::uintptr_t rayPlayer=0;

void targetAction(){
    if(!host.latest.safe)return;
    if(host.latest.vehicle&&!PLAYER::IS_PLAYER_FREE_AIMING(PLAYER::PLAYER_ID())){
        if(!controller.worldActive())controller.toggleTarget(host.latest.vehicle,now());
        else controller.toggleTarget(host.latest.vehicle,now());
        return;
    }
    Entity aim=0;
    if(PLAYER::GET_ENTITY_PLAYER_IS_FREE_AIMING_AT(PLAYER::PLAYER_ID(),&aim)&&aim){controller.toggleTarget(aim,now());return;}
    if(ray)return;
    Vector3 p=CAMERA::GET_GAMEPLAY_CAM_COORD(),r=CAMERA::GET_GAMEPLAY_CAM_ROT(2);
    if(!finite(vec(p))||!finite(vec(r)))return;
    constexpr float rad=0.017453292519943295f;
    float x=-std::sin(r.z*rad)*std::cos(r.x*rad),y=std::cos(r.z*rad)*std::cos(r.x*rad),z=std::sin(r.x*rad);
    ray=SHAPETEST::START_SHAPE_TEST_LOS_PROBE(p.x,p.y,p.z,p.x+x*2000,p.y+y*2000,p.z+z*2000,511,host.latest.player,0);
    rayAt=now();rayPlayer=host.latest.playerAddress;rayCancelled=false;rayEpoch=actionEpoch;
}
}
void install_time_stop_key_defaults(KeyInputConfig* config){
    using namespace time_stop_runtime;
    const int defaults[]={VK_KEY_J,VK_KEY_G,VK_NOTHING};
    for(int i=0;i<3;++i)config->keyConfigs[KeyNames[i]]=new KeyConfig(defaults[i]);
}
void set_time_stop(bool enabled){
    if(!EntInternalTimeStopEnabled)return;
    using namespace time_stop_runtime;
    bool preparing=controller.phase()==time_stop::Phase::Preparing&&!controller.worldActive();
    ++actionEpoch;controller.requestWorld(enabled,now());
    if(!enabled&&preparing&&!controller.count())host.reader.reset();
}
bool time_stop_world_active(){return EntInternalTimeStopEnabled&&time_stop_runtime::controller.worldActive();}
bool time_stop_entity_frozen(Entity e){return EntInternalTimeStopEnabled&&time_stop_runtime::controller.frozen(e);}
std::uint32_t time_stop_logical_clock(std::uint32_t real){return EntInternalTimeStopEnabled?time_stop_runtime::controller.logicalClock(real):real;}
void clear_time_stop(const char* reason){
    if(!EntInternalTimeStopEnabled)return;
    using namespace time_stop_runtime;
    ++actionEpoch;controller.clear(reason,true,now());host.releasePlayerMobility();host.reader.reset();rayCancelled=true;
    for(auto& key:keys)key.armed=false;
}
void reset_time_stop(){clear_time_stop("script-reset");}
void time_stop_hotkey_action(int action){
    if(!EntInternalTimeStopEnabled)return;
    using namespace time_stop_runtime;
    if(action==0){host.event("toggle-key");set_time_stop(!controller.worldRequested());}
    else if(action==1)targetAction();
    else if(action==2&&host.latest.vehicle)controller.toggleTarget(host.latest.vehicle,now());
}
void update_time_stop(){
    if(!EntInternalTimeStopEnabled)return;
    using namespace time_stop_runtime;
    auto c=host.context();bool focus=focused();
    bool blocked=!get_config()||is_menu_showing()||keyboard_on_screen_already||HUD::IS_PAUSE_MENU_ACTIVE();
    auto signature=keySignature();bool reset=focus!=lastFocus||blocked!=lastBlocked||signature!=lastKeys;
    if(get_config()&&c.safe&&(!inputReported||signature!=lastKeys)){
        inputReported=true;auto binding=get_config()->get_key_config()->get_key(KeyNames[0]);
        std::ostringstream out;out<<"[time-stop] t="<<now()<<" event=input-ready toggle_vk="<<(binding?binding->keyCode:0)
            <<" ctrl="<<(binding?binding->modCtrl:false)<<" alt="<<(binding?binding->modAlt:false)<<" shift="<<(binding?binding->modShift:false)
            <<" focus="<<focus<<" menu_blocked="<<blocked<<' '<<host.reader.diagnostics();writeTimeStopStatus(out.str());
    }
    lastFocus=focus;lastBlocked=blocked;lastKeys=signature;
    controller.tick(now());
    if(!c.safe)host.reader.reset();
    if(ray){
        BOOL hit=FALSE;Vector3 end{},normal{};Entity entity=0;
        int status=SHAPETEST::GET_SHAPE_TEST_RESULT(ray,&hit,&end,&normal,&entity);
        if(!c.safe||!focus||blocked||c.playerAddress!=rayPlayer||rayEpoch!=actionEpoch||static_cast<Tick>(now()-rayAt)>2000)rayCancelled=true;
        if(status==0||status==2){ray=0;if(status==2&&!rayCancelled)controller.toggleTarget(hit?entity:0,now());}
    }
    bool allowed=c.safe&&!c.blocked&&focus&&!blocked;
    for(int i=0;i<3;++i){
        const bool held=keyHeld(i);
        if(held&&!observedHeld[i]&&(!allowed||reset)){
            std::ostringstream out;out<<"[time-stop] t="<<now()<<" event=input-rejected action="<<i<<" safe="<<c.safe<<" conflict="<<c.blocked
                <<" focus="<<focus<<" menu_blocked="<<blocked<<" latch_reset="<<reset;writeTimeStopStatus(out.str());
        }
        observedHeld[i]=held;
        if(keys[i].sample(held,allowed,reset))time_stop_hotkey_action(i);
    }
    if(controller.worldActive())host.maintainEnvironment(controller.settings());
    else if(controller.count())host.ensurePlayerMobile();
    else host.releasePlayerMobility();
}
