// Membre A : banc de mesure des DFS sur TOUTES les tailles du dataset
//
// Le sujet demande d'executer les algorithmes sur le benchmark et de trouver
// la plus grande taille que chaque algorithme peut resoudre.
// Comme le dataset contient 15 000 instances, on prend un ECHANTILLON :
//   - perFamily instances par famille (par defaut 1, donc 10 instances par taille) ;
//   - les 15 tailles natives : 10, 20, 30, 50, 75, ..., 10000.
//
// Regle d'arret (pour ne pas attendre des heures pour rien) :
//   si un algorithme fait TIMEOUT sur une famille a la taille n, on ne le relance plus
//   sur cette famille pour les tailles suivantes (l'arbre est encore plus grand).
//   Ces cas sont notes "non lance" dans la console et ne sont pas ecrits dans le CSV :
//   on ne leur donne ni temps ni valeur (a expliquer dans le rapport).
//
// Usage :  bench_dfs_all [dataRoot=data] [timeoutSec=10] [reps=3] [outCsv=results/A_dfs_all.csv] [perFamily=1]
//   Exemple :  .\bench_dfs_all.exe data 10 3 results/A_dfs_all.csv 1
//
// Comme dans bench_dfs : un timeout est RAPPORTE (timeout=1, colonne time_ms vide),
// on n'invente jamais de temps.
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <functional>
#include <iostream>
#include <numeric>
#include <map>
#include <set>
#include <string>
#include "bench.hpp"
#include "common.hpp"
#include "dataset.hpp"

struct Stat {
    double mean = 0, sd = 0;
    int reps = 0;
    Result01 last;      // dernier resultat (valeur, noeuds, timeout)
};

// Meme fonction de mesure que dans bench_dfs.cpp :
// moyenne + ecart-type sur "reps" executions, et une seule execution si timeout.
static Stat measure(const std::function<Result01()>& f, int reps) {
    Stat s;
    Result01 r;
    double t0 = timeMs([&] { r = f(); });
    s.last = r;
    if (r.timeout) return s;

    int inner = 1;                                  // runs tres courts : on repete pour mesurer
    if (t0 < 5.0) inner = (int)std::min(200000.0, std::ceil(20.0 / std::max(t0, 0.0005)));
    int R = (t0 > 2000.0) ? std::min(reps, 2) : reps;

    std::vector<double> times;
    for (int k = 0; k < R; ++k) {
        double t;
        if (inner == 1 && k == 0) t = t0;
        else t = timeMs([&] { for (int j = 0; j < inner; ++j) r = f(); }) / inner;
        times.push_back(t);
    }
    s.reps = R;
    s.mean = std::accumulate(times.begin(), times.end(), 0.0) / R;
    if (R > 1) {
        double ss = 0;
        for (double t : times) ss += (t - s.mean) * (t - s.mean);
        s.sd = std::sqrt(ss / (R - 1));
    }
    s.last = r;
    return s;
}

int main(int argc, char** argv) {
    std::string root = argc > 1 ? argv[1] : "data";
    double timeout = argc > 2 ? std::atof(argv[2]) : 10.0;
    int reps = argc > 3 ? std::atoi(argv[3]) : 3;
    std::string outPath = argc > 4 ? argv[4] : "results/A_dfs_all.csv";
    int perFamily = argc > 5 ? std::atoi(argv[5]) : 1;

    const int sizes[] = {10, 20, 30, 50, 75, 100, 150, 250, 400, 650, 1000, 1600, 2500, 4000, 10000};
    const char* names[2] = {"dfs_recursive", "dfs_iterative"};
    std::set<std::string> stopped[2];    // familles qui ne seront plus lancees, pour chaque algorithme
    std::map<std::string, int> largestSolved[2];   // famille -> plus grande taille resolue

    std::filesystem::path p(outPath);
    if (p.has_parent_path()) std::filesystem::create_directories(p.parent_path());
    std::ofstream csv(outPath);
    if (!csv) { std::cerr << "Impossible d'ecrire " << outPath << "\n"; return 1; }
    csv << "algo,n,instance_id,family,capacity,time_ms,value,timeout,mem_kb,std_ms,nodes,tree_frac,reps,derived\n";

    std::printf("Mesure des DFS sur toutes les tailles : timeout=%gs, reps=%d, %d instance(s) par famille\n",
                timeout, reps, perFamily);
    std::printf("Resultats ecrits dans : %s\n", outPath.c_str());

    int mismatches = 0;
    for (int n : sizes) {
        std::vector<Instance> sample;
        try { sample = loadSample(root, n, perFamily); }
        catch (const std::exception& e) {              // taille absente du dossier data : on la saute
            std::printf("\nn=%d : %s -> taille sautee\n", n, e.what());
            continue;
        }
        std::printf("\n===== n = %d (%zu instances) =====\n", n, sample.size());

        int timeouts[2] = {0, 0}, launched[2] = {0, 0};
        for (const Instance& in : sample) {
            const auto& w = in.weights; const auto& v = in.values; long long W = in.capacity;
            std::function<Result01()> algos[2] = {
                [&] { return dfsRecursive(w, v, W, timeout); },
                [&] { return dfsIterative(w, v, W, timeout); },
            };

            Stat st[2];
            bool ran[2] = {false, false};
            for (int a = 0; a < 2; ++a) {
                if (stopped[a].count(in.family)) {        // timeout deja vu sur cette famille
                    std::printf("n=%-5d %-27s %-14s non lance (timeout a une taille plus petite)\n",
                                in.n, in.family.c_str(), names[a]);
                    continue;
                }
                ran[a] = true;
                ++launched[a];
                st[a] = measure(algos[a], reps);
                const Result01& r = st[a].last;
                // 2^(n+1) - 1 noeuds dans l'arbre complet (devient "inf" pour n tres grand, ce n'est pas grave)
                double treeSize = std::pow(2.0, in.n + 1) - 1.0;
                double frac = r.timeout ? 0.0 : (double)r.nodes / treeSize;

                if (r.timeout) {
                    ++timeouts[a];
                    stopped[a].insert(in.family);         // on ne relancera plus cette famille
                    std::printf("n=%-5d %-27s %-14s TIMEOUT (>%gs)  noeuds=%lld\n",
                                in.n, in.family.c_str(), names[a], timeout, r.nodes);
                } else {
                    largestSolved[a][in.family] = in.n;     // les tailles sont croissantes
                    std::printf("n=%-5d %-27s %-14s moy=%10.4f ms  noeuds=%-12lld valeur=%lld\n",
                                in.n, in.family.c_str(), names[a], st[a].mean, r.nodes, r.value);
                }

                csv << names[a] << ',' << in.n << ',' << in.id << ',' << in.family << ',' << in.capacity << ',';
                if (r.timeout) csv << ',';                    // pas de temps invente
                else csv << st[a].mean << ',';
                csv << (r.timeout ? 0 : r.value) << ',' << (r.timeout ? 1 : 0) << ",0,"
                    << st[a].sd << ',' << r.nodes << ',' << frac << ',' << st[a].reps << ",0\n";
                csv.flush();
            }
            // Verification : si les deux DFS ont termine, ils doivent trouver la meme valeur
            if (ran[0] && ran[1] && !st[0].last.timeout && !st[1].last.timeout
                && st[0].last.value != st[1].last.value) {
                ++mismatches;
                std::printf("  !!! VALEURS DIFFERENTES sur %s\n", in.id.c_str());
            }
        }

        // Bilan de la taille n
        for (int a = 0; a < 2; ++a)
            std::printf("%s : %d instance(s) lancee(s), %d timeout(s), a n=%d\n",
                        names[a], launched[a], timeouts[a], n);
    }

    std::printf("\n===== Bilan =====\n");
    std::printf("Plus grande taille resolue (sans timeout), par famille :\n");
    std::printf("%-27s %14s %14s\n", "famille", names[0], names[1]);
    for (const auto& fam : largestSolved[0])
        std::printf("%-27s %14d %14d\n", fam.first.c_str(), fam.second, largestSolved[1][fam.first]);
    std::printf("%s\n", mismatches == 0 ? "Les deux DFS donnent toujours la meme valeur." : "ATTENTION : ecarts de valeur trouves !");
    return mismatches == 0 ? 0 : 1;
}
