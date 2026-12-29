#ifndef GRILLE_HPP
#define GRILLE_HPP

#include "Config.hpp"
#include <string>
#include <utility>
#include <vector>

enum class TypeCase { Vierge, Obstacle, Colonie };

struct Case {
    TypeCase type = TypeCase::Vierge;
    double nourriture = 0.0;
    double pheromones = 0.0;
    double pheroCumul = 0.0;
    bool exploree = false;
    int nbColonie = 0;
    int nbEsclav = 0;

    bool estObstacle() const { return type == TypeCase::Obstacle; }
    bool estColonie() const { return type == TypeCase::Colonie; }
    int capacite() const {
        if (estObstacle()) return 0;
        return estColonie() ? cfg::CAPACITE_COLONIE : cfg::CAPACITE_CASE;
    }
    bool peutEntrer() const { return (nbColonie + nbEsclav) < capacite(); }
};

class Grille {
public:
    Grille(int largeur = cfg::LARGEUR, int hauteur = cfg::HAUTEUR);

    int largeur() const { return largeur_; }
    int hauteur() const { return hauteur_; }
    Position centre() const { return {largeur_ / 2, hauteur_ / 2}; }
    bool dansLimites(Position p) const;

    Case& at(Position p);
    const Case& at(Position p) const;
    const Case& at(int x, int y) const { return cases_[y * largeur_ + x]; }

    std::vector<Position> voisins4(Position p) const;
    std::vector<Position> voisins8(Position p) const;
    std::vector<Position> coins() const;

    void generer();
    double etendreColonie(int tailleCible);
    void deposerPheromones(Position p, double quantite);
    void majPheromones();
    void exporterHeatmap(const std::string& fichier = "pheromones.dat") const;
    double preleverNourriture(Position p, double quantite);
    void ajouterNourriture(Position p, double quantite);
    int nbCasesColonie() const { return (int)colonie_.size(); }
    Position caseColonieAleatoire() const;

private:
    int idx(Position p) const { return p.y * largeur_ + p.x; }

    void placerObstacles();
    bool estCandidateObstacle(Position p) const;
    std::vector<Position> voisinsValidesPourBloc(const std::vector<Position>& bloc) const;
    std::vector<Position> construireBlocObstacle(Position depart, int taille) const;
    bool tenterPlacerBlocObstacle(int taille);
    void assurerConnectivite();
    std::vector<bool> marquerCasesAccessibles() const;
    void relierCoinsInaccessibles(std::vector<bool>& visite);
    void comblerPochesIsolees(const std::vector<bool>& visite);
    void placerNourriture();
    void placerPetitsStocks();
    void placerGrosStocks();

    std::vector<std::pair<int, double>> evaporerEtCollecterDiffusions();
    void appliquerDiffusions(const std::vector<std::pair<int, double>>& apports);
    void nettoyerPheromonesInactives();

    int largeur_;
    int hauteur_;
    std::vector<Case> cases_;
    std::vector<Position> colonie_;
    std::vector<int> pheroActives_;
    std::vector<bool> estActive_;
};

#endif
