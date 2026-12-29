#include "Affichage.hpp"
#include "Simulation.hpp"
#include <exception>
#include <iomanip>
#include <iostream>
#include <memory>
#include <stdexcept>
#include <string>

struct Options {
    bool modeGui = false;
    int maxTours = cfg::VIE_REINE_H;
    unsigned int seed = 0;
    bool aide = false;
};

static void afficherAide(const char* prog) {
    std::cout << "Usage: " << prog << " [options]\n"
              << "  --gui        Ouvre la fenetre SFML (Espace: pause, +/-: vitesse, R: relancer, Q: quitter)\n"
              << "  --tours N    Nombre max de tours (defaut: " << cfg::VIE_REINE_H << " = 10 ans)\n"
              << "  --seed N     Graine aleatoire (defaut: 0 = aleatoire)\n"
              << "  --help       Affiche cette aide\n";
}

static int lireEntier(const std::string& val, const std::string& nom) {
    size_t pos = 0;
    int res = std::stoi(val, &pos);
    if (pos != val.size()) {
        throw std::invalid_argument("Valeur invalide pour " + nom + " : " + val);
    }
    return res;
}

static unsigned int lireGraine(const std::string& val) {
    if (val.empty() || val[0] == '-') {
        throw std::invalid_argument("Graine invalide : " + val);
    }
    size_t pos = 0;
    unsigned long res = std::stoul(val, &pos);
    if (pos != val.size()) {
        throw std::invalid_argument("Graine invalide : " + val);
    }
    return static_cast<unsigned int>(res);
}

static Options lireOptions(int argc, char* argv[]) {
    Options opt;
    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];
        if (arg == "--gui") {
            opt.modeGui = true;
        } else if (arg == "--tours" && i + 1 < argc) {
            opt.maxTours = lireEntier(argv[++i], "--tours");
        } else if (arg == "--seed" && i + 1 < argc) {
            opt.seed = lireGraine(argv[++i]);
        } else if (arg == "--help" || arg == "-h") {
            opt.aide = true;
            return opt;
        } else {
            throw std::invalid_argument("Option inconnue ou valeur manquante : " + arg);
        }
    }
    return opt;
}

static bool executerGui(std::unique_ptr<Simulation>& sim, int maxTours) {
    Affichage ui;
    if (!ui.ouvrir(*sim)) return false;

    while (ui.estOuvert()) {
        while (ui.estOuvert() && !sim->terminee()) {
            ui.gererEvenements();
            if (ui.consommerRelance()) {
                std::cout << "[GUI] Relance d'une nouvelle simulation...\n";
                sim = std::make_unique<Simulation>(maxTours, 0);
                continue;
            }
            if (ui.pretPourAvancer()) {
                for (int k = 0; k < ui.toursParPas() && !sim->terminee(); ++k) {
                    sim->avancerTour();
                }
            }
            ui.dessiner(*sim);
        }
        if (ui.estOuvert() && sim->terminee()) {
            std::cout << "[GUI] Fin - " << *sim << " (R: relancer, Q/Echap: quitter)\n";
            ui.attendreFermeture(*sim);
        }
        if (ui.estOuvert() && ui.consommerRelance()) {
            std::cout << "[GUI] Relance d'une nouvelle simulation...\n";
            sim = std::make_unique<Simulation>(maxTours, 0);
        } else {
            break;
        }
    }
    return true;
}

static void executerConsole(Simulation& sim) {
    while (sim.avancerTour()) {
        if (sim.tour() % (100 * cfg::HEURES_PAR_JOUR) == 0) {
            std::cout << "Jour " << (sim.tour() / cfg::HEURES_PAR_JOUR)
                      << " | Pop: " << sim.population()
                      << " | Nourr: " << std::fixed << std::setprecision(2)
                      << sim.nourriture() << "\n";
        }
    }
}

static void afficherResume(const Simulation& sim) {
    std::cout << "Fin - " << sim << "\n"
              << "Donnees ecrites dans evolution.txt et pheromones.dat\n";
}

int main(int argc, char* argv[]) {
    try {
        Options opt = lireOptions(argc, argv);
        if (opt.aide) {
            afficherAide(argv[0]);
            return 0;
        }

        auto sim = std::make_unique<Simulation>(opt.maxTours, opt.seed);
        if (opt.modeGui) {
            if (!executerGui(sim, opt.maxTours)) return 1;
        } else {
            executerConsole(*sim);
        }

        afficherResume(*sim);
        return 0;
    } catch (const std::exception& e) {
        std::cerr << "Erreur : " << e.what() << "\n";
        afficherAide(argv[0]);
        return 1;
    }
}
