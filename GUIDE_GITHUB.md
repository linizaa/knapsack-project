# Guide GitHub pour débutants

## 0. Installation (chaque membre, une seule fois)

1. Installer Git : <https://git-scm.com/downloads>
2. Créer un compte sur <https://github.com> (si ce n'est pas déjà fait).
3. Se présenter à Git (avec le **même e-mail que le compte GitHub**, pour que vos commits vous soient attribués) :

```bash
git config --global user.name "Prénom Nom"
git config --global user.email "votre.email@exemple.com"
```

## 1. Une seule personne crée le dépôt

1. Sur GitHub : **New repository** → nom `knapsack-project` → **Private** → ne cochez **pas** « Add a README » → Create.
2. Dézipper le squelette, ouvrir un terminal **dans le dossier `knapsack/`**, puis :

```bash
git init
git add .
git commit -m "Squelette initial du projet"
git branch -M main
git remote add origin https://github.com/VOTRE_COMPTE/knapsack-project.git
git push -u origin main
```

3. Sur GitHub : **Settings → Collaborators → Add people** → inviter les 3 autres (et la prof si elle le demande).

## 2. Les 3 autres rejoignent

1. Accepter l'invitation (e-mail ou notification GitHub).
2. Cloner le dépôt :

```bash
git clone https://github.com/VOTRE_COMPTE/knapsack-project.git
cd knapsack-project
```

3. Copier le dataset dans `data/` (voir `data/README.md`).

## 3. Le travail au quotidien (la boucle à retenir)

```bash
# a) Se mettre à jour AVANT de commencer
git checkout main
git pull

# b) Créer SA branche (une seule fois par fonctionnalité)
git checkout -b feature/dfs          # A : feature/dfs, B : feature/bfs, C : feature/dp, D : feature/greedy

# c) Travailler dans SES fichiers, puis regarder ce qui a changé
git status
git diff

# d) Enregistrer (commit) : petits commits, messages clairs
git add src/algorithms/dfs_recursive.cpp
git commit -m "DFS récursif : exploration include/exclude"

# e) Envoyer sur GitHub (la 1re fois on ajoute -u)
git push -u origin feature/dfs       # ensuite : simplement  git push
```

Faites des commits **souvent** (à chaque petite étape qui marche), pas un gros commit à la fin.
Votre prof verra l'historique : c'est la preuve de la contribution de chacun.

## 4. Pull Request (PR) : proposer son code au groupe

1. Sur GitHub, après un `git push`, cliquez sur **Compare & pull request**.
2. Remplissez la description (une checklist s'affiche automatiquement).
3. Dans **Reviewers**, choisissez la personne qui vous relit :
   A relit C, C relit B, B relit D, D relit A.
4. Le relecteur lit le code, teste, commente, puis clique **Approve** puis **Merge pull request**.
5. Après la fusion, tout le monde fait :

```bash
git checkout main
git pull
```

## 5. Récupérer le travail des autres dans sa branche

```bash
git checkout feature/dfs
git pull origin main        # ramène les changements de main dans votre branche
```

## 6. Si Git annonce un « conflit »

Cela arrive quand deux personnes modifient les mêmes lignes. Git marque le fichier ainsi :

```
<<<<<<< HEAD
votre version
=======
la version de l'autre
>>>>>>> main
```

Éditez le fichier pour ne garder que le bon contenu, supprimez les 3 lignes de marqueurs,
puis `git add fichier` et `git commit`. En cas de doute, demandez au groupe avant de supprimer quoi que ce soit.
Le meilleur remède : **chacun travaille dans ses propres fichiers**.

## 7. Règles du groupe

- **Pas de push direct sur `main`** : toujours une branche + une Pull Request.
- **Ne jamais commiter le dataset** (déjà exclu par `.gitignore`), ni `build/`, ni des `.exe`.
- **Ne jamais utiliser `git push --force`.**
- Avant chaque commit, faire `git status` pour vérifier ce qu'on envoie.
- Modifier `include/common.hpp` (interface commune) uniquement après accord des 4 membres.
- Chacun commite avec **son** compte, sur **sa** machine.
- Si vous ajoutez un nouveau fichier `.cpp` dans `src/algorithms/`, relancez `cmake ..`.

## 8. Commandes utiles

| Commande | À quoi ça sert |
|---|---|
| `git status` | voir les fichiers modifiés |
| `git diff` | voir les modifications ligne par ligne |
| `git log --oneline` | historique des commits |
| `git branch` | voir les branches locales |
| `git checkout nom` | changer de branche |
| `git pull` | récupérer les changements du dépôt distant |
| `git restore fichier` | annuler les modifications non commitées d'un fichier |
