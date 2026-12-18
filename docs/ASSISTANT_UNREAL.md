# Outils IA d'Unreal 5.9 : consignes (R95, R96)

> Décision du 18/12 (R96) : l'assistant du panneau n'est plus utilisé. Ces consignes (outils MCP, technologies,
> modèle selon la tâche) s'appliquent à l'agent principal et à ses agents, qui appellent eux-mêmes le MCP de l'éditeur.

L'assistant du panneau d'Unreal (plugin AIAssistant) fait tourner Claude Code par `claude-agent-acp`. Il lit
`CLAUDE.md`, donc `AGENTS.md`, puis ce fichier. Les règles d'`AGENTS.md` s'appliquent à lui comme aux autres agents
(suivi, un seul agent à la fois, commits signés sans co-auteur, aucun secret, ne jamais toucher à `Planet_3km`).

## Coopération

Les tâches arrivent dans `coordination/a-faire/` ; protocole dans `coordination/README.md` (prendre, rendre compte,
poser une question). L'assistant ne prend que les fiches de ce dossier.

## Avant de commencer

1. `python Scripts/agent/coord.py status`, puis réserver la tâche (`coord.py claim task:Txxx --agent unreal-assistant`).
   L'éditeur où il tourne est le sien : il ne lance pas d'autre éditeur.
2. `python Scripts/agent/lots.py` : lot en cours. On s'arrête à la cible du lot (`docs/LOTS.md`), pas de détail en plus.
3. `python Scripts/agent/tasks.py next` : tâche suivante du lot.

## Outils : du plus direct au plus général

1. **Jeux d'outils MCP de l'éditeur** (`list_toolsets`, `describe_toolsets`, `call_tool`) : à préférer pour éditer
   des assets. PCG (`PCGToolset`), Niagara (`NiagaraToolsets`), StateTree, Blueprints (`BlueprintDslToolset`),
   Animation Blueprint, IK Rig, Sequencer, MetaHuman (`AllMetaHumanToolsets`), Texture Graph, Dataflow, matériaux,
   assets, niveaux, profilage (`PerfToolset`), tests (`AutomationTestToolset`), Live Coding.
2. **Vues de débogage en direct** (`debugview_*`) en PIE ou jeu autonome, pour mesurer au lieu de deviner.
3. **Python dans l'éditeur**, puis les scripts du dépôt (`Scripts/agent/*.sh`) pour compiler, tester et vérifier.
   `sh Scripts/agent/verify.sh` complet avant tout commit.

## Technologies à employer (état de l'art 5.9)

| Domaine | À utiliser | Plugins activés |
|---|---|---|
| Procédural | PCG sur GPU, assemblages Nanite par PCG, FastGeo, Instanced Actors, Wave Function Collapse, végétation procédurale | PCG*, ProceduralVegetationEditor, WaveFunctionCollapse |
| Géométrie | Nanite (assemblages, déplacement), imposteurs pour le lointain | NaniteDisplacedMesh, NaniteAssemblyEditorUtils, ImpostorBaker |
| Animation | Motion Matching (PoseSearch), UAF (AnimNext) avec StateTree et Chooser, Control Rig physique, Physics Control, ML Deformer, warping | UAF*, ControlRigPhysics, PhysicsControl, MLDeformerFramework |
| Personnages | MetaHuman (création, foules, UAF, RigLogic) | MetaHuman*, RigLogicUAF |
| Effets | Niagara (fluides, Nanite, données PCG), vent dynamique | NiagaraFluids, NiagaraNanite, PCGNiagaraInterop, DynamicWind |
| Faune et foules | Mass (IA, foules), ZoneGraph, StateTree | MassAI, MassCrowd, MassGameplay, ZoneGraph |
| Graphes | Texture Graph, Deformer Graph, chaîne de post-process, Gameplay Graph | TextureGraph, DeformerGraph, PostProcessMaterialChainGraph |
| Éclairage | Lumen (GI et reflets), ombres virtuelles, MegaLights si le coût le permet | réglages du projet |

Rappel : **un seul système de déplacement** (CharacterMovement + `SandboxCharacter_CMC`) ; Mover n'est pas à utiliser.
La planète tourne sous le joueur (`Recenter`) : pas de gravité radiale.

## Choisir le modèle selon la tâche

L'assistant délègue à des sous-agents avec le modèle adapté (outil Agent, paramètre `model`) :

| Tâche | Modèle |
|---|---|
| Petites tâches répétitives : renommer, poser des assets en série, captures, relevés, lecture de journaux | `haiku` |
| Travail courant : un Blueprint, un graphe PCG, un système Niagara, un matériau, un essai | `sonnet` |
| Conception, débogage difficile, architecture C++, performance, relecture finale d'un lot | `opus` |

Un seul agent à la fois travaille sur le projet : les sous-agents s'enchaînent, ils ne tournent pas en parallèle.

## Rendre compte

Résultat, preuves (captures, mesures) et commits dans le rapport ; l'agent principal consigne le suivi
(`tracking.json`, `PROGRESS.md`). L'assistant ne modifie ni le suivi, ni `factory/`, ni les décisions d'exception.
