#include "vehicle_teleport_gun.h"
#include "vehicle_seats.h"
#include "vehicle_ride_state.h"
#include "vehicle_teleport_targeting.h"
#include "vehicle_teleport_seat_policy.h"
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
#include <windows.h>

extern bool featureGravityGun;
extern std::vector<Ped> spawnedENTBodyguards;
bool featureVehicleTeleportGun=false;

namespace vehicle_teleport_local {
using Tick=std::uint32_t;
constexpr Tick Limit=1000;
constexpr Tick QueryLimit=2000;
constexpr Tick DeadDriverWait=250; // Engineering default inside the original 1000ms transaction.
constexpr float RayRange=2000.0f;
constexpr int RayFlags=511; // Include world, entities, glass and other obstructing collision types.
constexpr Hash LeaveTask=0x1AE73569;
enum class Stage { Idle, Vacating, VacatingDeadDriver, MovingPlayer, Verify, Rollback };
using RideState=vehicle_ride::State;
using RideContext=vehicle_ride::Context;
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
    Ped corpse=0;
    Hash corpseModel=0;
    bool corpseLeaveSent=false,corpseLeaveOwned=false,corpseCancelSent=false;
};
Transaction tx;
struct TargetQuery {
    int handle=0,status=-1,seat=-2;
    Ped player=0;Vehicle source=0;
    Hash playerModel=0,sourceModel=0;
    Tick started=0;bool cancelled=false;
    Vector3 origin{},direction{};
    RideState rideState=RideState::Unsettled;
    bool verifyingObb=false;
    vehicle_teleport_targeting::Pick pick;
    vehicle_teleport_targeting::Diagnostics detection;
};
TargetQuery aimQuery;
std::uint64_t querySerial=0;
std::uint64_t serial=0;
bool triggerArmed=false,lastActive=false,lastMenu=false;
bool lastHeld=false,lastPressed=false;
bool lastKeyboard=false,lastFocused=false,lastMouseLeft=false,lastMouseRight=false;
bool lastBusy=false,lastQueryBusy=false;
struct AttackInput {
    int heldGroups=0,pressedGroups=0;
    bool held()const{return heldGroups!=0;}
    bool pressed()const{return pressedGroups!=0;}
};
AttackInput lastFirstInput,lastSecondInput;
AttackInput readAttackInput(int control){
    AttackInput input;
    for(int group=0;group<=2;++group){
        if(PAD::IS_DISABLED_CONTROL_PRESSED(group,control))input.heldGroups|=1<<group;
        if(PAD::IS_DISABLED_CONTROL_JUST_PRESSED(group,control))input.pressedGroups|=1<<group;
    }
    return input;
}
bool gameWindowFocused(){
    HWND window=GetForegroundWindow();DWORD process=0;
    return window && GetWindowThreadProcessId(window,&process) && process==GetCurrentProcessId();
}
Hash lastPlayerModel=0,lastCarModel=0,lastWeapon=0;
Ped lastPlayer=0;
Vehicle lastCar=0;
int lastSeat=-2;
RideContext lastRide;

Tick now(){return static_cast<Tick>(MISC::GET_GAME_TIMER());}
bool finite(Vector3 v){return std::isfinite(v.x)&&std::isfinite(v.y)&&std::isfinite(v.z);}
RideContext resolveRide(Ped p){
    return vehicle_ride::resolve(p);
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
    out<<vehicle_teleport_targeting::fields(aimQuery.detection);
    write_text_to_log_file(out.str());
}
void cancelQuery(const char* reason){
    if(aimQuery.handle&&!aimQuery.cancelled){aimQuery.cancelled=true;rayEvent("ray-cancelled",reason);}
}
void noTarget(const char* reason){
    aimQuery.detection.rejection=reason;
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
bool corpse(){return vehicle_teleport_seat_policy::deadIdentity(tx.corpse,tx.corpseModel);}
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
    if(tx.corpse){
        bool exists=ENTITY::DOES_ENTITY_EXIST(tx.corpse);
        out<<" corpse="<<tx.corpse<<" corpse_model="<<tx.corpseModel
           <<" corpse_actual_model="<<(exists?ENTITY::GET_ENTITY_MODEL(tx.corpse):0)
           <<" corpse_dead="<<(exists&&ENTITY::IS_ENTITY_DEAD(tx.corpse,FALSE))<<" corpse_identity_valid="<<corpse()
           <<" driver_occupant="<<(car(tx.target,tx.targetModel)?VEHICLE::GET_PED_IN_VEHICLE_SEAT(tx.target,-1,FALSE):0)
           <<" corpse_leave_sent="<<tx.corpseLeaveSent<<" corpse_cancel_sent="<<tx.corpseCancelSent;
        rideFields(out,resolveRide(tx.corpse),"corpse_");
    }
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
bool stopCorpseLeave(){
    if(!tx.corpseLeaveOwned)return true;
    if(!corpse()||!car(tx.target,tx.targetModel))return false;
    const RideContext ride=resolveRide(tx.corpse);
    if(ride.state!=RideState::OnFoot&&VEHICLE::GET_PED_IN_VEHICLE_SEAT(tx.target,-1,FALSE)!=tx.corpse)return false;
    int status=TASK::GET_SCRIPT_TASK_STATUS(tx.corpse,LeaveTask);
    if(status>=0&&status<=2){
        if(!tx.corpseCancelSent){tx.corpseCancelSent=true;TASK::CLEAR_PED_TASKS(tx.corpse);event("dead-driver-cancel-owned-leave");}
        status=TASK::GET_SCRIPT_TASK_STATUS(tx.corpse,LeaveTask);
    }
    if(status==3||status==7){tx.corpseLeaveOwned=false;return true;}
    return false;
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
    if(!success){stopLeave();stopCorpseLeave();}
    if(success && tx.source && bodyguard_drive_owns_vehicle(tx.source) && sourceValid() &&
       vehicle_seat_identity(tx.driver,tx.driverModel) && at(tx.driver,tx.source,-1))
        cancel_bodyguard_drive("vehicle-teleport-success");
    event(success ? "completed" : "failed-or-recovery-ended");
    tx=Transaction{};
    if(!success) set_status_text(tr("VehicleTeleportGun.Failed", "Teleport failed; safe recovery was attempted."));
}
void rollback(const char* reason){
    if(tx.stage==Stage::Idle || tx.stage==Stage::Rollback)return;
    observeExit();event(reason);stopLeave();stopCorpseLeave();tx.stage=Stage::Rollback;tx.rollbackAt=now();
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
bool candidate(Ped p,Vehicle v,int seat);
void corpseFallback(const char* reason){
    if(!stopCorpseLeave())return;
    if(!corpse()){rollback("dead-driver-identity-after-cancel");recover();return;}
    int task=TASK::GET_SCRIPT_TASK_STATUS(tx.corpse,0x55966344);
    if(task!=3&&task!=7)return; // An unrelated or not-yet-cancelled task is not safe fallback evidence.
    if(now()-tx.started>=Limit){rollback("timeout-before-dead-driver-fallback");recover();return;}
    auto choice=vehicle_teleport_seat_policy::choose(tx.target,candidate,guard,false);
    if(choice.seat==-2){rollback("dead-driver-no-passenger-fallback");recover();return;}
    tx.seat=choice.seat;tx.npc=choice.passenger;
    if(tx.npc){tx.npcModel=ENTITY::GET_ENTITY_MODEL(tx.npc);tx.guard=guard(tx.npc);bodyguard_drive_release_seat_passenger(tx.npc);}
    tx.stage=tx.npc ? Stage::Vacating : Stage::MovingPlayer;
    event(reason);event("dead-driver-passenger-fallback");
}
void advanceCorpse(){
    const RideContext sourceRide=resolveRide(tx.player);
    if((tx.source&&(sourceRide.state!=RideState::Seated||sourceRide.vehicle!=tx.source||sourceRide.seat!=tx.original)) ||
       (!tx.source&&sourceRide.state!=RideState::OnFoot)){rollback("dead-driver-source-state-changed");recover();return;}
    if(bodyguard_drive_owns_vehicle(tx.target)||chauffeur_conflicts_with_bodyguard_drive(0,tx.target)||
       (tx.source&&chauffeur_conflicts_with_bodyguard_drive(0,tx.source))){rollback("dead-driver-owner-conflict");recover();return;}
    Ped driver=VEHICLE::GET_PED_IN_VEHICLE_SEAT(tx.target,-1,FALSE);
    if(!tx.corpseLeaveSent){
        if(driver!=tx.corpse||!corpse()){rollback("dead-driver-changed-before-leave");recover();return;}
        int status=TASK::GET_SCRIPT_TASK_STATUS(tx.corpse,LeaveTask);
        if(status>=0&&status<=2){rollback("dead-driver-preexisting-leave");recover();return;}
        tx.corpseLeaveSent=tx.corpseLeaveOwned=true;
        TASK::TASK_LEAVE_VEHICLE(tx.corpse,tx.target,16);event("dead-driver-leave-issued");
        if(!corpse()){rollback("dead-driver-changed-after-leave");recover();return;}
        driver=VEHICLE::GET_PED_IN_VEHICLE_SEAT(tx.target,-1,FALSE);
    }
    if(driver!=tx.corpse){
        const RideContext ride=resolveRide(tx.corpse);
        if(ride.gettingIn||ride.actualSeat>=-1){rollback("dead-driver-moved-externally");recover();return;}
        if(!driver&&empty(tx.target,-1)&&ride.state==RideState::OnFoot&&
           vehicle_teleport_seat_policy::corpseOutside(tx.target,tx.corpse)){
            tx.corpseLeaveOwned=false;tx.stage=Stage::MovingPlayer;event("dead-driver-seat-released");return;
        }
        corpseFallback("dead-driver-driver-busy-or-exit-unconfirmed");return;
    }
    int status=TASK::GET_SCRIPT_TASK_STATUS(tx.corpse,LeaveTask);
    if(status==3||status==7)corpseFallback("dead-driver-leave-inactive");
    else if(now()-tx.started>=DeadDriverWait)corpseFallback("dead-driver-leave-wait-ended");
}
void advance(){
    if(tx.stage==Stage::Idle)return;
    if(tx.stage==Stage::Rollback){recover();return;}
    if(!car(tx.target,tx.targetModel) || !sourceValid() || !associated() || (tx.npc && !npc()))
        rollback("identity-or-context-changed");
    if(tx.stage==Stage::VacatingDeadDriver&&!corpse())rollback("dead-driver-identity-changed");
    if(tx.stage!=Stage::Rollback && now()-tx.started>=Limit)rollback("timeout");
    if(tx.stage==Stage::Rollback){recover();return;}
    if(tx.stage==Stage::VacatingDeadDriver){advanceCorpse();if(tx.stage==Stage::Rollback||tx.stage==Stage::Idle)return;}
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
        if(!player() || !car(tx.target,tx.targetModel) || !sourceValid() || (tx.npc && !npc()) || (tx.corpse&&!corpse()) ||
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
    auto choice=vehicle_teleport_seat_policy::choose(target,candidate,guard);
    int seat=choice.seat;Ped displaced=choice.passenger;
    rayEvent("seat-selected",choice.reason,-1,displaced,target);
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
    tx.corpse=choice.corpse;tx.corpseModel=choice.corpseModel;
    tx.started=now();tx.stage=tx.corpse ? Stage::VacatingDeadDriver : (displaced ? Stage::Vacating : Stage::MovingPlayer);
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
bool queryContextValid(){
    const RideContext ride=resolveRide(aimQuery.player);
    return !aimQuery.cancelled && vehicle_teleport_gun_suppresses_fire() && !is_menu_showing() &&
        vehicle_seat_identity(aimQuery.player,aimQuery.playerModel) && PLAYER::PLAYER_PED_ID()==aimQuery.player &&
        ride.state!=RideState::Unsettled && ride.state==aimQuery.rideState && ride.vehicle==aimQuery.source && ride.seat==aimQuery.seat &&
        (!aimQuery.source || (car(aimQuery.source,aimQuery.sourceModel)&&ride.vehicleModel==aimQuery.sourceModel));
}
void pollQuery(){
    if(!aimQuery.handle)return;
    if(!aimQuery.cancelled && now()-aimQuery.started>=QueryLimit){cancelQuery("query-timeout");noTarget("query-timeout");}
    if(!aimQuery.cancelled && !queryContextValid())cancelQuery("query-context-changed");
    BOOL hit=FALSE;Vector3 position{},normal{};Entity entity=0;
    int status=SHAPETEST::GET_SHAPE_TEST_RESULT(aimQuery.handle,&hit,&position,&normal,&entity);
    if(status!=aimQuery.status){aimQuery.status=status;rayEvent("ray-status","",status);}
    if(status!=0 && status!=2)return; // Pending outputs are undefined; keep the one engine handle until terminal.
    bool cancelled=aimQuery.cancelled;
    if(status==2)rayEvent("ray-hit",hit ? "collision" : "no-collision",status,entity);
    aimQuery.handle=0;
    if(cancelled){rayEvent("ray-discarded","cancelled-or-expired",status);return;}
    if(status!=2){noTarget("invalid-ray-handle");return;}
    if(hit){
        if(!finite(position)){noTarget("nonfinite-hit");return;}
        double x=static_cast<double>(position.x)-aimQuery.origin.x,y=static_cast<double>(position.y)-aimQuery.origin.y,z=static_cast<double>(position.z)-aimQuery.origin.z;
        if(x*x+y*y+z*z>static_cast<double>(RayRange+0.1f)*(RayRange+0.1f)){noTarget("hit-out-of-range");return;}
    }
    Vehicle target=0;
    if(hit&&ENTITY::DOES_ENTITY_EXIST(entity)&&ENTITY::IS_ENTITY_A_VEHICLE(entity))target=entity;
    else if(hit&&ENTITY::DOES_ENTITY_EXIST(entity)&&ENTITY::IS_ENTITY_A_PED(entity)){
        const RideContext hitRide=resolveRide(entity);
        if(hitRide.state==RideState::Seated)target=hitRide.vehicle;
        std::ostringstream out;out<<"[vehicle-teleport-gun] query="<<querySerial<<" t="<<now()<<" event=hit-ped-context hit_entity="<<entity;
        rideFields(out,hitRide);write_text_to_log_file(out.str());
    }
    namespace picking=vehicle_teleport_targeting;
    const auto ray=picking::snapshot(aimQuery.origin,aimQuery.direction);
    picking::Blocker blocker;
    if(aimQuery.verifyingObb){
        // A verification hit on the already locked vehicle is not an external
        // blocker. Never replace the locked selection with this ray's result.
        if(target!=aimQuery.pick.vehicle && !picking::obstruction(ray,hit,position,blocker)){noTarget("obb-uncertain-blocker");return;}
        if(!picking::revalidate(aimQuery.pick,ray,aimQuery.source,blocker,aimQuery.detection)){noTarget(aimQuery.detection.rejection);return;}
        if(!queryContextValid()||now()-aimQuery.started>=QueryLimit){noTarget("obb-context-or-deadline-changed");return;}
        rayEvent("target-resolved","obb-revalidated",status,entity,aimQuery.pick.vehicle);request(aimQuery.pick.vehicle);return;
    }
    if(target&&car(target,ENTITY::GET_ENTITY_MODEL(target))){
        rayEvent("target-resolved","vehicle-or-seated-occupant",status,entity,target);request(target);return;
    }
    rayEvent("target-resolved","hit-is-not-vehicle-or-occupant",status,entity,0);
    if(!picking::obstruction(ray,hit,position,blocker)){noTarget("obb-uncertain-blocker");return;}
    aimQuery.pick=picking::scan(ray,aimQuery.source,blocker,aimQuery.detection);
    rayEvent("obb-scan",aimQuery.detection.rejection,status,entity,aimQuery.pick.vehicle);
    if(!aimQuery.pick.vehicle){
        if(aimQuery.detection.poolTruncated){noTarget(aimQuery.detection.rejection);return;}
        noTarget(!hit ? "ray-miss" : (!ENTITY::DOES_ENTITY_EXIST(entity) ? "world-or-invalid-entity" : "invalid-target-vehicle"));return;
    }
    if(!queryContextValid()||now()-aimQuery.started>=QueryLimit){noTarget("obb-context-or-deadline-changed");return;}
    // Original handle is terminal. A single additional asynchronous probe owns
    // the same request and original deadline; scans never create a second owner.
    aimQuery.verifyingObb=true;aimQuery.status=-1;
    aimQuery.handle=SHAPETEST::START_SHAPE_TEST_LOS_PROBE(aimQuery.origin.x,aimQuery.origin.y,aimQuery.origin.z,
        aimQuery.origin.x+aimQuery.direction.x*RayRange,aimQuery.origin.y+aimQuery.direction.y*RayRange,
        aimQuery.origin.z+aimQuery.direction.z*RayRange,RayFlags,aimQuery.player,0);
    if(!aimQuery.handle){noTarget("obb-verification-start-failed");return;}
    rayEvent("obb-verification-start");
}
}

bool vehicle_teleport_gun_busy(){return vehicle_teleport_local::tx.stage!=vehicle_teleport_local::Stage::Idle;}
bool vehicle_teleport_gun_reserves(Ped p){using namespace vehicle_teleport_local;return vehicle_teleport_gun_busy() && ((p==tx.npc&&npc()) || (p==tx.corpse&&corpse()));}
bool vehicle_teleport_gun_in_vehicle(Vehicle v){using namespace vehicle_teleport_local;return vehicle_teleport_gun_busy() && v && (v==tx.source || v==tx.target);}
bool vehicle_teleport_gun_keeps_passenger(Ped p,Vehicle v){
    using namespace vehicle_teleport_local;
    return vehicle_teleport_gun_busy() && tx.original>=0 && p==tx.player && v==tx.source && sourceValid() && associated();
}
void cancel_vehicle_teleport_gun(const char* reason){vehicle_teleport_local::cancelQuery(reason);vehicle_teleport_local::triggerArmed=false;vehicle_teleport_local::rollback(reason);vehicle_teleport_local::advance();}
void set_vehicle_teleport_gun(bool enabled){
    vehicle_teleport_targeting::resetModelCache();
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
    bool keyboard=PAD::IS_USING_KEYBOARD_AND_MOUSE(2),focused=gameWindowFocused();
    // Use the current physical state only; GetAsyncKeyState's low edge bit is
    // shared with other callers and cannot provide a reliable press event.
    bool mouseLeft=(GetAsyncKeyState(VK_LBUTTON)&0x8000)!=0;
    bool mouseRight=(GetAsyncKeyState(VK_RBUTTON)&0x8000)!=0;
    bool mousePressed=mouseLeft&&!lastMouseLeft;
    bool changed=active!=lastActive || p!=lastPlayer || model!=lastPlayerModel || v!=lastCar || carModel!=lastCarModel ||
        weapon!=lastWeapon || seat!=lastSeat || menu!=lastMenu || ride.state!=lastRide.state ||
        keyboard!=lastKeyboard || focused!=lastFocused;
    bool rideChanged=!sameRideObservation(ride,lastRide);
    lastRide=ride;
    lastActive=active;lastPlayer=p;lastCar=v;lastSeat=seat;lastMenu=menu;
    lastPlayerModel=model;lastCarModel=carModel;lastWeapon=weapon;
    lastKeyboard=keyboard;lastFocused=focused;
    if(changed || menu || !active){triggerArmed=false;cancelQuery(!focused ? "window-unfocused" : (menu ? "menu-open" : "input-context-changed"));}
    if(ride.state==RideState::Unsettled){triggerArmed=false;cancelQuery("source-state-unsettled");}
    if(!focused){triggerArmed=false;cancelQuery("window-unfocused");}
    if(busy)cancelQuery("seat-transaction-busy");
    pollQuery(); // Drain cancelled/expired handles even while this feature is inactive.
    if(active) {
        suppress_vehicle_teleport_gun_fire();
        bool onFoot=ride.state==RideState::OnFoot;
        int first=onFoot ? INPUT_ATTACK : (ride.actualSeat==-1 ? INPUT_VEH_ATTACK : INPUT_VEH_PASSENGER_ATTACK);
        int second=onFoot ? INPUT_ATTACK2 : (ride.actualSeat==-1 ? INPUT_VEH_ATTACK2 : INPUT_VEH_PASSENGER_ATTACK);
        const AttackInput firstInput=readAttackInput(first),secondInput=readAttackInput(second);
        // In keyboard/mouse mode only physical LMB owns the release latch.
        // Keep the original context-specific attack mapping for controllers.
        bool held=keyboard ? mouseLeft : (firstInput.held()||secondInput.held());
        bool pressed=keyboard ? mousePressed : (firstInput.pressed()||secondInput.pressed());
        bool armedBefore=triggerArmed,trigger=false;
        const char* gate="waiting-release";
        if(!focused)gate="window-unfocused";
        else if(menu)gate="menu-open";
        else if(ride.state==RideState::Unsettled)gate="source-state-unsettled";
        else if(changed)gate="input-context-changed";
        else if(!held&&!pressed){triggerArmed=true;gate="released";}
        else {
            trigger=triggerArmed;triggerArmed=false;
            gate=!trigger ? "waiting-release" : (queryBusy ? "query-busy" : (busy ? "seat-busy" : "ready"));
        }
        if(changed || rideChanged || held!=lastHeld || pressed!=lastPressed || armedBefore!=triggerArmed ||
           mouseLeft!=lastMouseLeft || mouseRight!=lastMouseRight || busy!=lastBusy || queryBusy!=lastQueryBusy ||
           firstInput.heldGroups!=lastFirstInput.heldGroups || firstInput.pressedGroups!=lastFirstInput.pressedGroups ||
           secondInput.heldGroups!=lastSecondInput.heldGroups || secondInput.pressedGroups!=lastSecondInput.pressedGroups){
            std::ostringstream out;out<<"[vehicle-teleport-gun] query="<<querySerial<<" t="<<vehicle_teleport_local::now()<<" event=input held="<<held
                <<" pressed="<<pressed<<" armed="<<armedBefore<<" reset="<<changed<<" menu="<<menu
                <<" busy="<<busy<<" query_busy="<<queryBusy<<" player="<<p<<" weapon="<<weapon
                <<" source="<<v<<" original="<<seat<<" controls="<<first<<","<<second
                <<" input_device="<<(keyboard ? "keyboard-mouse" : "controller")<<" focused="<<focused
                <<" mouse_left="<<mouseLeft<<" mouse_left_pressed="<<mousePressed<<" mouse_right="<<mouseRight
                <<" first_held="<<firstInput.held()<<" first_pressed="<<firstInput.pressed()
                <<" first_held_groups="<<firstInput.heldGroups<<" first_pressed_groups="<<firstInput.pressedGroups
                <<" second_held="<<secondInput.held()<<" second_pressed="<<secondInput.pressed()
                <<" second_held_groups="<<secondInput.heldGroups<<" second_pressed_groups="<<secondInput.pressedGroups
                <<" armed_after="<<triggerArmed<<" trigger="<<(trigger&&!busy&&!queryBusy)<<" input_gate="<<gate;
            rideFields(out,ride);
            write_text_to_log_file(out.str());
        }
        lastHeld=held;lastPressed=pressed;
        lastFirstInput=firstInput;lastSecondInput=secondInput;lastBusy=busy;lastQueryBusy=queryBusy;
        if(trigger && !busy && !queryBusy)startQuery(p,ride);
        else if(trigger){rayEvent("trigger-rejected",queryBusy ? "query-busy" : "seat-busy");set_status_text(tr("VehicleSeats.Busy","A seat change is already in progress."));}
    }
    lastMouseLeft=mouseLeft;lastMouseRight=mouseRight;
    advance();
}
