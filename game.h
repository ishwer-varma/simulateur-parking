#ifndef GAME_H
#define GAME_H

#include <stdlib.h>
#include <stdio.h>
#include <stdbool.h>
#include "car.h"      // Pour avoir Direction, Position, Car
#include "parking.h"  // Pour avoir Parking

const int START_X = 37;  /* Position de départ en X */
const int START_Y = 109;  /* Position de départ en Y */

typedef struct{
    Led * led;
    char mur;
    Car * car;
    Barrier * barrier;
} Map;

typedef struct RoadSegment {
    Position pos;
    Direction direction;
    struct RoadSegment* next;  // Pointeur vers le segment suivant
} RoadSegment;

// La route complète
typedef struct {
    RoadSegment* start;  // Début de la route
    RoadSegment* end;    // Fin de la route
    int length;          // Nombre de segments
} Road;

/* FAIRE UNE FONCTION GENERATE MAP */

void printMap(const char *nom_fichier);
bool IsPark(Car *c);         /* Vérifie si la voiture est sur une place de parking */
bool IsFree(PlaceParking *p);                 /* Vérifie si une place est libre */
double NearestPlace(Parking *p, Car *c); /* Cherche la place la plus proche de la voiture et renvoie les coordonnées */
Road* PathSquare(Parking *p);            /* Algo qui calcule la succession de case et de direction la plus courte pour aller jusqu'à la place et renvoie un chemin */
void ParkCar(Car *c, Road *r);           /* Gare la voiture, met une place de dispo en moins dans la classe et change la couleur de la led */

#endif