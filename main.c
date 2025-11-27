#define _DEFAULT_SOURCE
#include <stdlib.h>
#include <stdio.h>
#include <unistd.h>
#include "car.h"
#include "parking.h"
#include "game.h"

int main() {
    BufferMap mapFixe = charger_map("map.txt");
    
    Sprite sprites[4];
    sprites[UP]    = charger_sprite("voitureTC.txt");
    sprites[DOWN]  = charger_sprite("voitureTD.txt");
    sprites[LEFT]  = charger_sprite("voitureTB.txt");
    sprites[RIGHT] = charger_sprite("voitureTA.txt");

    Parking p;
    p.NumberOfPlace = 1;
    p.TabParking = malloc(sizeof(PlaceParking));

    // Coordonnées approximatives en OCTETS pour une map emoji
    p.TabParking[0].pos = malloc(sizeof(Position)); 
    *p.TabParking[0].pos = (Position){60, 5}; // X est plus grand car 1 case = 3 octets
    p.TabParking[0].IsFree = true;

    Car* voitureActive = NULL;
    printf("\033[?25l"); 

    while(1) {
        // A. SI PAS DE VOITURE
        if (voitureActive == NULL) {
            voitureActive = GenerateCar();
            // emplacement de départ aleatoire pour le moment
            voitureActive->position->x = 10; 
            voitureActive->position->y = 5;
            
            // On donne une direction de départ aleatoire ausi pour tester
            *(voitureActive->direction) = RIGHT;
        }

        // B. SI VOITURE ACTIVE
        if (voitureActive != NULL) {
            
            // 1. DÉPLACEMENT INTELLIGENT
            MoveCar(voitureActive, &mapFixe);

            // 2. AFFICHAGE
            // On récupère la direction pour afficher le bon sprite
            Direction dir = *(voitureActive->direction);
            rendre_frame(&mapFixe, voitureActive, &sprites[dir]);
            
            // 3. VITESSE
            usleep(100000);
        }
    }
    return 0;
}