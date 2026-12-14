# Rétro-spécification complète d'un projet existant

## Besoin
La commande `adopt` permet de rétro-spécifier en une fois tout un projet qui n'a pas de documentation de ce type : un agent découpe le projet en fonctionnalités, en déduit les règles d'ingénierie réellement suivies (constitution), puis rédige la spécification de chaque fonctionnalité ; un second agent relit chaque spécification pour tenter de la réfuter. L'utilisateur obtient, hors du projet, un ensemble cohérent de documents (`features.md`, `memory/constitution.md`, `specs/NNN-nom/spec.md`, `reviews/`) ainsi que la liste du code qu'aucune spécification ne couvre, pour juger si le résultat est exploitable sans relire tout le code lui-même.

## Exigences
- E1 [observé] `adopt` refuse si le dossier `--out` est à l'intérieur du projet analysé (specfactory/adopt.py:76-77)
- E2 [observé] `adopt` refuse si l'agent qui écrit et l'agent qui relit sont la même commande, comparée après suppression des espaces (specfactory/adopt.py:78-79), vérifié par un test (tests/test_pipeline.py:151-154)
- E3 [observé] `adopt` ne copie dans le dossier de travail de l'agent que les fichiers désignés par `specfactory.files` du projet (specfactory/adopt.py:83, specfactory/designation.py:168-176)
- E4 [observé] les fichiers de code écartés de cette copie (non désignés, ou secrets sans exception) font échouer la commande, un problème par fichier (specfactory/adopt.py:85, specfactory/designation.py:179-182), vérifié par un test (tests/test_pipeline.py:168-175)
- E5 [observé] si `--evaluator` est fourni, chaque cas de fichier écarté reçoit l'avis de cet agent avant d'être renvoyé dans le rapport (specfactory/adopt.py:86, specfactory/evaluation.py:27-38)
- E6 [observé] l'agent qui écrit reçoit une consigne de découpage du projet en fonctionnalités (« DECOUPAGE »), dont la réponse est écrite une seule fois dans `features.md` (specfactory/adopt.py:15-21, 88, 52-58)
- E7 [observé] chaque fichier cité par le découpage doit exister dans la copie du projet, sinon « F… : fichier absent … » est signalé (specfactory/adopt.py:92-96), vérifié par un test (tests/test_pipeline.py:177-187)
- E8 [observé] l'agent qui écrit reçoit une consigne de constitution (« CONSTITUTION »), dont la réponse est écrite une seule fois dans `memory/constitution.md` et contrôlée comme une spécification (specfactory/adopt.py:22-28, 98-99)
- E9 [observé] au-delà de `--max-features` fonctionnalités (12 par défaut), les suivantes ne sont pas décrites et leur nombre est signalé (specfactory/adopt.py:73, 101-103 ; specfactory/__main__.py:42), vérifié par un test (tests/test_pipeline.py:164-166)
- E10 [observé] pour chaque fonctionnalité retenue, l'agent qui écrit reçoit une demande de spécification nommant le titre et les fichiers probables, écrite une seule fois dans `specs/NNN-nom/spec.md` (specfactory/adopt.py:104-109, specfactory/describe.py:19-35)
- E11 [observé] le nom du dossier de chaque fonctionnalité est `NNN-` suivi d'un résumé mis en minuscules, sans accents ni ponctuation, tronqué à 40 caractères (specfactory/adopt.py:47-49, 105-106)
- E12 [observé] chaque spécification écrite est soumise à un second agent (le relecteur) chargé de la réfuter, avec la consigne « REVIEW » (specfactory/adopt.py:29-38, 111-112)
- E13 [observé] si la relecture contient un écart `[bloquant]` et que `--revisions` le permet, l'agent qui écrit est rappelé pour corriger ; la version refusée est conservée dans `revisions/` et la nouvelle version est relue à son tour, jusqu'à `--revisions` fois (specfactory/adopt.py:39-42, 113-121), vérifié par des tests (tests/test_pipeline.py:90-103)
- E14 [observé] la spécification finale seule est conservée dans `specs/NNN-nom/spec.md` ; les versions refusées et les relectures ne sont pas comptées comme documentant la fonctionnalité (specfactory/adopt.py:110, 122-123), vérifié par un test (tests/test_pipeline.py:94-98)
- E15 [observé] chaque spécification est contrôlée comme dans `describe` : chaque exigence doit porter un statut reconnu et, sauf « inconnu », une preuve `fichier:ligne` qui existe réellement dans la copie (specfactory/adopt.py:124-125, specfactory/describe.py:49-75)
- E16 [observé] une relecture qui ne contient aucun constat reconnu et qui n'est pas exactement « Aucun écart. » est signalée comme « relecture illisible » (specfactory/adopt.py:126-128, specfactory/adopt.py:44), vérifié par des tests (tests/test_pipeline.py:138-149)
- E17 [observé] chaque écart `[bloquant]` d'une relecture est signalé comme « … : écart bloquant » dans les problèmes du rapport (specfactory/adopt.py:129, 44), vérifié par un test (tests/test_pipeline.py:134-136)
- E18 [observé] le rapport final donne, par fonctionnalité, le nombre d'exigences par statut et le nombre de constats de la relecture (specfactory/adopt.py:130)
- E19 [observé] le code non couvert par aucune spécification écrite est calculé à la fin et renvoyé dans `uncovered` (specfactory/adopt.py:132, specfactory/coverage.py:38-79), vérifié par un test (tests/test_pipeline.py:131)
- E20 [observé] un document déjà écrit (`features.md`, `memory/constitution.md`, une `spec.md` initiale) n'est pas redemandé lors d'une nouvelle exécution sur le même `--out` (specfactory/adopt.py:52-58), vérifié par un test (tests/test_pipeline.py:156-162)
- E21 [observé] chaque document est écrit dans un fichier `.part` puis renommé, pour qu'une interruption ne laisse pas un document à moitié écrit (specfactory/adopt.py:61-66)
- E22 [observé] la commande est exposée en ligne de commande par `python -m specfactory adopt CHEMIN --agent … --reviewer … --out …`, avec les options `--without-docs`, `--exclude`, `--max-features`, `--revisions`, `--timeout`, `--evaluator` (specfactory/__main__.py:35-44, 52-53)
- E23 [observé] la commande renvoie le code de sortie 1 si le rapport contient au moins un problème, 0 sinon (specfactory/__main__.py:145-157)
- E24 [déduit] en ligne de commande, le nombre de révisions autorisées vaut 1 par défaut (specfactory/__main__.py:43), alors que la fonction `adopt()` elle-même vaut 0 par défaut quand elle est appelée directement (specfactory/adopt.py:73)
- E25 [observé] un dossier temporaire (`TMPDIR`/`TEMP`) situé dans le projet fait refuser la commande avant tout appel d'agent (specfactory/describe.py:41-46), vérifié par un test (tests/test_pipeline.py:308-321)

## Questions ouvertes
- Que se passe-t-il si deux fonctionnalités distinctes produisent le même résumé une fois réduit en minuscules (même dossier `NNN-nom`) ? Le code ne montre pas de détection de collision.
- Le dossier de sortie (`--out`) doit être hors du projet, mais rien dans le code ne dit ce qui doit l'empêcher d'être un dossier déjà utilisé par une autre analyse sans rapport.
- Le format exact attendu de la réponse du relecteur au-delà de `[bloquant]`/`[mineur]` (ex. plusieurs écarts sur la même ligne, ordre des constats) n'est pas documenté au-delà de l'expression régulière qui les reconnaît.
- Aucun test n'exerce directement le refus d'`adopt` quand `--out` est à l'intérieur du projet (seul le code le montre) ; son comportement exact en pareil cas (message, code de sortie) n'est donc confirmé que par lecture du code, pas par un essai.
