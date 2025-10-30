#include "parking.h"

#include <ncurses.h>
#include <windows.h>


/**

typedef struct {
    int IdBarrier;
    bool IsOpen;
    char symbol;
    Position position;
} Barrier;

**/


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

void openBarrier(Barrier * b){
    Position * p = b->position;
    
    if(!(b->isOpen)){
        if(b->IdBarrier <=2){
            for(int y = 2+p->y; y<=p->y;--y){
                move(p->x, y);
                printw(" ");
                Sleep(500);
            }
            b->IsOpen = true;
        }
        else if(b->IdBarrier <=4){
            for(int y = p->y; y<=2+p->y;++y){
                move(p->x, y);
                printw(" ");
                Sleep(500);
            }
            b->IsOpen = true;
        }
        else{
            printf("Error: In openBarrier, invalid ID\n");
            return;
        }
    }
}

int main(void){
    
    displayParking();
    
    
    
    
    
    return 0;
}