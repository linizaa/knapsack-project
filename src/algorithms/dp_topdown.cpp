// Membre C : programmation dynamique top-down (memoisation)
//
// Etat      : f(i, c) = meilleure valeur avec les objets i..n-1 et capacite restante c
// Base      : f(n, c) = 0
// Recurrence: f(i, c) = f(i+1, c)                                  si w[i] > c
//             f(i, c) = max(f(i+1, c), v[i] + f(i+1, c - w[i]))    sinon
// Reponse   : f(0, W)
// Complexite: temps O(n*W), memoire O(n*W) (pseudo-polynomial)
#include <algorithm>
#include "common.hpp"

namespace {

// Limite documentee : (n+1)*(W+1) cases de 8 octets. 300 M cases = 2,4 Go.
// Au-dela, on renvoie memout au lieu d'inventer un resultat.
constexpr unsigned long long MAX_CELLS = 300000000ULL;

struct TopDown {
    const std::vector<long long>& w;
    const std::vector<long long>& v;
    int n;
    long long W;
    std::vector<long long> memo;   // -1 = etat non calcule
    Deadline dl;
    bool timedOut = false;
    long long nodes = 0;

    TopDown(const std::vector<long long>& w_, const std::vector<long long>& v_,
            long long W_, double timeoutSec)
        : w(w_), v(v_), n((int)w_.size()), W(W_), dl(timeoutSec) {}

    size_t idx(int i, long long c) const { return (size_t)i * (size_t)(W + 1) + (size_t)c; }

    long long f(int i, long long c) {
        if (timedOut) return 0;
        if (i == n) return 0;                        // cas de base
        long long& m = memo[idx(i, c)];
        if (m != -1) return m;                       // deja calcule
        if ((++nodes & 4095) == 0 && dl.expired()) { timedOut = true; return 0; }
        long long best = f(i + 1, c);                // ne pas prendre i
        if (w[i] <= c)                               // prendre i
            best = std::max(best, v[i] + f(i + 1, c - w[i]));
        return m = best;
    }
};

}  // namespace

Result01 dpTopDown(const std::vector<long long>& w, const std::vector<long long>& v,
                   long long W, double timeoutSec) {
    Result01 res;
    int n = (int)w.size();
    if (W < 0) return res;

    if ((unsigned long long)(n + 1) * (unsigned long long)(W + 1) > MAX_CELLS) {
        res.memout = true;
        return res;
    }

    TopDown s(w, v, W, timeoutSec);
    s.memo.assign((size_t)(n + 1) * (size_t)(W + 1), -1);

    long long best = s.f(0, W);
    res.nodes = s.nodes;
    if (s.timedOut) { res.timeout = true; return res; }
    res.value = best;

    // Reconstruction : l'objet i est pris si f(i,c) != f(i+1,c)
    // (tous ces etats sont deja memorises, aucun nouveau calcul)
    long long c = W;
    for (int i = 0; i < n; i++) {
        if (s.f(i, c) != s.f(i + 1, c)) {
            res.items.push_back(i);
            c -= w[i];
        }
    }
    return res;
}