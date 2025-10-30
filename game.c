#include "game.h"
#include <stdio.h>

void printMap(const char *nom_fichier){
    FILE *f = fopen(nom_fichier,"r");
    if (f == NULL) {
        perror("Erreur ouverture fichier");
        return;
    }

    int c;
    while ((c = fgetc(f)) != EOF) {
        putchar(c);
    }
    printf("\n");

    fclose(f);

} 

void MoveCar(Parking *p,Car *c){
    switch (*(c->direction))
    {
    case UP:
        c->position->y = c->position->y--;
        break;
    case DOWN:
        c->position->y = c->position->y++;
        break;

    case LEFT:
        c->position->x = c->position->x--;
        break;

    case RIGHT:
        c->position->x = c->position->x++;
        break;
    
    default:
        break;
    }    
} 

bool IsPark(Parking *p, Car *c){
    return c->park;
} 