# Veille : biomes, météo, faune (R42–R46)

Recherche du 2026-12-13. Les affirmations viennent de résultats de recherche : **prix, licences et
compatibilité 5.8 sont à vérifier sur chaque page avant tout ajout**. Rien n’a été téléchargé.

## Déjà présent sur la machine

| Besoin | Contenu |
|---|---|
| Biomes tempérés | MWBroadleafForest, NordicForest (pins, fougères), Meadow (herbes, falaises, champignons), Brushify |
| Plugins du moteur | PCG, PCG Biome Core et Sample, ProceduralVegetationEditor, Mass AI / Gameplay, StateTree, AnimToTexture, NiagaraFluids, Volumetrics, ChaosCloth |
| Animaux | Loup de Paragon Shinbi (stylisé, dans le VaultCache) ; rien d’autre |
| Cactus, palmiers, coraux, algues | rien |

Les plugins Water et Landmass supposent un monde plat : non retenus sur la planète sphérique.
`Plugins/Marketplace/TerrainDesigner` (déjà dans le projet) génère des terrains dans l’éditeur et exporte vers
Landscape et Water : même limite, inutilisable tel quel sur la sphère.

## Pistes externes

| Besoin | Piste | Remarque |
|---|---|---|
| Bancs, nuées, essaims | [Flock Boid](https://www.fab.com/listings/40953bab-d264-4fc5-9215-ad5ba4a63452) (annoncé 5.8), [Birdoids](https://github.com/flykiller13/Birdoids) (libre) | prix et licence non vérifiés |
| Animation de foules | AnimToTexture (moteur) | pour des battements d’ailes ou nages peu coûteux |
| Créatures marines réalistes | [Underwater Creature Bundle](https://forums.unrealengine.com/t/existence-underwater-creature-bundle-35-assets-mega-fishes/2877061) | payant ou prix non affiché |
| Animaux libres (CC0) | [Quaternius](https://quaternius.com/packs/ultimateanimatedanimals.html) | style low-poly, en deçà du réalisme visé |
| Animaux | [Animal Variety Pack](https://forums.unrealengine.com/t/forever-free-animal-variety-pack-is-now-payed/2160301) | n’est plus gratuit, sauf s’il est déjà dans la bibliothèque du compte |
| Météo | WeatherFX, Easy Weather, Realtime Sky Builder (Fab) | payants probables, pensés pour un monde plat |

## Choix

- Biomes, climat et météo : code du projet (`FPlanetShape`), testé, car les plugins ne gèrent pas la planète
  tournante. PCG Biome Core reste une source d’idées (définitions de biomes en données).
- Faune : système à données (espèce, biomes, milieu, taille, effectif, allure) avec des formes procédurales
  en attendant des modèles. Des animaux réalistes, dont les mastodontes, demandent des assets que seul le
  titulaire du compte peut ajouter (Fab).
