# T198 : blocage de la carte graphique

| Date | Lancement | Résultat |
|---|---|---|
| 2026-12-19 04:12 | jeu | bloqué |
| 2026-12-20, avant 4500877 | paquet, scénario `transitions` | bloqué à l'image 1, puis 10 reprises réussies |
| 2026-12-20 10:32 et 10:34 | banc des véhicules | bloqué à l'image 6, deux fois de suite |
| 2026-12-20 11:50 | banc des véhicules, en plein vol, image 32185 | bloqué |

- Signature identique : `DXGI_ERROR_DEVICE_HUNG`, passe active `RayTracingGeometry`, rien de commencé après elle.
  Dans le source (`DeferredShadingRenderer.cpp`, 1758) elle ne fait que construire les structures du lancer de rayons
  (`ProcessBuildRequests`). Pilote Intel 32.0.101.8805. Mémoire vidéo : 6 Go sur 20, pas en cause.
- **Remède** : `r.RayTracing.Enable=0` dans `DefaultEngine.ini`, lu au démarrage (le changer en jeu fait tomber le rendu).
  Plus aucune structure n'est demandée ; Lumen passe en lancer de rayons logiciel.
- Écart mesuré (Équilibré, 1080p) : forêt 22,8 → 21,8 ms en marchant, 23,0 → 22,0 ms en courant, vol 16,6 ms inchangé.
- Écart visible : sous-bois et entrée de grotte un peu plus clairs ; fond des grottes identique.
- Piste écartée : le calcul asynchrone (la file de calcul attendait seulement la file graphique).
- Cause première dans le pilote ou le moteur : non établie. À réessayer avec un pilote plus récent.
- Après remède : 2 démarrages et 2 bancs complets (20 engins), aucun blocage. Série à poursuivre avec les prochains relevés.
- 2026-12-20 19:09 : nouveau blocage, sans passe active nommée (image 941, relevé de la pluie), un lancement sur une trentaine ce jour-là, le deuxième
  avec `r.Nanite.AllowVoxels` et le deuxième après la reconstruction des arbres. Le même relevé relancé aussitôt est allé au bout. À surveiller.

## Série de 72 démarrages du paquet, 2026-12-23

`python Scripts/agent/package_series.py` lance le scénario court en alternant deux réglages, 36 fois chacun
(`Saved/Package/series-20261223-221600.json`).

| Réglage | Réussis |
|---|---:|
| tel quel | 35 / 36 |
| `d3d12.VRAMTexturePoolDefrag=0`, `d3d12.VRAMBufferPoolDefrag=0` | 36 / 36 |

- Le blocage (processus 11420, image 4) avait la passe `TexturePoolCopyOps` active, comme celui du 22/12 (processus 10508).
- **Limite** : un seul écart sur 36 ne prouve rien statistiquement, et cette passe est annoncée à chaque image même
  sans copie. L'indice est la répétition de la même passe, pas le compte.
- 2026-12-24 : les deux réglages sont à 0 par défaut (`DefaultEngine.ini`). Session longue et nouveau paquet : voir plus bas.

## Nouveau paquet, 2026-12-24

- Réglage lu au démarrage du paquet (`Set CVar [[d3d12.VRAMTexturePoolDefrag:0]]`, de même pour les tampons).
- Scénarios gait (38028) et transitions (16124) : réussis, zéro erreur. Session de 15 minutes (3324) : zéro erreur.
- 36 démarrages sur 36 (`series-20261224-003535.json`).
- Cumul au scénario court : **72 / 72 avec le réglage, 47 / 48 sans**. À ce rythme d'échec, 72 réussites par chance restent
  plausibles (environ une fois sur cinq) : le remède est probable, pas prouvé. T198 reste en observation.

## Le remède ne suffit pas, 2026-12-25

- À 2 h 06, jeu lancé par l'éditeur, relevé des flocons : `DXGI_ERROR_DEVICE_HUNG` une demi-seconde après une téléportation vers la neige (308 carrés
  de terrain construits d'un coup, quatre corps d'animaux chargés). Mémoire vidéo 5,8 Go sur 20,5.
- La défragmentation était coupée par `DefaultEngine.ini`. Elle n'est donc pas la cause, ou pas la seule.
- `TexturePoolCopyOps` est la première étape de chaque image (`D3D12Allocation.cpp`) : la voir active veut seulement dire que la carte s'est arrêtée
  entre deux images. Ce n'est plus un indice contre elle.
- Piste suivante : ce que la téléportation envoie d'un coup à la carte. À vérifier par des téléportations répétées.
