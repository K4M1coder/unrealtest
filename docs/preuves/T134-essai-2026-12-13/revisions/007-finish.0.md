# Achèvement des tâches ouvertes sous forme de correctif (finish)

## Besoin
Un agent termine les tâches encore ouvertes (`- [ ] T…`) d'un projet déjà spécifié avec Spec Kit, en travaillant
dans une copie jetable plutôt que sur le projet lui-même. L'utilisateur reçoit un correctif Git (`changes.patch`)
à relire et à appliquer lui-même, ainsi qu'un rapport des problèmes constatés (tâches non faites, vérification en
échec, fichiers hors de portée de l'agent, correctif inapplicable). Le projet d'origine n'est jamais modifié par
l'outil ; seule la commande `--verify`, fournie par l'utilisateur, s'exécute avec les droits de son compte.

## Exigences
- E1 [observé] `finish(project, agent, verify, out, request='', timeout=3600, evaluator=None)` est le point d'entrée, exposé par `python -m specfactory finish CHEMIN --agent ... --verify ... --out ... [--request ...] [--evaluator ...]` (specfactory/finish.py:36, specfactory/__main__.py:45-51).
- E2 [observé] Le dossier de sortie doit être situé hors du projet, sinon l'appel est refusé (specfactory/finish.py:38-39).
- E3 [observé] Les tâches ouvertes sont les lignes « - [ ] T… » des fichiers specs/*/tasks.md du projet (specfactory/finish.py:26-33, specfactory/coverage.py:9).
- E4 [observé] Si des tâches sont ouvertes dans le projet mais qu'aucune n'apparaît dans la copie remise à l'agent, l'appel est refusé en demandant d'ajouter specs/ à la liste des fichiers désignés (specfactory/finish.py:40,46-47).
- E5 [observé] L'agent ne reçoit et ne modifie qu'une copie temporaire du projet, limitée aux fichiers désignés et autorisés ; le projet d'origine n'est pas touché (specfactory/finish.py:41-45, specfactory/designation.py:168-176; tests/test_pipeline.py:206).
- E6 [observé] Un dépôt Git privé, dont le chemin n'est jamais donné à l'agent et qui vit hors du dossier qui lui est partagé, enregistre un commit « before » puis calcule le correctif après l'appel de l'agent (specfactory/finish.py:49-60; tests/test_pipeline.py:275-280).
- E7 [observé] Si l'état du dossier d'historique privé change pendant que l'agent travaille, l'exécution est refusée (« l'historique a été modifié pendant que l'agent travaillait ») (specfactory/finish.py:62-65; tests/test_pipeline.py:282-289).
- E8 [observé] Un dossier .git créé par l'agent à l'intérieur de la copie n'est jamais lu comme historique : seul le `--git-dir` du dépôt privé est utilisé (specfactory/finish.py:50-56; tests/test_pipeline.py:296-304).
- E9 [observé] Une `--request` non vide est transmise à l'agent comme consigne d'ajouter d'abord une spécification et des tâches, avant de les réaliser (specfactory/finish.py:12-17,61).
- E10 [observé] Le correctif rendu est le diff binaire indexé (`git diff --cached --binary`) des changements de l'agent, écrit dans OUT/changes.patch (specfactory/finish.py:66-67,104-105; tests/test_pipeline.py:202-210).
- E11 [observé] Les fichiers créés par l'agent mais ignorés par Git (.gitignore) ne figurent pas dans le correctif et sont signalés par « ignorés par git, absents du correctif : … » (specfactory/finish.py:68-70,76-77; tests/test_pipeline.py:221-225).
- E12 [observé] Si le correctif modifie specfactory.files ou specfactory.decisions.json, le problème « le correctif modifie les désignations » est ajouté (specfactory/finish.py:73-75, specfactory/designation.py:13-15).
- E13 [observé] Le correctif est jugé en l'appliquant (git apply) sur une copie neuve du projet d'origine, jamais sur la copie où l'agent a travaillé : une préparation faite par l'agent dans cette copie neuve (ex. un dossier "judged" planté à l'avance) est ignorée (specfactory/finish.py:80-87; tests/test_pipeline.py:262-273).
- E14 [observé] Si le correctif ne s'applique pas sur cette copie neuve, le problème « le correctif ne s'applique pas : … » est ajouté (specfactory/finish.py:85-87).
- E15 [observé] `--verify` est exécuté sur la copie jugée une fois le correctif appliqué ; un code de retour non nul donne « vérification en échec (code N) » (specfactory/finish.py:88,91-93, specfactory/coverage.py:25-35; tests/test_pipeline.py:212-214).
- E16 [observé] Une copie jugée sans dossier specs/ donne le problème « aucun dossier specs/ » (specfactory/finish.py:89-90).
- E17 [observé] Une tâche demandée au départ qui disparaît (supprimée ou renommée) sans être cochée donne « tâches disparues : … » (specfactory/finish.py:96-99; tests/test_pipeline.py:216-219).
- E18 [observé] Les tâches encore non cochées après le travail de l'agent donnent « tâches encore ouvertes : … » (specfactory/finish.py:100-101; tests/test_pipeline.py:212-214).
- E19 [observé] Un fichier de code écarté de la copie (non désigné, ou secret détecté sans exception accordée) fait échouer l'exécution avec « … : code écarté de la copie (…) » (specfactory/finish.py:72, specfactory/designation.py:179-183).
- E20 [observé] Les variables d'environnement OP_* (secrets du gestionnaire 1Password) ne sont transmises ni à l'agent ni à la commande de vérification (specfactory/inventory.py:55-61; tests/test_pipeline.py:240-246).
- E21 [observé] Le rapport retourné contient `patch`, `problems`, `cases` (enrichis d'un avis par un `--evaluator` optionnel) et `withheld` (fichiers tenus à l'écart, nommés) (specfactory/finish.py:103-107, specfactory/evaluation.py:27-38; tests/test_pipeline.py:291-294).
- E22 [observé] Le correctif est écrit dans OUT/changes.patch même quand le rapport contient des problèmes (specfactory/finish.py:104-105).
- E23 [observé] La commande CLI rend le code de sortie 1 si `problems` n'est pas vide, 0 sinon (specfactory/__main__.py:145-157).
- E24 [déduit] Un dossier temporaire système (TMPDIR, TEMP sous Windows) situé dans le projet fait refuser l'appel, pour empêcher que la copie ou l'historique privé ne soient écrits dans le projet analysé (specfactory/describe.py:41-46, appelé depuis specfactory/finish.py:41; tests/test_pipeline.py:307-321).

## Questions ouvertes
- Si `describe.ask` lève `Refused` parce que l'agent a lui-même échoué (code de retour non nul) ou dépassé le délai, `finish` ne produit aucun rapport ni correctif partiel : est-ce le comportement voulu pour l'utilisateur, ou faudrait-il rendre quand même ce qui a été accumulé (specfactory/describe.py:78-90) ?
- Le code ne distingue pas, dans le rapport final, un dépassement de délai de vérification (« vérification trop longue ») d'un échec de code de retour : les deux passent par le même champ `problems` (specfactory/coverage.py:33-35) — l'utilisateur doit-il pouvoir les différencier automatiquement ?
- Rien dans finish.py ne construit de `plan.md` ni `tasks.md` rétrospectifs pour une `--request` nouvelle : le texte envoyé à l'agent le lui demande (specfactory/finish.py:12-17), mais aucun contrôle ne vérifie que l'agent l'a fait, contrairement au contrôle imposé sur les tâches déjà existantes.
- Le format et l'usage exact de `--evaluator` pour `finish` (par opposition à `describe`/`adopt`) ne sont couverts par aucun test dédié dans tests/test_pipeline.py ; son comportement pour cette commande s'appuie uniquement sur specfactory/evaluation.py.
