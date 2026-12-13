# Spec : framework d’adoption de projets existants avec Spec Kit (R61)

## Besoin (titulaire, 2026-12-13)
Un framework qui installe Spec Kit dans un projet existant, le rétro-ingénie complètement pour produire tous
les documents Spec Kit, puis termine l’implémentation si elle ne l’est pas, ou ajoute des nouveautés par de
nouvelles spécifications.

Il est **exportable** : hors de ce projet, il sert à démarrer un projet neuf ou à s’intégrer dans un projet
existant.

## Portabilité
- Tout tient dans le dossier `factory/`, qui ne lit rien du reste de ce dépôt ; le copier suffit à l’exporter.
- Deux entrées : `new` (projet neuf : Spec Kit, constitution de départ, contrôles) et `adopt` (existant : étapes
  ci-dessous).
- Ce qui est propre à un projet (commandes de build et de test, moteur, chemins interdits) vit dans un profil
  que le projet possède, jamais dans le framework.
- Python seul pour la partie déterministe, sans paquet à installer ; Windows et Linux.
- Essai obligatoire : copie du dossier hors du dépôt, puis inventaire d’un projet étranger.
- L’installation n’écrase aucun fichier existant du projet hôte ; elle se désinstalle en retirant ce qu’elle
  a listé avoir ajouté.

## Résultat attendu
`.specify/memory/constitution.md`, et par fonctionnalité `specs/NNN-nom/` : `spec.md`, `plan.md`, `tasks.md`,
`research.md`, `data-model.md`, `contracts/`, `quickstart.md`, `checklists/` (les fichiers sans objet le disent).

## Déroulement

| Étape | Qui | Produit | Contrôle pour passer |
|---|---|---|---|
| 0. Mise à l’abri | script | copie ou worktree de travail | le code d’origine n’est jamais modifié pendant la rétro-ingénierie |
| 1. Inventaire | script | fichiers, langages, commandes de build et de test, historique, documents, suivis | rejouable : deux passages donnent le même résultat |
| 2. Faits | agents | fonctionnalités trouvées, chacune avec ses preuves (`fichier:ligne`, test, commit, document) | toute preuve citée existe |
| 3. Constitution | agent | règles observées dans le code et les consignes | chaque règle cite sa source |
| 4. Spécifications | agents, une fonctionnalité chacun | documents ci-dessus, décrivant l’existant | chaque exigence marquée : observée, documentée, déduite ou inconnue |
| 5. Couverture | script | matrice fonctionnalités ↔ fichiers ↔ tests | tout fichier source est couvert ou listé comme non couvert |
| 6. Vérité des tâches | script puis agent | `tasks.md` : `[x]` seulement avec fichiers présents et vérification réussie | aucune tâche cochée sans preuve |
| 7. Revue | agent d’un autre fournisseur | écarts et contradictions | aucun écart bloquant |
| 8. Achèvement | agents | tâches restantes implémentées (`converge`, `implement`) | build et tests du projet verts |
| 9. Nouveautés | cycle Spec Kit normal | nouvelles `specs/NNN-*` | mêmes contrôles |

Les étapes 1, 5 et 6 et tous les contrôles sont du code déterministe : un agent ne valide pas son propre travail.
Les limites (dépense, réseau, chemins écrits, nombre de boucles) sont fixées avant de lancer.

## Différence avec les outils existants
Les rapports externes décrivent surtout le cycle d’une nouveauté. Pour l’existant, ils citent `speckit-baseline`
et les extensions Brownfield et BrownKit : à examiner avant d’écrire ce qu’elles font déjà. La couverture et la
vérité des tâches (étapes 5 et 6) sont ce que ce framework doit garantir lui-même.

## Terrains d’essai
1. Ce projet : ses demandes R1 à R61 et son suivi servent de réponse attendue (mesurer ce qui est retrouvé, ce
   qui manque et ce qui est inventé). La première passe se fait sans donner `docs/` aux agents.
2. Un second projet, peu documenté et sans Unreal, pour ne pas construire un outil sur mesure (à choisir).

## Outils constatés sur la machine (2026-12-13)
`specify` 0.14.4, `uv`, Node et Git présents ; `acpx` absent. Une version récente de Spec Kit peut s’essayer
avec `uvx`, sans remplacer celle installée. Extensions et serveurs MCP tiers : relecture du code avant
installation.

## Première tranche
Inventaire et contrôle de couverture (étapes 1 et 5), testés, sans agent. Puis étapes 2 et 4 sur une seule
fonctionnalité de ce projet, et comparaison avec la réponse attendue.

## À décider plus tard
Dépôt à part (`git subtree split` sur `factory/`) quand le titulaire le souhaite, licence, machine isolée pour
l’exécution autonome, fournisseurs de relecture.
