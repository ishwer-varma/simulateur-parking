#include "parking.h"

#include <ncurses.h>
#include <windows.h>


/**

typedef struct {
    Barrier * next;
    
    int IdBarrier;
    bool IsOpen;
    Position position;
} Barrier;

**/


// -- To be deleted after tests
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
// --

void addBarrier(Barrier * firstBarrier, int Id, Position p){
    Barrier * newBarrier = malloc(sizeof(Barrier));
    Barrier->IdBarrier = Id;
    Barrier->IsOpen = false;
    Barrier->position = p;
    Barrier->next = NULL;

    if(!firstBarrier){
        firstBarrier = newBarrier;
        return;
    }

    Barrier * last = firstBarrier;
    while(last->next){
        last = last->next;
    }
    last->next = newBarrier;

}

void initBarriers(Barrier * firstBarrier){
    Position p;

    //Ajout de la barrière de gauche en haut à gauche
    p->x = 0; p->y = 1;
    addBarrier(firstBarrier, 1, p);

    //Ajout de la barrière de droite en haut à gauche
    p->x = 9; p->y = 1;
    addBarrier(firstBarrier, 2, p);

    //Ajout de la barrière de gauche en bas à droite
    /* A faire quand map finie */

}

void OpenBarrier(Barrier * b){
    Position * p = b->position;
    
    if(!(b->isOpen)){
        if(b->IdBarrier <=2){
            for(int y = 3+p->y; y<=p->y;--y){
                move(p->x, y);
                printw(" ");
                Sleep(500);
            }
            b->IsOpen = true;
            return;
        }
        else if(b->IdBarrier <=4){
            for(int y = p->y; y<=3+p->y;++y){
                move(p->x, y);
                printw(" ");
                Sleep(500);
            }
            b->IsOpen = true;
            return;
        }
        else{
            printf("Error: In OpenBarrier, invalid ID\n");
            return;
        }
    }
}

void CloseBarrier(Barrier * b){
    Position p = b->position;

    if(b->IsOpen){
        if(b->IdBarrier <= 2){
            for(int y = p->y; y>= 3+p->y;++y){
                move(p->x, y);
                printw("🪜");
                Sleep(500);
            }
            b->isOpen = false;
            return;
        }
        if(b->IdBarrier <= 4){
            for(int y = 3+p->y; y<=p->y;--y){
                move(p->x, y);
                printw("🪜");
                Sleep(500);
            }
            b->isOpen = false;
            return;
        }
        else{
            printf("Error: In CloseBarrier, invalid ID\n");
            return;
        }
    }
}




//Temporary name to test
int main(void){
    
    displayParking();
    
    
    
    
    
    return 0;
}