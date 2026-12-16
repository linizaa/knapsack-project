// Membre B : banc de mesure du BFS sur le dataset
//
// Pour chaque instance de l'échantillon (perFamily instances par famille, 10 familles) :
//   - lance le BFS plusieurs fois et garde le temps MOYEN ;
//   - note le statut : ok, timeout (temps limite) ou memout (limite d'états atteinte) ;
//   - note le plus grand nombre d'états présents en même temps dans la file, et la
//     mémoire correspondante (états * taille d'un état) : c'est la mémoire propre au BFS.
// Un timeout ou un memout est RAPPORTÉ : pas de temps ni de valeur inventés (colonnes vides).
//
// Usage : bench_bfs [dataRoot=data] [timeoutSec=10] [reps=3] [perFamily=2]
//                   [outCsv=results/B_bfs.csv] [tailles=10,20,30]
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

#include "bench.hpp"
#include "bfs.hpp"
#include "common.hpp"
#include "dataset.hpp"

namespace {

std::vector<int> lireTailles(const std::string& texte) {   // "10,20,30" -> {10, 20, 30}
    std::vector<int> tailles;
    std::stringstream ss(texte);
    std::string morceau;
    while (std::getline(ss, morceau, ','))
        if (!morceau.empty()) tailles.push_back(std::stoi(morceau));
    return tailles;
}

const char* nomStatut(BfsStatus st) {
    if (st == BfsStatus::TIMEOUT) return "timeout";
    if (st == BfsStatus::MEMORY_LIMIT) return "memout";
    return "ok";
}

}  // namespace

int main(int argc, char** argv) {
    const std::string root = argc > 1 ? argv[1] : "data";
    const double timeout = argc > 2 ? std::atof(argv[2]) : 10.0;
    const int reps = argc > 3 ? std::atoi(argv[3]) : 3;
    const int perFamily = argc > 4 ? std::atoi(argv[4]) : 2;
    const std::string outPath = argc > 5 ? argv[5] : "results/B_bfs.csv";
    const std::vector<int> tailles = lireTailles(argc > 6 ? argv[6] : "10,20,30");

    std::ofstream csv(outPath);
    if (!csv) { std::cerr << "Impossible d'ecrire " << outPath << " (le dossier results existe ?)\n"; return 1; }
    csv << std::fixed << std::setprecision(4);
    csv << "algo,n,instance_id,family,capacity,time_ms,value,status,peak_queue,mem_bfs_mo,nodes,mem_kb\n";

    const double octetsParEtat = 32.0;   // un état = 2 long long + 1 masque 64 bits + 2 int
    int lignes = 0, invalides = 0;

    for (int n : tailles) {
        std::vector<Instance> instances;
        try { instances = loadSample(root, n, perFamily); }
        catch (const std::exception& e) { std::cerr << "Erreur : " << e.what() << "\n"; continue; }
        std::printf("n=%d : %zu instances\n", n, instances.size());

        for (const Instance& in : instances) {
            BfsResult b;
            double totalMs = 0.0;
            int faits = 0;
            for (int r = 0; r < reps; ++r) {
                double ms = timeMs([&] { b = bfsSolveEx(in.weights, in.values, in.capacity, timeout); });
                if (b.status != BfsStatus::OK) break;   // arrêt prématuré : pas de temps à moyenner
                totalMs += ms; ++faits;
                if (ms > 2000.0) break;                 // run long : inutile de répéter
            }
            const bool ok = (b.status == BfsStatus::OK);

            if (ok) {                                   // vérification de la solution renvoyée
                long long sw = 0, sv = 0;
                for (int i : b.res.items) { sw += in.weights[i]; sv += in.values[i]; }
                if (sw > in.capacity || sv != b.res.value) {
                    ++invalides;
                    std::printf("  SOLUTION INVALIDE sur %s\n", in.id.c_str());
                }
            }

            const double memMo = b.peakQueueStates * octetsParEtat / 1e6;
            csv << "bfs," << in.n << ',' << in.id << ',' << in.family << ',' << in.capacity << ',';
            if (ok) csv << totalMs / faits;             // vide si timeout / memout
            csv << ',';
            if (ok) csv << b.res.value;
            csv << ',' << nomStatut(b.status) << ',' << b.peakQueueStates << ',' << memMo << ','
                << b.res.nodes << ',' << peakMemoryKB() << '\n';
            ++lignes;

            std::printf("  %-28s %s  %-7s  file max=%zu etats (%.1f Mo)\n", in.family.c_str(), in.id.c_str(),
                        nomStatut(b.status), b.peakQueueStates, memMo);
        }
    }

    std::printf("Termine : %d lignes dans %s. %s\n", lignes, outPath.c_str(),
                invalides ? "DES SOLUTIONS SONT INVALIDES !" : "Toutes les solutions sont valides.");
    return invalides ? 1 : 0;
}
