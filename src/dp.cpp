#include "dp.hpp"
#include <chrono>
#include <algorithm>
using namespace std;
using Clock = chrono::steady_clock;

// Limites documentées (à ajuster selon la RAM de la machine commune)
static const unsigned long long MAX_CELLS_TD = 300000000ULL;         // top-down : 300M cases * 8 o = 2.4 Go
static const unsigned long long MAX_BITS_BU  = 8ULL * 3000000000ULL; // bottom-up : 3 Go de bits

static double elapsed(Clock::time_point t0) {
    return chrono::duration<double>(Clock::now() - t0).count();
}

// =====================================================================
// BOTTOM-UP : dp[c] = meilleure valeur avec capacité c (tableau 1D)
// take[i][c] = 1 si l'objet i est pris dans l'état (i,c) -> reconstruction
// Récurrence : dp_i[c] = max(dp_{i-1}[c], dp_{i-1}[c-w_i] + v_i)
// Cas de base : dp_0[c] = 0
// =====================================================================
Result01 dp_bottom_up(const vector<int>& w, const vector<int>& v,
                      long long W, double deadline) {
    Result01 res;
    int n = (int)w.size();
    unsigned long long width = (unsigned long long)W + 1;
    if ((unsigned long long)n * width > MAX_BITS_BU) { res.memout = true; return res; }

    auto t0 = Clock::now();
    vector<long long> dp(W + 1, 0);
    vector<bool> take((size_t)n * width, false);

    for (int i = 0; i < n; i++) {
        for (long long c = W; c >= w[i]; c--) {      // décroissant : 1D valide
            long long cand = dp[c - w[i]] + v[i];
            if (cand > dp[c]) {
                dp[c] = cand;
                take[(size_t)i * width + c] = true;
            }
        }
        if (elapsed(t0) > deadline) { res.timeout = true; return res; }
    }
    res.value = dp[W];

    long long c = W;                                  // reconstruction
    for (int i = n - 1; i >= 0; i--)
        if (take[(size_t)i * width + c]) { res.items.push_back(i); c -= w[i]; }
    reverse(res.items.begin(), res.items.end());
    return res;
}

// =====================================================================
// TOP-DOWN : f(i,c) = meilleure valeur avec objets i..n-1 et capacité c
// Cas de base : f(n,c) = 0
// Récurrence : f(i,c) = max(f(i+1,c), v_i + f(i+1,c-w_i)) si w_i <= c
// =====================================================================
namespace {
struct TD {
    const vector<int>& w; const vector<int>& v;
    int n; long long W;
    vector<long long> memo;                 // -1 = non calculé
    Clock::time_point t0; double deadline; bool to = false;
    unsigned long long cnt = 0;

    TD(const vector<int>& w_, const vector<int>& v_, long long W_)
        : w(w_), v(v_), n((int)w_.size()), W(W_) {}

    size_t idx(int i, long long c) const { return (size_t)i * (W + 1) + c; }

    long long f(int i, long long c) {
        if (to) return 0;
        if (i == n) return 0;
        long long &m = memo[idx(i, c)];
        if (m != -1) return m;
        if ((++cnt & 0xFFFF) == 0 && elapsed(t0) > deadline) { to = true; return 0; }
        long long best = f(i + 1, c);
        if (w[i] <= c) best = max(best, v[i] + f(i + 1, c - w[i]));
        return m = best;
    }
};
}

Result01 dp_top_down(const vector<int>& w, const vector<int>& v,
                     long long W, double deadline) {
    Result01 res;
    int n = (int)w.size();
    if ((unsigned long long)(n + 1) * (W + 1) > MAX_CELLS_TD) { res.memout = true; return res; }

    TD s(w, v, W);
    s.memo.assign((size_t)(n + 1) * (W + 1), -1);
    s.t0 = Clock::now(); s.deadline = deadline;

    res.value = s.f(0, W);
    if (s.to) { res.timeout = true; res.value = 0; return res; }

    long long c = W;                          // reconstruction
    for (int i = 0; i < n; i++) {
        long long a = s.f(i, c), b = s.f(i + 1, c);
        if (a != b) { res.items.push_back(i); c -= w[i]; }  // a != b => objet i pris
    }
    return res;
}