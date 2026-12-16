// Membre C : programmation dynamique bottom-up (tabulation)
//
// Etat      : dp_i[c] = meilleure valeur avec les i premiers objets et capacite c
// Base      : dp_0[c] = 0 pour tout c
// Recurrence: dp_i[c] = dp_{i-1}[c]                                   si w[i-1] > c
//             dp_i[c] = max(dp_{i-1}[c], dp_{i-1}[c-w[i-1]] + v[i-1]) sinon
// Reponse   : dp_n[W]
// Optimisation memoire : tableau 1D parcouru de W vers w[i] (decroissant), plus un
// bitset take[i][c] (1 bit par etat) pour reconstruire les indices.
// Complexite: temps O(n*W), memoire O(W) en octets + n*(W+1) bits.
#include <algorithm>
#include "common.hpp"

namespace {
// Limite documentee : 8 milliards de bits = 1 Go pour le bitset des decisions.
constexpr unsigned long long MAX_BITS = 8000000000ULL;
}

Result01 dpBottomUp(const std::vector<long long>& w, const std::vector<long long>& v,
                    long long W, double timeoutSec) {
    Result01 res;
    int n = (int)w.size();
    if (W < 0) return res;

    unsigned long long width = (unsigned long long)W + 1;
    if ((unsigned long long)n * width > MAX_BITS) {
        res.memout = true;
        return res;
    }

    Deadline dl(timeoutSec);
    std::vector<long long> dp((size_t)width, 0);
    std::vector<bool> take((size_t)((unsigned long long)n * width), false);

    for (int i = 0; i < n; i++) {
        for (long long c = W; c >= w[i]; c--) {          // decroissant => 1D valide
            long long cand = dp[(size_t)(c - w[i])] + v[i];
            if (cand > dp[(size_t)c]) {
                dp[(size_t)c] = cand;
                take[(size_t)((unsigned long long)i * width + (unsigned long long)c)] = true;
            }
            res.nodes++;
        }
        if (dl.expired()) { res.timeout = true; res.nodes = 0; return res; }
    }
    res.value = dp[(size_t)W];

    // Reconstruction : on remonte de i = n-1 a 0
    long long c = W;
    for (int i = n - 1; i >= 0; i--) {
        if (take[(size_t)((unsigned long long)i * width + (unsigned long long)c)]) {
            res.items.push_back(i);
            c -= w[i];
        }
    }
    std::reverse(res.items.begin(), res.items.end());
    return res;
}