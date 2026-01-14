#include "render.h"
#include <stdio.h>

void DrawParkingLot(Parking* p) {
    // 1. Fond
    ClearBackground(GRAY);
    
    // Dessiner les routes d'entrée/sortie
    DrawRectangle(0, 350, 200, 100, DARKGRAY); // Route d'entrée
    DrawRectangle(1000, 350, 200, 100, DARKGRAY); // Route de sortie
    DrawRectangle(200, 150, 800, 500, DARKGRAY); // Zone principale du parking
    
    // 2. Places
    for (int i = 0; i < p->spotCount; i++) {
        Spot s = p->spots[i];
        Color c = s.occupied ? RED : GREEN;
        if (s.occupied) c = Fade(RED, 0.5f); // Assombrir si occupé, la voiture le couvrira
        
        DrawRectangleLines(s.position.x, s.position.y, SPOT_WIDTH, SPOT_HEIGHT, WHITE);
        // Petit voyant lumineux
        DrawCircle(s.position.x + SPOT_WIDTH/2, s.position.y + 10, 5, c);
        
        // Numéro
        char num[8];
        snprintf(num, sizeof(num), "%d", s.id + 1);
        DrawText(num, s.position.x + 20, s.position.y + 40, 20, LIGHTGRAY);
    }
    
    // 3. Barrières (Portes coulissantes avec masquage)
    
    // --- Barrière d'entrée ---
    {
        Vector2 pos = p->entryBarrier.position; // {100, 400}
        
        // Calcul du glissement (0.0 = Fermé, 100.0 = Ouvert)
        float openPct = 0.0f;
        if (p->entryBarrier.isOpen) {
            // Animation sur 0.5s
            float openTime = BARRIER_TIME - p->entryBarrier.toggleTimer;
            openPct = openTime / 0.5f; 
            if (openPct > 1.0f) openPct = 1.0f;
            if (openPct < 0.0f) openPct = 0.0f;
        }
        float slideOffset = openPct * 100.0f;
        
        // 1. Dessiner la porte (La partie mobile)
        // Position de base : Centré sur la route (Y=350 à 450)
        // Le glissement le déplace vers le HAUT (Y négatif)
        float gateY = (pos.y - 50) - slideOffset; 
        
        DrawRectangle(pos.x - 5, gateY, 10, 100, DARKGRAY);
        // Points rouges (Lumières)
        for(int i=10; i<100; i+=20) {
            DrawRectangle(pos.x - 5, gateY + i, 10, 10, RED);
        }
        
        // 2. Dessiner le boîtier/mur (Le masque) - Dessiné AU-DESSUS
        // Position : Au-dessus de la route (Y=250 à 350)
        // Cela couvre la porte lorsqu'elle glisse vers le haut
        DrawRectangle(pos.x - 15, pos.y - 150, 30, 100, LIGHTGRAY); // Corps du mur
        DrawRectangleLines(pos.x - 15, pos.y - 150, 30, 100, DARKGRAY); // Contour
        
        // Dessiner la ligne de "Sol" pour le mur
        DrawLine(pos.x - 20, pos.y - 50, pos.x + 20, pos.y - 50, BLACK);
    }

    // --- Barrière de sortie ---
    {
        Vector2 pos = p->exitBarrier.position; // {1100, 400}
        
        float openPct = 0.0f;
        if (p->exitBarrier.isOpen) {
            float openTime = BARRIER_TIME - p->exitBarrier.toggleTimer;
            openPct = openTime / 0.5f; 
            if (openPct > 1.0f) openPct = 1.0f;
            if (openPct < 0.0f) openPct = 0.0f;
        }
        float slideOffset = openPct * 100.0f;
        
        // 1. Porte
        float gateY = (pos.y - 50) - slideOffset; 
        DrawRectangle(pos.x - 5, gateY, 10, 100, DARKGRAY);
        for(int i=10; i<100; i+=20) {
            DrawRectangle(pos.x - 5, gateY + i, 10, 10, RED);
        }
        
        // 2. Boîtier (Masque)
        DrawRectangle(pos.x - 15, pos.y - 150, 30, 100, LIGHTGRAY);
        DrawRectangleLines(pos.x - 15, pos.y - 150, 30, 100, DARKGRAY);
        DrawLine(pos.x - 20, pos.y - 50, pos.x + 20, pos.y - 50, BLACK);
    }

    // 4. Véhicules
    Vehicle* v = p->vehicles;
    while (v) {
        float w = 50; 
        float h = 30;
        
        if (v->type == VEHICLE_TRUCK) { w = 70; h = 35; }
        if (v->type == VEHICLE_MOTORCYCLE) { w = 30; h = 15; }
        
        // Rotation du rectangle local basé sur la direction ?
        // Puisque nous avons des directions simples NSEO, nous pouvons juste échanger l/h
        if (v->dir == DIR_NORTH || v->dir == DIR_SOUTH) {
            float temp = w; w = h; h = temp;
        }
        
        // Dessine l'ombre
        DrawRectangle(v->position.x - w/2 + 5, v->position.y - h/2 + 5, w, h, Fade(BLACK, 0.3f));
        
        Color bodyColor = v->color;
        if (v->accidentTimer > 0) {
            // Flash rapide pour l'accident
            int flash = (int)(v->accidentTimer * 20); // 10Hz flash
            bodyColor = (flash % 2 == 0) ? RED : ORANGE;
        }

        // Dessine le corps
        DrawRectangle(v->position.x - w/2, v->position.y - h/2, w, h, bodyColor);
        // Indicateur de direction (Phares) (Rectangles blancs)
        switch (v->dir) {
            case DIR_EAST: DrawRectangle(v->position.x + w/2 - 5, v->position.y - h/2 + 2, 5, 5, YELLOW); 
                           DrawRectangle(v->position.x + w/2 - 5, v->position.y + h/2 - 7, 5, 5, YELLOW); break;
            case DIR_WEST: DrawRectangle(v->position.x - w/2, v->position.y - h/2 + 2, 5, 5, RED); 
                           DrawRectangle(v->position.x - w/2, v->position.y + h/2 - 7, 5, 5, RED); break; // Feux arrière en fait
            case DIR_SOUTH:DrawRectangle(v->position.x - w/2 + 2, v->position.y + h/2 - 5, 5, 5, YELLOW);
                           DrawRectangle(v->position.x + w/2 - 7, v->position.y + h/2 - 5, 5, 5, YELLOW); break;
            case DIR_NORTH:DrawRectangle(v->position.x - w/2 + 2, v->position.y - h/2, 5, 5, RED);
                           DrawRectangle(v->position.x + w/2 - 7, v->position.y - h/2, 5, 5, RED); break;
        }
        
        char status[32];
        const char* stateStr = "";
        
        if (v->accidentTimer > 0) {
            stateStr = "CRASH!";
        } else {
            switch(v->state) {
                case STATE_DRIVING_TO_GATE: stateStr = "ENTRY"; break;
                case STATE_WAITING_GATE: stateStr = "GATE"; break;
                case STATE_FINDING_SPOT: stateStr = "PARK"; break;
                case STATE_PARKING: stateStr = "ALIGN"; break;
                case STATE_PARKED: stateStr = "WAIT"; break;
                case STATE_DRIVING_TO_EXIT: stateStr = "LEAVE"; break;
                case STATE_PAYING: stateStr = "PAY"; break;
                case STATE_EXITING: stateStr = "BYE"; break;
                default: stateStr = "?"; break;
            }
        }
        
        if (v->state == STATE_PARKED || v->state == STATE_WAITING_GATE || v->state == STATE_PAYING) {
             snprintf(status, sizeof(status), "%s %.1f", stateStr, (v->state == STATE_PARKED ? v->parkDuration : v->stateTimer));
        } else {
             snprintf(status, sizeof(status), "%s", stateStr);
        }
        DrawText(status, v->position.x - 20, v->position.y - 30, 10, BLACK);
        
        v = v->next;
    }
}

void DrawUI(Parking* p) {
    DrawRectangle(0, 0, SCREEN_WIDTH, 40, Fade(BLACK, 0.8f));
    
    char text[256];
    int carCount = 0;
    Vehicle* cv = p->vehicles;
    while(cv) { carCount++; cv = cv->next; }

    sprintf(text, "FPS: %d  |  Cars: %d  |  Parked Today: %d  |  Revenue: $%.2f", 
            GetFPS(), 
            carCount, 
            p->carsParkedToday, 
            p->revenue);
            
    DrawText(text, 10, 10, 20, WHITE);
    
    DrawText("PARKING SIMULATOR 2025", SCREEN_WIDTH - 300, 10, 20, YELLOW);
    DrawText("Press M or ESC for Menu", SCREEN_WIDTH - 300, 35, 20, ORANGE);
    DrawText(p->mode == 0 ? "CHAOS MODE" : "SAFE MODE", SCREEN_WIDTH - 300, 60, 20, RED);
}

void DrawMenu() {
    ClearBackground(LIGHTGRAY);
    DrawText("PARKING SIMULATOR 2025", SCREEN_WIDTH/2 - 200, 200, 40, DARKBLUE);
    
    DrawRectangle(SCREEN_WIDTH/2 - 150, 350, 300, 60, GRAY);
    DrawText("[1] SAFE MODE", SCREEN_WIDTH/2 - 100, 365, 20, WHITE);
    DrawText("(No Accidents, Safe Distance)", SCREEN_WIDTH/2 - 100, 385, 10, WHITE);
    
    DrawRectangle(SCREEN_WIDTH/2 - 150, 450, 300, 60, GRAY);
    DrawText("[2] CHAOS MODE", SCREEN_WIDTH/2 - 100, 465, 20, WHITE);
    DrawText("(Accidents, Traffic Jams)", SCREEN_WIDTH/2 - 100, 485, 10, WHITE);
}
