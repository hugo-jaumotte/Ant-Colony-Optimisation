#include "Tools.h"
#include <algorithm>
#include <filesystem>

// Load the dataset
std::vector<std::vector<int>> load(const std::string& path) {
    std::ifstream file(path);

    if (!file.is_open()) {
        std::cerr << "Impossible d'ouvrir le fichier : " << path << "\n";
        return {};
    }

    std::vector<std::vector<int>> data;
    std::string line;

    // The two first lines are the header of the dataset
    std::getline(file, line);
    std::getline(file, line);

    while (std::getline(file, line)) {
        std::istringstream iss(line);
        std::vector<int> row;
        int value;

        while (iss >> value) {
            row.push_back(value);
        }

        if (!row.empty()) {
            data.push_back(row);
        }
    }

    return data;
}

void print_dataset(const std::vector<std::vector<int>>& dataset) {
    for (size_t i = 0; i < dataset.size(); i++) {
        for (size_t j = 0; j < dataset[i].size(); j++) {
            std::cout << std::setw(5) << dataset[i][j];
        }
        std::cout << std::endl;
    }
}

bool save_json(const std::string& dataset_path, int makespan, std::vector<Machine*>& machines, int nbr_jobs) {
    namespace fs = std::filesystem;

    // results/<dataset_name>.json  (ex: "Base/20_10.txt" -> "results/20_10.json")
    const fs::path out_dir = "results";
    std::error_code ec;
    fs::create_directories(out_dir, ec);
    if (ec) {
        std::cerr << "Impossible de creer le dossier " << out_dir << " : " << ec.message() << std::endl;
        return false;
    }
    const fs::path out_path = out_dir / (fs::path(dataset_path).stem().string() + ".json");

    // The machines store the schedule machine by machine, the JSON is organised job by job:
    // we regroup the tasks of every job, then sort them in time (a job runs its operations one after the other)
    struct Operation { int machine; int start; int end; };
    std::vector<std::vector<Operation>> jobs(nbr_jobs);

    for (int m = 0; m < (int)machines.size(); m++) {
        for (const Taches& t : machines[m]->return_planning()) {
            jobs[t.job].push_back({ m, t.debut, t.fin });
        }
    }
    for (std::vector<Operation>& ops : jobs) {
        std::stable_sort(ops.begin(), ops.end(), [](const Operation& a, const Operation& b) {
            return a.start != b.start ? a.start < b.start : a.end < b.end;
        });
    }

    std::ofstream out(out_path);
    if (!out.is_open()) {
        std::cerr << "Impossible d'ecrire le fichier : " << out_path << std::endl;
        return false;
    }

    out << "{\n";
    out << "  \"makespan\": " << makespan << ",\n";
    out << "  \"jobs_schedule\": {\n";
    for (int j = 0; j < nbr_jobs; j++) {
        out << "    \"Job_" << j << "\": [\n";
        for (size_t k = 0; k < jobs[j].size(); k++) {
            const Operation& op = jobs[j][k];
            out << "      {\"machine\": " << op.machine
                << ", \"start\": " << op.start
                << ", \"end\": " << op.end << "}"
                << (k + 1 < jobs[j].size() ? "," : "") << "\n";
        }
        out << "    ]" << (j + 1 < nbr_jobs ? "," : "") << "\n";
    }
    out << "  }\n";
    out << "}\n";

    if (!out.good()) {
        std::cerr << "Erreur pendant l'ecriture de : " << out_path << std::endl;
        return false;
    }

    std::cout << "Resultat ecrit dans : " << out_path.string() << std::endl;
    return true;
}

float vect_mean(const std::vector<int>& valeurs) {
    if (valeurs.empty())
        throw std::invalid_argument("Vecteur vide");

    return static_cast<double>(
        std::accumulate(valeurs.begin(), valeurs.end(), 0LL)
        ) / valeurs.size();
}

int minimum(const std::vector<int>& valeurs) {
    if (valeurs.empty())
        throw std::invalid_argument("Vecteur vide");

    return *std::min_element(valeurs.begin(), valeurs.end());
}

float variance(const std::vector<int>& valeurs, float moyenne) {
    if (valeurs.empty())
        throw std::invalid_argument("Vecteur vide");

    double somme = 0.0;

    for (int valeur : valeurs) {
        double ecart = valeur - moyenne;
        somme += ecart * ecart;
    }

    return somme / valeurs.size();
}