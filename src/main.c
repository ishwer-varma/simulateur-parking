#include <raylib.h>
#include "simulation.h"
#include "render.h"
#include "audio_manager.h"
#include <time.h>
#include <stdlib.h>

int main(void) {
    srand(time(NULL));

    InitWindow(SCREEN_WIDTH, SCREEN_HEIGHT, "ESIEA - Projet Parking Simulator");
    InitAudioSystem();
    SetTargetFPS(60);
    
    GameScreen screen = SCREEN_MENU;
    Parking parking;
    
    while (!WindowShouldClose()) {
        float dt = GetFrameTime();
        
        switch(screen) {
            case SCREEN_MENU:
                if (IsKeyPressed(KEY_ONE)) {
                    InitSimulation(&parking, 1); // SUR

                    screen = SCREEN_GAME;
                }
                if (IsKeyPressed(KEY_TWO)) {
                    InitSimulation(&parking, 0); // CHAOS
                    screen = SCREEN_GAME;
                }
                break;
                
            case SCREEN_GAME:
                if (IsKeyPressed(KEY_M) || IsKeyPressed(KEY_SEMICOLON) || IsKeyPressed(KEY_ESCAPE)) {
                    CloseSimulation(&parking);
                    screen = SCREEN_MENU;
                } else {
                    UpdateSimulation(&parking, dt);
                }
                break;
        }
        
        BeginDrawing();
            if (screen == SCREEN_MENU) {
                DrawMenu();
            } else {
                DrawParkingLot(&parking);
                DrawUI(&parking);
            }
        EndDrawing();
        
        UpdateAudioSystem();
    }
    
    CloseSimulation(&parking);
    CloseAudioSystem();
    CloseWindow();
    
    return 0;
}
