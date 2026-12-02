#include "Tools.h"
#include <algorithm>
#include <cctype>
#include <map>
#include <filesystem>
#include <ctime>

Parametres params;

// ---------- utilitaires internes ----------
namespace {
    std::string trim(const std::string& s) {
        size_t a = 0, b = s.size();
        while (a < b && (std::isspace((unsigned char)s[a]) || s[a] == '"')) a++;
        while (b > a && (std::isspace((unsigned char)s[b - 1]) || s[b - 1] == '"')) b--;
        return s.substr(a, b - a);
    }

    std::string to_upper(std::string s) {
        std::transform(s.begin(), s.end(), s.begin(), [](unsigned char c) { return (char)std::toupper(c); });
        return s;
    }

    std::vector<std::string> split(const std::string& line, char sep) {
        std::vector<std::string> out;
        std::string cell;
        std::istringstream iss(line);
        while (std::getline(iss, cell, sep)) out.push_back(trim(cell));
        return out;
    }

    // Lit la prochaine ligne non vide (en retirant un eventuel BOM UTF-8)
    bool next_line(std::ifstream& file, std::string& line) {
        while (std::getline(file, line)) {
            if (line.size() >= 3 && (unsigned char)line[0] == 0xEF && (unsigned char)line[1] == 0xBB && (unsigned char)line[2] == 0xBF)
                line.erase(0, 3);
            if (!trim(line).empty()) return true;
        }
        return false;
    }
}

// ---------- parametres ----------
bool load_params(const std::string& path) {
    std::ifstream file(path);
    if (!file.is_open()) {
        std::cerr << "Impossible d'ouvrir le fichier de parametres : " << path << "\n";
        return false;
    }

    std::string header_line, value_line;
    if (!next_line(file, header_line) || !next_line(file, value_line)) {
        std::cerr << "Fichier de parametres incomplet (il faut une ligne de noms et une ligne de valeurs)\n";
        return false;
    }

    // Separateur : ';' (Excel FR/BE) si present, sinon ','
    const char sep = (header_line.find(';') != std::string::npos) ? ';' : ',';
    std::vector<std::string> names  = split(header_line, sep);
    std::vector<std::string> values = split(value_line, sep);

    if (names.size() != values.size()) {
        std::cerr << "Le nombre de colonnes (" << names.size() << ") differe du nombre de valeurs ("
                  << values.size() << ")\n";
        return false;
    }

    Parametres p; // part des valeurs par defaut
    for (size_t i = 0; i < names.size(); i++) {
        const std::string key = to_upper(names[i]);
        std::string val = values[i];

        // Excel FR ecrit 0,02 : on accepte la virgule decimale quand le separateur est ';'
        if (sep == ';') std::replace(val.begin(), val.end(), ',', '.');

        try {
            if      (key == "ANTS_PER_CYCLE") p.ants_per_cycle = std::stoi(val);
            else if (key == "DATASET_PATH")   p.dataset_path   = val;
            else if (key == "RUNTIME")        p.runtime        = std::stoi(val);
            else if (key == "Q")              p.q              = std::stof(val);
            else if (key == "RHO")            p.rho            = std::stof(val);
            else if (key == "START")          p.start          = std::stof(val);
            else if (key == "TAU_MIN")        p.tau_min        = std::stof(val);
            else if (key == "TAU_MAX")        p.tau_max        = std::stof(val);
            else if (key == "LOG_DIR")        p.log_dir        = val;
            else std::cerr << "Attention : colonne inconnue ignoree : " << names[i] << "\n";
        }
        catch (const std::exception&) {
            std::cerr << "Valeur invalide pour " << names[i] << " : \"" << values[i] << "\"\n";
            return false;
        }
    }

    // Verifications de coherence
    if (p.ants_per_cycle < 1)             { std::cerr << "ANTS_PER_CYCLE doit etre >= 1\n"; return false; }
    if (p.runtime < 0)                    { std::cerr << "RUNTIME doit etre >= 0\n"; return false; }
    if (p.log_dir.empty())                { std::cerr << "LOG_DIR ne doit pas etre vide\n"; return false; }
    if (p.q <= 0)                         { std::cerr << "Q doit etre > 0\n"; return false; }
    if (p.rho < 0 || p.rho > 1)           { std::cerr << "RHO doit etre compris entre 0 et 1\n"; return false; }
    if (p.tau_min <= 0)                   { std::cerr << "TAU_MIN doit etre > 0 (sinon la roulette peut diviser par 0)\n"; return false; }
    if (p.tau_min > p.tau_max)            { std::cerr << "TAU_MIN doit etre <= TAU_MAX\n"; return false; }
    if (p.start < p.tau_min || p.start > p.tau_max)
        std::cerr << "Attention : START est en dehors de [TAU_MIN, TAU_MAX]\n";

    params = p;
    return true;
}

void print_params() {
    std::cout << "Parametres :\n"
              << "  ANTS_PER_CYCLE = " << params.ants_per_cycle << "\n"
              << "  DATASET_PATH   = " << params.dataset_path << "\n"
              << "  RUNTIME        = " << params.runtime << "\n"
              << "  Q              = " << params.q << "\n"
              << "  RHO            = " << params.rho << "\n"
              << "  START          = " << params.start << "\n"
              << "  TAU_MIN        = " << params.tau_min << "\n"
              << "  TAU_MAX        = " << params.tau_max << "\n"
              << "  LOG_DIR        = " << params.log_dir << "\n\n";
}

// ---------- logs ----------
namespace {
    // Nombre -> texte avec virgule decimale (lisible directement par Excel FR/BE)
    std::string num(float v) {
        std::ostringstream oss;
        oss << v;
        std::string s = oss.str();
        std::replace(s.begin(), s.end(), '.', ',');
        return s;
    }

    std::string timestamp(const char* format) {
        std::time_t t = std::time(nullptr);
        std::tm tm_local{};
#ifdef _WIN32
        localtime_s(&tm_local, &t);
#else
        localtime_r(&t, &tm_local);
#endif
        char buf[64];
        std::strftime(buf, sizeof(buf), format, &tm_local);
        return buf;
    }
}

bool write_logs(const Resultats& res, const std::vector<Evenement>& events, std::vector<Machine*>* machines) {
    namespace fs = std::filesystem;

    std::error_code ec;
    fs::create_directories(params.log_dir, ec);
    if (ec) {
        std::cerr << "Impossible de creer le dossier de logs " << params.log_dir << " : " << ec.message() << "\n";
        return false;
    }

    const std::string date = timestamp("%Y-%m-%d_%H-%M-%S");
    const fs::path base = fs::path(params.log_dir) / (res.dataset_name + "_" + date);
    bool ok = true;

    // --- resume : parametres + resultats (une ligne) ---
    {
        std::ofstream f(base.string() + "_resume.csv");
        if (!f.is_open()) { std::cerr << "Impossible d'ecrire " << base.string() << "_resume.csv\n"; ok = false; }
        else {
            f << "DATASET;DATE;ANTS_PER_CYCLE;DATASET_PATH;RUNTIME;Q;RHO;START;TAU_MIN;TAU_MAX;"
                 "NBR_JOBS;NBR_MACHINES;ITERATIONS;DUREE_MS;MAKESPAN\n";
            f << res.dataset_name << ';' << timestamp("%Y-%m-%d %H:%M:%S") << ';'
              << params.ants_per_cycle << ';' << params.dataset_path << ';' << params.runtime << ';'
              << num(params.q) << ';' << num(params.rho) << ';' << num(params.start) << ';'
              << num(params.tau_min) << ';' << num(params.tau_max) << ';'
              << res.nbr_jobs << ';' << res.nbr_machines << ';' << res.iterations << ';'
              << res.duree_ms << ';' << res.makespan << '\n';
        }
    }

    // --- evolution : chaque "nouveau meilleur" ---
    {
        std::ofstream f(base.string() + "_evolution.csv");
        if (!f.is_open()) { std::cerr << "Impossible d'ecrire " << base.string() << "_evolution.csv\n"; ok = false; }
        else {
            f << "ITERATION;TEMPS_MS;MAKESPAN\n";
            for (const Evenement& e : events)
                f << e.iteration << ';' << e.temps_ms << ';' << e.makespan << '\n';
        }
    }

    // --- planning de la meilleure solution ---
    {
        std::ofstream f(base.string() + "_planning.csv");
        if (!f.is_open()) { std::cerr << "Impossible d'ecrire " << base.string() << "_planning.csv\n"; ok = false; }
        else {
            f << "MACHINE;ORDRE;JOB;DEBUT;FIN\n";
            if (machines != nullptr) {
                for (size_t m = 0; m < machines->size(); m++) {
                    const std::vector<Taches>& planning = (*machines)[m]->return_planning();
                    for (size_t i = 0; i < planning.size(); i++)
                        f << m << ';' << i << ';' << planning[i].job << ';'
                          << planning[i].debut << ';' << planning[i].fin << '\n';
                }
            }
        }
    }

    if (ok) std::cout << "Logs ecrits dans : " << fs::absolute(params.log_dir).string() << "\n";
    return ok;
}

// ---------- dataset ----------
std::vector<std::vector<int>> load(std::string& path){
    std::ifstream file(path);

    if (!file.is_open()) {
        std::cerr << "Impossible d'ouvrir le fichier\n";
        return {};
    }

    std::vector<std::vector<int>> data;
    std::string line;
    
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

void print_dataset(std::vector<std::vector<int>>& dataset) {
    for (int i = 0; i < dataset.size(); i++) {
        for (int j = 0; j < dataset[i].size(); j++) {
            std::cout << std::setw(5) << dataset[i][j];
        }
        std::cout << std::endl;
    }
}
