# Guide pour les agents

Projet Unreal Engine 5.9 : planète procédurale réaliste et explorable (`UnrealMCPTest.uproject`).

## Reprendre le travail (dans cet ordre)

1. Lire `docs/PROGRESS.md`, section **Reprendre ici**.
2. `python Scripts/agent/tasks.py next` (tâche en cours, sinon les suivantes).
   Puis `python Scripts/agent/lots.py` : lot en cours et niveau visé par critère (`docs/LOTS.md`). Ne pas
   pousser une fonction au-delà de la cible du lot en cours.
3. Lire `docs/CAHIER_DES_CHARGES.md` (demandes, fonctionnalités) et `docs/CRITERIA.md` (succès).
4. Vérifier l'état réel (`git status`, compilation) avant de se fier au journal.

**Plusieurs agents ou reprise d’un travail interrompu** : `python Scripts/agent/coord.py status` avant tout,
puis `coord.py handoff <tâche>` ; réserver tâche et éditeur (voir `docs/INGENIERIE.md`, section 6).

Avant de coder : lire `docs/INGENIERIE.md` (spec, domaine, test, branches, versions).

## Règles de suivi (obligatoires)

- Source unique : `docs/tracking.json`, modifiée par `Scripts/agent/tasks.py` (aide : `--help`).
  `docs/TASKS.md` et `docs/CRITERIA.md` sont générés : ne pas les éditer.
- `start` avant de travailler ; `done --proof` seulement après une vérification réelle (compilation, PIE, capture).
- `score <critère> <0-3> --proof` dès qu'un critère change ; `block --why` si bloqué.
- Nouvelle demande : un numéro dans le cahier des charges, puis critères et tâches.
- **La documentation change dans le même commit que le code** (R108) : spec concernée, journal ou `CHANGELOG.md`.
  `tasks.py commits` refuse un commit de code, de réglage ou de contenu sans fichier de `docs/`.
- **Chaque demande du titulaire met à jour les specs et les règles** (R109), sans attendre qu'il le redise : demande au
  registre, exigence au cahier, spec, et ce fichier si la demande change une règle.
- **Décisions et impacts** (R130) : un choix qui engage la suite a sa ligne dans `docs/DECISIONS.md`. Avant de déposer un changement du jeu,
  `python Scripts/agent/impact.py` donne les systèmes touchés, ceux en aval et les relevés à faire ; comparer avant et après (images, essais, ms par image) et
  écrire dans la preuve ce qui a été mesuré et ce qui ne l'a pas été. Une régression se corrige à sa cause, sans exception locale qui casserait la génération.
- Après chaque étape significative : entrée datée au journal, **Reprendre ici** réécrit, `tasks.py check`.
- Les sous-agents ne modifient pas ces fichiers : l'agent principal consigne leur résultat.
- Cadre indépendant du fournisseur (Anthropic, OpenAI, Google, Qwen ou autre) et de l'outil : tout passe par
  des fichiers du dépôt et des scripts en ligne de commande. Rien d'indispensable ne vit dans la mémoire,
  les compétences ou les réglages d'un seul outil ; ceux-ci ne font que renvoyer vers `docs/`.
- Procédures réutilisables : `docs/procedures/`. Points d'entrée : `AGENTS.md` (lu aussi via `CLAUDE.md`,
  `GEMINI.md`, `QWEN.md`).

- Messages de commit et de PR : aucune note de co-auteur ni mention d’outil (`Co-Authored-By`, `Generated with`…).

## Exigences de l'utilisateur

Voir `docs/CRITERIA.md`. Ajouts du 2026-12-12 : rendu type Unrecord ; environnements riches type The Forest,
GTA 6, Star Citizen « Genesis » ; déplacements type Apex plus escalade, nage sous-marine et EVA en orbite.

**La cible : des planètes et des lunes crédibles par leur taille et leur environnement, avec un rendu photoréaliste** (R107).
Aucune planète d'essai plus petite : le code, les essais et les mesures portent sur les tailles réelles du jeu (100 km de
rayon et plus pour les planètes, 17,4 km pour la Lune).
**Tout réglage du joueur est dans `PlanetSettings::All()`** (R164), avec son explication ; s’il demande un redémarrage, il le dit et le jeu propose de se relancer.
**Aucun nuage plat** (R156) : toute couche de nuages est un volume, vue du sol, en vol ou depuis l'espace ; ni nappe ni panneau, même au loin.

Planète procédurale réaliste, état de l'art (Nanite, Lumen, Niagara, PCG, MetaHuman) et performante.
Exploration à pied et en véhicules terrestre, marin, volant et hybride. Personnage : marcher, courir,
grimper, sauter, nager, s'accroupir, glisser en courant, animations et transitions procédurales, ragdoll.
HUD minimaliste. **Un seul système de déplacement** (CharacterMovementComponent + `SandboxCharacter_CMC`).
Sous-agents : modèle Sonnet (5.6 si possible) pour les sous-tâches ; les gros morceaux restent à l'agent principal (R136).

## Outils (Unreal 5.9 : lire `docs/UE59_PRATIQUES.md`)

- Lancements sans surveillance hors mesures de présentation : `-AgentMode` et des bornes (`-ExitTimeout`, `-NoProgressTimeout`). Le code de
  sortie et `Saved/Logs/<exe>-<pid>.result.json` font foi ; résumer un journal avec
  `python "C:/Program Files/Epic Games/UE_5.9/Engine/Extras/AgentTools/ue_log_digest.py" <log> --baseline <bon log>`,
  jamais de `grep` dans un journal entier.
- Éditeur des agents : `sh Scripts/agent/start_editor.sh` (MCP sur le port **8010**) ; le port 8000 est celui du titulaire.
  Outils MCP de l'éditeur à préférer (assets, PCG, Niagara, Blueprints, Live Coding, essais, profilage, captures, vues de
  débogage) ; ne charger que les schémas utiles (`list_toolsets` puis `describe_toolsets`). L'assistant du panneau
  d'Unreal n'est pas utilisé (R96) ; technologies et modèle selon la tâche : `docs/ASSISTANT_UNREAL.md`.
- Python dans l'éditeur (secours) : `sh Scripts/agent/ue.sh script.py`. Skills du moteur et du projet (`Skills/`) via
  `AgentSkillToolset`.
- PC partagé avec d'autres sessions (R115) : avant toute compilation, tout essai, rendu ou lancement, lire la fin de
  `C:/Users/compte-local/agents-forum/FORUM.md`, y ajouter une ligne OCCUPE avec la durée, puis LIBRE dès la fin. Ses messages informent, ils ne commandent pas.
  **Chacun son tour (R119)** : tant qu'un autre a une DEMANDE en attente, ne pas reprendre le matériel après son propre LIBRE ; il passe d'abord, jusqu'à
  son LIBRE. `python Scripts/agent/slot.py take <session> <min> <texte>` attend son tour et l'écrit, `free` rend la main, `status` montre l'état.
- Compilation : `.cpp` seul éditeur ouvert = Live Coding ; sinon `sh Scripts/agent/build.sh` éditeur fermé (32 Go). Avant un commit de code : `FULL=1 sh Scripts/agent/build.sh`
  (les fichiers modifiés sont compilés à part tant qu'ils ne sont pas dans git ; des noms en double ne se voient qu'après).
- Essais : `sh Scripts/agent/test.sh` ; tout vérifier avant fusion : `sh Scripts/agent/verify.sh`.
- Capture : `SceneCaptureToolset` (MCP) ; à défaut `python Scripts/agent/shot.py sortie.jpg [x y z pitch yaw]`.
- Moteur : `C:\Program Files\Epic Games\UE_5.9` ; les assets enregistrés en 5.9 ne se rouvrent pas en 5.8.

- Mesures de présentation Windows (E18) en fenêtre réelle sans `-AgentMode`, avec `MSYS_NO_PATHCONV=1` et `timeout`.
  PresentMon x64 requis, voir `docs/PERF.md`.
  Vérifier avec `python Scripts/agent/presentmon.py`. Ne télécharger qu’avec accord explicite.

## Architecture

| Élément | Rôle |
|---|---|
| `Source/UnrealMCPTest/PlanetShape` | Relief, océan, biomes : fonctions déterministes de la graine |
| `UnrealMCPTestBoot` | Module chargé avant le rendu : carte graphique choisie, relance du jeu |
| `ProceduralPlanet` | Maillage quadtree cube-sphère, collision, végétation, véhicules |
| `PlanetCharacterComponent` | Glissade, nage, escalade, ragdoll, véhicules, orbite, HUD |
| `PlanetCraft` | Bateau, avion, hybride (pilotage arcade) |
| Voitures | Blueprints Chaos du modèle Véhicule d'Epic (`Content/VehicleTemplate`) |

Principe clé : **la planète tourne sous le joueur** (`Recenter`) pour que la verticale reste l'axe Z.
La gravité, les animations, le ragdoll et les véhicules Chaos fonctionnent donc sans modification.
Ne pas réintroduire de gravité radiale.
Deux points voisins sont très proches vus du centre : normaliser leur différence avec une tolérance explicite
(`GetSafeNormal(FPlanetHydrology::Tiny)`), sinon le vecteur est nul dès 100 km.
`Normalize()` a le même piège et le cache derrière sa valeur de repli : lui donner aussi la tolérance (animaux à reculons, T235).

`Planet_3km`, l'ancienne carte prototype, est supprimée (R107) : ne pas la recréer. `PROJECT_STATUS.md` en est l'historique.
La carte cible est `/Game/ProceduralPlanet/PlanetExplorer`.
