# Conception et Architecture 

Ce document presente la structure objet, la dynamique d'execution, les machines a etats et les choix de conception du projet

---

## 1. Diagramme des classes

```mermaid
classDiagram
    class Position {
        +int x
        +int y
        +operator==(o) bool
        +dist2(o) int
    }

    class Case {
        +TypeCase type
        +double nourriture
        +double pheromones
        +bool exploree
        +int nbColonie
        +int nbEsclav
        +capacite() int
        +peutEntrer() bool
    }

    class Grille {
        -int largeur_
        -int hauteur_
        -vector~Case~ cases_
        -vector~Position~ colonie_
        -vector~int~ pheroActives_
        -vector~bool~ estActive_
        +generer()
        +etendreColonie(tailleCible)
        +deposerPheromones(p, q)
        +majPheromones()
        +preleverNourriture(p, q) double
        +voisins4(p) vector~Position~
        +voisins8(p) vector~Position~
    }

    class Fourmi {
        <<abstract>>
        #Position pos_
        #int age_
        #int dureeVie_
        #bool vivante_
        #vector~Position~ chemin_
        +vieillir(sim)
        +mourir(sim)
        +type()* TypeFourmi
        +estMajeure() bool
        +estEnnemie() bool
        +agir(sim)*
        +retourCentre()
        #deplacerVers(sim, dest) bool
        #pasVers(sim, cible, exploreSeulement) bool
        #revenirEnArriere(sim) bool
    }

    class Reine {
        -bool agressee_
        -bool premiereNaissance_
        +marquerAgressee()
        +estAgressee() bool
    }

    class Ouvriere {
        -bool porteNourriture_
        -double reservePhero_
        -int dirX_
        -int dirY_
        +agir(sim)
        +mourir(sim)
    }

    class Eclaireur {
        +estMajeure() bool
        +agir(sim)
    }

    class Soldat {
        -bool retourEnCours_
        +agir(sim)
        +retourCentre()
    }

    class Esclavagiste {
        -Position coinDepart_
        -int larves_
        -int joursSansManger_
        -bool retour_
        +agir(sim)
        +nourrir(sim)
    }

    class Simulation {
        -Grille grille_
        -vector~unique_ptr~Fourmi~~ colonie_
        -vector~unique_ptr~Esclavagiste~~ esclavagistes_
        -Reine* reine_
        -int tour_
        -double nourriture_
        -ofstream log_
        +avancerTour() bool
        +deposerNourriture(q)
        +consommerNourriture(q) bool
        +tuerUneEsclavagiste(p)
        +signalerAgressionReine()
    }

    class Affichage {
        -unique_ptr~RenderWindow~ fenetre_
        -Image image_
        -Texture texture_
        -Sprite sprite_
        -int toursParPas_
        -int delaiMs_
        -bool enPause_
        +ouvrir(sim) bool
        +gererEvenements()
        +pretPourAvancer() bool
        +dessiner(sim)
    }

    Grille *-- Case : contient
    Simulation *-- Grille : possede
    Simulation *-- Fourmi : colonie_
    Simulation *-- Esclavagiste : esclavagistes_
    Simulation --> Reine : observe (reine_)

    Fourmi <|-- Reine
    Fourmi <|-- Ouvriere
    Fourmi <|-- Eclaireur
    Fourmi <|-- Soldat
    Fourmi <|-- Esclavagiste

    Fourmi ..> Simulation : agit sur
    Affichage ..> Simulation : observe en lecture seule
```

---

## 2. Diagramme de sequence (un pas de simulation en mode GUI)

```mermaid
sequenceDiagram
    participant Main as main()
    participant UI as Affichage
    participant Sim as Simulation
    participant Ant as Fourmis (colonie / esclav.)
    participant Grid as Grille

    Main->>UI: gererEvenements()
    Main->>UI: pretPourAvancer()
    alt delai ecoule et hors pause
        loop k = 0 .. toursParPas() - 1
            Main->>Sim: avancerTour()
            Sim->>Ant: agir(sim) et vieillir(sim)
            Ant->>Grid: deplacerVers / deposerPheromones / preleverNourriture
            Sim->>Grid: majPheromones()
            opt tour % 24 == 0 (fin de journee)
                Sim->>Sim: nourrirColonie() et nourrirEsclavagistes()
                Sim->>Sim: genererNaissances()
                Sim->>Grid: etendreColonie(casesRequises)
            end
            Sim->>Sim: nettoyerMorts()
            Sim->>Sim: ecrireLog() (evolution.txt)
            Sim->>Sim: verifierConditionsArret()
        end
    end
    Main->>UI: dessiner(sim)
    UI->>Grid: lecture des cases (const)
    UI->>Sim: lecture des fourmis (const)
```

---

## 3. Diagrammes d'etats

### Cycle comportemental d'une `Ouvriere`

```mermaid
stateDiagram-v2
    [*] --> Mineure : Naissance dans la colonie
    Mineure --> Recherche : Age >= 15 jours (360 h)
    Recherche --> RetourNid : Trouve et ramasse 1 unite de nourriture
    RetourNid --> Recherche : Entre sur une case colonie (livre + recharge pheromones)
    Mineure --> Morte : Age >= 1 an ou famine
    Recherche --> Morte : Age >= 1 an ou famine
    RetourNid --> Morte : Age >= 1 an ou famine (depose la nourriture au sol)
    Morte --> [*]
```

### Cycle comportemental d'une `Esclavagiste`

```mermaid
stateDiagram-v2
    [*] --> Infiltration : Apparition dans un des 4 coins
    Infiltration --> Fuite : Atteint la colonie (agresse la reine + vole 2 larves)
    Fuite --> Sortie : Rejoint un coin (larves perdues)
    Infiltration --> Morte : Tuee par un soldat / 10 j de jeune / vieillesse
    Fuite --> Morte : Tuee par un soldat (larves recuperees) / jeune / vieillesse
    Sortie --> [*]
    Morte --> [*]
```

### Cycle comportemental d'un `Soldat`

```mermaid
stateDiagram-v2
    [*] --> Patrouille : Naissance
    Patrouille --> Combat : Esclavagiste sur la meme case ou voisine
    Combat --> Patrouille : Tue au plus 1 esclavagiste par tour
    Patrouille --> RetourCentre : Tous les 100 jours (2400 h)
    RetourCentre --> Patrouille : Arrive au centre ou sur la colonie
    Patrouille --> Morte : Age >= 1 an ou famine
    RetourCentre --> Morte : Age >= 1 an ou famine
    Morte --> [*]
```

---

## 4. Choix de conception et justifications

### Separation `include/` et `src/` + `Config.hpp` unique
- **Choix** : 5 fichiers `.hpp` dans `include/`, 5 `.cpp` dans `src/`, et toutes les constantes de simulation regroupees dans le namespace `cfg` de `include/Config.hpp`.
- **Pourquoi** : evite un parseur de fichier `.cfg` complexe tout en rendant tous les parametres modifiables en un seul endroit, et garde un `Makefile` de 24 lignes lisible d'un coup d'oeil.

### Grille 1D contigue (`std::vector<Case>`)
- **Choix** : stocker les `largeur * hauteur` cases dans un seul `std::vector<Case>` indexe par `y * largeur + x` plutot qu'un `vector<vector<Case>>` ou un pointeur brut `new[]`.
- **Pourquoi** : meilleures performances cache (memoire contigue), gestion memoire RAII automatique (0 fuite garantie, pas besoin d'ecrire la regle des 5) et code tres concis.

### Liste de cases actives pour les pheromones (`pheroActives_`)
- **Choix** : maintenir un vecteur des indices de cases ayant `pheromones > 0.01` et un tableau booleen `estActive_` pour eviter les doublons.
- **Pourquoi** : sur une grille `211 x 201` (42 411 cases) simulee sur 10 ans (87 600 tours), parcourir toute la grille a chaque tour ferait ~3,7 milliards d'iterations. Ne traiter que les cases actives rend la simulation plusieurs dizaines de fois plus rapide avec seulement ~30 lignes de code.

### Placement des obstacles sans fusion et respect des probabilites
- **Choix** : la taille d'un bloc (1 a 6 cases) est tiree par seuils cumulatifs (50 / 30 / 10 / 5 / 4 / 1 %) dans `tirerTailleObstacle()`. Avant d'ajouter une case, `estCandidateObstacle()` verifie qu'aucun voisin orthogonal (`voisins4`) n'est deja un obstacle ; un bloc incomplet est rejete, et `tenterPlacerBlocObstacle()` retente jusqu'a 40 positions pour la meme taille tiree.
- **Pourquoi** : evite que deux blocs voisins ne fusionnent en un obstacle plus grand que 6 cases et supprime le biais en faveur des petits blocs en fin de remplissage, ce qui permet d'atteindre exactement 30 % de surface avec les proportions reelles attendues.

### Diagnostic et correction : atteinte des gros stocks en bordure
- **Probleme observe** : les 2 gros stocks de 100 000 unites places pres des bords (~100 cases du centre) n'etaient jamais exploites, meme lorsque la carte etait largement exploree.
- **Causes identifiees et corrigees dans `src/Fourmis.cpp`** :
  1. *Ouvrieres confinees pres du nid* : au moindre obstacle (1 case sur 3), l'ouvriere choisissait un voisin purement aleatoire et faisait demi-tour. `choisirVoisinParCap()` privilegie desormais les voisins qui **eloignent de la colonie** tout en maintenant le cap.
  2. *Reserve de pheromones epuisee a mi-chemin* : avec un depot de `8 %` par pas, la reserve de `500` tombait a `0` en ~58 pas, coupant la trainee avant le nid. La decroissance a ete ajustee a `2,5 %` (`min 0,5`) afin de tracer un chemin continu sur plus de 150 cases.
  3. *Eclaireurs sans persistance de cap* : une fois dans une zone deja exploree, ils faisaient une marche aleatoire autour du centre. L'ajout d'une direction `(dirX_, dirY_)` dans `Eclaireur` leur permet de repousser la frontiere jusqu'aux bordures.
  4. *Retour en zigzag trop lent* : remonter un `chemin_` de 300 a 400 pas prenait ~15 jours (evaporation totale de la trainee). `rentrerAuNid()` rentre au plus court via `pasVers(centre)` et conserve `revenirEnArriere()` en secours.
- **Resultat** : des qu'une colonie franchit le cap critique de la nourriture initiale (ex. `--seed 37`), elle explore ~100 % du terrain, exploite les gros stocks en bordure et trace des autoroutes de pheromones visibles sur `heatmap.png` (exporte via `pheroCumul` -> `pheromones.dat` dans `~Simulation()`).

### Connectivite par parcours en largeur (BFS) et respect des obstacles
- **Choix** : apres placement aleatoire des blocs d'obstacles (30 %, tailles 1 a 6), un BFS depuis le centre identifie la composante connexe principale ; les coins isoles sont relies au centre et les poches fermees inaccessibles sont comblees. Lors de l'expansion du nid (`etendreColonie`), seules les cases `Vierge` sont converties.
- **Pourquoi** : garantit qu'aucun stock de nourriture ni aucune esclavagiste ne peut etre piege dans une zone inaccessible, tout en respectant le cahier des charges (un obstacle n'est jamais detruit pendant la simulation).

### Polymorphisme avec `std::unique_ptr<Fourmi>` et `mourir()` idempotent
- **Choix** : `colonie_` stocke des `std::unique_ptr<Fourmi>` ; chaque sous-classe redefinit `agir(Simulation&)`, et seul `Soldat` redefinit `retourCentre()` (les autres heritent d'une methode vide). La methode virtuelle `mourir(Simulation&)` verifie `if (!vivante_) return;` avant de decrementer le compteur de la case (et de lacher la nourriture pour `Ouvriere`).
- **Pourquoi** :
  - Elimine les `dynamic_cast` dans la boucle principale (le retour des soldats tous les 100 jours s'appuie sur le polymorphisme).
  - Les `esclavagistes_` sont dans un vecteur separe (`std::vector<std::unique_ptr<Esclavagiste>>`) car elles ne font pas partie de la population de la colonie et possedent une logique d'alimentation distincte.
  - L'idempotence de `mourir()` garantit que les compteurs `nbColonie` / `nbEsclav` des cases restent toujours coherents meme si une fourmi meurt en plein tour puis est nettoyee en fin de tour.

### Decouplage complet entre `Simulation` et `Affichage`
- **Choix** : `Simulation` ne connait pas `Affichage` et ne contient aucun `#include <SFML/...>`. `Affichage` recoit uniquement `const Simulation&` et est compile conditionnellement avec `#ifdef USE_SFML`.
- **Pourquoi** : le moteur fonctionne en mode console pur (`make SFML=0`), reste testable/rapide sans fenetre, et l'interface graphique ne peut jamais corrompre l'etat simule.

### Controle de vitesse hybride (`toursParPas_` + `delaiMs_`) et `TextEntered`
- **Choix** : `ralentir()` reduit d'abord `toursParPas_` jusqu'a `1 h/pas`, puis augmente `delaiMs_` jusqu'a `2000 ms` (`accelerer()` fait l'inverse). Les touches `'+'`/`'-'` sont lues via `sf::Event::TextEntered` (en plus des fleches `Haut`/`Bas`).
- **Pourquoi** : `sf::Keyboard::Add`/`Subtract` ne repondent qu'au pave numerique sous SFML ; `TextEntered` fonctionne sur tous les claviers (AZERTY, QWERTY, portable). Combiner `toursParPas_` et `delaiMs_` offre une plage continue du ralenti image par image jusqu'a l'avance rapide.

### Decoupage en fonctions uni-responsabilite (SRP)
- **Choix** : chaque algorithme multi-etapes est decoupe en petits helpers prives ou `static` (par exemple `generer()` -> `placerObstacles()` / `assurerConnectivite()` / `placerNourriture()` ; `majPheromones()` -> 3 phases ; `Ouvriere` -> `ramasserSiPresente()`, `choisirVoisinRecherche()`, `livrerAuNid()`, `deposerPheromoneRetour()` ; `Affichage::dessiner()` -> `dessinerTerrain()`, `dessinerFourmis()`, `mettreAJourTitre()`).
- **Pourquoi** : chaque fonction tient sur 10 a 25 lignes et fait une seule chose, ce qui rend la lecture, le debogage et la presentation orale du code immediats.

### Aleatoire reproductible (`std::mt19937`)
- **Choix** : wrappers inline `initAlea`, `aleaEntier`, `aleaReel` dans `Config.hpp` bases sur `<random>` (`std::mt19937` et `std::uniform_*_distribution`).
- **Pourquoi** : meilleure qualite statistique que `std::rand()` et reproductibilite strictement identique entre Linux, macOS et Windows pour une meme graine `--seed N`.
