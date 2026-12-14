Vérification faite : les fichiers de `project/` sont lisibles directement (Read/Glob), sans exécuter aucun programme du projet. L'écart A1 est donc invalidé par le fait lui-même — je l'ignore conformément à la consigne. J'ai relu `flow.py`, `test_flow.py`, `coverage.py`, `inventory.py`, `__main__.py` et `README.md` pour vérifier chaque exigence ligne par ligne ; tout correspond, à l'exception d'une question ouverte du brouillon précédent que le code permet en fait de trancher (ajoutée en E20, retirée des questions ouvertes).

```markdown
# Branche et worktree Git par agent (`flow start|finish`)

## Besoin
Permet à plusieurs agents de travailler en parallèle sur le même dépôt sans se gêner : chacun reçoit sa propre branche et son propre `git worktree`, hors du dossier du projet. Une fois le travail commité, `flow finish` le rebase sur la branche de départ, lance la vérification propre au projet, et ne fusionne (en avance rapide) que si elle réussit — sans jamais perdre de travail non commité.

## Exigences
- E1 [observé] `flow start` crée une branche `agent/<agent>/<tâche>` dans un nouveau `git worktree` situé hors du dossier du projet (specfactory/flow.py:42-48, tests/test_flow.py:38-45)
- E2 [observé] Le nom d'agent et le nom de tâche sont restreints aux lettres, chiffres, `-` et `_` (1 à 61 caractères), ce qui refuse un chemin comme `../x` ou `a/b` (specfactory/flow.py:13,30-33, tests/test_flow.py:53-57)
- E3 [observé] Une tâche déjà prise par un agent (une branche `agent/*/<tâche>` existe déjà) est refusée (specfactory/flow.py:44-46, tests/test_flow.py:47-51)
- E4 [observé] Le dossier du worktree est créé à côté du projet, dans `<projet>.agents/<agent>-<tâche>` (specfactory/flow.py:35)
- E5 [observé] `flow finish` refuse s'il n'existe aucun worktree ouvert pour cet agent et cette tâche (specfactory/flow.py:53-54)
- E6 [observé] `flow finish` refuse de fusionner si aucune commande de vérification n'est donnée (specfactory/flow.py:55-56, tests/test_flow.py:83)
- E7 [observé] `flow finish` refuse si le worktree contient des modifications non commitées, sans rien en perdre (specfactory/flow.py:58-59, tests/test_flow.py:94-100)
- E8 [observé] `flow finish` refuse si le dossier principal du projet n'est pas sur la branche de base ou contient une modification en cours (specfactory/flow.py:60-61)
- E9 [observé] Le travail est rebasé sur la branche de base avant vérification ; en cas de conflit, le rebase est annulé et le worktree reste intact et propre (specfactory/flow.py:63-66, tests/test_flow.py:85-92)
- E10 [observé] Après le rebase, la commande de vérification de l'opérateur s'exécute dans le worktree avec un délai (1800 s par défaut) ; un échec ou un dépassement de temps annule la fusion (specfactory/flow.py:51,68-70, specfactory/coverage.py:25-35, tests/test_flow.py:78-83)
- E11 [observé] Seul le commit rebasé qui a été vérifié (`checked`, capturé avant la vérification) est fusionné, quoi que la vérification ait pu commiter d'autre entre-temps (specfactory/flow.py:67,71-72)
- E12 [observé] La fusion dans la branche de base ne se fait qu'en avance rapide (`git merge --ff-only`) (specfactory/flow.py:72)
- E13 [observé] Après la fusion, le worktree est supprimé et la branche `agent/<agent>/<tâche>` est détruite (specfactory/flow.py:73-74, tests/test_flow.py:67-68)
- E14 [observé] La branche de base par défaut est celle actuellement extraite (`HEAD`) dans le dépôt principal, sauf si `--base` la précise ; ce choix s'applique aussi bien à `start` qu'à `finish` (specfactory/flow.py:38-39,47,57)
- E15 [observé] En ligne de commande : `specfactory flow start|finish PROJET --agent A --task T [--verify ...] [--base ...] [--timeout 1800]` ; `start` affiche le chemin du worktree, `finish` affiche un JSON `{"merged": ..., "into": ...}` (specfactory/__main__.py:65-72,135-143, specfactory/flow.py:75)
- E16 [observé] Toute commande Git qui échoue lève un refus portant les 400 derniers caractères de son message d'erreur ; la signature GPG des commits est désactivée pour ces opérations (specfactory/flow.py:16-20)
- E17 [déduit] Si le dépôt ne définit pas `user.email`, le rebase de `finish` utilise un committeur de secours (`specfactory <specfactory@localhost>`) plutôt que de dépendre des réglages personnels de l'opérateur ; `start` n'a besoin d'aucune identité puisqu'il ne crée pas de commit, et n'appelle donc jamais cette fonction (specfactory/flow.py:23-27,63)
- E18 [documenté] `flow` est la seule commande du projet qui écrit dans le dépôt analysé ; l'extraction du worktree exécute les filtres (propres au dépôt) que ses réglages déclarent, d'où l'avertissement de ne l'employer que sur un dépôt de confiance (specfactory/flow.py:4-6, README.md:64)
- E19 [documenté] Un dépôt utilisant Git LFS n'est pas pris en charge, car les réglages Git personnels de l'opérateur ne sont jamais lus (README.md:61-65)
- E20 [observé] `flow start` ne vérifie pas par avance que la branche `--base` donnée existe : si elle est absente, c'est l'appel Git sous-jacent (`worktree add`) qui échoue, et le refus reprend alors le mécanisme générique de E16 (message d'erreur de Git, tronqué à 400 caractères) plutôt qu'un message dédié (specfactory/flow.py:16-20,47)

## Questions ouvertes
- D'où vient la limite de 61 caractères (1 + 60) sur le nom d'agent et de tâche (specfactory/flow.py:13) ? Aucune raison n'est donnée dans le code ou la documentation.
- Que se passe-t-il si deux appels à `flow finish` s'exécutent en même temps sur la même tâche ? Aucun verrou n'est visible autour du rebase ou de la fusion.
- Pourquoi un dépôt à fichiers LFS n'est-il précisément pas pris en charge (README.md:64-65) ? Le mécanisme n'apparaît dans aucun fichier lu ; seule l'affirmation est documentée.
- Que se passe-t-il si `project` n'est pas du tout un dépôt Git ? Aucun contrôle explicite n'apparaît avant le premier appel à `git`.
```
