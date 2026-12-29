#ifndef CONFIG_HPP
#define CONFIG_HPP

#include <cassert>
#include <ostream>
#include <random>
#include <vector>

// Parametres de la simulation
namespace cfg {
    // Grille (dimensions impaires)
    constexpr int LARGEUR = 211;
    constexpr int HAUTEUR = 201;

    // Temps
    constexpr int HEURES_PAR_JOUR = 24;
    constexpr int JOURS_PAR_AN = 365;
    constexpr int VIE_REINE_H = 10 * JOURS_PAR_AN * HEURES_PAR_JOUR;
    constexpr int VIE_FOURMI_H = 1 * JOURS_PAR_AN * HEURES_PAR_JOUR;

    // Colonie et capacites
    constexpr int CAPACITE_CASE = 12;
    constexpr int CAPACITE_COLONIE = 100;
    constexpr int FOURMIS_PAR_CASE = 100;

    // Nourriture
    constexpr double NOURRITURE_INIT = 2.0;
    constexpr double CONSO_REINE = 0.01;
    constexpr double CONSO_FOURMI = 0.001;
    constexpr int JEUNE_MAX_ESCLAV_J = 10;

    // Generation du terrain
    constexpr double RATIO_OBSTACLES = 0.30;
    constexpr double RATIO_PETITE_NOURR = 0.0002;
    constexpr double VALEUR_PETITE_NOURR = 10.0;
    constexpr double VALEUR_GROS_STOCK = 100000.0;

    // Pheromones
    constexpr double PHERO_MAX = 1000.0;
    constexpr double PHERO_EVAPORATION = 0.05;
    constexpr double PHERO_DIFFUSION = 0.002;
    constexpr double PHERO_RESERVE = 500.0;

    // Naissances et roles
    constexpr int NAISSANCES_JOUR = 2;
    constexpr double PROBA_OUVRIERE = 0.80;
    constexpr double PROBA_SOLDAT = 0.15;
    constexpr int MAJORITE_OUV_H = 15 * HEURES_PAR_JOUR;
    constexpr int MAJORITE_ECL_H = 2 * HEURES_PAR_JOUR;
    constexpr int RETOUR_SOLDAT_H = 100 * HEURES_PAR_JOUR;
    constexpr int ESCLAV_MIN_H = 5 * HEURES_PAR_JOUR;
    constexpr int ESCLAV_MAX_H = 10 * HEURES_PAR_JOUR;

    // Affichage SFML
    constexpr int ECHELLE_PX = 4;
    constexpr int TOURS_PAR_PAS = 24;
    constexpr int DELAI_MS = 40;
}

struct Position {
    int x = 0;
    int y = 0;

    explicit operator bool() const { return x >= 0 && y >= 0; }
    bool operator==(const Position& o) const { return x == o.x && y == o.y; }
    bool operator!=(const Position& o) const { return !(*this == o); }
    int dist2(const Position& o) const {
        int dx = x - o.x;
        int dy = y - o.y;
        return dx * dx + dy * dy;
    }
    friend std::ostream& operator<<(std::ostream& os, const Position& p) {
        return os << '(' << p.x << ", " << p.y << ')';
    }
};

inline std::mt19937& generateurAlea() {
    static std::mt19937 gen(std::random_device{}());
    return gen;
}

inline unsigned int initAlea(unsigned int seed) {
    if (seed == 0) {
        seed = std::random_device{}();
        if (seed == 0) seed = 1;
    }
    generateurAlea().seed(seed);
    return seed;
}

inline int aleaEntier(int minVal, int maxVal) {
    if (maxVal <= minVal) return minVal;
    std::uniform_int_distribution<int> dist(minVal, maxVal);
    return dist(generateurAlea());
}

inline double aleaReel() {
    static std::uniform_real_distribution<double> dist(0.0, 1.0);
    return dist(generateurAlea());
}

template <typename T>
T borner(T val, T minVal, T maxVal) {
    if (val < minVal) return minVal;
    if (val > maxVal) return maxVal;
    return val;
}

template <typename T>
const T& choisirAuHasard(const std::vector<T>& items) {
    assert(!items.empty());
    return items[aleaEntier(0, (int)items.size() - 1)];
}

#endif
