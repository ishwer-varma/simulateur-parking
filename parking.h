#ifndef PARKING_H
#define PARKING_H

#include <stdlib.h>
#include <stdio.h>
#include <stdbool.h>
#include "car.h"  // On inclut car.h pour avoir Direction
#include "game.h" //On inclut game.h pour avoir Position

typedef struct {
    Barrier * next;
    
    int IdBarrier;
    bool IsOpen;
    Position position;
} Barrier;

typedef struct {
    int IdLed;
    Position *p;
    Color *c;
} Led;

typedef struct {
    int IdTicket;
    int Time;
} Ticket;

typedef struct {
    Barrier *firstBarrier;
    int EnterPositionX;    /* position de l'entrée */
    int EnterPositionY;
    int NumberOfCar;
    int NumberOfCarPark;
    int NumberOfPlace;
    int SpeedOfGame;
    int MapSizeX;
    int MapSizeY;
    int Balance;             /* solde du parking */
} Parking;

void DecreasePlaces(Parking *p);           /* diminuer le nombre de place */
void IncreasePlaces(Parking *p);           /* augmenter le nombre de place */
void initBarriers(Barrier firstBarrier)    /* Initialise toutes les barrières avec leur Id, leur position et leur status (fermé) */
void OpenBarrier(Barrier *b);              /* Ouvre graphiquement la barrière et met la variable open sur true */
void CloseBarrier(Barrier *b);  	   /* ferme graphiquement la barrière et met la variable open sur false */
void ChangeLed(Parking *p, Led *l);        /* changer la couleur de la led */
Ticket* CollectTicket(Car *c);             /* renvoie le ticket de la voiture */
int CalculateAmount(Ticket *t);            /* Renvoie le prix a payer et affiche le prix sur le lecteur */
void Payment(Ticket *t, int Price);        /* Récupère l'argent pour le mettre sur le solde du parking, remet le prix du lecteur à 0 et supprime le ticket */

#endif
