# Projet Knapsack – Algorithmes avancés et complexité (USTHB 2026/2027)

Implémentation en **C++** et analyse expérimentale du problème du sac à dos
(0/1 : exhaustif + programmation dynamique ; fractionnaire : gloutons).

## Équipe et responsabilités

| Membre | Nom | Code | Infrastructure / analyse |
|---|---|---|---|
| A | Ait Hamouda Liniza | DFS récursif, DFS itératif | Lecture des CSV, échantillonnage, vérification croisée ; analyse III.1 (DFS) |
| B | Merouane Yasmine | BFS | Banc d'essai (chrono, timeout, mémoire, export CSV) ; analyse III.1 (BFS, mémoire) |
| C | Boudjimi naila | DP top-down, DP bottom-up | Reconstruction de solution, mémoire ; analyse III.2 |
| D | feridj saoussen | 3 gloutons fractionnaires | Les 4 graphes ; analyses III.3 et III.4 |

Revue croisée du code : A relit C, C relit B, B relit D, D relit A.

## Structure du dépôt

```
include/common.hpp      types + signatures communes (NE PAS modifier sans accord du groupe)
include/dataset.hpp     lecture des CSV (A)
include/bench.hpp       chrono, mémoire, export CSV (B)
src/algorithms/         un fichier par algorithme (voir en-tête de chaque fichier)
src/dataset.cpp         lecture des CSV (A)
src/main.cpp            lance tous les algorithmes sur un échantillon
tests/test_small.cpp    exemples à résultat connu
scripts/                graphes Python (D)
results/                CSV de résultats des expériences
report/                 une partie du rapport par membre
data/                   dataset (NON versionné, voir data/README.md)
```

## Mise en place

1. Cloner le dépôt (voir `GUIDE_GITHUB.md`).
2. Copier les dossiers `knapsack_nXXXX` du zip fourni dans `data/` (voir `data/README.md`).

## Compiler et lancer

**Avec CMake** (Linux / macOS / Windows) :

```bash
mkdir build && cd build
cmake ..
cmake --build .
./test_small                       # tests sur petits exemples
./knapsack_main ../data 10 1 10    # dataRoot, n, instances/famille, timeout(s)
```

**Sans CMake** (g++ directement, depuis la racine du dépôt) :

```bash
g++ -std=c++17 -O2 -Iinclude src/main.cpp src/dataset.cpp src/algorithms/*.cpp -o knapsack_main
g++ -std=c++17 -O2 -Iinclude tests/test_small.cpp src/algorithms/*.cpp -o test_small
./test_small
./knapsack_main data 10 1 10
```

Sous Windows (MinGW), ajouter `-lpsapi` pour la mesure de mémoire.
Compilez toujours avec **-O2 / Release** avant de mesurer des temps.

Au départ, tous les algorithmes affichent `[A FAIRE]` : c'est normal. Au fur et à mesure
que chacun écrit sa fonction, la ligne correspondante devient `OK` dans `./test_small`.

## Conventions du code

- Indices d'objets renvoyés par les algorithmes : **0-based** (le dataset numérote à partir de 1).
- Chaque algorithme 0/1 renvoie la valeur **et** les indices choisis ; le fractionnaire renvoie (indice, fraction).
- Les algorithmes exponentiels vérifient `Deadline::expired()` régulièrement et renvoient `timeout = true`.
- Un timeout se **rapporte**, on n'estime jamais un temps manquant.
- Chaque algorithme reste dans son propre fichier pour éviter les conflits Git.

## Workflow Git

Voir `GUIDE_GITHUB.md`. En résumé : une branche par fonctionnalité, Pull Request vers `main`,
relue par le membre désigné, jamais de push direct sur `main`.
