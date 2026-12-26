## Édition publique

Cette copie contient les sources C++, les scripts, la configuration, la documentation, la carte `PlanetExplorer` et les ressources
fabriquées par les scripts du projet (animaux, engins, cabines, objets en main, flore marine, matières). **Le clone seul ne permet
pas de jouer à la scène complète.** Les captures et les résultats d’essais viennent de la version locale complète.

Absents, parce que leur licence interdit de les diffuser ou qu’ils en sont tirés :

- contenus d’Epic : Game Animation Sample (`/Game/Blueprints/SandboxCharacter_CMC`), modèle Véhicule, MetaHuman Kellan ;
- packs achetés ou obtenus sur Fab : MWBroadleafForest, NordicForest, Meadow Environment Set, Brushify, KitBash3D, greffon TerrainDesigner ;
- animations Mixamo, et ce qui dérive de tout cela (poses, rochers cassables, cheveux, nuages copiés du moteur).

Absentes aussi, pour garder un clone léger : les photographies de sols. Elles sont libres (CC0) ; `docs/ASSETS.md` donne leurs noms
chez Poly Haven et ambientCG, `Scripts/ProceduralPlanet/explorer/pack_ground.py` puis `import_ground.py` les préparent.

Pour reconstituer la scène avec vos propres licences : `Scripts/ProceduralPlanet/explorer/build_map.py` montre les chemins attendus,
les autres `build_*.py` du même dossier refont les ressources dérivées. Les fichiers binaires sont directement dans Git : `git lfs pull`
est inutile ici. Le nom du projet était `CodexMCPTest` jusqu’au 2026-12-26.

L’historique est celui du développement, filtré de la même façon : dates et messages gardés, identifiants Git différents. Les
références du suivi (`docs/tracking.json`) sont celles du dépôt de développement ; `tasks.py check` ne peut pas toutes les retrouver ici.

