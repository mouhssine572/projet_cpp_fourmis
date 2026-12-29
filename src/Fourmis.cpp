#include "Fourmis.hpp"
#include "Simulation.hpp"
#include <algorithm>

// Fourmi
Fourmi::Fourmi(Position pos, int dureeVie)
    : pos_(pos), dureeVie_(dureeVie) {
    chemin_.push_back(pos);
}

void Fourmi::vieillir(Simulation& sim) {
    if (!vivante_) return;
    ++age_;
    if (age_ >= dureeVie_) {
        mourir(sim);
    }
}

void Fourmi::mourir(Simulation& sim) {
    if (!vivante_) return;
    vivante_ = false;
    Case& c = sim.grille().at(pos_);
    if (estEnnemie()) {
        if (c.nbEsclav > 0) --c.nbEsclav;
    } else {
        if (c.nbColonie > 0) --c.nbColonie;
    }
}

bool Fourmi::deplacerVers(Simulation& sim, Position dest) {
    Grille& g = sim.grille();
    if (!g.dansLimites(dest) || dest == pos_) return false;
    if (!g.at(dest).peutEntrer()) return false;

    Case& depart = g.at(pos_);
    Case& arrivee = g.at(dest);
    if (estEnnemie()) {
        if (depart.nbEsclav > 0) --depart.nbEsclav;
        ++arrivee.nbEsclav;
    } else {
        if (depart.nbColonie > 0) --depart.nbColonie;
        ++arrivee.nbColonie;
    }
    pos_ = dest;
    return true;
}

bool Fourmi::pasVers(Simulation& sim, Position cible, bool exploreSeulement) {
    Grille& g = sim.grille();
    std::vector<Position> candidats;
    for (Position v : g.voisins8(pos_)) {
        const Case& c = g.at(v);
        if (!c.peutEntrer()) continue;
        if (exploreSeulement && !c.exploree) continue;
        candidats.push_back(v);
    }
    if (candidats.empty()) return false;

    Position meilleur = candidats[0];
    int meilleurDist = meilleur.dist2(cible);
    for (size_t i = 1; i < candidats.size(); ++i) {
        int d = candidats[i].dist2(cible);
        if (d < meilleurDist || (d == meilleurDist && aleaReel() < 0.5)) {
            meilleur = candidats[i];
            meilleurDist = d;
        }
    }
    if (aleaReel() < 0.15) {
        meilleur = choisirAuHasard(candidats);
    }
    return deplacerVers(sim, meilleur);
}

bool Fourmi::revenirEnArriere(Simulation& sim) {
    while (!chemin_.empty() && chemin_.back() == pos_) {
        chemin_.pop_back();
    }
    if (chemin_.empty()) return false;
    Position prec = chemin_.back();
    if (deplacerVers(sim, prec)) {
        chemin_.pop_back();
        return true;
    }
    return false;
}

void Fourmi::deplacerDansColonie(Simulation& sim) {
    Grille& g = sim.grille();
    std::vector<Position> nid;
    for (Position v : g.voisins8(pos_)) {
        if (g.at(v).estColonie() && g.at(v).peutEntrer()) nid.push_back(v);
    }
    if (!nid.empty()) {
        deplacerVers(sim, choisirAuHasard(nid));
    }
}

// Reine
Reine::Reine(Position pos) : Fourmi(pos, cfg::VIE_REINE_H) {}

// Ouvriere
Ouvriere::Ouvriere(Position pos) : Fourmi(pos, cfg::VIE_FOURMI_H) {
    reinitialiserCap();
}

void Ouvriere::reinitialiserCap() {
    dirX_ = aleaEntier(-1, 1);
    dirY_ = aleaEntier(-1, 1);
    if (dirX_ == 0 && dirY_ == 0) dirX_ = 1;
}

void Ouvriere::mourir(Simulation& sim) {
    if (vivante_ && porteNourriture_) {
        sim.grille().ajouterNourriture(pos_, 1.0);
        porteNourriture_ = false;
    }
    Fourmi::mourir(sim);
}

void Ouvriere::agir(Simulation& sim) {
    if (!vivante_) return;
    if (!estMajeure())       agirMineure(sim);
    else if (porteNourriture_) rentrerAuNid(sim);
    else                     chercherNourriture(sim);
}

void Ouvriere::agirMineure(Simulation& sim) {
    deplacerDansColonie(sim);
    chemin_.assign(1, pos_);
}

bool Ouvriere::ramasserSiPresente(Grille& g) {
    if (g.at(pos_).estColonie() || g.at(pos_).nourriture < 1.0) return false;
    if (g.preleverNourriture(pos_, 1.0) >= 1.0) {
        porteNourriture_ = true;
        return true;
    }
    return false;
}

std::vector<Position> Ouvriere::voisinsExploresLibres(const Grille& g) const {
    std::vector<Position> voisins;
    for (Position v : g.voisins8(pos_)) {
        if (g.at(v).exploree && g.at(v).peutEntrer()) voisins.push_back(v);
    }
    return voisins;
}

bool Ouvriere::trouverVoisinNourriture(const Grille& g, const std::vector<Position>& voisins, Position& out) const {
    for (Position v : voisins) {
        if (!g.at(v).estColonie() && g.at(v).nourriture >= 1.0) {
            out = v;
            return true;
        }
    }
    return false;
}

bool Ouvriere::trouverVoisinPheromone(const Grille& g, const std::vector<Position>& voisins,
                                      Position precedent, Position& out) const {
    double maxPhero = 0.0;
    bool trouve = false;
    for (Position v : voisins) {
        if (v == precedent && voisins.size() > 1) continue;
        double ph = g.at(v).pheromones;
        if (ph > maxPhero + 0.01) {
            maxPhero = ph;
            out = v;
            trouve = true;
        }
    }
    return trouve;
}

Position Ouvriere::choisirVoisinParCap(const Grille& g, const std::vector<Position>& voisins, Position precedent) {
    Position devant{pos_.x + dirX_, pos_.y + dirY_};
    if (std::find(voisins.begin(), voisins.end(), devant) != voisins.end() && aleaReel() < 0.80) {
        return devant;
    }

    Position centre = g.centre();
    int distActuelle = pos_.dist2(centre);
    std::vector<Position> eloignants;
    for (Position v : voisins) {
        if (v == precedent && voisins.size() > 1) continue;
        if (v.dist2(centre) >= distActuelle) eloignants.push_back(v);
    }

    Position choix = (!eloignants.empty() && aleaReel() < 0.85)
                         ? choisirAuHasard(eloignants)
                         : choisirAuHasard(voisins);
    dirX_ = choix.x - pos_.x;
    dirY_ = choix.y - pos_.y;
    return choix;
}

Position Ouvriere::choisirVoisinRecherche(const Grille& g, const std::vector<Position>& voisins) {
    Position choix = voisins[0];
    if (trouverVoisinNourriture(g, voisins, choix)) return choix;

    Position precedent = (chemin_.size() >= 2) ? chemin_[chemin_.size() - 2] : pos_;
    if (trouverVoisinPheromone(g, voisins, precedent, choix)) return choix;

    return choisirVoisinParCap(g, voisins, precedent);
}

void Ouvriere::chercherNourriture(Simulation& sim) {
    Grille& g = sim.grille();
    if (ramasserSiPresente(g)) return;

    std::vector<Position> voisins = voisinsExploresLibres(g);
    if (voisins.empty()) return;

    Position choix = choisirVoisinRecherche(g, voisins);
    if (deplacerVers(sim, choix)) {
        if (g.at(pos_).estColonie()) chemin_.assign(1, pos_);
        else if (chemin_.size() < 400) chemin_.push_back(pos_);
    }
}

void Ouvriere::livrerAuNid(Simulation& sim) {
    sim.deposerNourriture(1.0);
    porteNourriture_ = false;
    reservePhero_ = cfg::PHERO_RESERVE;
    chemin_.assign(1, pos_);
    reinitialiserCap();
}

void Ouvriere::deposerPheromoneRetour(Grille& g) {
    if (reservePhero_ <= 0.0) return;
    // Dose decroissante couvrant plus de 150 cases (jusqu'aux gros stocks en bordure)
    double dose = std::min(reservePhero_, std::max(0.5, reservePhero_ * 0.025));
    g.deposerPheromones(pos_, dose);
    reservePhero_ -= dose;
}

bool Ouvriere::entrerDansColonieVoisine(Simulation& sim) {
    Grille& g = sim.grille();
    for (Position v : g.voisins8(pos_)) {
        if (g.at(v).estColonie() && g.at(v).peutEntrer()) {
            deplacerVers(sim, v);
            livrerAuNid(sim);
            return true;
        }
    }
    return false;
}

void Ouvriere::rentrerAuNid(Simulation& sim) {
    Grille& g = sim.grille();
    if (g.at(pos_).estColonie()) {
        livrerAuNid(sim);
        return;
    }
    deposerPheromoneRetour(g);
    if (entrerDansColonieVoisine(sim)) return;

    // Retour direct vers le centre si possible, sinon remonte le chemin memorise
    if (!pasVers(sim, g.centre(), true)) {
        revenirEnArriere(sim);
    }
}

// Eclaireur
Eclaireur::Eclaireur(Position pos) : Fourmi(pos, cfg::VIE_FOURMI_H) {
    dirX_ = aleaEntier(-1, 1);
    dirY_ = aleaEntier(-1, 1);
    if (dirX_ == 0 && dirY_ == 0) dirX_ = 1;
}

void Eclaireur::agir(Simulation& sim) {
    if (!vivante_) return;
    if (!estMajeure()) deplacerDansColonie(sim);
    else               explorer(sim);
}

void Eclaireur::explorer(Simulation& sim) {
    Grille& g = sim.grille();
    std::vector<Position> tous;
    std::vector<Position> inexplorees;
    for (Position v : g.voisins8(pos_)) {
        if (!g.at(v).peutEntrer()) continue;
        tous.push_back(v);
        if (!g.at(v).exploree) inexplorees.push_back(v);
    }
    if (tous.empty()) return;

    Position dest = tous[0];
    Position devant{pos_.x + dirX_, pos_.y + dirY_};
    if (!inexplorees.empty() && aleaReel() < 0.75) {
        dest = choisirAuHasard(inexplorees);
    } else if (std::find(tous.begin(), tous.end(), devant) != tous.end() && aleaReel() < 0.75) {
        dest = devant;
    } else {
        dest = choisirAuHasard(tous);
    }

    dirX_ = dest.x - pos_.x;
    dirY_ = dest.y - pos_.y;
    if (deplacerVers(sim, dest)) {
        g.at(pos_).exploree = true;
    }
}

// Soldat
Soldat::Soldat(Position pos) : Fourmi(pos, cfg::VIE_FOURMI_H) {}

bool Soldat::revenirVersCentre(Simulation& sim) {
    Grille& g = sim.grille();
    if (pos_ == g.centre() || g.at(pos_).estColonie()) {
        retourEnCours_ = false;
        return false;
    }
    pasVers(sim, g.centre(), true);
    return true;
}

void Soldat::patrouiller(Simulation& sim) {
    Grille& g = sim.grille();
    std::vector<Position> voisins;
    for (Position v : g.voisins8(pos_)) {
        const Case& c = g.at(v);
        if (!c.exploree || !c.peutEntrer()) continue;
        if (c.nbEsclav > 0) {
            deplacerVers(sim, v);
            sim.tuerUneEsclavagiste(pos_);
            return;
        }
        voisins.push_back(v);
    }
    if (!voisins.empty()) {
        deplacerVers(sim, choisirAuHasard(voisins));
    }
}

void Soldat::agir(Simulation& sim) {
    if (!vivante_) return;
    if (sim.grille().at(pos_).nbEsclav > 0) {
        sim.tuerUneEsclavagiste(pos_);
        return;
    }
    if (retourEnCours_ && revenirVersCentre(sim)) return;
    patrouiller(sim);
}

// Esclavagiste
Esclavagiste::Esclavagiste(Position coinDepart)
    : Fourmi(coinDepart, cfg::VIE_FOURMI_H), coinDepart_(coinDepart) {}

void Esclavagiste::avancerVersColonie(Simulation& sim) {
    Grille& g = sim.grille();
    if (g.at(pos_).estColonie()) {
        sim.signalerAgressionReine();
        larves_ = 2;
        retour_ = true;
        return;
    }
    pasVers(sim, g.centre(), false);
}

void Esclavagiste::revenirAuCoin(Simulation& sim) {
    Grille& g = sim.grille();
    for (Position coin : g.coins()) {
        if (pos_ == coin) {
            sim.enregistrerVolLarves(larves_);
            larves_ = 0;
            mourir(sim);
            return;
        }
    }
    pasVers(sim, coinDepart_, false);
}

void Esclavagiste::agir(Simulation& sim) {
    if (!vivante_) return;
    if (!retour_) avancerVersColonie(sim);
    else          revenirAuCoin(sim);
}

void Esclavagiste::nourrir(Simulation& sim) {
    if (!vivante_) return;
    Grille& g = sim.grille();
    bool aMange = false;

    if (g.at(pos_).estColonie()) {
        aMange = sim.consommerNourriture(cfg::CONSO_FOURMI);
    } else if (g.at(pos_).nourriture >= cfg::CONSO_FOURMI) {
        g.preleverNourriture(pos_, cfg::CONSO_FOURMI);
        aMange = true;
    }

    if (aMange) {
        joursSansManger_ = 0;
    } else if (++joursSansManger_ >= cfg::JEUNE_MAX_ESCLAV_J) {
        mourir(sim);
    }
}
