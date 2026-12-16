// dataset.cpp : lecture des CSV du benchmark (Membre A)
//
// Deux fichiers par taille n :
//   instances_nXXXX.csv : instance_id,family,n,replicate,capacity
//   items_nXXXX.csv     : instance_id,item_index,weight,profit   (item_index de 1 à n)
// On lit d'abord les instances pour choisir l'échantillon, puis le fichier des objets
// ligne par ligne (il peut faire plus de 100 Mo pour n = 10000).
#include "dataset.hpp"
#include <cstdio>
#include <fstream>
#include <string>
#include <unordered_map>

// Découpe une ligne CSV aux virgules (le dataset ne contient pas de guillemets).
static std::vector<std::string> splitCSV(const std::string& line) {
    std::vector<std::string> out;
    size_t start = 0;
    while (true) {
        size_t c = line.find(',', start);
        if (c == std::string::npos) { out.push_back(line.substr(start)); break; }
        out.push_back(line.substr(start, c - start));
        start = c + 1;
    }
    return out;
}

// Enlève le '\r' final des fichiers écrits sous Windows.
static void stripCR(std::string& s) { if (!s.empty() && s.back() == '\r') s.pop_back(); }

std::vector<Instance> loadSample(const std::string& dataRoot, int n, int perFamily) {
    char tag[32];
    std::snprintf(tag, sizeof tag, "n%04d", n);                 // ex. n0010, n10000
    const std::string dir = dataRoot + "/knapsack_" + tag;
    const std::string instPath = dir + "/instances_" + tag + ".csv";
    const std::string itemPath = dir + "/items_" + tag + ".csv";

    std::ifstream fi(instPath);
    if (!fi) throw std::runtime_error("Fichier introuvable : " + instPath +
                                      "  (avez-vous copié le dataset dans data/ ?)");
    std::vector<Instance> out;
    std::unordered_map<std::string, size_t> index;   // id d'instance -> position dans out
    std::string line;
    std::getline(fi, line);                          // en-tête
    while (std::getline(fi, line)) {
        stripCR(line);
        if (line.empty()) continue;
        auto f = splitCSV(line);                     // id,family,n,replicate,capacity
        if (f.size() < 5) continue;
        if (std::stoi(f[3]) > perFamily) continue;
        Instance in;
        in.id = f[0]; in.family = f[1]; in.n = std::stoi(f[2]); in.capacity = std::stoll(f[4]);
        in.weights.assign(in.n, 0); in.values.assign(in.n, 0);
        index[in.id] = out.size();
        out.push_back(std::move(in));
    }

    std::ifstream ff(itemPath);
    if (!ff) throw std::runtime_error("Fichier introuvable : " + itemPath);
    std::getline(ff, line);                          // en-tête
    std::string lastId; long cur = -1;               // cache : évite une recherche par ligne
    while (std::getline(ff, line)) {
        stripCR(line);
        size_t c1 = line.find(',');
        if (c1 == std::string::npos) continue;
        if (line.compare(0, c1, lastId) != 0) {
            lastId = line.substr(0, c1);
            auto it = index.find(lastId);
            cur = (it == index.end()) ? -1 : (long)it->second;
        }
        if (cur < 0) continue;                       // instance non sélectionnée
        size_t c2 = line.find(',', c1 + 1), c3 = line.find(',', c2 + 1);
        if (c2 == std::string::npos || c3 == std::string::npos) continue;
        int pos = std::stoi(line.substr(c1 + 1, c2 - c1 - 1)) - 1;     // item_index (1-based)
        long long wt = std::stoll(line.substr(c2 + 1, c3 - c2 - 1));
        long long pf = std::stoll(line.substr(c3 + 1));
        Instance& in = out[cur];
        if (pos >= 0 && pos < in.n) { in.weights[pos] = wt; in.values[pos] = pf; }
    }
    return out;
}
