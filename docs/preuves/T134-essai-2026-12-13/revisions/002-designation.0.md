I have what I need. Here's the spec.

```markdown
# Choix des fichiers transmis aux agents (files, allow, deny)

## Besoin
Avant de lancer un agent sur un projet, l'utilisateur doit pouvoir décider précisément quels fichiers
cet agent recevra. La fonctionnalité fait lire cette décision dans deux fichiers tenus par le projet
lui-même (jamais par une copie entre les mains de l'agent) : une liste de motifs de chemins
(`specfactory.files`) et un journal de décisions explicites au cas par cas
(`specfactory.decisions.json`). Elle détecte aussi, par le nom et par le contenu, les fichiers qui
ressemblent à des secrets, les retient par défaut, et montre un extrait masqué pour que l'utilisateur
puisse juger sans que la valeur secrète elle-même ne quitte jamais le projet. Un fichier de code resté
hors de la liste est signalé comme une anomalie plutôt que silencieusement ignoré.

## Exigences
- E1 [observé] Sans fichier `specfactory.files` à la racine du projet, `patterns()` refuse et rien n'est copié (specfactory/designation.py:33-35 ; tests/test_designation.py:53-57).
- E2 [observé] Un motif absolu (commence par `/`), une lettre de lecteur Windows (`X:`) ou un segment `..` dans la liste est refusé (specfactory/designation.py:41-42 ; tests/test_designation.py:54-55).
- E3 [observé] Les lignes vides et celles commençant par `#` sont ignorées ; les antislashs sont normalisés en `/` (specfactory/designation.py:37-39 ; tests/test_designation.py:59-60).
- E4 [observé] Dans un motif, `*` ne traverse pas de dossier, `**/` vaut pour n'importe quelle profondeur de dossiers, `**` vaut pour tout, `?` vaut pour un caractère, et un motif terminé par `/` vaut pour tout son contenu (specfactory/designation.py:47-51 ; tests/test_designation.py:45-51).
- E5 [observé] `propose()` écrit une première liste (un chemin par ligne) à partir des fichiers de type source, test, build, config, des documents `.md`/`.txt`/`.json`, et de `.gitignore` ; elle échoue si le fichier existe déjà, pour ne jamais être remplacée (specfactory/designation.py:58-75 ; tests/test_designation.py:62-68).
- E6 [observé] `decide()` refuse d'enregistrer une décision sur un fichier qui n'appartient pas à l'inventaire du projet ou qui est l'un des fichiers de désignation eux-mêmes (specfactory/designation.py:93-94 ; tests/test_designation.py:109-111).
- E7 [observé] Chaque décision (`allow`/`deny`, avec sa raison) est associée à l'empreinte SHA-256 du fichier au moment de la décision ; si le contenu change ensuite, la décision ne s'applique plus et le fichier redevient un cas (specfactory/designation.py:89-96,149-151 ; tests/test_designation.py:92-97).
- E8 [observé] Autoriser (`allow=True`) un fichier qui n'est pas encore désigné l'ajoute automatiquement à `specfactory.files` (specfactory/designation.py:99-103 ; tests/test_designation.py:104-107).
- E9 [observé] Un fichier de type `secret` (détecté par nom ou par contenu via `inventory.kind_of`/`holds_secret`) n'est copié que s'il a reçu une autorisation explicite et à jour ; sinon il est retenu (`withheld`) (specfactory/designation.py:146-159 ; tests/test_designation.py:99-102).
- E10 [observé] Un fichier désigné mais détecté comme secret, non autorisé, devient un « cas » de raison `détection`, avec un extrait de ligne masqué plutôt que la valeur brute (specfactory/designation.py:159-160 ; tests/test_designation.py:78-83).
- E11 [observé] Un fichier de code non désigné (hors liste) devient un cas de raison `non désigné` ; son extrait n'est fourni que s'il est aussi détecté comme secret (specfactory/designation.py:161-162 ; tests/test_designation.py:72-76).
- E12 [observé] Le masquage remplace toute valeur donnée (après `=`, ou après `:` précédé d'un mot annonciateur) et tout texte entre guillemets par une forme du type `‹8 car.›`, sauf les mots-clés qui nomment un secret sans en être un (specfactory/designation.py:17,21,110-123 ; tests/test_designation.py:85-90,186-217).
- E13 [observé] `select()` exclut toujours les fichiers de désignation eux-mêmes (`specfactory.files`, `specfactory.decisions.json`) et tout chemin commençant par un préfixe de `exclude` (specfactory/designation.py:147).
- E14 [observé] `copy()` ne recrée dans la copie que les fichiers retenus par `select()`, en respectant leur chemin relatif (specfactory/designation.py:168-176 ; tests/test_designation.py:126-133).
- E15 [observé] `problems()` fait échouer la commande (ajoute un message) si un cas porte sur un fichier de code, qu'il soit retenu pour détection ou pour absence de désignation (specfactory/designation.py:179-182 ; tests/test_designation.py:133).
- E16 [observé] Une modification (par un correctif d'agent) de `specfactory.files` ou `specfactory.decisions.json` est signalée comme un problème, empêchant un agent d'élargir lui-même ce qu'il reçoit (specfactory/finish.py:74-75 ; tests/test_designation.py:135-139).
- E17 [documenté] L'argument `--without-docs` (ou `with_docs=False`) exclut de la copie les fichiers désignés de type `doc`, même s'ils sont dans la liste (specfactory/designation.py:163 ; README.md:17,49).
- E18 [déduit] Les sous-commandes `files`, `cases`, `allow`, `deny` du CLI exposent respectivement `propose()`, l'évaluation des cas, et `decide()` avec `allow=True`/`False` (specfactory/__main__.py:54-64,92-106).

## Questions ouvertes
- `select()` peut faire figurer un même fichier à la fois dans `withheld` et dans `cases` (secret, non désigné, de type code) : le code ne dit pas si ce doublon est voulu pour l'affichage à l'utilisateur ou un effet de bord de l'ordre des conditions (specfactory/designation.py:157-162).
- Rien dans `designation.py` ou `test_designation.py` ne précise la valeur ou la provenance attendue de `exclude` en usage réel (quels préfixes un appelant passe, et pourquoi) ; seul `--exclude` du CLI dit qu'il s'agit d'un « path prefix left out of the copy » (specfactory/__main__.py:33).
- Aucun test de `test_designation.py` n'exerce `with_docs=False` ; son comportement n'est garanti que par la lecture du code et par le README.
```
