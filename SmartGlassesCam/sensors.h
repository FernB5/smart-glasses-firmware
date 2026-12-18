#pragma once

#include <Arduino.h>

// latest state, also reported by the /tof endpoint
extern bool tof_ok;
extern int16_t last_distance_mm;
extern bool obstacle_now;

void init_tof_and_haptics();
void update_tof_and_haptics();
