# Colonie de Fourmis

Simulation  d'une colonie de fourmis en C++.

### Membres du binôme : QACH Yahya - BAIROUNE Mouhssine

Voir [Concepts.md](Concepts.md) pour les diagrammes (classes, sequence, etats) et les choix de conception.

## Compilation & lancement

```bash
make                          # compile ./simulation_executable (detecte SFML 2 ou 3 automatiquement)
make SFML=0                   # compile sans SFML
make test                     # compile et lance les tests unitaires

./simulation_executable       # simulation rapide en console -> evolution.txt + pheromones.dat
./simulation_executable --gui --seed 37 # simulation avec fenetre SFML (colonie viable sur 10 ans)
make plot                     # genere evolution.png et heatmap.png (gnuplot)
```

### Options

- `--gui` : ouvre la fenetre SFML (`Espace` pause, `+`/`-` ou `Haut`/`Bas` vitesse, `R` relancer, `Q`/`Echap` quitter)
- `--tours N` : limite de tours (defaut : 87600 = 10 ans)
- `--seed N` : graine aleatoire (defaut : aleatoire)
- `--help` : affiche l'aide

### Modifier les parametres

Tous les parametres (taille de la grille, nourriture, pheromones, probabilites, affichage) sont regroupes dans `include/Config.hpp`.

## Legende des couleurs (mode `--gui`)

### Terrain

| Element | Couleur | RGB |
|---|---|---|
| Case inexploree | Noir / gris tres fonce | `(18, 18, 22)` |
| Case exploree | Gris fonce | `(42, 42, 50)` |
| Obstacle | Gris moyen | `(90, 90, 95)` |
| Colonie (nid) | Marron | `(150, 95, 45)` |
| Stock de nourriture | Vert | `(40, 210, 70)` |
| Pheromones | Degrade bleu -> rouge | `(40, 60, 220)` -> `(255, 0, 0)` |

### Fourmis

| Fourmi / Etat | Couleur | RGB |
|---|---|---|
| Reine (toujours affichee au-dessus) | Jaune vif | `(255, 235, 40)` |
| Ouvriere mineure (< 15 jours, dans le nid) | Peche / orange clair | `(255, 215, 160)` |
| Ouvriere majeure (en recherche) | Orange | `(255, 165, 50)` |
| Ouvriere majeure (porte de la nourriture) | Vert clair | `(140, 255, 90)` |
| Eclaireur mineur (< 2 jours, dans le nid) | Bleu glacier / cyan clair | `(160, 235, 255)` |
| Eclaireur majeur (en exploration) | Cyan | `(50, 210, 255)` |
| Soldat | Rouge | `(240, 60, 60)` |
| Esclavagiste (ennemi) | Magenta | `(220, 40, 220)` |

## Apercu des resultats (`--seed 37`)

![Evolution de la population et du stock de nourriture](docs/evolution.png)

![Heatmap des pheromones cumulees](docs/heatmap.png)

## Structure

```
├── Makefile
├── plot.gp
├── README.md
├── Concepts.md          # Diagrammes UML et choix de conception
├── docs/                # Exemples de graphiques generes
├── include/             # En-tetes (.hpp)
│   ├── Config.hpp       # Constantes, Position et utilitaires aleatoires
│   ├── Grille.hpp       # Terrain, obstacles, nourriture, pheromones
│   ├── Fourmis.hpp      # Hierarchie Fourmi (Reine, Ouvriere, Eclaireur, Soldat, Esclavagiste)
│   ├── Simulation.hpp   # Boucle principale et export evolution.txt
│   └── Affichage.hpp    # Fenetre SFML minimale (optionnelle)
├── src/                 # Implementations (.cpp)
│   ├── Grille.cpp
│   ├── Fourmis.cpp
│   ├── Simulation.cpp
│   ├── Affichage.cpp
│   └── main.cpp         # Point d'entree
└── tests/
    └── test_simulation.cpp # Tests unitaires
```

## Concepts C++ (35 / 39 — ~90 %)

| Etat | Concept |
|---|---|
| X | Surcharge des fonctions |
| X | Entrées / Sorties |
| X | Références |
| X | Constance |
| X | Opérateur de résolution de portée |
| X | Espaces de noms |
| X | Fichiers d'en-têtes et espaces de noms |
| X | Portée |
| X | Gestion mémoire : Allocation |
| X | Gestion mémoire : Libération |
| X | Classes et objets |
| X | Membres & partage |
| X | Accès aux membres & portée |
| X | Membres & protection |
| X | Fonction membre : accès & pointeur `this` |
| X | Membres amis : `friend` |
| X | Constructeur |
| X | Destructeur |
| X | Surcharge d'opérateurs |
| X | Conversion utilisateur |
| X | Fonctions amies vs fonctions membres |
| X | Fonctions `inline` |
|  | Constructeur, initialisation, affectation |
|  | Constructeur, initialisation, affectation et allocation dynamique |
| X | Classes dérivées – Héritage simple |
| X | Héritage et constructeur |
| X | Conversion classes de base <-> classes dérivées |
| X | Dérivation et protection |
| X | Vers le polymorphisme |
| X | Liaison retardée, fonctions virtuelles |
| X | Classes abstraites et fonctions virtuelles pures |
| X | Type des objets et conversion explicite |
|  | Héritage multiple |
| X | Généricité : Patrons de fonction |
|  | Généricité : Patrons de classe |
| X | Flots, Entrées / Sorties, Fichiers |
| X | La Standard Template Library (STL) |
| X | Programmation défensive – Assertions |
| X | Programmation défensive – Exceptions |

**Pourquoi les 4 points non cochés ont été omis :**
- **Constructeur/affectation & allocation dynamique manuelle** : la STL (`std::vector`, `std::unique_ptr`) applique la règle de zéro et gère la mémoire automatiquement (RAII).
- **Héritage multiple** : la hiérarchie simple autour de `Fourmi` suffit à tous les rôles sans complexité inutile.
- **Patron de classe** : `std::vector<Case>` suffit directement dans `Grille` sans réinventer un conteneur.
