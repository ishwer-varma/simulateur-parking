#include "car.h"
#include "game.h" 
#include <stdbool.h>
#include <stdio.h>

void MoveCar(Car *c){
    switch (*(c->direction))
    {
    case UP:
        c->position->y--;
        break;
    case DOWN:
        c->position->y++;
        break;

    case LEFT:
        c->position->x--;
        break;

    case RIGHT:
        c->position->x++;
        break;
    
    default:
        break;
    }    
} 

Car* GenerateCar(){
    Car* newCar = (Car*)malloc(sizeof(Car));
    if (newCar == NULL) {
        perror("Erreur allocation mémoire pour la voiture");
        return NULL;
    }

    newCar->direction = (Direction*)malloc(sizeof(Direction));
    newCar->position = (Position*)malloc(sizeof(Position));
    if (newCar->direction == NULL || newCar->position == NULL) {
        perror("Erreur allocation mémoire pour les attributs de la voiture");
        free(newCar);
        return NULL;
    }

    // Initialisation des attributs de la voiture
    *(newCar->direction) = LEFT; // Par défaut, la voiture regarde vers la gauche
    newCar->position->x = START_X;   // Position initiale en x
    newCar->position->y = START_Y;   // Position initiale en y
    newCar->vitesse = 1;       // Vitesse par défaut
    newCar->alignement = 'd';  // Alignement par défaut à droite
    newCar->model = 'm';       // Modèle moyen par défaut
    newCar->c = RED;           // Couleur rouge par défaut
    newCar->etat = '1';        // Voiture active par défaut
    newCar->park = false;      // Voiture non garée par défaut
    newCar->tps = 0;           // Temps initial à 0
    newCar->NXT = NULL;        // Pas de prochaine voiture

    return newCar;
}

void RemoveCar(Car* c){
    if (c != NULL) {
        free(c->direction);
        free(c->position);
        free(c);
    }
}

