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

// Using Raylib's Vector2, Color

typedef enum {
    DIR_NORTH,
    DIR_SOUTH,
    DIR_EAST,
    DIR_WEST
} Direction;

typedef enum {
    VEHICLE_CAR,
    VEHICLE_TRUCK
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
    Vector2 target;     // Next intermediate target
    int targetSpotId;   // ID of the assigned spot (-1 if none)
    
    float speed;
    Direction dir;
    VehicleType type;
    Color color;
    
    VehicleState state;
    float stateTimer;   // Generic timer for states (waiting, parking time, etc.)
    float parkDuration; // How long it wants to stay
    float blockedTimer; // Time spent blocked/stuck
    bool forceExit;     // If true, ignore collision to exit
    
    struct Vehicle* next;
} Vehicle;

typedef struct Spot {
    int id;
    Vector2 position;
    bool occupied;
    int vehicleId; // ID of the car occupying it, -1 if free
    // Visual debug
    Color debugColor;
} Spot;

typedef struct Barrier {
    Vector2 position;
    bool isOpen;
    float toggleTimer;
} Barrier;

typedef struct Parking {
    int width, height;
    
    // Spots
    Spot* spots;
    int spotCount;
    
    // Logic elements
    Barrier entryBarrier;
    Barrier exitBarrier;
    
    // Stats
    int carsParkedToday;
    float revenue;
    
    // Linked list of vehicles
    // Linked list of vehicles
    Vehicle* vehicles;

    // Mode Config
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
