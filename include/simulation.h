#ifndef SIMULATION_H
#define SIMULATION_H

#include "types.h"

// Initialiser la carte et l'état du parking
void InitSimulation(Parking* parking, int mode);

// Mettre à jour toute la logique de simulation (mouvement, états, spawn)
void UpdateSimulation(Parking* parking, float dt);

// Aide pour faire apparaître un véhicule
void SpawnVehicle(Parking* parking);

// Nettoyage
void CloseSimulation(Parking* parking);

#endif // SIMULATION_H
