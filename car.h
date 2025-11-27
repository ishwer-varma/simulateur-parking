#ifndef CAR_H
#define CAR_H

#include <stdlib.h>
#include <stdio.h>
#include <stdbool.h>

struct BufferMap;

typedef enum {
    UP,
    DOWN,
    LEFT,
    RIGHT
} Direction;

typedef struct {
    int x;
    int y;
} Position;

typedef enum {
    RED,
    GREEN,
    BLACK,
    WHITE,
    BLUE,
    YELLOW,
} Color;

typedef struct Car {
    Direction *direction;             /* N => Nord, S => Sud, E => EST, O => OUEST */
    Position *position;
    int vitesse;             /* Vitesse du véhicule */
    char alignement;         /* 'g'=>gauche ou 'd'=>droite */
    char model;              /* petit, moyen, grand */
    Color c;                 /* Couleur de la voiture à utiliser lors de l'affichage */
    char etat;               /* État du véhicule : '1' => actif et '0' => inactif */
    bool park;               /* Voiture garé ? */
    unsigned long int tps;   /* pour stocker le temps passé dans le parking */
    struct Car *NXT;         /* Pointeur vers une prochaine voiture, nécessaire pour la liste chaînée */
} Car;

/* Créer une voiture avec la classe, en mettant certains paramètres random (couleur, model etc) et la position de départ */
Car* GenerateCar();

/* Supprime une voiture en mémoire et graphiquement */
void RemoveCar(Car* c);
void MoveCar(Car *c, struct BufferMap *map);        /* Fait avancer la voiture d'une case vers sa direction */

#endif