#include "vehicle_seats.h"
#include "vehicle_teleport_gun.h"
#include <vector>
#include "bodyguards.h"
#include "bodyguard_drive.h"
#include "drive_to_marker.h"
#include "../io/translation.h"
#include "../debug/debuglog.h"
#include <algorithm>
#include <cstdint>
#include <sstream>

extern std::vector<Ped> spawnedENTBodyguards;
namespace vehicle_seats_local {
using Tick=std::uint32_t;
constexpr Tick Limit=1000;
constexpr Hash LeaveTask=0x1AE73569;
enum class Stage { Idle, Vacating, MovingPlayer, MovingNPC, Rollback };
struct Transaction {
    Stage stage=Stage::Idle;
    Ped player=0,npc=0;
    Vehicle vehicle=0;
    Hash playerModel=0,npcModel=0,vehicleModel=0;
    int original=-2,target=-2;
    Tick started=0,rollbackAt=0;
    bool sent=false,leaveOwned=false,wasGuard=false,rollbackPlayerSent=false,rollbackNpcSent=false;
};
Transaction tx;
bool advancing=false;
Tick clockNow(){return static_cast<Tick>(MISC::GET_GAME_TIMER());}
bool identity(Ped p,Hash model){
    return p && ENTITY::DOES_ENTITY_EXIST(p) && ENTITY::IS_ENTITY_A_PED(p) &&
        ENTITY::GET_ENTITY_MODEL(p)==model && !PED::IS_PED_DEAD_OR_DYING(p,TRUE);
}
bool carValid(){return tx.vehicle && ENTITY::DOES_ENTITY_EXIST(tx.vehicle) && !ENTITY::IS_ENTITY_DEAD(tx.vehicle,FALSE) && ENTITY::GET_ENTITY_MODEL(tx.vehicle)==tx.vehicleModel;}
bool playerValid(){return PLAYER::PLAYER_PED_ID()==tx.player && identity(tx.player,tx.playerModel) &&
    PED::GET_VEHICLE_PED_IS_IN(tx.player,FALSE)==tx.vehicle &&
    (VEHICLE::GET_PED_IN_VEHICLE_SEAT(tx.vehicle,tx.original,FALSE)==tx.player ||
     VEHICLE::GET_PED_IN_VEHICLE_SEAT(tx.vehicle,tx.target,FALSE)==tx.player);}
bool npcValid(){
    if(!identity(tx.npc,tx.npcModel) || PED::IS_PED_A_PLAYER(tx.npc)) return false;
    if(tx.wasGuard && std::find(spawnedENTBodyguards.begin(),spawnedENTBodyguards.end(),tx.npc)==spawnedENTBodyguards.end()) return false;
    Vehicle car=PED::GET_VEHICLE_PED_IS_IN(tx.npc,FALSE);
    return !car || car==tx.vehicle;
}
Ped occupant(int seat){return VEHICLE::GET_PED_IN_VEHICLE_SEAT(tx.vehicle,seat,FALSE);}
bool freeSeat(int seat){return !occupant(seat) && VEHICLE::IS_VEHICLE_SEAT_FREE(tx.vehicle,seat,FALSE);}
int actualSeat(Ped p,Vehicle car){
    int count=VEHICLE::GET_VEHICLE_MODEL_NUMBER_OF_SEATS(ENTITY::GET_ENTITY_MODEL(car));
    for(int seat=-1;seat<count-1;++seat) if(VEHICLE::GET_PED_IN_VEHICLE_SEAT(car,seat,FALSE)==p) return seat;
    return -2;
}
void event(const char* reason){
    std::ostringstream out;
    out<<"[vehicle-seats] t="<<clockNow()<<" stage="<<static_cast<int>(tx.stage)<<" event="<<reason
       <<" player="<<tx.player<<" npc="<<tx.npc<<" vehicle="<<tx.vehicle<<" from="<<tx.original<<" to="<<tx.target;
    write_text_to_log_file(out.str());
}
void cancelOwnedLeave(){
    if(tx.leaveOwned && carValid() && npcValid()) {
        int status=TASK::GET_SCRIPT_TASK_STATUS(tx.npc,LeaveTask);
        if(status==0 || status==1 || status==2) {
            // No targeted native cancellation exists. Only clear when our
            // still-associated NPC has the leave task this transaction issued.
            TASK::CLEAR_PED_TASKS(tx.npc);
            event("cancel-owned-leave-task");
        }
    }
    tx.leaveOwned=false;
}
bool completed(){return carValid() && playerValid() && PED::IS_PED_SITTING_IN_VEHICLE(tx.player,tx.vehicle) && occupant(tx.target)==tx.player &&
    (!tx.npc || (npcValid() && PED::IS_PED_SITTING_IN_VEHICLE(tx.npc,tx.vehicle) && occupant(tx.original)==tx.npc));}
void finish(bool success){
    cancelOwnedLeave();event(success ? "completed" : "failed-or-rolled-back");
    tx=Transaction{};
    if(!success) set_status_text(tr("VehicleSeats.Failed","Seat change failed; safe recovery was attempted."));
}
void rollback(const char* reason){
    if(tx.stage==Stage::Idle || tx.stage==Stage::Rollback) return;
    event(reason);cancelOwnedLeave();tx.stage=Stage::Rollback;tx.rollbackAt=clockNow();
}
void rollbackTick(){
    if(completed()){finish(true);return;}
    if(!carValid() || !playerValid()){finish(false);return;}
    int seat=actualSeat(tx.player,tx.vehicle);
    if(seat!=tx.original && seat!=tx.target){finish(false);return;}
    if(seat==tx.target) {
        if(!freeSeat(tx.original)){finish(false);return;}
        if(!tx.rollbackPlayerSent){tx.rollbackPlayerSent=true;PED::SET_PED_INTO_VEHICLE(tx.player,tx.vehicle,tx.original);}
        if(occupant(tx.original)!=tx.player) return;
    }
    if(!tx.npc){finish(false);return;}
    if(!npcValid()){finish(false);return;}
    int npcSeat=actualSeat(tx.npc,tx.vehicle);
    if(npcSeat==tx.target){finish(false);return;}
    if(npcSeat!=-2 || !freeSeat(tx.target)){finish(false);return;}
    if(!tx.rollbackNpcSent){tx.rollbackNpcSent=true;PED::SET_PED_INTO_VEHICLE(tx.npc,tx.vehicle,tx.target);}
    if(occupant(tx.target)==tx.npc) finish(false);
}
void advance(){
    if(advancing || tx.stage==Stage::Idle)return;
    advancing=true;
    // At most the three normal stages and a rollback step in this game frame.
    for(int step=0;step<4 && tx.stage!=Stage::Idle;++step) {
        if(completed()){finish(true);break;}
        if(tx.stage!=Stage::Rollback && (!carValid() || !playerValid() || (tx.npc && !npcValid()))) rollback("identity-or-vehicle-changed");
        if(tx.stage!=Stage::Rollback && clockNow()-tx.started>=Limit) rollback("operation-timeout");
        if(tx.stage==Stage::Rollback) {
            if(clockNow()-tx.rollbackAt>=Limit){finish(false);break;}
            rollbackTick();break;
        }
        if(tx.stage==Stage::Vacating) {
            if(occupant(tx.original)!=tx.player || (occupant(tx.target) && occupant(tx.target)!=tx.npc)) {rollback("seat-changed");continue;}
            if(!tx.sent){
                if(occupant(tx.target)!=tx.npc){rollback("npc-moved-before-vacate");continue;}
                tx.sent=true;tx.leaveOwned=true;TASK::TASK_LEAVE_VEHICLE(tx.npc,tx.vehicle,16);
            }
            if(!freeSeat(tx.target)) break;
            cancelOwnedLeave();tx.stage=Stage::MovingPlayer;tx.sent=false;event("moving-player");
        }
        if(tx.stage==Stage::MovingPlayer) {
            if(!carValid() || !playerValid() || (tx.npc && !npcValid())) {rollback("identity-before-player-move");continue;}
            if(occupant(tx.target)!=tx.player){
                if(occupant(tx.original)!=tx.player || !freeSeat(tx.target)){rollback("player-seat-not-free");continue;}
                if(!tx.sent){tx.sent=true;PED::SET_PED_INTO_VEHICLE(tx.player,tx.vehicle,tx.target);}
                if(occupant(tx.target)!=tx.player) break;
            }
            if(!tx.npc){if(completed())finish(true);break;}
            if(!freeSeat(tx.original)){rollback("original-seat-taken");continue;}
            tx.stage=Stage::MovingNPC;tx.sent=false;event("moving-npc");
        }
        if(tx.stage==Stage::MovingNPC) {
            if(!carValid() || !playerValid() || !npcValid()) {rollback("identity-before-npc-move");continue;}
            if(occupant(tx.original)==tx.npc && occupant(tx.target)==tx.player) break; // awaiting sitting-state confirmation
            if(occupant(tx.target)!=tx.player || !freeSeat(tx.original)){rollback("npc-seat-not-free");continue;}
            if(actualSeat(tx.npc,tx.vehicle)!=-2){rollback("npc-moved-externally");continue;}
            if(!tx.sent){tx.sent=true;PED::SET_PED_INTO_VEHICLE(tx.npc,tx.vehicle,tx.original);}
            if(completed())finish(true);
            break;
        }
    }
    advancing=false;
}
}

bool vehicle_seat_change_reserves(Ped p){
    if(vehicle_teleport_gun_reserves(p))return true;
    using namespace vehicle_seats_local;
    return tx.stage!=Stage::Idle && p==tx.npc && identity(p,tx.npcModel) && !PED::IS_PED_A_PLAYER(p);
}
bool vehicle_seat_change_in_vehicle(Vehicle v){
    if(vehicle_teleport_gun_in_vehicle(v))return true;
    return vehicle_seats_local::tx.stage!=vehicle_seats_local::Stage::Idle && v && v==vehicle_seats_local::tx.vehicle;
}
bool vehicle_seat_change_keeps_passenger(Ped player,Vehicle vehicle){
    if(vehicle_teleport_gun_keeps_passenger(player,vehicle))return true;
    using namespace vehicle_seats_local;
    return tx.stage!=Stage::Idle && tx.original>=0 && tx.target>=0 && tx.player==player &&
        tx.vehicle==vehicle && carValid() && playerValid();
}
void maintain_vehicle_seat_change(){vehicle_seats_local::advance();}
void cancel_vehicle_seat_change(const char* reason){
    cancel_vehicle_teleport_gun(reason);
    vehicle_seats_local::rollback(reason);vehicle_seats_local::advance();
}
void vehicle_seat_change_before_dismiss(Ped p){
    if(vehicle_seat_change_reserves(p)) cancel_vehicle_seat_change("participant-dismissed");
}
void request_vehicle_seat_change(int targetSeat){
    using namespace vehicle_seats_local;
    if(vehicle_seat_change_busy()){set_status_text(tr("VehicleSeats.Busy","A seat change is already in progress."));return;}
    Ped player=PLAYER::PLAYER_PED_ID();
    if(!ENTITY::DOES_ENTITY_EXIST(player) || PED::IS_PED_DEAD_OR_DYING(player,TRUE) || !PED::IS_PED_SITTING_IN_ANY_VEHICLE(player)) {
        set_status_text(tr("VehicleMenu.PlayerNotInVehicle","Player not in vehicle"));return;
    }
    Vehicle car=PED::GET_VEHICLE_PED_IS_IN(player,FALSE);
    if(!car || !ENTITY::DOES_ENTITY_EXIST(car) || ENTITY::IS_ENTITY_DEAD(car,FALSE)) {
        set_status_text(tr("VehicleSeats.Invalid","That seat or occupant cannot be exchanged."));return;
    }
    int count=VEHICLE::GET_VEHICLE_MODEL_NUMBER_OF_SEATS(ENTITY::GET_ENTITY_MODEL(car));
    int original=actualSeat(player,car);
    if(original==targetSeat)return;
    Ped npc=targetSeat>=-1 && targetSeat<count-1 ? VEHICLE::GET_PED_IN_VEHICLE_SEAT(car,targetSeat,FALSE) : 0;
    if(original<-1 || targetSeat<-1 || targetSeat>=count-1 ||
        (npc && (!ENTITY::DOES_ENTITY_EXIST(npc) || !ENTITY::IS_ENTITY_A_PED(npc) || PED::IS_PED_A_PLAYER(npc) ||
         PED::IS_PED_DEAD_OR_DYING(npc,TRUE) || !PED::IS_PED_SITTING_IN_VEHICLE(npc,car))) ||
        (!npc && !VEHICLE::IS_VEHICLE_SEAT_FREE(car,targetSeat,FALSE))) {
        set_status_text(tr("VehicleSeats.Invalid","That seat or occupant cannot be exchanged."));return;
    }
    if(chauffeur_conflicts_with_bodyguard_drive(npc,car)) {
        set_status_text(tr("BodyguardDrive.ChauffeurBusy","End the current chauffeur service first."));return;
    }
    tx=Transaction{};tx.player=player;tx.npc=npc;tx.vehicle=car;
    tx.playerModel=ENTITY::GET_ENTITY_MODEL(player);tx.vehicleModel=ENTITY::GET_ENTITY_MODEL(car);
    if(npc){tx.npcModel=ENTITY::GET_ENTITY_MODEL(npc);tx.wasGuard=std::find(spawnedENTBodyguards.begin(),spawnedENTBodyguards.end(),npc)!=spawnedENTBodyguards.end();}
    tx.original=original;tx.target=targetSeat;tx.started=clockNow();tx.stage=npc ? Stage::Vacating : Stage::MovingPlayer;
    if((targetSeat==-1 || original==-1) && bodyguard_drive_owns_vehicle(car)) cancel_bodyguard_drive("seat-driver-handoff");
    else if(npc) bodyguard_drive_release_seat_passenger(npc);
    event("requested");advance();
}
void cycle_vehicle_seat(){
    using namespace vehicle_seats_local;
    if(vehicle_seat_change_busy()){request_vehicle_seat_change(-2);return;}
    Ped player=PLAYER::PLAYER_PED_ID();
    if(!ENTITY::DOES_ENTITY_EXIST(player) || !PED::IS_PED_SITTING_IN_ANY_VEHICLE(player)) {request_vehicle_seat_change(-2);return;}
    Vehicle car=PED::GET_VEHICLE_PED_IS_IN(player,FALSE);
    if(!car || !ENTITY::DOES_ENTITY_EXIST(car))return;
    int count=VEHICLE::GET_VEHICLE_MODEL_NUMBER_OF_SEATS(ENTITY::GET_ENTITY_MODEL(car));
    int seat=actualSeat(player,car);
    if(count<=1 || seat<-1)return;
    request_vehicle_seat_change(seat==count-2 ? -1 : seat+1);
}
bool vehicle_seat_change_busy(){return vehicle_seats_local::tx.stage!=vehicle_seats_local::Stage::Idle || vehicle_teleport_gun_busy();}
bool vehicle_seat_identity(Ped p,Hash model){return vehicle_seats_local::identity(p,model);}
int vehicle_seat_occupant_index(Ped p,Vehicle v){return vehicle_seats_local::actualSeat(p,v);}
