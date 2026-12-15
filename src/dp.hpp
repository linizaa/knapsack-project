#pragma once
#include "common.hpp"

// Programmation dynamique bottom-up (tabulation)
Result01 dp_bottom_up(const std::vector<int>& w, const std::vector<int>& v,
                      long long W, double deadline_seconds);

// Programmation dynamique top-down (memoisation)
Result01 dp_top_down(const std::vector<int>& w, const std::vector<int>& v,
                     long long W, double deadline_seconds);