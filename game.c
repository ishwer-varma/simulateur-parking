#include "game.h"
#include <stdbool.h>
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

bool IsPark(Car *c){
    return c->park;
} 

bool IsFree(PlaceParking *p) {
    return p->IsFree;
}