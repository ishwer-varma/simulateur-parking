#ifndef TYPES_H
#define TYPES_H

#include <raylib.h>
#include <stdbool.h>

// Dimensions
#define SCREEN_WIDTH 1200
#define SCREEN_HEIGHT 800
#define SPOT_WIDTH 60
#define SPOT_HEIGHT 100
#define BARRIER_TIME 2.0f

// Utilisation de Vector2 et Color de Raylib

typedef enum {
    DIR_NORTH,
    DIR_SOUTH,
    DIR_EAST,
    DIR_WEST
} Direction;

typedef enum {
    VEHICLE_CAR,
    VEHICLE_TRUCK,
    VEHICLE_MOTORCYCLE
} VehicleType;

typedef enum {
    STATE_SPAWNING,
    STATE_DRIVING_TO_GATE,
    STATE_WAITING_GATE,
    STATE_WAITING_OPEN,
    STATE_FINDING_SPOT,
    STATE_PARKING,
    STATE_PARKED,
    STATE_UNPARKING,
    STATE_DRIVING_TO_EXIT,
    STATE_PAYING,
    STATE_EXITING,
    STATE_GONE
} VehicleState;

typedef struct Vehicle {
    int id;
    Vector2 position;
    Vector2 target;     // Prochaine cible intermédiaire
    int targetSpotId;   // ID de la place assignée (-1 si aucune)
    
    float speed;
    Direction dir;
    VehicleType type;
    Color color;
    
    VehicleState state;
    float stateTimer;   // Timer générique pour les états (attente, temps de stationnement, etc.)
    float parkDuration; // Durée de stationnement souhaitée
    float totalDuration; // Durée totale de stationnement pour la tarification
    float blockedTimer; // Temps passé bloqué/coincé
    float accidentTimer; // Timer pour feedback visuel d'accident
    bool forceExit;     // Si vrai, ignore les collisions pour sortir
    
    struct Vehicle* next;
} Vehicle;

typedef struct Spot {
    int id;
    Vector2 position;
    bool occupied;
    int vehicleId; // ID de la voiture occupant le spot, -1 si vide
    Color debugColor; // Pour le debug (vert libre, rouge occupé)
} Spot;

typedef struct Barrier {
    Vector2 position;
    bool isOpen;
    float toggleTimer; // timer pour l'ouverture/fermeture
} Barrier;

typedef struct Parking {
    int width, height;
    
    // places de parking
    Spot* spots;
    int spotCount;
    
    // Barrières
    Barrier entryBarrier;
    Barrier exitBarrier;
    
    // Statistiques
    int carsParkedToday;
    float revenue;
    
    // Liste des véhicules
    Vehicle* vehicles;


    int mode; // 0=CHAOS, 1=SAFE
    float spawnRate;
    float safeDistMult;
} Parking;

typedef enum {
    SCREEN_MENU,
    SCREEN_GAME
} GameScreen;

typedef enum {
    MODE_CHAOS,
    MODE_SAFE
} SimMode;

#endif // TYPES_H
