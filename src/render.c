#include "render.h"
#include <stdio.h>

void DrawParkingLot(Parking* p) {
    // 1. Background (Asphalt)
    ClearBackground(GRAY);
    
    // Draw Entry/Exit roads
    DrawRectangle(0, 350, 200, 100, DARKGRAY); // Entry Road
    DrawRectangle(1000, 350, 200, 100, DARKGRAY); // Exit Road
    DrawRectangle(200, 150, 800, 500, DARKGRAY); // Main Lot Area
    
    // 2. Spots
    for (int i = 0; i < p->spotCount; i++) {
        Spot s = p->spots[i];
        Color c = s.occupied ? RED : GREEN;
        if (s.occupied) c = Fade(RED, 0.5f); // Dim if occupied, car will cover it
        
        DrawRectangleLines(s.position.x, s.position.y, SPOT_WIDTH, SPOT_HEIGHT, WHITE);
        // Small indicator light
        DrawCircle(s.position.x + SPOT_WIDTH/2, s.position.y + 10, 5, c);
        
        // Number
        char num[8];
        snprintf(num, sizeof(num), "%d", s.id + 1);
        DrawText(num, s.position.x + 20, s.position.y + 40, 20, LIGHTGRAY);
    }
    
    // 3. Barriers (Sliding Gates with Masking)
    
    // --- Entry Barrier ---
    {
        Vector2 pos = p->entryBarrier.position; // {100, 400}
        
        // Calculate Slide (0.0 = Closed, 100.0 = Open)
        float openPct = 0.0f;
        if (p->entryBarrier.isOpen) {
            // Animate over 0.5s
            float openTime = BARRIER_TIME - p->entryBarrier.toggleTimer;
            openPct = openTime / 0.5f; 
            if (openPct > 1.0f) openPct = 1.0f;
            if (openPct < 0.0f) openPct = 0.0f;
        }
        float slideOffset = openPct * 100.0f;
        
        // 1. Draw Gate (The Moving Part)
        // Base Position: Centered on Road (Y=350 to 450)
        // Slide moves it UP (Negative Y)
        float gateY = (pos.y - 50) - slideOffset; 
        
        DrawRectangle(pos.x - 5, gateY, 10, 100, DARKGRAY);
        // Red Dots (Lights)
        for(int i=10; i<100; i+=20) {
            DrawRectangle(pos.x - 5, gateY + i, 10, 10, RED);
        }
        
        // 2. Draw Housing/Wall (The Mask) - Drawn ON TOP
        // Position: Above the road (Y=250 to 350)
        // This covers the gate when it slides up
        DrawRectangle(pos.x - 15, pos.y - 150, 30, 100, LIGHTGRAY); // Wall body
        DrawRectangleLines(pos.x - 15, pos.y - 150, 30, 100, DARKGRAY); // Outline
        
        // Draw "Ground" line for the wall
        DrawLine(pos.x - 20, pos.y - 50, pos.x + 20, pos.y - 50, BLACK);
    }

    // --- Exit Barrier ---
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
        
        // 1. Gate
        float gateY = (pos.y - 50) - slideOffset; 
        DrawRectangle(pos.x - 5, gateY, 10, 100, DARKGRAY);
        for(int i=10; i<100; i+=20) {
            DrawRectangle(pos.x - 5, gateY + i, 10, 10, RED);
        }
        
        // 2. Housing (Mask)
        DrawRectangle(pos.x - 15, pos.y - 150, 30, 100, LIGHTGRAY);
        DrawRectangleLines(pos.x - 15, pos.y - 150, 30, 100, DARKGRAY);
        DrawLine(pos.x - 20, pos.y - 50, pos.x + 20, pos.y - 50, BLACK);
    }

    // 4. Vehicles
    Vehicle* v = p->vehicles;
    while (v) {
        float w = (v->type == VEHICLE_TRUCK) ? 70 : 50;
        float h = (v->type == VEHICLE_TRUCK) ? 35 : 30;
        
        // Rotate local rect based on dir?
        // Since we have simple NESW directions, we can just swap w/h
        if (v->dir == DIR_NORTH || v->dir == DIR_SOUTH) {
            float temp = w; w = h; h = temp;
        }
        
        // Draw Shadow
        DrawRectangle(v->position.x - w/2 + 5, v->position.y - h/2 + 5, w, h, Fade(BLACK, 0.3f));
        // Draw Body
        DrawRectangle(v->position.x - w/2, v->position.y - h/2, w, h, v->color);
        // Draw direction indicator (Headlights) (White rects)
        // Simplification: Just a bright line on the "front"
        switch (v->dir) {
            case DIR_EAST: DrawRectangle(v->position.x + w/2 - 5, v->position.y - h/2 + 2, 5, 5, YELLOW); 
                           DrawRectangle(v->position.x + w/2 - 5, v->position.y + h/2 - 7, 5, 5, YELLOW); break;
            case DIR_WEST: DrawRectangle(v->position.x - w/2, v->position.y - h/2 + 2, 5, 5, RED); 
                           DrawRectangle(v->position.x - w/2, v->position.y + h/2 - 7, 5, 5, RED); break; // Tail lights actually
            case DIR_SOUTH:DrawRectangle(v->position.x - w/2 + 2, v->position.y + h/2 - 5, 5, 5, YELLOW);
                           DrawRectangle(v->position.x + w/2 - 7, v->position.y + h/2 - 5, 5, 5, YELLOW); break;
            case DIR_NORTH:DrawRectangle(v->position.x - w/2 + 2, v->position.y - h/2, 5, 5, RED);
                           DrawRectangle(v->position.x + w/2 - 7, v->position.y - h/2, 5, 5, RED); break;
        }
        
        char status[32];
        const char* stateStr = "";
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
    
    DrawText("PARKING SIMULATOR 2025", SCREEN_WIDTH - 250, 10, 20, YELLOW);
    DrawText(p->mode == 0 ? "CHAOS MODE" : "SAFE MODE", SCREEN_WIDTH - 250, 60, 20, RED);
}

void DrawMenu() {
    ClearBackground(LIGHTGRAY);
    DrawText("PARKING SIMULATOR 2025", SCREEN_WIDTH/2 - 200, 200, 40, DARKBLUE);
    
    DrawRectangle(SCREEN_WIDTH/2 - 150, 350, 300, 60, GRAY);
    DrawText("[1] CHAOS MODE", SCREEN_WIDTH/2 - 100, 365, 20, WHITE);
    DrawText("(Accidents, Traffic Jams)", SCREEN_WIDTH/2 - 100, 385, 10, WHITE);
    
    DrawRectangle(SCREEN_WIDTH/2 - 150, 450, 300, 60, GRAY);
    DrawText("[2] SAFE MODE", SCREEN_WIDTH/2 - 100, 465, 20, WHITE);
    DrawText("(No Accidents, Safe Distance)", SCREEN_WIDTH/2 - 100, 485, 10, WHITE);
}
