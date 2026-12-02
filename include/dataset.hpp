// dataset.hpp : lecture des fichiers CSV du benchmark (Membre A)
#pragma once
#include <string>
#include <vector>
#include "common.hpp"

// Charge un ÉCHANTILLON d'instances pour une taille n donnée.
//   dataRoot    : dossier contenant knapsack_n0010/, knapsack_n0020/, ... (ex. "data")
//   n           : taille (10, 20, 30, 50, 75, 100, 150, 250, 400, 650, 1000, 1600, 2500, 4000, 10000)
//   perFamily   : nombre d'instances gardées par famille (les réplicats 1..perFamily)
// Le fichier items est lu en flux (une ligne à la fois) : on ne garde en mémoire
// que les objets des instances sélectionnées.
std::vector<Instance> loadSample(const std::string& dataRoot, int n, int perFamily);
