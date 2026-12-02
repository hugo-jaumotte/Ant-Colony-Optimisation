#include "Pheromones.h"
#include "Tools.h"   // params (Q, RHO, START, TAU_MIN, TAU_MAX)

Pheromones::Pheromones() {
}

Pheromones::Pheromones(int nbr_machines, int nbr_jobs) {
	machines = nbr_machines;
	jobs = nbr_jobs + 1;
	for (int i = 0; i < machines; i++) {
		std::vector<std::vector<float>> vector2d;
		pheromones.push_back(vector2d);
		for (int j = 0; j < jobs; j++) {
			std::vector<float> vector1d;
			pheromones[i].push_back(vector1d);
			for (int k = 0; k < jobs; k++) {
				pheromones[i][j].push_back(params.start);
			}
		}
	}

}

float Pheromones::get(int machine, int past_job, int next_job) {
	return pheromones[machine][past_job][next_job];
}

void Pheromones::update(int machine, int past_job, int next_job, int makespan) {
	pheromones[machine][past_job][next_job] += params.q / float(makespan);
	if (pheromones[machine][past_job][next_job] > params.tau_max) pheromones[machine][past_job][next_job] = params.tau_max;
}

void Pheromones::evaporate() {
	const float keep = 1.0f - params.rho;
	const float tau_min = params.tau_min;
	for (int i = 0; i < machines; i++) {
		for (int j = 0; j < jobs; j++) {
			for (int k = 0; k < jobs; k++) {
				pheromones[i][j][k] *= keep;
				if (pheromones[i][j][k] < tau_min) pheromones[i][j][k] = tau_min;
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
