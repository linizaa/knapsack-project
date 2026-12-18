# Projet Knapsack – Algorithmes avancés et complexité (USTHB 2026/2027)

Implémentation en **C++17** et étude expérimentale du problème du sac à dos :

- **sac à dos 0/1** : recherche exhaustive (DFS récursif, DFS itératif, BFS itératif)
  et programmation dynamique (top-down avec mémoïsation, bottom-up avec tabulation) ;
- **sac à dos fractionnaire** : trois stratégies gloutonnes (plus grande valeur,
  plus petit poids, meilleur rapport valeur/poids).

## Équipe

| Membre | Nom | Code | Infrastructure / analyse |
|---|---|---|---|
| A | Ait Hamouda Liniza | DFS récursif, DFS itératif | Lecture des CSV, échantillonnage, vérification croisée ; analyse III.1 (DFS) |
| B | Merouane Yasmine | BFS | Banc d'essai (chrono, timeout, mémoire, export CSV) ; analyse III.1 (BFS, mémoire) |
| C | Boudjimi Naila | DP top-down, DP bottom-up | Reconstruction de solution, mémoire ; analyse III.2 |
| D | Feridj Saoussen | 3 gloutons fractionnaires | Graphes ; analyses III.3 et III.4 |

## Structure du dépôt

```
include/common.hpp        types communs (Instance, Result01, ResultFrac, Deadline) + signatures des 8 algorithmes
include/dataset.hpp       lecture d'un échantillon du dataset (A)
include/bench.hpp         chronomètre, pic mémoire, export CSV (B)
include/bfs.hpp           interface étendue du BFS : cause d'arrêt, taille max de la file (B)
include/greedy_verify.hpp vérification des solutions fractionnaires (D)

src/algorithms/           un fichier par algorithme
  dfs_recursive.cpp  dfs_iterative.cpp  bfs.cpp  dp_topdown.cpp  dp_bottomup.cpp  greedy.cpp
src/dataset.cpp           lecture des CSV (A)
src/main.cpp              lance les 8 algorithmes sur un échantillon et affiche un résumé
src/crosscheck.cpp        vérification croisée des 5 algorithmes 0/1 (A)
src/bench_dfs.cpp         mesures DFS récursif / itératif, n = 10 à 30 (A)
src/bench_dfs_all.cpp     mesures DFS sur toutes les tailles du dataset (A)
src/bench_bfs.cpp         mesures BFS (B)
tools/run_dp.cpp          mesures DP top-down / bottom-up (C)
src/bench_greedy.cpp      mesures des 3 gloutons + écart de qualité (D)
src/greedy_verify.cpp     vérification des solutions fractionnaires (D)

tests/test_small.cpp      petits exemples à résultat connu (8 algorithmes)
tests/test_dp.cpp         DP comparée à une force brute sur 2000 instances aléatoires
tests/test_real.cpp       DP top-down = DP bottom-up sur toutes les instances d'une taille

scripts/plot_results.py   graphe du temps moyen à partir d'un CSV de résultats
results/                  résultats des expériences (voir results/README.md)
rapport/                  rapport final du projet (PDF)
data/                     dataset (non versionné, voir data/README.md)
```

## Mise en place

Copier les dossiers `knapsack_nXXXX` du dataset fourni dans `data/` (voir `data/README.md`).

## Compiler

**Avec CMake** (Linux / macOS / Windows) :

```bash
mkdir build && cd build
cmake ..
cmake --build .
```

**Avec g++ directement** (depuis la racine du dépôt ; sous Windows/MinGW, garder `-lpsapi`) :

```bash
LIB="src/dataset.cpp src/algorithms/*.cpp"
g++ -std=c++17 -O2 -Iinclude tests/test_small.cpp $LIB -o test_small
g++ -std=c++17 -O2 -Iinclude src/main.cpp $LIB -lpsapi -o knapsack_main
g++ -std=c++17 -O2 -Iinclude src/crosscheck.cpp $LIB -o crosscheck
g++ -std=c++17 -O2 -Iinclude src/bench_dfs.cpp $LIB -lpsapi -o bench_dfs
g++ -std=c++17 -O2 -Iinclude src/bench_bfs.cpp $LIB -lpsapi -o bench_bfs
g++ -std=c++17 -O2 -Iinclude tools/run_dp.cpp $LIB -lpsapi -Wl,--stack,268435456 -o run_dp
g++ -std=c++17 -O2 -Iinclude src/bench_greedy.cpp src/greedy_verify.cpp $LIB -lpsapi -o bench_greedy
```

Toujours compiler en **-O2 / Release** avant de mesurer des temps.

## Lancer

```bash
./test_small                         # 8 algorithmes sur de petits exemples
./knapsack_main data 10 1 10         # dataRoot, n, instances par famille, timeout (s)
./crosscheck data 20 10 10           # doit afficher "RESULTAT : aucun ecart."
```

Commandes qui ont produit les fichiers de `results/` (toutes lancées sur le même ordinateur) :

```bash
./bench_dfs data 60 3 30 results/A_dfs_bench.csv 1
./bench_dfs_all data 10 3 results/A_dfs_all.csv 1
./bench_bfs data 10 3 2 results/B_bfs.csv 10,20,30
./run_dp data results/C_dp.csv 60 3 3 10 20 30 50 75 100 150 250 400 650 1000 1600 2500 4000 10000
./bench_greedy --data data --prefix results/D_greedy --per-family 3 --reps 10 \
               --sizes 10,20,30,50,75,100,150,250,400,650,1000,1600,2500,4000,10000
```

## Conventions du code

- Indices d'objets renvoyés par les algorithmes : **0-based** (le dataset numérote à partir de 1).
- Chaque algorithme 0/1 renvoie la valeur **et** les indices choisis ; le fractionnaire renvoie (indice, fraction).
- Les algorithmes vérifient régulièrement `Deadline::expired()` et renvoient `timeout = true` si le temps est dépassé.
- Si la mémoire nécessaire dépasse la limite fixée, l'algorithme renvoie `memout = true` sans valeur.
- Un timeout ou un memout est **rapporté** : on n'estime jamais un temps ou une valeur manquants.
