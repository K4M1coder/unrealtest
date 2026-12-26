# Planète explorable

Un monde entier à parcourir sans écran de chargement, de l’orbite au brin d’herbe : une planète de 100 km de rayon ou plus, sa lune et
ses voisines, tirées d’un seul nombre. Projet **Unreal Engine 5.9** en C++, sans Landscape ni niveau dessiné à la main.

![Orbite, nuages, vol au-dessus d’une rivière, rivage, forêt, montagne enneigée, troupeau, cabine et monde aride](docs/captures/0.3.0_apercu.jpg)

*Images prises dans le jeu.*

**État : en développement** (version [0.3.0](CHANGELOG.md)). Tout ce qui suit se voit en jeu, avec des défauts connus. Chaque point a sa note et
sa preuve dans les [critères](docs/CRITERIA.md) ; ce qui reste à faire est dans les [tâches](docs/TASKS.md).

## Ce qu’on y trouve

- **Des mondes** : relief, climats, rivières, grottes, volcans et fonds marins, reproductibles à partir d’une graine et d’un rayon (100 à 10 000 km).
- **Un ciel et une mer qui vivent** : nuages en volume, pluie, neige, orages et foudre ; houle du large, rouleaux, très rares tsunamis.
- **Une faune** : une soixantaine d’espèces, seules ou en groupes de plusieurs centaines, chacune avec sa façon de se déplacer.
- **Un personnage** : marcher, grimper, franchir, nager, plonger, sauter en parachute, flotter en apesanteur ; hache, arc, canne à pêche, feu de camp.
- **Des engins** : vélo, moto, voitures, bateau, sous-marin, avion, hélicoptère et vaisseau spatial, presque tous avec leur cabine.
- **Des menus complets** : clavier, souris, manette et joystick ; chaque réglage est expliqué et tout se parcourt sans souris.

Pas encore là : villes et villages, DLSS, XeSS et FSR, image étendue sur plusieurs écrans.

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

## Lancer

1. Installer Unreal Engine 5.9, Visual Studio 2022 et Git LFS, puis `git lfs pull`.
2. Compiler, éditeur fermé : `sh Scripts/agent/build.sh` (32 Go de mémoire).
3. Ouvrir `UnrealMCPTest.uproject`, puis Play. La carte `/Game/ProceduralPlanet/PlanetExplorer` s’ouvre d’elle-même.

Pour un jeu Windows à part : `sh Scripts/agent/package.sh`, résultat dans `Saved/Package`. Les scripts attendent le moteur dans
`C:\Program Files\Epic Games\UE_5.9`. Les contenus enregistrés en 5.9 ne se rouvrent pas en 5.8.

Développé et mesuré sur une Intel Arc Pro B60 en 1920 × 1080 : environ 45 à 54 images par seconde à pied et 76 en vol
([relevé du 26 décembre 2026](docs/preuves/T319.md)). Aucune autre carte n’a été essayée.

## Commandes

L’aide du jeu (H) montre les touches du moment, au clavier, à la manette ou au joystick. Toutes se changent dans Options › Touches.
Les claviers AZERTY et QWERTY sont reconnus.

| Touche | Manette | Action |
|---|---|---|
| ZQSD / WASD, souris | sticks | se déplacer, regarder |
| Espace | A | sauter, franchir, escalader ; dans l'eau, remonter |
| C | B | s'accroupir, glisser en courant ; dans l'eau, plonger |
| E | Y | monter à bord, ramasser ; en chute, ouvrir ou ranger le parachute |
| B | croix droite | hache, arc, canne à pêche, mains libres |
| F | X | feu de camp ; phares ou mode de vol à bord |
| L | LB | lampe torche |
| M | RB | carte |
| V | croix gauche | vue du pilote |
| H | croix haut | aide |
| I | | informations |
| Échap ou F10 | Menu | pause, options |

## Documentation

| Fichier | Contenu |
|---|---|
| [Cahier des charges](docs/CAHIER_DES_CHARGES.md) · [Décisions](docs/DECISIONS.md) | ce qui est voulu, et les choix faits |
| [Tâches](docs/TASKS.md) · [Critères](docs/CRITERIA.md) | suivi (générés) |
| [Ingénierie](docs/INGENIERIE.md) · [Domaine](docs/DOMAINE.md) · [Specs](docs/specs/) | méthode et architecture |
| [Lots](docs/LOTS.md) · [Pratiques UE 5.9](docs/UE59_PRATIQUES.md) · [Performances](docs/PERF.md) | priorités, procédures, mesures |
| [Ressources](docs/ASSETS.md) | provenance et licence de chaque contenu |
| [Journal](docs/PROGRESS.md) · [Changelog](CHANGELOG.md) | historique |
| [AGENTS.md](AGENTS.md) | point d'entrée des agents |

Version : voir [VERSION](VERSION) (SemVer). Les contenus d’Epic, de Fab et des autres fournisseurs gardent leur licence.
