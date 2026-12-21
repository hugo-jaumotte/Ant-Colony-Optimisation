#pragma once
#include <iostream>
#include <fstream>
#include <sstream>
#include <vector>
#include <iomanip>
#include <string>
#include <numeric>
#include <stdexcept>
#include "Machine.h"

// Load the dataset (the first two lines are skipped) and return it
std::vector<std::vector<int>> load(const std::string& path);

// Print the dataset on the console
void print_dataset(const std::vector<std::vector<int>>& dataset);

// Write the solution as JSON in results/<dataset_name>.json (the folder is created if needed)
// Return true on success
bool save_json(const std::string& dataset_path, int makespan, std::vector<Machine*>& machines, int nbr_jobs);


// Stats and benchmarking purpose
float vect_mean(const std::vector<int>& valeurs);
int minimum(const std::vector<int>& valeurs);
float variance(const std::vector<int>& valeurs, float moyenne);
