# Ce qu'une IA peut faire dans Unreal 5.9 (inventaire de référence)

**Source et limite.** L'éditeur des agents (MCP, port 8010) n'était pas lancé. J'ai donc fait l'inventaire en lisant directement les fichiers du moteur (`Engine/Plugins/Experimental/Toolsets`, `Engine/Extras/AgentTools`, skills du moteur) et le `.uproject`. Je n'ai pas interrogé l'éditeur en direct.

Le nombre entre crochets compte les fonctions déclarées dans les en-têtes C++. Il inclut quelques fonctions d'essai. Les jeux d'outils écrits en Python n'ont pas de compte. La présence dans le moteur, l’activation pour une cible et la disponibilité dans une session MCP se vérifient séparément. Voir la section 10.

## 1. Le socle : comment l'IA se branche

| Brique | Ce qu'elle permet |
|---|---|
| `ModelContextProtocol` + `ToolsetRegistry` | Serveur MCP intégré à l'éditeur. On découvre les outils (`list_toolsets`, `describe_toolsets`, `describe_tools`), puis on les appelle avec `call_tool` |
| `AgentSkillToolset` | Lit les skills du moteur (`/Skills/Engine`, `/Skills/PCG`) et ceux du projet (`Skills/`) |
| `AgentPluginToolset` [4], `AgentCapability` | Lit les plugins Claude et Codex et les fichiers d'instructions du dossier de travail |
| `MCPClientToolset` | L'éditeur se connecte lui-même à d'autres serveurs MCP, locaux ou privés |
| `KnowledgeBaseToolset` [6] | Chercher dans des bases de connaissances et y écrire |
| `AIAssistant` | Panneau d'assistant (non utilisé chez nous, décision R96) |
| `ShellToolset` [4], `FileSystemToolset` [11] | Lancer des programmes et PowerShell, lire et écrire des fichiers, télécharger en HTTPS |
| `UnrealConsoleRuntime` (`UCAssetToolset`, `UCHostToolset`) | Console et assets pilotés à distance |
| Python dans l'éditeur | Secours universel : tout ce qui est exposé aux scripts |

## 2. Éditeur, assets et données (`EditorToolset` [298], le plus gros)

Il regroupe 21 jeux d'outils :
- **Monde et objets** : Actor (créer, déplacer, lire et écrire les propriétés), Level, Object, Primitive.
- **Assets** : Asset (rechercher, créer, dupliquer, renommer), StaticMesh, SkeletalMesh, Texture, SoundWave.
- **Matériaux** : Material, MaterialInstance.
- **Données** : DataAsset, DataTable, CurveTable, CurveAtlas, StringTable, UserDefinedEnum, UserDefinedStruct.
- **Éditeur** : EditorApp (fenêtres, onglets, sélection), UndoHistory (annuler et rétablir).

Autres jeux d'outils du même domaine :
- `ConfigSettingsToolset` [12] : lister, lire et modifier les réglages `.ini` et ceux du projet.
- `PluginToolset` [24], `GameFeaturesToolset` [14] : créer et inspecter des plugins et des Game Features.
- `GameplayTagsToolset` [11], `DataRegistryToolset` [7].

## 3. Logique de jeu

- **Blueprints** : `BlueprintToolsets` [105]. Lecture et écriture des graphes par un langage dédié (`BlueprintDslToolset`).
- **Animation Blueprints** : `AnimBlueprintToolset` [5], avec son propre langage de graphe.
- **StateTree** : `StateTreeToolset` (Python), inspection et édition.
- **IA de jeu** : `AIModuleToolset` [39] pour les Behavior Trees et EQS. `NavMeshToolset` [21], en lecture seule : santé du navmesh, chemins, tuiles.
- **Conditions** : `WorldConditionsToolset` [2].
- **Dialogues** : `ConversationToolset`.
- **Gameplay Ability System** : `GASToolsets` [14] pour les abilities, attribute sets, gameplay cues et l'inspecteur en jeu.
- **Interface** : `MVVMToolset` [37], `CommonUIToolset` [15] (débogage du focus et de l'activation), `WidgetStaticAnalysisToolset` [6] (analyse des UMG), `SlateInspectorToolset` [30] (inspecter l'interface et la piloter par des clics simulés).

## 4. Procédural et géométrie (état de l'art)

- **PCG** : `PCGToolset` [33] crée et modifie les graphes, y compris les requêtes spatiales (`PCGSpatialToolset`). Skills du moteur fournies :
  - débogage et inspection ;
  - édition manuelle ;
  - performance ;
  - génération à l'exécution (appareils modestes, mise en place et validation sur Landscape ou sur MeshTerrain).
- **Dataflow** : `DataflowAgent` [23] édite les graphes Dataflow (géométrie, tissu, destruction).
- **Géométrie procédurale** : `GeometryToolset` (Python). Acteurs DynamicMesh, primitives, opérations booléennes.
- **Texture Graph** : `TextureGraphToolset` [18].
- **Personnalisation Mutable** : `MutableAgentSkills` (Customizable Objects).
- **Fab** : `FabToolset`, recherche dans le catalogue Fab.
- **Unreal Canvas** (`Developer/UnrealCanvas`) : annotations spatiales, opérations sur maillages, découpes, Gaussian splats, caméra du viewport, partage de fenêtre.

## 5. Personnages, animation et cinématique

- **MetaHuman** :
  - `MetaHumanGenerator` : créer et modifier un personnage par l'IA ;
  - outils de l'éditeur MetaHuman Character : corps, visage, maillage, garde-robe, costume, import, export, pipeline ;
  - `CaptureManagerToolset` [3] : prises de vue et FootageCaptureData.
- **Animation** : `AnimationAssistantToolset` [4] pour Sequencer (`SequencerDirectorToolset`) et Control Rig. `SequencerAnimMixerToolset` pour l'Animation Mixer.
- **Rendu de films** : `MovieRenderPipelineToolset`, pour Movie Render Queue et Movie Render Graph.
- **Tissu** : `ChaosClothAssetToolset` [7] crée un vêtement et l'assigne à un maillage squelettique.
- **Physique** : `PhysicsToolsets` [17], Physics Assets.

## 6. Effets et son

- **Niagara** : `NiagaraToolsets` [60]. Systèmes, émetteurs, composants, assets, liaison avec les Blueprints.
- **MetaSound** : `MetaSoundToolset` [44]. Découvrir, inspecter et créer des graphes.
- **Images et vidéo** : `MediaToolset` [5] lit des images et échantillonne des vidéos.

## 7. Essais, compilation et jeu piloté

- **Compilation** : `LiveCodingToolset` [3] recompile et renvoie les diagnostics.
- **Essais** : `AutomationTestToolset` [10] découvre et lance les tests, puis lit les résultats.
- **Jouer à la place du joueur** : `InputToolset` [2] injecte des actions Enhanced Input en PIE ou en jeu autonome. `CheatsToolset` [7] appelle les commandes de triche.
- **Captures** : `SceneCaptureToolset` [15]. Vidéo MP4 du viewport, image du jeu, caméra de l'éditeur, diagnostic de scène.
- **Comparaison visuelle** : `AgentLook` (`Look.Run views.json`) place la caméra sur des vues fixes. `look/compare.py` compare avec une référence (CIEDE2000, SSIM).
- **Lancements sans surveillance** : `-AgentMode`, bornes de temps, `result.json`. Scripts : `run/native_run.py`, `scoreboard.py`.

## 8. Mesurer et déboguer

- **Performance** : `PerfToolset` [11]. Stats (CPU par section), coût GPU par passe, mémoire, résumés bornés de captures CSV.
- **Vues de débogage en direct** : `LiveDebugView` + `debugview_*`. Formes, étiquettes et tableaux dans le monde, valeurs suivies en PIE, en jeu ou en build Development.
- **Rejouer un moment** : `RewindDebuggerToolset` [13], avec le Visual Logger.
- **Journaux et plantages** : `ue_log_digest.py` (seulement ce qui a changé par rapport à un bon lancement), `ue_crash_triage.py`, `ue_trace_top.py` (Insights), `ue_instances.py`.
- **Skills fournies par Epic** : `unreal-headless-run`, `unreal-log-triage`, `unreal-build-diagnosis`, `unreal-trim`.

## 9. État de l'art sans jeu d'outils dédié

Pour ces fonctions, l'IA passe par les matériaux et maillages d'`EditorToolset`, les variables console et les réglages (`ConfigSettingsToolset`), Python, ou du C++ recompilé par Live Coding :

| Domaine | Fonctions |
|---|---|
| Rendu | Lumen, MegaLights, ombres virtuelles, Substrate, volumes hétérogènes, chaîne de post-process (`PostProcessMaterialChainGraph`) |
| Géométrie | Nanite (assemblages, déplacement, `NaniteDisplacedMesh`), imposteurs (`ImpostorBaker`), FastGeo, Instanced Actors |
| Procédural | PCG sur GPU, Wave Function Collapse, végétation procédurale, interop PCG-Niagara, `MeshTerrainMode` |
| Animation | Motion Matching (PoseSearch), UAF/AnimNext, Chooser, Control Rig physique, Physics Control, ML Deformer, Deformer Graph |
| Foules et faune | Mass (IA, foules), ZoneGraph, MetaHuman Crowd |
| Effets | Niagara Fluids, Niagara Nanite, vent dynamique |
| Apprentissage | `LearningAgents` (apprentissage par renforcement et par imitation), en C++ ou Python |
| Monde | World Partition, Water, Landscape |

**Exclu par nos règles** : Mover (un seul système de déplacement), gravité radiale, assistant du panneau (R96).

## 10. État chez nous (vérifié le 2026-12-19 dans `CodexMCPTest.uproject` et les `.uplugin` du moteur)

- `AllToolsets` est activé. Il apporte 43 jeux d'outils : Editor, Blueprint, AnimBlueprint, AIModule, NavMesh, GAS, MVVM,
  CommonUI, SlateInspector, PCG, Dataflow, TextureGraph, Mutable, Niagara, MetaSound, Media, LiveCoding, AutomationTest,
  Input, Cheats, SceneCapture, Perf, RewindDebugger, Shell, FileSystem, MCPClient, Config, Plugin, GameFeatures, etc.
- `AllMetaHumanToolsets` n'apporte que `MetaHuman`, `MetaHumanCalibrationProcessing` et `CaptureManagerToolset`.
- `KnowledgeBase(Toolset)` et `LiveDebugViewMcp` sont activés à part. Le plugin `AgentLook` aussi.
- **Mise à jour du 21/12/2026** après lecture du descripteur. `MetaHumanGenerator` et `GeometryToolset` sont activés pour la cible Editor. `UnrealConsoleRuntime` est activé pour Win64, Mac et Linux. `MeshTerrainMode` et `LearningAgents` sont activés. `FabToolset` est un module du plugin `Fab`.
- `GeometryCollectionPlugin` et `Fracture` sont activés. Pour T066, le module éditeur `FractureEngine` a généré les collections par commande Python (`Scripts/ProceduralPlanet/explorer/bake_rocks.py`, PID 30600). Cette génération ne vérifie pas l’exposition des outils via MCP.
- La liste exacte des outils et de leurs paramètres se lit en direct dans l'éditeur des agents :
  `sh Scripts/agent/start_editor.sh`, puis `list_toolsets`, et `describe_toolsets` sur les seuls jeux utiles
  (voir `docs/UE59_PRATIQUES.md`, section 3).
