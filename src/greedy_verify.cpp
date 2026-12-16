// greedy_verify.cpp : vérifications des solutions du sac à dos fractionnaire (Membre D)
#include "greedy_verify.hpp"
#include <algorithm>
#include <cmath>

bool isFeasibleFrac(const std::vector<long long>& w, const std::vector<long long>& v,
                    long long W, const ResultFrac& r) {
    const int n = (int)w.size();
    std::vector<char> dejaVu(n, 0);
    long double poids = 0.0L, valeur = 0.0L;

    for (const auto& [i, frac] : r.items) {
        if (i < 0 || i >= n || dejaVu[i]) return false;        // indice invalide ou en double
        if (!(frac > 0.0 && frac <= 1.0 + 1e-12)) return false; // fraction hors de ]0,1]
        dejaVu[i] = 1;
        poids += (long double)frac * w[i];
        valeur += (long double)frac * v[i];
    }
    if (poids > (long double)W + 1e-6L) return false;            // capacité dépassée
    return std::fabs((double)valeur - r.value) <= 1e-9 * std::max(1.0, r.value);
}

// Idée (borne supérieure) : pour tout seuil λ >= 0 et toute solution x (fractions),
//   somme v_i x_i  <=  λ*W + somme max(0, v_i - λ*w_i).
// (Chaque objet rapporte v_i x_i = λ w_i x_i + (v_i - λ w_i) x_i, et somme w_i x_i <= W.)
// On prend λ = p/q = le plus petit ratio parmi les objets pris (si le sac est plein),
// sinon λ = 0. Si la valeur trouvée atteint cette borne, aucune solution ne fait mieux.
// Tous les calculs sont multipliés par q pour rester en nombres entiers.
bool isOptimalByDuality(const std::vector<long long>& w, const std::vector<long long>& v,
                        long long W, const ResultFrac& r, double tolRel) {
    if (W <= 0) return r.value == 0.0;

    long double utilise = 0.0L;
    for (const auto& [i, frac] : r.items) utilise += (long double)frac * w[i];

    long long p = 0, q = 1;                                     // λ = p / q
    if (utilise >= (long double)W - 1e-9L) {                    // sac plein
        bool premier = true;
        for (const auto& item : r.items) {
            const int i = item.first;
            if (premier || v[i] * q < p * w[i]) { p = v[i]; q = w[i]; premier = false; }
        }
    }

    long long num = p * W;                                      // q * borne
    for (size_t i = 0; i < w.size(); ++i) {
        const long long terme = v[i] * q - p * w[i];
        if (terme > 0) num += terme;
    }
    const long double borne = (long double)num / q;
    return std::fabs(borne - (long double)r.value) <= tolRel * std::max<long double>(1.0L, borne);
}
