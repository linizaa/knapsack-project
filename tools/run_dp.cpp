// Membre C : banc de mesure des deux DP (top-down et bottom-up) sur le dataset.
// Pour chaque instance : temps moyen sur nb_runs exécutions, statut (ok / timeout / memout),
// vérification de la solution, et mémoire théorique des tables. Écrit un CSV.
// Usage : run_dp <racine> <sortie.csv> <timeout_s> <replicats_max> <nb_runs> <n1> <n2> ...
// Exemple : run_dp data results/C_dp.csv 60 3 3 10 20 30 50 75 100 150 250 400 650 1000 1600 2500 4000 10000
#include <chrono>
#include <cstdlib>
#include <fstream>
#include <functional>
#include <iostream>
#include <string>
#include <vector>
#include "common.hpp"
#include "dataset.hpp"

using Clock = std::chrono::steady_clock;

int main(int argc, char** argv) {
    if (argc < 7) {
        std::cerr << "Usage: run_dp.exe <racine> <sortie.csv> <timeout_s> <replicats_max> <nb_runs> <n1> [n2 ...]\n";
        return 2;
    }
    std::string root = argv[1], outPath = argv[2];
    double timeout = std::atof(argv[3]);
    int maxRep = std::atoi(argv[4]);
    int runs = std::atoi(argv[5]);

    std::ofstream out(outPath);
    if (!out) { std::cerr << "Impossible d'ecrire " << outPath << " (le dossier existe ?)\n"; return 2; }
    out << "algo,n,famille,id_instance,W,temps_s,valeur,statut,noeuds,mem_theorique_Mo\n";

    int incoherent = 0;
    for (int a = 6; a < argc; a++) {
        int n = std::atoi(argv[a]);
        std::cerr << "== n=" << n << " : lecture de l'echantillon...\n";
        std::vector<Instance> sample = loadSample(root, n, maxRep);
        std::cerr << "   " << sample.size() << " instances\n";

        for (const Instance& I : sample) {
            long long W = I.capacity;
            double memTD = (double)(I.n + 1) * (double)(W + 1) * 8.0 / 1e6;
            double memBU = ((double)(W + 1) * 8.0 + (double)I.n * (double)(W + 1) / 8.0) / 1e6;

            long long valueOf[2] = {-1, -1};
            bool okOf[2] = {false, false};

            for (int alg = 0; alg < 2; alg++) {
                const char* name = (alg == 0) ? "dp_topdown" : "dp_bottomup";
                auto fn = [&]() {
                    return alg == 0 ? dpTopDown(I.weights, I.values, W, timeout)
                                    : dpBottomUp(I.weights, I.values, W, timeout);
                };
                double total = 0; int done = 0;
                Result01 r;
                for (int k = 0; k < runs; k++) {
                    auto t0 = Clock::now();
                    r = fn();                                   // seul l'algorithme est chronometre
                    double dt = std::chrono::duration<double>(Clock::now() - t0).count();
                    if (r.timeout || r.memout) break;
                    total += dt; done++;
                    if (dt > 5.0) break;                        // trop long : pas de repetition
                }
                std::string status = r.memout ? "memout" : (r.timeout ? "timeout" : "ok");
                if (status == "ok") {                           // verification de la solution
                    long long sw = 0, sv = 0;
                    for (int i : r.items) { sw += I.weights[i]; sv += I.values[i]; }
                    if (sw > W || sv != r.value) status = "invalide";
                }
                out << name << "," << n << "," << I.family << "," << I.id << "," << W << ",";
                if (status == "ok") out << total / done;        // jamais de temps pour timeout/memout
                out << ",";
                if (status == "ok") out << r.value;
                out << "," << status << "," << (status == "ok" ? r.nodes : 0) << ","
                    << (alg == 0 ? memTD : memBU) << "\n";
                out.flush();
                if (status == "ok") { valueOf[alg] = r.value; okOf[alg] = true; }
            }
            if (okOf[0] && okOf[1] && valueOf[0] != valueOf[1]) {
                incoherent++;
                std::cerr << "ALERTE valeurs differentes : " << I.id << "\n";
            }
        }
    }
    std::cerr << "Termine. Incoherences top-down/bottom-up : " << incoherent << "\n";
    return incoherent ? 1 : 0;
}