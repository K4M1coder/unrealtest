# Changelog Keep a Changelog / SemVer

## Besoin
Cette fonctionnalité permet à un projet de tenir un historique de versions conforme aux conventions Keep a
Changelog et Semantic Versioning, sans avoir à calculer soi-même le numéro de version suivant. Elle offre trois
étapes accessibles en ligne de commande (`changelog start|check|release CHEMIN`) : créer un `CHANGELOG.md` initial
sans jamais écraser un fichier existant, vérifier que le changelog et le fichier `VERSION` sont cohérents avec le
format attendu, puis publier la section « Unreleased » en lui donnant un numéro de version et une date, le numéro
se déduisant automatiquement du type de changements listés (ajout, correction ou suppression).

## Exigences
- E1 [observé] `changelog start CHEMIN` crée `CHANGELOG.md` avec un en-tête Keep a Changelog et une section
  `## [Unreleased]` vide, et refuse si le fichier existe déjà (specfactory/release.py:72-78, tests/test_release.py:76-81).
- E2 [observé] `changelog check CHEMIN` signale `CHANGELOG.md absent` si le fichier n'existe pas
  (specfactory/release.py:43-45, tests/test_release.py:42).
- E3 [observé] `check` signale « section « Unreleased » absente » si la première rubrique n'est pas `Unreleased`
  (ou `Non publié` en français) (specfactory/release.py:9,48-49, tests/test_release.py:43).
- E4 [observé] `check` signale « rubrique inconnue : X » pour tout sous-titre `###` qui n'appartient pas à la
  liste reconnue (`Added`/`Ajouté`, `Changed`/`Modifié`, `Deprecated`/`Déprécié`, `Removed`/`Supprimé`,
  `Fixed`/`Corrigé`, `Security`/`Sécurité`) (specfactory/release.py:11-12,51, tests/test_release.py:46).
- E5 [observé] `check` signale « version non sémantique : X » si le titre d'une section publiée ne respecte pas le
  format SemVer `MAJOR.MINOR.PATCH` (chiffres sans zéro en tête, sauf 0 seul) (specfactory/release.py:14,54-57,
  tests/test_release.py:44).
- E6 [observé] `check` signale « date absente ou fausse : X » si la date accolée au titre (après ` - `) n'est pas
  une date ISO valide (specfactory/release.py:13,58-61, tests/test_release.py:45).
- E7 [observé] `check` signale « versions dans le désordre : X » si une version publiée n'est pas strictement
  inférieure à la précédente listée au-dessus d'elle (specfactory/release.py:62-64, tests/test_release.py:47).
- E8 [observé] `check` signale « VERSION (A) ne correspond pas au changelog (B) » si le fichier `VERSION` du projet
  ne correspond pas à la première version publiée du changelog (specfactory/release.py:66-68,
  tests/test_release.py:48).
- E9 [observé] `changelog release CHEMIN` refuse de publier (lève `Refused`, agrégeant les problèmes avec « ; ») si
  `check` a relevé au moins un problème (specfactory/release.py:83-85).
- E10 [observé] `release` refuse avec « rien à publier » si la section `Unreleased` ne contient aucune sous-rubrique
  reconnue ou aucune ligne de liste (specfactory/release.py:89-91, tests/test_release.py:70-74), et dans ce cas ne
  modifie ni `CHANGELOG.md` ni `VERSION` (tests/test_release.py:74).
- E11 [observé] Le numéro de version suivant se déduit du poids maximal des rubriques non publiées : `Fixed`/
  `Corrigé`/`Security`/`Sécurité` incrémente le correctif (PATCH), `Added`/`Ajouté`/`Changed`/`Modifié`/
  `Deprecated`/`Déprécié` incrémente le mineur (MINOR, remet PATCH à 0), `Removed`/`Supprimé` incrémente le majeur
  (MAJOR, remet MINOR et PATCH à 0) (specfactory/release.py:10-12,92-99, tests/test_release.py:51-56).
- E12 [observé] Avant la version 1.0.0 (MAJOR = 0), une suppression (`Removed`) incrémente le mineur au lieu du
  majeur (specfactory/release.py:94, tests/test_release.py:58-60).
- E13 [observé] `release` insère la nouvelle section juste après l'en-tête `## [Unreleased]`, avec le format
  `## [X.Y.Z] - AAAA-MM-JJ`, puis laisse une section `## [Unreleased]` vide au-dessus pour les prochains
  changements (specfactory/release.py:100-103, tests/test_release.py:62-68).
- E14 [observé] `release` écrit le numéro de version publié (suivi d'un saut de ligne) dans le fichier `VERSION` du
  projet et retourne ce numéro (specfactory/release.py:104-105, tests/test_release.py:56,65).
- E15 [observé] Après un `release`, `check` ne relève plus aucun problème sur le changelog résultant
  (tests/test_release.py:68).
- E16 [observé] Tous les chemins (`CHANGELOG.md`, `VERSION`) sont résolus à l'intérieur du dossier du projet ; si la
  résolution mènerait hors du projet, l'opération est refusée (specfactory/release.py:23-28).
- E17 [documenté] La commande CLI `python -m specfactory changelog start|check|release CHEMIN` expose ces trois
  étapes ; `check` rend le code de sortie 1 s'il relève des problèmes, 0 sinon (specfactory/__main__.py:73-74,
  120-133, README.md:73-75).
- E18 [déduit] Les en-têtes et le texte d'état (« Non publié », noms de rubriques) sont acceptés aussi bien en
  anglais qu'en français, ce qui laisse supposer un usage destiné à des projets francophones ou bilingues, déduit
  de la double liste de constantes `UNRELEASED` et `HEADINGS` (specfactory/release.py:9,11-12).

## Questions ouvertes
- Que se passe-t-il si plusieurs sections portent exactement le même numéro de version (égalité, pas seulement
  désordre) ? Le test ne couvre que le cas `>=` (specfactory/release.py:63), donc une égalité est aussi signalée,
  mais aucun message distinct n'existe pour ce cas précis.
- Le format accepté pour la date est-il strictement `AAAA-MM-JJ`, ou d'autres formats ISO 8601 (avec heure, par
  exemple) passeraient-ils `datetime.date.fromisoformat` ? Le code ne le précise pas au-delà de l'appel direct
  (specfactory/release.py:59).
- Que se passe-t-il si `VERSION` existe mais que le changelog n'a aucune version publiée (seulement
  `Unreleased`) ? La condition `released and ...` (specfactory/release.py:67) semble alors ne rien vérifier, sans
  qu'un test ne le confirme explicitement.
