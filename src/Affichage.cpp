#include "Affichage.hpp"
#include <algorithm>
#include <iomanip>
#include <iostream>
#include <sstream>

Affichage::Affichage(int toursParPas, int delaiMs)
    : toursParPas_(std::max(1, toursParPas)),
      delaiMs_(std::max(0, delaiMs)) {}

#ifdef USE_SFML

static const sf::Color COL_INEXPLOREE(18, 18, 22);
static const sf::Color COL_EXPLOREE(42, 42, 50);
static const sf::Color COL_OBSTACLE(90, 90, 95);
static const sf::Color COL_COLONIE(150, 95, 45);
static const sf::Color COL_NOURRITURE(40, 210, 70);
static const sf::Color COL_REINE(255, 235, 40);
static const sf::Color COL_OUV_MAJEURE(255, 165, 50);
static const sf::Color COL_OUV_MINEURE(255, 215, 160);
static const sf::Color COL_OUV_CHARGEE(140, 255, 90);
static const sf::Color COL_ECL_MAJEUR(50, 210, 255);
static const sf::Color COL_ECL_MINEUR(160, 235, 255);
static const sf::Color COL_SOLDAT(240, 60, 60);
static const sf::Color COL_ESCLAVAGISTE(220, 40, 220);

static sf::Color couleurPhero(double niveau) {
    double ratio = std::min(1.0, niveau / 200.0);
    sf::Uint8 r = (sf::Uint8)(40 + 215 * ratio);
    sf::Uint8 g = (sf::Uint8)(60 * (1.0 - ratio));
    sf::Uint8 b = (sf::Uint8)(220 * (1.0 - ratio));
    return sf::Color(r, g, b);
}

static sf::Color couleurCase(const Case& c) {
    if (c.estObstacle()) return COL_OBSTACLE;
    if (c.estColonie()) return COL_COLONIE;
    if (c.nourriture > 0.0) return COL_NOURRITURE;
    if (c.pheromones > 0.01) return couleurPhero(c.pheromones);
    return c.exploree ? COL_EXPLOREE : COL_INEXPLOREE;
}

static sf::Color couleurFourmi(const Fourmi& f) {
    if (f.type() == TypeFourmi::Ouvriere) {
        const auto& o = static_cast<const Ouvriere&>(f);
        if (o.porteNourriture()) return COL_OUV_CHARGEE;
        return o.estMajeure() ? COL_OUV_MAJEURE : COL_OUV_MINEURE;
    }
    if (f.type() == TypeFourmi::Eclaireur) {
        return f.estMajeure() ? COL_ECL_MAJEUR : COL_ECL_MINEUR;
    }
    if (f.type() == TypeFourmi::Soldat) return COL_SOLDAT;
    return COL_REINE;
}

bool Affichage::ouvrir(const Simulation& sim) {
    const Grille& g = sim.grille();
    unsigned int w = (unsigned int)g.largeur();
    unsigned int h = (unsigned int)g.hauteur();
    unsigned int px = (unsigned int)cfg::ECHELLE_PX;

    fenetre_ = std::make_unique<sf::RenderWindow>(
        sf::VideoMode(w * px, h * px), "Colonie de Fourmis");
    fenetre_->setFramerateLimit(60);

    image_.create(w, h, sf::Color::Black);
    if (!texture_.loadFromImage(image_)) return false;
    sprite_.setTexture(texture_);
    sprite_.setScale((float)px, (float)px);
    horloge_.restart();
    return true;
}

bool Affichage::estOuvert() const {
    return fenetre_ && fenetre_->isOpen();
}

void Affichage::accelerer() {
    if (toursParPas_ == 1 && delaiMs_ > 0) {
        delaiMs_ = (delaiMs_ <= 25) ? 0 : (delaiMs_ / 2);
    } else {
        toursParPas_ = borner(toursParPas_ * 2, 1, 500);
    }
}

void Affichage::ralentir() {
    if (toursParPas_ > 1) {
        toursParPas_ = borner(toursParPas_ / 2, 1, 500);
    } else {
        delaiMs_ = (delaiMs_ == 0) ? 25 : borner(delaiMs_ * 2, 0, 2000);
    }
}

void Affichage::traiterTouche(sf::Keyboard::Key touche) {
    if (touche == sf::Keyboard::Q || touche == sf::Keyboard::Escape) {
        fenetre_->close();
    } else if (touche == sf::Keyboard::Space) {
        enPause_ = !enPause_;
    } else if (touche == sf::Keyboard::Up) {
        accelerer();
    } else if (touche == sf::Keyboard::Down) {
        ralentir();
    }
}

void Affichage::gererEvenements() {
    if (!fenetre_) return;
    sf::Event ev;
    while (fenetre_->pollEvent(ev)) {
        if (ev.type == sf::Event::Closed) {
            fenetre_->close();
        } else if (ev.type == sf::Event::TextEntered) {
            if (ev.text.unicode == '+') accelerer();
            else if (ev.text.unicode == '-') ralentir();
        } else if (ev.type == sf::Event::KeyPressed) {
            traiterTouche(ev.key.code);
        }
    }
}

bool Affichage::pretPourAvancer() {
    if (enPause_ || !estOuvert()) return false;
    if (delaiMs_ <= 0) return true;
    if (horloge_.getElapsedTime().asMilliseconds() >= delaiMs_) {
        horloge_.restart();
        return true;
    }
    return false;
}

void Affichage::dessinerTerrain(const Grille& g) {
    for (int y = 0; y < g.hauteur(); ++y) {
        for (int x = 0; x < g.largeur(); ++x) {
            image_.setPixel(x, y, couleurCase(g.at(x, y)));
        }
    }
}

void Affichage::dessinerFourmis(const Simulation& sim) {
    Position posReine{-1, -1};
    for (const auto& f : sim.colonie()) {
        if (!f->vivante()) continue;
        if (f->type() == TypeFourmi::Reine) {
            posReine = f->pos();
            continue;
        }
        image_.setPixel(f->pos().x, f->pos().y, couleurFourmi(*f));
    }
    for (const auto& e : sim.esclavagistes()) {
        if (!e->vivante()) continue;
        image_.setPixel(e->pos().x, e->pos().y, COL_ESCLAVAGISTE);
    }
    if (posReine.x >= 0) {
        image_.setPixel(posReine.x, posReine.y, COL_REINE);
    }
}

void Affichage::mettreAJourTitre(const Simulation& sim) {
    std::ostringstream titre;
    titre << "Fourmis | J" << (sim.tour() / cfg::HEURES_PAR_JOUR)
          << " (" << sim.tour() << "h)"
          << " | Pop: " << sim.population()
          << " | Nourr: " << std::fixed << std::setprecision(1) << sim.nourriture()
          << " | " << toursParPas_ << " h/pas (" << delaiMs_ << " ms)";
    if (enPause_) titre << " [PAUSE]";
    if (sim.terminee()) titre << " [FIN: " << sim.raisonFin() << "]";
    fenetre_->setTitle(titre.str());
}

void Affichage::dessiner(const Simulation& sim) {
    if (!estOuvert()) return;
    dessinerTerrain(sim.grille());
    dessinerFourmis(sim);

    texture_.update(image_);
    fenetre_->clear();
    fenetre_->draw(sprite_);
    fenetre_->display();
    mettreAJourTitre(sim);
}

void Affichage::attendreFermeture(const Simulation& sim) {
    while (estOuvert()) {
        gererEvenements();
        dessiner(sim);
    }
}

#else

bool Affichage::ouvrir(const Simulation&) {
    std::cerr << "SFML non disponible (installez libsfml-dev puis recompilez).\n";
    return false;
}
bool Affichage::estOuvert() const { return false; }
void Affichage::gererEvenements() {}
bool Affichage::pretPourAvancer() { return false; }
void Affichage::dessiner(const Simulation&) {}
void Affichage::attendreFermeture(const Simulation&) {}

#endif
