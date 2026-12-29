#include "Affichage.hpp"
#include <algorithm>
#include <cstdint>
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
    auto r = static_cast<std::uint8_t>(40 + 215 * ratio);
    auto g = static_cast<std::uint8_t>(60 * (1.0 - ratio));
    auto b = static_cast<std::uint8_t>(220 * (1.0 - ratio));
    return sf::Color(r, g, b);
}

static void poserPixel(sf::Image& img, int x, int y, const sf::Color& c) {
#if SFML_VERSION_MAJOR >= 3
    img.setPixel({static_cast<unsigned int>(x), static_cast<unsigned int>(y)}, c);
#else
    img.setPixel(static_cast<unsigned int>(x), static_cast<unsigned int>(y), c);
#endif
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
    auto w = static_cast<unsigned int>(g.largeur());
    auto h = static_cast<unsigned int>(g.hauteur());
    auto px = static_cast<unsigned int>(cfg::ECHELLE_PX);

#if SFML_VERSION_MAJOR >= 3
    fenetre_ = std::make_unique<sf::RenderWindow>(
        sf::VideoMode({w * px, h * px}), "Colonie de Fourmis");
    image_.resize({w, h}, sf::Color::Black);
#else
    fenetre_ = std::make_unique<sf::RenderWindow>(
        sf::VideoMode(w * px, h * px), "Colonie de Fourmis");
    image_.create(w, h, sf::Color::Black);
#endif
    fenetre_->setFramerateLimit(60);

    if (!texture_.loadFromImage(image_)) return false;
    sprite_ = std::make_unique<sf::Sprite>(texture_);
#if SFML_VERSION_MAJOR >= 3
    sprite_->setScale({static_cast<float>(px), static_cast<float>(px)});
#else
    sprite_->setScale(static_cast<float>(px), static_cast<float>(px));
#endif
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
    if (touche == sf::Keyboard::Key::Q || touche == sf::Keyboard::Key::Escape) {
        fenetre_->close();
    } else if (touche == sf::Keyboard::Key::Space) {
        enPause_ = !enPause_;
    } else if (touche == sf::Keyboard::Key::Up) {
        accelerer();
    } else if (touche == sf::Keyboard::Key::Down) {
        ralentir();
    } else if (touche == sf::Keyboard::Key::R) {
        relanceDemandee_ = true;
        enPause_ = false;
    }
}

void Affichage::gererEvenements() {
    if (!fenetre_) return;
#if SFML_VERSION_MAJOR >= 3
    while (const auto ev = fenetre_->pollEvent()) {
        if (ev->is<sf::Event::Closed>()) {
            fenetre_->close();
        } else if (const auto* txt = ev->getIf<sf::Event::TextEntered>()) {
            if (txt->unicode == '+') accelerer();
            else if (txt->unicode == '-') ralentir();
        } else if (const auto* key = ev->getIf<sf::Event::KeyPressed>()) {
            traiterTouche(key->code);
        }
    }
#else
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
#endif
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
            poserPixel(image_, x, y, couleurCase(g.at(x, y)));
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
        poserPixel(image_, f->pos().x, f->pos().y, couleurFourmi(*f));
    }
    for (const auto& e : sim.esclavagistes()) {
        if (!e->vivante()) continue;
        poserPixel(image_, e->pos().x, e->pos().y, COL_ESCLAVAGISTE);
    }
    if (posReine) {
        poserPixel(image_, posReine.x, posReine.y, COL_REINE);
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
    fenetre_->draw(*sprite_);
    fenetre_->display();
    mettreAJourTitre(sim);
}

bool Affichage::consommerRelance() {
    if (!relanceDemandee_) return false;
    relanceDemandee_ = false;
    return true;
}

void Affichage::attendreFermeture(const Simulation& sim) {
    while (estOuvert() && !relanceDemandee_) {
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
bool Affichage::consommerRelance() { return false; }
void Affichage::dessiner(const Simulation&) {}
void Affichage::attendreFermeture(const Simulation&) {}

#endif
