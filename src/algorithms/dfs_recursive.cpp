// Membre A : DFS récursif (exhaustif)
#include "common.hpp"

// TODO (A) : à chaque objet i, deux choix : l'inclure (si le poids le permet) ou l'exclure.
// Conseils :
//  - Compter les noeuds ; tous les ~4096 noeuds, tester dl.expired() -> res.timeout = true.
//  - Garder le meilleur chemin pour reconstruire les indices (res.items).
//  - Écrire la récurrence et la complexité O(2^n) pour le rapport.
Result01 dfsRecursive([[maybe_unused]] const std::vector<long long>& w,
                      [[maybe_unused]] const std::vector<long long>& v,
                      [[maybe_unused]] long long W, [[maybe_unused]] double timeoutSec) {
    throw NotImplemented("dfsRecursive (Membre A)");
}
