#pragma once
#include "../../inc/types.h"
#include "../ui_support/menu_functions.h"

// Owned by the bodyguard feature. No chauffeur handles or cleanup are borrowed.
MenuItem<int>* make_bodyguard_drive_menu_item();
void maintain_bodyguard_drive();
void cancel_bodyguard_drive(const char* reason);
void bodyguard_drive_before_dismiss(Ped ped);
void bodyguard_drive_release_seat_passenger(Ped ped);
bool bodyguard_drive_owns_vehicle(Vehicle vehicle);
bool bodyguard_drive_controls(Ped ped);
bool bodyguard_drive_conflicts(Ped driver, Vehicle vehicle);
