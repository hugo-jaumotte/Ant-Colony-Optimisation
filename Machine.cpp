#include "Machine.h"

#pragma once

void Machine::update(Taches tache) {
    planning.push_back(tache);
}

void Machine::print() {
    if (planning.size() > 0) {
        for (int i = 0; i < planning.size(); i++) {
            std::cout << "Job : " << planning[i].job << std::endl;
            std::cout << "Debut : " << planning[i].debut << std::endl;
            std::cout << "Fin : " << planning[i].fin << std::endl << std::endl;
        }
    }
    else {
        std::cout << "Pas de taches"<<std::endl;
    }
}

std::vector<Taches>& Machine::return_planning() {
    return planning;
}

void print_machine(std::vector<Machine*>& machines) {
    std::cout << std::endl;
    for (int j = 0; j < machines.size(); j++) {
        std::cout << "Machine : " << j << std::endl;
        machines[j]->print();
        std::cout << std::endl;
    }
}