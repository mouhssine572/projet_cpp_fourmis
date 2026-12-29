#include "Config.hpp"
#include "Fourmis.hpp"
#include "Grille.hpp"
#include "Simulation.hpp"
#include <cassert>
#include <cmath>
#include <iostream>
#include <queue>
#include <sstream>
#include <stdexcept>
#include <vector>

static void testPosition() {
    Position invalide{-1, 3};
    Position valide{2, 5};
    assert(!invalide);
    assert(static_cast<bool>(valide));
    assert(valide.dist2({5, 9}) == 25);

    std::ostringstream oss;
    oss << valide;
    assert(oss.str() == "(2, 5)");
}

static void testGrilleGenerationEtConnectivite() {
    Grille pair(20, 30);
    assert(pair.largeur() == 21);
    assert(pair.hauteur() == 31);

    initAlea(7);
    Grille g(51, 51);
    g.generer();

    assert(g.at(g.centre()).estColonie());
    assert(!g.at(g.centre()).estObstacle());

    // Verification de la connectivite des 4 coins depuis le centre (BFS 8-voisins)
    std::vector<bool> visite(g.largeur() * g.hauteur(), false);
    std::queue<Position> file;
    file.push(g.centre());
    visite[g.centre().y * g.largeur() + g.centre().x] = true;

    while (!file.empty()) {
        Position p = file.front();
        file.pop();
        for (Position v : g.voisins8(p)) {
            int idx = v.y * g.largeur() + v.x;
            if (!visite[idx] && !g.at(v).estObstacle()) {
                visite[idx] = true;
                file.push(v);
            }
        }
    }

    for (Position coin : g.coins()) {
        assert(!g.at(coin).estObstacle());
        assert(visite[coin.y * g.largeur() + coin.x]);
    }

    double totalNourr = 0.0;
    for (int y = 0; y < g.hauteur(); ++y) {
        for (int x = 0; x < g.largeur(); ++x) {
            totalNourr += g.at(x, y).nourriture;
        }
    }
    assert(totalNourr >= cfg::VALEUR_GROS_STOCK);
}

static void testExtensionColonieRecupereNourriture() {
    initAlea(11);
    Grille g(15, 15);
    g.generer();

    for (Position v : g.voisins4(g.centre())) {
        if (g.at(v).type == TypeCase::Vierge) {
            g.ajouterNourriture(v, 5.0);
        }
    }

    double recup = g.etendreColonie(2);
    assert(g.nbCasesColonie() == 2);
    assert(recup >= 5.0);

    for (Position v : g.voisins4(g.centre())) {
        if (g.at(v).estColonie()) {
            assert(g.at(v).nourriture == 0.0);
        }
    }
}

static void testPheromones() {
    initAlea(3);
    Grille g(21, 21);
    g.generer();
    Position c = g.centre();

    g.deposerPheromones(c, cfg::PHERO_MAX * 2.0);
    assert(std::abs(g.at(c).pheromones - cfg::PHERO_MAX) < 1e-6);
    assert(g.at(c).pheroCumul > cfg::PHERO_MAX);

    g.majPheromones();
    assert(g.at(c).pheromones < cfg::PHERO_MAX);

    bool voisinDiffuse = false;
    for (Position v : g.voisins4(c)) {
        if (!g.at(v).estObstacle() && g.at(v).pheromones > 0.0) {
            voisinDiffuse = true;
            break;
        }
    }
    assert(voisinDiffuse);
}

static void verifierCompteursCases(const Simulation& sim) {
    int totalCol = 0;
    int totalEscl = 0;
    const Grille& g = sim.grille();
    for (int y = 0; y < g.hauteur(); ++y) {
        for (int x = 0; x < g.largeur(); ++x) {
            const Case& c = g.at(x, y);
            assert(c.nbColonie >= 0 && c.nbEsclav >= 0);
            assert((c.nbColonie + c.nbEsclav) <= c.capacite());
            totalCol += c.nbColonie;
            totalEscl += c.nbEsclav;
        }
    }
    assert(totalCol == sim.population());
    assert(totalEscl == static_cast<int>(sim.esclavagistes().size()));
}

static void testSimulationReproductibiliteEtInvariants() {
    bool exceptionLevee = false;
    try {
        Simulation invalide(0, 1);
    } catch (const std::invalid_argument&) {
        exceptionLevee = true;
    }
    assert(exceptionLevee);

    Simulation s1(400, 12345);
    while (s1.avancerTour()) {}
    verifierCompteursCases(s1);

    Simulation s2(400, 12345);
    while (s2.avancerTour()) {}
    verifierCompteursCases(s2);

    assert(s1.tour() == s2.tour());
    assert(s1.population() == s2.population());
    assert(std::abs(s1.nourriture() - s2.nourriture()) < 1e-9);
    assert(s1.larvesVolees() == s2.larvesVolees());
    assert(s1.raisonFin() == s2.raisonFin());

    std::ostringstream oss;
    oss << s1;
    assert(!oss.str().empty());
}

int main() {
    testPosition();
    testGrilleGenerationEtConnectivite();
    testExtensionColonieRecupereNourriture();
    testPheromones();
    testSimulationReproductibiliteEtInvariants();

    std::cout << "Tous les tests unitaires ont reussi.\n";
    return 0;
}
