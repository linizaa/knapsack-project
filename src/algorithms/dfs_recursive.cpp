// Membre A : DFS récursif (recherche exhaustive) pour le sac à dos 0/1
//
// IDÉE : pour chaque objet i, on a 2 choix :
//   (1) PRENDRE l'objet i (seulement si le poids total reste <= W)
//   (2) NE PAS le prendre
// On explore tout l'arbre de décision en profondeur (depth-first).
// Quand on a décidé pour les n objets (feuille), on compare avec le meilleur résultat connu.
//
// Complexité temps : O(2^n) au pire (chaque objet double le nombre de chemins).
// Complexité espace : O(n) (profondeur de la récursion + liste des objets pris).
#include "common.hpp"

namespace {

// Tout ce que la fonction récursive a besoin de partager.
struct DfsState {
    const std::vector<long long>& w;   // poids
    const std::vector<long long>& v;   // valeurs
    long long W;                       // capacité
    Deadline dl;                       // temps limite

    long long bestValue = 0;           // meilleure valeur trouvée jusqu'ici
    std::vector<int> bestItems;        // objets qui donnent cette meilleure valeur
    std::vector<int> current;          // objets pris sur le chemin en cours d'exploration
    long long nodes = 0;               // nombre d'appels (utile pour l'analyse)
    bool timedOut = false;

    DfsState(const std::vector<long long>& w_, const std::vector<long long>& v_,
             long long W_, double timeoutSec)
        : w(w_), v(v_), W(W_), dl(timeoutSec) {}
};

// i      : indice de l'objet sur lequel on doit décider
// weight : poids déjà utilisé    value : valeur déjà obtenue
void explore(DfsState& s, int i, long long weight, long long value) {
    if (s.timedOut) return;                                   // on remonte vite si le temps est écoulé
    if ((++s.nodes & 4095) == 0 && s.dl.expired()) {          // on regarde l'horloge 1 fois sur 4096
        s.timedOut = true;
        return;
    }

    // CAS DE BASE : on a décidé pour tous les objets -> on est sur une feuille
    if (i == (int)s.w.size()) {
        if (value > s.bestValue) {
            s.bestValue = value;
            s.bestItems = s.current;                          // on mémorise la solution
        }
        return;
    }

    // CHOIX 1 : prendre l'objet i (si ça rentre)
    if (weight + s.w[i] <= s.W) {
        s.current.push_back(i);
        explore(s, i + 1, weight + s.w[i], value + s.v[i]);
        s.current.pop_back();                                 // "backtracking" : on annule le choix
    }

    // CHOIX 2 : ne pas prendre l'objet i
    explore(s, i + 1, weight, value);
}

}  // namespace

Result01 dfsRecursive(const std::vector<long long>& w, const std::vector<long long>& v,
                      long long W, double timeoutSec) {
    DfsState s(w, v, W, timeoutSec);
    explore(s, 0, 0, 0);

    Result01 res;
    res.value = s.bestValue;
    res.items = s.bestItems;
    res.timeout = s.timedOut;
    res.nodes = s.nodes;
    return res;
}
