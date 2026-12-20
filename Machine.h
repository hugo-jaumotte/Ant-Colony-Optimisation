#include<iostream>
#include<vector>

#pragma once

// Structure that represent a job, its start and its end
struct Taches {
    int job;
    int debut;
    int fin;
};

class Machine
{
private:
    std::vector<Taches> planning;
public:
    // Add a job to the list
    void update(Taches tache);

    //Print the list of jobs, their start and their end
    void print();

    // Return the address of the vector containing all the jobs for that instance
    std::vector<Taches>& return_planning();
};

// The print method of this class, but for all the machines 
void print_machine(std::vector<Machine*>& machines);

