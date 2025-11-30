#include "game.h"
#include <math.h>

BufferMap charger_map(const char *nom_fichier){
    BufferMap bm;
    // Nettoyage buffer
    for(int i=0; i<MAX_H; i++) memset(bm.grid[i], 0, MAX_W);
    
    FILE *f = fopen(nom_fichier,"r");
    if (!f) { perror("Erreur map"); exit(1); }

    char ligne[1024];
    int i = 0;
    while(fgets(ligne, sizeof(ligne), f) && i < MAX_H) {
        // On nettoie les \n
        ligne[strcspn(ligne, "\r\n")] = 0;
        strcpy(bm.grid[i], ligne);
        i++;
    }
    bm.height = i;
    bm.width = MAX_W; 
    fclose(f);
    return bm;
}

Sprite charger_sprite(const char *filename) {
    Sprite s;
    memset(s.data, ' ', sizeof(s.data));
    s.width=0; s.height=0;
    FILE *f = fopen(filename, "r");
    if(f){
        char line[20];
        int i=0;
        while(fgets(line, sizeof(line), f) && i<5){
            line[strcspn(line, "\r\n")] = 0;
            strcpy(s.data[i], line);
            if((int)strlen(line) > s.width) s.width = strlen(line);
            i++;
        }
        s.height=i;
        fclose(f);
    }
    return s;
}

// game.c

void rendre_frame(BufferMap *mapDeBase, Car *c, Sprite *visuelVoiture) {
    // 1. Copie du buffer (Le décor de fond)
    char buffer[MAX_H][MAX_W];
    for(int i = 0; i < mapDeBase->height; i++) {
        strcpy(buffer[i], mapDeBase->grid[i]); 
    }

    // 2. Incrustation Voiture (SEULEMENT SI UNE VOITURE EXISTE)
    if (c != NULL && visuelVoiture != NULL) {
        int carX = c->position->x; 
        int carY = c->position->y;

        for (int i = 0; i < visuelVoiture->height; i++) {
            for (int j = 0; j < visuelVoiture->width; j++) {
                int destY = carY + i;
                int destX = carX + j;

                if (destY >= 0 && destY < mapDeBase->height && destX >= 0 && destX < MAX_W) {
                    if (visuelVoiture->data[i][j] != ' ') {
                        buffer[destY][destX] = visuelVoiture->data[i][j];
                    }
                }
            }
        }
    }

    // 3. Affichage
    printf("\033[H");
    for(int i = 0; i < mapDeBase->height; i++) {
        printf("%s\n", buffer[i]); 
    }
}

void fixer_voiture_sur_map(BufferMap *map, Car *c, Sprite *s) {
    // Version simple : on écrit des '#' (caractère simple)
    // Cela risque de laisser des morceaux d'emojis cassés autour
    int carX = c->position->x;
    int carY = c->position->y;

    for(int i = 0; i < s->height; i++) {
        for(int j = 0; j < s->width; j++) {
            if (s->data[i][j] != ' ') {
                map->grid[carY + i][carX + j] = '#'; 
            }
        }
    }
}

// game.c

void InitParkingAuto(Parking *p, BufferMap *map) {
    p->NumberOfPlace = 0;
    p->TabParking = NULL; // On commence vide

    // On parcourt toute la map
    for (int y = 0; y < map->height; y++) {
        for (int x = 0; x < map->width; x++) {
            
            // Si on trouve un 'P'
            if (map->grid[y][x] == 'P') {
                
                // 1. On augmente le compteur
                p->NumberOfPlace++;

                // 2. On agrandit le tableau dynamique (realloc)
                p->TabParking = (PlaceParking*)realloc(p->TabParking, sizeof(PlaceParking) * p->NumberOfPlace);

                // 3. On initialise la nouvelle place
                int index = p->NumberOfPlace - 1; // Dernière case
                p->TabParking[index].pos = (Position*)malloc(sizeof(Position));
                p->TabParking[index].pos->x = x; // Coordonnée EXACTE du fichier
                p->TabParking[index].pos->y = y;
                p->TabParking[index].IsFree = true;
                p->TabParking[index].voitureGaree = NULL;

                printf("Place détectée et ajoutée en (%d, %d)\n", x, y);
            }
        }
    }
}

bool IsPark(Car *c){
    return c->park;
} 

bool IsFree(PlaceParking *p) {
    return p->IsFree;
}

void GererBarriere(BufferMap *map, bool ouvrir) {
    char etat = ouvrir ? ' ' : '#'; // Espace si ouvert, # si fermé

    // On modifie les 4 blocs de la barrière
    map->grid[BARRIERE_Y][BARRIERE_X_GAUCHE] = etat;
    map->grid[BARRIERE_Y][BARRIERE_X_GAUCHE]  = etat;
    
    map->grid[BARRIERE_Y][BARRIERE_X_DROITE] = etat;
    map->grid[BARRIERE_Y][BARRIERE_X_DROITE]  = etat;
}


double NearestPlace(Parking *p, Car *c) {
    double minDistance = -1;
    int nearestIndex = -1;

    for (int i = 0; i < p->NumberOfPlace; i++) {
        PlaceParking place = p->TabParking[i];
        
        // On ne cherche que les places LIBRES
        if (place.IsFree) {
            
            // Si pas de voiture (c==NULL), on prend juste la première libre
            if (c == NULL) return (double)i;

            // Calcul distance (Pythagore)
            double dX = (double)(place.pos->x - c->position->x);
            double dY = (double)(place.pos->y - c->position->y);
            double dist = sqrt(dX*dX + dY*dY);

            if (minDistance == -1 || dist < minDistance) {
                minDistance = dist;
                nearestIndex = i;
            }
        }
    }
    return (double)nearestIndex;
}

bool EstCaseTraversable(char c) {
    return (c == ' ' || c == 'P');
}

Road* PathSquare(Parking *p, Car *c, BufferMap *map) {
    // 1. TROUVER L'OBJECTIF
    int targetIndex = (int)NearestPlace(p, c);
    
    if (targetIndex == -1) {
        printf("Pathfinding Info: Aucune place libre.\n");
        return NULL;
    }

    Position targetPos = *(p->TabParking[targetIndex].pos);
    int startX = c->position->x;
    int startY = c->position->y;

    // Petite optimisation : Si on est déjà très proche, on arrête
    if (abs(startX - targetPos.x) < 2 && abs(startY - targetPos.y) < 2) return NULL;

    // 2. INITIALISATION DU BFS
    static PathNode history[MAX_H][MAX_W];
    
    // Reset complet (Important !)
    for(int i=0; i<MAX_H; i++) {
        for(int j=0; j<MAX_W; j++) {
            history[i][j].visited = false;
        }
    }

    Point queue[MAX_H * MAX_W];
    int head = 0; 
    int tail = 0; 

    // Ajout départ
    queue[tail++] = (Point){startX, startY};
    history[startY][startX].visited = true;

    bool found = false;

    // 3. EXPLORATION
    while (head < tail) {
        Point current = queue[head++];

        // A-t-on atteint la cible ?
        if (current.x == targetPos.x && current.y == targetPos.y) {
            found = true;
            break;
        }

        // Voisins
        int dx[] = {0, 0, -1, 1};
        int dy[] = {-1, 1, 0, 0};
        Direction dirs[] = {UP, DOWN, LEFT, RIGHT};

        for (int i = 0; i < 4; i++) {
            int nx = current.x + dx[i];
            int ny = current.y + dy[i];

            if (nx >= 0 && nx < map->width && ny >= 0 && ny < map->height && 
                !history[ny][nx].visited) {
                
                char cellule = map->grid[ny][nx];
                
                // --- CORRECTION 3 : Utilisation de la fonction sûre ---
                // On vérifie si la case est traversable OU si c'est la cible exacte
                bool estCible = (nx == targetPos.x && ny == targetPos.y);
                
                if (EstCaseTraversable(cellule) || estCible) { 
                    history[ny][nx].visited = true;
                    history[ny][nx].dir = dirs[i]; 
                    queue[tail++] = (Point){nx, ny};
                }
            }
        }
    }

    if (!found) {
        // Optionnel : Debug pour savoir pourquoi ça échoue
        // printf("BFS Echec: Impossible d'aller de (%d,%d) vers (%d,%d)\n", startX, startY, targetPos.x, targetPos.y);
        return NULL;
    }

    // 4. RECONSTRUCTION (Identique à ton code)
    Road *road = (Road*)malloc(sizeof(Road));
    road->start = NULL; road->end = NULL; road->length = 0;

    int currX = targetPos.x;
    int currY = targetPos.y;

    while (currX != startX || currY != startY) {
        Direction d = history[currY][currX].dir;

        RoadSegment *seg = (RoadSegment*)malloc(sizeof(RoadSegment));
        seg->pos = (Position){currX, currY};
        seg->direction = d;
        
        seg->next = road->start;
        road->start = seg;
        if (road->end == NULL) road->end = seg;
        road->length++;

        switch(d) {
            case UP:    currY++; break; 
            case DOWN:  currY--; break;
            case LEFT:  currX++; break;
            case RIGHT: currX--; break;
        }
    }

    return road;
}
