#include "car.h"
#include "game.h" 
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h> 

#define LONGUEUR 4
#define LARGEUR 1

bool EstTraversable(char c) {
    return (c == ' ' || c == 'P');
}

bool EstPlaceParking(char c) {
    return (c == 'P');
}

void MoveCar(Car *c, BufferMap *map){
    int nextX = c->position->x;
    int nextY = c->position->y;
    int currentW, currentH; 
    printf("Déplacement de la voiture à (%d, %d) vers ", nextX, nextY);
    printf("la case suivante est un '%c'\n", map->grid[nextY][nextX]);

    // 1. DÉFINIR LA TAILLE SELON LA DIRECTION
    // Si on va en haut ou en bas, on inverse largeur et longueur
    if (*(c->direction) == UP || *(c->direction) == DOWN) {
        currentW = LARGEUR; // 3
        currentH = LONGUEUR; // 5
    } else {
        currentW = LONGUEUR; // 5
        currentH = LARGEUR; // 3
    }

    // 2. PRÉDICTION DU MOUVEMENT
    switch (*(c->direction)) {
        case UP:    nextY--; break;
        case DOWN:  nextY++; break;
        case LEFT:  nextX--; break;
        case RIGHT: nextX++; break;
        default: break;
    }

    int checkX = nextX;
    int checkY = nextY;

    switch (*(c->direction)) {
        case UP:    
            // Le devant est en haut (checkX, checkY est déjà bon)
            break; 
        case DOWN:  
            // Le devant est en bas
            checkY = nextY + currentH - 1; 
            break;
        case LEFT:  
            // Le devant est à gauche (checkX, checkY est déjà bon)
            break; 
        case RIGHT: 
            // Le devant est à droite
            checkX = nextX + currentW - 1; 
            break;
    }

    // DEBUG : On regarde ce que voit le pare-chocs
    // printf("Pare-chocs voit : '%c' en (%d, %d)\n", map->grid[checkY][checkX], checkX, checkY);

    // Si le pare-chocs touche un P
    if (EstPlaceParking(map->grid[checkY][checkX])) {
        
        // 1. On avance
        c->position->x = nextX;
        c->position->y = nextY;

        // 2. On se gare
        c->park = true;
        c->etat = '0'; 
        return; 
    }

    bool collision = false;

    // 3. DÉTECTION COLLISION
    switch (*(c->direction)) {
        case UP:
            for(int i = 0; i < currentW; i++) {
                if (!EstTraversable(map->grid[nextY][nextX + i])) collision = true;
            }
            break;

        case DOWN:
            for(int i = 0; i < currentW; i++) {
                if (!EstTraversable(map->grid[nextY + currentH - 1][nextX + i])) collision = true;
            }
            break;

        case LEFT:
            for(int i = 0; i < currentH; i++) {
                if (!EstTraversable(map->grid[nextY + i][nextX])) collision = true;
            }
            break;

        case RIGHT:
            for(int i = 0; i < currentH; i++) {
                if (!EstTraversable(map->grid[nextY + i][nextX + currentW - 1])) collision = true;
            }
            break;
    }

    // 4. APPLICATION
    if (collision) {
        // Changement de direction aléatoire pour tester
        Direction newDir;
        do { newDir = (Direction)(rand() % 4); } while (newDir == *(c->direction));
        *(c->direction) = newDir;
    } else {
        c->position->x = nextX;
        c->position->y = nextY;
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

