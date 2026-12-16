// Membre D : 3 stratégies gloutonnes pour le sac à dos FRACTIONNAIRE
//
// Principe commun : on trie les objets selon un critère, on les prend ENTIERS tant
// qu'ils rentrent, puis on prend une FRACTION du premier objet qui ne rentre plus
// pour remplir exactement la capacité.
//   Stratégie 1 : plus grande valeur d'abord      (pas toujours optimale)
//   Stratégie 2 : plus petit poids d'abord        (pas toujours optimale)
//   Stratégie 3 : meilleur ratio valeur/poids d'abord (optimale, argument d'échange)
//
// Complexité temps : O(n log n) (le tri domine, le remplissage est en O(n)).
// Complexité espace : O(n) (tableau des indices triés + solution).
#include <algorithm>
#include <numeric>
#include <utility>
#include <vector>

#include "common.hpp"

namespace {

// Remplit le sac en suivant l'ordre donné. Renvoie la valeur et les (indice, fraction).
ResultFrac remplirSac(const std::vector<long long>& w, const std::vector<long long>& v,
                      long long W, const std::vector<int>& ordre) {
    ResultFrac res;
    long long reste = W;                       // capacité encore libre
    long double total = 0.0L;                  // long double : moins d'erreurs d'arrondi

    for (int i : ordre) {
        if (reste <= 0) break;
        if (w[i] <= reste) {                   // l'objet rentre en entier
            reste -= w[i];
            total += v[i];
            res.items.emplace_back(i, 1.0);
        } else {                               // on prend seulement une fraction
            const double frac = (double)reste / (double)w[i];
            total += (long double)frac * v[i];
            res.items.emplace_back(i, frac);
            reste = 0;
        }
    }
    res.value = (double)total;
    return res;
}

// Tableau des indices 0, 1, ..., n-1 (qu'on va trier).
std::vector<int> indices(int n) {
    std::vector<int> ordre(n);
    std::iota(ordre.begin(), ordre.end(), 0);
    return ordre;
}

}  // namespace

// Stratégie 1 : plus grande valeur d'abord (à valeur égale : le plus léger).
ResultFrac greedyHighestValue(const std::vector<long long>& w, const std::vector<long long>& v,
                              long long W) {
    std::vector<int> ordre = indices((int)w.size());
    std::sort(ordre.begin(), ordre.end(), [&](int a, int b) {
        if (v[a] != v[b]) return v[a] > v[b];
        if (w[a] != w[b]) return w[a] < w[b];
        return a < b;
    });
    return remplirSac(w, v, W, ordre);
}

// Stratégie 2 : plus petit poids d'abord (à poids égal : la plus grande valeur).
ResultFrac greedyLowestWeight(const std::vector<long long>& w, const std::vector<long long>& v,
                              long long W) {
    std::vector<int> ordre = indices((int)w.size());
    std::sort(ordre.begin(), ordre.end(), [&](int a, int b) {
        if (w[a] != w[b]) return w[a] < w[b];
        if (v[a] != v[b]) return v[a] > v[b];
        return a < b;
    });
    return remplirSac(w, v, W, ordre);
}

// Stratégie 3 : meilleur ratio v/w d'abord.
// Pour comparer v[a]/w[a] et v[b]/w[b] sans division (donc sans erreur d'arrondi),
// on compare les produits en croix : v[a]*w[b] et v[b]*w[a].
// Poids et valeurs <= 1000 dans le dataset : le produit tient largement dans un long long.
ResultFrac greedyBestRatio(const std::vector<long long>& w, const std::vector<long long>& v,
                           long long W) {
    std::vector<int> ordre = indices((int)w.size());
    std::sort(ordre.begin(), ordre.end(), [&](int a, int b) {
        const long long gauche = v[a] * w[b];
        const long long droite = v[b] * w[a];
        if (gauche != droite) return gauche > droite;
        if (w[a] != w[b]) return w[a] < w[b];
        return a < b;
    });
    return remplirSac(w, v, W, ordre);
}
