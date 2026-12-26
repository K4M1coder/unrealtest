# Planète explorable

Projet Unreal Engine 5.9 : des planètes et des lunes procédurales, de taille crédible (100 km de rayon et plus), à explorer à pied,
à la nage, en véhicule, en parachute et en apesanteur. État : **en développement** ; chaque point vérifié en jeu a sa note et sa preuve
dans les [critères](docs/CRITERIA.md).

![Vue orbitale](docs/captures/0.1.0_orbite.jpg)

## Lancer

1. Unreal Engine 5.9, Visual Studio 2022, Git LFS (`git lfs pull`).
   Pour les mesures de présentation Windows (E18), [PresentMon 2.6.1 x64](docs/PERF.md#presentmon) est requis. Vérification locale avec `python Scripts/agent/presentmon.py`.
2. `sh Scripts/agent/build.sh`
3. Ouvrir `UnrealMCPTest.uproject` (carte par défaut : `/Game/ProceduralPlanet/PlanetExplorer`), puis Play.

Le moteur installé est `C:\Program Files\Epic Games\UE_5.9`. Les assets enregistrés en 5.9 ne se rouvrent pas en 5.8. La planète cible a un rayon réglable, de 100 km par défaut. L'ancien prototype `Planet_3km` est supprimé.

## Commandes

L'aide du jeu (H) montre les touches du moment, au clavier, à la manette ou au joystick ; toutes se règlent dans le menu (F10).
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
| F10 | Menu | menu et réglages |

## Documentation

| Fichier | Contenu |
|---|---|
| [Cahier des charges](docs/CAHIER_DES_CHARGES.md) | demandes et fonctionnalités |
| [Tâches](docs/TASKS.md) · [Critères](docs/CRITERIA.md) | suivi (générés) |
| [Ingénierie](docs/INGENIERIE.md) · [Domaine](docs/DOMAINE.md) · [Specs](docs/specs/) | méthode et architecture |
| [Lots](docs/LOTS.md) · [Pratiques UE 5.9](docs/UE59_PRATIQUES.md) | priorités et procédures actuelles |
| [Journal](docs/PROGRESS.md) · [Changelog](CHANGELOG.md) | historique |
| [AGENTS.md](AGENTS.md) | point d'entrée des agents |

Version : voir [VERSION](VERSION) (SemVer). Les contenus d'Epic et du Marketplace gardent leur licence.
