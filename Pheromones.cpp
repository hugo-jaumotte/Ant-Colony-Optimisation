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

void Pheromones::update(int machine, int past_job, int next_job, int makespan) {
	float& tau = pheromones[machine][past_job][next_job];
	tau += Q / float(makespan);
	if (tau > TAU_MAX) tau = TAU_MAX;
}

void Pheromones::evaporate() {
	const float keep = 1.0f - RHO;
	for (int i = 0; i < machines; i++) {
		for (int j = 0; j < jobs; j++) {
			for (int k = 0; k < jobs; k++) {
				pheromones[i][j][k] *= keep;
				if (pheromones[i][j][k] < TAU_MIN) pheromones[i][j][k] = TAU_MIN;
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
