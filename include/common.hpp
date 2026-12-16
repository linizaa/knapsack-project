// =====================================================================
//  common.hpp : types et signatures COMMUNS à tout le groupe.
//  Ne modifiez ce fichier qu'après discussion avec les 4 membres,
//  via une Pull Request (tout le monde en dépend).
// =====================================================================
#pragma once
#include <chrono>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

// ---- Convention : les indices des objets renvoyés sont 0-based
//      (position dans les vecteurs w et v). Le dataset, lui, numérote à partir de 1.

// ---- Instance du problème (chargée depuis les CSV) ----
struct Instance {
    std::string id;          // ex. "KB000001"
    std::string family;      // ex. "uncorrelated"
    int n = 0;               // nombre d'objets
    long long capacity = 0;  // capacité W
    std::vector<long long> weights;  // poids w[i]
    std::vector<long long> values;   // valeurs (profit) v[i]
};

// ---- Résultat 0/1 : valeur + indices des objets choisis ----
struct Result01 {
    long long value = 0;
    std::vector<int> items;     // indices choisis (0-based)
    bool timeout = false;       // true si l'algorithme a dépassé le temps limite
    long long nodes = 0;        // (optionnel) nombre de noeuds / états explorés
    bool memout = false;        // true si la mémoire nécessaire dépasse la limite (pas de résultat)
};

// ---- Résultat fractionnaire : valeur + (indice, fraction prise) ----
struct ResultFrac {
    double value = 0.0;
    std::vector<std::pair<int, double>> items;  // fraction dans ]0,1]
};

// ---- Gestion du timeout ----
// Usage dans un algorithme :   Deadline dl(timeoutSec);
//                              ... if ((++nodes & 4095) == 0 && dl.expired()) { res.timeout = true; return; }
struct Deadline {
    std::chrono::steady_clock::time_point end;
    explicit Deadline(double seconds)
        : end(std::chrono::steady_clock::now() +
              std::chrono::duration_cast<std::chrono::steady_clock::duration>(
                  std::chrono::duration<double>(seconds))) {}
    bool expired() const { return std::chrono::steady_clock::now() >= end; }
};

// ---- Exception levée par les fonctions pas encore écrites ----
struct NotImplemented : std::runtime_error {
    explicit NotImplemented(const std::string& what) : std::runtime_error(what) {}
};

// =====================================================================
//  Signatures des 8 algorithmes (même interface pour tous).
//  w = poids, v = valeurs, W = capacité, timeoutSec = temps max en secondes.
// =====================================================================

// ----- Sac à dos 0/1 : recherche exhaustive (Membre A : DFS, Membre B : BFS) -----
Result01 dfsRecursive(const std::vector<long long>& w, const std::vector<long long>& v,
                      long long W, double timeoutSec);
Result01 dfsIterative(const std::vector<long long>& w, const std::vector<long long>& v,
                      long long W, double timeoutSec);
Result01 bfsSolve(const std::vector<long long>& w, const std::vector<long long>& v,
                  long long W, double timeoutSec);

// ----- Sac à dos 0/1 : programmation dynamique (Membre C) -----
Result01 dpTopDown(const std::vector<long long>& w, const std::vector<long long>& v,
                   long long W, double timeoutSec);
Result01 dpBottomUp(const std::vector<long long>& w, const std::vector<long long>& v,
                    long long W, double timeoutSec);

// ----- Sac à dos fractionnaire : gloutons (Membre D) -----
ResultFrac greedyHighestValue(const std::vector<long long>& w, const std::vector<long long>& v,
                              long long W);
ResultFrac greedyLowestWeight(const std::vector<long long>& w, const std::vector<long long>& v,
                              long long W);
ResultFrac greedyBestRatio(const std::vector<long long>& w, const std::vector<long long>& v,
                           long long W);
