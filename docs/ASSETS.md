# Assets : registre et admission

## Règle d'admission (R30, A9)

Un asset entre dans le projet seulement si :

1. il atteint le standard visé : PBR, proportions réalistes, LOD ou Nanite ; intérieur modélisé pour un véhicule piloté ;
2. **ou** il est certain qu'on peut le mettre à niveau facilement (matériaux, LOD, collision), et une tâche le prévoit ;
3. sa licence permet l'usage, et il est consigné ci-dessous avec une capture de contrôle.

## Intégrés

| Asset | Source | Verdict |
|---|---|---|
| Voitures Offroad et Sports (`Content/Vehicles`, `VehicleTemplate`) | Modèle Véhicule d'Epic | Gardées ; intérieur sommaire, à remplacer ou compléter |
| Bateau, avion, hybride (`SM_Boat`, `SM_Plane`, `SM_Hybrid`) | Générés par script | **Provisoires, sous le standard** : à remplacer (T056, T057) |
| Rochers génériques à facettes visibles en jeu | Déjà dans le projet | À vérifier et remplacer (T054) |
| MetaHuman Kellan, GASP | Epic | Gardés |
| Y Bot et 4 clips d'eau (`ProceduralPlanet/ThirdParty/Mixamo` : surplace, brasse sous l'eau, arrivée au bord, pagaie) | mixamo.com, téléchargés le 2026-12-13 avec le compte du titulaire ; licence Adobe : usage libre dans un produit, **pas de diffusion des fichiers seuls** | **Importés mais non joués** : essai refusé par le titulaire (2026-12-14). Contrôle : `docs/preuves/T158.md`. **À retirer, historique compris, avant toute publication du dépôt** |

## Disponible sur la machine (inventaire du 2026-12-12)

Inventaire historique sous 5.8 : disponibilité, activation et compatibilité avec 5.9 sont à vérifier avant usage.

| Source | Contenu | Remarque |
|---|---|---|
| Cargo by KitBash3D | Application installée, **aucun kit téléchargé** | Le téléchargement se fait dans Cargo, avec le compte de l'abonné |
| Projet : MWBroadleafForest, Meadow, NordicForest, Brushify | Forêt, prairie, roches, falaises, neige | Déjà utilisables |
| `H:\ue5.8\GameAnimationSample` | MetaHumans, quelques vêtements | UE 5.8 |
| `G:\unreal\u56` | Tenues, casques, vestes, Megascans (5,5 Go) | UE 5.6, à migrer ; meilleure source locale de vêtements et rochers |
| `G:\unreal\filmlilly` | Personnages Paragon, cathédrale | UE 5.6 |
| VaultCache | Cathédrale, MetaHuman, Paragon Shinbi | Pas de véhicules |
| Moteur 5.8 | Water, Chaos Vehicles, Geometry Collection, ChaosCloth, MutableClothing, DynamicWind | État relevé en 5.8 ; voir le manifeste du projet pour les activations actuelles |

**Rien en local** : moto, vélo, hélicoptère, vaisseau, sous-marin, cascades, objets destructibles, grottes dédiées.
Ces véhicules doivent venir de Fab ou de KitBash3D (téléchargement par le titulaire du compte), ou être produits.

## Importés localement, jamais commités

| Source | Contenu | Emplacement | Licence et statut |
|---|---|---|---|
| Game Kit Controller (Unity Asset Store), bibliothèque du titulaire | 10 clips de nage, personnage Ethan, clips reciblés UEFN (T175) | `Content/ProceduralPlanet/ThirdParty/GKC/` (exclu par `.git/info/exclude`) | Asset Store Unity ; usage hors Unity à confirmer ; ni fichiers ni conversions dans le dépôt ; non joués |
