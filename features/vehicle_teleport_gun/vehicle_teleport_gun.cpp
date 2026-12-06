#include "vehicle_teleport_gun.h"
#include "vehicle_seats.h"
#include <vector>
#include "bodyguards.h"
#include "bodyguard_drive.h"
#include "drive_to_marker.h"
#include "../io/translation.h"
#include "../debug/debuglog.h"
#include <algorithm>
#include <cstdint>
#include <cmath>
#include <sstream>

extern bool featureGravityGun;
extern std::vector<Ped> spawnedENTBodyguards;
bool featureVehicleTeleportGun=false;

namespace vehicle_teleport_local {
using Tick=std::uint32_t;
constexpr Tick Limit=1000;
constexpr Tick QueryLimit=2000;
constexpr float RayRange=2000.0f;
constexpr int RayFlags=511; // Include world, entities, glass and other obstructing collision types.
constexpr Hash LeaveTask=0x1AE73569;
enum class Stage { Idle, Vacating, MovingPlayer, Verify, Rollback };
enum class RideState { OnFoot, Seated, Unsettled };
struct RideContext {
    RideState state=RideState::Unsettled;
    Vehicle rawVehicle=0,vehicle=0;
    Hash vehicleModel=0;
    int actualSeat=-2,seat=-2;
    bool inAny=false,sittingAny=false,gettingIn=false,sittingVehicle=false;
};
struct Transaction {
    Stage stage=Stage::Idle;
    std::uint64_t id=0;
    Ped player=0,npc=0,driver=0;
    Vehicle source=0,target=0;
    Hash playerModel=0,npcModel=0,sourceModel=0,targetModel=0,driverModel=0;
    int original=-2,seat=-2;
    Tick started=0,rollbackAt=0;
    bool guard=false,leaveSent=false,leaveOwned=false,moveSent=false;
    bool vacated=false,restorePlayerSent=false,restoreNpcSent=false;
    Vector3 npcExit{};
};
Transaction tx;
struct TargetQuery {
    int handle=0,status=-1,seat=-2;
    Ped player=0;Vehicle source=0;
    Hash playerModel=0,sourceModel=0;
    Tick started=0;bool cancelled=false;
    Vector3 origin{},direction{};
    RideState rideState=RideState::Unsettled;
};
TargetQuery aimQuery;
std::uint64_t querySerial=0;
std::uint64_t serial=0;
bool triggerArmed=false,lastActive=false,lastMenu=false;
bool lastHeld=false,lastPressed=false;
Hash lastPlayerModel=0,lastCarModel=0,lastWeapon=0;
Ped lastPlayer=0;
Vehicle lastCar=0;
int lastSeat=-2;
RideContext lastRide;

Tick now(){return static_cast<Tick>(MISC::GET_GAME_TIMER());}
bool finite(Vector3 v){return std::isfinite(v.x)&&std::isfinite(v.y)&&std::isfinite(v.z);}
RideContext resolveRide(Ped p){
    RideContext result;
    if(!p || !ENTITY::DOES_ENTITY_EXIST(p) || !ENTITY::IS_ENTITY_A_PED(p))return result;
    result.rawVehicle=PED::GET_VEHICLE_PED_IS_IN(p,FALSE);
    result.inAny=PED::IS_PED_IN_ANY_VEHICLE(p,FALSE);
    result.sittingAny=PED::IS_PED_SITTING_IN_ANY_VEHICLE(p);
    result.gettingIn=PED::IS_PED_GETTING_INTO_A_VEHICLE(p);
    if(result.rawVehicle && ENTITY::DOES_ENTITY_EXIST(result.rawVehicle) && ENTITY::IS_ENTITY_A_VEHICLE(result.rawVehicle)) {
        result.actualSeat=vehicle_seat_occupant_index(p,result.rawVehicle);
        result.sittingVehicle=PED::IS_PED_SITTING_IN_VEHICLE(p,result.rawVehicle);
    }
    // A vehicle getter alone is not membership evidence. Missing occupancy is
    // only on-foot when every membership/entry flag also agrees.
    if(!result.gettingIn && result.inAny && result.sittingAny && result.sittingVehicle && result.actualSeat>=-1) {
        result.state=RideState::Seated;result.vehicle=result.rawVehicle;result.seat=result.actualSeat;
        result.vehicleModel=ENTITY::GET_ENTITY_MODEL(result.vehicle);
    } else if(!result.gettingIn && !result.inAny && !result.sittingAny && !result.sittingVehicle && result.actualSeat==-2) {
        result.state=RideState::OnFoot;
    }
    return result;
}
const char* rideName(RideState state){
    return state==RideState::OnFoot ? "on-foot" : (state==RideState::Seated ? "seated" : "transition-or-inconsistent");
}
void rideFields(std::ostringstream& out,const RideContext& ride,const char* prefix=""){
    out<<" "<<prefix<<"raw_vehicle="<<ride.rawVehicle<<" "<<prefix<<"actual_seat="<<ride.actualSeat
       <<" "<<prefix<<"in_any_vehicle="<<ride.inAny<<" "<<prefix<<"sitting_in_any_vehicle="<<ride.sittingAny
       <<" "<<prefix<<"getting_into_vehicle="<<ride.gettingIn<<" "<<prefix<<"sitting_in_vehicle="<<ride.sittingVehicle
       <<" "<<prefix<<"ride_state="<<rideName(ride.state)<<" "<<prefix<<"resolved_vehicle="<<ride.vehicle
       <<" "<<prefix<<"resolved_seat="<<ride.seat;
}
bool sameRideObservation(const RideContext& a,const RideContext& b){
    return a.state==b.state && a.rawVehicle==b.rawVehicle && a.actualSeat==b.actualSeat &&
        a.inAny==b.inAny && a.sittingAny==b.sittingAny && a.gettingIn==b.gettingIn && a.sittingVehicle==b.sittingVehicle;
}
bool occupies(const RideContext& ride,Vehicle v,int seat){
    // Existing transactions may observe occupancy before sitting flags settle.
    // This is not sufficient to admit a new request or confirm completion.
    return v && ride.rawVehicle==v && ride.actualSeat==seat;
}
bool confirmedAt(Ped p,Vehicle v,int seat){
    const RideContext ride=resolveRide(p);
    return ride.state==RideState::Seated && ride.vehicle==v && ride.seat==seat;
}
void rayEvent(const char* name,const char* reason="",int status=-1,Entity hit=0,Vehicle target=0){
    std::ostringstream out;
    out<<"[vehicle-teleport-gun] query="<<querySerial<<" request="<<tx.id<<" t="<<now()
       <<" event="<<name<<" reason="<<reason<<" handle="<<aimQuery.handle<<" status="<<status
       <<" hit_entity="<<hit<<" target="<<target<<" player="<<aimQuery.player
       <<" source="<<aimQuery.source<<" original="<<aimQuery.seat;
    rideFields(out,resolveRide(aimQuery.player ? aimQuery.player : PLAYER::PLAYER_PED_ID()));
    write_text_to_log_file(out.str());
}
void cancelQuery(const char* reason){
    if(aimQuery.handle&&!aimQuery.cancelled){aimQuery.cancelled=true;rayEvent("ray-cancelled",reason);}
}
void noTarget(const char* reason){
    rayEvent("target-rejected",reason);
    set_status_text(tr("VehicleTeleportGun.NoTarget", "Aim at a vehicle or its seated occupant."));
}
bool guard(Ped p){return std::find(spawnedENTBodyguards.begin(),spawnedENTBodyguards.end(),p)!=spawnedENTBodyguards.end();}
bool car(Vehicle v,Hash model){
    return v && ENTITY::DOES_ENTITY_EXIST(v) && ENTITY::IS_ENTITY_A_VEHICLE(v) &&
        !ENTITY::IS_ENTITY_DEAD(v,FALSE) && ENTITY::GET_ENTITY_MODEL(v)==model;
}
bool player(){return PLAYER::PLAYER_PED_ID()==tx.player && vehicle_seat_identity(tx.player,tx.playerModel);}
bool npc(){return vehicle_seat_identity(tx.npc,tx.npcModel) && !PED::IS_PED_A_PLAYER(tx.npc) && (!tx.guard || guard(tx.npc));}
bool at(Ped p,Vehicle v,int seat){
    return occupies(resolveRide(p),v,seat);
}
bool empty(Vehicle v,int seat){
    // The SDK's third argument includes pending enter/shuffle tasks.
    return !VEHICLE::GET_PED_IN_VEHICLE_SEAT(v,seat,FALSE) && VEHICLE::IS_VEHICLE_SEAT_FREE(v,seat,TRUE);
}
bool sourceValid(){return !tx.source || car(tx.source,tx.sourceModel);}
bool atSource(){return tx.source ? sourceValid() && at(tx.player,tx.source,tx.original) : resolveRide(tx.player).state==RideState::OnFoot;}
bool atTarget(){return car(tx.target,tx.targetModel) && at(tx.player,tx.target,tx.seat);}
bool associated(){
    if(!player()) return false;
    if(atSource() || (tx.moveSent && atTarget())) return true;
    // Tolerate only a native transition that still has authoritative source occupancy.
    return tx.moveSent && tx.source && sourceValid() && !resolveRide(tx.player).rawVehicle &&
        VEHICLE::GET_PED_IN_VEHICLE_SEAT(tx.source,tx.original,FALSE)==tx.player;
}
void event(const char* reason){
    std::ostringstream out;
    out<<"[vehicle-teleport-gun] request="<<tx.id<<" t="<<now()<<" stage="<<static_cast<int>(tx.stage)
       <<" event="<<reason<<" player="<<tx.player<<" source="<<tx.source<<" target="<<tx.target
       <<" original="<<tx.original<<" seat="<<tx.seat<<" npc="<<tx.npc;
    rideFields(out,resolveRide(tx.player));
    if(tx.npc)rideFields(out,resolveRide(tx.npc),"npc_");
    write_text_to_log_file(out.str());
}
void stopLeave(){
    if(tx.leaveOwned && car(tx.target,tx.targetModel) && npc()) {
        const RideContext ride=resolveRide(tx.npc);
        int status=TASK::GET_SCRIPT_TASK_STATUS(tx.npc,LeaveTask);
        if((ride.state==RideState::OnFoot || occupies(ride,tx.target,tx.seat)) && status>=0 && status<=2) {
            TASK::CLEAR_PED_TASKS(tx.npc);
            event("cancel-owned-leave");
        }
    }
    tx.leaveOwned=false;
}
void observeExit(){
    if(tx.leaveSent && !tx.vacated && npc() && car(tx.target,tx.targetModel) && resolveRide(tx.npc).state==RideState::OnFoot &&
       VEHICLE::GET_PED_IN_VEHICLE_SEAT(tx.target,tx.seat,FALSE)!=tx.npc) {
        tx.vacated=true;tx.npcExit=ENTITY::GET_ENTITY_COORDS(tx.npc,TRUE);
        event("npc-exit-observed");
    }
}
bool recoverableNpc(){
    if(!tx.vacated || !npc() || resolveRide(tx.npc).state!=RideState::OnFoot) return false;
    const Vector3 p=ENTITY::GET_ENTITY_COORDS(tx.npc,TRUE);
    float x=p.x-tx.npcExit.x,y=p.y-tx.npcExit.y,z=p.z-tx.npcExit.z;
    // Do not pull an NPC back after it has walked away or acquired another task.
    int status=TASK::GET_SCRIPT_TASK_STATUS(tx.npc,0x55966344);
    return x*x+y*y+z*z<=4.0f && (status==3 || status==7 || TASK::GET_SCRIPT_TASK_STATUS(tx.npc,LeaveTask)<=2);
}
void finish(bool success){
    // On success leave the vacated NPC to the engine. No new AI task is assigned.
    if(!success) stopLeave();
    if(success && tx.source && bodyguard_drive_owns_vehicle(tx.source) && sourceValid() &&
       vehicle_seat_identity(tx.driver,tx.driverModel) && at(tx.driver,tx.source,-1))
        cancel_bodyguard_drive("vehicle-teleport-success");
    event(success ? "completed" : "failed-or-recovery-ended");
    tx=Transaction{};
    if(!success) set_status_text(tr("VehicleTeleportGun.Failed", "Teleport failed; safe recovery was attempted."));
}
void rollback(const char* reason){
    if(tx.stage==Stage::Idle || tx.stage==Stage::Rollback)return;
    observeExit();event(reason);stopLeave();tx.stage=Stage::Rollback;tx.rollbackAt=now();
}
void recover(){
    if(now()-tx.rollbackAt>=Limit){finish(false);return;}
    // Only undo our observed destination occupancy. External exits/switches are final.
    if(player() && tx.moveSent && atTarget() && tx.source && sourceValid()) {
        if(empty(tx.source,tx.original)) {
            if(!tx.restorePlayerSent){tx.restorePlayerSent=true;PED::SET_PED_INTO_VEHICLE(tx.player,tx.source,tx.original);}
            if(!atSource())return;
        }
    }
    // Original-seat occupancy can settle before sitting state. Keep this
    // transaction and its existing P11 tolerance until both agree or time out.
    if(tx.restorePlayerSent && player() && atSource() &&
       !confirmedAt(tx.player,tx.source,tx.original))return;
    if(car(tx.target,tx.targetModel) && recoverableNpc() && empty(tx.target,tx.seat)) {
        if(!tx.restoreNpcSent){tx.restoreNpcSent=true;PED::SET_PED_INTO_VEHICLE(tx.npc,tx.target,tx.seat);}
        if(!at(tx.npc,tx.target,tx.seat))return;
    }
    finish(false);
}
void advance(){
    if(tx.stage==Stage::Idle)return;
    if(tx.stage==Stage::Rollback){recover();return;}
    if(!car(tx.target,tx.targetModel) || !sourceValid() || !associated() || (tx.npc && !npc()))
        rollback("identity-or-context-changed");
    if(tx.stage!=Stage::Rollback && now()-tx.started>=Limit)rollback("timeout");
    if(tx.stage==Stage::Rollback){recover();return;}
    if(tx.stage==Stage::Vacating) {
        Ped p=VEHICLE::GET_PED_IN_VEHICLE_SEAT(tx.target,tx.seat,FALSE);
        if((p && p!=tx.npc) || (!tx.leaveSent && !at(tx.npc,tx.target,tx.seat))) {
            rollback("occupant-changed");recover();return;
        }
        if(!tx.leaveSent){tx.leaveSent=tx.leaveOwned=true;TASK::TASK_LEAVE_VEHICLE(tx.npc,tx.target,16);}
        observeExit();
        if(!empty(tx.target,tx.seat))return;
        if(!tx.vacated || resolveRide(tx.npc).state!=RideState::OnFoot) {rollback("npc-moved-externally");recover();return;}
        tx.stage=Stage::MovingPlayer;event("moving-player");
    }
    if(tx.stage==Stage::MovingPlayer) {
        if(!player() || !car(tx.target,tx.targetModel) || !sourceValid() || (tx.npc && !npc()) ||
           !atSource() || !empty(tx.target,tx.seat)){rollback("identity-or-seat-before-move");recover();return;}
        tx.moveSent=true;tx.stage=Stage::Verify;
        PED::SET_PED_INTO_VEHICLE(tx.player,tx.target,tx.seat);event("verify");
    }
    if(tx.stage==Stage::Verify) {
        if(player() && atTarget() && confirmedAt(tx.player,tx.target,tx.seat)){finish(true);return;}
        Ped p=VEHICLE::GET_PED_IN_VEHICLE_SEAT(tx.target,tx.seat,FALSE);
        if(p && p!=tx.player){rollback("seat-taken-during-move");recover();}
    }
}
bool candidate(Ped p,Vehicle v,int seat){
    return p && ENTITY::DOES_ENTITY_EXIST(p) && vehicle_seat_identity(p,ENTITY::GET_ENTITY_MODEL(p)) &&
        !PED::IS_PED_A_PLAYER(p) && confirmedAt(p,v,seat);
}
void request(Vehicle target){
    if(vehicle_seat_change_busy()){rayEvent("target-rejected","seat-busy",-1,0,target);set_status_text(tr("VehicleSeats.Busy","A seat change is already in progress."));return;}
    Ped p=PLAYER::PLAYER_PED_ID();
    const RideContext ride=resolveRide(p);
    if(ride.state==RideState::Unsettled){rayEvent("target-rejected","source-state-unsettled",-1,0,target);return;}
    Vehicle source=ride.vehicle;
    if(source==target){rayEvent("target-rejected","same-vehicle",-1,0,target);return;}
    if(source && !car(source,ENTITY::GET_ENTITY_MODEL(source))){rayEvent("target-rejected","invalid-source",-1,0,target);return;}
    int original=ride.seat;
    if(source && (!ENTITY::DOES_ENTITY_EXIST(source) || original<-1 || !ride.sittingVehicle)){rayEvent("target-rejected","source-not-seated",-1,0,target);return;}
    int count=VEHICLE::GET_VEHICLE_MODEL_NUMBER_OF_SEATS(ENTITY::GET_ENTITY_MODEL(target));
    int seat=-2;Ped displaced=0;
    for(int i=0;i<count-1;++i)if(empty(target,i)){seat=i;break;}
    if(seat==-2 && count>0 && empty(target,-1))seat=-1;
    // A pending entry into an otherwise empty seat is not a full vehicle.
    bool full=count>0;
    for(int i=-1;i<count-1;++i)if(!VEHICLE::GET_PED_IN_VEHICLE_SEAT(target,i,FALSE))full=false;
    if(seat==-2 && full)for(int group=0;group<2 && seat==-2;++group)for(int i=0;i<count-1;++i) {
        Ped n=VEHICLE::GET_PED_IN_VEHICLE_SEAT(target,i,FALSE);
        if(candidate(n,target,i) && guard(n)==(group==1)){seat=i;displaced=n;break;}
    }
    if(seat==-2){rayEvent("target-rejected","no-safe-seat",-1,0,target);set_status_text(tr("VehicleTeleportGun.NoSeat", "No safe seat is available."));return;}
    if(bodyguard_drive_owns_vehicle(target)) {
        rayEvent("target-rejected","target-P11-owned",-1,0,target);
        set_status_text(tr("BodyguardDrive.BodyguardBusy","Stop bodyguard driving first."));return;
    }
    if(chauffeur_conflicts_with_bodyguard_drive(displaced,target) ||
       (source && chauffeur_conflicts_with_bodyguard_drive(0,source))) {
        rayEvent("target-rejected","chauffeur-conflict",-1,0,target);
        set_status_text(tr("BodyguardDrive.ChauffeurBusy","End the current chauffeur service first."));return;
    }
    tx=Transaction{};tx.id=++serial;tx.player=p;tx.source=source;tx.target=target;tx.original=original;tx.seat=seat;
    tx.playerModel=ENTITY::GET_ENTITY_MODEL(p);tx.targetModel=ENTITY::GET_ENTITY_MODEL(target);
    if(source){tx.sourceModel=ENTITY::GET_ENTITY_MODEL(source);tx.driver=VEHICLE::GET_PED_IN_VEHICLE_SEAT(source,-1,FALSE);if(tx.driver)tx.driverModel=ENTITY::GET_ENTITY_MODEL(tx.driver);}
    tx.npc=displaced;
    if(displaced){tx.npcModel=ENTITY::GET_ENTITY_MODEL(displaced);tx.guard=guard(displaced);}
    tx.started=now();tx.stage=displaced ? Stage::Vacating : Stage::MovingPlayer;
    if(displaced)bodyguard_drive_release_seat_passenger(displaced);
    rayEvent("target-accepted","enter-original-seat-transaction",-1,0,target);
    event("requested");advance();
}
void startQuery(Ped p,const RideContext& ride){
    aimQuery=TargetQuery{};++querySerial;
    aimQuery.player=p;aimQuery.playerModel=ENTITY::GET_ENTITY_MODEL(p);aimQuery.source=ride.vehicle;aimQuery.seat=ride.seat;
    aimQuery.sourceModel=ride.vehicleModel;aimQuery.rideState=ride.state;
    aimQuery.started=now();aimQuery.origin=CAMERA::GET_GAMEPLAY_CAM_COORD();
    Vector3 rotation=CAMERA::GET_GAMEPLAY_CAM_ROT(2);
    if(!finite(aimQuery.origin)||!finite(rotation)){noTarget("nonfinite-camera");return;}
    constexpr double radians=0.017453292519943295;
    double pitch=rotation.x*radians,yaw=rotation.z*radians;
    aimQuery.direction.x=static_cast<float>(-std::sin(yaw)*std::cos(pitch));
    aimQuery.direction.y=static_cast<float>(std::cos(yaw)*std::cos(pitch));
    aimQuery.direction.z=static_cast<float>(std::sin(pitch));
    aimQuery.handle=SHAPETEST::START_SHAPE_TEST_LOS_PROBE(aimQuery.origin.x,aimQuery.origin.y,aimQuery.origin.z,
        aimQuery.origin.x+aimQuery.direction.x*RayRange,aimQuery.origin.y+aimQuery.direction.y*RayRange,
        aimQuery.origin.z+aimQuery.direction.z*RayRange,RayFlags,p,0);
    std::ostringstream out;
    out<<"[vehicle-teleport-gun] query="<<querySerial<<" t="<<now()<<" event=ray-start handle="<<aimQuery.handle
       <<" origin="<<aimQuery.origin.x<<","<<aimQuery.origin.y<<","<<aimQuery.origin.z
       <<" direction="<<aimQuery.direction.x<<","<<aimQuery.direction.y<<","<<aimQuery.direction.z
       <<" range="<<RayRange<<" flags="<<RayFlags<<" ignored="<<p;
    rideFields(out,ride);
    write_text_to_log_file(out.str());
    if(!aimQuery.handle)noTarget("ray-start-failed");
}
void pollQuery(){
    if(!aimQuery.handle)return;
    if(!aimQuery.cancelled && now()-aimQuery.started>=QueryLimit){cancelQuery("query-timeout");noTarget("query-timeout");}
    const RideContext ride=resolveRide(aimQuery.player);
    if(!aimQuery.cancelled && (!vehicle_seat_identity(aimQuery.player,aimQuery.playerModel) ||
       PLAYER::PLAYER_PED_ID()!=aimQuery.player || ride.state==RideState::Unsettled || ride.state!=aimQuery.rideState ||
       ride.vehicle!=aimQuery.source || ride.seat!=aimQuery.seat ||
       (aimQuery.source && (!car(aimQuery.source,aimQuery.sourceModel) ||
        ride.vehicleModel!=aimQuery.sourceModel))))cancelQuery("query-context-changed");
    BOOL hit=FALSE;Vector3 position{},normal{};Entity entity=0;
    int status=SHAPETEST::GET_SHAPE_TEST_RESULT(aimQuery.handle,&hit,&position,&normal,&entity);
    if(status!=aimQuery.status){aimQuery.status=status;rayEvent("ray-status","",status);}
    if(status!=0 && status!=2)return; // Pending outputs are undefined; keep the one engine handle until terminal.
    bool cancelled=aimQuery.cancelled;
    if(status==2)rayEvent("ray-hit",hit ? "collision" : "no-collision",status,entity);
    aimQuery.handle=0;
    if(cancelled){rayEvent("ray-discarded","cancelled-or-expired",status);return;}
    if(status!=2){noTarget("invalid-ray-handle");return;}
    if(!hit){noTarget("ray-miss");return;}
    if(!finite(position)){noTarget("nonfinite-hit");return;}
    double x=static_cast<double>(position.x)-aimQuery.origin.x,y=static_cast<double>(position.y)-aimQuery.origin.y,z=static_cast<double>(position.z)-aimQuery.origin.z;
    if(x*x+y*y+z*z>static_cast<double>(RayRange+0.1f)*(RayRange+0.1f)){noTarget("hit-out-of-range");return;}
    if(!ENTITY::DOES_ENTITY_EXIST(entity)){noTarget("world-or-invalid-entity");return;}
    Vehicle target=0;
    if(ENTITY::IS_ENTITY_A_VEHICLE(entity))target=entity;
    else if(ENTITY::IS_ENTITY_A_PED(entity)){
        const RideContext hitRide=resolveRide(entity);
        if(hitRide.state==RideState::Seated)target=hitRide.vehicle;
        std::ostringstream out;out<<"[vehicle-teleport-gun] query="<<querySerial<<" t="<<now()<<" event=hit-ped-context hit_entity="<<entity;
        rideFields(out,hitRide);write_text_to_log_file(out.str());
    }
    rayEvent("target-resolved",target ? "vehicle-or-seated-occupant" : "hit-is-not-vehicle-or-occupant",status,entity,target);
    if(!target||!car(target,ENTITY::GET_ENTITY_MODEL(target))){noTarget("invalid-target-vehicle");return;}
    request(target);
}
}

bool vehicle_teleport_gun_busy(){return vehicle_teleport_local::tx.stage!=vehicle_teleport_local::Stage::Idle;}
bool vehicle_teleport_gun_reserves(Ped p){using namespace vehicle_teleport_local;return vehicle_teleport_gun_busy() && p==tx.npc && npc();}
bool vehicle_teleport_gun_in_vehicle(Vehicle v){using namespace vehicle_teleport_local;return vehicle_teleport_gun_busy() && v && (v==tx.source || v==tx.target);}
bool vehicle_teleport_gun_keeps_passenger(Ped p,Vehicle v){
    using namespace vehicle_teleport_local;
    return vehicle_teleport_gun_busy() && tx.original>=0 && p==tx.player && v==tx.source && sourceValid() && associated();
}
void cancel_vehicle_teleport_gun(const char* reason){vehicle_teleport_local::cancelQuery(reason);vehicle_teleport_local::triggerArmed=false;vehicle_teleport_local::rollback(reason);vehicle_teleport_local::advance();}
void set_vehicle_teleport_gun(bool enabled){
    vehicle_teleport_local::cancelQuery("feature-toggled");
    featureVehicleTeleportGun=enabled;vehicle_teleport_local::triggerArmed=false;vehicle_teleport_local::lastActive=false;
    if(enabled){featureGravityGun=false;clear_vehicle_gravity_gun_target();}
    else cancel_vehicle_teleport_gun("disabled");
}
void set_vehicle_gravity_gun(bool enabled){
    featureGravityGun=enabled;
    if(enabled)set_vehicle_teleport_gun(false);
    else clear_vehicle_gravity_gun_target();
}
void normalize_vehicle_gun_settings(){
    cancel_vehicle_teleport_gun("settings-restored");
    // Restored conflicts have one deterministic winner; menu setters implement last choice wins.
    if(featureVehicleTeleportGun){featureGravityGun=false;clear_vehicle_gravity_gun_target();}
    vehicle_teleport_local::triggerArmed=false;vehicle_teleport_local::lastActive=false;
}
bool vehicle_teleport_gun_suppresses_fire(){
    Ped p=PLAYER::PLAYER_PED_ID();Hash weapon=0;
    return featureVehicleTeleportGun && ENTITY::DOES_ENTITY_EXIST(p) && !PED::IS_PED_DEAD_OR_DYING(p,TRUE) &&
        WEAPON::GET_CURRENT_PED_WEAPON(p,&weapon,TRUE) && weapon==MISC::GET_HASH_KEY("WEAPON_STUNGUN");
}
void suppress_vehicle_teleport_gun_fire(){
    if(!vehicle_teleport_gun_suppresses_fire())return;
    PLAYER::DISABLE_PLAYER_FIRING(PLAYER::PLAYER_ID(),TRUE);
    const int controls[]={INPUT_ATTACK,INPUT_ATTACK2,INPUT_VEH_ATTACK,INPUT_VEH_ATTACK2,INPUT_VEH_PASSENGER_ATTACK,
        INPUT_VEH_FLY_ATTACK,INPUT_VEH_FLY_ATTACK2,INPUT_VEH_FLY_ATTACK_CAMERA};
    for(int group=0;group<=2;++group)for(int control:controls)PAD::DISABLE_CONTROL_ACTION(group,control,TRUE);
}
void update_vehicle_teleport_gun(){
    using namespace vehicle_teleport_local;
    if(featureVehicleTeleportGun && featureGravityGun)normalize_vehicle_gun_settings();
    bool active=vehicle_teleport_gun_suppresses_fire();
    if(!active)cancel_vehicle_teleport_gun("inactive-or-weapon-changed");
    // Capture busy BEFORE maintenance: a press made while busy is consumed, never queued.
    bool busy=vehicle_seat_change_busy();
    bool queryBusy=aimQuery.handle!=0;
    Ped p=PLAYER::PLAYER_PED_ID();
    const RideContext ride=resolveRide(p);
    Vehicle v=ride.vehicle;
    int seat=ride.seat;
    Hash model=ENTITY::DOES_ENTITY_EXIST(p) ? ENTITY::GET_ENTITY_MODEL(p) : 0;
    Hash carModel=ride.vehicleModel,weapon=0;
    if(ENTITY::DOES_ENTITY_EXIST(p))WEAPON::GET_CURRENT_PED_WEAPON(p,&weapon,TRUE);
    bool menu=is_menu_showing();
    bool changed=active!=lastActive || p!=lastPlayer || model!=lastPlayerModel || v!=lastCar || carModel!=lastCarModel ||
        weapon!=lastWeapon || seat!=lastSeat || menu!=lastMenu || ride.state!=lastRide.state;
    bool rideChanged=!sameRideObservation(ride,lastRide);
    lastRide=ride;
    lastActive=active;lastPlayer=p;lastCar=v;lastSeat=seat;lastMenu=menu;
    lastPlayerModel=model;lastCarModel=carModel;lastWeapon=weapon;
    if(changed || menu || !active){triggerArmed=false;cancelQuery(menu ? "menu-open" : "input-context-changed");}
    if(ride.state==RideState::Unsettled){triggerArmed=false;cancelQuery("source-state-unsettled");}
    if(busy)cancelQuery("seat-transaction-busy");
    pollQuery(); // Drain cancelled/expired handles even while this feature is inactive.
    if(active) {
        suppress_vehicle_teleport_gun_fire();
        bool onFoot=ride.state==RideState::OnFoot;
        int first=onFoot ? INPUT_ATTACK : (ride.actualSeat==-1 ? INPUT_VEH_ATTACK : INPUT_VEH_PASSENGER_ATTACK);
        int second=onFoot ? INPUT_ATTACK2 : (ride.actualSeat==-1 ? INPUT_VEH_ATTACK2 : INPUT_VEH_PASSENGER_ATTACK);
        bool held=false,pressed=false;
        for(int group=0;group<=2;++group)for(int control:{first,second}) {
            held=PAD::IS_DISABLED_CONTROL_PRESSED(group,control) || held;
            pressed=PAD::IS_DISABLED_CONTROL_JUST_PRESSED(group,control) || pressed;
        }
        if(changed || rideChanged || held!=lastHeld || pressed!=lastPressed){
            std::ostringstream out;out<<"[vehicle-teleport-gun] query="<<querySerial<<" t="<<vehicle_teleport_local::now()<<" event=input held="<<held
                <<" pressed="<<pressed<<" armed="<<triggerArmed<<" reset="<<changed<<" menu="<<menu
                <<" busy="<<busy<<" query_busy="<<queryBusy<<" player="<<p<<" weapon="<<weapon
                <<" source="<<v<<" original="<<seat<<" controls="<<first<<","<<second;
            rideFields(out,ride);
            write_text_to_log_file(out.str());
        }
        lastHeld=held;lastPressed=pressed;
        if(!changed && !menu && ride.state!=RideState::Unsettled) {
            if(!held && !pressed)triggerArmed=true;
            else if(held || pressed){
                bool trigger=triggerArmed;triggerArmed=false;
                if(trigger && !busy && !queryBusy)startQuery(p,ride);
                else if(trigger){rayEvent("trigger-rejected",queryBusy ? "query-busy" : "seat-busy");set_status_text(tr("VehicleSeats.Busy","A seat change is already in progress."));}
            }
        }
    }
    advance();
}
