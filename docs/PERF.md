# Performance

**Budget :** 16,7 ms par image (60 images/s) en 1920×1080, Intel Arc Pro B60, Ryzen 9 3950X.

## PresentMon

Outil requis pour mesurer la présentation des images sous Windows (R106, E18).
La compilation et le jeu restent indépendants de ce diagnostic.
Après accord de téléchargement, exécuter une fois `python Scripts/agent/presentmon.py --install`.
Le script installe la [console officielle x64](https://github.com/GameTechDev/PresentMon/releases/tag/v2.6.1)
dans `%LOCALAPPDATA%\Programs\PresentMon` après contrôle SHA-256.
Sans argument il vérifie le fichier et la version hors ligne. Aucun binaire à committer.

1. Réserver l’éditeur et fermer toute autre instance. Dans Git Bash, lancer
   `MSYS_NO_PATHCONV=1 timeout 300 sh Scripts/agent/vsync_look.sh` en fenêtre réelle sans AgentMode.
2. Dès que le processus UnrealEditor existe, depuis PowerShell à la racine, lancer
   `.\Scripts\agent\presentmon.ps1 -Seconds 240`. Si Windows refuse la trace ETW (code 6),
   ajouter `-Elevate` et accepter la demande Windows. Seul le traceur signé est élevé.
3. Le CSV dans `Saved/PresentMon/` cible le PID du jeu. Contrôler PresentMode, SyncInterval,
   les intervalles entre images et la charge GPU par chaîne de présentation. Comparer avec les
   paliers du scénario. Exclure démarrage et changements de résolution des relevés stables.
   Une capture vide ou absente ne permet aucune conclusion sur le plafond.

Pour examiner les cinq dernières secondes, utiliser deux fichiers issus du même processus.

```sh
python Scripts/agent/vsync_tail.py Saved/vsync_10000000.json Saved/PresentMon/vsync-20261220-231724-9660.csv
```

Le calcul décale une fenêtre d'au moins une demi-seconde à chaque image. Il compare les
appels du jeu et les débuts de trame CPU. Seul DisplayedTime renseigne sur les images affichées.
Le [relevé du PID 30668](preuves/T212_peak.json) donne 62,53 et 61,92 au maximum,
avec 300 présentations en cinq secondes sur une seule chaîne. Le jeu était en arrière-plan.
Pour comparer les attentes GPU, ajouter `SYNC_QUEUE_TEST=1` avant la commande du scénario.

## D3D12 et synchronisation verticale, 21 décembre 2026

Sur l’Arc Pro B60 et l’écran 3840 × 2160 à 60 Hz, trois tampons de présentation
plafonnaient le jeu à 60 FPS. Le projet en demande désormais quatre dans
`[SystemSettings]` de DefaultEngine.ini. Redémarrer le jeu après un changement
de `r.D3D12.NumViewportBuffers`, lu à la création de la fenêtre. La touche F6
et le menu continuent de régler la synchronisation à chaud.

Essai apparié sur PlanetExplorer, fenêtre 1920 × 1080 au premier plan, vue du ciel,
résolution interne à 30 % pour laisser de la marge au GPU. Chaque palier comprend
trois secondes de stabilisation puis quatre secondes de mesure.

| Tampons | Synchro activée | Synchro désactivée | Relevé |
|---|---|---|---|
| 3 | 59,96 à 60,01 | 59,93 à 59,99 | [32648](preuves/T212_32648.json) |
| 4 | 60,00 à 60,08 | 73,96 à 80,41 | [31940](preuves/T212_31940.json) |

```sh
for n in 3 4; do
  MSYS_NO_PATHCONV=1 SYNC_PRESENT_TEST=1 timeout 320 sh Scripts/agent/vsync_look.sh \
    -DisablePlugins=ExternalGPUStatistics "-ini:Engine:[SystemSettings]:r.D3D12.NumViewportBuffers=$n" || exit 1
  cp Saved/vsync_10000000.json "Saved/vsync-buffers-$n.json"
done
```

Le module de statistiques est écarté de ces deux essais à cause d’erreurs de lecture
des compteurs matériels. Il reste activé dans le projet. Le changement de fil de présentation
ne suffit pas à lever le plafond. [Supprimer le décalage entre fils](preuves/T212_41992.json)
réduit la cadence. Le quatrième tampon consomme davantage de mémoire et peut modifier
la latence, qui reste à mesurer. Ces valeurs comptent les images du jeu. L’écran reste
à 60 Hz. Elles ne prédisent pas la cadence en exploration à pleine résolution.

[Contrôle du projet sans surcharge de lancement](preuves/T212_20568.json), avec
ExternalGPUStatistics et quatre tampons, neuf paliers au premier plan. La synchronisation
donne 60,00 à 60,14 FPS, sa désactivation 76,02 à 80,21 FPS. Le dernier palier est à
78,88 FPS. Le journal signale quatre tentatives du régulateur de modifier la résolution
fixée par le scénario. La valeur de 30 % reste prioritaire pour ce test.

## Compteurs matériels facultatifs

Le module expérimental ExternalGPUStatistics reste disponible. Depuis T228,
`r.GPUStatistics=0` évite l’ouverture automatique du flux de compteurs du fabricant
au démarrage. Sur Arc Pro B60, cette ouverture échouait par intermittence avec
deux erreurs LogRHI, y compris dans un paquet où le scénario transitions réussissait
(PID 42940). Les relevés ci-dessus précèdent ce changement.

Pour une session de profilage qui utilise RHIGetGPUUsage, ajouter
`"-ini:Engine:[SystemSettings]:r.GPUStatistics=1"` au lancement. Vérifier les erreurs
du processus avant de retenir ses compteurs. PresentMon et les mesures de temps de
trame fonctionnent indépendamment de ce flux. Le contrôle des scénarios exige
toujours zéro erreur par processus.

## Mesurer

Jeu seul (sans l’éditeur), depuis Git Bash à la racine du projet :

```sh
export MSYS_NO_PATHCONV=1   # sinon Git Bash réécrit le chemin de la carte
timeout 600 "/c/Program Files/Epic Games/UE_5.9/Engine/Binaries/Win64/UnrealEditor.exe" "$(pwd -W)/UnrealMCPTest.uproject" \
  /Game/ProceduralPlanet/PlanetExplorer -game -ModelContextProtocolPort=8010 -windowed -ResX=1920 -ResY=1080 -unattended \
  -csvCaptureFrames=2400 -ExecCmds="t.MaxFPS 0,r.VSync 0,r.GPUCsvStatsEnabled 1" -ExitAfterCsvProfiling
python Scripts/agent/perf.py
```

Les mesures ci-dessous datent des configurations indiquées et précèdent le passage à 5.9 ; elles ne valident pas les performances actuelles. Comparer les protocoles et mesurer l’effet éventuel de `-AgentMode` avant toute comparaison. Voir les mesures plus récentes dans [PROGRESS.md](PROGRESS.md).

## Mesures au point de départ, vue fixe

| Date | Réglages | Image | GPU | Poste principal |
|---|---|---|---|---|
| 2026-12-12 | d’origine | 20,5 ms | 19,2 ms | ombres 5,3 ms, TSR 2,6 ms |
| 2026-12-12 | TSR à 100 %, ombres virtuelles allégées, sans cheveux | 16,7 à 16,9 ms | 14,3 à 15,9 ms | ombres 2,9 à 3,4 ms |

| 2026-12-12 | cheveux longs simulés et vent commun, solveur 4 sous-pas × 5 itérations | 18,3 à 18,7 ms | 17,0 à 17,4 ms | ombres 2,5 ms, TSR 2,0 ms |
| 2026-12-12 | tapis d’herbe, 8 touffes/m² (36 000) | 19,2 ms | 17,9 ms | ombres 2,2 ms, Nanite 2,1 ms |
| 2026-12-12 | herbe jusqu’à 150 m (cinquième strate) | 19,5 ms | 18,2 ms | Nanite 2,3 ms, ombres 2,2 ms |

**Au-dessus du budget d’environ 2,5 ms** (52 images/s). Les cheveux pèsent environ 2,7 ms (simulation 1,3,
interpolation 0,8, visibilité 0,65) et restent actifs à la demande du titulaire. Essayés sans gain :
moins de mèches (aucun effet), rendu interne à 85 % (plus lent : 20,3 ms). La carte graphique limite ;
le processeur de jeu reste à 9,7 ms.

## Détail par fonction

Ajouter à la commande ci-dessus `-trace=cpu,gpu,frame,bookmark -statnamedevents
-tracefile="$(pwd -W)/Saved/Profiling/insights.utrace"`, puis `pwsh Scripts/agent/insights.ps1`.
Les totaux couvrent toute la capture, chargement compris.

**À la date de ces mesures :** vol, orbite, forêt dense et à-coups en déplacement restaient à mesurer ; consulter le journal pour les essais ultérieurs.

## Où est la limite (2026-12-13, vue fixe, jeu seul, herbe au loin comprise : 19,5 ms)

| Essai | Image | GPU | Conclusion |
|---|---|---|---|
| `r.HairStrands.Simulation 0` (les mèches ne sont plus dessinées non plus) | 17,3 ms | 15,2 ms | cheveux ≈ 2,2 ms : principal levier |
| `r.ScreenPercentage 50` | 16,7 ms | 15,1 ms | coût surtout indépendant des pixels |
| Solveur des cheveux 3 sous-pas × 3 itérations | 19,5 ms | 18,2 ms | gain nul et mèches étirées en courant : rejeté |
| Calcul asynchrone (TSR, Lumen, ombres Nanite) | 19,5 ms | 18,1 ms | aucun gain |
| `r.HairStrands.Visibility.MSAA.SamplePerPixel 2` | 19,5 ms | 18,2 ms | aucun gain |
| `r.AllowOcclusionQueries 0` | 19,1 ms | 17,9 ms | gain faible |
| Lancer de rayons matériel coupé | 19,3 ms | 18,1 ms | gain faible |

Décision (2026-12-13) : cheveux simulés par défaut ; `planet.HairSimulation 0` les fige et donne 18,1 ms
(GPU 16,8 ms), mèches toujours dessinées.

Tenir 16,7 ms demande un arbitrage visuel (cheveux simulés, résolution ou ombres).

## En mer et en vol (2026-12-13, jeu seul 1080p, 15 s par scène)

`Scripts/agent/perf_scenes.py` : lancer le jeu comme ci-dessus avec
`-ExecCmds="t.MaxFPS 0,r.VSync 0,r.GPUCsvStatsEnabled 1,py <chemin>/perf_scenes.py"` (sans `-csvCaptureFrames`) ;
il écrit un CSV par scène puis quitte.

| Scène | Image moyenne | 95e centile | Pire | GPU | Jeu |
|---|---|---|---|---|---|
| Nage en mer profonde | 19,5 ms | 20,8 ms | 34,4 ms | 18,1 ms | 9,0 ms |
| Avion en montée (250 à 300 m) | 16,7 ms | 18,6 ms | 37,6 ms | 10,6 ms | 6,6 ms |

Une première mesure en mer (17,0 ms) était fausse : le matériau de l’océan ne compilait pas et la mer était
dessinée avec le matériau par défaut.

La moyenne en vol (16,7 ms avec un GPU à 10,6 ms ; 95e centile 17,8, pire 38,4) suggère un plafond à 60 images/s sur cet écran : la marge
réelle n'est pas mesurée. Les à-coups n'ont pas été analysés.

## Ombres du feuillage et herbe rase (2026-12-13, point de départ, jeu seul)

| Réglage | Image | GPU | Ombres |
|---|---|---|---|
| Avant | 19,5 ms | 18,2 ms | 2,19 ms |
| Ombres du feuillage figées (`ShadowCacheInvalidationBehavior = Rigid`) | 19,0 ms | 17,7 ms | 1,63 ms |
| Avec l’herbe rase | 19,6 ms | 18,2 ms | |

Sans gain mesurable : `r.ScreenPercentage 75`, `r.RayTracing.Culling 3`, `r.Lumen.ScreenProbeGather.DownsampleFactor 32`,
`r.Shadow.Virtual.SMRT.RayCountDirectional 0`.

## Essais suggérés par une analyse Opus (2026-12-13, point de départ, `-ExecCmds`)

| Réglage | Image | GPU |
|---|---|---|
| référence | 19,3 ms | 18,0 ms |
| `r.NumBufferedOcclusionQueries 2` (attente d’occultation du fil de rendu) | 19,4 ms | 18,2 ms |
| `r.HZBOcclusion 1` | 19,4 ms | 18,1 ms |
| `r.Nanite.MaxPixelsPerEdge 1.5` | 19,1 ms | 17,8 ms |
| `r.TSR.ReprojectionField 0`, `Resurrection 0`, `RejectionAntiAliasingQuality 1` | 19,0 ms | 17,8 ms |

Aucun n’est appliqué : gain nul ou trop faible au regard du risque visuel. Appliqués en cours de jeu : l’effet au
démarrage n’est pas testé. Pistes non essayées : collisions et mèches secondaires des cheveux, terrain converti
en maillages statiques (fil de rendu, utile surtout en vol).

Rendu interne constaté par l’analyse : environ 73 % (réglage automatique), pas 100 %.
