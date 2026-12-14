Voici la spécification corrigée.

```markdown
# Changelog Keep a Changelog / SemVer

## Besoin
Cette fonctionnalité permet à un projet de tenir un historique de versions conforme aux conventions Keep a
Changelog et Semantic Versioning, sans avoir à calculer soi-même le numéro de version suivant. Elle offre trois
étapes en ligne de commande (`changelog start|check|release CHEMIN`) : créer un `CHANGELOG.md` initial sans
jamais écraser un fichier existant, repérer certains écarts entre le changelog et le fichier `VERSION` par
rapport au format attendu, puis publier la section « Unreleased » en lui donnant un numéro de version et une
date, ce numéro se déduisant automatiquement du type de changements listés (ajout, correction ou suppression).
Le contrôle effectué par `check` reste un contrôle ciblé sur les rubriques `##`/`###` qu'il reconnaît : il ne
relit pas l'intégralité de la mise en forme Keep a Changelog (voir E11 à E13 et E19 ci-dessous).

## Exigences
- E1 [observé] `changelog start CHEMIN` crée `CHANGELOG.md` avec un en-tête Keep a Changelog et une section
  `## [Unreleased]` vide, et refuse si le fichier existe déjà (specfactory/release.py:72-78, tests/test_release.py:76-81).
- E2 [observé] `changelog check CHEMIN` signale `CHANGELOG.md absent` si le fichier n'existe pas
  (specfactory/release.py:43-45, tests/test_release.py:42).
- E3 [observé] `check` signale « section « Unreleased » absente » si la première rubrique `##` du fichier n'est pas
  `Unreleased` (ou `Non publié` en français) (specfactory/release.py:9,48-49, tests/test_release.py:43).
- E4 [observé] `check` signale « rubrique inconnue : X » pour tout sous-titre `### X` (avec au moins un caractère
  après les dièses) qui n'appartient pas à la liste reconnue (`Added`/`Ajouté`, `Changed`/`Modifié`,
  `Deprecated`/`Déprécié`, `Removed`/`Supprimé`, `Fixed`/`Corrigé`, `Security`/`Sécurité`)
  (specfactory/release.py:11-12,51, tests/test_release.py:46).
- E5 [observé] Un sous-titre `###` sans texte après les dièses (par ex. `###` seul, ou suivi uniquement
  d'espaces) ne correspond pas à l'expression régulière utilisée (`^### +(.+?) *$`, qui exige au moins un
  caractère) : il n'est donc jamais signalé comme « rubrique inconnue », ni pris en compte ailleurs
  (specfactory/release.py:51).
- E6 [observé] Toute ligne de titre `##` qui ne correspond pas exactement au motif attendu (`## [Titre]` ou
  `## [Titre] - date`, cf. `SECTION`) n'est pas reconnue comme une rubrique : son contenu est simplement absorbé
  dans le corps de la rubrique précédente, sans qu'aucun problème ne soit signalé par `check`
  (specfactory/release.py:13,35-39,47,50-51).
- E7 [observé] `check` n'examine jamais la présence ni le contenu de l'en-tête global du fichier (titre
  `# Changelog`, mention des formats Keep a Changelog / SemVer écrite par `start`) : seules les rubriques `##` et
  leurs sous-titres `###` sont analysées (specfactory/release.py:15-20,42-69).
- E8 [observé] `check` signale « version non sémantique : X » si le titre d'une section publiée ne respecte pas
  exactement le format `MAJOR.MINOR.PATCH` (chiffres sans zéro en tête, sauf 0 seul), testé par correspondance
  intégrale (`fullmatch`) (specfactory/release.py:14,54-57, tests/test_release.py:44).
- E9 [observé] Un suffixe de prérelease ou de métadonnées de build pourtant valide en SemVer (par ex.
  `1.2.3-rc.1`, `1.2.3+build.5`) ne passe pas le `fullmatch` de la regex `VERSION` (qui ne décrit que
  `MAJOR.MINOR.PATCH`) et est donc rejeté comme « version non sémantique » (specfactory/release.py:14,54-57).
- E10 [observé] `check` signale « date absente ou fausse : X » si la date accolée au titre (après ` - `) n'est pas
  une date valide pour `datetime.date.fromisoformat` (specfactory/release.py:13,58-61, tests/test_release.py:45).
- E11 [observé] `check` signale « versions dans le désordre : X » si une version publiée n'est pas strictement
  inférieure à la précédente listée au-dessus d'elle dans le fichier (y compris en cas d'égalité stricte, auquel
  cas le même message est utilisé) (specfactory/release.py:62-64, tests/test_release.py:47).
- E12 [observé] `check` signale « VERSION (A) ne correspond pas au changelog (B) » uniquement si le fichier
  `VERSION` existe ET qu'au moins une version est déjà publiée dans le changelog, et que la valeur de `VERSION` ne
  correspond pas à la première version publiée (specfactory/release.py:66-68, tests/test_release.py:48).
- E13 [observé] Si le fichier `VERSION` est absent, ou si le changelog ne contient encore aucune version publiée
  (seulement `Unreleased`), `check` ne fait aucune comparaison et ne signale donc aucun problème, quelle que soit
  la valeur du fichier `VERSION` (specfactory/release.py:66-67). Dans ce cas, `release` calcule la première
  version à partir de `(0, 0, 0)` puisqu'il n'y a pas de section plus ancienne (specfactory/release.py:92), et
  écrit cette version dans `VERSION`, remplaçant au passage une éventuelle valeur antérieure différente
  (specfactory/release.py:104).
- E14 [observé] `check` n'examine que la première rubrique `##` du fichier pour la règle « doit être Unreleased »
  (specfactory/release.py:48) : une seconde rubrique `## [Unreleased]` présente plus bas dans le fichier n'est pas
  détectée comme un problème. `release` ne traite toujours que la première rubrique trouvée (`sections(text)[0]`,
  specfactory/release.py:88), si bien qu'une telle rubrique additionnelle reste inchangée et non publiée, sans
  qu'aucune erreur ne soit levée (specfactory/release.py:48-53,88).
- E15 [observé] `changelog release CHEMIN` refuse de publier (lève `Refused`, agrégeant les problèmes avec « ; »)
  si `check` a relevé au moins un problème (specfactory/release.py:83-85).
- E16 [observé] `release` refuse avec « rien à publier » si la section `Unreleased` ne contient aucune sous-rubrique
  reconnue ou aucune ligne de liste (specfactory/release.py:89-91, tests/test_release.py:70-74), et dans ce cas ne
  modifie ni `CHANGELOG.md` ni `VERSION` (tests/test_release.py:74).
- E17 [observé] Le numéro de version suivant se déduit du poids maximal des rubriques non publiées : `Fixed`/
  `Corrigé`/`Security`/`Sécurité` incrémente le correctif (PATCH), `Added`/`Ajouté`/`Changed`/`Modifié`/
  `Deprecated`/`Déprécié` incrémente le mineur (MINOR, remet PATCH à 0), `Removed`/`Supprimé` incrémente le majeur
  (MAJOR, remet MINOR et PATCH à 0) (specfactory/release.py:10-12,92-99, tests/test_release.py:51-56).
- E18 [observé] Avant la version 1.0.0 (MAJOR = 0), une suppression (`Removed`) incrémente le mineur au lieu du
  majeur (specfactory/release.py:94, tests/test_release.py:58-60).
- E19 [observé] `release` insère la nouvelle section juste après l'en-tête `## [Unreleased]`, avec le format
  `## [X.Y.Z] - AAAA-MM-JJ`, puis laisse une section `## [Unreleased]` vide au-dessus pour les prochains
  changements (specfactory/release.py:100-103, tests/test_release.py:62-68).
- E20 [observé] `release` écrit le numéro de version publié (suivi d'un saut de ligne) dans le fichier `VERSION` du
  projet et retourne ce numéro (specfactory/release.py:104-105, tests/test_release.py:56,65).
- E21 [observé] Après un `release`, `check` ne relève plus aucun problème sur le changelog résultant
  (tests/test_release.py:68).
- E22 [observé] Tous les chemins (`CHANGELOG.md`, `VERSION`) sont résolus à l'intérieur du dossier du projet ; si la
  résolution mènerait hors du projet, l'opération est refusée (specfactory/release.py:23-28).
- E23 [documenté] La commande CLI `python -m specfactory changelog start|check|release CHEMIN` expose ces trois
  étapes ; `check` rend le code de sortie 1 s'il relève des problèmes, 0 sinon (specfactory/__main__.py:73-74,
  120-133, README.md:73-75).
- E24 [déduit] Les en-têtes et le texte d'état (« Non publié », noms de rubriques) sont acceptés aussi bien en
  anglais qu'en français, ce qui laisse supposer un usage destiné à des projets francophones ou bilingues, déduit
  de la double liste de constantes `UNRELEASED` et `HEADINGS` (specfactory/release.py:9,11-12).

## Questions ouvertes
- Le format accepté pour la date est-il strictement `AAAA-MM-JJ`, ou d'autres formats ISO 8601 (avec heure, par
  exemple) passeraient-ils `datetime.date.fromisoformat` ? Le code ne le précise pas au-delà de l'appel direct
  (specfactory/release.py:59).
- Le silence de `check` quand `VERSION` est absent, ou qu'aucune version n'est encore publiée (E13), est-il un
  choix délibéré (par exemple pour ne pas gêner un tout premier `release`) ou une lacune de la vérification ? Le
  code ne permet pas de trancher entre les deux.
- L'absence de contrôle de l'en-tête global Keep a Changelog et des lignes `##` mal formées (E6, E7), ainsi que
  l'absence de détection des rubriques `Unreleased` dupliquées (E14), sont-elles acceptées comme limites connues
  de `check`, ou des évolutions futures sont-elles prévues pour les couvrir ? Rien dans le code ou les tests ne
  l'indique.
```
