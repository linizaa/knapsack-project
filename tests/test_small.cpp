// test_small.cpp : petits exemples à résultat connu, pour vérifier chaque algorithme.
//   0/1 : poids {1,3,4,5}, valeurs {1,4,5,7}, W=7  -> valeur optimale 9 (objets 1 et 2)
//   Fractionnaire : poids {10,20,30}, valeurs {60,100,120}, W=50 -> ratio : 240
#include <cmath>
#include <cstdio>
#include <functional>
#include "common.hpp"

static int failures = 0;

static void check01(const char* name, const std::function<Result01()>& f,
                    const std::vector<long long>& w, const std::vector<long long>& v,
                    long long W, long long expected) {
    try {
        Result01 r = f();
        long long sw = 0, sv = 0;
        for (int i : r.items) { sw += w[i]; sv += v[i]; }
        bool ok = (r.value == expected) && (sv == r.value) && (sw <= W);
        std::printf("%-16s %s (valeur=%lld, attendu=%lld)\n", name, ok ? "OK    " : "ECHEC ", r.value, expected);
        if (!ok) failures++;
    } catch (const NotImplemented&) { std::printf("%-16s [A FAIRE]\n", name); }
}

static void checkFrac(const char* name, const std::function<ResultFrac()>& f,
                      const std::vector<long long>& w, const std::vector<long long>& v,
                      long long W, double expected, bool mustBeOptimal) {
    try {
        ResultFrac r = f();
        double sw = 0, sv = 0;
        for (auto& [i, fr] : r.items) { sw += w[i] * fr; sv += v[i] * fr; }
        bool ok = std::fabs(sv - r.value) < 1e-6 && sw <= W + 1e-6;
        if (mustBeOptimal) ok = ok && std::fabs(r.value - expected) < 1e-6;
        std::printf("%-16s %s (valeur=%.3f%s)\n", name, ok ? "OK    " : "ECHEC ", r.value,
                    mustBeOptimal ? "" : ", pas forcement optimal");
        if (!ok) failures++;
    } catch (const NotImplemented&) { std::printf("%-16s [A FAIRE]\n", name); }
}

int main() {
    std::vector<long long> w{1, 3, 4, 5}, v{1, 4, 5, 7};
    long long W = 7;
    check01("DFS recursif", [&] { return dfsRecursive(w, v, W, 5); }, w, v, W, 9);
    check01("DFS iteratif", [&] { return dfsIterative(w, v, W, 5); }, w, v, W, 9);
    check01("BFS", [&] { return bfsSolve(w, v, W, 5); }, w, v, W, 9);
    check01("DP top-down", [&] { return dpTopDown(w, v, W, 5); }, w, v, W, 9);
    check01("DP bottom-up", [&] { return dpBottomUp(w, v, W, 5); }, w, v, W, 9);

    std::vector<long long> fw{10, 20, 30}, fv{60, 100, 120};
    long long FW = 50;
    checkFrac("Glouton valeur", [&] { return greedyHighestValue(fw, fv, FW); }, fw, fv, FW, 240, false);
    checkFrac("Glouton poids", [&] { return greedyLowestWeight(fw, fv, FW); }, fw, fv, FW, 240, false);
    checkFrac("Glouton ratio", [&] { return greedyBestRatio(fw, fv, FW); }, fw, fv, FW, 240, true);

    std::printf("\n%s\n", failures ? "Des tests ont ECHOUE." : "Aucun echec (les [A FAIRE] ne comptent pas).");
    return failures ? 1 : 0;
}
