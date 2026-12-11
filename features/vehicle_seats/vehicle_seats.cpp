#include "vehicle_seats.h"
#include "vehicle_ride_state.h"
#include "vehicle_teleport_gun.h"
#include "vehicle_teleport_seat_policy.h"
#include <vector>
#include "bodyguards.h"
#include "bodyguard_drive.h"
#include "drive_to_marker.h"
#include "../io/translation.h"
#include "../debug/debuglog.h"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <sstream>

extern std::vector<Ped> spawnedENTBodyguards;
namespace vehicle_seats_local {
using Tick=std::uint32_t;
using RideState=vehicle_ride::State;
constexpr Tick Limit=1000;
constexpr Hash LeaveTask=0x1AE73569;
constexpr Hash AnyTask=0x55966344;
constexpr int BlockEvents=17;
constexpr float ExitMargin=0.75f;
enum class Stage { Idle, Vacating, MovingPlayer, MovingNPC, Rollback };
struct Transaction {
    Stage stage=Stage::Idle;
    std::uint64_t id=0;
    Ped player=0,npc=0;
    Vehicle vehicle=0;
    Hash playerModel=0,npcModel=0,vehicleModel=0;
    int original=-2,target=-2;
    Tick started=0,rollbackAt=0;
    bool sent=false,leaveOwned=false,wasGuard=false,rollbackPlayerSent=false,rollbackNpcSent=false;
    bool forceIssued=false,warpIssued=false,blockOwned=false,tasksCleared=false,playerMoveSent=false,npcMoveSent=false;
    bool deadDriver=false;
    Vector3 outside{};
    std::string lastObservation;
};
Transaction tx;
std::uint64_t serial=0;
bool advancing=false;
Tick clockNow(){return static_cast<Tick>(MISC::GET_GAME_TIMER());}
bool identity(Ped p,Hash model){
    return p && ENTITY::DOES_ENTITY_EXIST(p) && ENTITY::IS_ENTITY_A_PED(p) &&
        ENTITY::GET_ENTITY_MODEL(p)==model && !PED::IS_PED_DEAD_OR_DYING(p,TRUE);
}
bool carValid(){return tx.vehicle && ENTITY::DOES_ENTITY_EXIST(tx.vehicle) && ENTITY::IS_ENTITY_A_VEHICLE(tx.vehicle) &&
    !ENTITY::IS_ENTITY_DEAD(tx.vehicle,FALSE) && ENTITY::GET_ENTITY_MODEL(tx.vehicle)==tx.vehicleModel;}
int actualSeat(Ped p,Vehicle car){
    int count=VEHICLE::GET_VEHICLE_MODEL_NUMBER_OF_SEATS(ENTITY::GET_ENTITY_MODEL(car));
    for(int seat=-1;seat<count-1;++seat) if(VEHICLE::GET_PED_IN_VEHICLE_SEAT(car,seat,FALSE)==p) return seat;
    return -2;
}
Ped occupant(int seat){return VEHICLE::GET_PED_IN_VEHICLE_SEAT(tx.vehicle,seat,FALSE);}
bool freeSeat(int seat){
    return !occupant(seat) && VEHICLE::IS_VEHICLE_SEAT_FREE(tx.vehicle,seat,TRUE);
}
bool playerValid(){
    if(PLAYER::PLAYER_PED_ID()!=tx.player || !identity(tx.player,tx.playerModel) || !carValid())return false;
    const auto ride=vehicle_ride::resolve(tx.player);
    if(ride.state==RideState::Seated && ride.vehicle!=tx.vehicle)return false;
    // Actual ownership tolerates sitting-state lag during our own movement.
    // A stale getter alone never proves either membership or completion.
    bool associated=ride.rawVehicle==tx.vehicle ||
        (!ride.rawVehicle && (tx.playerMoveSent || tx.rollbackPlayerSent));
    return associated && (occupant(tx.original)==tx.player || occupant(tx.target)==tx.player);
}
bool npcIdentity(){
    if(tx.deadDriver)return vehicle_teleport_seat_policy::deadIdentity(tx.npc,tx.npcModel);
    return identity(tx.npc,tx.npcModel) && !PED::IS_PED_A_PLAYER(tx.npc) &&
        (!tx.wasGuard || std::find(spawnedENTBodyguards.begin(),spawnedENTBodyguards.end(),tx.npc)!=spawnedENTBodyguards.end());
}
bool npcValid(){
    if(!npcIdentity())return false;
    const auto ride=vehicle_ride::resolve(tx.npc);
    if(tx.deadDriver){
        // Dead occupants may lack all living sitting flags. Seat ownership and
        // identity still gate every write; never follow a corpse to another seat.
        int seat=actualSeat(tx.npc,tx.vehicle);
        return (seat==-2||seat==tx.target)&&
            (!ride.rawVehicle||ride.rawVehicle==tx.vehicle||ride.actualSeat==-2);
    }
    if(ride.state==RideState::OnFoot)return true; // Ignore a proven stale raw handle.
    if(ride.state==RideState::Seated)return ride.vehicle==tx.vehicle;
    return !ride.rawVehicle || ride.rawVehicle==tx.vehicle;
}
bool confirmed(Ped p,int seat){
    const auto ride=vehicle_ride::resolve(p);
    return ride.state==RideState::Seated && ride.vehicle==tx.vehicle && ride.seat==seat && occupant(seat)==p;
}
bool exited(){
    if(tx.deadDriver)return npcValid()&&actualSeat(tx.npc,tx.vehicle)==-2&&
        vehicle_teleport_seat_policy::corpseOutside(tx.vehicle,tx.npc);
    return npcValid() && vehicle_ride::resolve(tx.npc).state==RideState::OnFoot &&
        actualSeat(tx.npc,tx.vehicle)==-2;
}
void rideFields(std::ostringstream& out,Ped p,const char* prefix){
    const auto ride=vehicle_ride::resolve(p);
    out<<" "<<prefix<<"raw_vehicle="<<ride.rawVehicle<<" "<<prefix<<"actual_seat="<<ride.actualSeat
       <<" "<<prefix<<"in_any_vehicle="<<ride.inAny<<" "<<prefix<<"sitting_in_any_vehicle="<<ride.sittingAny
       <<" "<<prefix<<"getting_into_vehicle="<<ride.gettingIn<<" "<<prefix<<"sitting_in_vehicle="<<ride.sittingVehicle
       <<" "<<prefix<<"ride_state="<<vehicle_ride::name(ride.state)
       <<" "<<prefix<<"resolved_vehicle="<<ride.vehicle<<" "<<prefix<<"resolved_seat="<<ride.seat;
}
std::string observation(){
    std::ostringstream out;
    bool validCar=carValid();
    out<<" car_valid="<<validCar<<" was_guard="<<tx.wasGuard<<" dead_driver="<<tx.deadDriver<<" force_issued="<<tx.forceIssued
       <<" warp_issued="<<tx.warpIssued<<" block_owned="<<tx.blockOwned<<" tasks_discarded="<<tx.tasksCleared;
    out<<" player_model="<<tx.playerModel<<" npc_model="<<tx.npcModel<<" vehicle_model="<<tx.vehicleModel
       <<" exit_x="<<tx.outside.x<<" exit_y="<<tx.outside.y<<" exit_z="<<tx.outside.z;
    rideFields(out,tx.player,"player_");
    if(tx.npc){
        rideFields(out,tx.npc,"npc_");
        if(ENTITY::DOES_ENTITY_EXIST(tx.npc)){
            Vector3 position=ENTITY::GET_ENTITY_COORDS(tx.npc,TRUE);
            out<<" npc_actual_model="<<ENTITY::GET_ENTITY_MODEL(tx.npc)
               <<" npc_x="<<position.x<<" npc_y="<<position.y<<" npc_z="<<position.z;
        }
        if(npcIdentity()&&!tx.deadDriver)out<<" npc_leave_task="<<TASK::GET_SCRIPT_TASK_STATUS(tx.npc,LeaveTask)
            <<" npc_any_task="<<TASK::GET_SCRIPT_TASK_STATUS(tx.npc,AnyTask)
            <<" npc_block_events="<<PED::GET_PED_CONFIG_FLAG(tx.npc,BlockEvents,TRUE);
    }
    if(validCar){
        out<<" from_occupant="<<occupant(tx.original)<<" to_occupant="<<occupant(tx.target)
           <<" from_free="<<VEHICLE::IS_VEHICLE_SEAT_FREE(tx.vehicle,tx.original,FALSE)
           <<" to_free="<<VEHICLE::IS_VEHICLE_SEAT_FREE(tx.vehicle,tx.target,FALSE)
           <<" from_available="<<freeSeat(tx.original)<<" to_available="<<freeSeat(tx.target);
        if(tx.npc)out<<" npc_transaction_seat="<<actualSeat(tx.npc,tx.vehicle);
        out<<" vehicle_speed="<<ENTITY::GET_ENTITY_SPEED(tx.vehicle);
    }
    return out.str();
}
void event(const char* reason){
    std::ostringstream out;
    out<<"[vehicle-seats] t="<<clockNow()<<" stage="<<static_cast<int>(tx.stage)<<" event="<<reason
       <<" request="<<tx.id<<" player="<<tx.player<<" npc="<<tx.npc<<" vehicle="<<tx.vehicle
       <<" from="<<tx.original<<" to="<<tx.target<<" elapsed_ms="<<(clockNow()-tx.started);
    if(tx.stage==Stage::Rollback)out<<" rollback_elapsed_ms="<<(clockNow()-tx.rollbackAt);
    out<<observation();write_text_to_log_file(out.str());
}
void observe(){
    const auto current=observation();
    if(current!=tx.lastObservation){tx.lastObservation=current;event("state-observed");}
}
void restrictNpc(){
    if(tx.deadDriver)return; // No AI restriction is needed or owned for a corpse.
    if(!PED::GET_PED_CONFIG_FLAG(tx.npc,BlockEvents,TRUE)){
        tx.blockOwned=true;PED::SET_PED_CONFIG_FLAG(tx.npc,BlockEvents,TRUE);event("npc-events-blocked");
    }
}
void releaseNpc(){
    // Release only our flag on the same entity, even if its guard registration
    // was removed or it died. Never clear its new tasks or task a replacement.
    bool same=tx.npc && ENTITY::DOES_ENTITY_EXIST(tx.npc) && ENTITY::IS_ENTITY_A_PED(tx.npc) &&
        ENTITY::GET_ENTITY_MODEL(tx.npc)==tx.npcModel;
    if(tx.blockOwned && same){
        if(PED::GET_PED_CONFIG_FLAG(tx.npc,BlockEvents,TRUE))PED::SET_PED_CONFIG_FLAG(tx.npc,BlockEvents,FALSE);
        tx.blockOwned=false;event("npc-events-released");
    }else if(tx.blockOwned){tx.blockOwned=false;event("npc-events-release-identity-lost");}
}
void cancelOwnedLeave(){
    if(tx.leaveOwned && carValid() && npcValid()){
        int status=TASK::GET_SCRIPT_TASK_STATUS(tx.npc,LeaveTask);
        if(status==0 || status==1 || status==2){
            // Cancel before any insertion. Waiting for this task is never the
            // vacating mechanism, and it must not eject a reseated passenger.
            event("force-leave-cancel-issued");TASK::CLEAR_PED_TASKS_IMMEDIATELY(tx.npc);
            event("cancel-owned-leave-task");
        }
    }
    tx.leaveOwned=false;
}
bool completed(){return carValid() && playerValid() && confirmed(tx.player,tx.target) &&
    (!tx.npc || (tx.deadDriver ? exited() : (npcValid() && confirmed(tx.npc,tx.original))));}
void finish(bool success,const char* result){
    cancelOwnedLeave();releaseNpc();event(result);
    if(!success)event("failed-or-rolled-back");
    tx=Transaction{};
    if(!success)set_status_text(tr("VehicleSeats.Failed","Seat change failed; safe recovery was attempted."));
}
void rollback(const char* reason){
    if(tx.stage==Stage::Idle || tx.stage==Stage::Rollback)return;
    event(reason);cancelOwnedLeave();tx.stage=Stage::Rollback;tx.rollbackAt=clockNow();event("rollback-started");
}
bool finite(Vector3 p){return std::isfinite(p.x)&&std::isfinite(p.y)&&std::isfinite(p.z);}
bool forceExitPoint(Vector3& point){
    Vector3 low{},high{};MISC::GET_MODEL_DIMENSIONS(tx.vehicleModel,&low,&high);
    if(!finite(low)||!finite(high)||low.x>=high.x||low.y>=high.y||low.z>=high.z)return false;
    Vector3 position=ENTITY::GET_ENTITY_COORDS(tx.npc,TRUE);
    if(!finite(position))return false;
    Vector3 local=ENTITY::GET_OFFSET_FROM_ENTITY_GIVEN_WORLD_COORDS(tx.vehicle,position.x,position.y,position.z);
    if(!finite(local))return false;
    bool left=tx.target==-1 || tx.target%2==1;
    point=ENTITY::GET_OFFSET_FROM_ENTITY_IN_WORLD_COORDS(tx.vehicle,left ? low.x-ExitMargin : high.x+ExitMargin,local.y,local.z);
    return finite(point);
}
void forceVacate(){
    if(tx.forceIssued)return;
    tx.forceIssued=true;
    bool validPoint=forceExitPoint(tx.outside);
    if(!carValid()||!playerValid()||!npcValid()||occupant(tx.target)!=tx.npc){
        rollback("identity-or-seat-before-force-exit");return;
    }
    restrictNpc();tx.tasksCleared=true;event("force-clear-issued");
    TASK::CLEAR_PED_TASKS_IMMEDIATELY(tx.npc);event("force-clear-observed");
    if(!carValid()||!playerValid()||!npcValid()){rollback("identity-during-force-exit");return;}
    if(occupant(tx.target) && occupant(tx.target)!=tx.npc){rollback("seat-changed");return;}
    if(exited())return;
    // A corpse cannot perform a leave task. Reuse the bounded coordinate exit
    // below instead; living occupants retain the existing task/cancel sequence.
    if(!tx.deadDriver){
        tx.leaveOwned=true;TASK::TASK_LEAVE_VEHICLE(tx.npc,tx.vehicle,16);event("force-leave-issued");
        cancelOwnedLeave();
    }
    if(!carValid()||!playerValid()||!npcValid()){rollback("identity-during-force-exit");return;}
    if(occupant(tx.target) && occupant(tx.target)!=tx.npc){rollback("seat-changed");return;}
    if(exited())return;
    if(actualSeat(tx.npc,tx.vehicle)!=tx.target && actualSeat(tx.npc,tx.vehicle)!=-2){rollback("npc-moved-externally");return;}
    if(!validPoint){rollback("force-exit-invalid-geometry");return;}
    tx.warpIssued=true;event("force-warp-issued");
    ENTITY::SET_ENTITY_COORDS_NO_OFFSET(tx.npc,tx.outside.x,tx.outside.y,tx.outside.z,FALSE,FALSE,TRUE);
    event("force-warp-observed");
}
void rollbackTick(){
    if(completed()){finish(true,"completed");return;}
    if(!carValid() || !playerValid()){finish(false,"rollback-player-or-vehicle-lost");return;}
    int seat=actualSeat(tx.player,tx.vehicle);
    if(seat==tx.target){
        // Our insertions may already own both swapped seats while sitting
        // flags lag. Keep the original recovery deadline and wait for them.
        if(tx.npcMoveSent && occupant(tx.original)==tx.npc && npcValid())return;
        if(!freeSeat(tx.original)){finish(false,"rollback-original-seat-taken");return;}
        if(!tx.rollbackPlayerSent){
            tx.rollbackPlayerSent=true;event("rollback-player-insert-issued");
            PED::SET_PED_INTO_VEHICLE(tx.player,tx.vehicle,tx.original);
        }
        if(occupant(tx.original)!=tx.player)return;
    }else if(seat!=tx.original){finish(false,"rollback-player-moved-externally");return;}
    // Keep ownership and P11 tolerance until source occupancy AND sitting agree.
    if(!confirmed(tx.player,tx.original))return;
    if(tx.deadDriver){finish(false,"rollback-player-restored-dead-driver");return;}
    if(!tx.npc){finish(false,"rollback-restored");return;}
    if(!npcValid()){finish(false,"rollback-npc-identity-or-vehicle-lost");return;}
    if(confirmed(tx.npc,tx.target)){finish(false,"rollback-restored");return;}
    if(occupant(tx.target)==tx.npc)return; // Await our restore's sitting flags.
    if(actualSeat(tx.npc,tx.vehicle)!=-2){finish(false,"rollback-npc-moved-externally");return;}
    if(vehicle_ride::resolve(tx.npc).state!=RideState::OnFoot)return;
    if(!freeSeat(tx.target)){finish(false,"rollback-target-seat-taken");return;}
    if(!tx.rollbackNpcSent){
        tx.rollbackNpcSent=true;event("rollback-npc-insert-issued");
        PED::SET_PED_INTO_VEHICLE(tx.npc,tx.vehicle,tx.target);
    }
    if(confirmed(tx.npc,tx.target))finish(false,"rollback-restored");
}
void advance(){
    if(advancing || tx.stage==Stage::Idle)return;
    advancing=true;
    for(int step=0;step<4 && tx.stage!=Stage::Idle;++step){
        observe();
        if(completed()){finish(true,"completed");break;}
        if(tx.stage!=Stage::Rollback && (!carValid()||!playerValid()||(tx.npc&&!npcValid())))
            rollback("identity-or-vehicle-changed");
        if(tx.stage!=Stage::Rollback && clockNow()-tx.started>=Limit)rollback("operation-timeout");
        if(tx.stage==Stage::Rollback){
            if(clockNow()-tx.rollbackAt>=Limit){finish(false,"rollback-timeout");break;}
            rollbackTick();break;
        }
        if(tx.stage==Stage::Vacating){
            if(occupant(tx.original)!=tx.player || (occupant(tx.target)&&occupant(tx.target)!=tx.npc)){
                rollback("seat-changed");continue;
            }
            if(!tx.forceIssued && occupant(tx.target)!=tx.npc){rollback("npc-moved-before-vacate");continue;}
            forceVacate();
            if(tx.stage==Stage::Rollback)continue;
            if(!carValid()||!playerValid()||!npcValid()){rollback("identity-after-force-exit");continue;}
            if(occupant(tx.target)&&occupant(tx.target)!=tx.npc){rollback("seat-changed");continue;}
            int npcSeat=actualSeat(tx.npc,tx.vehicle);
            if(npcSeat>=-1 && npcSeat!=tx.target){rollback("npc-moved-externally");continue;}
            if(!exited() || !freeSeat(tx.target))break;
            event("force-vacate-confirmed");tx.stage=Stage::MovingPlayer;tx.sent=false;event("moving-player");
        }
        if(tx.stage==Stage::MovingPlayer){
            if(!carValid()||!playerValid()||(tx.npc&&!npcValid())){rollback("identity-before-player-move");continue;}
            if(occupant(tx.target)!=tx.player){
                if(occupant(tx.original)!=tx.player || !freeSeat(tx.target)){rollback("player-seat-not-free");continue;}
                if(!tx.sent){
                    tx.sent=true;tx.playerMoveSent=true;event("player-insert-issued");PED::SET_PED_INTO_VEHICLE(tx.player,tx.vehicle,tx.target);
                }
                if(occupant(tx.target)!=tx.player)break;
            }
            if(!tx.npc||tx.deadDriver){if(completed())finish(true,"completed");break;}
            // A delayed source release belonging to our player is not a third party.
            if(occupant(tx.original)==tx.player)break;
            if(!freeSeat(tx.original)){rollback("original-seat-taken");continue;}
            tx.stage=Stage::MovingNPC;tx.sent=false;event("moving-npc");
        }
        if(tx.stage==Stage::MovingNPC){
            if(!carValid()||!playerValid()||!npcValid()){rollback("identity-before-npc-move");continue;}
            if(occupant(tx.original)==tx.npc && occupant(tx.target)==tx.player)break;
            if(occupant(tx.target)!=tx.player || !freeSeat(tx.original)){rollback("npc-seat-not-free");continue;}
            if(actualSeat(tx.npc,tx.vehicle)!=-2){rollback("npc-moved-externally");continue;}
            if(vehicle_ride::resolve(tx.npc).state!=RideState::OnFoot)break;
            if(!tx.sent){
                tx.sent=true;tx.npcMoveSent=true;event("npc-insert-issued");PED::SET_PED_INTO_VEHICLE(tx.npc,tx.vehicle,tx.original);
            }
            if(completed())finish(true,"completed");
            break;
        }
    }
    advancing=false;
}
void reject(const char* reason,int targetSeat){
    std::ostringstream out;
    out<<"[vehicle-seats] t="<<clockNow()<<" stage=0 event=request-rejected reason="<<reason
       <<" requested_seat="<<targetSeat<<" active_request="<<tx.id;
    rideFields(out,PLAYER::PLAYER_PED_ID(),"player_");write_text_to_log_file(out.str());
}
}

bool vehicle_seat_change_reserves(Ped p){
    if(vehicle_teleport_gun_reserves(p))return true;
    using namespace vehicle_seats_local;
    return tx.stage!=Stage::Idle && p==tx.npc &&
        (tx.deadDriver?npcIdentity():(identity(p,tx.npcModel)&&!PED::IS_PED_A_PLAYER(p)));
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
    if(vehicle_seat_change_reserves(p))cancel_vehicle_seat_change("participant-dismissed");
}
void request_vehicle_seat_change(int targetSeat){
    using namespace vehicle_seats_local;
    if(vehicle_seat_change_busy()){
        reject("transaction-busy",targetSeat);set_status_text(tr("VehicleSeats.Busy","A seat change is already in progress."));return;
    }
    Ped player=PLAYER::PLAYER_PED_ID();
    const auto ride=vehicle_ride::resolve(player);
    if(!identity(player,ENTITY::DOES_ENTITY_EXIST(player)?ENTITY::GET_ENTITY_MODEL(player):0) || ride.state!=RideState::Seated){
        reject("player-not-confirmed-seated",targetSeat);
        set_status_text(tr("VehicleMenu.PlayerNotInVehicle","Player not in vehicle"));return;
    }
    Vehicle car=ride.vehicle;
    if(!car || ENTITY::IS_ENTITY_DEAD(car,FALSE)){
        reject("invalid-vehicle",targetSeat);set_status_text(tr("VehicleSeats.Invalid","That seat or occupant cannot be exchanged."));return;
    }
    int count=VEHICLE::GET_VEHICLE_MODEL_NUMBER_OF_SEATS(ride.vehicleModel);
    int original=ride.seat;
    if(original==targetSeat){reject("same-seat",targetSeat);return;}
    Ped npc=targetSeat>=-1 && targetSeat<count-1 ? VEHICLE::GET_PED_IN_VEHICLE_SEAT(car,targetSeat,FALSE) : 0;
    Hash npcModel=npc&&ENTITY::DOES_ENTITY_EXIST(npc)?ENTITY::GET_ENTITY_MODEL(npc):0;
    bool deadDriver=targetSeat==-1&&vehicle_teleport_seat_policy::deadIdentity(npc,npcModel);
    const auto npcRide=vehicle_ride::resolve(npc);
    if(targetSeat<-1 || targetSeat>=count-1 ||
        (npc && (!ENTITY::DOES_ENTITY_EXIST(npc)||!ENTITY::IS_ENTITY_A_PED(npc)||PED::IS_PED_A_PLAYER(npc)||
         (deadDriver ? actualSeat(npc,car)!=targetSeat :
          (PED::IS_PED_DEAD_OR_DYING(npc,TRUE)||npcRide.state!=RideState::Seated||npcRide.vehicle!=car||npcRide.seat!=targetSeat)))) ||
        (!npc && !VEHICLE::IS_VEHICLE_SEAT_FREE(car,targetSeat,TRUE))){
        reject("invalid-seat-or-occupant",targetSeat);
        set_status_text(tr("VehicleSeats.Invalid","That seat or occupant cannot be exchanged."));return;
    }
    if(chauffeur_conflicts_with_bodyguard_drive(npc,car)){
        reject("chauffeur-conflict",targetSeat);set_status_text(tr("BodyguardDrive.ChauffeurBusy","End the current chauffeur service first."));return;
    }
    tx=Transaction{};tx.id=++serial;tx.player=player;tx.npc=npc;tx.vehicle=car;tx.deadDriver=deadDriver;
    tx.playerModel=ENTITY::GET_ENTITY_MODEL(player);tx.vehicleModel=ride.vehicleModel;
    if(npc){tx.npcModel=npcModel;tx.wasGuard=std::find(spawnedENTBodyguards.begin(),spawnedENTBodyguards.end(),npc)!=spawnedENTBodyguards.end();}
    tx.original=original;tx.target=targetSeat;tx.started=clockNow();tx.stage=npc ? Stage::Vacating : Stage::MovingPlayer;
    if((targetSeat==-1 || original==-1) && bodyguard_drive_owns_vehicle(car))cancel_bodyguard_drive("seat-driver-handoff");
    else if(npc)bodyguard_drive_release_seat_passenger(npc);
    event("requested");advance();
}
void cycle_vehicle_seat(){
    using namespace vehicle_seats_local;
    if(vehicle_seat_change_busy()){request_vehicle_seat_change(-2);return;}
    Ped player=PLAYER::PLAYER_PED_ID();const auto ride=vehicle_ride::resolve(player);
    if(ride.state!=RideState::Seated){request_vehicle_seat_change(-2);return;}
    int count=VEHICLE::GET_VEHICLE_MODEL_NUMBER_OF_SEATS(ride.vehicleModel);
    int target=ride.seat+1;if(target>=count-1)target=-1;
    request_vehicle_seat_change(target);
}
bool vehicle_seat_change_busy(){
    return vehicle_seats_local::tx.stage!=vehicle_seats_local::Stage::Idle || vehicle_teleport_gun_busy();
}
bool vehicle_seat_identity(Ped p,Hash model){return vehicle_seats_local::identity(p,model);}
int vehicle_seat_occupant_index(Ped p,Vehicle vehicle){return vehicle_seats_local::actualSeat(p,vehicle);}
