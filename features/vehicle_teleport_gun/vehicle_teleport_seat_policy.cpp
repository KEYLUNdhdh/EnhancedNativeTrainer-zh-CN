#include "vehicle_teleport_seat_policy.h"
#include "vehicle_teleport_geometry.h"
#include "../../inc/natives.h"

namespace vehicle_teleport_seat_policy {
namespace {
bool empty(Vehicle target,int seat){return !VEHICLE::GET_PED_IN_VEHICLE_SEAT(target,seat,FALSE)&&VEHICLE::IS_VEHICLE_SEAT_FREE(target,seat,TRUE);}
}
bool deadIdentity(Ped ped,Hash model){
    return ped&&ENTITY::DOES_ENTITY_EXIST(ped)&&ENTITY::IS_ENTITY_A_PED(ped)&&!PED::IS_PED_A_PLAYER(ped)&&
        ENTITY::GET_ENTITY_MODEL(ped)==model&&ENTITY::IS_ENTITY_DEAD(ped,FALSE);
}
bool corpseOutside(Vehicle target,Ped corpse){
    namespace geo=vehicle_teleport_geometry;
    Vector3 lo{},hi{},position=ENTITY::GET_ENTITY_COORDS(corpse,TRUE);
    MISC::GET_MODEL_DIMENSIONS(ENTITY::GET_ENTITY_MODEL(target),&lo,&hi);
    geo::Bounds box{{lo.x,lo.y,lo.z},{hi.x,hi.y,hi.z}};
    if(!geo::valid(box)||!geo::finite({position.x,position.y,position.z}))return false;
    Vector3 local=ENTITY::GET_OFFSET_FROM_ENTITY_GIVEN_WORLD_COORDS(target,position.x,position.y,position.z);
    if(!geo::finite({local.x,local.y,local.z}))return false;
    constexpr float clearance=0.1f;
    return local.x<lo.x-clearance||local.x>hi.x+clearance||local.y<lo.y-clearance||local.y>hi.y+clearance||local.z<lo.z-clearance||local.z>hi.z+clearance;
}
Choice choose(Vehicle target,PassengerCandidate candidate,GuardLookup guard,bool includeDriver){
    int count=VEHICLE::GET_VEHICLE_MODEL_NUMBER_OF_SEATS(ENTITY::GET_ENTITY_MODEL(target));
    if(count<=0)return {};
    if(includeDriver&&empty(target,-1))return {-1,0,"driver-free"};
    Ped driver=VEHICLE::GET_PED_IN_VEHICLE_SEAT(target,-1,FALSE);
    if(includeDriver&&driver&&ENTITY::DOES_ENTITY_EXIST(driver)){
        Hash model=ENTITY::GET_ENTITY_MODEL(driver);
        if(deadIdentity(driver,model))return {-1,0,"driver-dead",driver,model};
    }
    for(int seat=0;seat<count-1;++seat)if(empty(target,seat))return {seat,0,"passenger-free"};
    bool full=true;
    for(int seat=-1;seat<count-1;++seat)if(!VEHICLE::GET_PED_IN_VEHICLE_SEAT(target,seat,FALSE))full=false;
    if(full)for(int group=0;group<2;++group)for(int seat=0;seat<count-1;++seat){
        Ped ped=VEHICLE::GET_PED_IN_VEHICLE_SEAT(target,seat,FALSE);
        if(candidate(ped,target,seat)&&guard(ped)==(group==1))return {seat,ped,group ? "bodyguard-passenger" : "ordinary-passenger"};
    }
    return {};
}
}
