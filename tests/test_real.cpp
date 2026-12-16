// Test sur de vraies instances du dataset (Membre C).
// Usage : test_real.exe "<dossier racine du dataset>" [n]
#include <cstdlib>
#include <iostream>
#include <string>
#include <vector>
#include "common.hpp"
#include "dataset.hpp"

int main(int argc, char** argv) {
    if (argc < 2) { std::cerr << "Usage: test_real.exe <racine> [n]\n"; return 2; }
    std::string root = argv[1];
    int n = (argc >= 3) ? std::atoi(argv[2]) : 10;

    // 100 replicats par famille = toutes les instances de la taille n
    std::vector<Instance> all = loadSample(root, n, 100);
    if (all.empty()) { std::cerr << "Aucune instance lue.\n"; return 2; }
    std::cout << all.size() << " instances lues pour n=" << n << "\n";

    int bad = 0;
    for (size_t k = 0; k < all.size(); k++) {
        const Instance& I = all[k];
        Result01 a = dpBottomUp(I.weights, I.values, I.capacity, 60);
        Result01 b = dpTopDown(I.weights, I.values, I.capacity, 60);

        bool ok = !a.timeout && !a.memout && !b.timeout && !b.memout && a.value == b.value;
        for (const Result01* r : {&a, &b}) {
            long long sw = 0, sv = 0;
            for (int i : r->items) { sw += I.weights[i]; sv += I.values[i]; }
            if (sw > I.capacity || sv != r->value) ok = false;
        }
        if (!ok) { bad++; std::cout << "ECHEC " << I.id << " bu=" << a.value << " td=" << b.value << "\n"; }
        if (k < 5)   // a comparer avec les valeurs du DFS de A
            std::cout << I.id << " " << I.family << " W=" << I.capacity
                      << " valeur=" << a.value << "\n";
    }
    std::cout << (bad ? "Des echecs.\n" : "Tout est coherent : top-down = bottom-up, solutions realisables.\n");
    return bad ? 1 : 0;
}