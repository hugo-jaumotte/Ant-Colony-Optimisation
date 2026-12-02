#include "Solution.h"

Solution::Solution() {
    this->makespan = -1;
}

Solution::Solution(std::vector<std::vector<int>> dataset, int nbr_machines, int nbr_jobs, Pheromones* pheromones) {
    static thread_local std::mt19937 generator(std::random_device{}());
    static thread_local std::vector<float> weights;
    static thread_local std::vector<int> free_jobs;

    for (int i = 0; i < nbr_machines; i++) {
        machines.push_back(new Machine);
    }
    this->makespan = 0;

    std::vector<int> job_ready(dataset.size(), 0);      // instant où chaque job redevient libre
    std::vector<int> machine_ready(nbr_machines, 0);    // instant où chaque machine redevient libre
    std::vector<int> next_op(dataset.size(), 0);        // index de la prochaine opération de chaque job
    int jobs_left = (int)dataset.size();                // jobs ayant encore des opérations

    // Plus de boucle sur le temps : à chaque tour on place UNE opération (Giffler & Thompson)
    while (jobs_left > 0) {

        // New
        // 1. On cherche l'opération qui peut se terminer le plus tôt : sa machine (m_star) et sa fin (c_star)
        int c_star = -1;     // -1 = rien trouvé pour l'instant
        int m_star = -1;
        for (int j = 0; j < dataset.size(); j++) {
            if (next_op[j] * 2 >= (int)dataset[j].size()) continue;

            int m = dataset[j][next_op[j] * 2];
            int start = std::max(job_ready[j], machine_ready[m]);
            int end = start + dataset[j][next_op[j] * 2 + 1];

            if (c_star == -1 || end < c_star) {
                c_star = end;
                m_star = m;
            }
        }

        // 2. Jobs en conflit : ceux dont la prochaine opération est sur m_star et pourrait démarrer avant c_star
        //    (la machine peut donc attendre un job qui n'est pas encore prêt)
        weights.clear();
        free_jobs.clear();
        std::vector<Taches>& planning = machines[m_star]->return_planning();
        const int past = planning.empty() ? 0 : planning.back().job + 1;

        float divider = 0;
        for (int j = 0; j < dataset.size(); j++) {
            if (next_op[j] * 2 >= (int)dataset[j].size()) continue;
            if (dataset[j][next_op[j] * 2] != m_star) continue;
            if (std::max(job_ready[j], machine_ready[m_star]) >= c_star) continue;

            float pheromone = pheromones->get(m_star, past, j);
            weights.push_back(pheromone);
            free_jobs.push_back(j);
            divider += pheromone;
        }

        // 3. Choix du job avec les phéromones (même roulette qu'avant)
        float r = std::uniform_real_distribution<float>(0.0f, divider)(generator);
        size_t k = 0;
        float acc = weights[0];
        while (acc <= r && k + 1 < weights.size()) acc += weights[++k];
        int selected_job = free_jobs[k];

        // 4. Placement : le job démarre quand la machine ET le job sont prêts
        int start = std::max(job_ready[selected_job], machine_ready[m_star]);
        int duration = dataset[selected_job][next_op[selected_job] * 2 + 1];
        machines[m_star]->update({ selected_job, start, start + duration });

        job_ready[selected_job] = start + duration;
        machine_ready[m_star] = start + duration;

        if (start + duration > this->makespan) this->makespan = start + duration;

        next_op[selected_job]++;
        if (next_op[selected_job] * 2 >= (int)dataset[selected_job].size()) jobs_left--;
        // NEW ON TOP
    }
}

int Solution::get_makespan() {
    return this->makespan;
}

std::vector<Machine*>& Solution::get_machines() {
    return this->machines;
}

Solution::~Solution() {
    for (Machine* machine : machines) {
        delete machine;
    }
}