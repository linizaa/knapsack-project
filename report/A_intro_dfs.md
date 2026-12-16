# Membre A : Introduction + DFS

# Responsabilités du membre A

| Élément | Contenu |
|---|---|
| Algorithmes | DFS récursif, DFS itératif (pile explicite) |
| Infrastructure | Lecture des fichiers CSV du benchmark et échantillonnage (`loadSample`) |
| Validation | Vérification croisée des algorithmes 0/1 (`crosscheck`) |
| Mesures | Bancs de mesure `bench_dfs` (n = 10 à 50, instances dérivées) et `bench_dfs_all` (15 tailles) |
| Rapport | Introduction, définition, section DFS, discussion III.1 (partie DFS) |

Cette partie est rédigée pour être intégrée au rapport commun du groupe. Les graphes sont produits par le membre D ;
leur emplacement est indiqué dans le texte.

# Résumé

Cette partie présente la conception, l'implémentation en C++17 et l'évaluation expérimentale de deux algorithmes de recherche
exhaustive pour le sac à dos 0/1 : un DFS récursif et un DFS itératif utilisant une pile explicite. Les deux algorithmes ont la
même complexité théorique, O(2ⁿ) en temps et O(n) en espace, et renvoient la valeur optimale ainsi que les indices des objets choisis.
Ils ont été évalués sur un échantillon du benchmark fourni (une instance par famille), sur les 15 tailles du dataset.
Les mesures montrent que les deux DFS renvoient toujours la même valeur et explorent le même nombre de nœuds,
et que le DFS itératif est environ 6 à 7 fois plus lent que le DFS récursif (rapport médian 6,3), alors que leur complexité est identique. Avec un délai de 10 s, l'exhaustif résout les familles difficiles jusqu'à n = 30 (récursif) et n = 20 (itératif) ;
seules les familles où la capacité élague presque tout l'arbre vont au-delà.

# 1. Introduction

Le problème du sac à dos consiste à choisir des objets, chacun ayant un poids et une valeur, pour maximiser la valeur totale
sans dépasser la capacité W du sac. Dans la variante 0/1, chaque objet est pris entièrement ou pas du tout ; ce problème est NP-difficile.

La recherche exhaustive est l'approche la plus directe : elle examine toutes les combinaisons possibles et garantit la solution
optimale. Son coût exponentiel la limite à de petites instances, mais elle sert de référence pour valider les autres méthodes
(programmation dynamique, gloutons). Cette partie répond aux points suivants du sujet :

- implémenter un DFS récursif et un DFS itératif qui renvoient la valeur optimale et les objets choisis ;
- les exécuter sur le benchmark, mesurer les temps, comparer les solutions et identifier les plus grandes instances résolues ;
- répondre aux questions de la section III.1 concernant les DFS.

Règle suivie dans toute cette partie : nous distinguons les **faits mesurés** (issus de nos fichiers de résultats) des
**hypothèses** (explications non vérifiées), et les **timeouts sont rapportés, jamais estimés**.

# 2. Définition formelle du sac à dos 0/1

**Instance.** n objets numérotés de 0 à n − 1 ; l'objet i a un poids wᵢ ∈ ℕ* et une valeur vᵢ ∈ ℕ* ; une capacité W ∈ ℕ*.

**Question.** Trouver x = (x₀, …, xₙ₋₁) ∈ {0, 1}ⁿ tel que Σ wᵢ·xᵢ ≤ W, qui maximise Σ vᵢ·xᵢ.

**Arbre de décision.** La recherche exhaustive se représente par un arbre binaire : à la profondeur i, on décide pour l'objet i
(le prendre ou non). Une feuille correspond à une affectation complète de x. L'arbre complet contient 2ⁿ feuilles et 2ⁿ⁺¹ − 1 nœuds.

# 3. Conception des algorithmes et complexité théorique

## 3.1 DFS récursif

**Principe.** L'arbre de décision est parcouru en profondeur d'abord. Pour chaque objet i, l'algorithme essaie d'abord de le prendre,
uniquement si le poids total reste inférieur ou égal à W, puis de ne pas le prendre. À une feuille, la valeur obtenue est comparée à la
meilleure valeur connue. Le test de capacité constitue un élagage : les branches irréalisables ne sont pas explorées.

**Pseudocode.**

```
DFS(i, poids, valeur):
    si i = n:                                  // feuille
        si valeur > meilleure_valeur:
            meilleure_valeur <- valeur
            meilleure_solution <- courant      // copie des indices pris
        retourner
    si poids + w[i] <= W:                      // choix 1 : prendre l'objet i
        ajouter i à courant
        DFS(i+1, poids + w[i], valeur + v[i])
        retirer i de courant                   // retour en arrière
    DFS(i+1, poids, valeur)                    // choix 2 : ne pas le prendre

Appel initial : DFS(0, 0, 0)
```

**Complexité.**

- Temps : **O(2ⁿ)** dans le pire cas, car l'arbre contient au plus 2ⁿ⁺¹ − 1 nœuds, chacun traité en temps constant.
  La copie de la solution coûte O(n) mais n'a lieu qu'à chaque amélioration de la meilleure valeur.
- Espace : **O(n)** : la profondeur de récursion est n + 1, et les listes `courant` et `meilleure_solution` contiennent au plus n indices.
- L'élagage ne change pas le pire cas : lorsque la capacité est grande (famille `large_capacity`), presque aucune branche n'est coupée.

## 3.2 DFS itératif

**Principe.** Le parcours est identique, mais la récursion est remplacée par une pile explicite (`std::vector`). Chaque cadre de pile
représente un appel de la version récursive et contient (i, poids, valeur, stage), où `stage` indique l'étape atteinte :
0 = essayer « prendre », 1 = essayer « ne pas prendre », 2 = les deux choix sont terminés. Ce champ remplace l'adresse de retour
que la pile d'appels mémorise automatiquement dans la version récursive.

**Pseudocode.**

```
pile <- [(0, 0, 0, stage=0)]
tant que pile non vide:
    (i, poids, valeur, stage) <- sommet de pile
    si i = n:                                  // feuille
        mettre à jour meilleure_valeur / meilleure_solution
        dépiler ; continuer
    si stage = 0:
        stage <- 1
        si poids + w[i] <= W:                  // empiler le choix « prendre »
            ajouter i à courant
            empiler (i+1, poids + w[i], valeur + v[i], 0)
    sinon si stage = 1:
        stage <- 2
        si poids + w[i] <= W: retirer i de courant
        empiler (i+1, poids, valeur, 0)        // choix « ne pas prendre »
    sinon:
        dépiler                                // les deux choix sont explorés
```

**Complexité.** Temps **O(2ⁿ)** : même arbre, chaque cadre étant traité trois fois (une fois par stage).
Espace **O(n)** : la pile contient au plus n + 1 cadres de taille constante.

## 3.3 Comparaison théorique

| Critère | DFS récursif | DFS itératif |
|---|---|---|
| Temps (pire cas) | O(2ⁿ) | O(2ⁿ) |
| Espace | O(n) (pile d'appels) | O(n) (vecteur sur le tas) |
| Ordre de parcours | prendre, puis ne pas prendre | identique |
| Limite de profondeur | taille de la pile d'appels du système | aucune limite système |
| Coût par nœud | un appel de fonction | trois passages par cadre |

# 4. Détails d'implémentation

## 4.1 Interface commune

Les deux fonctions respectent la signature commune du groupe :
`Result01 dfsRecursive(w, v, W, timeoutSec)` et `Result01 dfsIterative(w, v, W, timeoutSec)`.
`Result01` contient la valeur optimale, les indices des objets choisis (numérotés à partir de 0), un indicateur de timeout
et le nombre de nœuds explorés.

## 4.2 DFS récursif

Une structure `DfsState` regroupe les données partagées par tous les appels : références vers les poids et les valeurs (sans copie),
capacité, délai, meilleure solution, chemin courant, compteur de nœuds et indicateur de dépassement. La fonction récursive
`explore(s, i, poids, valeur)` correspond à un nœud de l'arbre. Le chemin courant est un vecteur modifié par *backtracking* :
`push_back(i)` avant l'appel « prendre », `pop_back()` au retour. Les fonctions internes sont placées dans un espace de noms anonyme
pour éviter tout conflit de nom avec les fichiers des autres membres.

## 4.3 DFS itératif

La pile est un `std::vector<Frame>` dont la capacité est réservée dès le départ (`reserve(n + 2)`), la profondeur ne dépassant
jamais n + 1. Le compteur de nœuds est incrémenté à chaque cadre empilé, de façon à compter exactement comme la version récursive.
La référence vers le cadre du sommet n'est plus utilisée après un `push_back`, car une insertion dans un vecteur peut invalider les références.

## 4.4 Gestion du délai (timeout)

Chaque algorithme reçoit un délai `timeoutSec`. L'horloge (`std::chrono::steady_clock`) n'est consultée qu'une fois tous les
4096 nœuds, grâce au test `(++nodes & 4095) == 0` : lire l'horloge à chaque nœud coûterait plus cher que le traitement du nœud.
En cas de dépassement, l'algorithme s'arrête et renvoie `timeout = true`. Aucun temps n'est alors enregistré, et la valeur partielle
n'est pas présentée comme un résultat.

## 4.5 Pile d'appels pour les grandes tailles

La récursion atteint la profondeur n + 1, soit 10 001 appels pour n = 10 000, ce qui peut dépasser la pile par défaut de Windows.
Le programme de mesure est donc compilé avec l'option `-Wl,--stack,67108864` (pile de 64 Mo). Le DFS itératif n'a pas besoin
de cette option, car sa pile est allouée sur le tas.

## 4.6 Lecture du benchmark (`loadSample`)

La fonction `loadSample(dataRoot, n, perFamily)` charge un échantillon d'instances d'une taille donnée :

1. lecture de `instances_nXXXX.csv` et sélection des réplicats 1 à `perFamily` de chaque famille ;
2. lecture de `items_nXXXX.csv` **en flux**, ligne par ligne, en ne conservant que les objets des instances sélectionnées
   (ce fichier atteint 226 Mo pour n = 10 000) ;
3. une table de hachage associe l'identifiant d'instance à sa position, et le dernier identifiant lu est mis en cache, les lignes
   d'une même instance étant consécutives ;
4. conversion de la numérotation du fichier (à partir de 1) en indices C++ (à partir de 0).

Cette fonction est utilisée par l'ensemble du groupe pour charger les instances.

## 4.7 Vérification croisée (`crosscheck`)

Le programme `crosscheck` exécute tous les algorithmes 0/1 disponibles (DFS récursif, DFS itératif, BFS, DP top-down, DP bottom-up)
sur un échantillon d'instances et vérifie :

- la **validité** de chaque solution : poids total ≤ W et somme des valeurs des objets choisis égale à la valeur annoncée ;
- l'**égalité des valeurs** renvoyées par tous les algorithmes exacts.

Les algorithmes non encore intégrés et les exécutions en timeout sont ignorés et comptés. À la date de rédaction, la vérification
porte sur les deux DFS : aucun écart sur 50 instances (n = 10) et 30 instances (n = 20).
`[À COMPLÉTER après fusion du BFS et des DP : nombre d'instances vérifiées et résultat.]`

# 5. Montage expérimental

## 5.1 Jeu de données

Le benchmark contient 15 tailles (n = 10, 20, 30, 50, 75, 100, 150, 250, 400, 650, 1000, 1600, 2500, 4000, 10000),
10 familles d'instances et 100 réplicats par famille, soit 1000 instances par taille.

## 5.2 Échantillonnage

Une recherche exhaustive ne peut pas traiter 15 000 instances : une seule instance difficile à n = 50 dépasse déjà 10 s.
Deux campagnes ont été réalisées :

- **Campagne 1 (`bench_dfs`)** : une instance par famille pour n = 10, 20 et 30, avec un délai de 60 s, et pour n = 50 avec un délai de 10 s.
  S'y ajoutent des **instances dérivées** n = 22, 24, 26 et 28 : on conserve les k premiers objets d'une instance n = 30 et on réduit
  la capacité dans la même proportion. Ces instances ne font pas partie du dataset ; elles permettent d'observer l'effet de n
  sur une même instance de base, le dataset passant directement de 30 à 50.
- **Campagne 2 (`bench_dfs_all`)** : une instance par famille (réplicat 1), pour **les 15 tailles**, avec un délai de 10 s.
  **Règle d'arrêt par famille** : lorsqu'un DFS dépasse le délai sur une famille à la taille n, il n'est plus lancé sur cette famille
  pour les tailles supérieures, l'arbre de décision ne faisant que croître. Ces cas sont notés « non lancé » et ne reçoivent
  ni temps ni valeur.

## 5.3 Environnement de test

| Élément | Valeur |
|---|---|
| Processeur | 11th Gen Intel Core i5-1135G7 |
| Mémoire vive | 8 Go |
| Système | Windows |
| Compilateur | g++ (MinGW), options `-std=c++17 -O2` |

## 5.4 Métriques

- **Temps d'exécution** : moyenne de 3 exécutions (2 si une exécution dépasse 2 s), avec écart-type. Pour les exécutions de moins de 5 ms,
  l'appel est répété plusieurs fois dans une même mesure puis divisé, l'horloge étant trop imprécise à cette échelle.
- **Nombre de nœuds explorés** et **part de l'arbre explorée** (nœuds / (2ⁿ⁺¹ − 1)).
- **Valeur obtenue** et **validité** de la solution.
- **Timeouts** : rapportés explicitement (`timeout = 1`, temps vide).

Fichiers de résultats : `results/A_dfs_bench.csv`, `results/A_dfs_n50.csv`, `results/A_dfs_all.csv` et `results/A_dfs_all_console.txt`.

# 6. Résultats expérimentaux et analyse (III.1, partie DFS)

## 6.1 Résultats de la campagne 1 (n ≤ 30)

**Tableau A.1 : n = 30 (instance native), toutes les familles — campagne 1 (délai 60 s).**

| Famille | Récursif (ms) | Itératif (ms) | Itér. / réc. | Nœuds explorés (récursif) | Part de l'arbre |
|--------------------------|----------|------------|------|--------------|----------|
| uncorrelated | 14 814 | TIMEOUT | — | 1 665 156 950 | 77,5 % |
| weakly_correlated | 13 863 | TIMEOUT | — | 1 682 773 002 | 78,4 % |
| strongly_correlated | 8 557 | 52 899 | 6,2 | 1 100 245 988 | 51,2 % |
| subset_sum | 5 725 | 44 586 | 7,8 | 902 294 687 | 42,0 % |
| inverse_strongly_correlated | 4 121 | 25 064 | 6,1 | 510 445 292 | 23,8 % |
| almost_equal_weights | 14 522 | TIMEOUT | — | 1 845 717 618 | 85,9 % |
| multiple_optima | 8 434 | 51 743 | 6,1 | 1 073 741 823 | 50,0 % |
| greedy_trap | 0,0026 | 0,0337 | 13,2 | 524 | 2,4·10⁻⁵ % |
| small_capacity | 0,129 | 1,142 | 8,8 | 21 591 | 1,0·10⁻³ % |
| large_capacity | 17 710 | TIMEOUT | — | 2 147 425 173 | 99,997 % |

Le DFS itératif a dépassé le délai de 60 s sur 4 familles à n = 30. Pour ces lignes, aucun temps n'est donné.

**Tableau A.2 : temps moyen en ms (récursif / itératif) selon n, pour 4 familles — campagne 1.**
Les tailles 10 et 20 sont des instances natives différentes ; les tailles 22 à 30 proviennent de la même instance de base.

| n | large_capacity | uncorrelated | small_capacity | greedy_trap |
|---|---|---|---|---|
| 10 | 0,0060 / 0,0367 | 0,0033 / 0,0174 | 0,0003 / 0,0013 | 0,0004 / 0,0016 |
| 20 | 5,79 / 36,9 | 1,83 / 14,3 | 0,0031 / 0,0184 | 0,0007 / 0,0055 |
| 22 | 23,9 / 138,4 | 21,4 / 114,3 | 0,0053 / 0,0456 | 0,0008 / 0,0035 |
| 24 | 147,1 / 1 765 | 69,9 / 439,9 | 0,0271 / 0,2194 | 0,0006 / 0,0096 |
| 26 | 1 122 / 6 523 | 558,4 / 2 677 | 0,0455 / 0,4335 | 0,0020 / 0,0162 |
| 28 | 4 540 / 26 888 | 3 260 / 18 973 | 0,0680 / 0,5952 | 0,0026 / 0,0224 |
| 30 | 17 710 / TIMEOUT | 14 814 / TIMEOUT | 0,1291 / 1,1415 | 0,0026 / 0,0337 |

**[Figure A.1 : temps d'exécution du DFS récursif et du DFS itératif en fonction de n (échelle logarithmique) — graphe fourni par le membre D à partir de `results/A_dfs_bench.csv`.]**

## 6.2 Q1. Les algorithmes exhaustifs renvoient-ils toujours la même valeur optimale ?

**Oui pour les deux DFS.**

- *Argument théorique* : les deux algorithmes explorent le même arbre de décision, dans le même ordre (« prendre » avant
  « ne pas prendre »), avec le même élagage, et ne remplacent la meilleure solution que si la valeur est strictement supérieure.
  Ils renvoient donc la même valeur et la même solution.
- *Constat expérimental* : sur les 66 instances de la campagne 1 et les 32 instances de la campagne 2 où les deux
  algorithmes ont terminé, la valeur et le nombre de nœuds explorés sont **identiques**. La vérification croisée ne signale aucun écart.
- La comparaison avec le BFS sera faite par `crosscheck` après intégration du BFS (membre B).

## 6.3 Q2. Les complexités théoriques diffèrent-elles ? Pourquoi les temps empiriques diffèrent-ils ?

Les complexités théoriques sont **identiques** : O(2ⁿ) en temps et O(n) en espace. Pourtant, le DFS itératif est plus lent dans
toutes les mesures : sur les 66 instances de la campagne 1 où les deux ont terminé, le rapport des temps itératif / récursif vaut
**6,7 en moyenne** (médiane 6,3 ; minimum 3,5 ; maximum 15,1). Dans la campagne 2, sur les 8 familles difficiles à n = 20, il est compris entre 5,2 et 7,4.

Les deux versions explorent **exactement le même nombre de nœuds** : la différence de temps vient donc du **coût de traitement
d'un nœud**, c'est-à-dire d'une constante, et non de la complexité. Dans la campagne 2, à n = 20 et n = 30, le DFS récursif traite
un nœud en 2,2 à 4,8 ns, et le DFS itératif en 15 à 25 ns à n = 20.

Le coût par nœud n'est cependant pas parfaitement constant : dans la campagne 1, il varie de 2,5 à 8,9 ns (récursif) et de 16,5 à
52,6 ns (itératif) selon l'instance. Comme les mêmes instances ont été plus rapides dans la campagne 2 (section 6.7), nous attribuons
cette variation aux conditions d'exécution de la machine (hypothèse non vérifiée). Le rapport itératif / récursif, mesuré à chaque fois
sur la même instance juste l'une après l'autre, reste en revanche autour de 6 à 7.

Deux hypothèses, **non vérifiées**, peuvent expliquer cette constante :

1. la version itérative traite chaque cadre trois fois (une fois par stage), avec des lectures et écritures répétées dans le vecteur ;
2. le compilateur optimise mieux la version récursive (variables conservées dans les registres, dernier appel transformé en boucle)
   qu'une pile gérée manuellement. Un test possible consiste à recompiler en `-O0` et à observer si le rapport change.

Les rapports les plus élevés (8 à 15) concernent surtout des exécutions de quelques microsecondes (`greedy_trap`, `small_capacity`), où les coûts fixes pèsent davantage, avec une exception non expliquée (`large_capacity` à n = 24 : 12,0). L'intérêt de la version itérative est d'échapper à la limite de la pile d'appels :
pour n = 10 000, seul le DFS récursif a nécessité une pile agrandie (section 4.5).

## 6.4 Q3. Différences entre DFS et BFS en termes de mémoire

Le DFS ne conserve qu'un seul chemin de la racine au nœud courant : sa mémoire est en **O(n)**. Le BFS explore l'arbre niveau par niveau
et doit conserver tous les états d'un niveau, jusqu'à 2ⁿ dans le pire cas : sa mémoire est en **O(2ⁿ)**. Le BFS atteint donc une limite
mémoire là où le DFS reste utilisable. Les mesures de mémoire sont réalisées par le membre B.

## 6.5 Q4. Effet du nombre d'objets sur le temps d'exécution

Au pire cas, chaque objet supplémentaire double le nombre de nœuds. Le nombre de nœuds ne dépend pas de la machine : c'est
la mesure la plus fiable de l'effet de n. Sur la série dérivée (même instance de base), le passage de n = 22 à n = 30 ajoute 8 objets,
soit un facteur théorique 2⁸ = 256 :

| Famille | Facteur sur les nœuds (22 → 30) |
|------------------------------|-----------------|
| large_capacity | 256 |
| multiple_optima | 256 |
| strongly_correlated | 255 |
| weakly_correlated | 263 |
| uncorrelated | 271 |
| almost_equal_weights | 276 |
| subset_sum | 236 |
| inverse_strongly_correlated | 193 |
| small_capacity | 9 |
| greedy_trap | 3 |

Pour `large_capacity`, où la capacité ne coupe presque rien, le nombre de nœuds est multiplié par exactement 4 à chaque ajout de
deux objets, ce qui confirme la croissance en O(2ⁿ). Les familles difficiles suivent ce facteur 256 ; `small_capacity` et `greedy_trap`,
fortement élaguées, croissent beaucoup moins.

Dans la campagne 1, les temps ont augmenté plus vite que les nœuds (facteur de 570 à 790 sur le temps du récursif pour un facteur
256 sur les nœuds), ce qui correspond à la hausse du coût par nœud décrite en 6.3. Nous n'utilisons donc pas ces facteurs de temps
pour conclure ; une campagne finale dans des conditions stables est prévue (section 6.7).

La **famille de l'instance** influence autant que n, parce que la capacité élague plus ou moins l'arbre. À n = 30 (tableau A.1),
la part de l'arbre explorée va de 100 % (`large_capacity`, 2,1 milliards de nœuds) à 2,4·10⁻⁵ % (`greedy_trap`, 524 nœuds).
Observation non étudiée : pour `multiple_optima`, la part explorée est exactement 50 % (2³⁰ − 1 nœuds à n = 30).

**[Figure A.2 : nombre de nœuds explorés par le DFS récursif à n = 30 selon la famille (échelle logarithmique) — graphe fourni par le membre D.]**

## 6.6 Q5. À partir de quelle taille l'exhaustif devient-il impraticable ?

**Tableau A.3 : plus grande taille résolue sans timeout (délai 10 s), par famille — campagne 2.**

| Famille | DFS récursif | DFS itératif |
|------------------------------|-----------------|-----------------|
| uncorrelated | 30 | 20 |
| weakly_correlated | 30 | 20 |
| strongly_correlated | 30 | 20 |
| subset_sum | 30 | 20 |
| inverse_strongly_correlated | 30 | 20 |
| almost_equal_weights | 30 | 20 |
| multiple_optima | 30 | 20 |
| large_capacity | 30 | 20 |
| small_capacity | 50 | 30 |
| greedy_trap | 10 000 | 10 000 |

**Tableau A.4 : n = 50, délai 10 s, nombre de nœuds explorés (en milliards) — campagne 1.**

| Famille | DFS récursif | DFS itératif |
|------------------------------|-----------------|-----------------|
| uncorrelated | TIMEOUT (4,30) | TIMEOUT (0,60) |
| weakly_correlated | TIMEOUT (4,52) | TIMEOUT (0,63) |
| strongly_correlated | TIMEOUT (4,80) | TIMEOUT (0,63) |
| subset_sum | TIMEOUT (4,75) | TIMEOUT (0,64) |
| inverse_strongly_correlated | TIMEOUT (5,30) | TIMEOUT (0,61) |
| almost_equal_weights | TIMEOUT (4,74) | TIMEOUT (0,63) |
| multiple_optima | TIMEOUT (4,79) | TIMEOUT (0,65) |
| greedy_trap | 0,002 ms (1 374 nœuds) | 0,024 ms (1 374 nœuds) |
| small_capacity | 2 961 ms (1,58 milliard de nœuds) | TIMEOUT (0,63) |
| large_capacity | TIMEOUT (4,22) | TIMEOUT (0,66) |

**Analyse.**

- Avec un délai de 10 s, l'exhaustif résout les 8 familles difficiles jusqu'à **n = 30 avec le DFS récursif** et **n = 20 avec le DFS itératif**.
  L'itératif s'arrête une taille plus tôt à cause de sa constante environ 6 à 7 fois plus grande : à n = 30, le récursif met de 1,9 à 8,1 s
  sur ces familles (campagne 2), l'itératif dépasse donc 10 s.
- En 10 s à n = 50, le récursif explore 4,2 à 5,3 milliards de nœuds et l'itératif 0,60 à 0,66 milliard, soit environ 7 fois moins.
  L'arbre complet de n = 50 contient 2⁵¹ − 1 ≈ 2,25·10¹⁵ nœuds ; 4,2 milliards en représentent moins de 0,0002 %.
- Le dataset ne contient pas de taille entre 30 et 50 : la limite du DFS récursif pour les familles difficiles se situe entre ces deux valeurs,
  sans qu'on puisse la préciser davantage. Aucun temps n'est estimé pour les instances en timeout ou non lancées.

**Le cas `greedy_trap`.** Cette famille est résolue jusqu'à n = 10 000 par les deux DFS.

**Tableau A.5 : `greedy_trap`, nombre de nœuds et temps moyen — campagne 2.**

| n | Nœuds explorés | Récursif (ms) | Itératif (ms) |
|---|---|---|---|
| 100 | 5 249 | 0,0121 | 0,1042 |
| 1 000 | 502 499 | 0,5725 | 14,28 |
| 4 000 | 8 009 999 | 14,19 | 218,2 |
| 10 000 | 50 024 999 | 65,06 | 1 270 |

- *Fait mesuré* : pour toutes les tailles, le nombre de nœuds vaut exactement (n² + 5n − 2) / 2, soit environ n²/2.
  La croissance est **quadratique**, et non exponentielle.
- *Explication, vérifiée sur les instances n = 10 et n = 1000* : chaque objet pèse au moins environ W/2 (par exemple W = 998 et poids
  minimal 499 pour n = 1000). Le sac ne peut donc jamais contenir plus de deux objets, et l'élagage coupe toutes les branches qui en
  prendraient un troisième.
- Ce résultat ne signifie pas que l'algorithme devient efficace : c'est l'**instance** qui est facile. Il illustre l'importance de l'élagage.
- *Observation non expliquée* : sur cette famille, le rapport itératif / récursif varie de 8,6 à 26 selon n.

**[Figure A.3 : nombre de nœuds explorés en fonction de n pour `greedy_trap` et `large_capacity` (échelles logarithmiques) — graphe fourni par le membre D.]**

## 6.7 Remarque sur les conditions de mesure

Pour les mêmes instances à n = 30, le DFS récursif a été **2,0 à 2,8 fois plus lent** dans la campagne 1 que dans la campagne 2
(`large_capacity` : 17 710 ms contre 8 091 ms), sur la même machine. Les conditions d'exécution ont donc varié entre les deux campagnes,
et pendant la campagne 1 elle-même (cause non vérifiée : alimentation, température, programmes ouverts…). C'est pourquoi les
comparaisons de ce rapport sont faites à l'intérieur d'une même campagne, et que le nombre de nœuds sert de mesure principale de
l'effet de n. Les mesures finales du groupe doivent être réalisées dans une même session, dans des conditions identiques.
`[À METTRE À JOUR avec la campagne finale commune.]`

# 7. Conclusion de la partie A

Les deux DFS implémentés sont exacts : ils renvoient toujours la même valeur optimale et la même solution, ce que confirment les mesures
et la vérification croisée. Leur complexité théorique est identique, O(2ⁿ) en temps et O(n) en espace, et les deux versions explorent exactement le même nombre de nœuds. La version itérative est environ 6 à 7 fois plus lente, ce qui est une différence de constante ;
son avantage est de ne pas dépendre de la pile d'appels du système.

L'exhaustif devient impraticable très tôt : avec un délai de 10 s, les familles difficiles ne sont plus résolues au-delà de n = 30.
L'élagage par la capacité peut rendre certaines instances faciles (`greedy_trap`, `small_capacity`), mais il ne change pas le pire cas.
Ces résultats justifient le recours à la programmation dynamique (partie C) pour les tailles supérieures.

**Limites.** Une seule instance par famille et par taille ; pas de taille entre 30 et 50 dans le dataset ; deux campagnes réalisées
dans des conditions différentes, avec un coût par nœud qui varie ; causes de la constante ≈ 6 à 7 et du cas `multiple_optima` non étudiées.

# 8. Contribution du membre A

- **Code** : `dfs_recursive.cpp`, `dfs_iterative.cpp`, `dataset.cpp` (`loadSample`), `crosscheck.cpp`, `bench_dfs.cpp`, `bench_dfs_all.cpp`.
- **Résultats** : `A_dfs_bench.csv`, `A_dfs_n50.csv`, `A_dfs_all.csv`, `A_dfs_all_console.txt`.
- **Rapport** : introduction, définition formelle, section DFS, discussion III.1 (partie DFS).
- **Revue de code** : relecture de la partie C (programmation dynamique) `[À COMPLÉTER une fois la relecture faite]`.

# Annexe A. Code des deux DFS

**A.1 DFS récursif (`src/algorithms/dfs_recursive.cpp`), fonction principale.**

```cpp
void explore(DfsState& s, int i, long long weight, long long value) {
    if (s.timedOut) return;
    if ((++s.nodes & 4095) == 0 && s.dl.expired()) {   // horloge 1 fois sur 4096
        s.timedOut = true;
        return;
    }
    if (i == (int)s.w.size()) {                         // feuille
        if (value > s.bestValue) {
            s.bestValue = value;
            s.bestItems = s.current;
        }
        return;
    }
    if (weight + s.w[i] <= s.W) {                       // choix 1 : prendre
        s.current.push_back(i);
        explore(s, i + 1, weight + s.w[i], value + s.v[i]);
        s.current.pop_back();                           // backtracking
    }
    explore(s, i + 1, weight, value);                   // choix 2 : ne pas prendre
}
```

**A.2 DFS itératif (`src/algorithms/dfs_iterative.cpp`), boucle principale.**

```cpp
struct Frame { int i; long long weight; long long value; int stage; };

stack.push_back({0, 0, 0, 0});
while (!stack.empty()) {
    if ((++steps & 4095) == 0 && dl.expired()) { res.timeout = true; break; }
    Frame& f = stack.back();
    const int i = f.i;
    const long long wt = f.weight, val = f.value;
    if (i == n) {                                        // feuille
        if (val > res.value) { res.value = val; res.items = current; }
        stack.pop_back();
        continue;
    }
    const bool fits = (wt + w[i] <= W);
    if (f.stage == 0) {                                  // essayer « prendre »
        f.stage = 1;
        if (fits) {
            current.push_back(i);
            stack.push_back({i + 1, wt + w[i], val + v[i], 0});
            ++nodes;
        }
    } else if (f.stage == 1) {                           // essayer « ne pas prendre »
        f.stage = 2;
        if (fits) current.pop_back();
        stack.push_back({i + 1, wt, val, 0});
        ++nodes;
    } else {
        stack.pop_back();                                // les deux choix sont faits
    }
}
```
