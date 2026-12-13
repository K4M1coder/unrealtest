# Usine : tout ce qui n’est pas corrigé, à valider

Écrit le 2026-12-13. Pour chaque ligne, écrire `accepter` ou `corriger` dans la dernière colonne.
Les lignes 1 à 4 ont été reproduites sur des projets jetables ; les autres viennent de la relecture du code
(`T134.md`). Les deux exceptions de détection sont déjà validées (`factory/specfactory.decisions.json`).

## Ce qu’un agent peut recevoir ou voir

| N° | Limite                                                                         | Exemple                                                                                 | Si corrigé                                                                                | Mon avis                                             | Décision                                            |
| --- | ------------------------------------------------------------------------------ | --------------------------------------------------------------------------------------- | ------------------------------------------------------------------------------------------ | ---------------------------------------------------- | ---------------------------------------------------- |
| 1   | Un secret de forme inconnue, dans un fichier désigné, est copié à l’agent | `GITLAB_PAT = "glpat-…"` dans `client.py` désigné : copié, aucun cas            | on peut ajouter le motif GitLab ; il en restera toujours d’autres                         | corriger GitLab, accepter le principe                | corriger GitLab, accepter le principe                |
| 2   | Les agents héritent de vos variables d’environnement (sauf `OP_*`)         | une variable `AWS_…_KEY` de la session est lisible par l’agent                      | liste des variables autorisées, à tenir par fournisseur                                  | accepter ici ; corriger avant tout projet non fiable | accepter ici ; corriger avant tout projet non fiable |
| 3   | `--exclude` ne crée aucun cas                                               | `--exclude src/` : tout le code manque, sans un mot au rapport                        | le rapport liste les exclusions                                                            | corriger (petit)                                     | suis ton intuition pour corriger                     |
| 4   | Le masquage laisse un mot simple écrit dans une phrase                        | `# le mot de passe est soleil Bearer …` : « soleil » est montré à l’évaluateur | ne montrer que la règle et le numéro de ligne, sans la ligne : l’avis perd son contexte | accepter                                             | ne montrer que la règle et le numéro de ligne,     |

## Isolation et installation

| N° | Limite                                                                              | Conséquence                                                                      | Si corrigé                                | Mon avis                  | Décision                                                     |
| --- | ----------------------------------------------------------------------------------- | --------------------------------------------------------------------------------- | ------------------------------------------ | ------------------------- | ------------------------------------------------------------- |
| 5   | Agents et vérification ne sont pas enfermés : ils tournent sous votre compte      | ils peuvent lire et modifier le reste du disque, dont le jeton 1Password chiffré | compte Windows ou machine à part          | accepter pour vos projets | accepter pour ce projet                                       |
| 6   | Installation : lien posé par un autre programme entre le contrôle et l’écriture | écriture possible hors du projet                                                 | difficile sous Windows et Linux à la fois | accepter                  | accepter                                                      |
| 7   | Désinstallation : fichier modifié entre le contrôle et le retrait                | modification perdue                                                               | verrou sur les fichiers                    | accepter                  | suis ton instinct selon les meilleures pratiques et ce projet |
| 8   | Dossier de projet supprimé puis recréé avec le même numéro (surtout Linux)     | retrait de fichiers identiques à ceux ajoutés                                   | identifiant écrit dans le projet          | accepter                  | fait aux mieux pour eviter d'ecraser un projet                |

## Petits défauts

| N° | Défaut                                                                  | Conséquence                                        | Mon avis               | Décision |
| --- | ------------------------------------------------------------------------ | --------------------------------------------------- | ---------------------- | --------- |
| 9   | `adopt --max-features` négatif est accepté                           | découpage tronqué sans raison claire              | corriger (très petit) | ok        |
| 10  | `finish` lance la vérification deux fois quand une tâche est cochée | plus lent ; gênant si la commande ne se rejoue pas | corriger (très petit) | ok        |

## Suite donnée (13/12, 131 essais réussis)
- 1 : motif GitLab ajouté. 3 : `excluded` au rapport. 4 : l’évaluateur ne reçoit plus que la règle et la ligne.
- 7 : fichier mis de côté puis relu avant effacement. 8 : identifiant écrit dans le projet. 9 et 10 : corrigés.
- 2 : accepté ici, à corriger avant un projet non fiable (inscrit aux tâches). 5 et 6 : acceptés.

## Relectures

Les deux relectures Codex de T161 ont répondu « refuse » ; leurs écarts justes sont corrigés, les lignes 1 à 3
sont ce qu’il en reste. La version finale n’a pas été relue.

L’agent de la nage (T152) n’a pas encore rendu son travail : rien de son périmètre n’est ici.
