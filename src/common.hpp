#pragma once
#include <vector>
#include <utility>

struct Result01 {
    long long value = 0;
    std::vector<int> items;   // indices choisis
    bool timeout = false;
    bool memout = false;      // mémoire insuffisante : on n'invente aucun résultat
};

struct ResultFrac {
    double value = 0;
    std::vector<std::pair<int,double>> items; // (indice, fraction)
};