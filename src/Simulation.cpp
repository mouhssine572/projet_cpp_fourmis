#include "Simulation.hpp"
#include <algorithm>
#include <iomanip>
#include <stdexcept>

Simulation::Simulation(int maxTours, unsigned int seed)
    : grille_(cfg::LARGEUR, cfg::HAUTEUR),
      maxTours_(maxTours) {
    if (maxTours <= 0) {
        throw std::invalid_argument("Le nombre de tours doit etre strictement positif.");
    }
    initAlea(seed);
    grille_.generer();

    auto r = std::make_unique<Reine>(grille_.centre());
    reine_ = r.get();
    ajouterFourmi(std::move(r));

    prochaineEscl_ = aleaEntier(cfg::ESCLAV_MIN_H, cfg::ESCLAV_MAX_H);

    log_.open("evolution.txt");
    if (log_) {
        log_ << "# tour population reine ouvrieres eclaireurs soldats esclavagistes nourriture\n";
        ecrireLog();
    }
}

Simulation::~Simulation() {
    grille_.exporterHeatmap("pheromones.dat");
}

void Simulation::ajouterFourmi(std::unique_ptr<Fourmi> f) {
    ++grille_.at(f->pos()).nbColonie;
    colonie_.push_back(std::move(f));
}

void Simulation::ajouterEsclavagiste() {
    Position coin = choisirAuHasard(grille_.coins());
    if (!grille_.at(coin).peutEntrer()) return;
    ++grille_.at(coin).nbEsclav;
    esclavagistes_.push_back(std::make_unique<Esclavagiste>(coin));
}

bool Simulation::consommerNourriture(double quantite) {
    if (nourriture_ < quantite) return false;
    nourriture_ -= quantite;
    return true;
}

void Simulation::signalerAgressionReine() {
    if (reine_) reine_->marquerAgressee();
}

void Simulation::tuerUneEsclavagiste(Position p) {
    for (auto& e : esclavagistes_) {
        if (e->vivante() && e->pos() == p) {
            larvesRecup_ += e->larves();
            e->viderLarves();
            e->mourir(*this);
            return;
        }
    }
}

void Simulation::agirEtVieillirColonie() {
    for (size_t i = 0; i < colonie_.size(); ++i) {
        if (!colonie_[i]->vivante()) continue;
        colonie_[i]->agir(*this);
        colonie_[i]->vieillir(*this);
    }
}

void Simulation::agirEtVieillirEsclavagistes() {
    for (size_t i = 0; i < esclavagistes_.size(); ++i) {
        if (!esclavagistes_[i]->vivante()) continue;
        esclavagistes_[i]->agir(*this);
        esclavagistes_[i]->vieillir(*this);
    }
}

void Simulation::verifierConditionsArret() {
    if (!reine_ || !reine_->vivante()) {
        terminee_ = true;
        if (raisonFin_.empty()) raisonFin_ = "Mort de la reine (vieillesse)";
    } else if (tour_ >= maxTours_) {
        terminee_ = true;
        raisonFin_ = "Limite de tours atteinte";
    }
}

bool Simulation::avancerTour() {
    if (terminee_) return false;
    ++tour_;

    agirEtVieillirColonie();
    agirEtVieillirEsclavagistes();
    grille_.majPheromones();

    if (tour_ >= prochaineEscl_) {
        ajouterEsclavagiste();
        prochaineEscl_ = tour_ + aleaEntier(cfg::ESCLAV_MIN_H, cfg::ESCLAV_MAX_H);
    }

    // Seuls les soldats redefinissent retourCentre()
    if (tour_ % cfg::RETOUR_SOLDAT_H == 0) {
        for (auto& f : colonie_) {
            if (f->vivante()) f->retourCentre();
        }
    }

    if (tour_ % cfg::HEURES_PAR_JOUR == 0) {
        traiterJour();
    }

    nettoyerMorts();
    ecrireLog();
    verifierConditionsArret();
    return !terminee_;
}

bool Simulation::nourrirColonie() {
    if (reine_ && reine_->vivante() && !consommerNourriture(cfg::CONSO_REINE)) {
        reine_->mourir(*this);
        raisonFin_ = "Mort de la reine (famine)";
        return false;
    }

    for (auto& f : colonie_) {
        if (!f->vivante() || f->type() == TypeFourmi::Reine) continue;
        if (!consommerNourriture(cfg::CONSO_FOURMI)) {
            f->mourir(*this);
        }
    }
    return true;
}

void Simulation::nourrirEsclavagistes() {
    for (auto& e : esclavagistes_) {
        if (e->vivante()) e->nourrir(*this);
    }
}

std::unique_ptr<Fourmi> Simulation::creerNouvelleFourmi(Position pos) {
    if (reine_->premiereNaissance()) {
        reine_->validerPremiereNaissance();
        return std::make_unique<Eclaireur>(pos);
    }
    double r = aleaReel();
    if (r < cfg::PROBA_OUVRIERE) return std::make_unique<Ouvriere>(pos);
    if (r < cfg::PROBA_OUVRIERE + cfg::PROBA_SOLDAT) return std::make_unique<Soldat>(pos);
    return std::make_unique<Eclaireur>(pos);
}

void Simulation::genererNaissances() {
    if (!reine_ || !reine_->vivante()) return;
    if (reine_->estAgressee()) {
        reine_->effacerAgression();
        return;
    }

    int nb = cfg::NAISSANCES_JOUR + larvesRecup_;
    larvesRecup_ = 0;
    for (int i = 0; i < nb; ++i) {
        Position p = grille_.caseColonieAleatoire();
        if (grille_.at(p).peutEntrer()) {
            ajouterFourmi(creerNouvelleFourmi(p));
        }
    }
}

void Simulation::traiterJour() {
    if (!nourrirColonie()) return;
    nourrirEsclavagistes();
    genererNaissances();

    int casesRequises = population() / cfg::FOURMIS_PAR_CASE + 1;
    deposerNourriture(grille_.etendreColonie(casesRequises));
}

void Simulation::nettoyerMorts() {
    auto itCol = std::remove_if(colonie_.begin(), colonie_.end(),
        [this](const std::unique_ptr<Fourmi>& f) {
            if (!f->vivante()) {
                if (f.get() == reine_) reine_ = nullptr;
                return true;
            }
            return false;
        });
    colonie_.erase(itCol, colonie_.end());

    auto itEscl = std::remove_if(esclavagistes_.begin(), esclavagistes_.end(),
        [](const std::unique_ptr<Esclavagiste>& e) { return !e->vivante(); });
    esclavagistes_.erase(itEscl, esclavagistes_.end());
}

void Simulation::ecrireLog() {
    if (!log_) return;
    int nbReine = 0, nbOuv = 0, nbEcl = 0, nbSol = 0;
    for (const auto& f : colonie_) {
        if (!f->vivante()) continue;
        switch (f->type()) {
            case TypeFourmi::Reine:     ++nbReine; break;
            case TypeFourmi::Ouvriere:  ++nbOuv;   break;
            case TypeFourmi::Eclaireur: ++nbEcl;   break;
            case TypeFourmi::Soldat:    ++nbSol;   break;
            default: break;
        }
    }
    log_ << tour_ << ' ' << colonie_.size() << ' ' << nbReine << ' '
         << nbOuv << ' ' << nbEcl << ' ' << nbSol << ' '
         << esclavagistes_.size() << ' ' << nourriture_ << '\n';
}

std::ostream& operator<<(std::ostream& os, const Simulation& sim) {
    return os << "Tour " << sim.tour_
              << " (Jour " << (sim.tour_ / cfg::HEURES_PAR_JOUR) << ")"
              << " | Pop: " << sim.colonie_.size()
              << " | Nourr: " << std::fixed << std::setprecision(2) << sim.nourriture_
              << " | Larves volees: " << sim.larvesVolees_
              << " | Raison: " << sim.raisonFin_;
}
