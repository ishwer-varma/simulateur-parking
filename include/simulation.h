#ifndef SIMULATION_H
#define SIMULATION_H

#include "types.h"

// Initialize parking lot map and state
void InitSimulation(Parking* parking, int mode);

// Update entire simulation logic (movement, states, spawning)
void UpdateSimulation(Parking* parking, float dt);

// Helper to spawn a vehicle
void SpawnVehicle(Parking* parking);

// Cleanup
void CloseSimulation(Parking* parking);

#endif // SIMULATION_H
