#ifndef FOURMIS_HPP
#define FOURMIS_HPP

#include "Config.hpp"
#include <vector>

class Grille;
class Simulation;

enum class TypeFourmi { Reine, Ouvriere, Eclaireur, Soldat, Esclavagiste };

class Fourmi {
public:
    Fourmi(Position pos, int dureeVie);
    virtual ~Fourmi() = default;

    Position pos() const { return pos_; }
    bool vivante() const { return vivante_; }
    int age() const { return age_; }

    void vieillir(Simulation& sim);
    virtual void mourir(Simulation& sim);

    virtual TypeFourmi type() const = 0;
    virtual bool estMajeure() const { return true; }
    virtual bool estEnnemie() const { return false; }
    virtual void agir(Simulation& sim) = 0;
    virtual void retourCentre() {}

protected:
    bool deplacerVers(Simulation& sim, Position dest);
    bool pasVers(Simulation& sim, Position cible, bool exploreSeulement);
    bool revenirEnArriere(Simulation& sim);
    void deplacerDansColonie(Simulation& sim);

    Position pos_;
    int age_ = 0;
    int dureeVie_;
    bool vivante_ = true;
    std::vector<Position> chemin_;
};

class Reine : public Fourmi {
public:
    explicit Reine(Position pos);

    TypeFourmi type() const override { return TypeFourmi::Reine; }
    void agir(Simulation&) override {}

    void marquerAgressee() { agressee_ = true; }
    bool estAgressee() const { return agressee_; }
    void effacerAgression() { agressee_ = false; }
    bool premiereNaissance() const { return premiereNaissance_; }
    void validerPremiereNaissance() { premiereNaissance_ = false; }

private:
    bool agressee_ = false;
    bool premiereNaissance_ = true;
};

class Ouvriere : public Fourmi {
public:
    explicit Ouvriere(Position pos);

    TypeFourmi type() const override { return TypeFourmi::Ouvriere; }
    bool estMajeure() const override { return age_ >= cfg::MAJORITE_OUV_H; }
    bool porteNourriture() const { return porteNourriture_; }

    void agir(Simulation& sim) override;
    void mourir(Simulation& sim) override;

private:
    void reinitialiserCap();
    void agirMineure(Simulation& sim);
    void chercherNourriture(Simulation& sim);
    bool ramasserSiPresente(Grille& g);
    std::vector<Position> voisinsExploresLibres(const Grille& g) const;
    bool trouverVoisinNourriture(const Grille& g, const std::vector<Position>& voisins, Position& out) const;
    bool trouverVoisinPheromone(const Grille& g, const std::vector<Position>& voisins, Position precedent, Position& out) const;
    Position choisirVoisinParCap(const Grille& g, const std::vector<Position>& voisins, Position precedent);
    Position choisirVoisinRecherche(const Grille& g, const std::vector<Position>& voisins);
    void rentrerAuNid(Simulation& sim);
    void livrerAuNid(Simulation& sim);
    void deposerPheromoneRetour(Grille& g);
    bool entrerDansColonieVoisine(Simulation& sim);

    bool porteNourriture_ = false;
    double reservePhero_ = cfg::PHERO_RESERVE;
    int dirX_ = 0;
    int dirY_ = 0;
};

class Eclaireur : public Fourmi {
public:
    explicit Eclaireur(Position pos);

    TypeFourmi type() const override { return TypeFourmi::Eclaireur; }
    bool estMajeure() const override { return age_ >= cfg::MAJORITE_ECL_H; }
    void agir(Simulation& sim) override;

private:
    void explorer(Simulation& sim);

    int dirX_ = 1;
    int dirY_ = 0;
};

class Soldat : public Fourmi {
public:
    explicit Soldat(Position pos);

    TypeFourmi type() const override { return TypeFourmi::Soldat; }
    void agir(Simulation& sim) override;
    void retourCentre() override { retourEnCours_ = true; }

private:
    bool revenirVersCentre(Simulation& sim);
    void patrouiller(Simulation& sim);

    bool retourEnCours_ = false;
};

class Esclavagiste : public Fourmi {
public:
    explicit Esclavagiste(Position coinDepart);

    TypeFourmi type() const override { return TypeFourmi::Esclavagiste; }
    bool estEnnemie() const override { return true; }
    int larves() const { return larves_; }
    void viderLarves() { larves_ = 0; }

    void agir(Simulation& sim) override;
    void nourrir(Simulation& sim);

private:
    void avancerVersColonie(Simulation& sim);
    void revenirAuCoin(Simulation& sim);

    Position coinDepart_;
    int larves_ = 0;
    int joursSansManger_ = 0;
    bool retour_ = false;
};

#endif
