# Unreal 5.9 pour agents : pratiques retenues (R97)

Source : le kit qu'Epic livre avec 5.9, `C:\Program Files\Epic Games\UE_5.9\Engine\Extras\AgentTools` (README, skills
`unreal-headless-run`, `unreal-log-triage`, `unreal-build-diagnosis`, `unreal-trim`, gabarit `ProjectTemplate/AGENTS.md`),
les skills PCG (`Engine/Plugins/PCG/Skills`) et les descriptions des jeux d'outils MCP de l'éditeur. `<E>` = racine du
moteur, `<P>` = chemin complet du `.uproject`.

Inventaire des jeux d'outils IA du moteur, avec ce qui est activé chez nous : `docs/UE59_OUTILS_IA.md`.

## 1. Lancer sans surveillance avec `-AgentMode` et des bornes

`-AgentMode` : pas de boîte de dialogue (réponse par défaut), plantage = code de sortie, journal JSON, fichier de résultat.
Toujours ajouter `-ExitTimeout=<s>` (sortie 124), `-NoProgressTimeout=<s>` (125) ; `-HangTimeout=<s>` (126, piles de tous
les fils dans le journal). Pour finir exprès : `-Seconds=<N>` ou `-ExecCmds="...; Quit"`.

| But | Commande |
|---|---|
| Essais automatiques | `UnrealEditor-Cmd.exe <P> -AgentMode -nullrhi -NoProgressTimeout=600 -ExecCmds="Automation RunTests UnrealMCPTest; Quit" -TestExit="Automation Test Queue Empty" -ExitTimeout=1800` |
| Jeu (scénario, mesure) | `UnrealEditor.exe <P> /Game/ProceduralPlanet/PlanetExplorer -game -AgentMode -ResX=1920 -ResY=1080 -ExitTimeout=600 -NoProgressTimeout=120` |
| Script Python sans éditeur ouvert | `UnrealEditor-Cmd.exe <P> -AgentMode -ExitTimeout=480 -NoProgressTimeout=180 -run=pythonscript -script=<f.py>` |
| Version empaquetée | `<Archive>\Windows\UnrealMCPTest.exe -AgentMode -ExitTimeout=600 -NoProgressTimeout=180` (Development) |

### Fenêtre réelle et résultats de scénario

Pour mesurer la présentation à l’écran, `-AgentMode` ajoute un rendu hors écran et invalide ce relevé.
Sous Git Bash, utiliser `MSYS_NO_PATHCONV=1 timeout 300 sh Scripts/agent/vsync_look.sh` en fenêtre réelle.
Conserver le code de sortie et le relevé du jeu. Pour E18, joindre le CSV PresentMon avec le même PID
et les horodatages QPC. Vérifier le focus sur la plage analysée. Voir [PERF.md](PERF.md#presentmon).

Pour les essais fonctionnels caméra, clavier, transitions, dégâts et rivage, les lanceurs `*_look.sh`
appellent `Scripts/agent/survey.py`. Le script vérifie la réservation, le résultat du PID et la fraîcheur
du fichier de mesures. Il en archive une copie dans `Saved/Measurements/` avant de contrôler les données.
Une sortie 0 du moteur ne valide pas une erreur Python enregistrée dans le JSON, une cible absente ou
une séquence incomplète. Les images et la cohérence physique restent à examiner.

## 2. Lire le résultat sans lire le journal (grosse économie de jetons)

1. Le **code de sortie** fait foi : 0 ok, 1 erreur, 3 plantage, 124 délai, 125 sans progrès, 126 blocage, 130 tué.
2. `Saved/Logs/<exe>-<pid>.result.json` : `reason`, comptes d'erreurs par catégorie, premières erreurs distinctes,
   `suppressed_dialogs`, `fatal_message`.
3. `python <E>/Engine/Extras/AgentTools/ue_log_digest.py Saved/Logs/UnrealMCPTest.log --baseline <journal d'un bon lancement>` :
   seulement ce qui a changé, en quelques lignes. **Ne plus faire de `grep` dans des journaux de 100 000 lignes.**
4. Plantage : `python <E>/Engine/Extras/AgentTools/ue_crash_triage.py <dossier du projet>` (regroupe par signature).
5. Trace Insights : `ue_trace_top.py` (portées CPU les plus coûteuses, en texte).

Un succès = sortie 0 **et** `reason: ok` **et** aucune erreur absente du journal de référence.

## 3. Éditeurs et MCP : un port par éditeur

- Chaque éditeur reçoit son port : `-ModelContextProtocolPort=<port>`. **8000 = éditeur du titulaire ; 8010 = éditeur des
  agents** (`start_editor.sh`). Un agent ne parle qu'au port de son éditeur : plus de confusion avec celui du titulaire.
- Découverte économe : `list_toolsets`, puis `describe_toolsets` sur les seuls jeux utiles, puis `describe_tools` pour le
  schéma d'un outil. Ne jamais charger tous les schémas.
- Préférer un outil MCP à un script Python quand il existe ; Python reste le secours.

| Besoin | Outil MCP |
|---|---|
| Recompiler un `.cpp` sans fermer l'éditeur | `LiveCodingToolset` (renvoie l'état et les diagnostics) |
| Lancer des essais et lire les résultats | `AutomationTestToolset` |
| Mesurer : temps CPU par section, coût GPU par passe, mémoire | `PerfToolset.StatsToolset`, `GpuProfilerToolset`, `MemoryToolset` |
| Lire une capture CSV sans la charger en contexte | `PerfToolset.CsvProfilerToolset` (résumés bornés) |
| Suivre des valeurs en jeu au lieu de sonder en Python | `debugview_add_tracker`, `debugview_get_stats`, `debugview_query` (PIE ou jeu) |
| Rejouer un moment enregistré | `RewindDebuggerToolset` |
| Captures et vidéo MP4 du viewport | `SceneCaptureToolset` |
| Journal et console | `Engine.LogSubsystem`, `Engine.ConsoleSubsystem` |
| PCG, Niagara, Blueprints, StateTree, matériaux, assets | `PCGToolset`, `NiagaraToolsets`, `BlueprintToolsets`, `state_tree_toolset`, `EditorToolset` |
| Compétences (skills) du moteur et du projet | `ToolsetRegistry.AgentSkillToolset` (`ListSkills`, `GetSkills`) |

## 4. Compiler juste ce qu'il faut

| Changement | Vérification la plus courte |
|---|---|
| un `.cpp` seul, éditeur ouvert | Live Coding (MCP) |
| un `.cpp`, éditeur fermé | `RunUBT.bat UnrealMCPTestEditor Win64 Development -Project=<P> -SingleFile=<cpp>` |
| un module | `... -Module=UnrealMCPTest -NoLink` |
| en-tête réfléchi, `.Build.cs`, `.uproject` | compilation complète (`build.sh`), éditeur fermé |

Avant de dire « corrigé » pour un changement de plugin ou de module : compiler aussi la cible jeu.
Journal de compilation : `ue_log_digest.py <E>/Engine/Programs/UnrealBuildTool/Log.txt`.

## 5. Contrôle visuel

- `SceneCaptureToolset` pour une capture ou une vidéo du viewport, au lieu d'assembler des GIF à la main.
- Comparaison avec une référence : `python <E>/Engine/Extras/AgentTools/look/compare.py` (CIEDE2000, SSIM, seuils tirés
  de plusieurs lancements A/A) ; le plugin `AgentLook` (`Look.Run <views.json>`) place la caméra sur des vues fixes.

## 6. Compétences

- Le moteur fournit ses skills (`/Skills/Engine/...`, `/Skills/PCG/...`) : les lire avant d'inventer une méthode.
- Les procédures du projet vivent dans `Skills/<nom>/SKILL.md` à la racine du projet (`/Skills/Project/<nom>`), visibles
  par tout agent branché sur le MCP de l'éditeur, quel que soit son fournisseur.

## 7. Divers

- Réglage pour un seul lancement : `-ini:Engine:[Section]:Key=Value`, plutôt que modifier `Config/*.ini`.
- Git Bash : `MSYS_NO_PATHCONV=1` devant les arguments `/Game/...`, chemins Windows entre guillemets.
- Ne jamais modifier un `.uasset` comme du texte ; passer par l'éditeur (MCP, Python, interface).
