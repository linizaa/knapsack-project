// main.cpp : lance tous les algorithmes sur un échantillon d'instances et affiche un résumé.
//   Usage :  ./knapsack_main [dataRoot=data] [n=10] [perFamily=1] [timeoutSec=10]
// Les algorithmes pas encore écrits sont signalés "[A FAIRE]" sans faire planter le programme.
#include <cstdio>
#include <cstdlib>
#include <functional>
#include <iostream>
#include <string>
#include "bench.hpp"
#include "common.hpp"
#include "dataset.hpp"

static void run01(const char* name, double timeout, const std::function<Result01()>& f) {
    try {
        Result01 r;
        double ms = timeMs([&] { r = f(); });
        if (r.timeout) std::printf("  %-14s TIMEOUT (>%.1fs)\n", name, timeout);
        else std::printf("  %-14s valeur=%-10lld  %9.3f ms  (%zu objets)\n", name, r.value, ms, r.items.size());
    } catch (const NotImplemented&) {
        std::printf("  %-14s [A FAIRE]\n", name);
    }
}
static void runFrac(const char* name, const std::function<ResultFrac()>& f) {
    try {
        ResultFrac r;
        double ms = timeMs([&] { r = f(); });
        std::printf("  %-14s valeur=%-12.3f  %9.3f ms  (%zu objets)\n", name, r.value, ms, r.items.size());
    } catch (const NotImplemented&) {
        std::printf("  %-14s [A FAIRE]\n", name);
    }
}

int main(int argc, char** argv) {
    std::string root = argc > 1 ? argv[1] : "data";
    int n = argc > 2 ? std::atoi(argv[2]) : 10;
    int perFamily = argc > 3 ? std::atoi(argv[3]) : 1;
    double timeout = argc > 4 ? std::atof(argv[4]) : 10.0;

    std::vector<Instance> instances;
    try { instances = loadSample(root, n, perFamily); }
    catch (const std::exception& e) { std::cerr << "Erreur : " << e.what() << "\n"; return 1; }

    std::printf("%zu instances chargees (n=%d)\n", instances.size(), n);
    for (const Instance& in : instances) {
        std::printf("\n[%s] famille=%s  n=%d  W=%lld\n", in.id.c_str(), in.family.c_str(), in.n, in.capacity);
        const auto& w = in.weights; const auto& v = in.values; long long W = in.capacity;
        if (in.n <= 40) {   // au-delà, l'exhaustif n'a aucun sens
            run01("DFS recursif", timeout, [&] { return dfsRecursive(w, v, W, timeout); });
            run01("DFS iteratif", timeout, [&] { return dfsIterative(w, v, W, timeout); });
            run01("BFS", timeout, [&] { return bfsSolve(w, v, W, timeout); });
        } else std::printf("  (exhaustif ignore : n > 40)\n");
        run01("DP top-down", timeout, [&] { return dpTopDown(w, v, W, timeout); });
        run01("DP bottom-up", timeout, [&] { return dpBottomUp(w, v, W, timeout); });
        runFrac("Glouton valeur", [&] { return greedyHighestValue(w, v, W); });
        runFrac("Glouton poids", [&] { return greedyLowestWeight(w, v, W); });
        runFrac("Glouton ratio", [&] { return greedyBestRatio(w, v, W); });
    }
    return 0;
}
