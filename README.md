<div align="center">

# 🐜 Colonie de Fourmis — Simulation en C++

![C++17](https://img.shields.io/badge/C%2B%2B-17-00599C?style=for-the-badge&logo=cplusplus&logoColor=white)
![SFML](https://img.shields.io/badge/SFML-2%20%26%203-8CC445?style=for-the-badge&logo=sfml&logoColor=white)
![Gnuplot](https://img.shields.io/badge/Gnuplot-Graphiques-orange?style=for-the-badge)
![ENSICAEN](https://img.shields.io/badge/ENSICAEN-TP%20C%2B%2B%20S8-1E3A8A?style=for-the-badge)

**Simulation multi-agents d'une colonie de fourmis sur grille 2D avec phéromones, exploration, récolte, défense contre des fourmis esclavagistes, rendu temps réel SFML et analyse graphique Gnuplot.**

[Aperçu visuel](#-aperçu-visuel) • [À propos](#-à-propos-du-projet) • [Compilation & lancement](#-compilation--lancement) • [Légende & rôles](#-rôles-et-légende-des-couleurs) • [Architecture](#-architecture--conception)

</div>

---

## 📖 À propos du projet

Ce projet a initialement été commencé dans le cadre d'un **TP de C++ en S8 à l'ENSICAEN**, réalisé en binôme par **BAIROUNE Mouhssine** et **QACH Yahya**.

J'ai ensuite **continué à le travailler et à l'améliorer** après le TP afin d'en faire un projet plus robuste, portable et agréable à utiliser :
- compatibilité **SFML 2 et SFML 3** avec détection automatique dans le `Makefile` ;
- passage à un générateur aléatoire moderne (`std::mt19937`) pour une **reproductibilité exacte** entre systèmes (`--seed`) ;
- corrections de logique (récupération de la nourriture lors de l'extension du nid, suivi des larves volées, validation stricte des options CLI) ;
- optimisations mémoire (nettoyage en place des fourmis mortes, pré-allocation des vecteurs de voisinage) ;
- ajout d'une **suite de tests unitaires** (`make test`) et amélioration du mode graphique (notification de fin, relance à chaud avec `R`).

---

## 🖼️ Aperçu visuel

Exécution reproductible avec `./simulation_executable --gui --seed 37` (colonie survivant 10 ans, ~730 individus, exploitation des gros stocks en bordure) :

<table>
  <tr>
    <td align="center" width="50%">
      <img src="docs/simulation_gui.png" alt="Rendu temps reel SFML" />
      <br />
      <sub><b>Mode temps réel (<code>--gui</code>, Jour 2291)</b> — Autoroute de phéromones bleu → rouge entre le nid (centre) et un gros stock de nourriture, avec ouvrières chargées (vert), soldats (rouge), éclaireurs (cyan) et esclavagiste (magenta).</sub>
    </td>
    <td align="center" width="50%">
      <img src="docs/heatmap.png" alt="Heatmap des pheromones cumulees" />
      <br />
      <sub><b>Heatmap des phéromones cumulées (<code>make plot</code>)</b> — Échelle logarithmique sur 10 ans mettant en évidence les axes principaux empruntés vers les sources de nourriture.</sub>
    </td>
  </tr>
</table>

<p align="center">
  <img src="docs/evolution.png" alt="Evolution de la population et du stock de nourriture" width="95%" />
  <br />
  <sub><b>Évolution démographique et stock de nourriture sur 10 ans (87 600 tours)</b> — Croissance puis stabilisation de la colonie autour de 730 fourmis, avec accumulation du stock dès l'exploitation des réserves majeures.</sub>
</p>

---

## 🚀 Compilation & lancement

### Prérequis
- Compilateur C++17 (`g++`) et `make`
- **Optionnel** : `libsfml-dev` (SFML 2.x ou 3.x) pour la fenêtre temps réel `--gui`
- **Optionnel** : `gnuplot` pour générer `evolution.png` et `heatmap.png`

### Commandes principales

```bash
make                                    # compile ./simulation_executable (détecte SFML 2 ou 3)
make SFML=0                             # compile sans SFML (mode console uniquement)
make test                               # compile et exécute les tests unitaires

./simulation_executable --seed 37       # simulation rapide en console -> evolution.txt + pheromones.dat
./simulation_executable --gui --seed 37 # simulation avec fenêtre SFML
make plot                               # génère evolution.png et heatmap.png via gnuplot
make clean                              # supprime binaires et fichiers générés
```

### Options en ligne de commande

| Option | Description | Valeur par défaut |
|---|---|---|
| `--gui` | Ouvre la fenêtre SFML temps réel | Désactivé (mode console) |
| `--tours N` | Nombre maximal de tours simulés (1 tour = 1 heure) | `87600` (10 ans) |
| `--seed N` | Graine du générateur aléatoire (`std::mt19937`) | `0` (aléatoire) |
| `--help`, `-h` | Affiche l'aide | — |

### Contrôles clavier (mode `--gui`)

| Touche | Action |
|---|---|
| `Espace` | Mettre en pause / reprendre |
| `+` ou `Flèche Haut` | Accélérer la simulation |
| `-` ou `Flèche Bas` | Ralentir la simulation |
| `R` | Relancer une nouvelle simulation (nouvelle graine) |
| `Q` ou `Échap` | Quitter |

> Tous les paramètres de la simulation (taille de la grille, nourriture, phéromones, probabilités de naissance, affichage) sont centralisés dans [`include/Config.hpp`](include/Config.hpp).

---

## 🎨 Rôles et légende des couleurs

### Terrain

| Aperçu | Élément | RGB |
|:---:|---|---|
| ⬛ | Case inexplorée | `(18, 18, 22)` |
| ▪️ | Case explorée | `(42, 42, 50)` |
| ⬜ | Obstacle (blocs de 1 à 6 cases, 30 % de la carte) | `(90, 90, 95)` |
| 🟫 | Colonie (nid, s'étend avec la population) | `(150, 95, 45)` |
| 🟩 | Stock de nourriture (petits stocks de 10 & 2 gros stocks de 100 000) | `(40, 210, 70)` |
| 🟦➡️🟥 | Phéromones (dégradé bleu → rouge selon l'intensité) | `(40, 60, 220)` → `(255, 0, 0)` |

### Fourmis

| Aperçu | Caste / État | Comportement | RGB |
|:---:|---|---|---|
| 🟨 | **Reine** | Pond 2 fourmis/jour au nid (durée de vie : 10 ans) | `(255, 235, 40)` |
| 🟧 | **Ouvrière** (mineure / en recherche) | Reste au nid 15 j, puis suit les phéromones et cherche la nourriture | `(255, 215, 160)` / `(255, 165, 50)` |
| 🟢 | **Ouvrière chargée** | Rapporte la nourriture au nid en déposant une piste de phéromones | `(140, 255, 90)` |
| 🟦 | **Éclaireur** (mineur / en exploration) | Repousse la frontière des cases explorées jusqu'aux bordures | `(160, 235, 255)` / `(50, 210, 255)` |
| 🟥 | **Soldat** | Patrouille, élimine les esclavagistes et revient au centre tous les 100 j | `(240, 60, 60)` |
| 🟪 | **Esclavagiste** (ennemi) | Apparaît dans un coin, infiltre le nid, agresse la reine et vole des larves | `(220, 40, 220)` |

---

## 🧩 Architecture & conception

```mermaid
classDiagram
    Fourmi <|-- Reine
    Fourmi <|-- Ouvriere
    Fourmi <|-- Eclaireur
    Fourmi <|-- Soldat
    Fourmi <|-- Esclavagiste
    Simulation *-- Grille
    Simulation *-- Fourmi : colonie
    Simulation *-- Esclavagiste : ennemis
    Affichage ..> Simulation : lecture seule
```

Voir [`Concepts.md`](Concepts.md) pour les diagrammes UML complets (classes, séquence, machines à états) et la justification détaillée des choix techniques (grille 1D contiguë, liste de cases actives pour les phéromones, connectivité BFS, découplage moteur/affichage).

### Structure du dépôt

```text
├── Makefile                 # Compilation (SFML 2/3), tests unitaires et graphiques
├── plot.gp                  # Script Gnuplot (evolution.png + heatmap.png)
├── README.md                # Présentation du projet
├── Concepts.md              # Diagrammes UML et choix de conception
├── docs/                    # Captures et graphiques d'exemple
├── include/                 # En-têtes (.hpp)
│   ├── Config.hpp           # Constantes, Position et générateur aléatoire (mt19937)
│   ├── Grille.hpp           # Terrain, obstacles, nourriture et phéromones
│   ├── Fourmis.hpp          # Hiérarchie polymorphe Fourmi
│   ├── Simulation.hpp       # Boucle principale, cycle journalier et export des logs
│   └── Affichage.hpp        # Fenêtre SFML (compatible SFML 2 & 3, optionnelle)
├── src/                     # Implémentations (.cpp)
│   ├── Grille.cpp
│   ├── Fourmis.cpp
│   ├── Simulation.cpp
│   ├── Affichage.cpp
│   └── main.cpp             # Point d'entrée et parsing CLI
└── tests/
    └── test_simulation.cpp  # Tests unitaires (grille, phéromones, invariants, seed)
```

---

<details>
<summary><b>📚 Concepts C++ mis en œuvre (35 / 39 — ~90 %)</b></summary>

<br />

| État | Concept |
|---|---|
| ✅ | Surcharge des fonctions |
| ✅ | Entrées / Sorties |
| ✅ | Références |
| ✅ | Constance |
| ✅ | Opérateur de résolution de portée |
| ✅ | Espaces de noms |
| ✅ | Fichiers d'en-têtes et espaces de noms |
| ✅ | Portée |
| ✅ | Gestion mémoire : Allocation |
| ✅ | Gestion mémoire : Libération |
| ✅ | Classes et objets |
| ✅ | Membres & partage |
| ✅ | Accès aux membres & portée |
| ✅ | Membres & protection |
| ✅ | Fonction membre : accès & pointeur `this` |
| ✅ | Membres amis : `friend` |
| ✅ | Constructeur |
| ✅ | Destructeur |
| ✅ | Surcharge d'opérateurs |
| ✅ | Conversion utilisateur |
| ✅ | Fonctions amies vs fonctions membres |
| ✅ | Fonctions `inline` |
| ⬜ | Constructeur, initialisation, affectation |
| ⬜ | Constructeur, initialisation, affectation et allocation dynamique |
| ✅ | Classes dérivées – Héritage simple |
| ✅ | Héritage et constructeur |
| ✅ | Conversion classes de base <-> classes dérivées |
| ✅ | Dérivation et protection |
| ✅ | Vers le polymorphisme |
| ✅ | Liaison retardée, fonctions virtuelles |
| ✅ | Classes abstraites et fonctions virtuelles pures |
| ✅ | Type des objets et conversion explicite |
| ⬜ | Héritage multiple |
| ✅ | Généricité : Patrons de fonction |
| ⬜ | Généricité : Patrons de classe |
| ✅ | Flots, Entrées / Sorties, Fichiers |
| ✅ | La Standard Template Library (STL) |
| ✅ | Programmation défensive – Assertions |
| ✅ | Programmation défensive – Exceptions |

**Pourquoi les 4 points non cochés ont été omis :**
- **Constructeur/affectation & allocation dynamique manuelle** : la STL (`std::vector`, `std::unique_ptr`) applique la règle de zéro et gère la mémoire automatiquement (RAII).
- **Héritage multiple** : la hiérarchie simple autour de `Fourmi` suffit à tous les rôles sans complexité inutile.
- **Patron de classe** : `std::vector<Case>` suffit directement dans `Grille` sans réinventer un conteneur.

</details>
