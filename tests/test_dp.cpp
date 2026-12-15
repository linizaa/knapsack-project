// Test de la DP (Membre C) : compare dpTopDown et dpBottomUp a une force brute.
#include <algorithm>
#include <cassert>
#include <iostream>
#include <random>
#include "common.hpp"

static long long brute(const std::vector<long long>& w, const std::vector<long long>& v, long long W) {
    int n = (int)w.size();
    long long best = 0;
    for (int m = 0; m < (1 << n); m++) {
        long long sw = 0, sv = 0;
        for (int i = 0; i < n; i++) if (m >> i & 1) { sw += w[i]; sv += v[i]; }
        if (sw <= W) best = std::max(best, sv);
    }
    return best;
}

static void check(const Result01& r, const std::vector<long long>& w,
                  const std::vector<long long>& v, long long W) {
    long long sw = 0, sv = 0;
    for (int i : r.items) { sw += w[i]; sv += v[i]; }
    assert(sw <= W);          // solution realisable
    assert(sv == r.value);    // valeur coherente avec les objets choisis
}

int main() {
    // Mini-exemple : poids {1,3,4,5}, valeurs {1,4,5,7}, W=7 -> optimum 9
    std::vector<long long> w{1, 3, 4, 5}, v{1, 4, 5, 7};
    Result01 a = dpBottomUp(w, v, 7, 10), b = dpTopDown(w, v, 7, 10);
    std::cout << "bottom-up = " << a.value << ", top-down = " << b.value << " (attendu 9)\n";
    assert(a.value == 9 && b.value == 9);
    check(a, w, v, 7); check(b, w, v, 7);

    std::mt19937 rng(42);
    for (int t = 0; t < 2000; t++) {
        int n = rng() % 15 + 1;
        std::vector<long long> ww(n), vv(n);
        for (int i = 0; i < n; i++) { ww[i] = rng() % 20 + 1; vv[i] = rng() % 50 + 1; }
        long long W = rng() % 100 + 1;
        long long ref = brute(ww, vv, W);
        Result01 x = dpBottomUp(ww, vv, W, 10), y = dpTopDown(ww, vv, W, 10);
        assert(x.value == ref && y.value == ref);
        check(x, ww, vv, W); check(y, ww, vv, W);
    }

    // Cas limite : memout renvoye proprement (pas de crash, pas de valeur inventee)
    std::vector<long long> bw(10000, 1), bv(10000, 1);
    Result01 big = dpTopDown(bw, bv, 2000000, 10);
    assert(big.memout && !big.timeout);
    std::cout << "memout detecte pour n=10000, W=2e6 : OK\n";

    std::cout << "Tous les tests passent\n";
}