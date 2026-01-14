#include "simulation.h"
#include <stdlib.h>
#include <math.h>
#include <stdio.h>
#include "audio_manager.h"

#define SPAWN_RATE 4.0f // Secondes entre les voitures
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

float GetVehicleLength(VehicleType type) {
    switch (type) {
        case VEHICLE_TRUCK: return 70.0f;
        case VEHICLE_MOTORCYCLE: return 30.0f;
        default: return 50.0f; // VEHICLE_CAR (voiture)
    }
}

// fonction qui verifie si un vehicule est bloque et renvoie le véhicule gênant
Vehicle* GetBlockingVehicle(Parking* p, Vehicle* v, Vector2 moveDir) {
    if (v->forceExit) {
        // En mode chaos (forceExit), on ignore les collisions sauf si on est proche de la barrière de sortie
        // pour faire la queue proprement
        if (SimVector2Distance(v->position, EXIT_GATE) > 200.0f) {
            return NULL;
        }
    }
    
    Vehicle* other = p->vehicles;
    float dirLen = sqrtf(moveDir.x*moveDir.x + moveDir.y*moveDir.y);
    if (dirLen == 0) return NULL; // si le vehicule ne se deplace pas, il n'est pas bloque
    
    // on normalise le vecteur de direction
    float nx = moveDir.x / dirLen;
    float ny = moveDir.y / dirLen;

    while (other) {
        if (other != v && other->state != STATE_PARKED) {
             float dx = other->position.x - v->position.x;
             float dy = other->position.y - v->position.y;
             float dist = sqrtf(dx*dx + dy*dy);
             
             if (dist > 0) {
                 // Calcule la distance de sécurité requise entre les deux véhicules
                 // On prend la moitié de la longueur de chaque véhicule + un facteur de sécurité
                 float combinedHalfLength = (GetVehicleLength(v->type) + GetVehicleLength(other->type)) / 2.0f;
                 float safeDist = combinedHalfLength * p->safeDistMult * 1.5f; // x1.5 pour marge extra

                 if (dist < safeDist) {
                     // on calcule la distance en X
                     float dot = dx*nx + dy*ny;
                     
                     // on calcule la distance laterale
                     float lateral = fabsf(dx*(-ny) + dy*nx);
                     
                     // si le vehicule est en face et dans la meme voie, il est bloque
                     if (dot > 0 && lateral < 30.0f) {
                         return other;
                     }
                 }
             }
        }
        other = other->next;
    }
    return NULL;
}

void InitSimulation(Parking* p, int mode) {
    p->mode = mode;
    if (mode == 0) { // CHAOS
        p->spawnRate = 1.0f; 
        p->safeDistMult = 1.0f; // sert a multiplier la distance de securite
    } else { // SUR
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
    
    
    int r = rand() % 100;
    if (r < 20) v->type = VEHICLE_TRUCK;
    else if (r < 40) v->type = VEHICLE_MOTORCYCLE;
    else v->type = VEHICLE_CAR; // 60% Voitures, 20% Camions, 20% Motos
    v->color = (Color){ rand()%200+55, rand()%200+55, rand()%200+55, 255 };
    v->parkDuration = PARKING_DURATION + (rand() % 5);
    v->totalDuration = v->parkDuration;
    
    v->state = STATE_DRIVING_TO_GATE;
    v->stateTimer = 0;
    v->blockedTimer = 0;
    v->accidentTimer = 0;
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
                    v->stateTimer = 1.0f; // Temps pour prendre le ticket
                    move = false;
                }
                break;
                
            case STATE_WAITING_GATE:
                move = false;
                v->stateTimer -= dt;
                if (v->stateTimer <= 0) {
                    // Ouvre la barrière si elle est fermée ou rafraîchit le timer
                    if (!p->entryBarrier.isOpen) PlaySoundEffect(SFX_BARRIER);
                    p->entryBarrier.isOpen = true;
                    p->entryBarrier.toggleTimer = BARRIER_TIME;
                    
                    // Trouve un spot
                    int spotIdx = FindFreeSpot(p, v->position);
                    if (spotIdx != -1) {
                        v->targetSpotId = spotIdx;
                        p->spots[spotIdx].vehicleId = v->id; // Réserver
                        p->spots[spotIdx].debugColor = RED; // Afficher réservé
                        
                        // Centre le cible dans le spot
                        v->target = (Vector2){ p->spots[spotIdx].position.x + SPOT_WIDTH/2, p->spots[spotIdx].position.y + SPOT_HEIGHT/2 };
                        
                        v->state = STATE_WAITING_OPEN;
                        v->stateTimer = 0.5f; // Attendre l'animation de la barrière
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
                     // On vérifie si on entre ou sort
                     if (v->target.x > 1200) { 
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
                    float rate = 0.0f;
                    switch(v->type) {
                        case VEHICLE_MOTORCYCLE: rate = 0.80f; break;
                        case VEHICLE_CAR: rate = 1.50f; break;
                        case VEHICLE_TRUCK: rate = 2.50f; break;
                    }
                    p->revenue += rate * v->totalDuration;
                    PlaySoundEffect(SFX_MONEY);
                    if (!p->exitBarrier.isOpen) PlaySoundEffect(SFX_BARRIER);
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
             Vehicle* blocker = GetBlockingVehicle(p, v, moveVec);
             bool blocked = (blocker != NULL);
             bool accident = false;
             
             if (blocked && p->mode == 0) { // MODE CHAOS
                 // 30 = 30% de chances par frame d'avoir un accident.
                 int accidentChance = 30; 
                 
                 // SAFETY CHECK: Don't crash if we are in entry queue
                 bool isEntry = (v->state == STATE_DRIVING_TO_GATE || v->state == STATE_WAITING_GATE);
                 
                 // SAFETY CHECK: Don't crash if BOTH cars are part of the exit logic
                 // If I am exiting AND the one blocking me is also exiting -> QUEUE -> SAFE
                 bool vExit = (v->state == STATE_DRIVING_TO_EXIT || v->state == STATE_PAYING || v->state == STATE_EXITING || v->state == STATE_WAITING_OPEN);
                 bool bExit = (blocker->state == STATE_DRIVING_TO_EXIT || blocker->state == STATE_PAYING || blocker->state == STATE_EXITING || blocker->state == STATE_WAITING_OPEN);
                 
                 if (vExit && bExit) {
                     accidentChance = 0; // Force safe
                 }
                 
                 if (!isEntry && rand() % 100 < accidentChance) {
                     blocked = false;
                     accident = true;
                 }
             }

             if (!blocked) {
                 v->position = expectedPos;
                 v->blockedTimer = 0; // Pas de collision
                 if (v->accidentTimer > 0) v->accidentTimer -= dt;
                 
                 if (accident) {
                     PlaySoundEffect(SFX_CRASH);
                     v->accidentTimer = 0.5f; // Flash rouge pendant 0.5s
                 }
            } else {
                 
                 // Blocage
                 v->blockedTimer += dt;
                 
                 // klaxon aléatoire
                 if (rand() % 500 == 0) PlaySoundEffect(SFX_HONK);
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
    
    // Ici on met à jour le son du moteur en fonction du nombre de véhicules en mouvement, plus il y a de véhicules en mouvement, plus le son du moteur est fort
    if (p->vehicles) {
        int movingCount = 0;
        Vehicle* check = p->vehicles;
        while(check) {
            if (check->state != STATE_PARKED) movingCount++;
            check = check->next;
        }
        
        float targetVol = (movingCount > 0) ? 0.5f : 0.0f;
        SetEngineVolume(targetVol);
    } else {
        SetEngineVolume(0.0f);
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
