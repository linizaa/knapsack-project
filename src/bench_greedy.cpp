// Membre D : banc de mesure des 3 gloutons (sac à dos fractionnaire)
//
// Pour chaque instance de l'échantillon :
//   - lance les 3 stratégies, vérifie que la solution est réalisable,
//     et vérifie que la stratégie "ratio" est bien optimale ;
//   - mesure le temps moyen sur plusieurs répétitions ;
//   - calcule l'écart de qualité par rapport au ratio (optimal) :
//       ecart_pct = 100 * (valeur_ratio - valeur) / valeur_ratio
// Fichiers produits :
//   <prefix>.csv        une ligne par (stratégie, instance)
//   <prefix>_items.csv  objets choisis et fraction prise (seulement pour n <= maxNItems)
//
// Usage : bench_greedy [--data data] [--prefix results/D_greedy] [--per-family 3]
//                      [--reps 10] [--sizes 10,20,50,...] [--max-n-items 20]
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

#include "bench.hpp"
#include "common.hpp"
#include "dataset.hpp"
#include "greedy_verify.hpp"

namespace {

std::vector<int> lireTailles(const std::string& texte) {   // "10,20,50" -> {10, 20, 50}
    std::vector<int> tailles;
    std::stringstream ss(texte);
    std::string morceau;
    while (std::getline(ss, morceau, ','))
        if (!morceau.empty()) tailles.push_back(std::stoi(morceau));
    return tailles;
}

struct Strategie {
    const char* nom;
    ResultFrac (*f)(const std::vector<long long>&, const std::vector<long long>&, long long);
};

}  // namespace

int main(int argc, char** argv) {
    std::string dataRoot = "data";
    std::string prefix = "results/D_greedy";
    int perFamily = 3, reps = 10, maxNItems = 20;
    std::vector<int> tailles = {10, 20, 30, 50, 75, 100, 150, 250, 400, 650, 1000};

    for (int i = 1; i < argc; ++i) {
        const std::string arg = argv[i];
        if (i + 1 >= argc) { std::cerr << "Valeur manquante apres " << arg << "\n"; return 2; }
        const std::string val = argv[++i];
        if (arg == "--data") dataRoot = val;
        else if (arg == "--prefix") prefix = val;
        else if (arg == "--per-family") perFamily = std::stoi(val);
        else if (arg == "--reps") reps = std::stoi(val);
        else if (arg == "--sizes") tailles = lireTailles(val);
        else if (arg == "--max-n-items") maxNItems = std::stoi(val);
        else { std::cerr << "Option inconnue : " << arg << "\n"; return 2; }
    }

    std::ofstream csv(prefix + ".csv"), csvItems(prefix + "_items.csv");
    if (!csv || !csvItems) { std::cerr << "Impossible d'ecrire " << prefix << ".csv\n"; return 1; }
    csv << std::fixed << std::setprecision(4);     // assez de chiffres, pas de notation 1e+06
    csvItems << std::fixed << std::setprecision(6);
    csv << "algo,n,instance_id,family,capacity,time_ms,value,ecart_pct,nb_objets,mem_kb\n";
    csvItems << "algo,instance_id,item_index,fraction\n";   // item_index : numérotation du dataset (1..n)

    const Strategie strategies[3] = {
        {"greedy_ratio", greedyBestRatio},          // en premier : sert de référence pour l'écart
        {"greedy_value", greedyHighestValue},
        {"greedy_weight", greedyLowestWeight},
    };

    volatile double puits = 0.0;                    // empêche le compilateur de supprimer les appels
    int lignes = 0, echecs = 0;

    for (int n : tailles) {
        std::vector<Instance> instances;
        try { instances = loadSample(dataRoot, n, perFamily); }
        catch (const std::exception& e) { std::cerr << "[ignore] n=" << n << " : " << e.what() << "\n"; continue; }

        for (const Instance& in : instances) {
            double valeurRatio = 0.0;
            for (const Strategie& s : strategies) {
                // 1) un appel pour le résultat + vérifications (non chronométré)
                ResultFrac res = s.f(in.weights, in.values, in.capacity);
                if (!isFeasibleFrac(in.weights, in.values, in.capacity, res)) {
                    std::cerr << "[ERREUR] " << s.nom << " : solution non realisable sur " << in.id << "\n";
                    ++echecs;
                }
                if (s.f == greedyBestRatio) {
                    valeurRatio = res.value;
                    if (!isOptimalByDuality(in.weights, in.values, in.capacity, res)) {
                        std::cerr << "[ERREUR] ratio non optimal sur " << in.id << "\n";
                        ++echecs;
                    }
                }

                // 2) temps moyen sur reps répétitions
                double totalMs = 0.0;
                for (int r = 0; r < reps; ++r) {
                    ResultFrac tmp;
                    totalMs += timeMs([&] { tmp = s.f(in.weights, in.values, in.capacity); });
                    puits = puits + tmp.value;
                }

                const double ecart = valeurRatio > 0 ? 100.0 * (valeurRatio - res.value) / valeurRatio : 0.0;
                csv << s.nom << ',' << in.n << ',' << in.id << ',' << in.family << ',' << in.capacity << ','
                    << totalMs / reps << ',' << res.value << ',' << ecart << ',' << res.items.size() << ','
                    << peakMemoryKB() << '\n';
                ++lignes;

                // 3) objets choisis + fraction (petites instances seulement, sinon fichier énorme)
                if (in.n <= maxNItems)
                    for (const auto& [i, frac] : res.items)
                        csvItems << s.nom << ',' << in.id << ',' << i + 1 << ',' << frac << '\n';
            }
        }
    }

    std::cout << "Termine : " << lignes << " lignes dans " << prefix << ".csv (objets dans "
              << prefix << "_items.csv)\n";
    if (echecs > 0) std::cout << "ATTENTION : " << echecs << " verification(s) echouee(s).\n";
    else std::cout << "Toutes les verifications sont OK.\n";
    return echecs > 0 ? 1 : 0;
}
