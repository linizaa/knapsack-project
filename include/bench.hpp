// =====================================================================
//  bench.hpp : outils de mesure communs (Membre B)
//  - chronomètre, pic de mémoire du processus, écriture des résultats en CSV
// =====================================================================
#pragma once
#include <chrono>
#include <fstream>
#include <iomanip>
#include <string>

#ifdef _WIN32
  #include <windows.h>
  #include <psapi.h>
#else
  #include <sys/resource.h>
#endif

// Temps d'exécution d'un appel, en millisecondes.
template <class F>
double timeMs(F&& f) {
    auto t0 = std::chrono::steady_clock::now();
    f();
    return std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
}

// Pic de mémoire du PROCESSUS, en Ko.
// Ce pic ne redescend jamais : il mesure tout le programme (dataset chargé compris).
// C'est pourquoi chaque banc (bench_dfs, bench_bfs, bench_greedy, ...) est un programme
// séparé, et on complète par une estimation de la mémoire propre à l'algorithme
// (par ex. pour le BFS : nombre maximal d'états dans la file * taille d'un état).
inline size_t peakMemoryKB() {
#ifdef _WIN32
    PROCESS_MEMORY_COUNTERS pmc;
    if (GetProcessMemoryInfo(GetCurrentProcess(), &pmc, sizeof(pmc)))
        return pmc.PeakWorkingSetSize / 1024;
    return 0;
#elif defined(__APPLE__)
    rusage r; getrusage(RUSAGE_SELF, &r); return r.ru_maxrss / 1024;  // macOS : octets
#else
    rusage r; getrusage(RUSAGE_SELF, &r); return r.ru_maxrss;          // Linux : Ko
#endif
}

// Une ligne de résultat (une exécution d'un algorithme sur une instance).
struct BenchRow {
    std::string algo, instanceId, family;
    int n = 0;
    long long capacity = 0;
    double timeMs = 0.0;
    double value = 0.0;
    bool timeout = false;
    size_t memKB = 0;
};

// Ajoute une ligne au fichier CSV (écrit l'en-tête si le fichier est vide/nouveau).
inline void appendRow(const std::string& path, const BenchRow& r) {
    bool isNew = false;
    { std::ifstream f(path); isNew = !f.good() || f.peek() == std::ifstream::traits_type::eof(); }
    std::ofstream out(path, std::ios::app);
    out << std::fixed << std::setprecision(4);   // pas de notation 3.60986e+06 pour les grandes valeurs
    if (isNew) out << "algo,n,instance_id,family,capacity,time_ms,value,timeout,mem_kb\n";
    out << r.algo << ',' << r.n << ',' << r.instanceId << ',' << r.family << ',' << r.capacity
        << ',' << r.timeMs << ',' << r.value << ',' << (r.timeout ? 1 : 0) << ',' << r.memKB << '\n';
}
