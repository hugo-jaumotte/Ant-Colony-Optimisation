#include "Solution.h"

Solution::Solution() {
    this->makespan = -1;
}

Solution::Solution(std::vector<std::vector<int>>& dataset, int nbr_machines, int nbr_jobs, Pheromones* pheromones) {
    static thread_local std::mt19937 generator(std::random_device{}());
    static thread_local std::vector<float> weights;
    static thread_local std::vector<int> free_jobs;

    for (int i = 0; i < nbr_machines; i++) {
        machines.push_back(new Machine);
    }
    this->makespan = 0;

    // The moment when each job is ready
    std::vector<int> job_ready(dataset.size(), 0);
    // The moment when each machine i free
    std::vector<int> machine_ready(nbr_machines, 0);
    // Index of the next operation for each job
    std::vector<int> next_op(dataset.size(), 0);
    // Job that still have operations to go
    int jobs_left = (int)dataset.size();

    std::vector<float> remaining(dataset.size(), 0.0f);
    for (int j = 0; j < dataset.size(); j++)
        for (int k = 1; k < dataset[j].size(); k += 2) remaining[j] += dataset[j][k];

    // At each iteration, we place a new job (Giffler & Thompson)
    while (jobs_left > 0) {

        // We look at the operation that can finish the earlier : its machine (m_star) and its end (c_star)
        int c_star = -1;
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

        // Conflicted jobs: the one which next operation is on m_star machine and could start before c_star
        // With this technique, the machine can wait for a job that is not ready (as soon as it starts before c_star)
        weights.clear();
        free_jobs.clear();
        std::vector<Taches>& planning = machines[m_star]->return_planning();
        const int past = planning.empty() ? 0 : planning.back().job + 1;

        float divider = 0;
        for (int j = 0; j < dataset.size(); j++) {
            if (next_op[j] * 2 >= (int)dataset[j].size()) continue;
            if (dataset[j][next_op[j] * 2] != m_star) continue;
            if (std::max(job_ready[j], machine_ready[m_star]) >= c_star) continue;

            float pheromone = pheromones->get(m_star, past, j) * remaining[j] * remaining[j];
            weights.push_back(pheromone);
            free_jobs.push_back(j);
            divider += pheromone;
        }

        // Choice of the job (random weighted draw, the weights being the pheromones)
        float r = std::uniform_real_distribution<float>(0.0f, divider)(generator);
        size_t k = 0;
        float acc = weights[0];
        while (acc <= r && k + 1 < weights.size()) acc += weights[++k];
        int selected_job = free_jobs[k];

        // The job starts when the machine and the job are ready
        int start = std::max(job_ready[selected_job], machine_ready[m_star]);
        int duration = dataset[selected_job][next_op[selected_job] * 2 + 1];
        remaining[selected_job] -= duration;
        machines[m_star]->update({ selected_job, start, start + duration });

        job_ready[selected_job] = start + duration;
        machine_ready[m_star] = start + duration;

        if (start + duration > this->makespan) this->makespan = start + duration;

        next_op[selected_job]++;
        if (next_op[selected_job] * 2 >= (int)dataset[selected_job].size()) jobs_left--;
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