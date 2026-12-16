// Membre B : BFS itératif (exhaustif, niveau par niveau) pour le sac à dos 0/1.
//
// Principe : on explore l'arbre de décision niveau par niveau. Un état = "on a décidé
// des objets 0..level-1, le sac pèse weight et vaut value". Depuis un état de niveau i,
// on crée au plus deux enfants de niveau i+1 :
//     - exclure l'objet i : (weight, value) inchangés
//     - inclure l'objet i : (weight + w[i], value + v[i]), seulement si <= W
// La file FIFO (std::queue) garantit que tous les états du niveau i sortent avant ceux
// du niveau i+1 : c'est exactement un parcours en largeur.
//
// Reconstruction de la solution (deux modes, choisis automatiquement) :
//   - n <= 64 : chaque état porte un masque de bits (bit i = objet i pris).
//   - n  > 64 : un masque ne suffit plus ; chaque état pointe vers un noeud d'un tableau
//               "pool" {parent, objet}. Seule la branche "inclure" crée un noeud
//               (la branche "exclure" réutilise le noeud du parent).
//
// Garde-fous : timeout (test du temps tous les 4096 états retirés de la file, comme conseillé
// dans common.hpp), limite d'états (maxStates) et capture de std::bad_alloc.
#include <cstdint>
#include <new>
#include <queue>
#include <stdexcept>
#include "bfs.hpp"
#include "common.hpp"

namespace {

struct State {
    long long weight;   // poids courant
    long long value;    // valeur courante
    std::uint64_t mask; // objets pris (mode n <= 64)
    int level;          // prochain objet à décider (= nombre d'objets déjà décidés)
    int node;           // dernier noeud du pool (mode n > 64), -1 si aucun objet pris
};

struct PoolNode {
    int parent;  // noeud précédent, -1 si aucun
    int item;    // indice 0-based de l'objet pris
};

}  // namespace

BfsResult bfsSolveEx(const std::vector<long long>& w, const std::vector<long long>& v,
                     long long W, double timeoutSec, std::size_t maxStates) {
    if (w.size() != v.size()) throw std::invalid_argument("bfsSolve : w et v de tailles differentes");
    for (long long x : w)
        if (x < 0) throw std::invalid_argument("bfsSolve : poids negatif non supporte");

    BfsResult out;
    const int n = static_cast<int>(w.size());
    if (W < 0) return out;   // aucun sous-ensemble (meme vide) ne respecte W : resultat vide

    const bool useMask = (n <= 64);
    Deadline dl(timeoutSec);

    std::queue<State> q;                // file FIFO des états à développer
    std::vector<PoolNode> pool;         // utilisé seulement si n > 64
    long long bestValue = 0;            // l'ensemble vide (valeur 0) est toujours réalisable
    std::uint64_t bestMask = 0;
    int bestNode = -1;
    long long popped = 0;
    std::size_t peakQ = 0;

    auto stop = [&](BfsStatus st) {     // arrêt prématuré : on ne renvoie aucune valeur partielle
        BfsResult r;
        r.status = st;
        r.res.timeout = (st == BfsStatus::TIMEOUT);       // temps limite dépassé
        r.res.memout  = (st == BfsStatus::MEMORY_LIMIT);  // mémoire insuffisante
        r.res.nodes = popped;
        r.peakQueueStates = peakQ;
        r.poolNodes = pool.size();
        return r;
    };

    try {
        q.push(State{0, 0, 0, 0, -1});
        peakQ = 1;
        while (!q.empty()) {
            if ((++popped & 4095) == 0 && dl.expired()) return stop(BfsStatus::TIMEOUT);
            const State s = q.front();
            q.pop();
            if (s.level == n) continue;                 // feuille : déjà comptée à sa création
            const int i = s.level;

            // Enfant "exclure l'objet i"
            q.push(State{s.weight, s.value, s.mask, i + 1, s.node});

            // Enfant "inclure l'objet i" (seulement si le sac ne déborde pas).
            // On écrit w[i] <= W - s.weight (et non s.weight + w[i] <= W) pour éviter tout débordement.
            if (w[i] <= W - s.weight) {
                State c{s.weight + w[i], s.value + v[i], s.mask, i + 1, s.node};
                if (useMask) {
                    c.mask |= (std::uint64_t{1} << i);
                } else {
                    pool.push_back(PoolNode{s.node, i});
                    c.node = static_cast<int>(pool.size() - 1);
                }
                if (c.value > bestValue) { bestValue = c.value; bestMask = c.mask; bestNode = c.node; }
                q.push(c);
            }
            if (q.size() > peakQ) peakQ = q.size();
            if (q.size() + pool.size() >= maxStates) return stop(BfsStatus::MEMORY_LIMIT);
        }
    } catch (const std::bad_alloc&) {
        // Ne rien allouer ici (la mémoire est épuisée) : stop() n'alloue pas, et la file / le pool
        // sont libérés automatiquement à la sortie de la fonction.
        return stop(BfsStatus::MEMORY_LIMIT);
    }

    // ---- Reconstruction : indices 0-based, ordre croissant ----
    out.res.value = bestValue;
    out.res.nodes = popped;
    if (useMask) {
        for (int i = 0; i < n; ++i)
            if ((bestMask >> i) & 1u) out.res.items.push_back(i);
    } else {
        for (int k = bestNode; k != -1; k = pool[k].parent) out.res.items.push_back(pool[k].item);
        // la chaîne est parcourue de la fin vers le début : on remet dans l'ordre croissant
        std::vector<int> asc(out.res.items.rbegin(), out.res.items.rend());
        out.res.items.swap(asc);
    }
    out.peakQueueStates = peakQ;
    out.poolNodes = pool.size();
    return out;
}

// Interface commune du groupe (common.hpp).
// En cas d'arrêt prématuré : timeout = true (temps limite) ou memout = true (limite mémoire),
// et aucune valeur n'est renvoyée. bfsSolveEx() donne en plus les statistiques mémoire.
Result01 bfsSolve(const std::vector<long long>& w, const std::vector<long long>& v,
                  long long W, double timeoutSec) {
    return bfsSolveEx(w, v, W, timeoutSec).res;
}
