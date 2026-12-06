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
#include <sstream>

extern bool featureGravityGun;
extern std::vector<Ped> spawnedENTBodyguards;
bool featureVehicleTeleportGun=false;

namespace vehicle_teleport_local {
using Tick=std::uint32_t;
constexpr Tick Limit=1000;
constexpr Hash LeaveTask=0x1AE73569;
enum class Stage { Idle, Vacating, MovingPlayer, Verify, Rollback };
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
std::uint64_t serial=0;
bool triggerArmed=false,lastActive=false,lastMenu=false;
Ped lastPlayer=0;
Vehicle lastCar=0;
int lastSeat=-2;

Tick now(){return static_cast<Tick>(MISC::GET_GAME_TIMER());}
bool guard(Ped p){return std::find(spawnedENTBodyguards.begin(),spawnedENTBodyguards.end(),p)!=spawnedENTBodyguards.end();}
bool car(Vehicle v,Hash model){
    return v && ENTITY::DOES_ENTITY_EXIST(v) && ENTITY::IS_ENTITY_A_VEHICLE(v) &&
        !ENTITY::IS_ENTITY_DEAD(v,FALSE) && ENTITY::GET_ENTITY_MODEL(v)==model;
}
bool player(){return PLAYER::PLAYER_PED_ID()==tx.player && vehicle_seat_identity(tx.player,tx.playerModel);}
bool npc(){return vehicle_seat_identity(tx.npc,tx.npcModel) && !PED::IS_PED_A_PLAYER(tx.npc) && (!tx.guard || guard(tx.npc));}
bool at(Ped p,Vehicle v,int seat){
    return PED::GET_VEHICLE_PED_IS_IN(p,FALSE)==v && VEHICLE::GET_PED_IN_VEHICLE_SEAT(v,seat,FALSE)==p;
}
bool empty(Vehicle v,int seat){
    // The SDK's third argument includes pending enter/shuffle tasks.
    return !VEHICLE::GET_PED_IN_VEHICLE_SEAT(v,seat,FALSE) && VEHICLE::IS_VEHICLE_SEAT_FREE(v,seat,TRUE);
}
bool sourceValid(){return !tx.source || car(tx.source,tx.sourceModel);}
bool atSource(){return tx.source ? sourceValid() && at(tx.player,tx.source,tx.original) : !PED::GET_VEHICLE_PED_IS_IN(tx.player,FALSE);}
bool atTarget(){return car(tx.target,tx.targetModel) && at(tx.player,tx.target,tx.seat);}
bool associated(){
    if(!player()) return false;
    if(atSource() || (tx.moveSent && atTarget())) return true;
    // Tolerate only a native transition that still has authoritative source occupancy.
    return tx.moveSent && tx.source && sourceValid() && !PED::GET_VEHICLE_PED_IS_IN(tx.player,FALSE) &&
        VEHICLE::GET_PED_IN_VEHICLE_SEAT(tx.source,tx.original,FALSE)==tx.player;
}
void event(const char* reason){
    std::ostringstream out;
    out<<"[vehicle-teleport-gun] request="<<tx.id<<" t="<<now()<<" stage="<<static_cast<int>(tx.stage)
       <<" event="<<reason<<" player="<<tx.player<<" source="<<tx.source<<" target="<<tx.target
       <<" original="<<tx.original<<" seat="<<tx.seat<<" npc="<<tx.npc;
    write_text_to_log_file(out.str());
}
void stopLeave(){
    if(tx.leaveOwned && car(tx.target,tx.targetModel) && npc()) {
        Vehicle v=PED::GET_VEHICLE_PED_IS_IN(tx.npc,FALSE);
        int status=TASK::GET_SCRIPT_TASK_STATUS(tx.npc,LeaveTask);
        if((!v || at(tx.npc,tx.target,tx.seat)) && status>=0 && status<=2) {
            TASK::CLEAR_PED_TASKS(tx.npc);
            event("cancel-owned-leave");
        }
    }
    tx.leaveOwned=false;
}
void observeExit(){
    if(tx.leaveSent && !tx.vacated && npc() && !PED::GET_VEHICLE_PED_IS_IN(tx.npc,FALSE)) {
        tx.vacated=true;tx.npcExit=ENTITY::GET_ENTITY_COORDS(tx.npc,TRUE);
    }
}
bool recoverableNpc(){
    if(!tx.vacated || !npc() || PED::GET_VEHICLE_PED_IS_IN(tx.npc,FALSE)) return false;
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
       !PED::IS_PED_SITTING_IN_VEHICLE(tx.player,tx.source))return;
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
        if(!tx.vacated || PED::GET_VEHICLE_PED_IS_IN(tx.npc,FALSE)) {rollback("npc-moved-externally");recover();return;}
        tx.stage=Stage::MovingPlayer;event("moving-player");
    }
    if(tx.stage==Stage::MovingPlayer) {
        if(!player() || !car(tx.target,tx.targetModel) || !sourceValid() || (tx.npc && !npc()) ||
           !atSource() || !empty(tx.target,tx.seat)){rollback("identity-or-seat-before-move");recover();return;}
        tx.moveSent=true;tx.stage=Stage::Verify;
        PED::SET_PED_INTO_VEHICLE(tx.player,tx.target,tx.seat);event("verify");
    }
    if(tx.stage==Stage::Verify) {
        if(player() && atTarget() && PED::IS_PED_SITTING_IN_VEHICLE(tx.player,tx.target)){finish(true);return;}
        Ped p=VEHICLE::GET_PED_IN_VEHICLE_SEAT(tx.target,tx.seat,FALSE);
        if(p && p!=tx.player){rollback("seat-taken-during-move");recover();}
    }
}
bool candidate(Ped p,Vehicle v,int seat){
    return p && ENTITY::DOES_ENTITY_EXIST(p) && vehicle_seat_identity(p,ENTITY::GET_ENTITY_MODEL(p)) &&
        !PED::IS_PED_A_PLAYER(p) && at(p,v,seat) && PED::IS_PED_SITTING_IN_VEHICLE(p,v);
}
void request(){
    if(vehicle_seat_change_busy()){set_status_text(tr("VehicleSeats.Busy","A seat change is already in progress."));return;}
    Entity hit=0;
    if(!PLAYER::GET_ENTITY_PLAYER_IS_FREE_AIMING_AT(PLAYER::PLAYER_ID(),&hit) || !ENTITY::DOES_ENTITY_EXIST(hit)) {
        set_status_text(tr("VehicleTeleportGun.NoTarget", "Aim at a vehicle or its seated occupant."));return;
    }
    Vehicle target=0;
    if(ENTITY::IS_ENTITY_A_VEHICLE(hit))target=hit;
    else if(ENTITY::IS_ENTITY_A_PED(hit)) {
        Vehicle v=PED::GET_VEHICLE_PED_IS_IN(hit,FALSE);
        if(v && ENTITY::DOES_ENTITY_EXIST(v) && vehicle_seat_occupant_index(hit,v)>=-1 && PED::IS_PED_SITTING_IN_VEHICLE(hit,v))target=v;
    }
    if(!target || !car(target,ENTITY::GET_ENTITY_MODEL(target))) {
        set_status_text(tr("VehicleTeleportGun.NoTarget", "Aim at a vehicle or its seated occupant."));return;
    }
    Ped p=PLAYER::PLAYER_PED_ID();
    Vehicle source=PED::GET_VEHICLE_PED_IS_IN(p,FALSE);
    if(source==target)return;
    if(source && !car(source,ENTITY::GET_ENTITY_MODEL(source)))return;
    int original=source ? vehicle_seat_occupant_index(p,source) : -2;
    if(source && (!ENTITY::DOES_ENTITY_EXIST(source) || original<-1 || !PED::IS_PED_SITTING_IN_VEHICLE(p,source)))return;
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
    if(seat==-2){set_status_text(tr("VehicleTeleportGun.NoSeat", "No safe seat is available."));return;}
    if(bodyguard_drive_owns_vehicle(target)) {
        set_status_text(tr("BodyguardDrive.BodyguardBusy","Stop bodyguard driving first."));return;
    }
    if(chauffeur_conflicts_with_bodyguard_drive(displaced,target) ||
       (source && chauffeur_conflicts_with_bodyguard_drive(0,source))) {
        set_status_text(tr("BodyguardDrive.ChauffeurBusy","End the current chauffeur service first."));return;
    }
    tx=Transaction{};tx.id=++serial;tx.player=p;tx.source=source;tx.target=target;tx.original=original;tx.seat=seat;
    tx.playerModel=ENTITY::GET_ENTITY_MODEL(p);tx.targetModel=ENTITY::GET_ENTITY_MODEL(target);
    if(source){tx.sourceModel=ENTITY::GET_ENTITY_MODEL(source);tx.driver=VEHICLE::GET_PED_IN_VEHICLE_SEAT(source,-1,FALSE);if(tx.driver)tx.driverModel=ENTITY::GET_ENTITY_MODEL(tx.driver);}
    tx.npc=displaced;
    if(displaced){tx.npcModel=ENTITY::GET_ENTITY_MODEL(displaced);tx.guard=guard(displaced);}
    tx.started=now();tx.stage=displaced ? Stage::Vacating : Stage::MovingPlayer;
    if(displaced)bodyguard_drive_release_seat_passenger(displaced);
    event("requested");advance();
}
}

bool vehicle_teleport_gun_busy(){return vehicle_teleport_local::tx.stage!=vehicle_teleport_local::Stage::Idle;}
bool vehicle_teleport_gun_reserves(Ped p){using namespace vehicle_teleport_local;return vehicle_teleport_gun_busy() && p==tx.npc && npc();}
bool vehicle_teleport_gun_in_vehicle(Vehicle v){using namespace vehicle_teleport_local;return vehicle_teleport_gun_busy() && v && (v==tx.source || v==tx.target);}
bool vehicle_teleport_gun_keeps_passenger(Ped p,Vehicle v){
    using namespace vehicle_teleport_local;
    return vehicle_teleport_gun_busy() && tx.original>=0 && p==tx.player && v==tx.source && sourceValid() && associated();
}
void cancel_vehicle_teleport_gun(const char* reason){vehicle_teleport_local::triggerArmed=false;vehicle_teleport_local::rollback(reason);vehicle_teleport_local::advance();}
void set_vehicle_teleport_gun(bool enabled){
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
    Ped p=PLAYER::PLAYER_PED_ID();
    Vehicle v=ENTITY::DOES_ENTITY_EXIST(p) ? PED::GET_VEHICLE_PED_IS_IN(p,FALSE) : 0;
    int seat=v && ENTITY::DOES_ENTITY_EXIST(v) ? vehicle_seat_occupant_index(p,v) : -2;
    bool menu=is_menu_showing();
    bool changed=active!=lastActive || p!=lastPlayer || v!=lastCar || seat!=lastSeat || menu!=lastMenu;
    lastActive=active;lastPlayer=p;lastCar=v;lastSeat=seat;lastMenu=menu;
    if(changed || menu || !active)triggerArmed=false;
    if(active) {
        suppress_vehicle_teleport_gun_fire();
        int first=!v ? INPUT_ATTACK : (seat==-1 ? INPUT_VEH_ATTACK : INPUT_VEH_PASSENGER_ATTACK);
        int second=!v ? INPUT_ATTACK2 : (seat==-1 ? INPUT_VEH_ATTACK2 : INPUT_VEH_PASSENGER_ATTACK);
        bool held=false,pressed=false;
        for(int group=0;group<=2;++group)for(int control:{first,second}) {
            held=PAD::IS_DISABLED_CONTROL_PRESSED(group,control) || held;
            pressed=PAD::IS_DISABLED_CONTROL_JUST_PRESSED(group,control) || pressed;
        }
        if(!changed && !menu) {
            if(!held && !pressed)triggerArmed=true;
            else if(held || pressed){
                bool trigger=triggerArmed && pressed;triggerArmed=false;
                if(trigger && !busy)request();
                else if(trigger){event("trigger-rejected-busy");set_status_text(tr("VehicleSeats.Busy","A seat change is already in progress."));}
            }
        }
    }
    advance();
}
