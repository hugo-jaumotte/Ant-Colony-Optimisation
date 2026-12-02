#include <iostream>
#include <filesystem>
#include "Tools.h"
#include <string>
#include <chrono>
#include "Machine.h"
#include "Solution.h"
#include "Pheromones.h"

// Les parametres (ANTS_PER_CYCLE, DATASET_PATH, RUNTIME, Q, RHO, START, TAU_MIN, TAU_MAX)
// sont lus dans un fichier CSV. Par defaut : "parametres.csv" dans le repertoire de travail,
// ou le chemin passe en premier argument : aco.exe mon_fichier.csv
#define PARAMS_PATH_DEFAULT "parametres.csv"

int main(int argc, char* argv[]){
    // Loading the parameters
    std::string params_path = (argc > 1) ? argv[1] : PARAMS_PATH_DEFAULT;
    if (!load_params(params_path)) {
        return 1;
    }
    print_params();

    auto start = std::chrono::steady_clock::now();
    auto deadline = start + std::chrono::seconds(params.runtime);
    int iteration = 0;

    // Loading the dataset and store it into a 2 dimension vector
    std::cout << "Repertoire de travail : "<< std::filesystem::current_path() << std::endl;
    std::string path = params.dataset_path;
    // Nom du dataset (sans dossier ni extension) pour nommer les logs : "Base/20_10.txt" -> "20_10"
    const std::string dataset_name = std::filesystem::path(path).stem().string();
    std::vector<std::vector<int>> dataset = load(path);
    if (dataset.empty()) {
        std::cerr << "Dataset vide ou introuvable : " << path << std::endl;
        return 1;
    }
    print_dataset(dataset);

    // Une ligne par job ; chaque ligne contient des paires (machine, duree)
    int nbr_jobs = dataset.size();
    int nbr_machines = dataset[0].size()/2;

    Pheromones pheromones = Pheromones(nbr_machines, nbr_jobs);
    //pheromones.print();

    // Vector containing the solutions (the most recent ones)
    std::vector<Solution*> solutions;

    // Vector containing the best solution
    std::vector<Solution*> best_solution;

    // Historique des "nouveau meilleur" (pour les logs CSV)
    std::vector<Evenement> events;

    bool run = 1;

    // We run the calculation function until the end of the timer
    while (std::chrono::steady_clock::now() < deadline) {
        for (int i = 0; i < params.ants_per_cycle; i++){
            // The solution class is correspond to the ants, an object = one ant
            solutions.push_back(new Solution(dataset, nbr_machines, nbr_jobs, &pheromones));
            iteration++;

            //std::cout << "nbr iteration : " << iteration << std::endl;
            //auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - start);
            //std::cout << duration.count() << "ms" << std::endl << std::endl;

            if (std::chrono::steady_clock::now() >= deadline) {
                run = 0;
                break;
            }
        }

        if (run!=1) break;

        pheromones.evaporate();
        //pheromones.print();
        
        for (int i = 0; i < params.ants_per_cycle; i++) {
            int makespan = solutions[0]->get_makespan();
            std::vector<Machine*>& machines = solutions[0]->get_machines();

            for (int m = 0; m < machines.size(); m++) {
                std::vector<Taches>& planning = machines[m]->return_planning();
                int n = planning.size();
                if (n == 0) continue;

                // début (ligne 0) -> premier job (colonne = job)
                pheromones.update(m, 0, planning[0].job, makespan);

                // job i (ligne job+1) -> job i+1 (colonne = job)
                for (int k = 0; k < n - 1; k++) {
                    pheromones.update(m, planning[k].job + 1, planning[k + 1].job, makespan);
                }

                // dernier job (ligne job+1) -> fin (dernière colonne = nbr_jobs)
                pheromones.update(m, planning[n - 1].job + 1, nbr_jobs, makespan);
            }

            // Compare the solution for this cycle to the best solution and chose the best makespan
            if (best_solution.empty()) {
                best_solution.push_back(solutions[0]);
                solutions.erase(solutions.begin());

                long long elapsed_ms = std::chrono::duration_cast<std::chrono::milliseconds>(
                    std::chrono::steady_clock::now() - start).count();
                events.push_back({ iteration, elapsed_ms, makespan });
                std::cout << "nouveau meilleur : " << makespan
                    << " (iteration " << iteration << ", " << elapsed_ms << " ms)" << std::endl;
            }
            else if(best_solution[0]->get_makespan() > makespan){
                delete best_solution[0];
                best_solution.erase(best_solution.begin());
                
                best_solution.push_back(solutions[0]);
                solutions.erase(solutions.begin());

                long long elapsed_ms = std::chrono::duration_cast<std::chrono::milliseconds>(
                    std::chrono::steady_clock::now() - start).count();
                events.push_back({ iteration, elapsed_ms, makespan });
                std::cout << "nouveau meilleur : " << makespan
                    << " (iteration " << iteration << ", " << elapsed_ms << " ms)" << std::endl;
            }
            else {
                delete solutions[0];
                solutions.erase(solutions.begin());
            }
        }
    }

    std::cout << "nbr iteration : " << iteration << std::endl;
    auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - start);
    std::cout << duration.count() << "ms" << std::endl << std::endl;

    // Solutions du dernier cycle interrompu par le timer (jamais evaluees) : on les libere
    for (Solution* s : solutions) delete s;
    solutions.clear();

    // Resultats finaux (affichage + logs)
    Resultats res;
    res.dataset_name = dataset_name;
    res.nbr_jobs = nbr_jobs;
    res.nbr_machines = nbr_machines;
    res.iterations = iteration;
    res.duree_ms = duration.count();

    // Si le temps est ecoule avant la fin du 1er cycle, il n'y a pas de meilleure solution
    if (best_solution.empty()) {
        std::cout << "Aucune solution complete avant la fin du temps imparti (RUNTIME trop court)." << std::endl;
        write_logs(res, events, nullptr);
        return 0;
    }

    res.makespan = best_solution[0]->get_makespan();
    std::cout << "makespan : " << res.makespan << std::endl;

    //pheromones.print();

    write_logs(res, events, &best_solution[0]->get_machines());

    delete best_solution[0];

    return 0;
}
