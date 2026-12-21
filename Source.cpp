#include <iostream>
#include <filesystem>
#include <string>
#include <vector>
#include <chrono>
#include "Tools.h"
#include "Machine.h"
#include "Solution.h"
#include "Pheromones.h"

#define ANTS_PER_CYCLE 32
#define DATASET_PATH "Base/20_10.txt"
#define RUNTIME 59
#define GLOBAL_BEST_EVERY 5
#define IS_ZERO 0

#define RUN_NUMBER 10


int main(){

    std::vector<int> best_makespan_per_run;
    
    for (int k = 0; k < RUN_NUMBER; k++) {
        auto start = std::chrono::steady_clock::now();
        auto deadline = start + std::chrono::seconds(RUNTIME);
        int iteration = 0;
        int since_reset = 0;

        // Loading the dataset and store it into a 2 dimension vector
        std::cout << "Repertoire de travail : " << std::filesystem::current_path() << std::endl;
        const std::string path = DATASET_PATH;
        std::vector<std::vector<int>> dataset = load(path);
        if (dataset.empty()) {
            std::cerr << "Dataset vide ou introuvable : " << path << std::endl;
            return 1;
        }
        print_dataset(dataset);

        // One line per job, each contain a pair of machine and job
        int nbr_jobs = dataset.size();
        int nbr_machines = dataset[0].size() / 2;

        Pheromones pheromones = Pheromones(nbr_machines, nbr_jobs);
        //pheromones.print();

        // Vector containing the solutions (the most recent ones)
        std::vector<Solution*> solutions;

        // Vector containing the best solution
        std::vector<Solution*> best_solution;

        // We run the calculation function until the end of the timer
        int cycle = 0;

        while (std::chrono::steady_clock::now() < deadline) {
            // We define the size of the vector containing the solution of the cycle in advance (for parallelization purpose)
            solutions.resize(ANTS_PER_CYCLE);

            // We generate the paralelized solutions
            #pragma omp parallel for schedule(static)
            for (int i = 0; i < ANTS_PER_CYCLE; i++) {
                solutions[i] = new Solution(dataset, nbr_machines, nbr_jobs, &pheromones);
            }
            iteration += ANTS_PER_CYCLE;

            // We define the best ant of the cycle
            int ib = 0;
            for (int i = 1; i < (int)solutions.size(); i++)
                if (solutions[i]->get_makespan() < solutions[ib]->get_makespan()) ib = i;
            Solution* meilleure = solutions[ib];

            // We check if this ant is better than the previous best one
            if (best_solution.empty() || meilleure->get_makespan() < best_solution[0]->get_makespan()) {
                if (!best_solution.empty()) {
                    delete best_solution[0];
                }
                else {
                    pheromones.set(meilleure->get_makespan());
                }

                best_solution.assign(1, meilleure);

                long long elapsed_ms = std::chrono::duration_cast<std::chrono::milliseconds>(
                    std::chrono::steady_clock::now() - start).count();
                std::cout << "nouveau meilleur : " << meilleure->get_makespan() << " (iteration " << iteration << ", " << elapsed_ms << " ms)" << std::endl;
            }

            Solution* depot = (++cycle % GLOBAL_BEST_EVERY == IS_ZERO) ? best_solution[0] : meilleure;

            int makespan = depot->get_makespan();
            // Evaporation of the pheromones and update off the pheromone for the best solution

            pheromones.evaporate(best_solution[0]->get_makespan());
            std::vector<Machine*>& machines = depot->get_machines();

            for (int m = 0; m < (int)machines.size(); m++) {
                std::vector<Taches>& planning = machines[m]->return_planning();
                int n = planning.size();
                if (n == 0) continue;

                pheromones.update(m, 0, planning[0].job, makespan, best_solution[0]->get_makespan());
                for (int k = 0; k < n - 1; k++) {
                    pheromones.update(m, planning[k].job + 1, planning[k + 1].job, makespan, best_solution[0]->get_makespan());
                }
                pheromones.update(m, planning[n - 1].job + 1, nbr_jobs, makespan, best_solution[0]->get_makespan());
            }

            /*if (cycle % 2000 == 0) {
                long long sum = 0;
                for (Solution* s : solutions) sum += s->get_makespan();
                std::cout << "cycle " << cycle
                    << " | moyenne : " << sum / (long long)solutions.size()
                    << " | meilleure du cycle : " << meilleure->get_makespan()
                    << " | global : " << best_solution[0]->get_makespan() << std::endl;
            }*/

            // We delete all the solution exept the best one and clear the vector containing them so that we can use them again on the next itération
            // The best solution is still in best_solution[0] we just remote its pointer on the  solutions vector
            for (Solution* s : solutions)
                if (s != best_solution[0]) delete s;
            solutions.clear();
        }

        std::cout << "nbr iteration : " << iteration << std::endl;
        auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - start);
        std::cout << duration.count() << "ms" << std::endl << std::endl;

        // When the timer ends, the last solutions are not evaluated, so we free them here
        for (Solution* s : solutions) delete s;
        solutions.clear();

        std::cout << "makespan : " << best_solution[0]->get_makespan() << std::endl;

        best_makespan_per_run.push_back(best_solution[0]->get_makespan());

        // Export the best solution to results/<dataset_name>.json
        save_json(path, best_solution[0]->get_makespan(), best_solution[0]->get_machines(), nbr_jobs);

        //pheromones.print();
        //print_machine(best_solution[0]->get_machines());

        delete best_solution[0];
    }

    float mean = vect_mean(best_makespan_per_run);
    std::cout << std::endl << "Runs : " << RUN_NUMBER << std::endl << std::endl;
    std::cout << "Moyenne : " << mean << std::endl;
    std::cout << "Minimum : " << minimum(best_makespan_per_run) << std::endl;
    std::cout << "Ecart-type : " << std::pow(variance(best_makespan_per_run, mean),0.5) << std::endl;

    return 0;
}
