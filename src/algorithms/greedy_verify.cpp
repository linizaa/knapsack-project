// greedy_verify.cpp -- Feasibility and optimality checks for ResultFrac.
#include <algorithm>
#include <cmath>
#include <utility>
#include <vector>

#include "common.hpp"

namespace {

__extension__ using i128 = __int128;

}  // namespace

bool isFeasibleFrac(const std::vector<long long>& w,
                    const std::vector<long long>& v,
                    long long W,
                    const ResultFrac& r) {
    const int n = static_cast<int>(w.size());
    std::vector<char> seen(n, 0);
    long double usedWeight = 0.0L;
    long double usedValue = 0.0L;

    for (const auto& [idx, frac] : r.items) {
        if (idx < 0 || idx >= n || seen[idx]) return false;
        if (!(frac > 0.0 && frac <= 1.0 + 1e-12)) return false;
        seen[idx] = 1;
        usedWeight += static_cast<long double>(frac) * static_cast<long double>(w[idx]);
        usedValue += static_cast<long double>(frac) * static_cast<long double>(v[idx]);
    }

    if (usedWeight > static_cast<long double>(W) + 1e-6L) return false;
    return std::fabs(static_cast<double>(usedValue) - r.value) <=
           1e-9 * std::max(1.0, r.value);
}

bool isOptimalByDuality(const std::vector<long long>& w,
                        const std::vector<long long>& v,
                        long long W,
                        const ResultFrac& r,
                        double relTol = 1e-9) {
    if (W <= 0) return r.value == 0.0;
    const int n = static_cast<int>(w.size());

    long double used = 0.0L;
    for (const auto& [idx, frac] : r.items) {
        used += static_cast<long double>(frac) * static_cast<long double>(w[idx]);
    }

    i128 p = 0;
    i128 q = 1;
    if (used >= static_cast<long double>(W) - 1e-9L) {
        bool first = true;
        for (const auto& [idx, frac] : r.items) {
            (void)frac;
            const i128 pi = static_cast<i128>(v[idx]);
            const i128 qi = static_cast<i128>(w[idx]);
            if (first || pi * q < p * qi) {
                p = pi;
                q = qi;
                first = false;
            }
        }
    }

    i128 num = p * static_cast<i128>(W);
    for (int i = 0; i < n; ++i) {
        const i128 term =
            static_cast<i128>(v[i]) * q - p * static_cast<i128>(w[i]);
        if (term > 0) num += term;
    }

    const long double ub =
        static_cast<long double>(num) / static_cast<long double>(q);
    return std::fabs(ub - static_cast<long double>(r.value)) <=
           relTol * std::max<long double>(1.0L, ub);
}
