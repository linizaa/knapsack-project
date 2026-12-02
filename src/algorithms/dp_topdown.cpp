// Membre C : programmation dynamique top-down (mémoïsation)
#include "common.hpp"

// TODO (C) : état f(i, c) = meilleure valeur avec les objets i..n-1 et capacité restante c.
//   f(n, c) = 0 ;  f(i, c) = f(i+1, c)                           si w[i] > c
//                  f(i, c) = max(f(i+1, c), v[i] + f(i+1, c-w[i])) sinon.
// Penser à : la mémoire (table n x (W+1) énorme pour les grands cas, éventuellement
// map à la place d'un tableau), la profondeur de récursion, la reconstruction des indices.
Result01 dpTopDown([[maybe_unused]] const std::vector<long long>& w,
                   [[maybe_unused]] const std::vector<long long>& v,
                   [[maybe_unused]] long long W, [[maybe_unused]] double timeoutSec) {
    throw NotImplemented("dpTopDown (Membre C)");
}
