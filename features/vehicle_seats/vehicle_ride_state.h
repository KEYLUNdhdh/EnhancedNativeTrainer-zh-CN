#pragma once
#include "vehicle_seats.h"
#include "../../inc/natives.h"

// Read-only membership evidence shared by seat exchange and the teleport gun.
namespace vehicle_ride {
enum class State { OnFoot, Seated, Unsettled };
struct Context {
    State state=State::Unsettled;
    Vehicle rawVehicle=0,vehicle=0;
    Hash vehicleModel=0;
    int actualSeat=-2,seat=-2;
    bool inAny=false,sittingAny=false,gettingIn=false,sittingVehicle=false;
};
inline Context resolve(Ped p){
    Context result;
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
        result.state=State::Seated;result.vehicle=result.rawVehicle;result.seat=result.actualSeat;
        result.vehicleModel=ENTITY::GET_ENTITY_MODEL(result.vehicle);
    } else if(!result.gettingIn && !result.inAny && !result.sittingAny && !result.sittingVehicle && result.actualSeat==-2) {
        result.state=State::OnFoot;
    }
    return result;
}
inline const char* name(State state){
    return state==State::OnFoot ? "on-foot" : (state==State::Seated ? "seated" : "transition-or-inconsistent");
}
}
