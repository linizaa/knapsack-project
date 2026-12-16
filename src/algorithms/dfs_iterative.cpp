// Membre A : DFS itératif (recherche exhaustive) pour le sac à dos 0/1
//
// MÊME exploration que le DFS récursif, mais SANS récursion : on gère nous-mêmes
// une PILE (std::vector) qui remplace la "pile d'appels" du programme.
//
// Chaque élément de la pile (un "cadre") représente un appel de la version récursive :
//   i      : objet sur lequel on doit décider
//   weight : poids déjà utilisé
//   value  : valeur déjà obtenue
//   stage  : où on en est dans ce cadre
//            0 = on n'a rien essayé encore  -> on essaie "PRENDRE l'objet i"
//            1 = "prendre" est terminé       -> on essaie "NE PAS PRENDRE"
//            2 = les deux choix sont finis   -> on retire le cadre (retour en arrière)
//
// Complexité temps : O(2^n).  Complexité espace : O(n) (la pile contient au plus n+1 cadres).
#include "common.hpp"

namespace {
struct Frame {
    int i;
    long long weight;
    long long value;
    int stage;
};
}  // namespace

Result01 dfsIterative(const std::vector<long long>& w, const std::vector<long long>& v,
                      long long W, double timeoutSec) {
    const int n = (int)w.size();
    Deadline dl(timeoutSec);

    Result01 res;                       // value = 0, items = {}
    std::vector<int> current;           // objets pris sur le chemin en cours
    std::vector<Frame> stack;
    stack.reserve(n + 2);

    stack.push_back({0, 0, 0, 0});      // cadre de départ (équivalent de explore(0, 0, 0))
    long long nodes = 1;                // on compte comme la version récursive : 1 par cadre créé
    long long steps = 0;                // tours de boucle, pour regarder l'horloge de temps en temps

    while (!stack.empty()) {
        if ((++steps & 4095) == 0 && dl.expired()) {
            res.timeout = true;
            break;
        }

        Frame& f = stack.back();
        const int i = f.i;
        const long long wt = f.weight, val = f.value;

        // CAS DE BASE : feuille (tous les objets sont décidés)
        if (i == n) {
            if (val > res.value) {
                res.value = val;
                res.items = current;    // on mémorise la solution
            }
            stack.pop_back();
            continue;
        }

        const bool fits = (wt + w[i] <= W);

        if (f.stage == 0) {
            f.stage = 1;                // la prochaine fois qu'on revient ici : choix "ne pas prendre"
            if (fits) {                 // CHOIX 1 : prendre l'objet i
                current.push_back(i);
                stack.push_back({i + 1, wt + w[i], val + v[i], 0});
                ++nodes;
            }
        } else if (f.stage == 1) {
            f.stage = 2;
            if (fits) current.pop_back();       // backtracking : on annule "prendre"
            stack.push_back({i + 1, wt, val, 0});   // CHOIX 2 : ne pas prendre l'objet i
            ++nodes;
        } else {
            stack.pop_back();           // les deux choix ont été explorés -> retour en arrière
        }
        // ATTENTION : après push_back, la référence f n'est plus valide : on ne l'utilise plus.
    }

    res.nodes = nodes;
    return res;
}
