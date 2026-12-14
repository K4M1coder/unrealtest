# Planète explorable

Prototype Unreal Engine 5.8 : une planète procédurale à explorer à pied, en véhicule et, à terme, en
apesanteur. État actuel : **en développement**, seules les bases sont validées en jeu (voir les critères).

![Vue orbitale](docs/captures/0.1.0_orbite.jpg)

## Lancer

1. Unreal Engine 5.8, Visual Studio 2022, Git LFS (`git lfs pull`).
2. `sh Scripts/agent/build.sh`
3. Ouvrir `CodexMCPTest.uproject` (carte par défaut : `/Game/ProceduralPlanet/PlanetExplorer`), puis Play.

## Commandes prévues (à vérifier en jeu)

| Touche | Action |
|---|---|
| ZQSD / WASD, souris | se déplacer, regarder |
| Espace | sauter, franchir ; maintenu contre une paroi : escalader |
| C ou Ctrl gauche | s'accroupir ; en courant : glisser |
| R | ragdoll |
| E | monter / descendre d'un véhicule |
| F | véhicule hybride : mode vol |
| O · N · Retour arrière · H | orbite · nouvelle planète · réapparaître · aide |

## Documentation

| Fichier | Contenu |
|---|---|
| [Cahier des charges](docs/CAHIER_DES_CHARGES.md) | demandes et fonctionnalités |
| [Tâches](docs/TASKS.md) · [Critères](docs/CRITERIA.md) | suivi (générés) |
| [Ingénierie](docs/INGENIERIE.md) · [Domaine](docs/DOMAINE.md) · [Specs](docs/specs/) | méthode et architecture |
| [Journal](docs/PROGRESS.md) · [Changelog](CHANGELOG.md) | historique |
| [AGENTS.md](AGENTS.md) | point d'entrée des agents |

Version : voir [VERSION](VERSION) (SemVer). Les contenus d'Epic et du Marketplace gardent leur licence.
