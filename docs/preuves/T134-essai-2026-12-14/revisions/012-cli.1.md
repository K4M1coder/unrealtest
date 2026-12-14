Confirmé : `coverage.check` et `inventory.take` ne font pas eux-mêmes ce contrôle ; c'est bien `main()` qui le porte pour ces deux commandes, alors que `adopt`, `describe` et `finish` le font déjà dans leur propre module. Je corrige E15 et E16 en conséquence et laisse le reste inchangé (A1 est contredit par le code : l'énumération d'E3 compte bien 14 éléments).

# Interface en ligne de commande et point d'entrée

## Besoin

specfactory est outillé comme un programme exécutable via `python -m specfactory`. Cette fonctionnalité fournit le
point d'entrée du paquet et l'interface en ligne de commande qui l'accompagne : elle découpe les capacités du
projet (inventaire, rétro-spécification, couverture, achèvement, installation de Spec Kit, flux Git, changelog,
règles d'ingénierie) en sous-commandes `argparse`, répartit l'exécution vers le module correspondant, uniformise la
sortie (JSON ou texte, en UTF-8) et traduit les erreurs métier en code de sortie du processus.

## Exigences

- E1 [observé] Le module est exécutable directement (`python -m specfactory`) : exécuté comme script, il appelle `main()` et transmet le résultat à `sys.exit` (specfactory/__main__.py:186-187).
- E2 [observé] `main()` construit un `argparse.ArgumentParser` nommé `specfactory` avec un sous-analyseur `command` obligatoire (specfactory/__main__.py:10-11).
- E3 [observé] 14 sous-commandes sont déclarées : inventory, check, install, uninstall, describe, adopt, finish, files, cases, allow, deny, flow, changelog, rules, chacune avec ses propres arguments positionnels et options (specfactory/__main__.py:12-79).
- E4 [observé] install/uninstall : la sortie standard est reconfigurée en UTF-8, le rapport est imprimé en JSON (`ensure_ascii=False, indent=1`), et une exception `install.Refused` interrompt le programme via `sys.exit(str(why))` (specfactory/__main__.py:82-90).
- E5 [observé] files/cases/allow/deny : la sortie standard est reconfigurée en UTF-8 avant impression ; `cases` ne propose une saisie interactive (`input`) que si `sys.stdin.isatty()`, sinon elle vaut `None` ; les erreurs `designation.Refused` arrêtent le programme (specfactory/__main__.py:92-106).
- E6 [observé] `rules start` imprime le résultat et retourne 0 sans lever d'erreur de code de sortie ; `rules check` retourne 1 si des problèmes sont trouvés, 0 sinon, et affiche un message par défaut quand la liste est vide (specfactory/__main__.py:108-118).
- E7 [observé] `changelog` (start/check/release) intercepte `release.Refused` et, pour `check`, retourne 1 si des problèmes sont listés, 0 sinon (specfactory/__main__.py:120-133).
- E8 [observé] `flow` (start/finish) intercepte `flow.Refused` ; `start` imprime une chaîne simple, `finish` imprime un JSON, dans les deux cas le code de retour de `main()` est 0 en l'absence d'exception (specfactory/__main__.py:135-143).
- E9 [observé] `adopt` et `finish` partagent le même bloc : ils interceptent `describe.Refused`, impriment le rapport en JSON, et retournent 1 si `report['problems']` est non vide, 0 sinon (specfactory/__main__.py:145-157).
- E10 [observé] `describe` suit le même schéma que E9 (rapport JSON, `describe.Refused` intercepté, code 1 si `report['problems']`) (specfactory/__main__.py:159-167).
- E11 [observé] Pour les commandes restantes (inventory, check — branche par défaut), `--out` est résolu en chemin absolu et le programme s'arrête avec le message « --out doit être hors du projet analysé » si ce chemin est un sous-chemin du projet, lui aussi résolu (specfactory/__main__.py:169-171).
- E12 [observé] `inventory` produit son rapport via `inventory.take(project)` et un résumé `"%d fichiers, %s"` ; toute autre valeur de `args.command` à ce point (`check`) produit son rapport via `coverage.check(project, args.verify, args.timeout)` et un résumé listant les problèmes puis les comptes de fonctionnalités, fichiers non couverts et problèmes (specfactory/__main__.py:172-178).
- E13 [observé] Le rapport JSON de inventory/check est écrit dans `--out` avec indentation 1, `ensure_ascii=False`, terminé par un saut de ligne, après création des dossiers parents manquants (`out.parent.mkdir(parents=True, exist_ok=True)`) ; `main()` retourne 1 si `report.get('problems')` est vrai, 0 sinon (specfactory/__main__.py:179-183).
- E14 [observé] `specfactory/__init__.py` ne contient qu'une docstring de module décrivant le projet comme autonome (bibliothèque standard uniquement, rien lu hors des dossiers désignés) ; aucun code, variable `__version__` ou export n'y est défini (specfactory/__init__.py:1).
- E15 [documenté] Le README documente la syntaxe complète (avec options) de 10 des 14 sous-commandes — inventory, check, install, uninstall, files, cases, allow/deny, describe, adopt, finish — dans un même bloc de lignes de commande ; flow, changelog et rules sont documentées à part, en prose, plus loin dans le fichier, et l'exemple donné pour `flow finish` y est abrégé (`…`) plutôt qu'une syntaxe exacte et complète (README.md:10-19, 67-71, 73-75, 77-80).
- E16 [déduit] `main()` agit pour l'essentiel comme un simple répartiteur : il importe les modules métier (adopt, coverage, describe, designation, evaluation, finish, flow, install, inventory, release, rules) et se limite, pour la plupart des commandes, à l'analyse des arguments, à la gestion commune des erreurs `Refused` et au formatage de sortie — à une exception près : pour `inventory` et `check` uniquement, `main()` porte lui-même la règle métier qui refuse un `--out` situé dans le projet analysé, alors que les autres commandes qui écrivent hors du projet (`describe`, `adopt`, `finish`) effectuent ce même contrôle à l'intérieur de leur propre module (specfactory/__main__.py:6, 82-183, 169-171 ; specfactory/describe.py:115, specfactory/adopt.py:79, specfactory/finish.py:50).
- E17 [déduit] Le code de sortie du processus n'est jamais explicitement fixé à une valeur autre que 0 ou 1 par `main()` lui-même ; un `sys.exit(str(why))` sur une exception `Refused` produit par ailleurs un code de sortie non nul, dépendant de l'interpréteur (code 1 pour un `sys.exit` avec message chaîne) (specfactory/__main__.py:87, 105, 115, 131, 139, 154, 163, et interprétation standard de `sys.exit`).

## Questions ouvertes

- Aucun `pyproject.toml` ni `setup.py` n'est présent à la racine du projet : rien ne prouve qu'un script console `specfactory` (autre que `python -m specfactory`) soit prévu comme point d'entrée installé.
- Pourquoi `json.dumps(..., indent=1)` est-il choisi systématiquement plutôt qu'une indentation plus lisible (2 ou 4) ? Aucun commentaire ou document ne le justifie.
- `flow` et `changelog start/release` ne retournent jamais 1 en l'absence d'exception `Refused`, contrairement à `rules check`, `changelog check`, `check`/`inventory` et `describe`/`adopt`/`finish` : le code ne permet pas de savoir si cette asymétrie est volontaire ou un oubli.
- `flow`, `changelog` et `rules` sont documentées en prose plutôt que par une ligne de commande complète comme les dix autres sous-commandes (README.md:10-19 contre 67-80) : rien dans le code ou le README ne confirme si ce traitement différent tient à leur effet sur le dépôt Git (`flow` écrit dans le dépôt, README.md:70) ou s'il s'agit simplement d'une documentation restée en retard sur le code.
