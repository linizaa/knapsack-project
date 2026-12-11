// Membre A : banc de mesure des DFS (récursif vs itératif)
//
// Pour chaque instance, mesure le temps des DEUX DFS avec plusieurs répétitions
// (moyenne + écart-type), compte les noeuds explorés et écrit tout dans un CSV.
//
// Tailles mesurées :
//   - natives (lues dans le dataset) : n = 10, 20, 30, 50   (n = 50 : on s'attend à des TIMEOUTS)
//   - dérivées (créées à partir des instances n=30) : n = 22, 24, 26, 28
//       On garde les k premiers objets et on réduit la capacité dans la même proportion
//       (W' = W * somme_poids_k / somme_poids_totale), pour garder la même "tension" du problème.
//       !! À signaler dans le rapport : ce sont des instances dérivées, pas du dataset original.
//
// Usage :  bench_dfs [dataRoot=data] [timeoutSec=60] [reps=3] [maxN=30] [outCsv=results/A_dfs_bench.csv] [perFamily=1] [minN=0]
//   Exemple rapide (1 min)  :  bench_dfs data 60 3 26
//   Exemple complet (long)  :  bench_dfs data 60 3 30
//   Seulement n = 50 (timeouts)  :  bench_dfs data 10 1 50 results/A_dfs_n50.csv 1 50
//
// Règles de mesure :
//   - run très court (< 5 ms) : on répète l'appel plusieurs fois dans la mesure et on divise
//     (sinon l'horloge est trop imprécise).
//   - run très long (> 2 s)   : on limite à 2 mesures pour ne pas attendre des heures.
//   - timeout : on le RAPPORTE (timeout=1, pas de temps), on n'invente jamais un temps.
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <functional>
#include <iostream>
#include <numeric>
#include <string>
#include "bench.hpp"
#include "common.hpp"
#include "dataset.hpp"

struct Stat {
    double mean = 0, sd = 0;
    int reps = 0;
    Result01 last;      // dernier résultat (valeur, noeuds, timeout)
};

static Stat measure(const std::function<Result01()>& f, int reps) {
    Stat s;
    Result01 r;
    double t0 = timeMs([&] { r = f(); });          // première exécution (aussi échauffement)
    s.last = r;
    if (r.timeout) return s;

    int inner = 1;                                  // runs très courts : on répète pour mesurer
    if (t0 < 5.0) inner = (int)std::min(200000.0, std::ceil(20.0 / std::max(t0, 0.0005)));
    int R = (t0 > 2000.0) ? std::min(reps, 2) : reps;

    std::vector<double> times;
    for (int k = 0; k < R; ++k) {
        double t;
        if (inner == 1 && k == 0) t = t0;           // on réutilise la 1re mesure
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

// Instance dérivée : k premiers objets, capacité réduite proportionnellement.
static Instance derive(const Instance& in, int k) {
    Instance d;
    d.id = in.id + "_k" + std::to_string(k);
    d.family = in.family;
    d.n = k;
    d.weights.assign(in.weights.begin(), in.weights.begin() + k);
    d.values.assign(in.values.begin(), in.values.begin() + k);
    long long sumAll = std::accumulate(in.weights.begin(), in.weights.end(), 0LL);
    long long sumK = std::accumulate(d.weights.begin(), d.weights.end(), 0LL);
    long double cap = (long double)in.capacity * (long double)sumK / (long double)sumAll;
    d.capacity = std::max(1LL, (long long)cap);
    return d;
}

struct Case { Instance inst; bool derived; };

int main(int argc, char** argv) {
    std::string root = argc > 1 ? argv[1] : "data";
    double timeout = argc > 2 ? std::atof(argv[2]) : 60.0;
    int reps = argc > 3 ? std::atoi(argv[3]) : 3;
    int maxN = argc > 4 ? std::atoi(argv[4]) : 30;
    std::string outPath = argc > 5 ? argv[5] : "results/A_dfs_bench.csv";
    int perFamily = argc > 6 ? std::atoi(argv[6]) : 1;
    int minN = argc > 7 ? std::atoi(argv[7]) : 0;      // ignore les tailles < minN

    // ---- Construction de la liste des cas, par taille croissante ----
    std::vector<Case> cases;
    try {
        std::vector<Instance> n30 = loadSample(root, 30, perFamily);
        for (int n : {10, 20}) if (n <= maxN && n >= minN)
            for (auto& in : loadSample(root, n, perFamily)) cases.push_back({in, false});
        for (int k : {22, 24, 26, 28}) if (k <= maxN && k >= minN)
            for (auto& in : n30) cases.push_back({derive(in, k), true});
        if (30 <= maxN && 30 >= minN)
            for (auto& in : n30) cases.push_back({in, false});
        if (50 <= maxN && 50 >= minN)       // taille native la plus proche : exhaustif très probablement impossible
            for (auto& in : loadSample(root, 50, perFamily)) cases.push_back({in, false});
    } catch (const std::exception& e) {
        std::cerr << "Erreur : " << e.what() << "\n";
        return 1;
    }

    std::filesystem::path p(outPath);
    if (p.has_parent_path()) std::filesystem::create_directories(p.parent_path());
    std::ofstream csv(outPath);
    if (!csv) { std::cerr << "Impossible d'ecrire " << outPath << "\n"; return 1; }
    // Les 9 premieres colonnes suivent le format de bench.hpp (compatible avec scripts/plot_results.py)
    csv << "algo,n,instance_id,family,capacity,time_ms,value,timeout,mem_kb,std_ms,nodes,tree_frac,reps,derived\n";

    std::printf("Mesure des DFS : %zu instances, timeout=%gs, reps=%d, maxN=%d\n", cases.size(), timeout, reps, maxN);
    std::printf("Resultats ecrits dans : %s\n\n", outPath.c_str());

    int mismatches = 0;
    for (const Case& c : cases) {
        const Instance& in = c.inst;
        const auto& w = in.weights; const auto& v = in.values; long long W = in.capacity;

        struct { const char* name; std::function<Result01()> f; } algos[2] = {
            {"dfs_recursive", [&] { return dfsRecursive(w, v, W, timeout); }},
            {"dfs_iterative", [&] { return dfsIterative(w, v, W, timeout); }},
        };

        Stat st[2];
        for (int a = 0; a < 2; ++a) {
            try { st[a] = measure(algos[a].f, reps); }
            catch (const NotImplemented&) { std::printf("[%s] %s : [A FAIRE]\n", in.id.c_str(), algos[a].name); return 1; }

            const Result01& r = st[a].last;
            double treeSize = std::pow(2.0, in.n + 1) - 1.0;     // nombre total de noeuds si rien n'est coupe
            double frac = r.timeout ? 0.0 : (double)r.nodes / treeSize;

            if (r.timeout)
                std::printf("n=%-3d %-27s %-14s TIMEOUT (>%gs)\n", in.n, in.family.c_str(), algos[a].name, timeout);
            else
                std::printf("n=%-3d %-27s %-14s moy=%10.4f ms  ecart-type=%9.4f  noeuds=%-12lld (%.4f%% de l'arbre)  valeur=%lld\n",
                            in.n, in.family.c_str(), algos[a].name, st[a].mean, st[a].sd, r.nodes, frac * 100.0, r.value);

            csv << algos[a].name << ',' << in.n << ',' << in.id << ',' << in.family << ',' << in.capacity << ',';
            if (r.timeout) csv << ',';                    // pas de temps invente
            else csv << st[a].mean << ',';
            csv << (r.timeout ? 0 : r.value) << ',' << (r.timeout ? 1 : 0) << ",0,"
                << st[a].sd << ',' << r.nodes << ',' << frac << ',' << st[a].reps << ',' << (c.derived ? 1 : 0) << '\n';
            csv.flush();
        }
        if (!st[0].last.timeout && !st[1].last.timeout && st[0].last.value != st[1].last.value) {
            ++mismatches;
            std::printf("  !!! VALEURS DIFFERENTES sur %s : %lld vs %lld\n", in.id.c_str(), st[0].last.value, st[1].last.value);
        }
    }
    std::printf("\nTermine. %s\n", mismatches == 0 ? "Les deux DFS donnent toujours la meme valeur." : "ATTENTION : ecarts de valeur trouves !");
    return mismatches == 0 ? 0 : 1;
}
