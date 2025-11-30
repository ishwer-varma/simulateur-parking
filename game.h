#ifndef GAME_H
#define GAME_H

#include <stdlib.h>
#include <stdio.h>
#include <stdbool.h>
#include <string.h>
#include <math.h>
#include "car.h"
#include "parking.h"

#define MAX_H 60 
#define MAX_W 400

#define START_X 75  
#define START_Y 35 

#define CAR_H_MAX 5
#define CAR_W_MAX 10

#define BARRIERE_Y 1         // 2ème ligne du fichier
#define BARRIERE_X_GAUCHE 0  // Le premier #
#define BARRIERE_X_DROITE 7

// Structure simple pour stocker une coordonnée dans la file d'attente
typedef struct {
    int x;
    int y;
} Point;


typedef struct {
    Direction dir;
    bool visited; 
} PathNode;

typedef struct {
    char data[CAR_H_MAX][CAR_W_MAX];
    int width;  
    int height;
} Sprite; // Visuel de la voiture

typedef struct BufferMap { 
    char grid[MAX_H][MAX_W];
    int height;
    int width;
} BufferMap;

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

void printMap(const char *nom_fichier);
bool IsPark(Car *c);         /* Vérifie si la voiture est sur une place de parking */
bool IsFree(PlaceParking *p);                 /* Vérifie si une place est libre */
double NearestPlace(Parking *p, Car *c); /* Cherche la place la plus proche de la voiture et renvoie les coordonnées */
Road* PathSquare(Parking *p, Car *c, BufferMap *map);            /* Algo qui calcule la succession de case et de direction la plus courte pour aller jusqu'à la place et renvoie un chemin */
void ParkCar(Car *c, Road *r);           /* Gare la voiture, met une place de dispo en moins dans la classe et change la couleur de la led */
BufferMap charger_map(const char *nom_fichier);
void rendre_frame(BufferMap *mapDeBase, Car *c, Sprite *visuelVoiture);
Sprite charger_sprite(const char *filename);
void fixer_voiture_sur_map(BufferMap *map, Car *c, Sprite *s);
void InitParkingAuto(Parking *p, BufferMap *map); 
void GererBarriere(BufferMap *map, bool ouvrir);

#endif