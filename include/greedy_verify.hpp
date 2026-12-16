// greedy_verify.hpp : vérifications des solutions du sac à dos fractionnaire (Membre D)
#pragma once
#include <vector>
#include "common.hpp"

// Vrai si la solution est réalisable : indices valides et sans doublon, fractions dans ]0,1],
// poids total <= W, et valeur annoncée = somme des fractions * valeurs.
bool isFeasibleFrac(const std::vector<long long>& w, const std::vector<long long>& v,
                    long long W, const ResultFrac& r);

// Vrai si la valeur est égale à une borne supérieure de l'optimum (donc la solution est optimale).
bool isOptimalByDuality(const std::vector<long long>& w, const std::vector<long long>& v,
                        long long W, const ResultFrac& r, double tolRel = 1e-9);
