// =====================================================================
//  bfs.hpp : interface ÉTENDUE du BFS (Membre B).
//  bfsSolve() (dans common.hpp) reste l'interface commune du groupe.
//  bfsSolveEx() donne en plus la CAUSE précise de l'arrêt et des
//  statistiques mémoire, sans toucher à common.hpp.
// =====================================================================
#pragma once
#include <cstddef>
#include "common.hpp"

enum class BfsStatus {
    OK,            // exploration terminée : value / items sont optimaux
    TIMEOUT,       // temps limite dépassé
    MEMORY_LIMIT   // limite d'états atteinte, ou std::bad_alloc
};

struct BfsResult {
    Result01 res;                    // value/items valides seulement si status == OK
    BfsStatus status = BfsStatus::OK;
    std::size_t peakQueueStates = 0; // plus grand nombre d'états simultanément dans la file
    std::size_t poolNodes = 0;       // noeuds de reconstruction créés (mode n > 64 seulement)
};

// Limite d'états par défaut : 8 millions (environ 256 Mo, un état = 32 octets).
// C'est un choix de sécurité pour la machine, PAS une limite de l'algorithme.
constexpr std::size_t BFS_DEFAULT_MAX_STATES = 8000000;

// maxStates : nombre maximal d'états en mémoire (file + noeuds de reconstruction).
BfsResult bfsSolveEx(const std::vector<long long>& w, const std::vector<long long>& v,
                     long long W, double timeoutSec,
                     std::size_t maxStates = BFS_DEFAULT_MAX_STATES);
