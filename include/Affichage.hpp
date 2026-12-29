#ifndef AFFICHAGE_HPP
#define AFFICHAGE_HPP

#include "Simulation.hpp"

#ifdef USE_SFML
#include <SFML/Graphics.hpp>
#include <memory>
#endif

class Affichage {
public:
    Affichage(int toursParPas = cfg::TOURS_PAR_PAS, int delaiMs = cfg::DELAI_MS);

    bool ouvrir(const Simulation& sim);
    bool estOuvert() const;
    void gererEvenements();
    bool pretPourAvancer();
    int toursParPas() const { return toursParPas_; }
    bool consommerRelance();
    void dessiner(const Simulation& sim);
    void attendreFermeture(const Simulation& sim);

private:
#ifdef USE_SFML
    void accelerer();
    void ralentir();
    void traiterTouche(sf::Keyboard::Key touche);
    void dessinerTerrain(const Grille& g);
    void dessinerFourmis(const Simulation& sim);
    void mettreAJourTitre(const Simulation& sim);

    std::unique_ptr<sf::RenderWindow> fenetre_;
    sf::Image image_;
    sf::Texture texture_;
    std::unique_ptr<sf::Sprite> sprite_;
    sf::Clock horloge_;
#endif
    int toursParPas_;
    int delaiMs_;
    bool enPause_ = false;
    bool relanceDemandee_ = false;
};

#endif
