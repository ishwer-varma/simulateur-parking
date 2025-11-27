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

void rendre_frame(BufferMap *mapDeBase, Car *c, Sprite *visuelVoiture) {
    // 1. Copie du buffer
    char buffer[MAX_H][MAX_W];
    for(int i = 0; i < mapDeBase->height; i++) {
        strcpy(buffer[i], mapDeBase->grid[i]); 
    }

    // 2. Dessin de la voiture
    // Calcul de la position de la voiture pas terrible car emoji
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

bool IsPark(Car *c){
    return c->park;
} 

bool IsFree(PlaceParking *p) {
    return p->IsFree;
}

double NearestPlace(Parking *p, Car *c) {
    double minDistance = -1;
    int nearestIndex = -1;

    for (int i = 0; i < p->NumberOfPlace; i++) {
        PlaceParking place = p->TabParking[i];
        if (place.IsFree) {
            double dist = sqrt(pow(place.pos->x - c->position->x, 2) + pow(place.pos->y - c->position->y, 2));
            if (minDistance == -1 || dist < minDistance) {
                minDistance = dist;
                nearestIndex = i;
            }
        }
    }

    if (nearestIndex != -1) {
        return nearestIndex; // Retourne l'index de la place la plus proche
    } else {
        return -1; // Aucune place libre trouvée
    }
}


Road* PathSquare(Parking *p, Car *c, BufferMap *map) {
    // 1. TROUVER L'OBJECTIF
    // On récupère l'index de la place la plus proche
    int targetIndex = (int)NearestPlace(p, c);
    
    if (targetIndex == -1) {
        printf("Erreur : Aucune place libre trouvée !\n");
        return NULL;
    }

    Position targetPos = *(p->TabParking[targetIndex].pos);
    int startX = c->position->x;
    int startY = c->position->y;

    // Si on est déjà dessus, pas de chemin à faire
    if (startX == targetPos.x && startY == targetPos.y) return NULL;

    // 2. INITIALISATION DU BFS (Tableau de suivi)
    static PathNode history[MAX_H][MAX_W];
    
    // Reset du tableau visited
    for(int i=0; i<MAX_H; i++) {
        for(int j=0; j<MAX_W; j++) {
            history[i][j].visited = false;
        }
    }

    // File d'attente pour le BFS
    Point queue[MAX_H * MAX_W];
    int head = 0; // Lecture
    int tail = 0; // Écriture

    // Ajout du point de départ
    queue[tail++] = (Point){startX, startY};
    history[startY][startX].visited = true;

    bool found = false;

    // 3. EXPLORATION (BFS)
    while (head < tail) {
        Point current = queue[head++];

        // Victoire ?
        if (current.x == targetPos.x && current.y == targetPos.y) {
            found = true;
            break;
        }

        // Voisins : Haut, Bas, Gauche, Droite
        int dx[] = {0, 0, -1, 1};
        int dy[] = {-1, 1, 0, 0};
        Direction dirs[] = {UP, DOWN, LEFT, RIGHT};

        for (int i = 0; i < 4; i++) {
            int nx = current.x + dx[i];
            int ny = current.y + dy[i];

            // Vérifications : Limites + Visité + MUR
            if (nx >= 0 && nx < map->width && ny >= 0 && ny < map->height && 
                !history[ny][nx].visited) {
                
                // --- C'est ici qu'on utilise BufferMap (Cas 2) ---
                char cellule = map->grid[ny][nx];
                
                // Si c'est traversable (Route, Vide ou la Place cible elle-même)
                // Note: on autorise de marcher sur 'P'
                if (cellule != '#' && cellule != 0) { // Ajoute d'autres murs si besoin
                    history[ny][nx].visited = true;
                    history[ny][nx].dir = dirs[i]; // On note la direction prise
                    queue[tail++] = (Point){nx, ny};
                }
            }
        }
    }

    if (!found) {
        printf("Impossible de rejoindre la place (bloqué par des murs)\n");
        return NULL;
    }

    // 4. RECONSTRUCTION DU CHEMIN (Backtracking)
    Road *road = (Road*)malloc(sizeof(Road));
    road->start = NULL;
    road->end = NULL;
    road->length = 0;

    int currX = targetPos.x;
    int currY = targetPos.y;

    // On remonte du but vers le départ
    while (currX != startX || currY != startY) {
        Direction d = history[currY][currX].dir;

        // Création du segment
        RoadSegment *seg = (RoadSegment*)malloc(sizeof(RoadSegment));
        seg->pos = (Position){currX, currY};
        seg->direction = d;
        
        // Insertion en TÊTE (car on remonte à l'envers)
        seg->next = road->start;
        road->start = seg;
        if (road->end == NULL) road->end = seg;
        road->length++;

        // On recule (Inverse de la direction pour trouver le parent)
        switch(d) {
            case UP:    currY++; break; 
            case DOWN:  currY--; break;
            case LEFT:  currX++; break;
            case RIGHT: currX--; break;
        }
    }

    return road;
}

