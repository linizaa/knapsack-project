#include "../src/dp.hpp"
#include <iostream>
#include <random>
#include <cassert>
#include <algorithm>
using namespace std;

long long brute(const vector<int>& w, const vector<int>& v, long long W) {
    int n = w.size(); long long best = 0;
    for (int m = 0; m < (1 << n); m++) {
        long long sw = 0, sv = 0;
        for (int i = 0; i < n; i++) if (m >> i & 1) { sw += w[i]; sv += v[i]; }
        if (sw <= W) best = max(best, sv);
    }
    return best;
}

void check(const Result01& r, const vector<int>& w, const vector<int>& v, long long W) {
    long long sw = 0, sv = 0;
    for (int i : r.items) { sw += w[i]; sv += v[i]; }
    assert(sw <= W);
    assert(sv == r.value);
}

int main() {
    // Mini-exemple : poids {1,3,4,5}, valeurs {1,4,5,7}, W=7 -> optimum 9
    vector<int> w = {1,3,4,5}, v = {1,4,5,7};
    Result01 a = dp_bottom_up(w, v, 7, 10), b = dp_top_down(w, v, 7, 10);
    cout << "bottom-up = " << a.value << ", top-down = " << b.value << " (attendu 9)\n";
    assert(a.value == 9 && b.value == 9);

    mt19937 rng(42);
    for (int t = 0; t < 2000; t++) {
        int n = rng() % 15 + 1;
        vector<int> w(n), v(n);
        for (int i = 0; i < n; i++) { w[i] = rng() % 20 + 1; v[i] = rng() % 50 + 1; }
        long long W = rng() % 100 + 1;
        long long ref = brute(w, v, W);
        Result01 x = dp_bottom_up(w, v, W, 10), y = dp_top_down(w, v, W, 10);
        assert(x.value == ref && y.value == ref);
        check(x, w, v, W); check(y, w, v, W);
    }
    cout << "Tous les tests passent\n";
}