#define _DEFAULT_SOURCE
#include <stdlib.h>
#include <stdio.h>
#include <unistd.h>
#include <stdbool.h>
#include "car.h"
#include "parking.h"
#include "game.h"

// Coordonnées de la barrière (Haut Gauche)
#define BARRIERE_Y 1
#define BARRIERE_X_GAUCHE 0
#define BARRIERE_X_DROITE 7

int main() {
    printf("Chargement du système de parking...\n");

    // 1. CHARGEMENT
    BufferMap mapFixe = charger_map("map.txt");
    
    Sprite sprites[4];
    sprites[UP]    = charger_sprite("voitureTC.txt");   
    sprites[DOWN]  = charger_sprite("voitureTD.txt");
    sprites[LEFT]  = charger_sprite("voitureTB.txt");
    sprites[RIGHT] = charger_sprite("voitureTA.txt");

    // 2. CONFIGURATION PARKING
    Parking p;
    InitParkingAuto(&p, &mapFixe); 

    if (p.NumberOfPlace == 0) {
        printf("Erreur : Aucun 'P' trouvé dans map.txt\n");
        return 1;
    }

    // 3. VARIABLES
    Car* voitureRoule = NULL;   
    Car* voitureAttente = NULL; 
    
    Road* cheminActuel = NULL;
    RoadSegment* etape = NULL;
    
    // Fermeture initiale
    GererBarriere(&mapFixe, false); 
    printf("\033[?25l"); 

    while(1) {
        
        // =========================================================
        // A. SPAWN (FILE D'ATTENTE)
        // =========================================================
        // On fait apparaître une voiture en attente même si une autre roule déjà !
        if (voitureAttente == NULL) {
            // On vérifie s'il reste de la place (en comptant celle qui roule comme future occupante)
            // Petite simplification : on regarde juste s'il y a une place libre
            if ((int)NearestPlace(&p, NULL) != -1) {
                voitureAttente = GenerateCar();
                // Position dans le sas
                voitureAttente->position->x = 3; 
                voitureAttente->position->y = 1; 
                *(voitureAttente->direction) = RIGHT; 
            }
        }

        // =========================================================
        // B. DÉPART (OUVERTURE BARRIÈRE)
        // =========================================================
        // Condition stricte : La route doit être libre (voitureRoule == NULL)
        if (voitureRoule == NULL && voitureAttente != NULL) {
            
            sleep(1); // Temps de pause avant ouverture

            // Animation Ouverture
            GererBarriere(&mapFixe, true);
            // On affiche l'ouverture
            rendre_frame(&mapFixe, voitureAttente, &sprites[*(voitureAttente->direction)]);
            printf("Ouverture barrière...\n");
            usleep(500000);

            // Transfert
            voitureRoule = voitureAttente;
            voitureAttente = NULL; // La place d'attente est libre pour une 3ème voiture !

            // Calcul chemin
            cheminActuel = PathSquare(&p, voitureRoule, &mapFixe);

            if (cheminActuel != NULL) {
                etape = cheminActuel->start;
            } else {
                printf("Erreur chemin.\n");
                RemoveCar(voitureRoule);
                voitureRoule = NULL;
            }
        }

        // =========================================================
        // C. NAVIGATION (AVEC DÉTECTION PARE-CHOCS)
        // =========================================================
        if (voitureRoule != NULL && etape != NULL) {
            
            // 1. Calcul du futur pare-chocs pour s'arrêter PILE devant le mur/P
            int nextX = etape->pos.x;
            int nextY = etape->pos.y;
            int frontX = nextX;
            int frontY = nextY;
            
            // On adapte selon la direction (longueur voiture = 5 environ)
            int carLen = 5; 
            switch(etape->direction) {
                case RIGHT: frontX = nextX + carLen; break; 
                case LEFT:  frontX = nextX; break;
                case DOWN:  frontY = nextY + carLen; break;
                case UP:    frontY = nextY; break;
            }

            // 2. Vérification : Est-ce qu'on touche le P ?
            char devant = mapFixe.grid[frontY][frontX];
            
            if (devant == 'P') {
                // STOP IMMÉDIAT !
                // On applique la dernière position valide
                *(voitureRoule->direction) = etape->direction;
                voitureRoule->position->x = nextX;
                voitureRoule->position->y = nextY;
                
                // On force la fin du trajet
                etape = NULL; 
            } 
            else {
                // Sinon on avance normalement
                *(voitureRoule->direction) = etape->direction;
                voitureRoule->position->x = nextX;
                voitureRoule->position->y = nextY;
                etape = etape->next;
            }

            // 3. Gestion Barrière (Fermeture après passage)
            if (voitureRoule->position->x > 9 && mapFixe.grid[BARRIERE_Y][BARRIERE_X_GAUCHE] == ' ') {
                GererBarriere(&mapFixe, false);
            }

            // 4. AFFICHAGE COMBINÉ (C'est ici qu'on voit les deux !)
            // A. On dessine la map + la voiture qui roule
            rendre_frame(&mapFixe, voitureRoule, &sprites[*(voitureRoule->direction)]);
            
            // B. On redessine par-dessus la voiture en attente (si elle existe)
            if (voitureAttente != NULL) {
                // Hack : on utilise un printf positionné pour dessiner la voiture d'attente
                // Car rendre_frame ne gère qu'une voiture à la fois.
                // On suppose qu'elle est en (3,1) et regarde à droite
                // Ajuste les coordonnées (+1 pour l'index terminal qui commence à 1)
                printf("\033[%d;%dH\033[33mO---O\033[0m", 2, 4); // Ligne 2 (Y=1+1), Col 4 (X=3+1)
                printf("\033[%d;%dH\033[33m| M |\033[0m", 3, 4);
                printf("\033[%d;%dH\033[33mO---O\033[0m", 4, 4);
            }

            usleep(100000); 
        }

        // =========================================================
        // D. STATIONNEMENT
        // =========================================================
        else if (voitureRoule != NULL && etape == NULL) {
            
            // Le pare-chocs a touché le P, on gare la voiture ici
            int placeIdx = (int)NearestPlace(&p, voitureRoule);

            if (placeIdx != -1) {
                p.TabParking[placeIdx].IsFree = false;
                p.TabParking[placeIdx].voitureGaree = voitureRoule;
                
                // On fige la voiture
                fixer_voiture_sur_map(&mapFixe, voitureRoule, &sprites[*(voitureRoule->direction)]);
                
                // Mise à jour visuelle (pour voir la voiture garée #)
                rendre_frame(&mapFixe, NULL, NULL); 
                
                // Si une voiture attendait, on la redessine par dessus
                if (voitureAttente != NULL) {
                     printf("\033[%d;%dH\033[33mO---O\033[0m", 2, 4);
                     printf("\033[%d;%dH\033[33m| M |\033[0m", 3, 4);
                     printf("\033[%d;%dH\033[33mO---O\033[0m", 4, 4);
                }
            }

            // Libération pour la suivante
            voitureRoule = NULL; 
            if (cheminActuel) { free(cheminActuel); cheminActuel = NULL; }

            // Sécurité fermeture
            GererBarriere(&mapFixe, false);
            sleep(1);
        }
    }
    return 0;
}