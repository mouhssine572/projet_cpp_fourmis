#ifndef SIMULATION_HPP
#define SIMULATION_HPP

#include "Fourmis.hpp"
#include "Grille.hpp"
#include <fstream>
#include <memory>
#include <ostream>
#include <string>
#include <vector>

class Simulation {
public:
    Simulation(int maxTours = cfg::VIE_REINE_H, unsigned int seed = 0);
    ~Simulation();

    bool avancerTour();
    bool terminee() const { return terminee_; }

    Grille& grille() { return grille_; }
    const Grille& grille() const { return grille_; }
    const std::vector<std::unique_ptr<Fourmi>>& colonie() const { return colonie_; }
    const std::vector<std::unique_ptr<Esclavagiste>>& esclavagistes() const { return esclavagistes_; }

    int tour() const { return tour_; }
    int population() const { return (int)colonie_.size(); }
    double nourriture() const { return nourriture_; }
    int larvesVolees() const { return larvesVolees_; }
    const std::string& raisonFin() const { return raisonFin_; }

    void deposerNourriture(double quantite) { nourriture_ += quantite; }
    bool consommerNourriture(double quantite);
    void signalerAgressionReine();
    void tuerUneEsclavagiste(Position p);
    void enregistrerVolLarves(int n) { larvesVolees_ += n; }

    friend std::ostream& operator<<(std::ostream& os, const Simulation& sim);

private:
    void ajouterFourmi(std::unique_ptr<Fourmi> f);
    void ajouterEsclavagiste();
    void agirEtVieillirColonie();
    void agirEtVieillirEsclavagistes();
    void traiterJour();
    bool nourrirColonie();
    void nourrirEsclavagistes();
    void genererNaissances();
    std::unique_ptr<Fourmi> creerNouvelleFourmi(Position pos);
    void nettoyerMorts();
    void verifierConditionsArret();
    void ecrireLog();

    Grille grille_;
    std::vector<std::unique_ptr<Fourmi>> colonie_;
    std::vector<std::unique_ptr<Esclavagiste>> esclavagistes_;
    Reine* reine_ = nullptr;

    int tour_ = 0;
    int maxTours_;
    double nourriture_ = cfg::NOURRITURE_INIT;
    int larvesRecup_ = 0;
    int larvesVolees_ = 0;
    int prochaineEscl_ = 0;
    bool terminee_ = false;
    std::string raisonFin_;
    std::ofstream log_;
};

#endif
