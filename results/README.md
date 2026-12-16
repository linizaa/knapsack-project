# results/

Résultats des expériences. Toutes les mesures ont été faites sur le même ordinateur,
avec des programmes compilés en -O2. Une case vide dans une colonne de temps ou de valeur
signifie que l'exécution a été arrêtée (timeout ou mémoire) : aucun temps n'est inventé.

| Fichier | Programme | Contenu |
|---|---|---|
| `A_dfs_bench.csv` | `bench_dfs` | DFS récursif et itératif, n = 10, 20, 30 (+ instances dérivées n = 22..28, colonne `derived = 1`) |
| `A_dfs_all.csv` | `bench_dfs_all` | DFS sur toutes les tailles, jusqu'au premier timeout de chaque famille |
| `A_dfs_n50.csv` | `bench_dfs` | DFS à n = 50 (timeouts) |
| `B_bfs.csv` | `bench_bfs` | BFS, n = 10, 20, 30 ; `status` = ok / timeout / memout, taille max de la file |
| `C_dp.csv` | `run_dp` | DP top-down et bottom-up, n = 10 à 10 000 ; `statut` = ok / timeout / memout |
| `D_greedy.csv` | `bench_greedy` | 3 gloutons, n = 10 à 10 000 ; `ecart_pct` = perte de valeur par rapport au glouton ratio |
| `D_greedy_items.csv` | `bench_greedy` | objets choisis et fraction prise (n <= 20) |

Unités : `time_ms` en millisecondes, `temps_s` en secondes, `mem_kb` en Ko, `mem_bfs_mo` et
`mem_theorique_Mo` en Mo.
