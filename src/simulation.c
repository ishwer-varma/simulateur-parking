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

float SimVector2Distance(Vector2 v1, Vector2 v2) { // fonction qui calcule la distance entre deux points
    float dx = v1.x - v2.x;
    float dy = v1.y - v2.y;
    return sqrtf(dx*dx + dy*dy);
}

Vector2 SimVector2MoveTowards(Vector2 current, Vector2 target, float maxDistance) { // fonction qui calcule le vecteur de direction entre deux points
    float dist = SimVector2Distance(current, target);
    if (dist <= maxDistance) return target;
    float dx = target.x - current.x;
    float dy = target.y - current.y;
    return (Vector2){ current.x + (dx/dist)*maxDistance, current.y + (dy/dist)*maxDistance };
}

Vector2 SimVector2ManhattanMove(Vector2 current, Vector2 target, float maxDist, bool xFirst) { // fonction qui calcule le vecteur de direction entre deux points    
    if (xFirst) {
        // on essaie de fermer d'abord la distance en X
        float xDiff = target.x - current.x;
        if (fabs(xDiff) > 1.0f) {
            // on se deplace en X
            float move = (xDiff > 0) ? maxDist : -maxDist;
            if (fabs(move) > fabs(xDiff)) move = xDiff;
            return (Vector2){ current.x + move, current.y };
        } else {
            // on essaie de fermer la distance en Y
            float yDiff = target.y - current.y;
             if (fabs(yDiff) > 1.0f) {
                float move = (yDiff > 0) ? maxDist : -maxDist;
                if (fabs(move) > fabs(yDiff)) move = yDiff;
                return (Vector2){ current.x, current.y + move };
             }
        }
    } else {
        // on essaie de fermer d'abord la distance en Y
        float yDiff = target.y - current.y;
        if (fabs(yDiff) > 1.0f) {
            // on se deplace en Y
            float move = (yDiff > 0) ? maxDist : -maxDist;
            if (fabs(move) > fabs(yDiff)) move = yDiff;
            return (Vector2){ current.x, current.y + move };
        } else {
            //  on essaie de fermer la distance en X
            float xDiff = target.x - current.x;
            if (fabs(xDiff) > 1.0f) {
                float move = (xDiff > 0) ? maxDist : -maxDist;
                if (fabs(move) > fabs(xDiff)) move = xDiff;
                return (Vector2){ current.x + move, current.y };
            }
        }
    }
    return target; // on est arrive
}

// fonction qui verifie si un vehicule est bloque
bool IsBlocked(Parking* p, Vehicle* v, float safeDist, Vector2 moveDir) {
    if (v->forceExit) return false; // si le vehicule force l'exit, il peut passer
    
    Vehicle* other = p->vehicles;
    float dirLen = sqrtf(moveDir.x*moveDir.x + moveDir.y*moveDir.y);
    if (dirLen == 0) return false; // si le vehicule ne se deplace pas, il n'est pas bloque
    
    // on normalise le vecteur de direction
    float nx = moveDir.x / dirLen;
    float ny = moveDir.y / dirLen;

    while (other) {
        if (other != v && other->state != STATE_PARKED) {
             float dx = other->position.x - v->position.x;
             float dy = other->position.y - v->position.y;
             float dist = sqrtf(dx*dx + dy*dy);
             
             if (dist < safeDist && dist > 0) {
                 // on calcule la distance en X
                 float dot = dx*nx + dy*ny;
                 
                 // on calcule la distance laterale
                 float lateral = fabsf(dx*(-ny) + dy*nx);
                 
                 // si le vehicule est en face et dans la meme voie, il est bloque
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
        p->safeDistMult = 0.5f; // sert a multiplier la distance de securite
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
    
    // Creation des spots pour le parking
    p->spotCount = 20;
    p->spots = (Spot*)malloc(sizeof(Spot) * p->spotCount);
    
    int cols = 10;
    for (int i = 0; i < p->spotCount; i++) {
        p->spots[i].id = i;
        p->spots[i].occupied = false;
        p->spots[i].vehicleId = -1;
        
        // Organisation des spots en 2 lignes, 10 colonnes avec un espace de 80 pixels entre les spots
        int row = i / cols;
        int col = i % cols;
        
        float x = 200 + col * 80;
        float y = (row == 0) ? 150 : 550; //pour monter la ligne du haut il faut diminuer y, donc 150 pour la ligne du haut et 550 pour la ligne du bas
        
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
    
    
    v->type = (rand() % 5 == 0) ? VEHICLE_TRUCK : VEHICLE_CAR; // 20% camions
    v->color = (Color){ rand()%200+55, rand()%200+55, rand()%200+55, 255 };
    v->parkDuration = PARKING_DURATION + (rand() % 5);
    
    v->state = STATE_DRIVING_TO_GATE;
    v->stateTimer = 0;
    v->blockedTimer = 0;
    v->forceExit = false;
    v->targetSpotId = -1;
    
    // Ajout au debut de la liste
    v->next = p->vehicles;
    p->vehicles = v;
}

// Fonction qui trouve le spot le plus proche
// on utilise la distance de Manhattan pour trouver le spot le plus proche
int FindFreeSpot(Parking* p, Vector2 fromPos) {
    int bestSpot = -1;
    float minDist = 999999.0f; // distance minimum entre le vehicule et le spot
    
    for (int i = 0; i < p->spotCount; i++) {
        if (!p->spots[i].occupied && p->spots[i].vehicleId == -1) {
            // distance entre le vehicule et le spot
            float dist = fabsf(p->spots[i].position.x - fromPos.x) + fabsf(p->spots[i].position.y - fromPos.y); // fabsf calcule la valeur absolute d'un float
            if (dist < minDist) {
                minDist = dist;
                bestSpot = i;
            }
        }
    }
    return bestSpot;
}

// Fonction qui met a jour la simulation
void UpdateSimulation(Parking* p, float dt) {
    // Gestion du spawn des vehicules
    static float spawnTimer = 0;
    spawnTimer += dt;
    // Vérification si le spawn est possible
    bool entryClear = true;
    if (p->vehicles && SimVector2Distance(p->vehicles->position, ENTRY_START) < 100) entryClear = false;
    
    if (spawnTimer > p->spawnRate && entryClear) {
        SpawnVehicle(p);
        spawnTimer = 0;
    }
    
    // Mise a jour des barrières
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
        // Machine d'etats
        bool move = true;
        
        switch (v->state) {
            case STATE_DRIVING_TO_GATE:
                // Arrête le vehicule plus tôt (40px) pour éviter le contact avec la barrière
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
                    // Ouvre la barrière si elle est fermée ou rafraîchit le timer
                    p->entryBarrier.isOpen = true;
                    p->entryBarrier.toggleTimer = BARRIER_TIME;
                    
                    // Trouve un spot
                    int spotIdx = FindFreeSpot(p, v->position);
                    if (spotIdx != -1) {
                        v->targetSpotId = spotIdx;
                        p->spots[spotIdx].vehicleId = v->id; // Reserve it
                        p->spots[spotIdx].debugColor = RED; // Show reserved
                        
                        // Centre le cible dans le spot
                        v->target = (Vector2){ p->spots[spotIdx].position.x + SPOT_WIDTH/2, p->spots[spotIdx].position.y + SPOT_HEIGHT/2 };
                        
                        v->state = STATE_WAITING_OPEN;
                        v->stateTimer = 0.5f; // Wait for barrier animation
                    } else {
                        // Attend si pas de spot
                        v->state = STATE_WAITING_GATE; 
                        v->stateTimer = 1.0f; 
                    }
                }
                break;
                
            case STATE_WAITING_OPEN:
                v->stateTimer -= dt;
                move = false;
                if (v->stateTimer <= 0) {
                     // Vérifie si on entre ou sort
                     // Si le cible est EXIT_END, on sort
                     // Mais attend, dans la logique d'entrée, le cible était positionné sur le spot
                     // Dans la logique de sortie, le cible est positionné sur EXIT_END
                     
                     if (v->target.x > 1200) { // Hacky check for Exit
                         v->state = STATE_EXITING;
                     } else {
                         v->state = STATE_FINDING_SPOT;
                     }
                }
                break;
                
            case STATE_FINDING_SPOT:
                // Se dirige vers le spot assigné
                if (SimVector2Distance(v->position, v->target) < 5) {
                    v->state = STATE_PARKING;
                    v->stateTimer = 1.0f; // Temps de manœuvre
                }
                break;
                
            case STATE_PARKING:
                move = false; 
                // Vérifie si le vehicule est dans le spot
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
                    // Temps de stationnement écoulé
                     p->spots[v->targetSpotId].occupied = false;
                     p->spots[v->targetSpotId].vehicleId = -1;
                     p->spots[v->targetSpotId].debugColor = GREEN;
                     
                     v->targetSpotId = -1;
                     v->target = EXIT_GATE;
                     v->state = STATE_DRIVING_TO_EXIT;
                }
                break;
            
             case STATE_DRIVING_TO_EXIT:
                // Arrête le vehicule plus tôt (40px) pour éviter le contact avec la barrière
                if (SimVector2Distance(v->position, EXIT_GATE) < 40) {
                    v->state = STATE_PAYING;
                    v->stateTimer = 1.5f; // Temps de paiement
                }
                break;
                
            case STATE_PAYING:
                move = false;
                v->stateTimer -= dt;
                if (v->stateTimer <= 0) {
                    p->revenue += 5.50f; // Prix fixe pour le moment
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
        
        // Mouvement et collision
        if (move) {
            Vector2 expectedPos = v->position;
            Vector2 moveVec = {0,0};

            // Calcul du mouvement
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

            // Vérification de la collision
            float safeDist = ((v->type == VEHICLE_TRUCK) ? 70.0f : 50.0f) * p->safeDistMult;
             if (!IsBlocked(p, v, safeDist, moveVec)) {
                 v->position = expectedPos;
                 v->blockedTimer = 0; // Pas de collision
            } else {
                 // Blocage
                 v->blockedTimer += dt;
                 // Si le véhicule est bloqué, il essaie de trouver un autre chemin
                 float timeout = 3.0f + (v->id % 10) * 1.0f; // timout de 3 secondes 
                 
                 if (v->blockedTimer > timeout) {
                         // Si le véhicule est bloqué, il essaie de trouver un autre chemin
                         if (v->targetSpotId != -1) {
                             p->spots[v->targetSpotId].occupied = false;
                             p->spots[v->targetSpotId].vehicleId = -1;
                             p->spots[v->targetSpotId].debugColor = GREEN;
                             v->targetSpotId = -1;
                         }
                         v->state = STATE_DRIVING_TO_EXIT;
                         v->target = EXIT_GATE;
                         v->blockedTimer = 0;
                         v->forceExit = true; // on force le véhicule à sortir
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
