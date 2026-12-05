#pragma once
#include "../../inc/types.h"

extern bool featureVehicleTeleportGun;
void set_vehicle_teleport_gun(bool enabled);
void set_vehicle_gravity_gun(bool enabled);
void normalize_vehicle_gun_settings();
void update_vehicle_teleport_gun();
bool vehicle_teleport_gun_suppresses_fire();
void suppress_vehicle_teleport_gun_fire();
void cancel_vehicle_teleport_gun(const char* reason);
bool vehicle_teleport_gun_busy();
bool vehicle_teleport_gun_reserves(Ped ped);
bool vehicle_teleport_gun_in_vehicle(Vehicle vehicle);
bool vehicle_teleport_gun_keeps_passenger(Ped player, Vehicle vehicle);
// Implemented at the upstream gravity state owner; also used by reset.
void clear_vehicle_gravity_gun_target();
