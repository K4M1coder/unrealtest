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
| Sol (`ProceduralPlanet/Explorer/Ground`, 5 couleurs avec le relief et 5 normales, 4096 px) : herbe `forrest_ground_01` (2 m), feuilles `forest_leaves_02` (3 m), roche `marble_cliff_06` (8,1 m) ; sable `Ground055S`, neige `Snow010A` (taille réelle non donnée, réglée à l'œil) | [Poly Haven](https://polyhaven.com) ; [ambientCG](https://ambientcg.com), téléchargés le 2026-12-25 ; **CC0**, diffusion libre | Préparés par `pack_ground.py` (lumière ramenée à celle des anciennes images), importés par `import_ground.py` (T266) |
| Sols des mondes sans vie (même dossier, `T_Ground_Regolith`, `T_Ground_Cinder`, `T_Ground_Bare`, couleur avec relief et normale, 4096 px) : régolithe `moon_03`, scories `Gravel043`, roche nue `rock_face_03` | [Poly Haven](https://polyhaven.com) ; [ambientCG](https://ambientcg.com), téléchargés le 2026-12-25 ; **CC0**, diffusion libre | Préparés par `pack_ground.py <dossier> worlds` : seuls le clair et le foncé viennent de la photo, la teinte vient de l'astre (T267). Écartés : `dark_rock` (ressemble à un mur), `moon_01` (trop lisse) |
| Matière des engins, de la cabine et du casque (`M_Paint`) | Calculée par `build_paint.py`, sans image | Vernis pailleté, métal brossé, plastique grainé, cuir, traces et poussière (T267) |
| MetaHuman Kellan, GASP | Epic | Gardés |
| Y Bot et 4 clips d'eau (`ProceduralPlanet/ThirdParty/Mixamo` : surplace, brasse sous l'eau, arrivée au bord, pagaie) | mixamo.com, téléchargés le 2026-12-13 avec le compte du titulaire ; licence Adobe : usage libre dans un produit, **pas de diffusion des fichiers seuls** | **Importés mais non joués** : essai refusé par le titulaire (2026-12-14). Contrôle : `docs/preuves/T158.md`. **À retirer, historique compris, avant toute publication du dépôt** |

## Disponible sur la machine (inventaire du 2026-12-12)

Inventaire historique sous 5.8 : disponibilité, activation et compatibilité avec 5.9 sont à vérifier avant usage.

| Source | Contenu | Remarque |
|---|---|---|
| Cargo by KitBash3D | Application 3.6.1, extension Unreal 4.1.1, serveur MCP `cargo` (éditeur ouvert obligatoire). Essai d'import réussi : `docs/preuves/T283.md`. Fichiers dans `Content/Cargo`, hors du dépôt | [Licence KitBash](https://kitbash3d.com/pages/license-text) du 2026-04-06 : permis dans un jeu qui contient beaucoup d'autre contenu, et livrés avec lui (3.2.2, 3.2.4) ; jamais redistribués seuls ni sous une forme modifiable ; jamais pour entraîner une IA (3.2.7) ; après l'abonnement, seuls restent permis les modèles déjà intégrés (3.2.3). Licence individuelle : une seule personne (3.2.5) |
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
