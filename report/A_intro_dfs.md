# Membre A : Introduction + DFS

> BROUILLON (version 2, avec VOS mesures de results/A_dfs_bench.csv). À réécrire avec vos mots.
> Les passages `[À REMPLIR]` attendent des informations que vous n'avez pas encore (caractéristiques du PC, crosscheck avec BFS/DP).

## 1. Introduction

Le problème du sac à dos consiste à choisir des objets, chacun ayant un poids et une valeur,
pour maximiser la valeur totale sans dépasser la capacité W du sac. Dans la variante **0/1**,
chaque objet est pris entièrement ou pas du tout (problème NP-difficile). Dans la variante
**fractionnaire**, on peut prendre une fraction d'un objet, et un algorithme glouton suffit.

Ce projet implémente et compare : la recherche exhaustive (DFS récursif, DFS itératif, BFS),
la programmation dynamique (top-down, bottom-up) pour le 0/1, et trois stratégies gloutonnes
pour le fractionnaire. Les algorithmes sont évalués expérimentalement sur le benchmark fourni,
puis comparés à la théorie (temps, espace, taille maximale traitable).

## 2. DFS récursif

**Principe.** Pour chaque objet i, deux choix : le prendre (seulement s'il reste assez de capacité)
ou ne pas le prendre. On explore ainsi l'arbre de décision en profondeur. À une feuille (tous les
objets sont décidés), on compare la valeur obtenue au meilleur résultat connu.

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
        retirer i de courant                   // retour en arrière (backtracking)
    DFS(i+1, poids, valeur)                    // choix 2 : ne pas le prendre

Appel initial : DFS(0, 0, 0)
```

**Complexité.**
- Temps : l'arbre de décision a au plus 2^(n+1) − 1 nœuds, chacun traité en temps constant,
  donc **O(2^n)**. (En toute rigueur, copier la solution à chaque amélioration coûte O(n), mais
  les améliorations sont peu nombreuses en pratique.)
- Espace : **O(n)** : la profondeur de la récursion est n+1, et les listes `courant` et
  `meilleure_solution` contiennent au plus n indices.
- Le test `poids + w[i] <= W` coupe les branches qui dépassent la capacité, mais ne change pas le
  pire cas : quand la capacité est grande, rien n'est coupé (voir famille `large_capacity`, 99,997 % de l'arbre à n = 30).

**Choix d'implémentation.** Un struct `DfsState` regroupe les données partagées par les appels
(compteur de nœuds, meilleure solution, délai). Le temps est vérifié une fois tous les 4096 nœuds,
car lire l'horloge à chaque nœud ralentirait le calcul.

## 3. DFS itératif

**Principe.** Même exploration, mais sans récursion : une pile (`std::vector`) gérée à la main
remplace la pile d'appels. Chaque cadre mémorise (i, poids, valeur, stage), où `stage` indique
où on en est : 0 = essayer « prendre », 1 = essayer « ne pas prendre », 2 = terminé.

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
        si poids + w[i] <= W: retirer i de courant   // annuler « prendre »
        empiler (i+1, poids, valeur, 0)        // choix « ne pas prendre »
    sinon:
        dépiler                                // les deux choix sont explorés
```

**Complexité.** Temps **O(2^n)** (même arbre ; chaque nœud est visité 3 fois, une par stage) ;
espace **O(n)** (la pile contient au plus n+1 cadres de taille constante).

## 4. Résultats et discussion III.1 (partie DFS)

**Conditions de mesure.** Compilation g++ -O2 ; chaque temps est la moyenne de 3 exécutions (2 si l'exécution dépasse 2 s),
avec écart-type dans le CSV ; une instance par famille et par taille ; timeout 60 s pour n ≤ 30 et 10 s pour n = 50. 11th Gen Intel(R) Core(TM) i5-1135G7 / 8,00 Go.
Les tailles n = 22, 24, 26, 28 sont des **instances dérivées** : on garde les k premiers objets de l'instance n = 30
de la même famille et on réduit la capacité dans la même proportion. Elles ne viennent donc pas directement du dataset.

**Tableau 1 : n = 30 (instance native), toutes les familles.**

| Famille | DFS récursif (ms) | DFS itératif (ms) | Rapport itér./réc. | Nœuds explorés | Part de l'arbre |
|---|---|---|---|---|---|
| uncorrelated | 3834 | 25192 | 6.6 | 1,665,156,950 | 77.5 % |
| weakly_correlated | 3944 | 25413 | 6.4 | 1,682,773,002 | 78.3 % |
| strongly_correlated | 2571 | 16827 | 6.5 | 1,100,245,988 | 51.2 % |
| subset_sum | 1962 | 13918 | 7.1 | 902,294,687 | 42.0 % |
| inverse_strongly_correlated | 1148 | 7770 | 6.8 | 510,445,292 | 23.8 % |
| almost_equal_weights | 4251 | 27620 | 6.5 | 1,845,717,618 | 85.9 % |
| multiple_optima | 2318 | 16158 | 7.0 | 1,073,741,823 | 50.0 % |
| greedy_trap | 0.0011 | 0.0088 | 8.3 | 524 | 2.4e-05 % |
| small_capacity | 0.0368 | 0.3504 | 9.5 | 21,591 | 1.0e-03 % |
| large_capacity | 5105 | 32298 | 6.3 | 2,147,425,173 | 100.0 % |

**Tableau 2 : temps moyen en ms (DFS récursif / DFS itératif) selon n, pour 4 familles représentatives.**
Attention : n = 10 et 20 sont des instances natives différentes ; n = 22 à 30 viennent de la **même** instance de base.

| n | large_capacity | uncorrelated | small_capacity | greedy_trap |
|---|---|---|---|---|
| 10 | 0.0049 / 0.0308 | 0.0017 / 0.0122 | 0.0002 / 0.0009 | 0.0003 / 0.0013 |
| 20 | 5.1 / 33.7 | 1.3 / 9.4 | 0.0020 / 0.0160 | 0.0006 / 0.0043 |
| 22 | 21.0 / 131.2 | 15.4 / 95.8 | 0.0042 / 0.0395 | 0.0004 / 0.0033 |
| 24 | 112.7 / 634.1 | 62.7 / 389.8 | 0.0101 / 0.1239 | 0.0006 / 0.0048 |
| 26 | 318.0 / 2023 | 236.4 / 1791 | 0.0126 / 0.1231 | 0.0006 / 0.0046 |
| 28 | 1300 / 8004 | 915.5 / 5865 | 0.0194 / 0.1824 | 0.0008 / 0.0068 |
| 30 | 5105 / 32298 | 3834 / 25192 | 0.0368 / 0.3504 | 0.0011 / 0.0088 |

Aucun timeout n'est apparu jusqu'à n = 30 (70 paires de mesures).

### Q1. Les algorithmes exhaustifs renvoient-ils toujours la même valeur optimale ?

Oui, pour les deux DFS :
- *Théorique* : ils explorent exactement le même arbre de décision, donc voient les mêmes solutions réalisables
  et gardent la meilleure. Ils parcourent les branches dans le même ordre et ne remplacent le meilleur résultat que si
  la valeur est **strictement** supérieure : en cas d'égalité, ils gardent donc la même solution.
- *Expérimental* : sur les 70 paires du CSV, la valeur et le nombre de nœuds explorés sont **identiques**
  pour les deux DFS. `[À REMPLIR : résultat de crosscheck (nombre d'instances, 0 écart) quand B, C auront fini]`

### Q2. Les complexités théoriques diffèrent-elles ? Pourquoi les temps empiriques diffèrent-ils ?

Les complexités théoriques sont **identiques** : O(2^n) en temps, O(n) en espace. Pourtant, le DFS itératif est
**plus lent dans toutes les mesures** : rapport itératif/récursif de **7,0 en moyenne** (médiane 6,7 ; de 3,7 à 12,3) sur les 70 paires.

L'analyse du coût par nœud donne une explication quantitative. Sur les familles non triviales (n ≥ 20), le temps divisé
par le nombre de nœuds est quasi constant : **≈ 2,3 ns par nœud en récursif** et **≈ 15 à 16 ns par nœud en itératif**,
quelle que soit la taille et la famille. Donc le temps est proportionnel au nombre de nœuds, et la version itérative
a une constante environ 6,7 fois plus grande : c'est une différence de constante, pas de complexité.

Pourquoi cette constante ? Deux hypothèses (**non vérifiées**) :
1. La version itérative visite chaque cadre 3 fois (un passage par stage), avec lectures et écritures répétées dans le vecteur.
2. Le compilateur optimise bien la récursion (registres, dernier appel transformé en boucle), ce qu'il ne peut pas faire
   avec une pile gérée à la main.

*Pour tester l'hypothèse 2 : recompiler avec `-O0` et regarder si le rapport change.* `[OPTIONNEL : résultat]`

Les rapports les plus élevés (8 à 12) concernent des exécutions de quelques microsecondes (`greedy_trap`, `small_capacity`),
où des coûts fixes (préparation de la pile, mesure) pèsent davantage.

Intérêt de la version itérative : elle évite la limite de profondeur de la pile d'appels (utile pour un très grand n) et
donne le contrôle de la structure de données. Ici n ≤ 50, donc cette limite n'apparaît jamais.

### Q3. Comment le nombre d'objets influence-t-il le temps ?

Au pire cas, chaque objet ajouté **double** le nombre de nœuds. Sur la série dérivée (même instance de base),
de n = 22 à n = 30 (8 objets de plus, 2^8 = 256) :
- `large_capacity` : nœuds × 256, temps × 244 (récursif) et × 246 (itératif) ;
- `uncorrelated` : nœuds × 271, temps × 249 (récursif) ;
- `weakly_correlated` : nœuds × 263, temps × 263 (récursif).

Pour `large_capacity` (la capacité ne coupe presque rien), le nombre de nœuds est multiplié par **exactement 4** à chaque
ajout de 2 objets, ce qui confirme O(2^n). Le temps suit le nombre de nœuds.

La **famille d'instance** compte autant que n, parce que la capacité coupe des branches. À n = 30 (Tableau 1), la part de
l'arbre explorée va de 100 % (`large_capacity`, 2,1 milliards de nœuds) à 2,4×10⁻⁵ % (`greedy_trap`, 524 nœuds) :
environ 4 millions de fois moins de nœuds. Pour `small_capacity`, 21 591 nœuds suffisent à n = 30, soit ~10⁵ fois moins
que `large_capacity`. Observation à signaler : pour `multiple_optima`, la part explorée est exactement 50 % dès n = 22
(cause non étudiée).

### À partir de quelle taille l'exhaustif devient-il impraticable ?

Jusqu'à n = 30, toutes les instances sont résolues : au plus 5,1 s en récursif et 32,3 s en itératif (`large_capacity`).

À **n = 50** (timeout fixé à 10 s, une instance par famille ; le CSV est `results/A_dfs_n50.csv`) :
- **DFS récursif** : 8 timeouts sur 10. Seules deux instances sont résolues : `greedy_trap` (1 374 nœuds, 0,002 ms)
  et `small_capacity` (1 579 801 717 nœuds, 2 961 ms).
- **DFS itératif** : 9 timeouts sur 10. Seule `greedy_trap` est résolue (0,024 ms). Sur `small_capacity`, il a atteint le
  timeout après 627 480 399 nœuds ; le récursif en a eu besoin de 1 579 801 717 pour finir (c'est le même arbre),
  donc l'itératif n'en avait parcouru qu'environ 40 % quand le temps a été écoulé.

**Tableau 3 : n = 50, timeout 10 s (nombre de nœuds explorés au moment de l'arrêt, en milliards).**

| Famille | DFS récursif | DFS itératif |
|---|---|---|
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

Lecture du tableau :
- Un timeout n'est **pas un résultat** : dans le CSV, `value = 0` pour ces lignes ne veut pas dire « valeur optimale 0 »,
  et aucun temps n'est donné (on ne l'invente pas).
- En 10 s, le récursif explore 4,2 à 5,3 milliards de nœuds et l'itératif 0,6 à 0,66 milliard : le rapport est d'environ 7,
  le même que pour n ≤ 30. Les timeouts confirment donc la mesure de la question 2.
- L'arbre complet de n = 50 contient 2^51 − 1 ≈ 2,25·10^15 nœuds. Pour `large_capacity` (arbre presque complet), les
  4,2 milliards de nœuds explorés représentent moins de 0,0002 % de l'arbre.
- Les deux instances résolues sont celles où la capacité coupe presque tout l'arbre (`greedy_trap` : 6,1·10⁻¹³ de l'arbre ;
  `small_capacity` : 7,0·10⁻⁷). Ce n'est pas l'algorithme qui devient plus efficace, c'est l'instance qui est facile.

**Conclusion et limite.** L'exhaustif est praticable jusqu'à n = 30 pour toutes les familles ; à n = 50, 8 instances sur 10
dépassent 10 s même pour le DFS le plus rapide. Le dataset ne contient pas de taille entre 30 et 50 : on ne peut donc pas dire
précisément à partir de quelle taille les familles difficiles dépassent la limite de temps, seulement qu'elle se situe
entre 30 et 50. On ne donne aucune estimation de temps pour les instances qui ont atteint le timeout.

## 5. Contribution du membre A
- Code : DFS récursif, DFS itératif, module de lecture des CSV, `crosscheck`, `bench_dfs`.
- Rapport : introduction, section DFS, discussion III.1 (partie DFS).
