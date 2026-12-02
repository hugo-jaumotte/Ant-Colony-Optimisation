#pragma once
#include <iostream>
#include <fstream>
#include <sstream>
#include <vector>
#include <iomanip>
#include <string>
#include "Machine.h"

// Parametres de l'algorithme, lus depuis le fichier CSV au demarrage.
// Les valeurs ci-dessous sont les valeurs par defaut (anciens #define).
struct Parametres {
    int         ants_per_cycle = 5;                 // ANTS_PER_CYCLE
    std::string dataset_path   = "Base/20_10.txt";  // DATASET_PATH
    int         runtime        = 59;                // RUNTIME (secondes)
    float       q              = 100.0f;            // Q
    float       rho            = 0.02f;             // RHO
    float       start          = 80.0f;             // START
    float       tau_min        = 2.0f;              // TAU_MIN
    float       tau_max        = 80.0f;             // TAU_MAX
    std::string log_dir        = "logs";            // LOG_DIR (sous-dossier des logs CSV)
};

// Instance globale des parametres (definie dans Tools.cpp)
extern Parametres params;

// Lit le CSV (ligne 1 = noms des colonnes, ligne 2 = valeurs).
// Separateur ';' ou ','. Retourne false si le fichier est illisible ou invalide.
bool load_params(const std::string& path);

// Affiche les parametres actuellement utilises
void print_params();

// Un "nouveau meilleur" trouve pendant l'execution
struct Evenement {
    int       iteration;
    long long temps_ms;
    int       makespan;
};

// Resultats finaux d'une execution
struct Resultats {
    std::string dataset_name;      // nom du dataset (sans dossier ni extension)
    int         nbr_jobs     = 0;
    int         nbr_machines = 0;
    int         iterations   = 0;
    long long   duree_ms     = 0;
    int         makespan     = -1; // -1 = aucune solution complete
};

// Ecrit les logs CSV dans params.log_dir (le dossier est cree si besoin) :
//   <dataset>_<date>_resume.csv    : parametres + resultats finaux
//   <dataset>_<date>_evolution.csv : chaque "nouveau meilleur" (iteration, temps, makespan)
//   <dataset>_<date>_planning.csv  : planning de la meilleure solution (machine, job, debut, fin)
// machines peut etre nullptr s'il n'y a pas de solution. Retourne false en cas d'erreur d'ecriture.
bool write_logs(const Resultats& res, const std::vector<Evenement>& events, std::vector<Machine*>* machines);

// Load the dataset and return it
std::vector<std::vector<int>> load(std::string& path);

void print_dataset(std::vector<std::vector<int>>& dataset);
