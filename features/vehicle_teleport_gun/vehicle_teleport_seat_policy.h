#pragma once
#include "../../inc/types.h"

namespace vehicle_teleport_seat_policy {
using PassengerCandidate=bool(*)(Ped,Vehicle,int);
using GuardLookup=bool(*)(Ped);
struct Choice {int seat=-2;Ped passenger=0;const char* reason="no-safe-seat";Ped corpse=0;Hash corpseModel=0;};
Choice choose(Vehicle target,PassengerCandidate candidate,GuardLookup guard,bool includeDriver=true);
bool deadIdentity(Ped ped,Hash model);
bool corpseOutside(Vehicle target,Ped corpse);
}
