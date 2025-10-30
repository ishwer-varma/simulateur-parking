#include "parking.h"

//To be deleted after tests
void displayParking(void){
    FILE *f = fopen("map.txt","r");
    if (f == NULL) {
        perror("Erreur ouverture fichier");
        return 0;
    }

    int c;
    while ((c = fgetc(f)) != EOF) {
        putchar(c);
    }
    printf("\n");

    fclose(f);
}

void openBarrier()