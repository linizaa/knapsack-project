// Membre A : vérification croisée des algorithmes 0/1
//
// Pour chaque instance d'un échantillon, on lance tous les algorithmes 0/1 déjà écrits
// (DFS récursif, DFS itératif, BFS, DP top-down, DP bottom-up) et on vérifie :
//   1) la solution renvoyée est VALIDE : poids total <= W et somme des valeurs == valeur annoncée
//   2) tous les algorithmes donnent la MÊME valeur optimale
// Les algorithmes pas encore écrits ([A FAIRE]) et les timeouts sont ignorés (et comptés).
//
// Usage :  crosscheck [dataRoot=data] [n=10] [perFamily=2] [timeoutSec=10]
// Code de sortie : 0 si aucun écart, 1 sinon.
#include <cstdio>
#include <cstdlib>
#include <functional>
#include <iostream>
#include <string>
#include "common.hpp"
#include "dataset.hpp"

struct Algo {
    const char* name;
    std::function<Result01(const Instance&, double)> run;
    bool exhaustive;     // true : trop lent si n est grand
};

int main(int argc, char** argv) {
    std::string root = argc > 1 ? argv[1] : "data";
    int n = argc > 2 ? std::atoi(argv[2]) : 10;
    int perFamily = argc > 3 ? std::atoi(argv[3]) : 2;
    double timeout = argc > 4 ? std::atof(argv[4]) : 10.0;

    std::vector<Instance> instances;
    try { instances = loadSample(root, n, perFamily); }
    catch (const std::exception& e) { std::cerr << "Erreur : " << e.what() << "\n"; return 1; }

    const std::vector<Algo> algos = {
        {"DFS recursif", [](const Instance& i, double t) { return dfsRecursive(i.weights, i.values, i.capacity, t); }, true},
        {"DFS iteratif", [](const Instance& i, double t) { return dfsIterative(i.weights, i.values, i.capacity, t); }, true},
        {"BFS",          [](const Instance& i, double t) { return bfsSolve(i.weights, i.values, i.capacity, t); }, true},
        {"DP top-down",  [](const Instance& i, double t) { return dpTopDown(i.weights, i.values, i.capacity, t); }, false},
        {"DP bottom-up", [](const Instance& i, double t) { return dpBottomUp(i.weights, i.values, i.capacity, t); }, false},
    };

    int problems = 0, timeouts = 0, comparedInstances = 0;
    std::vector<int> okCount(algos.size(), 0);

    for (const Instance& in : instances) {
        std::vector<long long> values;        // valeurs des algorithmes qui ont répondu
        std::vector<std::string> names;
        for (size_t a = 0; a < algos.size(); ++a) {
            if (algos[a].exhaustive && in.n > 40) continue;      // exhaustif impraticable
            try {
                Result01 r = algos[a].run(in, timeout);
                if (r.timeout) { ++timeouts; continue; }

                long long sw = 0, sv = 0;
                for (int idx : r.items) { sw += in.weights[idx]; sv += in.values[idx]; }
                if (sw > in.capacity || sv != r.value) {
                    ++problems;
                    std::printf("SOLUTION INVALIDE  [%s] %s : %s  (poids total=%lld, W=%lld, somme des valeurs=%lld, valeur annoncee=%lld)\n",
                                in.id.c_str(), in.family.c_str(), algos[a].name, sw, in.capacity, sv, r.value);
                } else ++okCount[a];
                values.push_back(r.value);
                names.push_back(algos[a].name);
            } catch (const NotImplemented&) { /* pas encore écrit : on ignore */ }
        }

        if (values.size() >= 2) {
            ++comparedInstances;
            bool same = true;
            for (long long x : values) if (x != values[0]) same = false;
            if (!same) {
                ++problems;
                std::printf("ECART DE VALEUR    [%s] %s :", in.id.c_str(), in.family.c_str());
                for (size_t k = 0; k < values.size(); ++k) std::printf("  %s=%lld", names[k].c_str(), values[k]);
                std::printf("\n");
            }
        }
    }

    std::printf("\n===== Resume (n=%d, %zu instances) =====\n", n, instances.size());
    for (size_t a = 0; a < algos.size(); ++a)
        std::printf("  %-14s solutions valides : %d\n", algos[a].name, okCount[a]);
    std::printf("Instances comparees (>= 2 algorithmes) : %d\n", comparedInstances);
    std::printf("Timeouts ignores : %d\n", timeouts);
    std::printf("%s\n", problems == 0 ? "RESULTAT : aucun ecart." : "RESULTAT : DES ECARTS ONT ETE TROUVES !");
    return problems == 0 ? 0 : 1;
}
