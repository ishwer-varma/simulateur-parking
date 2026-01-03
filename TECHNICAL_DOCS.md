# Documentation Technique - Parking Simulator 2025

Cette documentation détaille les fonctions les plus complexes du projet afin de faciliter la maintenance et la compréhension du code.

## Architecture Générale

Le projet est divisé en trois modules principaux :
*   `main.c` : Point d'entrée, boucle de jeu.
*   `render.c` : Affichage graphique (Raylib).
*   `simulation.c` : Logique métier (IA des véhicules, gestion des places, collisions).

---

## Module Simulation (`src/simulation.c`)

C'est ici que réside la complexité du projet. Le système repose sur une machine à états finis (FSM) pour chaque véhicule.

### 1. `UpdateSimulation`
**Rôle** : Fonction principale de mise à jour, appelée à chaque frame.
**Complexité** : Élevée (Gestion d'états, boucles imbriquées implicites, gestion globale).

*   **Spawning (Apparition)** : Gère le timer d'apparition des véhicules. Vérifie si l'entrée est dégagée avant de faire apparaître un nouveau véhicule (`SpawnVehicle`) pour éviter les chevauchements initiaux.
*   **Barrières** : Met à jour les timers des barrières (entrée/sortie) pour les refermer automatiquement après un délai.
*   **Boucle Véhicules** : Itère sur la liste chaînée des véhicules (`p->vehicles`). Pour chaque véhicule, exécute la logique de sa FSM.
*   **Gestion des États** :
    *   `STATE_DRIVING_TO_GATE` : Approche de la barrière.
    *   `STATE_WAITING_GATE` : Attente prise ticket, déclenche l'ouverture barrière et l'allocation de place via `FindFreeSpot`.
    *   `STATE_FINDING_SPOT` : Navigation vers la place allouée. Utilise `SimVector2ManhattanMove`.
    *   `STATE_PARKING` / `STATE_PARKED` : Garé. Attend la fin du temps de stationnement.
    *   `STATE_DRIVING_TO_EXIT` / `STATE_PAYING` : Processus de sortie similaire à l'entrée.
    *   `STATE_GONE` : Suppression du véhicule de la mémoire.
*   **Collision & Mouvement** : Calcule le déplacement souhaité, puis vérifie les collisions via `IsBlocked`. Si bloqué, incrémente un timer (`blockedTimer`) qui force le véhicule à sortir "en fantôme" (`forceExit`) après un délai pour éviter les blocages éternels (deadlocks).

### 2. `SimVector2ManhattanMove`
**Rôle** : Calcule le mouvement d'un véhicule en suivant des axes orthogonaux (X puis Y, ou inversement).
**Complexité** : Moyenne (Logique de déplacement contraint).

Contrairement à un mouvement direct (vol d'oiseau), cette fonction force les véhicules à se déplacer comme dans une grille (rues).
*   Essaie de réduire la distance sur un axe prioritaire (X ou Y selon le paramètre `xFirst`).
*   Si l'axe prioritaire est aligné (différence < 1.0f), passe au second axe.
*   Cela crée un mouvement "robotique" mais plus réaliste pour un parking organisé en allées.

### 3. `IsBlocked`
**Rôle** : Détecte si un véhicule ne peut pas avancer à cause d'un obstacle devant lui.
**Complexité** : Moyenne (Mathématiques vectorielles).

*   Parcourt tous les autres véhicules.
*   Calcule la distance (`dist`) vers chaque voisin.
*   Si un voisin est proche (`< safeDist`), vérifie s'il est **devant** via un produit scalaire (`dot product`).
*   Vérifie aussi s'il est dans le "couloir" de circulation via une distance latérale (produit vectoriel 2D simplifié).
*   Retourne `true` si un obstacle est détecté, empêchant le mouvement dans `UpdateSimulation`.

### 4. `FindFreeSpot`
**Rôle** : Trouve la place libre la plus proche.
**Complexité** : Faible (Algorithme de recherche simple).

*   Parcourt le tableau des places (`p->spots`).
*   Sélectionne la place non occupée et non réservée la plus proche du véhicule (distance de Manhattan pour privilégier les chemins logiques).

---

## Module Rendu (`src/render.c`)

### 1. `DrawParkingLot`
**Rôle** : Affiche tout l'environnement.
**Complexité** : Moyenne (Beaucoup de primitives graphiques).

*   **Places** : Affiche les rectangles et change la couleur (Vert/Rouge) selon l'état.
*   **Barrières** : Logique d'animation visuelle. Calcule un `openPct` (pourcentage d'ouverture) basé sur le timer de la barrière pour interpoler la position de la barrière (animation de glissement). Utilise un "masque" (rectangle gris par-dessus) pour donner l'illusion que la barrière rentre dans le mur.
*   **Véhicules** : Affiche chaque véhicule avec une couleur et une orientation simplifiée (Nord/Sud/Est/Ouest). Affiche aussi un texte de debug (état FSM) au-dessus de chaque voiture.

---

## Structures de Données (`include/simulation.h`)

*   **Vehicle** : Liste chaînée. Contient tout l'état de l'agent (position, target, state, timers, pointeur vers le suivant).
*   **Spot** : Tableau. État statique des places (occupé/libre, ID).
*   **Parking** : État global (liste des véhicules, tableau des places, état des barrières).

---

## Fichiers En-tête (.h)

Voici le détail de structures et des prototypes exposés.

### `include/types.h`
Ce fichier est le cœur des définitions de données. Il contient les `enum` et `struct` partagés.

```c
typedef enum {
    STATE_SPAWNING,
    STATE_DRIVING_TO_GATE,
    STATE_WAITING_GATE,
    STATE_WAITING_OPEN,
    STATE_FINDING_SPOT,
    STATE_PARKING,
    STATE_PARKED,
    STATE_UNPARKING, // Non utilisé actuellement
    STATE_DRIVING_TO_EXIT,
    STATE_PAYING,
    STATE_EXITING,
    STATE_GONE
} VehicleState;

typedef struct Vehicle {
    int id;
    Vector2 position;
    Vector2 target;     // Prochaine cible intermédiaire
    int targetSpotId;   // ID de la place assignée (-1 si aucune)
    
    float speed;
    Direction dir;
    VehicleType type;   // CAR ou TRUCK ou MOTORCYCLE
    Color color;
    
    VehicleState state; // État courant de la FSM
    float stateTimer;   // Timer générique (attente, durée parking, etc.)
    float parkDuration; // Durée souhaitée de stationnement
    float blockedTimer; // Temps passé bloqué (pour le débrayage)
    bool forceExit;     // Mode fantôme pour sortir si bloqué
    
    struct Vehicle* next; // Liste chaînée
} Vehicle;

typedef struct Parking {
    int width, height;
    Spot* spots;        // Tableau dynamique
    int spotCount;
    
    Barrier entryBarrier;
    Barrier exitBarrier;
    
    int carsParkedToday;
    float revenue;
    
    Vehicle* vehicles;  // Tête de la liste chaînée

    int mode;           // 0=CHAOS, 1=SAFE
    float spawnRate;
    float safeDistMult; // Facteur de sécurité pour la distance de sécurité
} Parking;
```

### `include/simulation.h`
Expose les fonctions de gestion de la logique.
*   `void InitSimulation(Parking* parking, int mode)` : Initialise la map et les constantes.
*   `void UpdateSimulation(Parking* parking, float dt)` : Boucle principale de simulation.
*   `void SpawnVehicle(Parking* parking)` : Crée un nouveau véhicule.
*   `void CloseSimulation(Parking* parking)` : Libère la mémoire (mallocs).

### `include/render.h`
Expose les fonctions de dessin.
*   `void DrawParkingLot(Parking* parking)` : Dessine le sol, les places, les barrières et les véhicules.
*   `void DrawUI(Parking* parking)` : Dessine l'interface utilisateur en haut (FPS, Stats).
*   `void DrawMenu()` : Dessine l'écran titre.

