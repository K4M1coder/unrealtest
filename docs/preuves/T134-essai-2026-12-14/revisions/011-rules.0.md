# Règles d'ingénierie écrites puis vérifiées

## Besoin

Un mainteneur de projet veut fixer, une fois pour toutes, la discipline d'ingénierie attendue (SDD, TDD, SMART, PDCA, DDD, SOLID, KISS, DRY), sous une forme lisible et durable dans le dépôt. Il veut ensuite pouvoir faire contrôler automatiquement, à tout moment, ce qu'un programme peut objectivement vérifier — qu'une spécification existe avec ses critères d'acceptation, que les tâches nomment un fichier mesurable, que les commits de code citent une tâche et arrivent avec leur essai — sans prétendre qu'un programme puisse juger de la qualité de conception (DDD/SOLID/KISS/DRY), laissée explicitement à la relecture humaine ou par un autre agent.

## Exigences

- E1 [observé] `rules.start` écrit une fois le fichier `.specify/memory/engineering.md`, contenant un tableau des 8 règles (SDD, TDD, SMART, PDCA, DDD, SOLID, KISS, DRY) (specfactory/rules.py:9-25, specfactory/rules.py:31-41 ; tests/test_rules.py:45-52)
- E2 [observé] Une deuxième exécution de `start` sur un projet où le fichier existe déjà est refusée (`Refused`) (specfactory/rules.py:36-37 ; tests/test_rules.py:51-52)
- E3 [observé] `start` refuse d'écrire si le chemin calculé `.specify/memory/engineering.md` mène hors du projet (via `..`, lien ou jonction) (specfactory/rules.py:33-35, specfactory/install.py:43-46)
- E4 [observé] `rules.check` exige, pour chaque dossier de `specs/`, un fichier `spec.md` dont un titre contient « acceptation », « acceptance », « success criteria » ou « critères de succès » ; sinon il signale l'absence du fichier ou l'absence de critère d'acceptation (specfactory/rules.py:28, specfactory/rules.py:46-52 ; tests/test_rules.py:60-65)
- E5 [observé] `rules.check` exige un fichier `tasks.md` pour chaque dossier de spécification, sinon il signale « tasks.md absent » (specfactory/rules.py:53-55 ; tests/test_rules.py:65)
- E6 [observé] Chaque tâche (`- [ ] T…` ou `- [x] T…`) d'un `tasks.md` doit nommer au moins un jeton ressemblant à un chemin de fichier de langage ou de config, sinon « aucun fichier nommé, donc rien de mesurable » (specfactory/rules.py:56-58, specfactory/coverage.py:8-22 ; tests/test_rules.py:67-69)
- E7 [observé] Avec `--since`, `rules.check` lit l'historique Git depuis cette révision et n'examine que les commits dont le sujet commence par `feat`, `fix`, `perf` ou `refactor` (specfactory/rules.py:27, specfactory/rules.py:62-71 ; tests/test_rules.py:76 montre qu'un commit `docs: words` ne produit aucun problème)
- E8 [observé] Un commit retenu doit citer un identifiant `T` suivi d'au moins 3 chiffres dans son sujet, sinon « aucune tâche citée » (specfactory/rules.py:73-74 ; tests/test_rules.py:75,78)
- E9 [observé] Un commit retenu qui modifie un fichier de code source sans modifier de fichier d'essai est signalé « code sans essai » ; la nature des fichiers (source/test) est déterminée par leur dossier ou le nom du fichier (ex. `tests/`, préfixe `test_`) (specfactory/rules.py:75-77, specfactory/inventory.py:96-111 ; tests/test_rules.py:74,78)
- E10 [observé] Une révision `--since` commençant par `-` est refusée avant tout appel à Git (specfactory/rules.py:84-85)
- E11 [observé] `rules.check` ne renvoie les problèmes liés aux commits que si `--since` est fourni ; sans lui, seuls les problèmes de spécifications sont retournés (specfactory/rules.py:81-86)
- E12 [documenté] Le tableau écrit par `start` indique que SDD, TDD et SMART sont contrôlés par `rules check`, que PDCA est contrôlé par `specfactory check` (une autre commande, non par `rules.check`), et que DDD, SOLID, KISS, DRY sont laissés à « la relecture d'un autre agent » (specfactory/rules.py:12-21)
- E13 [observé] En ligne de commande, `rules check` affiche chaque problème sur sa propre ligne, ou à défaut le message « aucun écart vérifiable (SOLID, KISS, DRY, DDD : par relecture) », et sort avec le code 1 s'il y a des problèmes, 0 sinon ; `rules start` affiche le chemin créé (specfactory/__main__.py:76-79, specfactory/__main__.py:108-118)

## Questions ouvertes

- Rien ne relit jamais le contenu de `.specify/memory/engineering.md` après sa création : si quelqu'un modifie ce fichier à la main, `rules.check` continue de fonctionner sans rapport avec le texte réellement présent. Le code ne dit pas si c'est voulu.
- La « section de critères d'acceptation » n'est détectée que par la présence d'un titre portant un des quatre mots-clés (specfactory/rules.py:28) ; le contenu sous ce titre n'est jamais examiné. Une section vide ou sans substance semble donc suffire à satisfaire E4 — le code ne tranche pas explicitement ce cas.
- Pourquoi seules SDD, TDD, SMART et PDCA sont jugées automatisables, et pas DDD/SOLID/KISS/DRY, n'est pas expliqué dans le code : c'est un constat (E12), pas une justification.
- `rules.commits` ignore silencieusement les commits de fusion (`--no-merges`, specfactory/rules.py:63) : aucune trace n'indique si des commits de merge contournant les règles sont un cas prévu ou un angle mort.
