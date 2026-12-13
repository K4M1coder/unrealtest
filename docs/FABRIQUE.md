# Usine agentique : backlog séparé du jeu (R57)

Stratégie (décision du titulaire, 2026-12-13) : construction par étapes, chacune répondant à une difficulté
réelle rencontrée sur le jeu, qui sert de banc d’essai. Les 32 lots du dossier externe
`SpecKit-Factory-Blueprint-2026-12-13` (dans `Downloads`, hors dépôt, non requis) sont une cible, pas un plan
à exécuter d’un bloc.

Règles : reproduire avant de corriger ; instrumenter le jeu réel plutôt qu’un modèle théorique ; garder les
preuves brutes dans `docs/preuves/` ; distinguer hypothèse, observation et conclusion ; relecture indépendante
des changements importants ; rien n’est « opérationnel » sans ses critères vérifiés.

## Étapes

| Étape | Contenu | État au 2026-12-13 |
|---|---|---|
| P0 | Identifiant par tâche | fait (`tasks.py`) |
| P1 | Preuve et réservation rattachées à une révision | preuve : refus si le code diffère ; réservation : révision notée. `Content/` non couvert ; commits pas encore liés à leur tâche |
| P2 | Réservations sans collision | partiel : non liées à une branche, rien n’oblige à réserver |
| P3 | Validation indépendante | à faire : revue par un autre agent exigée avant clôture |
| P4 | Tâche confiée à un agent par CLI ou ACP | essais manuels seulement |
| P5 | Reprise après arrêt forcé | essai à froid 4/10 (F11) ; arrêt en cours de tâche jamais provoqué |
| P6 | Relais entre fournisseurs | à faire |
| P7 | Compilation et tests Unreal | `verify.sh` sans scénarios, matériaux ni LFS, et sans journal brut conservé |
| P8 à P12 | Parallèle, recherche, endurance 24 h, 72 h, 7 jours | à faire |

## Cible demandée (R66 à R68)

Usine multi-agent, multi-fournisseur et autonome. Ordre proposé, chaque tranche essayée sur un projet d’essai :

1. T146 : règles de départ (DDD, SDD, TDD, SOLID, KISS, DRY, SMART, PDCA) et ce que l’usine vérifie vraiment.
2. T147 : une branche et un `git worktree` par agent, rebase, fusion.
3. T148 : changelog (Keep a Changelog) et version sémantique.
4. T149 : boucle autonome PDCA (spécifier, réaliser, relire par un autre fournisseur, corriger) avec limites.

Ce qui ne se vérifie pas automatiquement (SOLID, KISS, DDD) passe par la relecture indépendante et le dit.

## Enseignements

- T110 : le défaut annoncé n’existait pas. Reproduire sous un autre angle a évité une correction inutile.
