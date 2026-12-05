#pragma once
#include "../../inc/types.h"
void request_vehicle_seat_change(int targetSeat);
void cycle_vehicle_seat();
void maintain_vehicle_seat_change();
void cancel_vehicle_seat_change(const char* reason);
void vehicle_seat_change_before_dismiss(Ped ped);
bool vehicle_seat_change_reserves(Ped ped);
bool vehicle_seat_change_in_vehicle(Vehicle vehicle);
bool vehicle_seat_change_keeps_passenger(Ped player, Vehicle vehicle);
bool vehicle_seat_change_busy();
bool vehicle_seat_identity(Ped ped, Hash model);
int vehicle_seat_occupant_index(Ped ped, Vehicle vehicle);
