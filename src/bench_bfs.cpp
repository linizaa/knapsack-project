// Membre B : Bench BFS - dataset de la PROF (direct CSV, sans dataset.cpp)
// Version CORRIGEE : detecte l'echec memoire pour n=30
#include <chrono>
#include <fstream>
#include <iostream>
#include <map>
#include <sstream>
#include <string>
#include <vector>
#include "bfs.hpp"
#include "common.hpp"

using namespace std;

// Coupe une ligne "a,b,c" en morceaux
vector<string> split(string s, char c) {
    vector<string> out; string cur;
    stringstream ss(s);
    while (getline(ss, cur, c)) out.push_back(cur);
    return out;
}

// Essaie d'ouvrir le fichier dans plusieurs endroits possibles
ifstream ouvrir(string rel) {
    ifstream f(rel);
    if (f.is_open()) return f;
    ifstream f2("../../" + rel);
    if (f2.is_open()) return f2;
    ifstream f3("../" + rel);
    if (f3.is_open()) return f3;
    return f;
}

int main() {
    ofstream csv("resultats_bfs.csv");
    csv << "n,family,id,valeur,temps_ms,timeout,echec_memoire,peakQueue,nodes\n";

    vector<int> tailles = {10, 20, 30};

    for (int n : tailles) {
        string nstr = (n < 10 ? "000" : (n < 100 ? "00" : "0")) + to_string(n);
        // ex: n=10 -> n0010
        string base = "data/knapsack_n" + nstr + "/";
        string fInst = base + "instances_n" + nstr + ".csv";
        string fItems = base + "items_n" + nstr + ".csv";

        // 1. Lire les instances : id -> (family, capacity)
        map<string, pair<string,long long>> instInfo;
        vector<string> ordreIds;
        {
            ifstream f = ouvrir(fInst);
            if (!f.is_open()) { cout << "IMPOSSIBLE d'ouvrir " << fInst << "\n"; continue; }
            string ligne; getline(f, ligne); // header
            while (getline(f, ligne)) {
                if (ligne.empty()) continue;
                auto p = split(ligne, ',');
                // p = instance_id, family, n, replicate, capacity
                if (p.size() < 5) continue;
                instInfo[p[0]] = {p[1], stoll(p[4])};
                ordreIds.push_back(p[0]);
            }
        }
        // 2. Lire les items : id -> (weights, values)
        map<string, pair<vector<long long>, vector<long long>>> itemsMap;
        {
            ifstream f = ouvrir(fItems);
            if (!f.is_open()) { cout << "IMPOSSIBLE d'ouvrir " << fItems << "\n"; continue; }
            string ligne; getline(f, ligne); // header
            while (getline(f, ligne)) {
                if (ligne.empty()) continue;
                auto p = split(ligne, ',');
                // p = instance_id, ..., weight, value  -> on prend les 2 derniers
                if (p.size() < 3) continue;
                long long w = stoll(p[p.size()-2]);
                long long v = stoll(p[p.size()-1]);
                itemsMap[p[0]].first.push_back(w);
                itemsMap[p[0]].second.push_back(v);
            }
        }

        cout << "n=" << n << " : " << ordreIds.size() << " instances trouvees\n";

        // 3. On ne prend que 2 instances par famille (pour aller vite)
        map<string,int> dejaPris;
        int traitees = 0;
        for (string id : ordreIds) {
            string fam = instInfo[id].first;
            if (dejaPris[fam] >= 2) continue;
            dejaPris[fam]++;

            long long W = instInfo[id].second;
            auto &w = itemsMap[id].first;
            auto &v = itemsMap[id].second;
            if (w.size() != (size_t)n) continue;

            auto debut = chrono::steady_clock::now();
            BfsResult b = bfsSolveEx(w, v, W, 5.0);
            auto fin = chrono::steady_clock::now();
            double ms = chrono::duration<double, milli>(fin - debut).count();
            bool timeout = (b.status == BfsStatus::TIMEOUT);

            // ===== CORRECTION MEMBRE B : n=30 =====
            // Si peak = 8 000 000, la file a explose, ce n'est PAS un succes
            // meme si timeout = 0
            bool echecMemoire = (b.peakQueueStates >= 8000000);

            long long valeurAffichee = b.res.value;
            if (echecMemoire) {
                valeurAffichee = -1; // -1 = pas de solution trouvee, echec
            }
            // =======================================

            csv << n << "," << fam << "," << id << ","
                << valeurAffichee << "," << ms << "," << timeout << ","
                << echecMemoire << ","
                << b.peakQueueStates << "," << b.res.nodes << "\n";

            cout << "  " << fam << " " << id << " val=" << valeurAffichee
                 << " temps=" << ms << "ms timeout=" << timeout
                 << " echecMemoire=" << echecMemoire
                 << " peak=" << b.peakQueueStates << "\n";
            traitees++;
            if (traitees >= 10) break;
        }
    }
    cout << "Fini ! Ouvre resultats_bfs.csv\n";
    return 0;
}
