#include "simulation.h"
#include <stdlib.h>
#include <math.h>
#include <stdio.h>

#define SPAWN_RATE 4.0f // Seconds between cars
#define CAR_SPEED 150.0f
#define PARKING_DURATION 5.0f

Vector2 ENTRY_START = { -50, 400 };
Vector2 ENTRY_GATE = { 100, 400 };
Vector2 EXIT_GATE = { 1100, 400 };
Vector2 EXIT_END = { 1300, 400 };

static int carIdCounter = 0;

float SimVector2Distance(Vector2 v1, Vector2 v2) {
    float dx = v1.x - v2.x;
    float dy = v1.y - v2.y;
    return sqrtf(dx*dx + dy*dy);
}

Vector2 SimVector2MoveTowards(Vector2 current, Vector2 target, float maxDistance) {
    float dist = SimVector2Distance(current, target);
    if (dist <= maxDistance) return target;
    float dx = target.x - current.x;
    float dy = target.y - current.y;
    return (Vector2){ current.x + (dx/dist)*maxDistance, current.y + (dy/dist)*maxDistance };
}

Vector2 SimVector2ManhattanMove(Vector2 current, Vector2 target, float maxDist, bool xFirst) {
    if (xFirst) {
        // Try to close X distance first
        float xDiff = target.x - current.x;
        if (fabs(xDiff) > 1.0f) {
            // Move X
            float move = (xDiff > 0) ? maxDist : -maxDist;
            if (fabs(move) > fabs(xDiff)) move = xDiff;
            return (Vector2){ current.x + move, current.y };
        } else {
            // Move Y
            float yDiff = target.y - current.y;
             if (fabs(yDiff) > 1.0f) {
                float move = (yDiff > 0) ? maxDist : -maxDist;
                if (fabs(move) > fabs(yDiff)) move = yDiff;
                return (Vector2){ current.x, current.y + move };
             }
        }
    } else {
        // Try to close Y distance first
        float yDiff = target.y - current.y;
        if (fabs(yDiff) > 1.0f) {
            // Move Y
            float move = (yDiff > 0) ? maxDist : -maxDist;
            if (fabs(move) > fabs(yDiff)) move = yDiff;
            return (Vector2){ current.x, current.y + move };
        } else {
            // Move X
            float xDiff = target.x - current.x;
            if (fabs(xDiff) > 1.0f) {
                float move = (xDiff > 0) ? maxDist : -maxDist;
                if (fabs(move) > fabs(xDiff)) move = xDiff;
                return (Vector2){ current.x + move, current.y };
            }
        }
    }
    return target; // Arrived
}

// Check if any car is too close in front (directional)
bool IsBlocked(Parking* p, Vehicle* v, float safeDist, Vector2 moveDir) {
    if (v->forceExit) return false; // Force exit mode: Ghost through traffic
    
    Vehicle* other = p->vehicles;
    float dirLen = sqrtf(moveDir.x*moveDir.x + moveDir.y*moveDir.y);
    if (dirLen == 0) return false; // Not trying to move
    
    // Normalize moveDir
    float nx = moveDir.x / dirLen;
    float ny = moveDir.y / dirLen;

    while (other) {
        if (other != v && other->state != STATE_PARKED) {
             float dx = other->position.x - v->position.x;
             float dy = other->position.y - v->position.y;
             float dist = sqrtf(dx*dx + dy*dy);
             
             if (dist < safeDist && dist > 0) {
                 // Dot product: Forward distance
                 float dot = dx*nx + dy*ny;
                 
                 // Lateral product: Perpendicular distance (cross product 2D)
                 // Perp vector {-ny, nx}
                 float lateral = fabsf(dx*(-ny) + dy*nx);
                 
                 // Check if in front AND within lane width (approx 30px)
                 if (dot > 0 && lateral < 30.0f) {
                     return true;
                 }
             }
        }
        other = other->next;
    }
    return false;
}

void InitSimulation(Parking* p, int mode) {
    p->mode = mode;
    if (mode == 0) { // CHAOS
        p->spawnRate = 1.0f; 
        p->safeDistMult = 0.5f; // Heavy overlap allowed
    } else { // SAFE
        p->spawnRate = 6.0f; 
        p->safeDistMult = 1.5f; 
    }
    p->width = SCREEN_WIDTH;
    p->height = SCREEN_HEIGHT;
    p->vehicles = NULL;
    p->carsParkedToday = 0;
    p->revenue = 0;
    
    p->entryBarrier = (Barrier){ ENTRY_GATE, false, 0 };
    p->exitBarrier = (Barrier){ EXIT_GATE, false, 0 };
    
    // Create Spots
    // Layout: 2 rows of spots in the middle
    p->spotCount = 20;
    p->spots = (Spot*)malloc(sizeof(Spot) * p->spotCount);
    
    int cols = 10;
    for (int i = 0; i < p->spotCount; i++) {
        p->spots[i].id = i;
        p->spots[i].occupied = false;
        p->spots[i].vehicleId = -1;
        
        // Arrange in two rows
        // Row 1: y=200, Row 2: y=600
        // X distributed
        int row = i / cols;
        int col = i % cols;
        
        float x = 200 + col * 80;
        float y = (row == 0) ? 200 : 550;
        
        p->spots[i].position = (Vector2){ x, y };
        p->spots[i].debugColor = GREEN;
    }
}

void SpawnVehicle(Parking* p) {
    Vehicle* v = (Vehicle*)malloc(sizeof(Vehicle));
    v->id = ++carIdCounter;
    v->position = ENTRY_START;
    v->target = ENTRY_GATE;
    v->speed = CAR_SPEED;
    v->dir = DIR_EAST;
    
    // Randomize
    v->type = (rand() % 5 == 0) ? VEHICLE_TRUCK : VEHICLE_CAR; // 20% trucks
    v->color = (Color){ rand()%200+55, rand()%200+55, rand()%200+55, 255 };
    v->parkDuration = PARKING_DURATION + (rand() % 5);
    
    v->state = STATE_DRIVING_TO_GATE;
    v->stateTimer = 0;
    v->blockedTimer = 0;
    v->forceExit = false;
    v->targetSpotId = -1;
    
    // Add to head
    v->next = p->vehicles;
    p->vehicles = v;
}

int FindFreeSpot(Parking* p, Vector2 fromPos) {
    int bestSpot = -1;
    float minDist = 999999.0f;
    
    for (int i = 0; i < p->spotCount; i++) {
        if (!p->spots[i].occupied && p->spots[i].vehicleId == -1) {
            // Manhattan Distance estimate
            float dist = fabsf(p->spots[i].position.x - fromPos.x) + fabsf(p->spots[i].position.y - fromPos.y);
            if (dist < minDist) {
                minDist = dist;
                bestSpot = i;
            }
        }
    }
    return bestSpot;
}

void UpdateSimulation(Parking* p, float dt) {
    // Spawning Logic
    static float spawnTimer = 0;
    spawnTimer += dt;
    // Don't spawn if entry is crowded (simple check: if last car is close to start)
    bool entryClear = true;
    if (p->vehicles && SimVector2Distance(p->vehicles->position, ENTRY_START) < 100) entryClear = false;
    
    if (spawnTimer > p->spawnRate && entryClear) {
        SpawnVehicle(p);
        spawnTimer = 0;
    }
    
    // Update Barriers
    if (p->entryBarrier.isOpen) {
        p->entryBarrier.toggleTimer -= dt;
        if (p->entryBarrier.toggleTimer <= 0) p->entryBarrier.isOpen = false;
    }
    if (p->exitBarrier.isOpen) {
        p->exitBarrier.toggleTimer -= dt;
        if (p->exitBarrier.toggleTimer <= 0) p->exitBarrier.isOpen = false;
    }

    Vehicle* v = p->vehicles;
    Vehicle* prev = NULL;
    
    while (v) {
        // State Machine
        bool move = true;
        
        switch (v->state) {
            case STATE_DRIVING_TO_GATE:
                // Stop earlier (40px) to avoid clipping barrier
                if (SimVector2Distance(v->position, ENTRY_GATE) < 40) {
                    v->state = STATE_WAITING_GATE;
                    v->stateTimer = 1.0f; // Taking ticket time
                    move = false;
                }
                break;
                
            case STATE_WAITING_GATE:
                move = false;
                v->stateTimer -= dt;
                if (v->stateTimer <= 0) {
                    // Open barrier if closed or refresh timer
                    p->entryBarrier.isOpen = true;
                    p->entryBarrier.toggleTimer = BARRIER_TIME;
                    
                    // Find spot
                    int spotIdx = FindFreeSpot(p, v->position);
                    if (spotIdx != -1) {
                        v->targetSpotId = spotIdx;
                        p->spots[spotIdx].vehicleId = v->id; // Reserve it
                        p->spots[spotIdx].debugColor = RED; // Show reserved
                        
                        // Center the target in the spot
                        v->target = (Vector2){ p->spots[spotIdx].position.x + SPOT_WIDTH/2, p->spots[spotIdx].position.y + SPOT_HEIGHT/2 };
                        
                        v->state = STATE_WAITING_OPEN;
                        v->stateTimer = 0.5f; // Wait for barrier animation
                    } else {
                        // Wait if no spot
                        v->state = STATE_WAITING_GATE; 
                        v->stateTimer = 1.0f; 
                    }
                }
                break;
                
            case STATE_WAITING_OPEN:
                v->stateTimer -= dt;
                move = false;
                if (v->stateTimer <= 0) {
                     // Check if we are entering or exiting?
                     // If target is EXIT_END, we are exiting.
                     // But wait, in entry logic, target was set to Spot Position.
                     // In exit logic, target is set to EXIT_END.
                     
                     if (v->target.x > 1200) { // Hacky check for Exit
                         v->state = STATE_EXITING;
                     } else {
                         v->state = STATE_FINDING_SPOT;
                     }
                }
                break;
                
            case STATE_FINDING_SPOT:
                // Move towards assigned spot
                if (SimVector2Distance(v->position, v->target) < 5) {
                    v->state = STATE_PARKING;
                    v->stateTimer = 1.0f; // Maneuver time
                }
                break;
                
            case STATE_PARKING:
                move = false; 
                // Visual wiggle could go here
                v->stateTimer -= dt;
                if (v->stateTimer <= 0) {
                    v->state = STATE_PARKED;
                    p->spots[v->targetSpotId].occupied = true;
                    p->carsParkedToday++;
                }
                break;
                
            case STATE_PARKED:
                move = false;
                v->parkDuration -= dt;
                if (v->parkDuration <= 0) {
                    // Time to leave
                     p->spots[v->targetSpotId].occupied = false;
                     p->spots[v->targetSpotId].vehicleId = -1;
                     p->spots[v->targetSpotId].debugColor = GREEN;
                     
                     v->targetSpotId = -1;
                     v->target = EXIT_GATE;
                     v->state = STATE_DRIVING_TO_EXIT;
                }
                break;
            
             case STATE_DRIVING_TO_EXIT:
                // Stop earlier (40px)
                if (SimVector2Distance(v->position, EXIT_GATE) < 40) {
                    v->state = STATE_PAYING;
                    v->stateTimer = 1.5f; // Paying time
                }
                break;
                
            case STATE_PAYING:
                move = false;
                v->stateTimer -= dt;
                if (v->stateTimer <= 0) {
                    p->revenue += 5.50f; // Fixed price
                    p->exitBarrier.isOpen = true;
                    p->exitBarrier.toggleTimer = BARRIER_TIME;
                    
                    v->target = EXIT_END;
                    v->target = EXIT_END;
                    v->state = STATE_WAITING_OPEN; 
                    v->stateTimer = 0.5f;
                }
                break;
                
            case STATE_EXITING:
                if (SimVector2Distance(v->position, EXIT_END) < 10) {
                    v->state = STATE_GONE;
                }
                break;
                
            case STATE_GONE:
                move = false;
                break;
                
            default: break;
        }
        
        // Movement & Collision
        if (move) {
            Vector2 expectedPos = v->position;
            Vector2 moveVec = {0,0};

            // Calculate wanted move
            if (v->state == STATE_FINDING_SPOT) {
                expectedPos = SimVector2ManhattanMove(v->position, v->target, v->speed * dt, true);
            } 
            else if (v->state == STATE_DRIVING_TO_EXIT) {
                expectedPos = SimVector2ManhattanMove(v->position, v->target, v->speed * dt, false);
            }
            else {
                expectedPos = SimVector2MoveTowards(v->position, v->target, v->speed * dt);
            }
            
            moveVec.x = expectedPos.x - v->position.x;
            moveVec.y = expectedPos.y - v->position.y;

            // Collision Check
            float safeDist = ((v->type == VEHICLE_TRUCK) ? 70.0f : 50.0f) * p->safeDistMult;
             if (!IsBlocked(p, v, safeDist, moveVec)) {
                 v->position = expectedPos;
                 v->blockedTimer = 0; // Not blocked
            } else {
                 // Blocked Logic (Universal Fail-Safe)
                 v->blockedTimer += dt;
                 // Timeout: 3 seconds + stagger 1s intervals based on ID
                 float timeout = 3.0f + (v->id % 10) * 1.0f; 
                 
                 if (v->blockedTimer > timeout) {
                         // Give up and leave (Force Mode)
                         if (v->targetSpotId != -1) {
                             p->spots[v->targetSpotId].occupied = false;
                             p->spots[v->targetSpotId].vehicleId = -1;
                             p->spots[v->targetSpotId].debugColor = GREEN;
                             v->targetSpotId = -1;
                         }
                         v->state = STATE_DRIVING_TO_EXIT;
                         v->target = EXIT_GATE;
                         v->blockedTimer = 0;
                         v->forceExit = true; // Enable ghost mode
                     }

            }
        }
        
        Vector2 delta = {0,0};
        

        if (move) {
             Vector2 nextPos = v->position;
             if (v->state == STATE_FINDING_SPOT) nextPos = SimVector2ManhattanMove(v->position, v->target, 10.0f, true);
             else if (v->state == STATE_DRIVING_TO_EXIT) nextPos = SimVector2ManhattanMove(v->position, v->target, 10.0f, false);
             else nextPos = SimVector2MoveTowards(v->position, v->target, 10.0f);
             
             delta.x = nextPos.x - v->position.x;
             delta.y = nextPos.y - v->position.y;
             
             if (fabs(delta.x) > 0.1f || fabs(delta.y) > 0.1f) {
                if (fabs(delta.x) > fabs(delta.y)) {
                    v->dir = (delta.x > 0) ? DIR_EAST : DIR_WEST;
                } else {
                     v->dir = (delta.y > 0) ? DIR_SOUTH : DIR_NORTH;
                }
             }
        }

        if (v->state == STATE_GONE) {
            Vehicle* toDelete = v;
            if (prev) {
                prev->next = v->next;
                v = v->next;
            } else {
                p->vehicles = v->next;
                v = p->vehicles;
            }
            free(toDelete);
        } else {
            prev = v;
            v = v->next;
        }
    }
}

void CloseSimulation(Parking* p) {
    if (p->spots) free(p->spots);
    Vehicle* v = p->vehicles;
    while (v) {
        Vehicle* next = v->next;
        free(v);
        v = next;
    }
}
