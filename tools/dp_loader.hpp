// Lecture en flux du dataset (Membre C). Header seul, pas de dependance au reste.
// Ne charge en memoire que les instances dont replicate <= maxReplicate.
#pragma once
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <string>
#include <unordered_map>
#include <vector>
#include "common.hpp"

inline std::vector<std::string> splitCsv(const std::string& s) {
    std::vector<std::string> out;
    std::string cur;
    for (char ch : s) {
        if (ch == ',') { out.push_back(cur); cur.clear(); }
        else if (ch != '\r') cur += ch;
    }
    out.push_back(cur);
    return out;
}

// root = dossier qui contient knapsack_n0010, knapsack_n0020, ...
// maxReplicate <= 0 : toutes les instances de la taille n.
inline std::vector<Instance> loadSample(const std::string& root, int n, int maxReplicate) {
    char tag[16];
    std::snprintf(tag, sizeof tag, "%04d", n);
    std::string dir = root + "/knapsack_n" + tag + "/";
    std::string fInst = dir + "instances_n" + tag + ".csv";
    std::string fItems = dir + "items_n" + tag + ".csv";

    std::vector<Instance> inst;
    std::unordered_map<std::string, int> pos;

    std::ifstream fi(fInst);
    if (!fi) { std::cerr << "Fichier introuvable : " << fInst << "\n"; return inst; }
    std::string line;
    std::getline(fi, line);  // en-tete
    while (std::getline(fi, line)) {
        auto c = splitCsv(line);
        if (c.size() < 5) continue;
        int rep = std::atoi(c[3].c_str());
        if (maxReplicate > 0 && rep > maxReplicate) continue;
        Instance I;
        I.id = c[0];
        I.family = c[1];
        I.n = std::atoi(c[2].c_str());
        I.capacity = std::atoll(c[4].c_str());
        I.weights.assign(I.n, 0);
        I.values.assign(I.n, 0);
        pos[I.id] = (int)inst.size();
        inst.push_back(std::move(I));
    }

    std::ifstream fm(fItems);
    if (!fm) { std::cerr << "Fichier introuvable : " << fItems << "\n"; return {}; }
    std::getline(fm, line);  // en-tete
    while (std::getline(fm, line)) {
        size_t p1 = line.find(',');
        if (p1 == std::string::npos) continue;
        auto it = pos.find(line.substr(0, p1));
        if (it == pos.end()) continue;               // instance hors echantillon
        size_t p2 = line.find(',', p1 + 1);
        size_t p3 = line.find(',', p2 + 1);
        int idx = std::atoi(line.c_str() + p1 + 1);
        long long w = std::atoll(line.c_str() + p2 + 1);
        long long p = std::atoll(line.c_str() + p3 + 1);
        Instance& I = inst[it->second];
        if (idx >= 1 && idx <= I.n) { I.weights[idx - 1] = w; I.values[idx - 1] = p; }
    }
    return inst;
}