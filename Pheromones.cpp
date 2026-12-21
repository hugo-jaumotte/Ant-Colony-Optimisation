#include "Pheromones.h"

Pheromones::Pheromones() {
}

Pheromones::Pheromones(int nbr_machines, int nbr_jobs) {
	machines = nbr_machines;
	jobs = nbr_jobs + 1;
	pheromones.assign(machines,
		std::vector<std::vector<float>>(jobs, std::vector<float>(jobs, START)));
}

float Pheromones::get(int machine, int past_job, int next_job) {
	return pheromones[machine][past_job][next_job];
}

void Pheromones::update(int machine, int past_job, int next_job, int makespan, int best_makespan) {
	float& tau = pheromones[machine][past_job][next_job];
	tau += 1 / float(makespan);
	if (tau > 1 / (RHO * best_makespan)) tau = 1 / (RHO * best_makespan);
}

void Pheromones::evaporate(int best_makespan) {
	const float keep = 1.0f - RHO;
	for (int i = 0; i < machines; i++) {
		for (int j = 0; j < jobs; j++) {
			for (int k = 0; k < jobs; k++) {
				pheromones[i][j][k] *= keep;
				if (pheromones[i][j][k] < (1 / (RHO * best_makespan))/ (10 * jobs)) pheromones[i][j][k] = (1 / (RHO * best_makespan)) / (10 * jobs);
			}
		}
	}
}

void Pheromones::set(int best_makespan) {
	for (int i = 0; i < machines; i++) {
		for (int j = 0; j < jobs; j++) {
			for (int k = 0; k < jobs; k++) {
				pheromones[i][j][k] = 1 / (RHO * best_makespan);
			}
		}
	}
}

void Pheromones::print() {
	const int width = 10;

	for (int i = 0; i < machines; i++) {
		std::cout << "\nMachine " << i << "\n";

		for (int j = 0; j < jobs; j++) {
			for (int k = 0; k < jobs; k++) {
				std::cout << std::setw(width)
					<< std::fixed << std::setprecision(3)
					<< pheromones[i][j][k];
			}
			std::cout << "\n";
		}
	}
}
