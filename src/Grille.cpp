#include "Grille.hpp"
#include <algorithm>
#include <fstream>
#include <queue>

static int tirerTailleObstacle() {
    double r = aleaReel();
    if (r < 0.50) return 1;
    if (r < 0.80) return 2;
    if (r < 0.90) return 3;
    if (r < 0.95) return 4;
    if (r < 0.99) return 5;
    return 6;
}

static bool estZoneProtegee(Position p, const Grille& grille) {
    if (p.dist2(grille.centre()) <= 4) return true;
    for (Position coin : grille.coins()) {
        if (p.dist2(coin) <= 2) return true;
    }
    return false;
}

static Position tirerPositionPresDuBord(int largeur, int hauteur) {
    const int marge = 8;
    int bord = aleaEntier(0, 3);
    if (bord == 0) return {aleaEntier(marge, largeur - 1 - marge), aleaEntier(2, marge)};
    if (bord == 1) return {aleaEntier(marge, largeur - 1 - marge), aleaEntier(hauteur - 1 - marge, hauteur - 3)};
    if (bord == 2) return {aleaEntier(2, marge), aleaEntier(marge, hauteur - 1 - marge)};
    return {aleaEntier(largeur - 1 - marge, largeur - 3), aleaEntier(marge, hauteur - 1 - marge)};
}

Grille::Grille(int largeur, int hauteur)
    : largeur_(largeur % 2 == 0 ? largeur + 1 : largeur),
      hauteur_(hauteur % 2 == 0 ? hauteur + 1 : hauteur),
      cases_(largeur_ * hauteur_),
      estActive_(largeur_ * hauteur_, false) {
    assert(largeur_ > 0 && hauteur_ > 0);
}

bool Grille::dansLimites(Position p) const {
    return p.x >= 0 && p.x < largeur_ && p.y >= 0 && p.y < hauteur_;
}

Case& Grille::at(Position p) {
    assert(dansLimites(p));
    return cases_[idx(p)];
}

const Case& Grille::at(Position p) const {
    assert(dansLimites(p));
    return cases_[idx(p)];
}

std::vector<Position> Grille::voisins4(Position p) const {
    static const int dx[4] = {1, -1, 0, 0};
    static const int dy[4] = {0, 0, 1, -1};
    std::vector<Position> res;
    res.reserve(4);
    for (int i = 0; i < 4; ++i) {
        Position v{p.x + dx[i], p.y + dy[i]};
        if (dansLimites(v)) res.push_back(v);
    }
    return res;
}

std::vector<Position> Grille::voisins8(Position p) const {
    std::vector<Position> res;
    res.reserve(8);
    for (int dy = -1; dy <= 1; ++dy) {
        for (int dx = -1; dx <= 1; ++dx) {
            if (dx == 0 && dy == 0) continue;
            Position v{p.x + dx, p.y + dy};
            if (dansLimites(v)) res.push_back(v);
        }
    }
    return res;
}

std::vector<Position> Grille::coins() const {
    return {{0, 0}, {largeur_ - 1, 0}, {0, hauteur_ - 1}, {largeur_ - 1, hauteur_ - 1}};
}

void Grille::generer() {
    std::fill(cases_.begin(), cases_.end(), Case{});
    colonie_.clear();
    pheroActives_.clear();
    std::fill(estActive_.begin(), estActive_.end(), false);

    Position c = centre();
    at(c).type = TypeCase::Colonie;
    at(c).exploree = true;
    colonie_.push_back(c);

    placerObstacles();
    assurerConnectivite();
    placerNourriture();
}

bool Grille::estCandidateObstacle(Position p) const {
    if (estZoneProtegee(p, *this) || at(p).estObstacle()) return false;
    for (Position v : voisins4(p)) {
        if (at(v).estObstacle()) return false;
    }
    return true;
}

std::vector<Position> Grille::voisinsValidesPourBloc(const std::vector<Position>& bloc) const {
    std::vector<Position> libres;
    for (Position base : bloc) {
        for (Position v : voisins4(base)) {
            if (estCandidateObstacle(v) &&
                std::find(bloc.begin(), bloc.end(), v) == bloc.end() &&
                std::find(libres.begin(), libres.end(), v) == libres.end()) {
                libres.push_back(v);
            }
        }
    }
    return libres;
}

std::vector<Position> Grille::construireBlocObstacle(Position depart, int taille) const {
    std::vector<Position> bloc = {depart};
    for (int k = 1; k < taille; ++k) {
        std::vector<Position> libres = voisinsValidesPourBloc(bloc);
        if (libres.empty()) return {};
        bloc.push_back(choisirAuHasard(libres));
    }
    return bloc;
}

bool Grille::tenterPlacerBlocObstacle(int taille) {
    for (int essai = 0; essai < 40; ++essai) {
        Position depart{aleaEntier(0, largeur_ - 1), aleaEntier(0, hauteur_ - 1)};
        if (!estCandidateObstacle(depart)) continue;

        std::vector<Position> bloc = construireBlocObstacle(depart, taille);
        if (static_cast<int>(bloc.size()) != taille) continue;

        for (Position p : bloc) at(p).type = TypeCase::Obstacle;
        return true;
    }
    return false;
}

void Grille::placerObstacles() {
    const int cible = static_cast<int>(largeur_ * hauteur_ * cfg::RATIO_OBSTACLES);
    int places = 0;

    for (int blocsEssais = 0; places < cible && blocsEssais < cible * 2; ++blocsEssais) {
        int taille = tirerTailleObstacle();
        if (places + taille > cible) taille = cible - places;
        if (tenterPlacerBlocObstacle(taille)) places += taille;
    }
}

std::vector<bool> Grille::marquerCasesAccessibles() const {
    std::vector<bool> visite(largeur_ * hauteur_, false);
    std::queue<Position> file;
    file.push(centre());
    visite[idx(centre())] = true;

    while (!file.empty()) {
        Position p = file.front();
        file.pop();
        for (Position v : voisins8(p)) {
            int i = idx(v);
            if (!visite[i] && !cases_[i].estObstacle()) {
                visite[i] = true;
                file.push(v);
            }
        }
    }
    return visite;
}

void Grille::relierCoinsInaccessibles(std::vector<bool>& visite) {
    Position c = centre();
    for (Position coin : coins()) {
        if (visite[idx(coin)]) continue;
        Position p = coin;
        while (!visite[idx(p)]) {
            at(p).type = TypeCase::Vierge;
            visite[idx(p)] = true;
            if (p.x < c.x) ++p.x; else if (p.x > c.x) --p.x;
            if (p.y < c.y) ++p.y; else if (p.y > c.y) --p.y;
        }
    }
}

void Grille::comblerPochesIsolees(const std::vector<bool>& visite) {
    for (int i = 0; i < largeur_ * hauteur_; ++i) {
        if (!visite[i] && !cases_[i].estObstacle()) {
            cases_[i].type = TypeCase::Obstacle;
        }
    }
}

void Grille::assurerConnectivite() {
    std::vector<bool> visite = marquerCasesAccessibles();
    relierCoinsInaccessibles(visite);
    comblerPochesIsolees(visite);
}

void Grille::placerNourriture() {
    placerPetitsStocks();
    placerGrosStocks();
}

void Grille::placerPetitsStocks() {
    int nbPetits = std::max(1, static_cast<int>(largeur_ * hauteur_ * cfg::RATIO_PETITE_NOURR));
    for (int n = 0, essais = 0; n < nbPetits && essais < nbPetits * 200; ++essais) {
        Position p{aleaEntier(0, largeur_ - 1), aleaEntier(0, hauteur_ - 1)};
        if (at(p).type != TypeCase::Vierge || at(p).nourriture > 0.0) continue;

        bool adjacentNourr = false;
        for (Position v : voisins8(p)) {
            if (at(v).nourriture > 0.0) { adjacentNourr = true; break; }
        }
        if (adjacentNourr) continue;

        at(p).nourriture = cfg::VALEUR_PETITE_NOURR;
        ++n;
    }
}

void Grille::placerGrosStocks() {
    for (int s = 0; s < 2; ++s) {
        for (int essais = 0; essais < 500; ++essais) {
            Position p = tirerPositionPresDuBord(largeur_, hauteur_);
            std::vector<Position> bloc = {p};
            for (Position v : voisins4(p)) bloc.push_back(v);
            if (bloc.size() < 5) continue;

            bool libre = true;
            for (Position b : bloc) {
                if (at(b).type != TypeCase::Vierge || at(b).nourriture > 0.0) {
                    libre = false;
                    break;
                }
            }
            if (!libre) continue;

            for (Position b : bloc) at(b).nourriture = cfg::VALEUR_GROS_STOCK / 5.0;
            break;
        }
    }
}

double Grille::etendreColonie(int tailleCible) {
    double recuperee = 0.0;
    while (static_cast<int>(colonie_.size()) < tailleCible) {
        std::vector<Position> candidates;
        for (Position c : colonie_) {
            for (Position v : voisins4(c)) {
                if (at(v).type == TypeCase::Vierge) candidates.push_back(v);
            }
        }
        if (candidates.empty()) break;

        Position choisie = choisirAuHasard(candidates);
        Case& c = at(choisie);
        if (c.nourriture > 0.0) {
            recuperee += c.nourriture;
            c.nourriture = 0.0;
        }
        c.type = TypeCase::Colonie;
        c.exploree = true;
        colonie_.push_back(choisie);
    }
    return recuperee;
}

void Grille::deposerPheromones(Position p, double quantite) {
    if (quantite <= 0.0) return;
    int i = idx(p);
    cases_[i].pheromones = std::min(cfg::PHERO_MAX, cases_[i].pheromones + quantite);
    cases_[i].pheroCumul += quantite;
    if (!estActive_[i] && cases_[i].pheromones > 0.01) {
        estActive_[i] = true;
        pheroActives_.push_back(i);
    }
}

std::vector<std::pair<int, double>> Grille::evaporerEtCollecterDiffusions() {
    std::vector<std::pair<int, double>> apports;
    apports.reserve(pheroActives_.size() * 4);

    for (int i : pheroActives_) {
        double avant = cases_[i].pheromones;
        double reste = avant * (1.0 - cfg::PHERO_EVAPORATION);
        double part  = avant * cfg::PHERO_DIFFUSION;
        Position p{i % largeur_, i / largeur_};

        int nbVoisins = 0;
        for (Position v : voisins4(p)) {
            int iv = idx(v);
            if (!cases_[iv].estObstacle()) {
                apports.push_back({iv, part});
                ++nbVoisins;
            }
        }
        cases_[i].pheromones = std::max(0.0, reste - part * nbVoisins);
    }
    return apports;
}

void Grille::appliquerDiffusions(const std::vector<std::pair<int, double>>& apports) {
    for (const auto& a : apports) {
        cases_[a.first].pheromones = std::min(cfg::PHERO_MAX, cases_[a.first].pheromones + a.second);
        if (!estActive_[a.first] && cases_[a.first].pheromones > 0.01) {
            estActive_[a.first] = true;
            pheroActives_.push_back(a.first);
        }
    }
}

void Grille::nettoyerPheromonesInactives() {
    std::vector<int> suivantes;
    suivantes.reserve(pheroActives_.size());
    for (int i : pheroActives_) {
        if (cases_[i].pheromones > 0.01) {
            suivantes.push_back(i);
        } else {
            cases_[i].pheromones = 0.0;
            estActive_[i] = false;
        }
    }
    pheroActives_ = std::move(suivantes);
}

void Grille::majPheromones() {
    if (pheroActives_.empty()) return;
    std::vector<std::pair<int, double>> apports = evaporerEtCollecterDiffusions();
    appliquerDiffusions(apports);
    nettoyerPheromonesInactives();
}

double Grille::preleverNourriture(Position p, double quantite) {
    Case& c = at(p);
    double pris = std::min(c.nourriture, quantite);
    c.nourriture -= pris;
    return pris;
}

void Grille::ajouterNourriture(Position p, double quantite) {
    at(p).nourriture += quantite;
}

Position Grille::caseColonieAleatoire() const {
    return choisirAuHasard(colonie_);
}

void Grille::exporterHeatmap(const std::string& fichier) const {
    std::ofstream out(fichier);
    if (!out) return;
    for (int y = 0; y < hauteur_; ++y) {
        for (int x = 0; x < largeur_; ++x) {
            if (x > 0) out << ' ';
            out << at(x, y).pheroCumul;
        }
        out << '\n';
    }
}
