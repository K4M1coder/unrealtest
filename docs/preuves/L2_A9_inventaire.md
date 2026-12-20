# L2 — inventaire des assets provisoires et de leurs remplaçants (A9), niveau 1

Date : 2026-12-19. Le niveau 1 d'A9 demande qu'aucun élément provisoire ne reste sans remplaçant prévu.
Relevé fait dans le code (`LoadObject` des formes du moteur, maillages construits par script) et en jeu
(planches L2_faune.jpg, L2_fonds_marins.jpg, T026_arbres_lointains.jpg).

## Au standard (PBR, LOD ou Nanite)

| Domaine | Source |
|---|---|
| Arbres, arbustes, herbes, rochers | packs Megascans et MW (`MWBroadleafForest`, `Meadow_Environment_Set`), Nanite ou LOD |
| Terrain, océan, rivières | matériaux du projet (`M_PlanetTerrain`, `M_PlanetOcean`, `M_PlanetRiver`) sur textures PBR |
| Personnage, cheveux, animations | personnage du projet `SandboxCharacter_CMC` et ses clips, cheveux `Explorer/Hair` |
| Voitures | Blueprints Chaos du modèle Véhicule d'Epic (`Content/VehicleTemplate`) |

## Provisoires, avec leur remplaçant

| Élément provisoire | Où | Remplaçant prévu |
|---|---|---|
| Faune en formes géométriques (cubes, sphères, cylindres) | `PlanetFaunaView.cpp` | T124 : modèles et animations, licences consignées (AnimToTexture pour le lointain) |
| Bateau, avion, hybride en maillages simples construits par script | `Explorer/SM_Boat`, `SM_Plane`, `SM_Hybrid` | T020, puis T057 (engins finis avec intérieur) |
| Herbe marine copiée d'une herbe de prairie | `AProceduralPlanet::Initialise` (`bSeagrass`) | T196 : algues et herbiers marins |
| Mur d'essai en cube du moteur | `UPlanetInput::SpawnTestWall` (essais seulement, jamais en jeu) | aucun : outil d'essai |
| Particules d'ambiance sur un plan du moteur | `UpdateMotes`, `PlanetVehicleFx` | aucun : un plan texturé est la forme normale d'une particule |

Points d'intérêt (B7), grottes (B12) et tenues (C13) n'existent pas encore : ils seront faits directement avec des
assets du standard, ou ajoutés à ce tableau avec leur remplaçant.

Mise à jour du 2026-12-20 : faune, herbe marine et engins remplacés (`L4_faune_et_fonds.md`, T199) ; il ne reste du
tableau que le mur d'essai et les particules, qui n'ont pas besoin de remplaçant.
