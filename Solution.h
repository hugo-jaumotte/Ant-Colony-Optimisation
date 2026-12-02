#pragma once
#include <vector>
#include "machine.h"
#include "pheromones.h"
#include <random>
#include <algorithm>

class Solution
{
private:
	int makespan;
	std::vector<Machine*> machines;
public:
	Solution();
	// Constructor (all the calculus of the path is in there)
	Solution(std::vector<std::vector<int>> dataset, int nbr_machines, int nbr_jobs, Pheromones* pheromones);

	// Destructor (manage de destruction of the machines for this solution)
	~Solution();

	// Return the makespan
	int get_makespan();

	// Return the vector of machines
	std::vector<Machine*>& get_machines();
};

