# Audit du projet (2026-12-13)

Demandé par le titulaire. Rédigé par des agents Codex lancés par ACP, assemblé et relu par sondages par Claude.

| Document | Contenu |
| --- | --- |
| [FEATURES.md](FEATURES.md) | 140 fonctionnalités : état, utilité, priorité, tâche |
| [EVALUATION.md](EVALUATION.md) | une section par fonctionnalité : utilité, implémentation, état de l’art, défauts, corrections |
| [DEPENDANCES.md](DEPENDANCES.md), [sbom.json](sbom.json) | 87 composants, au format CycloneDX 1.5 (`python Scripts/agent/sbom.py`) |
| [SPEC.md](SPEC.md) | standard du projet, 18 tâches en 5 lots, matrice, questions au titulaire |
| [SPEC_DETAIL.md](SPEC_DETAIL.md) | par tâche, les corrections de chaque fonctionnalité, à cocher |

Les tâches `S-xxx` de la spec sont distinctes des tâches `T-xxx` du suivi (`docs/TASKS.md`).

## Réserves

- **Lecture seule.** Les auditeurs n’ont ni compilé ni lancé le jeu. « fait » signifie que le code existe, pas que
  le comportement est validé. Vérifié à part le même jour : compilation, 27 tests, visite de 13 biomes, un
  scénario clavier (marche, sprint, saut).
- **État de l’art** : surtout de mémoire, marqué « à vérifier ».
- **Priorités gonflées** : 51 fonctionnalités en P0. Ordre conseillé par Claude : S-001 (mesures de référence),
  S-002 (accès de développement), S-003 (plugins), puis la performance, avant tout nouveau contenu.
- **Licences** : presque toutes « à vérifier » ; aucune n’est écrite dans le projet.
- Seuls des sondages ont été relus : vérifier un constat dans le code avant d’agir.

## Constats à retenir

1. 60 images/s non atteintes au sol (environ 19 à 20 ms pour 16,7).
2. Les plugins Mover, ChaosMover et MoverExamples restent activés, alors que le critère C1 parle d’un seul système.
3. Un jeton Android File Server est versionné dans `Config/DefaultEngine.ini`, et l’exécution Python à distance
   est activée.
4. La météo, la faune visible, la végétation sous-marine, les grottes et la destruction manquent.
5. Plusieurs plugins activés n’ont aucune référence directe dans le code (voir `DEPENDANCES.md`).
6. Bateau, avion et hybride sont des prototypes ; le reste du parc de véhicules manque.
