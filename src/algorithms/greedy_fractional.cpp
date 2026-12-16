// greedy_fractional.cpp -- Member D : Fractional Knapsack (3 greedy strategies)
#include <algorithm>
#include <numeric>
#include <utility>
#include <vector>

#include "common.hpp"

namespace {

__extension__ using i128 = __int128;

ResultFrac fillKnapsack(const std::vector<long long>& w,
                        const std::vector<long long>& v,
                        long long W,
                        const std::vector<int>& order) {
    ResultFrac res;
    if (W <= 0 || order.empty()) return res;

    long long remaining = W;
    long double totalValue = 0.0L;

    for (int idx : order) {
        if (remaining <= 0) break;
        if (w[idx] <= remaining) {
            remaining -= w[idx];
            totalValue += static_cast<long double>(v[idx]);
            res.items.emplace_back(idx, 1.0);
        } else {
            const double frac =
                static_cast<double>(remaining) / static_cast<double>(w[idx]);
            totalValue +=
                static_cast<long double>(frac) * static_cast<long double>(v[idx]);
            res.items.emplace_back(idx, frac);
            remaining = 0;
        }
    }

    res.value = static_cast<double>(totalValue);
    return res;
}

}  // namespace

ResultFrac greedyHighestValue(const std::vector<long long>& w,
                              const std::vector<long long>& v,
                              long long W) {
    const int n = static_cast<int>(w.size());
    std::vector<int> order(n);
    std::iota(order.begin(), order.end(), 0);

    std::sort(order.begin(), order.end(), [&](int a, int b) {
        if (v[a] != v[b]) return v[a] > v[b];
        if (w[a] != w[b]) return w[a] < w[b];
        return a < b;
    });

    return fillKnapsack(w, v, W, order);
}

ResultFrac greedyLowestWeight(const std::vector<long long>& w,
                              const std::vector<long long>& v,
                              long long W) {
    const int n = static_cast<int>(w.size());
    std::vector<int> order(n);
    std::iota(order.begin(), order.end(), 0);

    std::sort(order.begin(), order.end(), [&](int a, int b) {
        if (w[a] != w[b]) return w[a] < w[b];
        if (v[a] != v[b]) return v[a] > v[b];
        return a < b;
    });

    return fillKnapsack(w, v, W, order);
}

ResultFrac greedyBestRatio(const std::vector<long long>& w,
                           const std::vector<long long>& v,
                           long long W) {
    const int n = static_cast<int>(w.size());
    std::vector<int> order(n);
    std::iota(order.begin(), order.end(), 0);

    std::sort(order.begin(), order.end(), [&](int a, int b) {
        const i128 lhs = static_cast<i128>(v[a]) * static_cast<i128>(w[b]);
        const i128 rhs = static_cast<i128>(v[b]) * static_cast<i128>(w[a]);
        if (lhs != rhs) return lhs > rhs;
        if (w[a] != w[b]) return w[a] < w[b];
        return a < b;
    });

    return fillKnapsack(w, v, W, order);
}
