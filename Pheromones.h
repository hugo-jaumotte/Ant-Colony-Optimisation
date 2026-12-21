#pragma once
#include <vector>
#include <iostream>
#include <iomanip>


#define RHO 0.005f
#define START 80.0f

class Pheromones
{
private:
	int machines = 0;
	int jobs = 0;
	// 3D vector containing all the pheromones
	std::vector<std::vector<std::vector<float>>> pheromones;
public:
	Pheromones();
	// The vector is filled and initialised with values
	Pheromones(int machines, int jobs);

	// Return the amount of pheromones on a specific transition
	float get(int machine, int past_job, int next_job);

	// Update the amount of pheromones on a transition (we add them based on the makespan value
	void update(int machine, int past_job, int next_job, int makespan, int best_makespan);

	void evaporate(int best_makespan);

	void set(int best_makespan);

	// print the entire pheromones vector
	void print();
};
