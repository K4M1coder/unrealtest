Après vérification du code (`project/specfactory/inventory.py:77-90` et `project/tests/test_inventory.py:65-70`), l'écart A1 est fondé : la commande `ls-files -z --cached --others --exclude-standard` ne renvoie pas que les fichiers suivis, elle ajoute aussi les fichiers non suivis mais non ignorés (`--others --exclude-standard`). L'exigence E1 est corrigée en conséquence ; le reste des exigences a été recontrôlé ligne par ligne sur `inventory.py`, `__main__.py` et `test_inventory.py` et n'appelle pas de changement.

```markdown
# Inventaire d'un projet

## Besoin
Avant de spécifier ou de faire évoluer un projet existant, l'outil doit d'abord savoir de quoi il est fait : quels fichiers le composent, à quoi ils servent (code, test, documentation, configuration, secret...), dans quel(s) langage(s) il est écrit, et comment on le construit ou on le teste. Cette étape d'inventaire doit rester strictement passive : elle lit le projet sans jamais l'exécuter ni y écrire quoi que ce soit, même si le projet contient des fichiers ou une configuration Git hostiles. Le résultat est un rapport JSON déterministe, utilisable comme base factuelle par les étapes suivantes (couverture, description de fonctionnalité, etc.).

## Exigences
- E1 [observé] `inventory.take(root)` liste, quand un dossier `.git` existe, les fichiers suivis par Git ainsi que les fichiers non suivis mais non ignorés (`ls-files -z --cached --others --exclude-standard`), et sinon parcourt récursivement le dossier du projet (specfactory/inventory.py:77-83 ; tests/test_inventory.py:65-70)
- E2 [observé] les dossiers générés ou récupérés (`.git`, `node_modules`, `.venv`, `__pycache__`, `dist`, `build`, etc.) sont exclus de l'inventaire (specfactory/inventory.py:11-12, 86 ; tests/test_inventory.py:48)
- E3 [observé] un lien ou une jonction qui mènerait hors du dossier du projet n'est jamais suivi ni lu (specfactory/inventory.py:86-90 ; tests/test_inventory.py:82-88)
- E4 [observé] chaque fichier est classé en exactement un type parmi secret, build, doc, test, source, config, other, selon son nom, son suffixe et son dossier (specfactory/inventory.py:93-108 ; tests/test_inventory.py:41-49)
- E5 [observé] un fichier est considéré comme un test s'il est dans un dossier `test(s)`/`__tests__`/`spec` ou si son nom commence par `test_` ou finit par `_test`/`tests`/`.test`/`.spec` (specfactory/inventory.py:104-107)
- E6 [observé] un fichier est reclassé en secret même si son nom ne le laissait pas penser, dès que son contenu contient une clé, un jeton, une valeur nommée (mot de passe, clé API...) entre guillemets, une adresse avec mot de passe, un jeton Bearer, ou (dans un fichier de réglages) une valeur nue (specfactory/inventory.py:119-149, 174 ; tests/test_inventory.py:95-110, 131-137)
- E7 [observé] le contenu d'un fichier classé secret n'est jamais inclus dans le rapport : son empreinte sha256 et son langage valent `None` (specfactory/inventory.py:176-178 ; tests/test_inventory.py:90-93)
- E8 [observé] chaque fichier non secret reçoit une empreinte sha256 de son contenu et, selon son suffixe, un langage reconnu (specfactory/inventory.py:103, 111-116, 176-178 ; tests/test_inventory.py:44-46)
- E9 [observé] le rapport contient un résumé du nombre de fichiers par langage détecté (specfactory/inventory.py:181-182, 187 ; tests/test_inventory.py:145)
- E10 [observé] les commandes de build et de test sont extraites des fichiers `package.json` (scripts `build`/`test`), `Cargo.toml` et `go.mod`, et seulement rapportées, jamais exécutées (specfactory/inventory.py:152-164 ; tests/test_inventory.py:50-53)
- E11 [observé] une erreur de lecture ou de format dans un `package.json` ne fait pas échouer l'inventaire : aucune commande n'est ajoutée pour ce fichier (specfactory/inventory.py:156-159)
- E12 [observé] le rapport indique la révision Git courante (`HEAD`) si le projet est un dépôt Git, sinon `None` (specfactory/inventory.py:183-185)
- E13 [observé] le rapport indique si Spec Kit est installé, par la présence d'un dossier `.specify` à la racine (specfactory/inventory.py:186 ; tests/test_inventory.py:61-63)
- E14 [observé] l'inventaire est déterministe et ne modifie aucun fichier du projet : deux appels successifs produisent le même JSON et l'état du dossier est inchangé (specfactory/inventory.py:1 ; tests/test_inventory.py:55-59)
- E15 [observé] Git est invoqué avec des options qui neutralisent les commandes qu'une configuration de dépôt hostile pourrait déclencher (fsmonitor, untrackedCache, hooksPath, protocole réseau), si bien qu'un `.git/config` piégé ne lance aucune commande (specfactory/inventory.py:65-74 ; tests/test_inventory.py:72-80)
- E16 [observé] la recherche de l'exécutable Git ignore le dossier courant et les entrées relatives de `PATH`, pour ne pas exécuter un faux `git` déposé par le projet lui-même (specfactory/inventory.py:40-52 ; tests/test_inventory.py:119-129)
- E17 [observé] la détection de secrets par contenu reste rapide (moins de 5 secondes) même sur un fichier construit pour piéger une recherche par motifs répétés (specfactory/inventory.py:27-36 ; tests/test_inventory.py:112-117)
- E18 [observé] en ligne de commande, `specfactory inventory <projet> --out <fichier>` écrit le rapport JSON dans `<fichier>` et affiche un résumé (nombre de fichiers, résumé par langage) ; l'exécution est refusée si `--out` pointe à l'intérieur du projet analysé (specfactory/__main__.py:169-183 ; tests/test_inventory.py:139-152)
- E19 [documenté] l'inventaire ne produit aucun horodatage, afin que le rapport dépende uniquement du contenu du projet (specfactory/inventory.py:1)

## Questions ouvertes
- La fonction `environment()` (specfactory/inventory.py:55-62) retire les variables `OP_*` et désactive le déverrouillage biométrique 1Password, mais n'est appelée nulle part dans inventory.py ni dans ses tests : son usage réel (peut-être par un autre module appelant `git()` autrement, ou du code mort) n'est pas déterminable ici.
- La limite exacte de taille ou de nombre de fichiers que l'inventaire peut traiter sur un très gros projet n'est pas spécifiée ni testée.
- Le comportement en cas de fichier illisible (permissions, encodage invalide autre que celui déjà géré par `read_bytes`/`decode('utf-8', 'replace')`) n'est pas couvert par les tests.
```
