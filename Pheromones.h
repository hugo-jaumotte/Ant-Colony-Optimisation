#pragma once
#include <vector>
#include <iostream>
#include <iomanip>

// Les parametres Q, RHO, START, TAU_MIN et TAU_MAX ne sont plus des #define :
// ils sont lus dans le fichier CSV (voir Tools.h -> params).

class Pheromones
{
private:
	int machines;
	int jobs;
	std::vector<std::vector<std::vector<float>>> pheromones;
public:
	Pheromones();
	Pheromones(int machines, int jobs);

	float get(int machine, int past_job, int next_job);
	void update(int machine, int past_job, int next_job, int makespan);

	void evaporate();

	void print();
};
